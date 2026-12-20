#include "rumba/vistazo/vistazo.h"

#include <map>
#include <memory>
#include <optional>
#include <string>
#include <utility>

#include "base/functional/bind.h"
#include "base/memory/raw_ptr.h"
#include "base/memory/weak_ptr.h"
#include "base/no_destructor.h"
#include "base/strings/string_util.h"
#include "base/strings/utf_string_conversions.h"
#include "base/task/single_thread_task_runner.h"
#include "base/timer/timer.h"
#include "chrome/browser/browser_process.h"
#include "chrome/browser/profiles/profile.h"
#include "chrome/browser/ui/browser_window/public/browser_window_interface.h"
#include "chrome/browser/ui/tabs/tab_strip_model.h"
#include "chrome/browser/ui/views/frame/browser_view.h"
#include "chrome/browser/ui/views/frame/contents_web_view.h"
#include "chrome/common/chrome_isolated_world_ids.h"
#include "content/public/browser/render_frame_host.h"
#include "content/public/browser/web_contents.h"
#include "net/base/load_flags.h"
#include "net/traffic_annotation/network_traffic_annotation.h"
#include "rumba/asistente/preguntar.h"
#include "rumba/vistazo/texto_html.h"
#include "services/network/public/cpp/resource_request.h"
#include "services/network/public/cpp/shared_url_loader_factory.h"
#include "services/network/public/cpp/simple_url_loader.h"
#include "ui/color/color_id.h"
#include "ui/display/screen.h"
#include "ui/gfx/geometry/insets.h"
#include "ui/gfx/geometry/rect_conversions.h"
#include "ui/views/background.h"
#include "ui/views/border.h"
#include "ui/views/controls/label.h"
#include "ui/views/controls/webview/webview.h"
#include "ui/views/layout/box_layout.h"
#include "ui/views/style/typography.h"
#include "ui/views/view.h"
#include "ui/views/widget/widget.h"

namespace rumba::vistazo {
namespace {

constexpr int kAncho = 380;
constexpr size_t kMaxHtml = 3 * 1024 * 1024;
constexpr size_t kMaxTexto = 12000;
// Se cierra si el ratón se aleja del enlace (y de la tarjeta) más que esto.
constexpr int kHolgura = 24;

constexpr net::NetworkTrafficAnnotationTag kAnotacion =
    net::DefineNetworkTrafficAnnotation("rumba_vistazo", R"(
        semantics {
          sender: "Rumba link preview"
          description:
            "Downloads the page a link points to, without cookies, to show "
            "its title and a summary made by the user's local AI."
          trigger: "The user presses Shift while hovering a link."
          data: "None: a plain GET of the link."
          destination: WEBSITE
        }
        policy {
          cookies_allowed: NO
          setting: "Only when the user asks for it."
          policy_exception_justification: "Not implemented."
        })");

bool EnEspanol() {
  return base::StartsWith(g_browser_process->GetApplicationLocale(), "es");
}

std::u16string Texto(const char* es, const char* en) {
  return base::UTF8ToUTF16(EnEspanol() ? es : en);
}

constexpr char kInstrucciones[] =
    "Resumes páginas web para alguien que duda si abrir un enlace. Con el "
    "texto de la página, escribe en el idioma de la persona (español si no "
    "sabes) un resumen de 2 o 3 frases cortas: de qué va y lo más útil. Sin "
    "introducciones como «Esta página…», sin listas y sin inventar nada.";

// El enlace bajo el ratón, en el marco principal, y dónde está.
constexpr char16_t kEnlace[] = uR"js((() => {
  const f = document.activeElement;
  if (f && (f.isContentEditable || /^(input|textarea|select)$/i.test(f.tagName)))
    return null;
  const a = [...document.querySelectorAll('a[href]:hover')].pop();
  if (!a || !/^https?:/.test(a.href)) return null;
  const sin = u => u.split('#')[0];
  if (sin(a.href) === sin(location.href)) return null;
  const r = a.getBoundingClientRect();
  return {url: a.href, x: r.left, y: r.top, ancho: r.width, alto: r.height,
          escala: devicePixelRatio};
})())js";

struct Resumen {
  std::u16string titulo;
  std::u16string texto;
  bool terminado = false;
};

