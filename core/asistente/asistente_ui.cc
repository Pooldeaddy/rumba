#include "rumba/asistente/asistente_ui.h"

#include <optional>
#include <utility>
#include <vector>

#include "base/base64.h"
#include "base/callback_list.h"
#include "base/functional/bind.h"
#include "base/functional/callback_helpers.h"
#include "base/json/json_writer.h"
#include "base/memory/raw_ptr.h"
#include "base/memory/weak_ptr.h"
#include "base/strings/string_util.h"
#include "base/strings/utf_string_conversions.h"
#include "base/values.h"
#include "chrome/browser/browser_process.h"
#include "chrome/browser/profiles/profile.h"
#include "chrome/browser/ui/browser_window/public/browser_window_interface.h"
#include "chrome/browser/ui/navigator/browser_navigator.h"
#include "chrome/browser/ui/navigator/browser_navigator_params.h"
#include "chrome/browser/ui/tabs/tab_strip_model.h"
#include "chrome/browser/ui/webui/webui_embedding_context.h"
#include "components/os_crypt/async/browser/os_crypt_async.h"
#include "components/os_crypt/async/common/encryptor.h"
#include "components/prefs/pref_service.h"
#include "components/tabs/public/tab_interface.h"
#include "content/public/browser/storage_partition.h"
#include "content/public/browser/web_contents.h"
#include "content/public/browser/web_contents_observer.h"
#include "content/public/browser/web_ui.h"
#include "content/public/browser/web_ui_data_source.h"
#include "content/public/common/url_constants.h"
#include "mojo/public/cpp/bindings/callback_helpers.h"
#include "mojo/public/cpp/bindings/remote.h"
#include "net/base/url_util.h"
#include "rumba/asistente/ajustes.h"
#include "rumba/asistente/conexion.h"
#include "rumba/asistente/ollama/ollama.h"
#include "rumba/asistente/pagina.h"
#include "rumba/biblioteca/abrir.h"
#include "rumba/grit/rumba_paginas_resources.h"
#include "rumba/grit/rumba_paginas_resources_map.h"
#include "rumba/notas/notas.h"
#include "services/network/public/cpp/shared_url_loader_factory.h"
#include "ui/base/mojom/window_open_disposition.mojom.h"
#include "ui/base/page_transition_types.h"
#include "ui/webui/webui_util.h"
#include "url/gurl.h"

