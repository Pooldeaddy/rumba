#include "rumba/escudos/escudos.h"

#include <memory>
#include <string>

#include "base/files/file_path.h"
#include "base/files/file_util.h"
#include "base/functional/bind.h"
#include "base/hash/hash.h"
#include "base/memory/weak_ptr.h"
#include "base/strings/string_number_conversions.h"
#include "base/path_service.h"
#include "base/task/thread_pool.h"
#include "base/time/time.h"
#include "base/timer/timer.h"
#include "chrome/browser/browser_process.h"
#include "chrome/common/chrome_paths.h"
#include "rumba/escudos/actualizar_listas.h"
#include "components/subresource_filter/content/browser/ruleset_service.h"
#include "components/subresource_filter/core/browser/ruleset_version.h"
#include "components/subresource_filter/core/common/unindexed_ruleset.h"
#include "components/url_pattern_index/proto/rules.pb.h"
#include "content/public/browser/navigation_handle.h"
#include "content/public/browser/navigation_throttle.h"
#include "content/public/browser/navigation_throttle_registry.h"
#include "third_party/protobuf/src/google/protobuf/io/zero_copy_stream_impl_lite.h"

namespace rumba {

namespace {

namespace proto = url_pattern_index::proto;

// Versión de la lista corta de respaldo. Cámbiala al cambiar kDominios.
constexpr char kVersionLista[] = "rumba-2026.12.4";

// Lista corta de respaldo: dominios que solo sirven anuncios o rastreo, y
// sus subdominios. La misma que listas/rumba.txt.
constexpr const char* kDominios[] = {
    // Publicidad
    "doubleclick.net", "googlesyndication.com", "googleadservices.com",
    "adservice.google.com", "googletagservices.com", "2mdn.net",
    "adnxs.com", "adsrvr.org", "amazon-adsystem.com", "criteo.com",
    "criteo.net", "taboola.com", "outbrain.com", "pubmatic.com",
    "rubiconproject.com", "openx.net", "casalemedia.com", "indexww.com",
    "smartadserver.com", "adform.net", "yieldmo.com", "sharethrough.com",
    "teads.tv", "33across.com", "bidswitch.net", "lijit.com", "sovrn.com",
    "media.net", "contextweb.com", "advertising.com", "serving-sys.com",
    "mathtag.com", "adroll.com", "zemanta.com", "revcontent.com",
    "mgid.com", "popads.net", "propellerads.com", "adcolony.com",
    "applovin.com", "moatads.com", "adsafeprotected.com",
    "doubleverify.com", "static.ads-twitter.com", "ads-twitter.com",
    // Rastreo y analítica
    "google-analytics.com", "googletagmanager.com", "scorecardresearch.com",
    "quantserve.com", "quantcount.com", "demdex.net", "omtrdc.net",
    "everesttech.net", "krxd.net", "bluekai.com", "exelator.com",
    "rlcdn.com", "agkn.com", "tapad.com", "crwdcntrl.net", "hotjar.com",
    "mouseflow.com", "fullstory.com", "mixpanel.com", "segment.io",
    "nr-data.net", "chartbeat.com", "chartbeat.net", "clarity.ms",
    "bat.bing.com", "mc.yandex.ru", "connect.facebook.net",
    "analytics.tiktok.com", "analytics.twitter.com", "px.ads.linkedin.com",
    "snap.licdn.com",
};

// Construye la lista en el formato del filtro: `||dominio`, para cualquier
// recurso que pida una web (las páginas que abres tú no se filtran).
std::string ConstruirLista() {
  std::string datos;
  // El escritor y el flujo solo ajustan `datos` a su tamaño real al
  // destruirse: hay que cerrarlos antes de devolverlo.
  bool bien = false;
  {
    google::protobuf::io::StringOutputStream salida(&datos);
    subresource_filter::UnindexedRulesetWriter escritor(&salida);
    for (const char* dominio : kDominios) {
      proto::UrlRule regla;
      regla.set_semantics(proto::RULE_SEMANTICS_BLOCKLIST);
      regla.set_source_type(proto::SOURCE_TYPE_ANY);
      regla.set_element_types(proto::ELEMENT_TYPE_ALL);
      regla.set_url_pattern_type(proto::URL_PATTERN_TYPE_SUBSTRING);
      regla.set_anchor_left(proto::ANCHOR_TYPE_SUBDOMAIN);
      // Sin esto queda en «sin especificar» y el indexador descarta la regla.
      regla.set_anchor_right(proto::ANCHOR_TYPE_NONE);
      regla.set_url_pattern(dominio);
      escritor.AddUrlRule(regla);
    }
    bien = escritor.Finish() && !escritor.had_error();
  }
  return bien ? datos : std::string();
}

// En segundo plano: escribe la lista y devuelve su ruta (vacía si falla).
base::FilePath EscribirLista() {
  base::FilePath carpeta;
  if (!base::PathService::Get(chrome::DIR_USER_DATA, &carpeta)) {
    return base::FilePath();
  }
  carpeta = carpeta.AppendASCII("Rumba Escudos");
  const base::FilePath lista = carpeta.AppendASCII("lista.dat");
  const std::string datos = ConstruirLista();
  if (datos.empty() || !base::CreateDirectory(carpeta) ||
      !base::WriteFile(lista, datos)) {
    return base::FilePath();
  }
  return lista;
}

// Lista que se va a publicar: su archivo y su versión.
struct Lista {
  base::FilePath ruta;
  std::string version;
};

// En segundo plano. La lista completa (EasyList, EasyPrivacy y la de Rumba)
// viene junto al ejecutable; su versión es una huella del contenido, así que
// solo se vuelve a indexar cuando cambia. Sin ella (por ejemplo, en una
// compilación a medias) se usa la lista corta.
Lista BuscarLista() {
  // La descargada (actualizar_listas.cc) o la que va junto al ejecutable.
  const base::FilePath incluida = escudos::RutaLista("rumba_escudos.dat");
  if (!incluida.empty()) {
    std::string datos;
    if (base::ReadFileToString(incluida, &datos) && !datos.empty()) {
      return {incluida,
              "rumba-" + base::NumberToString(base::PersistentHash(datos))};
    }
  }
  return {EscribirLista(), kVersionLista};
}

void Publicar(const Lista& lista) {
  if (lista.ruta.empty() || !g_browser_process) {
    return;
  }
  subresource_filter::RulesetService* servicio =
      g_browser_process->subresource_filter_ruleset_service();
  if (!servicio) {
    return;
  }
  // Sin esto no empezaría hasta que cargue la primera página, que es la que
  // está esperando.
  servicio->RumbaInicializarYa();
  subresource_filter::UnindexedRulesetInfo info;
  info.content_version = lista.version;
  info.ruleset_path = lista.ruta;
  servicio->IndexAndStoreAndPublishRulesetIfNeeded(info);
}

// Lo máximo que espera una página. Indexar la lista cuesta alrededor de un
// segundo; esto es por si algo falla.
constexpr base::TimeDelta kEsperaMaxima = base::Seconds(10);

// Si se agota una espera, las siguientes páginas ya no esperan.
bool g_espera_agotada = false;

class Espera : public content::NavigationThrottle {
 public:
  explicit Espera(content::NavigationThrottleRegistry& registro)
      : content::NavigationThrottle(registro) {}

