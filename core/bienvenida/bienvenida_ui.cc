#include "rumba/bienvenida/bienvenida_ui.h"

#include <string>
#include <utility>
#include <vector>

#include "base/command_line.h"
#include "base/functional/bind.h"
#include "base/memory/raw_ptr.h"
#include "base/memory/scoped_refptr.h"
#include "base/memory/weak_ptr.h"
#include "base/strings/string_util.h"
#include "base/strings/utf_string_conversions.h"
#include "base/task/sequenced_task_runner.h"
#include "base/task/thread_pool.h"
#include "build/build_config.h"
#include "chrome/browser/profiles/profile.h"
#include "chrome/browser/search_engine_choice/search_engine_choice_dialog_service.h"
#include "chrome/browser/search_engine_choice/search_engine_choice_dialog_service_factory.h"
#include "chrome/browser/shell_integration.h"
#include "chrome/browser/themes/theme_service.h"
#include "chrome/browser/themes/theme_service_factory.h"
#include "components/regional_capabilities/enums.h"
#include "components/search_engines/template_url.h"
#include "content/public/browser/navigation_controller.h"
#include "content/public/browser/web_contents.h"
#include "content/public/browser/web_ui.h"
#include "content/public/browser/web_ui_data_source.h"
#include "mojo/public/cpp/bindings/callback_helpers.h"
#include "mojo/public/cpp/bindings/receiver.h"
#include "rumba/grit/rumba_bienvenida_resources.h"
#include "rumba/importar_arc/aviso.h"
#include "rumba/importar_arc/lector_arc.h"
#include "rumba/grit/rumba_bienvenida_resources_map.h"
#include "ui/base/page_transition_types.h"
#include "ui/webui/webui_util.h"
#include "url/gurl.h"

namespace rumba {

namespace {

namespace mojom = bienvenida::mojom;
using EsquemaDeColor = ThemeService::BrowserColorScheme;

mojom::Tema ATema(EsquemaDeColor esquema) {
  switch (esquema) {
    case EsquemaDeColor::kLight:
      return mojom::Tema::kClaro;
    case EsquemaDeColor::kDark:
      return mojom::Tema::kOscuro;
    case EsquemaDeColor::kSystem:
      return mojom::Tema::kSistema;
  }
  return mojom::Tema::kSistema;
}

EsquemaDeColor AEsquema(mojom::Tema tema) {
  switch (tema) {
    case mojom::Tema::kClaro:
      return EsquemaDeColor::kLight;
    case mojom::Tema::kOscuro:
      return EsquemaDeColor::kDark;
    case mojom::Tema::kSistema:
      return EsquemaDeColor::kSystem;
  }
  return EsquemaDeColor::kSystem;
}

// «https://www.bing.com/search?q={searchTerms}» -> «bing.com». Si la URL es
// una plantilla (Google usa «{google:baseURL}»), se usa la palabra clave.
std::string DominioDe(const TemplateURL& buscador) {
  std::string dominio(GURL(buscador.url()).host());
  if (dominio.empty()) {
    dominio = base::UTF16ToUTF8(buscador.keyword());
  }
  if (base::StartsWith(dominio, "www.")) {
    dominio = dominio.substr(4);
  }
  return dominio;
}

// Logotipo de cada buscador de Chromium (prepopulate_id), con los nombres de
// third_party/search_engines_data/resources/definitions/prepopulated_engines.json.
std::string LogoDe(const TemplateURL& buscador) {
  if (base::EndsWith(base::UTF16ToUTF8(buscador.keyword()), "yahoo.co.jp")) {
    return "yahoo_jp";
  }
  switch (buscador.prepopulate_id()) {
    case 1: return "google";
    case 2: return "yahoo";
    case 3: return "bing";
    case 15: return "yandex";
    case 25: return "seznam";
    case 83: return "mailru";
    case 91: return "coccoc";
    case 92: return "duckduckgo";
    case 94: return "qwant";
    case 97: return "info";
    case 99: return "oceanhero";
    case 100: return "privacywall";
    case 101: return "ecosia";
    case 103: return "mojeek";
    case 104: return "panda";
    case 106: return "yep";
    case 107: return "nona";
    case 108: return "quendu";
    case 109: return "brave";
    case 110: return "karma";
    case 111: return "lilo";
    case 112: return "you";
    case 113: return "startpage";
    case 114: return "freespoke";
    case 115: return "kagi";
    case 116: return "yahoo_jp";
    case 117: return "perplexity";
    default: return std::string();
  }
}

class BienvenidaHandler : public mojom::PageHandler {
 public:
  BienvenidaHandler(mojo::PendingReceiver<mojom::PageHandler> receiver,
                    Profile* profile,
                    BienvenidaUI* ui)
      : receiver_(this, std::move(receiver)), profile_(profile), ui_(ui) {}
  BienvenidaHandler(const BienvenidaHandler&) = delete;
  BienvenidaHandler& operator=(const BienvenidaHandler&) = delete;
  ~BienvenidaHandler() override = default;