class Tarjeta : public views::View {
 public:
  Tarjeta() {
    SetLayoutManager(std::make_unique<views::BoxLayout>(
        views::BoxLayout::Orientation::kVertical, gfx::Insets::VH(12, 14), 6));
    SetBackground(views::CreateRoundedRectBackground(ui::kColorSysSurface, 12));
    SetBorder(views::CreateRoundedRectBorder(1, 12, ui::kColorSysDivider));
    sitio_ = Linea(views::style::STYLE_SECONDARY, 1);
    titulo_ = Linea(views::style::STYLE_BODY_3_EMPHASIS, 2);
    texto_ = Linea(views::style::STYLE_PRIMARY, 9);
  }

  void Poner(const std::u16string& sitio, const Resumen& resumen) {
    sitio_->SetText(sitio);
    titulo_->SetText(resumen.titulo);
    titulo_->SetVisible(!resumen.titulo.empty());
    texto_->SetText(resumen.texto);
    texto_->SetEnabledColor(resumen.terminado ? ui::kColorLabelForeground
                                              : ui::kColorLabelForegroundSecondary);
  }

 private:
  views::Label* Linea(int estilo, int lineas) {
    auto* l = AddChildView(std::make_unique<views::Label>(
        u"", views::style::CONTEXT_LABEL, estilo));
    l->SetHorizontalAlignment(gfx::ALIGN_LEFT);
    if (lineas > 1) {
      l->SetMultiLine(true);
      l->SetMaxLines(lineas);
      l->SetMaximumWidth(kAncho - 28);
    } else {
      l->SetElideBehavior(gfx::ELIDE_TAIL);
      l->SetMaximumWidthSingleLine(kAncho - 28);
    }
    return l;
  }

  raw_ptr<views::Label> sitio_ = nullptr;
  raw_ptr<views::Label> titulo_ = nullptr;
  raw_ptr<views::Label> texto_ = nullptr;
};

class Vistazo {
 public:
  static Vistazo& Get() {
    static base::NoDestructor<Vistazo> vistazo;
    return *vistazo;
  }

  void Pedir(BrowserWindowInterface* navegador) {
    BrowserView* ventana = BrowserView::GetBrowserViewForBrowser(navegador);
    content::WebContents* web =
        navegador->GetTabStripModel()->GetActiveWebContents();
    if (!ventana || !web || !ventana->GetActiveContentsWebView() ||
        !web->GetPrimaryMainFrame()->IsRenderFrameLive()) {
      return;
    }
    // Mayúsculas otra vez sobre el mismo enlace: se cierra.
    if (widget_) {
      Cerrar();
      return;
    }
    web->GetPrimaryMainFrame()->ExecuteJavaScriptInIsolatedWorld(
        kEnlace,
        base::BindOnce(&Vistazo::AlTenerEnlace, weak_factory_.GetWeakPtr(),
                       ventana->GetAsWeakPtr(), navegador->GetProfile()->GetWeakPtr()),
        ISOLATED_WORLD_ID_CHROME_INTERNAL);
  }

  void Cerrar() {
    vigia_.Stop();
    cargador_.reset();
    tarjeta_ = nullptr;
    url_ = GURL();
    ++turno_;
    if (widget_) {
      base::SingleThreadTaskRunner::GetCurrentDefault()->DeleteSoon(
          FROM_HERE, std::move(widget_));
    }
  }

