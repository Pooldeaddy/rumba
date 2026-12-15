#include "rumba/sesiones/sesiones.h"

#include <algorithm>
#include <cstdint>
#include <utility>
#include <vector>

#include "base/functional/bind.h"
#include "base/functional/concurrent_closures.h"
#include "base/json/values_util.h"
#include "base/logging.h"
#include "base/no_destructor.h"
#include "base/rand_util.h"
#include "base/strings/string_util.h"
#include "base/values.h"
#include "components/prefs/pref_registry_simple.h"
#include "components/prefs/pref_service.h"
#include "components/prefs/scoped_user_pref_update.h"
#include "content/public/browser/browser_context.h"
#include "content/public/browser/browsing_data_remover.h"
#include "content/public/browser/navigation_controller.h"
#include "content/public/browser/navigation_entry.h"
#include "content/public/browser/render_frame_host.h"
#include "content/public/browser/rumba_particion.h"
#include "content/public/browser/storage_partition.h"
#include "content/public/browser/storage_partition_config.h"
#include "content/public/browser/web_contents.h"
#include "content/public/browser/web_contents_user_data.h"
#include "services/network/public/mojom/clear_data_filter.mojom.h"
#include "services/network/public/mojom/cookie_manager.mojom.h"
#include "services/network/public/mojom/network_context.mojom.h"
#include "ui/base/page_transition_types.h"

namespace rumba::sesiones {
namespace {

// Sesiones del perfil: identificador → última vez que se usó.
constexpr char kPrefSesiones[] = "rumba.sesiones";
constexpr base::TimeDelta kAbandonada = base::Days(30);

class Restaurada : public content::WebContentsUserData<Restaurada> {
 public:
  ~Restaurada() override = default;

