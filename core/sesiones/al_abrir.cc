#include "rumba/sesiones/al_abrir.h"

#include <map>
#include <memory>

#include "base/command_line.h"
#include "base/no_destructor.h"
#include "base/supports_user_data.h"
#include "base/values.h"
#include "components/prefs/pref_service.h"
#include "content/public/browser/web_contents.h"

namespace rumba::sesiones {
namespace {

constexpr char kClaveEnlace[] = "rumba_enlace_al_abrir";

std::map<const PrefService*, AlAbrir>& Pendientes() {
  static base::NoDestructor<std::map<const PrefService*, AlAbrir>> pendientes;
  return *pendientes;
}

}  // namespace

bool RestaurarEnLugarDe(PrefService* preferencias, AlAbrir eleccion) {
  // Solo con el lateral, que es donde viven los espacios (sin la barra
  // clásica: rumba/barra_lateral/barra_lateral.h).
  if (eleccion == AlAbrir::kLoUltimo ||
      base::CommandLine::ForCurrentProcess()->HasSwitch(
          "rumba-barra-clasica")) {
    return false;
  }
  Pendientes()[preferencias] = eleccion;
  return true;
}

AlAbrir VerPendiente(PrefService* preferencias) {
  const auto it = Pendientes().find(preferencias);
  return it == Pendientes().end() ? AlAbrir::kLoUltimo : it->second;
}

AlAbrir TomarPendiente(PrefService* preferencias) {
  const auto it = Pendientes().find(preferencias);
  if (it == Pendientes().end()) {
    return AlAbrir::kLoUltimo;
  }
  const AlAbrir eleccion = it->second;
  Pendientes().erase(it);
  return eleccion;
}

std::vector<GURL> PaginasAlAbrir(PrefService* preferencias) {
  std::vector<GURL> paginas;
  for (const base::Value& valor :
       preferencias->GetList("session.startup_urls")) {
    if (valor.is_string()) {
      GURL url(valor.GetString());
      if (url.is_valid()) {
        paginas.push_back(std::move(url));
      }
    }
  }
  return paginas;
}

void MarcarEnlace(content::WebContents* contenido) {
  contenido->SetUserData(kClaveEnlace,
                         std::make_unique<base::SupportsUserData::Data>());
}

bool EsEnlace(content::WebContents* contenido) {
  return contenido->GetUserData(kClaveEnlace) != nullptr;
}

}  // namespace rumba::sesiones