 private:
  void AlTenerEnlace(base::WeakPtr<BrowserView> ventana,
                     base::WeakPtr<Profile> perfil,
                     base::Value valor) {
    if (!ventana || !perfil || !valor.is_dict() || widget_) {
      return;
    }
    const base::DictValue& d = valor.GetDict();
    const std::string* url = d.FindString("url");
    if (!url) {
      return;
    }
    url_ = GURL(*url);
    if (!url_.SchemeIsHTTPOrHTTPS()) {
      return;
    }
    // Lo que da la web en píxeles CSS, a píxeles de la ventana: el zoom de la
    // página es devicePixelRatio entre la escala de la pantalla.
    views::View* web_view = ventana->GetActiveContentsWebView();
    const float pantalla =
        display::Screen::Get()
            ->GetDisplayNearestView(ventana->GetWidget()->GetNativeView())
            .device_scale_factor();
    const float zoom = d.FindDouble("escala").value_or(pantalla) / pantalla;
    gfx::RectF enlace(d.FindDouble("x").value_or(0) * zoom,
                      d.FindDouble("y").value_or(0) * zoom,
                      d.FindDouble("ancho").value_or(0) * zoom,
                      d.FindDouble("alto").value_or(0) * zoom);
    gfx::Rect en_pantalla = gfx::ToEnclosingRect(enlace);
    gfx::Point origen;
    views::View::ConvertPointToScreen(web_view, &origen);
    en_pantalla.Offset(origen.x(), origen.y());
    enlace_ = en_pantalla;

    widget_ = std::make_unique<views::Widget>();
    views::Widget::InitParams params(
        views::Widget::InitParams::CLIENT_OWNS_WIDGET,
        views::Widget::InitParams::TYPE_CONTROL);
    params.name = "RumbaVistazo";
    params.parent = ventana->GetWidget()->GetNativeView();
    params.opacity = views::Widget::InitParams::WindowOpacity::kTranslucent;
    params.activatable = views::Widget::InitParams::Activatable::kNo;
    widget_->Init(std::move(params));
    tarjeta_ = widget_->SetContentsView(std::make_unique<Tarjeta>());
    ventana_ = ventana;
    content::WebContents* activa = ventana->GetActiveContentsWebView()->GetWebContents();
    web_ = activa ? activa->GetWeakPtr() : base::WeakPtr<content::WebContents>();

    const int turno = ++turno_;
    auto encontrado = cache_.find(url_);
    if (encontrado != cache_.end() && encontrado->second.terminado) {
      Mostrar(encontrado->second);
    } else {
      Mostrar({u"", Texto("Leyendo la página…", "Reading the page…"), false});
      Descargar(turno, perfil);
    }
    widget_->ShowInactive();
    raton_al_abrir_ = display::Screen::Get()->GetCursorScreenPoint();
    vigia_.Start(FROM_HERE, base::Milliseconds(200),
                 base::BindRepeating(&Vistazo::Vigilar, base::Unretained(this)));
  }

  void Mostrar(const Resumen& resumen) {
    views::View* web_view =
        ventana_ ? ventana_->GetActiveContentsWebView() : nullptr;
    if (!tarjeta_ || !web_view) {
      return;
    }
    tarjeta_->Poner(base::UTF8ToUTF16(url_.host()), resumen);
    const gfx::Size tamano(kAncho, tarjeta_->GetHeightForWidth(kAncho));
    // Debajo del enlace; si no cabe, encima. Siempre dentro de la web.
    gfx::Rect zona = web_view->GetBoundsInScreen();
    gfx::Rect sitio(gfx::Point(enlace_.x(), enlace_.bottom() + 6), tamano);
    if (sitio.bottom() > zona.bottom() - 8) {
      sitio.set_y(enlace_.y() - 6 - tamano.height());
    }
    zona.Inset(8);
    sitio.AdjustToFit(zona);
    tarjeta_en_pantalla_ = sitio;
    // A coordenadas de la ventana (el widget es hijo suyo).
    gfx::Point arriba = sitio.origin();
    views::View::ConvertPointFromScreen(ventana_->GetWidget()->GetRootView(),
                                        &arriba);
    widget_->SetBounds(gfx::Rect(arriba, tamano));
  }

  void Descargar(int turno, base::WeakPtr<Profile> perfil) {
    auto peticion = std::make_unique<network::ResourceRequest>();
    peticion->url = url_;
    peticion->method = "GET";
    peticion->credentials_mode = network::mojom::CredentialsMode::kOmit;
    peticion->headers.SetHeader("Accept", "text/html,*/*;q=0.5");
    cargador_ = network::SimpleURLLoader::Create(std::move(peticion), kAnotacion);
    cargador_->SetTimeoutDuration(base::Seconds(15));
    cargador_->DownloadToString(
        g_browser_process->shared_url_loader_factory().get(),
        base::BindOnce(&Vistazo::AlDescargar, weak_factory_.GetWeakPtr(), turno,
                       perfil),
        kMaxHtml);
  }

