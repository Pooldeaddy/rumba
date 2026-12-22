// Copyright 2026 Codingvibe. Rumba.

#include "rumba/escudos/actualizar_listas.h"

#include <memory>
#include <optional>
#include <string>
#include <utility>
#include <vector>

#include "base/command_line.h"
#include "base/files/file_util.h"
#include "base/functional/bind.h"
#include "base/json/json_reader.h"
#include "base/logging.h"
#include "base/no_destructor.h"
#include "base/path_service.h"
#include "base/strings/string_number_conversions.h"
#include "base/strings/string_util.h"
#include "base/task/thread_pool.h"
#include "base/timer/timer.h"
#include "base/values.h"
#include "base/version_info/version_info.h"
#include "build/build_config.h"
#include "chrome/browser/browser_process.h"
#include "chrome/common/chrome_paths.h"
#include "crypto/sha2.h"
#include "net/base/load_flags.h"
#include "net/traffic_annotation/network_traffic_annotation.h"
#include "rumba/actualizador/clave_cup.h"
#include "rumba/escudos/cosmetico.h"
#include "rumba/escudos/escudos.h"
#include "rumba/escudos/peligrosas.h"
#include "services/network/public/cpp/resource_request.h"
#include "services/network/public/cpp/shared_url_loader_factory.h"
#include "services/network/public/cpp/simple_url_loader.h"
#include "services/network/public/mojom/fetch_api.mojom-shared.h"
#include "url/gurl.h"

#if BUILDFLAG(IS_MAC)
#include "base/apple/bundle_locations.h"
#endif

namespace rumba::escudos {

namespace {

// Para probar con un servidor local: --rumba-servidor-listas=http://127.0.0.1:8765
constexpr char kSwitchServidor[] = "rumba-servidor-listas";

// Las únicas listas que se aceptan, y su tamaño máximo.
constexpr const char* kListas[] = {"rumba_escudos.dat", "rumba_cosmetico.json",
                                   "rumba_peligrosas.txt"};
constexpr int64_t kTamanoMaximo = 64 * 1024 * 1024;
constexpr size_t kTamanoMaximoIndice = 64 * 1024;

constexpr base::TimeDelta kPrimeraVez = base::Minutes(2);
constexpr base::TimeDelta kCadaCuanto = base::Hours(6);

constexpr net::NetworkTrafficAnnotationTag kAnotacion =
    net::DefineNetworkTrafficAnnotation("rumba_listas_escudos", R"(
        semantics {
          sender: "Escudos de Rumba"
          description:
            "Descarga del servidor de Rumba las listas de los escudos "
            "(anuncios, rastreadores y webs peligrosas) cuando cambian."
          trigger: "A los 2 minutos de arrancar y cada 6 horas."
          data: "Ninguno: una petición GET sin cookies ni identificadores."
          destination: OTHER
        }
        policy {
          cookies_allowed: NO
          setting: "No se puede desactivar."
          policy_exception_justification: "Rumba."
        })");

base::FilePath CarpetaDescargadas() {
  base::FilePath carpeta;
  if (!base::PathService::Get(chrome::DIR_USER_DATA, &carpeta)) {
    return base::FilePath();
  }
  return carpeta.AppendASCII("Rumba Escudos").AppendASCII("descargadas");
}

// Las descargadas solo valen para la versión de Rumba que las bajó: una
// versión nueva trae sus propias listas, más recientes.
bool DescargadasValen(const base::FilePath& carpeta) {
  std::string version;
  return !carpeta.empty() &&
         base::ReadFileToString(carpeta.AppendASCII("version.txt"),
                                &version) &&
         version == version_info::GetVersionNumber();
}

std::string Huella(const base::FilePath& archivo) {
  std::string datos;
  if (!base::ReadFileToString(archivo, &datos)) {
    return std::string();
  }
  return base::ToLowerASCII(
      base::HexEncode(crypto::SHA256HashString(datos)));
}

GURL Servidor() {
  const base::CommandLine* cmd = base::CommandLine::ForCurrentProcess();
  GURL servidor(cmd->HasSwitch(kSwitchServidor)
                    ? cmd->GetSwitchValueASCII(kSwitchServidor)
                    : std::string(rumba::actualizador::kServidor));
  // Sin servidor configurado (compilaciones de prueba) no se pide nada.
  if (!servidor.is_valid() || !servidor.SchemeIsHTTPOrHTTPS() ||
      servidor.host().ends_with(".invalid")) {
    return GURL();
  }
  return servidor;
}

struct Pendiente {
  std::string nombre;
  std::string huella;
};

// En segundo plano: de las listas del índice, las que no coinciden con las
// que se usan ahora. Prepara la carpeta de descargas para esta versión.
std::vector<Pendiente> QueFalta(std::vector<Pendiente> indice) {
  const base::FilePath carpeta = CarpetaDescargadas();
  if (carpeta.empty()) {
    return {};
  }
  if (!DescargadasValen(carpeta)) {
    base::DeletePathRecursively(carpeta);
    if (!base::CreateDirectory(carpeta) ||
        !base::WriteFile(carpeta.AppendASCII("version.txt"),
                         version_info::GetVersionNumber())) {
      return {};
    }
  }
  std::vector<Pendiente> falta;
  for (Pendiente& p : indice) {
    if (Huella(RutaLista(p.nombre)) != p.huella) {
      falta.push_back(std::move(p));
    }
  }
  return falta;
}

// En segundo plano: comprueba lo descargado y lo pone en su sitio.
bool Colocar(const base::FilePath& temporal, Pendiente p) {
  const base::FilePath destino = CarpetaDescargadas().AppendASCII(p.nombre);
  const bool bien =
      !temporal.empty() && Huella(temporal) == p.huella &&
      base::ReplaceFile(temporal, destino, nullptr);
  if (!bien) {
    base::DeleteFile(temporal);
    LOG(WARNING) << "Escudos: no se ha podido actualizar " << p.nombre;
  }
  return bien;
}

class Actualizador {
 public:
  static Actualizador& Get() {
    static base::NoDestructor<Actualizador> actualizador;
    return *actualizador;
  }

