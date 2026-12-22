#include "rumba/asistente/ollama/ollama.h"

#include <algorithm>
#include <optional>

#include "base/command_line.h"
#include "base/functional/bind.h"
#include "base/functional/callback_helpers.h"
#include "base/json/json_reader.h"
#include "base/json/json_writer.h"
#include "base/path_service.h"
#include "base/strings/strcat.h"
#include "base/strings/string_number_conversions.h"
#include "base/strings/string_split.h"
#include "base/strings/string_util.h"
#include "base/task/sequenced_task_runner.h"
#include "base/task/thread_pool.h"
#include "base/values.h"
#include "build/build_config.h"
#include "chrome/browser/browser_process.h"
#include "chrome/common/chrome_paths.h"
#include "net/base/load_flags.h"
#include "net/http/http_request_headers.h"
#include "net/http/http_response_headers.h"
#include "net/traffic_annotation/network_traffic_annotation.h"
#include "rumba/asistente/conexion.h"
#include "rumba/asistente/ollama/buildflags.h"
#include "rumba/asistente/ollama/version.h"
#include "services/network/public/cpp/resource_request.h"
#include "services/network/public/cpp/shared_url_loader_factory.h"
#include "services/network/public/cpp/simple_url_loader.h"
#include "services/network/public/mojom/fetch_api.mojom.h"
#include "services/network/public/mojom/url_response_head.mojom.h"
#include "url/gurl.h"

#if BUILDFLAG(IS_WIN)
#include "base/win/windows_version.h"
#endif