  // content::NavigationThrottle:
  ThrottleCheckResult WillStartRequest() override {
    subresource_filter::RulesetService* servicio =
        g_browser_process->subresource_filter_ruleset_service();
    if (g_espera_agotada || !servicio ||
        !navigation_handle()->GetURL().SchemeIsHTTPOrHTTPS()) {
      return PROCEED;
    }
    // Si la lista ya está, llama en el acto y no hay que esperar.
    servicio->RumbaAlPublicar(
        base::BindOnce(&Espera::AlPublicar, weak_factory_.GetWeakPtr()));
    if (lista_) {
      return PROCEED;
    }
    esperando_ = true;
    limite_.Start(FROM_HERE, kEsperaMaxima,
                  base::BindOnce(&Espera::Agotada, base::Unretained(this)));
    return DEFER;
  }
  const char* GetNameForLogging() override { return "RumbaEsperaEscudos"; }

 private:
  void AlPublicar() {
    lista_ = true;
    if (esperando_) {
      esperando_ = false;
      limite_.Stop();
      Resume();  // Puede borrar este objeto.
    }
  }

  void Agotada() {
    g_espera_agotada = true;
    AlPublicar();
  }

  bool lista_ = false;
  bool esperando_ = false;
  base::OneShotTimer limite_;
  base::WeakPtrFactory<Espera> weak_factory_{this};
};

}  // namespace

void PublicarListaEscudos() {
  base::ThreadPool::PostTaskAndReplyWithResult(
      FROM_HERE, {base::MayBlock(), base::TaskPriority::USER_VISIBLE},
      base::BindOnce(&BuscarLista), base::BindOnce(&Publicar));
  escudos::ProgramarActualizacionListas();
}

void EsperarEscudos(content::NavigationThrottleRegistry& registro) {
  if (registro.GetNavigationHandle().IsInOutermostMainFrame()) {
    registro.AddThrottle(std::make_unique<Espera>(registro));
  }
}

}  // namespace rumba