  void AlDescargar(int turno,
                   base::WeakPtr<Profile> perfil,
                   std::optional<std::string> html) {
    cargador_.reset();
    if (turno != turno_) {
      return;
    }
    if (!html || html->empty()) {
      Mostrar({u"", Texto("No se ha podido leer la página.",
                          "Couldn't read the page."), true});
      return;
    }
    const Legible legible = LeerHtml(*html, kMaxTexto);
    Resumen resumen;
    resumen.titulo = base::UTF8ToUTF16(legible.titulo);
    const std::u16string descripcion = base::UTF8ToUTF16(legible.descripcion);
    if (!perfil || !asistente::HayModeloLocal(perfil.get())) {
      resumen.texto =
          descripcion.empty()
              ? Texto("Para ver un resumen, elige una IA de este equipo en "
                      "el asistente.",
                      "To see a summary, choose an AI on this computer in the "
                      "assistant.")
              : descripcion;
      resumen.terminado = true;
      cache_[url_] = resumen;
      Mostrar(resumen);
      return;
    }
    resumen.texto = descripcion.empty()
                        ? Texto("Resumiendo…", "Summarizing…")
                        : descripcion + u"\n" + Texto("Resumiendo…",
                                                      "Summarizing…");
    Mostrar(resumen);
    asistente::Preguntar(
        perfil.get(), kInstrucciones,
        "Título: " + legible.titulo + "\nDirección: " + url_.spec() +
            "\nDescripción: " + legible.descripcion + "\n\nTexto:\n" +
            legible.texto,
        /*json=*/false,
        base::BindOnce(&Vistazo::AlResumir, weak_factory_.GetWeakPtr(), turno,
                       url_, resumen.titulo, descripcion));
  }

  void AlResumir(int turno,
                 const GURL& url,
                 const std::u16string& titulo,
                 const std::u16string& descripcion,
                 asistente::Respuesta respuesta) {
    Resumen resumen{titulo, u"", true};
    if (respuesta.fallo == asistente::Fallo::kNinguno &&
        !respuesta.texto.empty()) {
      resumen.texto = base::UTF8ToUTF16(
          base::TrimWhitespaceASCII(respuesta.texto, base::TRIM_ALL));
      cache_[url] = resumen;
      if (cache_.size() > 40) {
        cache_.erase(cache_.begin());
      }
    } else {
      resumen.texto = descripcion.empty()
                          ? Texto("La IA no ha podido resumirla.",
                                  "The AI couldn't summarize it.")
                          : descripcion;
    }
    if (turno == turno_) {
      Mostrar(resumen);
    }
  }

  // Se cierra al alejar el ratón del enlace y de la tarjeta.
  void Vigilar() {
    // También al cambiar de pestaña.
    if (!widget_ || !ventana_ || !web_ ||
        ventana_->GetActiveContentsWebView()->GetWebContents() != web_.get()) {
      Cerrar();
      return;
    }
    const gfx::Point raton = display::Screen::Get()->GetCursorScreenPoint();
    gfx::Rect cerca = gfx::UnionRects(enlace_, tarjeta_en_pantalla_);
    cerca.Inset(-kHolgura);
    // Solo si el ratón se ha movido desde que se abrió.
    if (raton != raton_al_abrir_ && !cerca.Contains(raton)) {
      Cerrar();
    }
  }

  std::unique_ptr<views::Widget> widget_;
  raw_ptr<Tarjeta> tarjeta_ = nullptr;
  base::WeakPtr<BrowserView> ventana_;
  base::WeakPtr<content::WebContents> web_;
  GURL url_;
  gfx::Rect enlace_;
  gfx::Rect tarjeta_en_pantalla_;
  gfx::Point raton_al_abrir_;
  int turno_ = 0;
  std::unique_ptr<network::SimpleURLLoader> cargador_;
  std::map<GURL, Resumen> cache_;
  base::RepeatingTimer vigia_;
  base::WeakPtrFactory<Vistazo> weak_factory_{this};
};

}  // namespace

void AlPulsarMayusculas(BrowserWindowInterface* ventana) {
  Vistazo::Get().Pedir(ventana);
}

void Cerrar() {
  Vistazo::Get().Cerrar();
}

}  // namespace rumba::vistazo