  void Programar() {
    if (programado_) {
      return;
    }
    programado_ = true;
    Esperar(kPrimeraVez);
  }

 private:
  friend class base::NoDestructor<Actualizador>;
  Actualizador() = default;

  void Esperar(base::TimeDelta tiempo) {
    temporizador_.Start(FROM_HERE, tiempo,
                        base::BindOnce(&Actualizador::Comprobar,
                                       base::Unretained(this)));
  }

  std::unique_ptr<network::SimpleURLLoader> Pedir(const GURL& url) {
    auto peticion = std::make_unique<network::ResourceRequest>();
    peticion->url = url;
    peticion->method = "GET";
    peticion->credentials_mode = network::mojom::CredentialsMode::kOmit;
    peticion->load_flags = net::LOAD_DISABLE_CACHE;
    auto cargador =
        network::SimpleURLLoader::Create(std::move(peticion), kAnotacion);
    cargador->SetTimeoutDuration(base::Minutes(5));
    return cargador;
  }

  void Comprobar() {
    servidor_ = Servidor();
    if (servidor_.is_empty() || !g_browser_process ||
        !g_browser_process->shared_url_loader_factory()) {
      return;
    }
    cargador_ = Pedir(servidor_.Resolve("/listas/indice.json"));
    cargador_->DownloadToString(
        g_browser_process->shared_url_loader_factory().get(),
        base::BindOnce(&Actualizador::AlRecibirIndice, base::Unretained(this)),
        kTamanoMaximoIndice);
  }