 private:
  explicit Restaurada(content::WebContents* contenido)
      : content::WebContentsUserData<Restaurada>(*contenido) {}
  friend content::WebContentsUserData<Restaurada>;
  WEB_CONTENTS_USER_DATA_KEY_DECL();
};

WEB_CONTENTS_USER_DATA_KEY_IMPL(Restaurada);

std::map<tab_groups::TabGroupId, std::string>& Espacios() {
  static base::NoDestructor<std::map<tab_groups::TabGroupId, std::string>>
      espacios;
  return *espacios;
}

// Los identificadores van en la ruta de la carpeta: solo los que hacemos aquí.
bool Valido(const std::string& id) {
  return base::StartsWith(id, content::kRumbaPrefijoParticion) &&
         id.size() < 64 &&
         std::ranges::all_of(id, [](char c) { return c >= 'a' && c <= 'z'; });
}

content::StoragePartitionConfig ConfigDe(content::BrowserContext* contexto,
                                         const std::string& id) {
  return content::StoragePartitionConfig::Create(
      contexto, id, /*partition_name=*/std::string(), /*in_memory=*/false);
}

std::vector<std::string> Conocidas(PrefService* preferencias) {
  std::vector<std::string> ids;
  for (const auto [id, fecha] : preferencias->GetDict(kPrefSesiones)) {
    if (Valido(id)) {
      ids.push_back(id);
    }
  }
  return ids;
}

}  // namespace

void RegistrarPreferencias(PrefRegistrySimple* registro) {
  registro->RegisterDictionaryPref(kPrefSesiones);
}

std::string IdDe(const content::WebContents* contenido) {
  return contenido
             ? content::RumbaParticionDe(contenido).value_or(std::string())
             : std::string();
}

void Asignar(content::WebContents* contenido, const std::string& id) {
  if (contenido && (id.empty() || Valido(id))) {
    content::RumbaPonerParticion(contenido, id);
  }
}

void Cambiar(content::WebContents* contenido, const std::string& id) {
  if (!contenido || (!id.empty() && !Valido(id))) {
    return;
  }
  content::RumbaPonerParticion(contenido, id);

  content::NavigationController& historial = contenido->GetController();
  // Recuperada de la sesión anterior y sin cargar todavía: se cargará ya con
  // la sesión buena.
  if (historial.NeedsReload() && !contenido->WasDiscarded()) {
    return;
  }
  content::NavigationEntry* pagina = historial.GetPendingEntry()
                                         ? historial.GetPendingEntry()
                                         : historial.GetLastCommittedEntry();
  if (!pagina || !pagina->GetURL().SchemeIsHTTPOrHTTPS()) {
    return;
  }
  // Puede que ya esté en la sesión que toca.
  if (!historial.GetPendingEntry() &&
      contenido->GetPrimaryMainFrame()
              ->GetStoragePartition()
              ->GetConfig()
              .partition_domain() == id) {
    return;
  }
  const GURL url = pagina->GetURL();
  VLOG(1) << "Sesiones: se vuelve a cargar " << url << " en «" << id
          << "»; entradas: " << historial.GetEntryCount()
          << ", pendiente: " << historial.GetPendingEntryIndex();
  historial.DiscardNonCommittedEntries();
  const bool podar = historial.CanPruneAllButLastCommitted();
  if (podar) {
    historial.PruneAllButLastCommitted();
  }
  content::NavigationController::LoadURLParams carga(url);
  carga.transition_type = ui::PAGE_TRANSITION_AUTO_TOPLEVEL;
  carga.should_replace_current_entry = podar;
  historial.LoadURLWithParams(carga);
}

bool DeEspacio(const tab_groups::TabGroupId& espacio, std::string* id) {
  const auto it = Espacios().find(espacio);
  if (it == Espacios().end()) {
    return false;
  }
  *id = it->second;
  return true;
}

void PonerEspacio(const tab_groups::TabGroupId& espacio,
                  const std::string& id) {
  Espacios()[espacio] = id;
}

void OlvidarEspacio(const tab_groups::TabGroupId& espacio) {
  Espacios().erase(espacio);
}

std::string Nueva(PrefService* preferencias) {
  std::string id = content::kRumbaPrefijoParticion;
  for (int i = 0; i < 16; ++i) {
    id += static_cast<char>('a' + base::RandIntInclusive(0, 25));
  }
  MarcarUso(preferencias, id);
  return id;
}

void MarcarUso(PrefService* preferencias, const std::string& id) {
  if (!Valido(id)) {
    return;
  }
  // Con apuntarlo una vez al día basta.
  const base::Time ahora = base::Time::Now();
  const std::optional<base::Time> antes =
      base::ValueToTime(preferencias->GetDict(kPrefSesiones).Find(id));
  if (antes && ahora - *antes < base::Days(1)) {
    return;
  }
  ScopedDictPrefUpdate(preferencias, kPrefSesiones)
      ->Set(id, base::TimeToValue(ahora));
}

void BorrarAbandonadas(content::BrowserContext* contexto,
                       PrefService* preferencias) {
  const base::Time ahora = base::Time::Now();
  std::vector<std::string> viejas;
  for (const auto [id, fecha] : preferencias->GetDict(kPrefSesiones)) {
    const std::optional<base::Time> uso = base::ValueToTime(fecha);
    if (!uso || ahora - *uso > kAbandonada) {
      viejas.push_back(id);
    }
  }
  for (const std::string& id : viejas) {
    Eliminar(contexto, preferencias, id);
  }
}

void Eliminar(content::BrowserContext* contexto,
              PrefService* preferencias,
              const std::string& id) {
  ScopedDictPrefUpdate(preferencias, kPrefSesiones)->Remove(id);
  if (!Valido(id)) {
    return;
  }
  // Lo que esté en uso se vacía ahora; la carpeta se quita en el siguiente
  // arranque, con la limpieza de Chromium.
  contexto->AsyncObliterateStoragePartition(
      id,
      base::BindOnce(
          [](base::WeakPtr<content::BrowserContext> contexto,
             PrefService* preferencias) {
            if (contexto) {
              preferencias->SetBoolean(
                  "storage_partitions.should_garbage_collect", true);
            }
          },
          contexto->GetWeakPtr(), base::Unretained(preferencias)),
      base::DoNothing());
}

void BorrarDatos(content::BrowserContext* contexto,
                 PrefService* preferencias,
                 uint64_t datos,
                 base::Time desde,
                 base::Time hasta,
                 base::OnceClosure al_terminar) {
  base::ConcurrentClosures tareas;
  using content::BrowsingDataRemover;
  using content::StoragePartition;
  uint32_t que = 0;
  if (datos & BrowsingDataRemover::DATA_TYPE_COOKIES) {
    que |= StoragePartition::REMOVE_DATA_MASK_COOKIES;
  }
  if (datos & BrowsingDataRemover::DATA_TYPE_DOM_STORAGE) {
    que |= StoragePartition::REMOVE_DATA_MASK_LOCAL_STORAGE |
           StoragePartition::REMOVE_DATA_MASK_INDEXEDDB |
           StoragePartition::REMOVE_DATA_MASK_SERVICE_WORKERS |
           StoragePartition::REMOVE_DATA_MASK_CACHE_STORAGE |
           StoragePartition::REMOVE_DATA_MASK_FILE_SYSTEMS;
  }
  const bool cache = datos & BrowsingDataRemover::DATA_TYPE_CACHE;
  for (const std::string& id : que || cache ? Conocidas(preferencias)
                                            : std::vector<std::string>()) {
    StoragePartition* particion =
        contexto->GetStoragePartition(ConfigDe(contexto, id));
    if (que) {
      particion->ClearData(que, /*filter_builder=*/nullptr,
                           StoragePartition::StorageKeyPolicyMatcherFunction(),
                           network::mojom::CookieDeletionFilter::New(),
                           /*perform_storage_cleanup=*/true, desde, hasta,
                           tareas.CreateClosure());
    }
    if (cache) {
      particion->GetNetworkContext()->ClearHttpCache(desde, hasta, nullptr,
                                                     tareas.CreateClosure());
    }
  }
  std::move(tareas).Done(std::move(al_terminar));
}

std::unordered_set<base::FilePath> Carpetas(content::BrowserContext* contexto,
                                            PrefService* preferencias) {
  std::unordered_set<base::FilePath> carpetas;
  for (const std::string& id : Conocidas(preferencias)) {
    carpetas.insert(
        contexto->GetStoragePartition(ConfigDe(contexto, id))->GetPath());
  }
  return carpetas;
}

std::string ParaSesion(const content::WebContents* contenido) {
  return IdDe(contenido);
}

void RestaurarDeSesion(content::WebContents* contenido,
                       const std::map<std::string, std::string>& datos) {
  const auto it = datos.find(kClaveSesion);
  Asignar(contenido, it != datos.end() && Valido(it->second) ? it->second
                                                             : std::string());
  Restaurada::CreateForWebContents(contenido);
}

bool TomarRestaurada(content::WebContents* contenido) {
  if (!contenido || !Restaurada::FromWebContents(contenido)) {
    return false;
  }
  contenido->RemoveUserData(Restaurada::UserDataKey());
  return true;
}

}  // namespace rumba::sesiones
