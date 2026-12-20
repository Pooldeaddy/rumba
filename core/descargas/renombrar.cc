#include "rumba/descargas/renombrar.h"

#include <memory>
#include <optional>
#include <set>
#include <string>
#include <utility>

#include "base/files/file_path.h"
#include "base/functional/bind.h"
#include "base/json/json_reader.h"
#include "base/memory/raw_ptr.h"
#include "base/memory/weak_ptr.h"
#include "base/no_destructor.h"
#include "base/scoped_observation.h"
#include "base/strings/string_number_conversions.h"
#include "base/strings/string_util.h"
#include "base/strings/utf_string_conversions.h"
#include "base/task/single_thread_task_runner.h"
#include "base/timer/timer.h"
#include "chrome/browser/browser_process.h"
#include "chrome/browser/profiles/profile.h"
#include "chrome/browser/ui/browser_window/public/browser_window_interface.h"
#include "chrome/browser/ui/browser_window/public/browser_window_interface_iterator.h"
#include "chrome/browser/ui/views/frame/browser_view.h"
#include "chrome/browser/ui/views/frame/multi_contents_view.h"
#include "components/download/public/common/download_item.h"
#include "components/prefs/pref_service.h"
#include "components/tabs/public/tab_interface.h"
#include "components/vector_icons/vector_icons.h"
#include "content/public/browser/download_item_utils.h"
#include "content/public/browser/download_manager.h"
#include "content/public/browser/web_contents.h"
#include "rumba/asistente/preguntar.h"
#include "rumba/descargas/nombres.h"
#include "rumba/descargas/preferencias.h"
#include "ui/base/models/image_model.h"
#include "ui/color/color_id.h"
#include "ui/gfx/geometry/insets.h"
#include "ui/views/background.h"
#include "ui/views/controls/button/md_text_button.h"
#include "ui/views/controls/image_view.h"
#include "ui/views/controls/label.h"
#include "ui/views/layout/box_layout.h"
#include "ui/views/style/typography.h"
#include "ui/views/view.h"
#include "ui/views/view_observer.h"
#include "ui/views/widget/widget.h"

namespace rumba::descargas {
namespace {

constexpr int kMargen = 10;
constexpr base::TimeDelta kDura = base::Seconds(25);

bool EnEspanol() {
  return base::StartsWith(g_browser_process->GetApplicationLocale(), "es");
}

std::u16string Texto(const char* es, const char* en) {
  return base::UTF8ToUTF16(EnEspanol() ? es : en);
}

constexpr char kInstrucciones[] =
    "Pones nombre a archivos descargados. Con lo que se sabe de la descarga "
    "(nombre original, tipo, título y dirección de la página), propón un "
    "nombre de archivo claro y corto, de 2 a 7 palabras, en el idioma de la "
    "página, que diga qué es (por ejemplo «Factura luz marzo 2026» o "
    "«Contrato alquiler piso»). Sin extensión, sin fechas inventadas y sin "
    "caracteres raros. Si no hay datos para saber qué es, contesta con el "
    "nombre vacío. Contesta solo con JSON: {\"nombre\": \"...\"}";

// El aviso: ¿Renombrar «document.pdf» como «Factura luz marzo.pdf»?
class Aviso : public views::View {
 public:
  Aviso(const std::u16string& antes,
        const std::u16string& despues,
        base::RepeatingClosure si,
        base::RepeatingClosure no,
        base::RepeatingClosure nunca) {
    auto* caja = SetLayoutManager(std::make_unique<views::BoxLayout>(
        views::BoxLayout::Orientation::kVertical, gfx::Insets::VH(12, 14), 8));
    caja->set_cross_axis_alignment(
        views::BoxLayout::CrossAxisAlignment::kStart);
    SetBackground(
        views::CreateRoundedRectBackground(ui::kColorSysTonalContainer, 14));
    auto* titulo = AddChildView(std::make_unique<views::Label>(
        Texto("¿Le cambio el nombre a la descarga?",
              "Rename this download?"),
        views::style::CONTEXT_LABEL, views::style::STYLE_BODY_3_EMPHASIS));
    titulo->SetHorizontalAlignment(gfx::ALIGN_LEFT);
    auto linea = [&](const std::u16string& texto, int estilo) {
      auto* l = AddChildView(std::make_unique<views::Label>(
          texto, views::style::CONTEXT_LABEL, estilo));
      l->SetHorizontalAlignment(gfx::ALIGN_LEFT);
      l->SetElideBehavior(gfx::ELIDE_MIDDLE);
      l->SetMaximumWidthSingleLine(340);
    };
    linea(antes, views::style::STYLE_SECONDARY);
    linea(u"→ " + despues, views::style::STYLE_BODY_3_EMPHASIS);
    auto* botones = AddChildView(std::make_unique<views::View>());
    botones->SetLayoutManager(std::make_unique<views::BoxLayout>(
        views::BoxLayout::Orientation::kHorizontal, gfx::Insets(), 6));
    auto* renombrar = botones->AddChildView(std::make_unique<views::MdTextButton>(
        std::move(si), Texto("Renombrar", "Rename")));
    renombrar->SetStyle(ui::ButtonStyle::kProminent);
    botones->AddChildView(std::make_unique<views::MdTextButton>(
        std::move(no), Texto("Dejarlo así", "Keep it")));
    auto* nunca_boton = botones->AddChildView(
        std::make_unique<views::MdTextButton>(std::move(nunca),
                                              Texto("No preguntar más",
                                                    "Don't ask again")));
    nunca_boton->SetStyle(ui::ButtonStyle::kText);
  }
};

// Un aviso a la vez, en la esquina de arriba a la derecha de la web.
class Avisador : public views::ViewObserver {
 public:
  static Avisador& Get() {
    static base::NoDestructor<Avisador> avisador;
    return *avisador;
  }

