#include "rumba/voz/voz.h"

#include <memory>
#include <string>
#include <utility>
#include <vector>

#include "base/functional/bind.h"
#include "base/memory/raw_ptr.h"
#include "base/memory/weak_ptr.h"
#include "base/no_destructor.h"
#include "base/scoped_observation.h"
#include "base/strings/string_util.h"
#include "base/strings/utf_string_conversions.h"
#include "base/task/single_thread_task_runner.h"
#include "chrome/browser/browser_process.h"
#include "chrome/browser/ui/browser_window/public/browser_window_interface.h"
#include "chrome/browser/ui/tabs/tab_strip_model.h"
#include "chrome/browser/ui/views/frame/browser_view.h"
#include "chrome/browser/ui/views/frame/multi_contents_view.h"
#include "chrome/common/chrome_isolated_world_ids.h"
#include "components/vector_icons/vector_icons.h"
#include "content/public/browser/render_frame_host.h"
#include "content/public/browser/tts_controller.h"
#include "content/public/browser/tts_utterance.h"
#include "content/public/browser/web_contents.h"
#include "content/public/browser/web_contents_observer.h"
#include "rumba/asistente/texto_pdf.h"
#include "rumba/barra_lateral/iconos.h"
#include "ui/base/models/image_model.h"
#include "ui/color/color_id.h"
#include "ui/gfx/geometry/insets.h"
#include "ui/views/background.h"
#include "ui/views/controls/button/image_button.h"
#include "ui/views/controls/button/image_button_factory.h"
#include "ui/views/controls/image_view.h"
#include "ui/views/controls/label.h"
#include "ui/views/layout/box_layout.h"
#include "ui/views/style/typography.h"
#include "ui/views/view.h"
#include "ui/views/view_observer.h"
#include "ui/views/widget/widget.h"

namespace rumba::voz {
namespace {

constexpr int kArriba = 10;
constexpr size_t kMaxTexto = 100000;
// Trozos para la voz: por párrafos, de hasta este largo.
constexpr size_t kTrozo = 1200;

bool EnEspanol() {
  return base::StartsWith(g_browser_process->GetApplicationLocale(), "es");
}

// Lo seleccionado o lo principal de la página, y su idioma. En un mundo de
// JavaScript aparte: la web no lo ve. Sin formularios, menús ni pies.
constexpr char16_t kTexto[] = uR"js((() => {
  const sel = String(getSelection() || '').trim();
  let texto = sel;
  if (!texto) {
    let raiz = document.body;
    for (const s of ['article', 'main', '[role=main]']) {
      const p = document.querySelectorAll(s);
      if (p.length === 1 && p[0].innerText.length > 400) { raiz = p[0]; break; }
    }
    if (raiz) {
      const copia = raiz.cloneNode(true);
      copia.querySelectorAll('nav,header,footer,aside,form,script,style,' +
          'noscript,button,select,textarea,[role=navigation],[aria-hidden=true]')
          .forEach(e => e.remove());
      // innerText de un nodo suelto no da saltos: se meten a mano.
      copia.querySelectorAll('p,li,h1,h2,h3,h4,h5,h6,br,div,tr,blockquote')
          .forEach(e => e.append('\n'));
      texto = copia.textContent;
    }
  }
  return {
    texto: (texto || '').replace(/[ \t\u00a0]+/g, ' ')
        .replace(/\s*\n\s*/g, '\n').trim().slice(0, 100000),
    idioma: document.documentElement.lang || '',
    titulo: sel ? '' : document.title,
  };
})())js";

std::vector<std::string> Trocear(const std::u16string& texto) {
  std::vector<std::string> trozos;
  std::u16string actual;
  auto soltar = [&] {
    std::u16string limpio(base::TrimWhitespace(actual, base::TRIM_ALL));
    if (!limpio.empty()) {
      trozos.push_back(base::UTF16ToUTF8(limpio));
    }
    actual.clear();
  };
  for (const std::u16string_view parrafo : base::SplitStringPiece(
           texto, u"\n", base::TRIM_WHITESPACE, base::SPLIT_WANT_NONEMPTY)) {
    if (actual.size() + parrafo.size() > kTrozo) {
      soltar();
    }
    std::u16string_view resto = parrafo;
    // Un párrafo muy largo se parte por frases (o espacios).
    while (resto.size() > kTrozo) {
      size_t corte = resto.rfind(u". ", kTrozo);
      if (corte == std::u16string_view::npos || corte < kTrozo / 3) {
        corte = resto.rfind(u' ', kTrozo);
      }
      if (corte == std::u16string_view::npos || corte == 0) {
        corte = kTrozo;
      }
      actual = std::u16string(resto.substr(0, corte + 1));
      soltar();
      resto = resto.substr(corte + 1);
    }
    actual += resto;
    actual += u"\n";
  }
  soltar();
  return trozos;
}

class Pildora;

