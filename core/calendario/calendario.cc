#include "rumba/calendario/calendario.h"

#include <utility>

#include "base/functional/bind.h"
#include "base/no_destructor.h"
#include "base/strings/string_util.h"
#include "base/task/single_thread_task_runner.h"
#include "chrome/browser/browser_process.h"
#include "chrome/browser/profiles/profile.h"
#include "components/prefs/pref_service.h"
#include "net/base/net_errors.h"
#include "net/traffic_annotation/network_traffic_annotation.h"
#include "rumba/preferencias/preferencias.h"
#include "services/network/public/cpp/resource_request.h"
#include "services/network/public/cpp/shared_url_loader_factory.h"
#include "services/network/public/cpp/simple_url_loader.h"
#include "services/network/public/mojom/url_response_head.mojom.h"

namespace rumba::calendario {
namespace {

constexpr base::TimeDelta kCada = base::Minutes(10);
// El máximo que admite DownloadToString (5 MB): sobra para años de agenda.
constexpr size_t kMaxTamano = network::SimpleURLLoader::kMaxBoundedStringDownloadSize;
// Lo que se despliega: de un mes atrás a un año adelante.
constexpr base::TimeDelta kAtras = base::Days(40);

constexpr net::NetworkTrafficAnnotationTag kAnotacion =
    net::DefineNetworkTrafficAnnotation("rumba_calendario", R"(
        semantics {
          sender: "Rumba calendar"
          description:
            "Downloads the private calendar address (.ics) the user pasted "
            "in the Library, to show their next meeting and their calendar."
          trigger: "Every 10 minutes while the browser is open, if the user "
                   "added a calendar address."
          data: "None: a plain GET of the address the user gave."
          destination: OTHER
          destination_other: "The calendar service the address belongs to "
                             "(Google, Microsoft, Apple...)."
        }
        policy {
          cookies_allowed: NO
          setting: "Remove the address in the Library, Calendar section."
          policy_exception_justification: "Not implemented."
        })");

std::map<Profile*, std::unique_ptr<Calendarios>>& Todos() {
  static base::NoDestructor<std::map<Profile*, std::unique_ptr<Calendarios>>>
      todos;
  return *todos;
}

}  // namespace

// static
Calendarios* Calendarios::De(Profile* perfil) {
  if (!perfil || perfil->IsOffTheRecord()) {
    return nullptr;
  }
  auto& todos = Todos();
  auto encontrado = todos.find(perfil);
  if (encontrado == todos.end()) {
    encontrado =
        todos.emplace(perfil, std::make_unique<Calendarios>(perfil)).first;
  }
  return encontrado->second.get();
}

// static
GURL Calendarios::Normalizar(const std::string& enlace) {
  std::string texto(base::TrimWhitespaceASCII(enlace, base::TRIM_ALL));
  if (base::StartsWith(texto, "webcal://",
                       base::CompareCase::INSENSITIVE_ASCII)) {
    texto = "https://" + texto.substr(9);
  }
  GURL url(texto);
  if (!url.is_valid()) {
    return GURL();
  }
  // Solo cifrado; sin cifrar, solo en este equipo (para probar).
  if (url.SchemeIs("https") ||
      (url.SchemeIs("http") &&
       (url.host() == "127.0.0.1" || url.host() == "localhost"))) {
    return url;
  }
  return GURL();
}

Calendarios::Calendarios(Profile* perfil) : perfil_(perfil) {
  observacion_.Observe(perfil);
  preferencias_.Init(perfil->GetPrefs());
  preferencias_.Add(kEnlacesCalendario,
                    base::BindRepeating(&Calendarios::Actualizar,
                                        base::Unretained(this)));
  cada_.Start(FROM_HERE, kCada,
              base::BindRepeating(&Calendarios::Actualizar,
                                  base::Unretained(this)));
  Actualizar();
}

Calendarios::~Calendarios() = default;

void Calendarios::OnProfileWillBeDestroyed(Profile* perfil) {
  observacion_.Reset();
  preferencias_.RemoveAll();
  cada_.Stop();
  cargas_.clear();
  auto& todos = Todos();
  auto yo = todos.find(perfil);
  if (yo != todos.end()) {
    base::SingleThreadTaskRunner::GetCurrentDefault()->DeleteSoon(
        FROM_HERE, std::move(yo->second));
    todos.erase(yo);
  }
}

void Calendarios::Actualizar() {
  std::vector<GURL> enlaces;
  for (const base::Value& valor :
       perfil_->GetPrefs()->GetList(kEnlacesCalendario)) {
    if (valor.is_string()) {
      if (GURL url = Normalizar(valor.GetString()); url.is_valid()) {
        enlaces.push_back(url);
      }
    }
  }
  // Fuera lo de enlaces quitados.
  bool cambio = false;
  for (auto it = textos_.begin(); it != textos_.end();) {
    if (std::ranges::find(enlaces, it->first) == enlaces.end()) {
      it = textos_.erase(it);
      cambio = true;
    } else {
      ++it;
    }
  }
  std::erase_if(cargas_, [&](const auto& carga) {
    return std::ranges::find(enlaces, carga.first) == enlaces.end();
  });
  if (enlaces.empty()) {
    error_.clear();
  }
  for (const GURL& url : enlaces) {
    if (cargas_.contains(url)) {
      continue;
    }
    auto peticion = std::make_unique<network::ResourceRequest>();
    peticion->url = url;
    peticion->method = "GET";
    peticion->credentials_mode = network::mojom::CredentialsMode::kOmit;
    peticion->headers.SetHeader("Accept", "text/calendar,*/*;q=0.5");
    auto carga = network::SimpleURLLoader::Create(std::move(peticion),
                                                  kAnotacion);
    carga->SetTimeoutDuration(base::Seconds(30));
    carga->SetRetryOptions(
        1, network::SimpleURLLoader::RETRY_ON_NETWORK_CHANGE);
    network::SimpleURLLoader* puntero = carga.get();
    cargas_[url] = std::move(carga);
    puntero->DownloadToString(
        g_browser_process->shared_url_loader_factory().get(),
        base::BindOnce(&Calendarios::AlDescargar, weak_factory_.GetWeakPtr(),
                       url),
        kMaxTamano);
  }
  if (cambio) {
    avisos_.Notify();
  }
}

void Calendarios::AlDescargar(GURL url, std::optional<std::string> texto) {
  auto carga = cargas_.find(url);
  int codigo = 0;
  if (carga != cargas_.end()) {
    if (carga->second->ResponseInfo() &&
        carga->second->ResponseInfo()->headers) {
      codigo = carga->second->ResponseInfo()->headers->response_code();
    }
    // Se puede borrar dentro de su propia respuesta.
    cargas_.erase(carga);
  }
  if (!texto || texto->find("BEGIN:VCALENDAR") == std::string::npos) {
    // Si falla, se queda lo último bueno.
    error_ = codigo == 401 || codigo == 403 || codigo == 404
                 ? "privado"
                 : (texto ? "formato" : "red");
    avisos_.Notify();
    return;
  }
  error_.clear();
  if (textos_[url] != *texto) {
    textos_[url] = std::move(*texto);
  }
  avisos_.Notify();
}

std::vector<Evento> Calendarios::Eventos(base::Time desde,
                                         base::Time hasta) const {
  std::vector<Evento> todos;
  for (const auto& [url, texto] : textos_) {
    std::vector<Evento> estos = LeerIcs(texto, desde, hasta);
    todos.insert(todos.end(), std::make_move_iterator(estos.begin()),
                 std::make_move_iterator(estos.end()));
  }
  std::ranges::sort(todos, [](const Evento& a, const Evento& b) {
    return a.inicio < b.inicio;
  });
  return todos;
}

std::optional<Evento> Calendarios::Proxima(base::Time ahora,
                                           base::TimeDelta margen) const {
  for (Evento& e : Eventos(ahora - kAtras, ahora + margen)) {
    if (!e.todo_el_dia && e.fin > ahora && e.inicio <= ahora + margen) {
      return std::move(e);
    }
  }
  return std::nullopt;
}

base::CallbackListSubscription Calendarios::AlCambiar(
    base::RepeatingClosure aviso) {
  return avisos_.Add(std::move(aviso));
}

}  // namespace rumba::calendario