  void Mostrar(BrowserView* ventana,
               Profile* perfil,
               const std::string& guid,
               const base::FilePath& actual,
               const std::u16string& nuevo) {
    Cerrar();
    ventana_ = ventana;
    perfil_ = perfil;
    guid_ = guid;
    nuevo_nombre_ = base::FilePath::FromUTF16Unsafe(nuevo)
                        .AddExtension(actual.Extension());
    widget_ = std::make_unique<views::Widget>();
    views::Widget::InitParams params(
        views::Widget::InitParams::CLIENT_OWNS_WIDGET,
        views::Widget::InitParams::TYPE_CONTROL);
    params.name = "RumbaRenombrar";
    params.parent = ventana->GetWidget()->GetNativeView();
    params.opacity = views::Widget::InitParams::WindowOpacity::kTranslucent;
    params.activatable = views::Widget::InitParams::Activatable::kNo;
    widget_->Init(std::move(params));
    aviso_ = widget_->SetContentsView(std::make_unique<Aviso>(
        actual.BaseName().LossyDisplayName(), nuevo_nombre_.LossyDisplayName(),
        base::BindRepeating(&Avisador::Renombrar, base::Unretained(this)),
        base::BindRepeating(&Avisador::Cerrar, base::Unretained(this)),
        base::BindRepeating(&Avisador::Nunca, base::Unretained(this))));
    observacion_.Observe(ventana->multi_contents_view());
    Colocar();
    widget_->ShowInactive();
    temporizador_.Start(FROM_HERE, kDura,
                        base::BindOnce(&Avisador::Cerrar,
                                       base::Unretained(this)));
  }

  void Cerrar() {
    temporizador_.Stop();
    observacion_.Reset();
    aviso_ = nullptr;
    ventana_ = nullptr;
    // Se borra después: se puede estar dentro de un botón suyo.
    if (widget_) {
      base::SingleThreadTaskRunner::GetCurrentDefault()->DeleteSoon(
          FROM_HERE, std::move(widget_));
    }
  }

  // views::ViewObserver:
  void OnViewBoundsChanged(views::View* vista) override { Colocar(); }
  void OnViewIsDeleting(views::View* vista) override { Cerrar(); }

 private:
  void Colocar() {
    if (!widget_ || !ventana_) {
      return;
    }
    views::View* web = ventana_->multi_contents_view();
    const gfx::Rect zona = web->ConvertRectToWidget(web->GetLocalBounds());
    const gfx::Size tamano = aviso_->GetPreferredSize();
    widget_->SetBounds(gfx::Rect(zona.right() - kMargen - tamano.width(),
                                 zona.y() + kMargen, tamano.width(),
                                 tamano.height()));
  }