namespace rumba::asistente {
namespace {

// Un puerto propio: el 11434 queda para el Ollama que instale el usuario.
constexpr char kDireccion[] = "127.0.0.1:41434";
constexpr char kBase[] = "http://127.0.0.1:41434";
constexpr char kDireccionSuya[] = "127.0.0.1:11434";
constexpr char kBaseSuya[] = "http://localhost:11434";

// Lo que ocupa el programa fuera del archivo, por lo alto.
#if BUILDFLAG(IS_MAC)
constexpr int64_t kEspacioPrograma = 1'000'000'000;
#else
constexpr int64_t kEspacioPrograma = 5'000'000'000;
#endif
// Margen para no llenar el disco.
constexpr int64_t kMargen = 1'000'000'000;

constexpr int kMaximoFallos = 6;

constexpr net::NetworkTrafficAnnotationTag kAnotacion =
    net::DefineNetworkTrafficAnnotation("rumba_ollama", R"(
        semantics {
          sender: "Rumba assistant"
          description:
            "Downloads Ollama, the program that runs AI models on this "
            "computer, from its official release page."
          trigger: "The user presses the button to set up Ollama."
          data: "None."
          destination: OTHER
          destination_other: "github.com"
        }
        policy {
          cookies_allowed: NO
          setting: "It only happens when the user asks for it."
          policy_exception_justification: "Not implemented."
        })");

Paquete PaqueteDeEsteEquipo() {
#if BUILDFLAG(RUMBA_OLLAMA_PRUEBAS)
  static const base::NoDestructor<std::vector<std::string>> prueba([] {
    // dirección,bytes,sha256
    return base::SplitString(
        base::CommandLine::ForCurrentProcess()->GetSwitchValueASCII(
            "rumba-ollama-prueba"),
        ",", base::TRIM_WHITESPACE, base::SPLIT_WANT_NONEMPTY);
  }());
  int64_t bytes = 0;
  if (prueba->size() == 3 && base::StringToInt64((*prueba)[1], &bytes)) {
    return {(*prueba)[0].c_str(), bytes, (*prueba)[2].c_str()};
  }
#endif
#if BUILDFLAG(IS_WIN)
  if (base::win::OSInfo::GetArchitecture() ==
          base::win::OSInfo::ARM64_ARCHITECTURE ||
      base::win::OSInfo::GetInstance()->IsWowAMD64OnARM64()) {
    return kPaqueteArm64;
  }
#endif
#if BUILDFLAG(IS_MAC)
  return kPaqueteMac;
#else
  return kPaqueteX64;
#endif
}

base::FilePath Carpeta() {
  base::FilePath datos;
  base::PathService::Get(chrome::DIR_USER_DATA, &datos);
  return datos.AppendASCII("Ollama");
}

// Pregunta si hay un Ollama contestando ahí.
void EstaEnMarcha(const std::string& base,
                  base::OnceCallback<void(bool)> listo) {
  struct Prueba {
    std::unique_ptr<Conexion> conexion;
    std::string cuerpo;
    base::OnceCallback<void(bool)> listo;
  };
  // Se destruye al contestar.
  auto* const prueba = new Prueba;
  prueba->listo = std::move(listo);
  prueba->conexion = std::make_unique<Conexion>(
      g_browser_process->shared_url_loader_factory(), base, "/api/version",
      std::string(), std::string(),
      base::BindRepeating(
          [](Prueba* p, const std::string& lineas) { p->cuerpo += lineas; },
          base::Unretained(prueba)),
      base::BindOnce(
          [](Prueba* p, int estado) {
            const bool bien =
                estado == 200 && p->cuerpo.find("\"version\"") !=
                                     std::string::npos;
            base::OnceCallback<void(bool)> listo = std::move(p->listo);
            base::SequencedTaskRunner::GetCurrentDefault()->DeleteSoon(
                FROM_HERE, p);
            std::move(listo).Run(bien);
          },
          base::Unretained(prueba)));
}

constexpr base::TaskTraits kEnDisco = {
    base::MayBlock(), base::TaskPriority::USER_VISIBLE,
    base::TaskShutdownBehavior::CONTINUE_ON_SHUTDOWN};

}  // namespace

// static
Ollama& Ollama::Unico() {
  static base::NoDestructor<Ollama> unico;
  return *unico;
}

Ollama::Ollama() : carpeta_(Carpeta()) {}
Ollama::~Ollama() = default;

// static
bool Ollama::Disponible() {
  return BUILDFLAG(IS_WIN) || BUILDFLAG(IS_MAC);
}

// static
bool Ollama::EsNuestro(const std::string& url) {
  return GURL(url).DeprecatedGetOriginAsURL() == GURL(kBase);
}

// static
int64_t Ollama::BytesPrograma() {
  return PaqueteDeEsteEquipo().bytes;
}

base::CallbackListSubscription Ollama::AlCambiar(base::RepeatingClosure aviso) {
  return avisos_.Add(std::move(aviso));
}

void Ollama::Mirar(base::OnceCallback<void(const Equipo&)> listo) {
  base::ThreadPool::PostTaskAndReplyWithResult(
      FROM_HERE, kEnDisco, base::BindOnce(&MirarEquipo, carpeta_),
      base::BindOnce(
          [](base::OnceCallback<void(const Equipo&)> listo, Equipo equipo) {
            std::move(listo).Run(equipo);
          },
          std::move(listo)));
}

bool Ollama::Ocupado() const {
  return estado_.fase != Fase::kNada && estado_.fase != Fase::kListo &&
         estado_.fase != Fase::kError;
}

void Ollama::Poner(Fase fase) {
  estado_.fase = fase;
  estado_.hecho = 0;
  estado_.total = 0;
  Avisar();
}

void Ollama::Fallar(const std::string& error, const std::string& detalle) {
  Cancelar();
  estado_.error = error;
  estado_.detalle = detalle;
  Poner(Fase::kError);
}

void Ollama::Avisar() {
  aviso_pendiente_.Stop();
  avisos_.Notify();
}

// --- Preparar ---

void Ollama::Preparar(const std::string& modelo, AlPreparar listo) {
  if (Ocupado() || !Disponible()) {
    return;
  }
  // Solo los de la lista: la página no puede pedir otra cosa.
  const base::span<const Modelo> modelos = Modelos();
  if (!std::ranges::any_of(modelos,
                           [&](const Modelo& m) { return m.id == modelo; })) {
    return;
  }
  estado_ = Estado();
  estado_.modelo = modelo;
  al_preparar_ = std::move(listo);
  fallos_ = 0;
  partes_.clear();
  Poner(Fase::kPreparando);
  Mirar(base::BindOnce(&Ollama::AlMirar, pasos_.GetWeakPtr()));
}

void Ollama::Cancelar() {
  pasos_.InvalidateWeakPtrs();
  if (parada_) {
    parada_->data.Set();
    parada_.reset();
  }
  cargador_.reset();
  descarga_.Reset();
  peticion_modelo_.reset();
  sin_datos_.Stop();
  espera_.Stop();
  al_preparar_.Reset();
  estado_ = Estado();
  Avisar();
}

void Ollama::AlMirar(const Equipo& equipo) {
  if (equipo.al_dia) {
    PonerEnMarcha(kBase);
  } else if (!equipo.nuestro.empty()) {
    // Hay versión nueva.
    EmpezarDescarga(equipo);
  } else {
    EstaEnMarcha(kBaseSuya, base::BindOnce(&Ollama::AlBuscarElSuyo,
                                           pasos_.GetWeakPtr(), equipo));
  }
}

void Ollama::AlBuscarElSuyo(const Equipo& equipo, bool en_marcha) {
  if (en_marcha) {
    base_ = kBaseSuya;
    PedirModelo();
  } else if (!equipo.suyo.empty()) {
    PonerEnMarcha(kBaseSuya);
  } else {
    EmpezarDescarga(equipo);
  }
}

void Ollama::EmpezarDescarga(const Equipo& equipo) {
  int64_t necesario =
      BytesPrograma() - equipo.a_medias + kEspacioPrograma + kMargen;
  if (equipo.nuestro.empty()) {
    for (const Modelo& m : Modelos()) {
      if (m.id == estado_.modelo) {
        necesario += m.bytes;
      }
    }
  }
  if (equipo.libre < necesario) {
    Fallar("espacio");
    estado_.hecho = equipo.libre;
    estado_.total = necesario;
    Avisar();
    return;
  }
  Poner(Fase::kDescargando);
  estado_.hecho = equipo.a_medias;
  estado_.total = BytesPrograma();
  Avisar();
  descarga_ = base::SequenceBound<Descarga>(
      base::ThreadPool::CreateSequencedTaskRunner(kEnDisco),
      RutaDescarga(carpeta_));
  descarga_.AsyncCall(&Descarga::Abrir)
      .Then(base::BindOnce(&Ollama::AlAbrirDescarga, pasos_.GetWeakPtr()));
}

void Ollama::AlAbrirDescarga(std::optional<int64_t> bytes) {
  if (!bytes) {
    Fallar("extraer");
    return;
  }
  estado_.hecho = *bytes;
  if (*bytes >= estado_.total) {
    // Ya estaba entera. Si sobra algo, la huella no coincidirá y se borra.
    Comprobar();
  } else {
    Pedir();
  }
}

void Ollama::Pedir() {
  auto peticion = std::make_unique<network::ResourceRequest>();
  peticion->url = GURL(PaqueteDeEsteEquipo().url);
  peticion->credentials_mode = network::mojom::CredentialsMode::kOmit;
  peticion->load_flags = net::LOAD_DISABLE_CACHE;
  sigue_ = estado_.hecho > 0;
  primer_trozo_ = true;
  if (sigue_) {
    peticion->headers.SetHeader(
        net::HttpRequestHeaders::kRange,
        base::StrCat({"bytes=", base::NumberToString(estado_.hecho), "-"}));
  }
  cargador_ = network::SimpleURLLoader::Create(std::move(peticion), kAnotacion);
  cargador_->DownloadAsStream(
      g_browser_process->shared_url_loader_factory().get(), this);
  sin_datos_.Start(FROM_HERE, base::Seconds(60), this, &Ollama::Reintentar);
}

void Ollama::OnDataReceived(std::string_view datos, base::OnceClosure seguir) {
  sin_datos_.Stop();
  if (std::exchange(primer_trozo_, false) && sigue_ &&
      cargador_->ResponseInfo()->headers->response_code() != 206) {
    // Lo manda desde el principio.
    estado_.hecho = 0;
    descarga_.AsyncCall(base::IgnoreResult(&Descarga::Reiniciar));
  }
  if (estado_.hecho + static_cast<int64_t>(datos.size()) > estado_.total) {
    // No es lo que se esperaba: que no se quede a medias para la próxima.
    descarga_.AsyncCall(base::IgnoreResult(&Descarga::Reiniciar));
    Fallar("verificacion");
    return;
  }
  fallos_ = 0;
  descarga_.AsyncCall(&Descarga::Escribir)
      .WithArgs(std::string(datos))
      .Then(base::BindOnce(&Ollama::AlEscribir, pasos_.GetWeakPtr(),
                           std::move(seguir)));
  estado_.hecho += datos.size();
  if (!aviso_pendiente_.IsRunning()) {
    aviso_pendiente_.Start(FROM_HERE, base::Milliseconds(300), this,
                           &Ollama::Avisar);
  }
}

void Ollama::AlEscribir(base::OnceClosure seguir, bool bien) {
  if (!bien) {
    Fallar("extraer");
    return;
  }
  sin_datos_.Start(FROM_HERE, base::Seconds(60), this, &Ollama::Reintentar);
  std::move(seguir).Run();
}

void Ollama::OnComplete(bool bien) {
  sin_datos_.Stop();
  if (estado_.hecho == estado_.total) {
    cargador_.reset();
    Comprobar();
  } else {
    Reintentar();
  }
}

void Ollama::OnRetry(base::OnceClosure empezar) {
  // Los reintentos son cosa nuestra, para seguir desde donde iba.
}

void Ollama::Reintentar() {
  cargador_.reset();
  if (++fallos_ > kMaximoFallos) {
    Fallar("red");
    return;
  }
  espera_.Start(FROM_HERE, base::Seconds(1 << fallos_), this, &Ollama::Pedir);
}

void Ollama::Comprobar() {
  Poner(Fase::kPreparando);
  const Paquete paquete = PaqueteDeEsteEquipo();
  descarga_.AsyncCall(&Descarga::Comprobar)
      .WithArgs(paquete.bytes, std::string(paquete.sha256))
      .Then(base::BindOnce(&Ollama::AlComprobarHuella, pasos_.GetWeakPtr()));
}

void Ollama::AlComprobarHuella(bool bien) {
  descarga_.Reset();
  if (!bien) {
    Fallar("verificacion");
    return;
  }
  // Puede estar en marcha la versión de antes.
  servidor_ = Servidor();
  parada_ = base::MakeRefCounted<Parada>();
  base::ThreadPool::PostTaskAndReplyWithResult(
      FROM_HERE, kEnDisco, base::BindOnce(&Extraer, carpeta_, parada_),
      base::BindOnce(&Ollama::AlExtraer, pasos_.GetWeakPtr()));
}

void Ollama::AlExtraer(bool bien) {
  parada_.reset();
  if (!bien) {
    Fallar("extraer");
    return;
  }
  PonerEnMarcha(kBase);
}

void Ollama::PonerEnMarcha(const std::string& base) {
  base_ = base;
  Poner(Fase::kArrancando);
  Levantar(base, base::BindOnce(&Ollama::AlPonerEnMarcha, pasos_.GetWeakPtr()));
}

void Ollama::AlPonerEnMarcha(bool bien) {
  if (bien) {
    fallos_ = 0;
    PedirModelo();
  } else {
    Fallar("arranque");
  }
}

void Ollama::PedirModelo() {
  if (estado_.fase != Fase::kModelo) {
    Poner(Fase::kModelo);
  }
  modelo_listo_ = false;
  error_modelo_.clear();
  peticion_modelo_ = std::make_unique<Conexion>(
      g_browser_process->shared_url_loader_factory(), base_, "/api/pull",
      std::string(),
      base::WriteJson(base::DictValue()
                          .Set("model", estado_.modelo)
                          .Set("stream", true))
          .value_or(std::string()),
      // Solo existen mientras existe la petición, que es de este objeto.
      base::BindRepeating(&Ollama::AlLlegarModelo, base::Unretained(this)),
      base::BindOnce(&Ollama::AlAcabarModelo, base::Unretained(this)),
      /*larga=*/true);
}

void Ollama::AlLlegarModelo(const std::string& lineas) {
  for (std::string_view linea : base::SplitStringPiece(
           lineas, "\n", base::TRIM_WHITESPACE, base::SPLIT_WANT_NONEMPTY)) {
    const std::optional<base::DictValue> datos =
        base::JSONReader::ReadDict(linea, base::JSON_PARSE_RFC);
    if (!datos) {
      continue;
    }
    if (const std::string* error = datos->FindString("error")) {
      error_modelo_ = *error;
    }
    const std::string* const estado = datos->FindString("status");
    if (estado && *estado == "success") {
      modelo_listo_ = true;
    }
    const std::string* const parte = datos->FindString("digest");
    if (parte) {
      // Los números grandes llegan como decimales. Al reintentar, sigue desde
      // donde iba: no se vuelve atrás.
      auto& [hecho, total] = partes_[*parte];
      hecho = std::max(
          hecho,
          static_cast<int64_t>(datos->FindDouble("completed").value_or(0)));
      total = static_cast<int64_t>(datos->FindDouble("total").value_or(0));
    }
  }
  int64_t hecho = 0;
  int64_t total = 0;
  for (const auto& [parte, cuenta] : partes_) {
    hecho += cuenta.first;
    total += cuenta.second;
  }
  if (hecho > estado_.hecho) {
    fallos_ = 0;
  }
  estado_.hecho = hecho;
  estado_.total = total;
  if (!aviso_pendiente_.IsRunning()) {
    aviso_pendiente_.Start(FROM_HERE, base::Milliseconds(300), this,
                           &Ollama::Avisar);
  }
}

void Ollama::AlAcabarModelo(int estado) {
  peticion_modelo_.reset();
  if (modelo_listo_) {
    // Los otros de la lista ya no se usan: fuera, que ocupan gigas. Si no
    // estaban, Ollama contesta que no existen y no pasa nada. Solo en el de
    // Rumba: en el Ollama del usuario no se toca nada suyo.
    borrados_.clear();
    const bool nuestro = base_ == kBase;
    for (const Modelo& m : Modelos()) {
      if (nuestro && m.id != estado_.modelo) {
        borrados_.push_back(std::make_unique<Conexion>(
            g_browser_process->shared_url_loader_factory(), base_,
            "/api/delete", std::string(),
            base::WriteJson(base::DictValue().Set("model", m.id))
                .value_or(std::string()),
            base::DoNothing(), base::DoNothing()));
      }
    }
    // Y los que había de antes en la lista, como el de 14B.
    for (const char* viejo : {"ministral-3:14b"}) {
      if (!nuestro) {
        break;
      }
      borrados_.push_back(std::make_unique<Conexion>(
          g_browser_process->shared_url_loader_factory(), base_, "/api/delete",
          std::string(),
          base::WriteJson(base::DictValue().Set("model", viejo))
              .value_or(std::string()),
          base::DoNothing(), base::DoNothing()));
    }
    AlPreparar listo = std::move(al_preparar_);
    if (listo) {
      std::move(listo).Run(base::StrCat({base_, "/v1"}));
    }
    Poner(Fase::kListo);
    return;
  }
  // Ollama guarda lo que lleva: al volver a pedirlo sigue desde ahí.
  if (++fallos_ > 3) {
    Fallar("modelo", error_modelo_);
    return;
  }
  espera_.Start(FROM_HERE, base::Seconds(1 << fallos_), this,
                &Ollama::PedirModelo);
}

void Ollama::Quitar() {
  if (estado_.fase == Fase::kQuitando) {
    return;
  }
  Cancelar();
  servidor_ = Servidor();
  Poner(Fase::kQuitando);
  base::ThreadPool::PostTaskAndReplyWithResult(
      FROM_HERE, kEnDisco, base::BindOnce(&Borrar, carpeta_),
      base::BindOnce(
          [](base::WeakPtr<Ollama> yo, bool bien) {
            if (!yo) {
              return;
            }
            if (bien) {
              yo->Poner(Fase::kNada);
            } else {
              yo->Fallar("borrar");
            }
          },
          pasos_.GetWeakPtr()));
}

// --- El servidor ---

void Ollama::Arrancar(const std::string& url, base::OnceClosure listo) {
  const GURL origen = GURL(url).DeprecatedGetOriginAsURL();
  std::string base;
  if (origen == GURL(kBase)) {
    base = kBase;
  } else if (origen == GURL(kBaseSuya)) {
    base = kBaseSuya;
  }
  if (base.empty() || !Disponible()) {
    std::move(listo).Run();
    return;
  }
  Levantar(base, base::IgnoreArgs<bool>(std::move(listo)));
}

void Ollama::Levantar(const std::string& base, AlComprobar listo) {
  if (!levantando_.empty()) {
    if (levantando_ == base) {
      esperan_.push_back(std::move(listo));
    } else {
      std::move(listo).Run(false);
    }
    return;
  }
  levantando_ = base;
  esperan_.push_back(std::move(listo));
  EstaEnMarcha(base, base::BindOnce(&Ollama::AlVerSiEstaba,
                                    weak_factory_.GetWeakPtr()));
}

void Ollama::AlVerSiEstaba(bool en_marcha) {
  if (en_marcha) {
    Levantado(true);
    return;
  }
  Mirar(
      base::BindOnce(&Ollama::AlBuscarPrograma, weak_factory_.GetWeakPtr()));
}

void Ollama::AlBuscarPrograma(const Equipo& equipo) {
  const bool nuestro = levantando_ == kBase;
  const base::FilePath& programa = nuestro ? equipo.nuestro : equipo.suyo;
  // Si se está cambiando o quitando, sus archivos no se tocan.
  if (programa.empty() || estado_.fase == Fase::kQuitando ||
      estado_.fase == Fase::kPreparando) {
    Levantado(false);
    return;
  }
  servidor_ = Servidor();
  base::ThreadPool::PostTaskAndReplyWithResult(
      FROM_HERE, kEnDisco,
      base::BindOnce(&Lanzar, programa, nuestro ? kDireccion : kDireccionSuya,
                     nuestro ? RutaModelos(carpeta_) : base::FilePath(),
                     ContextoPara(equipo.grafica)),
      base::BindOnce(&Ollama::AlLanzar, weak_factory_.GetWeakPtr()));
}

void Ollama::AlLanzar(Servidor servidor) {
  servidor_ = std::move(servidor);
  // La primera vez, el antivirus lo mira entero antes de dejarlo empezar.
  limite_ = base::TimeTicks::Now() + base::Seconds(90);
  Sondear();
}

void Ollama::Sondear() {
  EstaEnMarcha(levantando_,
               base::BindOnce(&Ollama::AlSondear, weak_factory_.GetWeakPtr()));
}

void Ollama::AlSondear(bool en_marcha) {
  if (en_marcha) {
    Levantado(true);
  } else if (!servidor_.Vivo() || base::TimeTicks::Now() > limite_) {
    servidor_ = Servidor();
    Levantado(false);
  } else {
    sondeo_.Start(FROM_HERE, base::Milliseconds(300), this, &Ollama::Sondear);
  }
}

void Ollama::Levantado(bool bien) {
  levantando_.clear();
  for (AlComprobar& listo : std::exchange(esperan_, {})) {
    std::move(listo).Run(bien);
  }
}

}  // namespace rumba::asistente