namespace rumba {

namespace mojom = asistente::mojom;

namespace {

constexpr char kMotorOllama[] = "ollama";

std::string Texto(const base::DictValue& datos, const char* clave) {
  const std::string* texto = datos.FindString(clave);
  return texto ? *texto : std::string();
}

mojom::EstadoOllamaPtr EstadoOllama() {
  using Fase = asistente::Ollama::Fase;
  using FaseMojo = mojom::FaseOllama;
  const asistente::Ollama::Estado& e = asistente::Ollama::Unico().estado();
  FaseMojo fase = FaseMojo::kNada;
  switch (e.fase) {
    case Fase::kNada:
      break;
    case Fase::kDescargando:
      fase = FaseMojo::kDescargando;
      break;
    case Fase::kPreparando:
      fase = FaseMojo::kPreparando;
      break;
    case Fase::kArrancando:
      fase = FaseMojo::kArrancando;
      break;
    case Fase::kModelo:
      fase = FaseMojo::kModelo;
      break;
    case Fase::kQuitando:
      fase = FaseMojo::kQuitando;
      break;
    case Fase::kListo:
      fase = FaseMojo::kListo;
      break;
    case Fase::kError:
      fase = FaseMojo::kError;
      break;
  }
  return mojom::EstadoOllama::New(fase, e.error, e.detalle, e.hecho, e.total,
                                  e.modelo);
}

}  // namespace

class AsistenteHandler : public mojom::PageHandler,
                         public content::WebContentsObserver {
 public:
  AsistenteHandler(AsistenteUI* ui,
                   content::WebContents* panel,
                   mojo::PendingRemote<mojom::Page> page,
                   mojo::PendingReceiver<mojom::PageHandler> receiver)
      : ui_(ui),
        panel_(panel),
        page_(std::move(page)),
        receiver_(this, std::move(receiver)) {
    if (BrowserWindowInterface* ventana = Ventana()) {
      aviso_pestana_ = ventana->RegisterActiveTabDidChange(base::BindRepeating(
          &AsistenteHandler::AlCambiarPestana, base::Unretained(this)));
      AlCambiarPestana(ventana);
    }
    aviso_ollama_ = asistente::Ollama::Unico().AlCambiar(base::BindRepeating(
        [](AsistenteHandler* yo) { yo->page_->CambioOllama(EstadoOllama()); },
        base::Unretained(this)));
  }
  AsistenteHandler(const AsistenteHandler&) = delete;
  AsistenteHandler& operator=(const AsistenteHandler&) = delete;
  ~AsistenteHandler() override = default;

  void Ordenar(const std::string& orden) { page_->Orden(orden); }

  // mojom::PageHandler:
  void Lista() override {
    ui_->PonerLista();
    if (ui_->embedder()) {
      ui_->embedder()->ShowUI();
    }
    Calentar();
  }

  // Con un modelo en este equipo, lo carga ya, mientras se escribe la
  // pregunta: cargarlo lleva unos segundos. Pide una sola letra. A los de la
  // nube no se les manda nada que no haya pedido el usuario.
  void Calentar() {
    PrefService* const p = Preferencias();
    if (!p) {
      return;
    }
    const std::string id = asistente::MotorElegido(p);
    const std::optional<asistente::Motor> motor =
        asistente::MotorPorId(p, id);
    if (!motor || motor->modelo.empty() || !net::IsLocalhost(GURL(motor->url))) {
      return;
    }
    Conectar(id, "/chat/completions",
             base::WriteJson(
                 base::DictValue()
                     .Set("model", motor->modelo)
                     .Set("max_tokens", 1)
                     .Set("messages",
                          base::ListValue().Append(base::DictValue()
                                                       .Set("role", "user")
                                                       .Set("content", "."))))
                 .value_or(std::string()),
             base::DoNothing(), base::DoNothing(), &calentar_,
             &turno_calentar_);
  }

  void ObtenerAjustes(ObtenerAjustesCallback callback) override {
    auto ajustes = mojom::Ajustes::New();
    if (PrefService* p = Preferencias()) {
      for (const asistente::Motor& m : asistente::Motores(p)) {
        ajustes->motores.push_back(
            mojom::Motor::New(m.id, m.url, m.modelo, !m.clave.empty()));
      }
      ajustes->elegido = asistente::MotorElegido(p);
    }
    std::move(callback).Run(std::move(ajustes));
  }

  void GuardarMotor(const std::string& id,
                    const std::string& url,
                    const std::string& modelo,
                    const std::optional<std::string>& clave,
                    GuardarMotorCallback callback) override {
    PrefService* const p = Preferencias();
    const std::string base(base::TrimString(url, " /", base::TRIM_ALL));
    if (!p || id.empty() || !asistente::DireccionSegura(GURL(base))) {
      std::move(callback).Run("direccion");
      return;
    }
    asistente::Motor motor{.id = id, .url = base, .modelo = modelo};
    const std::optional<asistente::Motor> antes = asistente::MotorPorId(p, id);
    // La clave guardada es para el servicio de antes: no se manda a otro.
    if (!clave && antes && GURL(antes->url).host() == GURL(base).host()) {
      motor.clave = antes->clave;
    }
    if (!clave || clave->empty()) {
      asistente::GuardarMotor(p, motor);
      std::move(callback).Run(std::string());
      return;
    }
    g_browser_process->os_crypt_async()->GetInstance(base::BindOnce(
        [](base::WeakPtr<AsistenteHandler> yo, asistente::Motor motor,
           const std::string& clave, GuardarMotorCallback callback,
           scoped_refptr<os_crypt_async::Encryptor> cifrador) {
          PrefService* const p = yo ? yo->Preferencias() : nullptr;
          std::string cifrada;
          if (!p || !cifrador->EncryptString(clave, &cifrada)) {
            std::move(callback).Run("cifrado");
            return;
          }
          motor.clave = base::Base64Encode(cifrada);
          asistente::GuardarMotor(p, motor);
          std::move(callback).Run(std::string());
        },
        weak_factory_.GetWeakPtr(), std::move(motor),
        std::string(base::TrimWhitespaceASCII(*clave, base::TRIM_ALL)),
        mojo::WrapCallbackWithDefaultInvokeIfNotRun(std::move(callback),
                                                    "cifrado")));
  }

  void BorrarMotor(const std::string& id) override {
    if (PrefService* p = Preferencias()) {
      asistente::BorrarMotor(p, id);
    }
  }

  void ElegirMotor(const std::string& id) override {
    if (PrefService* p = Preferencias()) {
      asistente::ElegirMotor(p, id);
    }
  }

  void PedirModelos(const std::string& id,
                    PedirModelosCallback callback) override {
    // Solo una petición a la vez: la anterior se contesta vacía.
    if (modelos_callback_) {
      std::move(modelos_callback_).Run(0, std::string());
    }
    modelos_callback_ = std::move(callback);
    modelos_cuerpo_.clear();
    Conectar(id, "/models", std::string(),
             base::BindRepeating(
                 [](AsistenteHandler* yo, const std::string& lineas) {
                   yo->modelos_cuerpo_ += lineas;
                 },
                 base::Unretained(this)),
             base::BindOnce(
                 [](AsistenteHandler* yo, int estado) {
                   if (yo->modelos_callback_) {
                     std::move(yo->modelos_callback_)
                         .Run(estado, std::move(yo->modelos_cuerpo_));
                   }
                 },
                 base::Unretained(this)),
             &modelos_, &turno_modelos_);
  }

  void ObtenerOllama(ObtenerOllamaCallback callback) override {
    asistente::Ollama::Unico().Mirar(base::BindOnce(
        [](ObtenerOllamaCallback callback, const asistente::Equipo& e) {
          auto equipo = mojom::EquipoOllama::New();
          equipo->disponible = asistente::Ollama::Disponible();
          for (const asistente::Modelo& m : asistente::Modelos()) {
            equipo->modelos.push_back(
                mojom::ModeloOllama::New(m.id, m.nombre, m.bytes));
          }
          equipo->recomendado = asistente::ModeloPara(e.grafica, e.memoria).id;
          equipo->bytes_programa =
              e.al_dia || (e.nuestro.empty() && !e.suyo.empty())
                  ? 0
                  : asistente::Ollama::BytesPrograma() - e.a_medias;
          equipo->ocupa = e.ocupa;
          equipo->a_medias = e.a_medias > 0;
          equipo->hay_version_nueva = !e.nuestro.empty() && !e.al_dia;
          equipo->contexto = asistente::ContextoPara(e.grafica);
          std::move(callback).Run(std::move(equipo), EstadoOllama());
        },
        mojo::WrapCallbackWithDefaultInvokeIfNotRun(
            std::move(callback), mojom::EquipoOllama::New(), EstadoOllama())));
  }

  void PrepararOllama(const std::string& modelo) override {
    Profile* const perfil = Perfil();
    if (!perfil) {
      return;
    }
    // Puede acabar mucho después, con el panel o la ventana cerrados.
    asistente::Ollama::Unico().Preparar(
        modelo, base::BindOnce(
                    [](base::WeakPtr<Profile> perfil, const std::string& modelo,
                       const std::string& url) {
                      if (!perfil) {
                        return;
                      }
                      asistente::GuardarMotor(
                          perfil->GetPrefs(),
                          {.id = kMotorOllama, .url = url, .modelo = modelo});
                      asistente::ElegirMotor(perfil->GetPrefs(), kMotorOllama);
                    },
                    perfil->GetWeakPtr(), modelo));
  }

  void CancelarOllama() override { asistente::Ollama::Unico().Cancelar(); }

  void QuitarOllama() override {
    if (PrefService* p = Preferencias()) {
      const std::optional<asistente::Motor> motor =
          asistente::MotorPorId(p, kMotorOllama);
      if (motor && asistente::Ollama::EsNuestro(motor->url)) {
        asistente::BorrarMotor(p, kMotorOllama);
      }
    }
    asistente::Ollama::Unico().Quitar();
  }

  void Preguntar(int32_t peticion,
                 const std::string& motor,
                 const std::string& cuerpo) override {
    const std::optional<asistente::Motor> m =
        Preferencias() ? asistente::MotorPorId(Preferencias(), motor)
                       : std::nullopt;
    Conectar(
        motor,
        m && asistente::Conexion::EsClaude(m->url) ? "/messages"
                                                   : "/chat/completions",
        cuerpo,
        base::BindRepeating(
            [](AsistenteHandler* yo, int32_t peticion,
               const std::string& lineas) {
              yo->page_->Trozo(peticion, lineas);
            },
            base::Unretained(this), peticion),
        base::BindOnce(
            [](AsistenteHandler* yo, int32_t peticion, int estado) {
              yo->page_->Fin(peticion, estado);
            },
            base::Unretained(this), peticion),
        &conversacion_, &turno_conversacion_);
  }

  void Cancelar() override {
    ++turno_conversacion_;
    conversacion_.reset();
  }

  void ObtenerResumen(ObtenerResumenCallback callback) override {
    std::move(callback).Run(Resumir());
  }

  void LeerPagina(LeerPaginaCallback callback) override {
    pagina_.Leer(
        web_contents(),
        base::BindOnce(
            [](LeerPaginaCallback callback, base::DictValue datos) {
              if (!datos.FindString("url")) {
                std::move(callback).Run(nullptr);
                return;
              }
              auto pagina = mojom::Pagina::New(
                  Texto(datos, "titulo"), Texto(datos, "url"),
                  Texto(datos, "seleccion"), Texto(datos, "texto"),
                  std::vector<mojom::ElementoPtr>());
              if (const base::ListValue* lista = datos.FindList("elementos")) {
                for (const base::Value& v : *lista) {
                  if (const base::DictValue* e = v.GetIfDict()) {
                    pagina->elementos.push_back(mojom::Elemento::New(
                        e->FindInt("id").value_or(0), Texto(*e, "tipo"),
                        Texto(*e, "texto")));
                  }
                }
              }
              std::move(callback).Run(std::move(pagina));
            },
            mojo::WrapCallbackWithDefaultInvokeIfNotRun(std::move(callback),
                                                        nullptr)));
  }

  void Pulsar(int32_t elemento, PulsarCallback callback) override {
    pagina_.Pulsar(web_contents(), elemento, Actuado(std::move(callback)));
  }

  void Escribir(int32_t elemento,
                const std::string& texto,
                bool enviar,
                EscribirCallback callback) override {
    pagina_.Escribir(web_contents(), elemento, texto, enviar,
                     Actuado(std::move(callback)));
  }

  void Desplazar(bool abajo, DesplazarCallback callback) override {
    pagina_.Desplazar(web_contents(), abajo, Actuado(std::move(callback)));
  }

  void AbrirDireccion(const std::string& direccion) override {
    const GURL url(direccion);
    BrowserWindowInterface* const ventana = Ventana();
    if (!ventana || !url.SchemeIsHTTPOrHTTPS()) {
      return;
    }
    NavigateParams params(ventana, url, ui::PAGE_TRANSITION_LINK);
    params.disposition = ui::mojom::WindowOpenDisposition::kNewForegroundTab;
    Navigate(&params);
  }

  void ObtenerPestanas(ObtenerPestanasCallback callback) override {
    std::vector<mojom::PestanaPtr> lista;
    if (BrowserWindowInterface* ventana = Ventana()) {
      // Las del espacio que se ve y los favoritos.
      TabStripModel* const modelo = ventana->GetTabStripModel();
      for (int i = 0; i < modelo->count(); ++i) {
        content::WebContents* const contenido = modelo->GetWebContentsAt(i);
        if (contenido->GetVisibleURL().SchemeIsHTTPOrHTTPS() &&
            (modelo->IsTabPinned(i) ||
             modelo->GetTabGroupForTab(i) == modelo->GetFocusedGroup())) {
          lista.push_back(
              mojom::Pestana::New(base::UTF16ToUTF8(contenido->GetTitle()),
                                  contenido->GetVisibleURL().spec()));
        }
      }
    }
    std::move(callback).Run(std::move(lista));
  }

  void GuardarNota(const std::string& titulo,
                   const std::string& texto,
                   const std::string& url) override {
    if (Profile* perfil = Perfil()) {
      notas::Guardar(perfil, {.titulo = titulo, .texto = texto, .url = url});
    }
  }

  void AbrirNotas() override {
    biblioteca::Abrir(Ventana(), biblioteca::kSeccionNotas);
  }

 private:
  using AlLlegar = asistente::Conexion::AlLlegar;
  using AlAcabar = asistente::Conexion::AlAcabar;

  // content::WebContentsObserver: la web de la pestaña activa.
  void PrimaryPageChanged(content::Page& page) override { Avisar(); }
  void TitleWasSet(content::NavigationEntry* entrada) override { Avisar(); }
  void DidStopLoading() override { Avisar(); }

  void AlCambiarPestana(BrowserWindowInterface* ventana) {
    tabs::TabInterface* const pestana = ventana->GetActiveTabInterface();
    Observe(pestana ? pestana->GetContents() : nullptr);
    Avisar();
  }

  void Avisar() { page_->CambioPagina(Resumir()); }

  mojom::ResumenPtr Resumir() {
    auto resumen = mojom::Resumen::New();
    if (content::WebContents* contenido = web_contents()) {
      resumen->titulo = base::UTF16ToUTF8(contenido->GetTitle());
      resumen->url = contenido->GetVisibleURL().spec();
      resumen->se_puede_leer = asistente::Pagina::SePuedeLeer(contenido);
    }
    return resumen;
  }

  asistente::Pagina::AlActuar Actuado(
      base::OnceCallback<void(const std::string&)> callback) {
    return base::BindOnce(
        [](base::WeakPtr<AsistenteHandler> yo,
           base::OnceCallback<void(const std::string&)> callback,
           base::DictValue datos) {
          const std::string* const abrir = datos.FindString("abrir");
          if (yo && abrir) {
            yo->AbrirDireccion(*abrir);
          }
          std::move(callback).Run(Texto(datos, "resultado"));
        },
        weak_factory_.GetWeakPtr(),
        mojo::WrapCallbackWithDefaultInvokeIfNotRun(
            std::move(callback), std::string("La página ha cambiado.")));
  }

  // Descifra la clave del motor y abre la conexión, que se guarda en
  // `destino`. `turno` sirve para descartar lo que se cancela o se sustituye
  // antes de conectar.
  void Conectar(const std::string& id,
                const std::string& ruta,
                const std::string& cuerpo,
                AlLlegar al_llegar,
                AlAcabar al_acabar,
                std::unique_ptr<asistente::Conexion>* destino,
                int* turno) {
    destino->reset();
    ++*turno;
    const std::optional<asistente::Motor> motor =
        Preferencias() ? asistente::MotorPorId(Preferencias(), id)
                       : std::nullopt;
    if (!motor || !asistente::DireccionSegura(GURL(motor->url))) {
      std::move(al_acabar).Run(0);
      return;
    }
    // `destino` y `turno` son miembros de este objeto, que el puntero débil
    // protege.
    auto conectar = base::BindOnce(
        &AsistenteHandler::ConectarConClave, weak_factory_.GetWeakPtr(),
        *motor, ruta, cuerpo, std::move(al_llegar), std::move(al_acabar),
        base::Unretained(destino), base::Unretained(turno), *turno);
    // Ollama solo está en marcha cuando hace falta.
    asistente::Ollama::Unico().Arrancar(
        motor->url, base::BindOnce(
                        [](decltype(conectar) conectar) {
                          g_browser_process->os_crypt_async()->GetInstance(
                              std::move(conectar));
                        },
                        std::move(conectar)));
  }

  void ConectarConClave(const asistente::Motor& motor,
                        const std::string& ruta,
                        const std::string& cuerpo,
                        AlLlegar al_llegar,
                        AlAcabar al_acabar,
                        std::unique_ptr<asistente::Conexion>* destino,
                        int* turno,
                        int mi_turno,
                        scoped_refptr<os_crypt_async::Encryptor> cifrador) {
    Profile* const perfil = Perfil();
    if (!perfil || *turno != mi_turno) {
      return;
    }
    std::string clave;
    std::string cifrada;
    if (!motor.clave.empty() &&
        (!base::Base64Decode(motor.clave, &cifrada) ||
         !cifrador->DecryptString(cifrada, &clave))) {
      // Como si el servicio la rechazara: hay que escribirla otra vez.
      std::move(al_acabar).Run(401);
      return;
    }
    *destino = std::make_unique<asistente::Conexion>(
        perfil->GetDefaultStoragePartition()
            ->GetURLLoaderFactoryForBrowserProcess(),
        motor.url, ruta, clave, cuerpo, std::move(al_llegar),
        std::move(al_acabar));
  }

  // La página del panel puede estar en un perfil interno de Chromium: el del
  // usuario es el de la ventana.
  BrowserWindowInterface* Ventana() {
    return webui::GetBrowserWindowInterface(panel_);
  }
  Profile* Perfil() {
    BrowserWindowInterface* const ventana = Ventana();
    return ventana && !ventana->GetProfile()->IsOffTheRecord()
               ? ventana->GetProfile()
               : nullptr;
  }
  PrefService* Preferencias() {
    Profile* const perfil = Perfil();
    return perfil ? perfil->GetPrefs() : nullptr;
  }

  // Dueño de este objeto.
  const raw_ptr<AsistenteUI> ui_;
  const raw_ptr<content::WebContents> panel_;
  mojo::Remote<mojom::Page> page_;
  mojo::Receiver<mojom::PageHandler> receiver_;
  base::CallbackListSubscription aviso_pestana_;
  base::CallbackListSubscription aviso_ollama_;
  asistente::Pagina pagina_;
  std::unique_ptr<asistente::Conexion> conversacion_;
  int turno_conversacion_ = 0;
  std::unique_ptr<asistente::Conexion> calentar_;
  int turno_calentar_ = 0;
  std::unique_ptr<asistente::Conexion> modelos_;
  int turno_modelos_ = 0;
  std::string modelos_cuerpo_;
  PedirModelosCallback modelos_callback_;
  base::WeakPtrFactory<AsistenteHandler> weak_factory_{this};
};

AsistenteUIConfig::AsistenteUIConfig()
    : DefaultTopChromeWebUIConfig(content::kChromeUIScheme, kAsistenteHost) {}

AsistenteUI::AsistenteUI(content::WebUI* web_ui)
    : TopChromeWebUIController(web_ui) {
  content::WebUIDataSource* source = content::WebUIDataSource::CreateAndAdd(
      Profile::FromWebUI(web_ui), kAsistenteHost);
  webui::SetupWebUIDataSource(source, kRumbaPaginasResources,
                              IDR_RUMBA_PAGINAS_ASISTENTE_HTML);
}

AsistenteUI::~AsistenteUI() = default;

void AsistenteUI::BindInterface(
    mojo::PendingReceiver<mojom::PageHandlerFactory> receiver) {
  page_factory_receiver_.reset();
  page_factory_receiver_.Bind(std::move(receiver));
}

void AsistenteUI::Ordenar(const std::string& orden) {
  if (handler_) {
    handler_->Ordenar(orden);
  } else {
    orden_pendiente_ = orden;
  }
}

void AsistenteUI::CreatePageHandler(
    mojo::PendingRemote<mojom::Page> page,
    mojo::PendingReceiver<mojom::PageHandler> receiver) {
  handler_ = std::make_unique<AsistenteHandler>(
      this, web_ui()->GetWebContents(), std::move(page), std::move(receiver));
  if (!orden_pendiente_.empty()) {
    handler_->Ordenar(std::exchange(orden_pendiente_, std::string()));
  }
}

WEB_UI_CONTROLLER_TYPE_IMPL(AsistenteUI)

}  // namespace rumba