  download::DownloadItem* Descarga() {
    content::DownloadManager* gestor =
        perfil_ ? perfil_->GetDownloadManager() : nullptr;
    return gestor ? gestor->GetDownloadByGuid(guid_) : nullptr;
  }

  void Renombrar() {
    download::DownloadItem* descarga = Descarga();
    if (descarga &&
        descarga->GetState() == download::DownloadItem::COMPLETE &&
        !descarga->GetFileExternallyRemoved()) {
      PonerNombre(descarga->GetGuid(), perfil_->GetWeakPtr(), nuevo_nombre_,
                  /*intento=*/1);
    }
    Cerrar();
  }

  // Si ya hay un archivo con ese nombre, prueba «nombre (2)», «(3)»…
  static void PonerNombre(const std::string& guid,
                          base::WeakPtr<Profile> perfil,
                          const base::FilePath& nombre,
                          int intento) {
    content::DownloadManager* gestor =
        perfil ? perfil->GetDownloadManager() : nullptr;
    download::DownloadItem* descarga =
        gestor ? gestor->GetDownloadByGuid(guid) : nullptr;
    if (!descarga) {
      return;
    }
    base::FilePath probar = nombre;
    if (intento > 1) {
      probar = nombre.InsertBeforeExtensionASCII(
          " (" + base::NumberToString(intento) + ")");
    }
    descarga->Rename(
        probar,
        base::BindOnce(
            [](std::string guid, base::WeakPtr<Profile> perfil,
               base::FilePath nombre, int intento,
               download::DownloadItem::DownloadRenameResult resultado) {
              if (resultado ==
                      download::DownloadItem::FAILURE_NAME_CONFLICT &&
                  intento < 9) {
                PonerNombre(guid, perfil, nombre, intento + 1);
              }
            },
            guid, perfil, nombre, intento));
  }

  void Nunca() {
    if (perfil_) {
      perfil_->GetPrefs()->SetBoolean(kPrefRenombrar, false);
    }
    Cerrar();
  }