// La lectura en curso (una para todo el navegador: la voz es una).
class Lector : public views::ViewObserver,
               public content::WebContentsObserver {
 public:
  static Lector& Get() {
    static base::NoDestructor<Lector> lector;
    return *lector;
  }

  bool Activo() const { return activo_; }

  void Empezar(BrowserView* ventana,
               content::WebContents* web,
               std::vector<std::string> trozos,
               const std::string& idioma);
  void PausarOSeguir();
  void Parar();
  void AlEvento(int id, content::TtsEventType tipo);

  // views::ViewObserver:
  void OnViewBoundsChanged(views::View* vista) override { Colocar(); }
  void OnViewIsDeleting(views::View* vista) override { Parar(); }

  // content::WebContentsObserver: si la pestaña se va a otra página o se
  // cierra, se calla.
  void PrimaryPageChanged(content::Page& pagina) override { Parar(); }
  void WebContentsDestroyed() override { Parar(); }

 private:
  void Colocar();
  void PonerPildora(BrowserView* ventana);

  bool activo_ = false;
  bool pausado_ = false;
  int ultimo_ = -1;
  raw_ptr<BrowserView> ventana_ = nullptr;
  std::unique_ptr<views::Widget> widget_;
  raw_ptr<Pildora> pildora_ = nullptr;
  base::ScopedObservation<views::View, views::ViewObserver> observacion_{this};
};

class Delegado : public content::UtteranceEventDelegate {
 public:
  void OnTtsEvent(content::TtsUtterance* frase,
                  content::TtsEventType tipo,
                  int,
                  int,
                  const std::string&) override {
    Lector::Get().AlEvento(frase->GetId(), tipo);
  }
};

// 🔊 Leyendo en voz alta ⏸ ■
class Pildora : public views::View {
 public:
  Pildora() {
    auto* caja = SetLayoutManager(std::make_unique<views::BoxLayout>(
        views::BoxLayout::Orientation::kHorizontal,
        gfx::Insets::TLBR(4, 14, 4, 6), 6));
    caja->set_cross_axis_alignment(
        views::BoxLayout::CrossAxisAlignment::kCenter);
    SetBackground(
        views::CreateRoundedRectBackground(ui::kColorSysTonalContainer, 16));
    auto* icono = AddChildView(std::make_unique<views::ImageView>(
        ui::ImageModel::FromVectorIcon(vector_icons::kVolumeUpIcon,
                                       ui::kColorSysOnTonalContainer, 16)));
    icono->SetCanProcessEventsWithinSubtree(false);
    texto_ = AddChildView(std::make_unique<views::Label>(
        u"", views::style::CONTEXT_LABEL, views::style::STYLE_BODY_3_EMPHASIS));
    pausa_ = AddChildView(views::CreateVectorImageButtonWithNativeTheme(
        base::BindRepeating([] { Lector::Get().PausarOSeguir(); }),
        kIconoPausa, 14));
    auto* parar = AddChildView(views::CreateVectorImageButtonWithNativeTheme(
        base::BindRepeating([] { Lector::Get().Parar(); }),
        vector_icons::kCloseIcon, 14));
    parar->SetTooltipText(EnEspanol() ? u"Dejar de leer" : u"Stop reading");
    PonerPausado(false);
  }

  void PonerPausado(bool pausado) {
    texto_->SetText(pausado ? (EnEspanol() ? u"Lectura en pausa"
                                           : u"Reading paused")
                            : (EnEspanol() ? u"Leyendo en voz alta"
                                           : u"Reading aloud"));
    views::SetImageFromVectorIconWithColor(
        pausa_, pausado ? kIconoReproducir : kIconoPausa, 14,
        views::IconColors(ui::kColorIcon, ui::kColorIconDisabled));
    pausa_->SetTooltipText(pausado ? (EnEspanol() ? u"Seguir" : u"Resume")
                                   : (EnEspanol() ? u"Pausa" : u"Pause"));
  }

 private:
  raw_ptr<views::Label> texto_ = nullptr;
  raw_ptr<views::ImageButton> pausa_ = nullptr;
};

void Lector::Empezar(BrowserView* ventana,
                     content::WebContents* web,
                     std::vector<std::string> trozos,
                     const std::string& idioma) {
  Parar();
  if (trozos.empty()) {
    return;
  }
  content::TtsController* voz = content::TtsController::GetInstance();
  for (size_t i = 0; i < trozos.size(); ++i) {
    std::unique_ptr<content::TtsUtterance> frase =
        content::TtsUtterance::Create(web);
    frase->SetText(trozos[i]);
    if (!idioma.empty()) {
      frase->SetLang(idioma);
    }
    // La primera corta lo que hubiera; las demás van a la cola.
    frase->SetShouldClearQueue(i == 0);
    frase->SetEventDelegate(std::make_unique<Delegado>());
    ultimo_ = frase->GetId();
    voz->SpeakOrEnqueue(std::move(frase));
  }
  activo_ = true;
  pausado_ = false;
  Observe(web);
  PonerPildora(ventana);
}