  // mojom::PageHandler:
  void ObtenerEstado(ObtenerEstadoCallback callback) override {
    // Primero, en segundo plano, si hay datos de Arc en el equipo.
    base::ThreadPool::PostTaskAndReplyWithResult(
        FROM_HERE, {base::MayBlock(), base::TaskPriority::USER_VISIBLE},
        base::BindOnce(&ResumirArc),
        base::BindOnce(&BienvenidaHandler::ComprobarPredeterminado,
                       weak_factory_.GetWeakPtr(), std::move(callback)));
  }

  void ElegirBuscador(int32_t id, ElegirBuscadorCallback callback) override {
    bool elegido = false;
    if (SearchEngineChoiceDialogService* servicio = ServicioDeEleccion()) {
      // NotifyChoiceMade exige que el id sea de la lista mostrada.
      for (const TemplateURL* buscador : servicio->GetSearchEngines()) {
        if (buscador->prepopulate_id() == id) {
          servicio->NotifyChoiceMade(
              id, /*save_guest_mode_selection=*/false,
              SearchEngineChoiceDialogService::EntryPoint::kFirstRunExperience);
          elegido = true;
          break;
        }
      }
    }
    std::move(callback).Run(elegido);
  }

  void ElegirTema(mojom::Tema tema) override {
    ThemeServiceFactory::GetForProfile(profile_)->SetBrowserColorScheme(
        AEsquema(tema));
  }

  void HacerPredeterminado(HacerPredeterminadoCallback callback) override {
    // Igual que arriba: Chromium puede descartar la respuesta sin llamarla.
    base::MakeRefCounted<shell_integration::DefaultBrowserWorker>()
        ->StartSetAsDefault(mojo::WrapCallbackWithDefaultInvokeIfNotRun(
            base::BindOnce(
                [](HacerPredeterminadoCallback callback,
                   shell_integration::DefaultWebClientState estado) {
                  std::move(callback).Run(estado ==
                                          shell_integration::IS_DEFAULT);
                },
                std::move(callback)),
            shell_integration::UNKNOWN_DEFAULT));
  }

  void ImportarArc() override { importar_arc::Pedir(profile_); }

  void Terminar() override { ui_->Terminar(); }

 private:
  // Servicio de la pantalla de elección, solo si este perfil puede elegir
  // buscador ahora mismo (no lo impide una política, una extensión, etc.).
  SearchEngineChoiceDialogService* ServicioDeEleccion() {
    SearchEngineChoiceDialogService* servicio =
        SearchEngineChoiceDialogServiceFactory::GetForProfile(profile_);
    if (!servicio ||
        servicio->ComputeProfileManagementFlowConditions() !=
            regional_capabilities::SearchEngineChoiceScreenConditions::
                kEligible) {
      return nullptr;
    }
    return servicio;
  }

  static mojom::ResumenArcPtr ResumirArc() {
    const base::FilePath carpeta = arc::BuscarCarpeta();
    if (carpeta.empty()) {
      return nullptr;
    }
    std::optional<arc::Datos> datos = arc::Leer(carpeta);
    if (!datos) {
      return nullptr;
    }
    const int extensiones = static_cast<int>(
        arc::LeerExtensiones(carpeta, arc::CarpetasDePerfiles(carpeta, *datos))
            .size());
    return mojom::ResumenArc::New(static_cast<int32_t>(datos->espacios.size()),
                                  datos->ContarFavoritos(),
                                  datos->ContarPestanas(), extensiones,
                                  datos->otros_perfiles);
  }