  void AlRecibirIndice(std::optional<std::string> texto) {
    cargador_.reset();
    std::vector<Pendiente> indice;
    std::optional<base::DictValue> datos =
        texto ? base::JSONReader::ReadDict(*texto, base::JSON_PARSE_RFC)
              : std::nullopt;
    const std::string* formato = datos ? datos->FindString("formato") : nullptr;
    const base::DictValue* archivos =
        datos ? datos->FindDict("archivos") : nullptr;
    if (formato && *formato == "rumba-listas" && archivos) {
      for (const char* nombre : kListas) {
        const base::DictValue* archivo = archivos->FindDict(nombre);
        const std::string* huella =
            archivo ? archivo->FindString("sha256") : nullptr;
        if (huella && huella->size() == 64) {
          indice.push_back({nombre, base::ToLowerASCII(*huella)});
        }
      }
    }
    if (indice.empty()) {
      Esperar(kCadaCuanto);
      return;
    }
    base::ThreadPool::PostTaskAndReplyWithResult(
        FROM_HERE, {base::MayBlock(), base::TaskPriority::BEST_EFFORT},
        base::BindOnce(&QueFalta, std::move(indice)),
        base::BindOnce(&Actualizador::Descargar, base::Unretained(this)));
  }

  void Descargar(std::vector<Pendiente> falta) {
    falta_ = std::move(falta);
    cambiadas_.clear();
    Siguiente();
  }

  void Siguiente() {
    if (falta_.empty()) {
      Terminar();
      return;
    }
    const std::string& nombre = falta_.back().nombre;
    cargador_ = Pedir(servidor_.Resolve("/listas/" + nombre));
    cargador_->DownloadToFile(
        g_browser_process->shared_url_loader_factory().get(),
        base::BindOnce(&Actualizador::AlDescargar, base::Unretained(this)),
        CarpetaDescargadas().AppendASCII(nombre + ".tmp"), kTamanoMaximo);
  }

  void AlDescargar(base::FilePath temporal) {
    cargador_.reset();
    Pendiente p = std::move(falta_.back());
    falta_.pop_back();
    const std::string nombre = p.nombre;
    base::ThreadPool::PostTaskAndReplyWithResult(
        FROM_HERE, {base::MayBlock(), base::TaskPriority::BEST_EFFORT},
        base::BindOnce(&Colocar, std::move(temporal), std::move(p)),
        base::BindOnce(
            [](Actualizador* yo, std::string nombre, bool bien) {
              if (bien) {
                yo->cambiadas_.push_back(nombre);
              }
              yo->Siguiente();
            },
            base::Unretained(this), nombre));
  }

  // Las listas nuevas se usan sin reiniciar.
  void Terminar() {
    for (const std::string& nombre : cambiadas_) {
      VLOG(1) << "Escudos: lista nueva " << nombre;
      if (nombre == "rumba_escudos.dat") {
        rumba::PublicarListaEscudos();
      } else if (nombre == "rumba_cosmetico.json") {
        RecargarCosmetico();
      } else if (nombre == "rumba_peligrosas.txt") {
        RecargarPeligrosas();
      }
    }
    cambiadas_.clear();
    Esperar(kCadaCuanto);
  }

  bool programado_ = false;
  GURL servidor_;
  base::OneShotTimer temporizador_;
  std::unique_ptr<network::SimpleURLLoader> cargador_;
  std::vector<Pendiente> falta_;
  std::vector<std::string> cambiadas_;
};

}  // namespace

base::FilePath RutaLista(std::string_view nombre) {
  const base::FilePath carpeta = CarpetaDescargadas();
  if (DescargadasValen(carpeta)) {
    const base::FilePath descargada = carpeta.AppendASCII(nombre);
    if (base::PathExists(descargada)) {
      return descargada;
    }
  }
#if BUILDFLAG(IS_MAC)
  // Dentro de Rumba.app, en los recursos del framework (escudos/BUILD.gn).
  return base::apple::FrameworkBundlePath().Append("Resources").Append(nombre);
#else
  base::FilePath modulo;
  if (!base::PathService::Get(base::DIR_MODULE, &modulo)) {
    return base::FilePath();
  }
  return modulo.AppendASCII(nombre);
#endif
}

void ProgramarActualizacionListas() {
  Actualizador::Get().Programar();
}

}  // namespace rumba::escudos