void Lector::PonerPildora(BrowserView* ventana) {
  if (!ventana || !ventana->GetWidget()) {
    return;
  }
  ventana_ = ventana;
  widget_ = std::make_unique<views::Widget>();
  views::Widget::InitParams params(
      views::Widget::InitParams::CLIENT_OWNS_WIDGET,
      views::Widget::InitParams::TYPE_CONTROL);
  params.name = "RumbaVoz";
  params.parent = ventana->GetWidget()->GetNativeView();
  params.opacity = views::Widget::InitParams::WindowOpacity::kTranslucent;
  params.activatable = views::Widget::InitParams::Activatable::kNo;
  widget_->Init(std::move(params));
  pildora_ = widget_->SetContentsView(std::make_unique<Pildora>());
  observacion_.Observe(ventana->multi_contents_view());
  Colocar();
  widget_->ShowInactive();
}

void Lector::Colocar() {
  if (!widget_ || !ventana_) {
    return;
  }
  views::View* web = ventana_->multi_contents_view();
  const gfx::Rect zona = web->ConvertRectToWidget(web->GetLocalBounds());
  const gfx::Size tamano = pildora_->GetPreferredSize();
  // Abajo en el centro: arriba ya puede estar la del modo concentración.
  widget_->SetBounds(gfx::Rect(
      zona.x() + (zona.width() - tamano.width()) / 2,
      zona.bottom() - kArriba - tamano.height(), tamano.width(),
      tamano.height()));
}

void Lector::PausarOSeguir() {
  if (!activo_) {
    return;
  }
  pausado_ = !pausado_;
  if (pausado_) {
    content::TtsController::GetInstance()->Pause();
  } else {
    content::TtsController::GetInstance()->Resume();
  }
  if (pildora_) {
    pildora_->PonerPausado(pausado_);
    Colocar();
  }
}

void Lector::Parar() {
  const bool estaba = activo_;
  activo_ = false;
  pausado_ = false;
  ultimo_ = -1;
  Observe(nullptr);
  observacion_.Reset();
  pildora_ = nullptr;
  ventana_ = nullptr;
  // El widget se borra después: se puede estar dentro de un botón suyo.
  if (widget_) {
    base::SingleThreadTaskRunner::GetCurrentDefault()->DeleteSoon(
        FROM_HERE, std::move(widget_));
  }
  if (estaba) {
    content::TtsController::GetInstance()->Stop();
  }
}

void Lector::AlEvento(int id, content::TtsEventType tipo) {
  if (!activo_) {
    return;
  }
  const bool fin_de_todo =
      (id == ultimo_ && content::IsFinalTtsEventType(tipo)) ||
      tipo == content::TTS_EVENT_ERROR;
  if (fin_de_todo) {
    // Termina sola: no hace falta parar la voz.
    activo_ = false;
    Parar();
  }
}

}  // namespace

bool Leyendo() {
  return Lector::Get().Activo();
}

void Parar() {
  Lector::Get().Parar();
}

void LeerEnVozAlta(BrowserWindowInterface* navegador) {
  content::WebContents* web =
      navegador->GetTabStripModel()->GetActiveWebContents();
  BrowserView* ventana = BrowserView::GetBrowserViewForBrowser(navegador);
  if (!web || !ventana) {
    return;
  }
  base::WeakPtr<content::WebContents> debil = web->GetWeakPtr();
  base::WeakPtr<BrowserView> ventana_debil = ventana->GetAsWeakPtr();
  if (asistente::EsPdf(web)) {
    asistente::LeerTextoPdf(
        web, kMaxTexto, /*marcas=*/false,
        base::BindOnce(
            [](base::WeakPtr<content::WebContents> web,
               base::WeakPtr<BrowserView> ventana, std::u16string texto,
               int) {
              if (web && ventana) {
                Lector::Get().Empezar(ventana.get(), web.get(),
                                      Trocear(texto), std::string());
              }
            },
            debil, ventana_debil));
    return;
  }
  content::RenderFrameHost* marco = web->GetPrimaryMainFrame();
  if (!marco->IsRenderFrameLive()) {
    return;
  }
  marco->ExecuteJavaScriptInIsolatedWorld(
      kTexto,
      base::BindOnce(
          [](base::WeakPtr<content::WebContents> web,
             base::WeakPtr<BrowserView> ventana, base::Value valor) {
            if (!web || !ventana || !valor.is_dict()) {
              return;
            }
            const std::string* texto = valor.GetDict().FindString("texto");
            const std::string* idioma = valor.GetDict().FindString("idioma");
            const std::string* titulo = valor.GetDict().FindString("titulo");
            if (!texto || texto->empty()) {
              return;
            }
            std::u16string todo = base::UTF8ToUTF16(*texto);
            // El título va delante, si no es ya la primera línea.
            if (titulo && !titulo->empty() &&
                !base::StartsWith(*texto, *titulo)) {
              todo = base::UTF8ToUTF16(*titulo) + u".\n" + todo;
            }
            Lector::Get().Empezar(ventana.get(), web.get(), Trocear(todo),
                                  idioma ? *idioma : std::string());
          },
          debil, ventana_debil),
      ISOLATED_WORLD_ID_CHROME_INTERNAL);
}

}  // namespace rumba::voz