  void ComprobarPredeterminado(ObtenerEstadoCallback callback,
                               mojom::ResumenArcPtr arc) {
    // Saber si Rumba ya es el navegador predeterminado también es asíncrono.
    // Chromium descarta la respuesta si Windows no da un estado válido (pasa
    // en compilaciones sin instalar): entonces se responde «desconocido».
    base::MakeRefCounted<shell_integration::DefaultBrowserWorker>()
        ->StartCheckIsDefault(mojo::WrapCallbackWithDefaultInvokeIfNotRun(
            base::BindOnce(&BienvenidaHandler::ResponderEstado,
                           weak_factory_.GetWeakPtr(), std::move(callback),
                           std::move(arc)),
            shell_integration::UNKNOWN_DEFAULT));
  }

  void ResponderEstado(ObtenerEstadoCallback callback,
                       mojom::ResumenArcPtr arc,
                       shell_integration::DefaultWebClientState predeterminado) {
    auto estado = mojom::Estado::New();
    estado->arc = std::move(arc);
    if (SearchEngineChoiceDialogService* servicio = ServicioDeEleccion()) {
      for (const TemplateURL* buscador : servicio->GetSearchEngines()) {
        estado->buscadores.push_back(mojom::Buscador::New(
            buscador->prepopulate_id(),
            base::UTF16ToUTF8(buscador->short_name()), DominioDe(*buscador),
            LogoDe(*buscador)));
      }
    }
    estado->tema = ATema(
        ThemeServiceFactory::GetForProfile(profile_)->GetBrowserColorScheme());
    estado->ofrecer_predeterminado =
        predeterminado != shell_integration::IS_DEFAULT &&
        shell_integration::CanSetAsDefaultBrowser();
    estado->es_windows = BUILDFLAG(IS_WIN);
    std::move(callback).Run(std::move(estado));
  }

  mojo::Receiver<mojom::PageHandler> receiver_;
  const raw_ptr<Profile> profile_;
  // Dueña de este handler: siempre lo sobrevive.
  const raw_ptr<BienvenidaUI> ui_;
  base::WeakPtrFactory<BienvenidaHandler> weak_factory_{this};
};

}  // namespace

bool UsarBienvenidaPropia() {
  return !base::CommandLine::ForCurrentProcess()->HasSwitch(
      kInterruptorBienvenidaChromium);
}

BienvenidaUI::BienvenidaUI(content::WebUI* web_ui)
    : ui::MojoWebUIController(web_ui, /*enable_chrome_send=*/false) {
  content::WebUIDataSource* source = content::WebUIDataSource::CreateAndAdd(
      Profile::FromWebUI(web_ui), kBienvenidaHost);
  webui::SetupWebUIDataSource(source, kRumbaBienvenidaResources,
                              IDR_RUMBA_BIENVENIDA_BIENVENIDA_HTML);
}

BienvenidaUI::~BienvenidaUI() = default;

void BienvenidaUI::BindInterface(
    mojo::PendingReceiver<bienvenida::mojom::PageHandlerFactory> receiver) {
  page_factory_receiver_.reset();
  page_factory_receiver_.Bind(std::move(receiver));
}

void BienvenidaUI::CreatePageHandler(
    mojo::PendingReceiver<bienvenida::mojom::PageHandler> receiver) {
  page_handler_ = std::make_unique<BienvenidaHandler>(
      std::move(receiver), Profile::FromWebUI(web_ui()), this);
}

void BienvenidaUI::AlTerminar(base::OnceClosure al_terminar) {
  al_terminar_ = std::move(al_terminar);
}

void BienvenidaUI::Terminar() {
  if (al_terminar_) {
    // Terminar cierra la ventana del primer arranque y con ella esta página:
    // se hace después, fuera de la llamada que viene de la propia página.
    base::SequencedTaskRunner::GetCurrentDefault()->PostTask(
        FROM_HERE, std::move(al_terminar_));
    return;
  }
  web_ui()->GetWebContents()->GetController().LoadURL(
      GURL("chrome://newtab/"), content::Referrer(),
      ui::PAGE_TRANSITION_AUTO_TOPLEVEL, std::string());
}

WEB_UI_CONTROLLER_TYPE_IMPL(BienvenidaUI)

}  // namespace rumba
