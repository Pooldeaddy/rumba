#include "rumba/asistente/conexion.h"

#include <utility>

#include "base/strings/strcat.h"
#include "base/time/time.h"
#include "net/base/load_flags.h"
#include "net/http/http_response_headers.h"
#include "net/traffic_annotation/network_traffic_annotation.h"
#include "services/network/public/cpp/resource_request.h"
#include "services/network/public/cpp/shared_url_loader_factory.h"
#include "services/network/public/cpp/simple_url_loader.h"
#include "services/network/public/mojom/fetch_api.mojom.h"
#include "services/network/public/mojom/url_response_head.mojom.h"
#include "url/gurl.h"

namespace rumba::asistente {
namespace {

// De sobra para cualquier respuesta: si llega más, algo va mal.
constexpr size_t kMaximo = 20 * 1024 * 1024;

constexpr net::NetworkTrafficAnnotationTag kAnotacion =
    net::DefineNetworkTrafficAnnotation("rumba_asistente", R"(
        semantics {
          sender: "Rumba assistant"
          description:
            "Sends the user's question, and the page they chose to include, "
            "to the AI service they configured."
          trigger: "The user asks the assistant something."
          data: "The conversation and, if included, the text of the page."
          destination: OTHER
          destination_other: "The service configured by the user."
        }
        policy {
          cookies_allowed: NO
          setting: "No service is configured by default."
          policy_exception_justification: "Not implemented."
        })");

}  // namespace

// static
bool Conexion::EsClaude(const std::string& base) {
  return GURL(base).host() == "api.anthropic.com";
}

Conexion::Conexion(scoped_refptr<network::SharedURLLoaderFactory> red,
                   const std::string& base,
                   const std::string& ruta,
                   const std::string& clave,
                   std::string cuerpo,
                   AlLlegar al_llegar,
                   AlAcabar al_acabar,
                   bool larga)
    : red_(std::move(red)),
      larga_(larga),
      al_llegar_(std::move(al_llegar)),
      al_acabar_(std::move(al_acabar)) {
  auto peticion = std::make_unique<network::ResourceRequest>();
  peticion->url = GURL(base::StrCat({base, ruta}));
  // Ollama borra modelos con DELETE.
  peticion->method = ruta == "/api/delete" ? "DELETE"
                     : cuerpo.empty()      ? "GET"
                                           : "POST";
  peticion->credentials_mode = network::mojom::CredentialsMode::kOmit;
  peticion->load_flags = net::LOAD_DISABLE_CACHE;
  // Una redirección podría llevarse la clave a otro sitio.
  peticion->redirect_mode = network::mojom::RedirectMode::kError;
  if (EsClaude(base)) {
    peticion->headers.SetHeader("anthropic-version", "2026-10-21");
    if (!clave.empty()) {
      peticion->headers.SetHeader("x-api-key", clave);
    }
  } else if (!clave.empty()) {
    peticion->headers.SetHeader("Authorization",
                                base::StrCat({"Bearer ", clave}));
  }
  cargador_ = network::SimpleURLLoader::Create(std::move(peticion), kAnotacion);
  cargador_->SetAllowHttpErrorResults(true);
  // Los modelos locales pueden tardar en cargarse antes de contestar.
  if (!larga_) {
    cargador_->SetTimeoutDuration(cuerpo.empty() ? base::Seconds(15)
                                                 : base::Minutes(15));
  }
  if (!cuerpo.empty()) {
    cargador_->AttachStringForUpload(std::move(cuerpo), "application/json");
  }
  cargador_->DownloadAsStream(red_.get(), this);
}

Conexion::~Conexion() = default;

void Conexion::OnDataReceived(std::string_view datos,
                              base::OnceClosure seguir) {
  recibido_ += datos.size();
  if (!larga_ && recibido_ > kMaximo) {
    // Sin seguir, la descarga se queda parada: se da por acabada.
    cargador_.reset();
    std::move(al_acabar_).Run(0);
    return;
  }
  pendiente_.append(datos);
  const size_t fin = pendiente_.rfind('\n');
  if (fin != std::string::npos) {
    const std::string lineas = pendiente_.substr(0, fin + 1);
    pendiente_.erase(0, fin + 1);
    al_llegar_.Run(lineas);
  }
  std::move(seguir).Run();
}

void Conexion::OnComplete(bool bien) {
  if (!pendiente_.empty()) {
    al_llegar_.Run(std::exchange(pendiente_, std::string()));
  }
  int estado = 0;
  if (bien && cargador_->ResponseInfo() && cargador_->ResponseInfo()->headers) {
    estado = cargador_->ResponseInfo()->headers->response_code();
  }
  // Puede destruir este objeto.
  std::move(al_acabar_).Run(estado);
}

void Conexion::OnRetry(base::OnceClosure empezar) {
  // No se piden reintentos.
}

}  // namespace rumba::asistente