  raw_ptr<BrowserView> ventana_ = nullptr;
  raw_ptr<Profile> perfil_ = nullptr;
  std::string guid_;
  base::FilePath nuevo_nombre_;
  std::unique_ptr<views::Widget> widget_;
  raw_ptr<Aviso> aviso_ = nullptr;
  base::OneShotTimer temporizador_;
  base::ScopedObservation<views::View, views::ViewObserver> observacion_{this};
};

// La ventana donde avisar: la de la pestaña que bajó el archivo o, si ya no
// está, la última del perfil.
BrowserView* VentanaPara(Profile* perfil, content::WebContents* web) {
  if (web) {
    if (tabs::TabInterface* pestana = tabs::TabInterface::MaybeGetFromContents(web)) {
      if (BrowserWindowInterface* navegador =
              pestana->GetBrowserWindowInterface()) {
        return BrowserView::GetBrowserViewForBrowser(navegador);
      }
    }
  }
  BrowserView* ultima = nullptr;
  for (BrowserWindowInterface* navegador : GetAllBrowserWindowInterfaces()) {
    if (navegador->GetProfile() == perfil) {
      ultima = BrowserView::GetBrowserViewForBrowser(navegador);
    }
  }
  return ultima;
}

class Vigia : public content::DownloadManager::Observer,
              public download::DownloadItem::Observer {
 public:
  explicit Vigia(Profile* perfil) : perfil_(perfil) {
    perfil->GetDownloadManager()->AddObserver(this);
  }

  // content::DownloadManager::Observer:
  void OnDownloadCreated(content::DownloadManager* gestor,
                         download::DownloadItem* descarga) override {
    // Las del historial ya están terminadas: solo las nuevas.
    if (descarga->GetState() == download::DownloadItem::IN_PROGRESS &&
        !descarga->IsTemporary() && !descarga->IsTransient()) {
      descarga->AddObserver(this);
      mirando_.insert(descarga);
    }
  }

  void ManagerGoingDown(content::DownloadManager* gestor) override {
    for (download::DownloadItem* descarga : mirando_) {
      descarga->RemoveObserver(this);
    }
    mirando_.clear();
    gestor->RemoveObserver(this);
    Vigilados().erase(perfil_);
    delete this;
  }

  // download::DownloadItem::Observer:
  void OnDownloadUpdated(download::DownloadItem* descarga) override {
    switch (descarga->GetState()) {
      case download::DownloadItem::IN_PROGRESS:
        return;
      case download::DownloadItem::COMPLETE:
        Dejar(descarga);
        Proponer(descarga);
        return;
      default:
        Dejar(descarga);
    }
  }

  void OnDownloadDestroyed(download::DownloadItem* descarga) override {
    Dejar(descarga);
  }

  static std::set<raw_ptr<Profile>>& Vigilados() {
    static base::NoDestructor<std::set<raw_ptr<Profile>>> vigilados;
    return *vigilados;
  }

 private:
  void Dejar(download::DownloadItem* descarga) {
    descarga->RemoveObserver(this);
    mirando_.erase(descarga);
  }

  void Proponer(download::DownloadItem* descarga) {
    const base::FilePath ruta = descarga->GetTargetFilePath();
    if (ruta.empty() || descarga->IsDangerous() ||
        !perfil_->GetPrefs()->GetBoolean(kPrefRenombrar) ||
        !asistente::HayModeloLocal(perfil_) ||
        !NombreGenerico(ruta.BaseName().RemoveExtension().LossyDisplayName())) {
      return;
    }
    content::WebContents* web =
        content::DownloadItemUtils::GetOriginalWebContents(descarga);
    std::string pregunta = "Nombre original: " +
                           ruta.BaseName().AsUTF8Unsafe() +
                           "\nTipo: " + descarga->GetMimeType();
    if (web) {
      pregunta += "\nTítulo de la página: " +
                  base::UTF16ToUTF8(web->GetTitle());
    }
    const GURL& pagina = descarga->GetTabUrl().is_valid()
                             ? descarga->GetTabUrl()
                             : descarga->GetReferrerUrl();
    if (pagina.is_valid()) {
      pregunta += "\nPágina: " + pagina.GetWithoutRef().spec().substr(0, 300);
    }
    pregunta += "\nDirección del archivo: " +
                descarga->GetURL().GetWithoutRef().spec().substr(0, 300);
    if (!descarga->GetSuggestedFilename().empty()) {
      pregunta += "\nNombre sugerido por la web: " +
                  descarga->GetSuggestedFilename();
    }
    asistente::Preguntar(
        perfil_, kInstrucciones, pregunta, /*json=*/true,
        base::BindOnce(&Vigia::AlContestar, weak_factory_.GetWeakPtr(),
                       descarga->GetGuid(), ruta,
                       web ? web->GetWeakPtr()
                           : base::WeakPtr<content::WebContents>()));
  }

  void AlContestar(const std::string& guid,
                   const base::FilePath& ruta,
                   base::WeakPtr<content::WebContents> web,
                   asistente::Respuesta respuesta) {
    if (respuesta.fallo != asistente::Fallo::kNinguno) {
      return;
    }
    std::optional<base::Value> json = base::JSONReader::Read(
        respuesta.texto, base::JSON_PARSE_CHROMIUM_EXTENSIONS);
    const std::string* nombre =
        json && json->is_dict() ? json->GetDict().FindString("nombre")
                                : nullptr;
    if (!nombre) {
      return;
    }
    const std::u16string limpio = NombreLimpio(base::UTF8ToUTF16(*nombre));
    if (limpio.empty() ||
        base::FilePath::FromUTF16Unsafe(limpio) ==
            ruta.BaseName().RemoveExtension()) {
      return;
    }
    BrowserView* ventana = VentanaPara(perfil_, web.get());
    if (!ventana || !ventana->GetWidget()) {
      return;
    }
    Avisador::Get().Mostrar(ventana, perfil_, guid, ruta, limpio);
  }

  raw_ptr<Profile> perfil_;
  std::set<raw_ptr<download::DownloadItem>> mirando_;
  base::WeakPtrFactory<Vigia> weak_factory_{this};
};

}  // namespace

void Vigilar(Profile* perfil) {
  if (!perfil || perfil->IsOffTheRecord() ||
      Vigia::Vigilados().contains(perfil)) {
    return;
  }
  Vigia::Vigilados().insert(perfil);
  // Se borra sola cuando se va el gestor de descargas.
  new Vigia(perfil);
}

}  // namespace rumba::descargas
