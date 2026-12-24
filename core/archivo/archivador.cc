#include "rumba/archivo/archivador.h"

#include <algorithm>
#include <optional>
#include <set>
#include <vector>

#include "base/time/time.h"
#include "chrome/browser/profiles/profile.h"
#include "chrome/browser/ui/tabs/tab_enums.h"
#include "chrome/browser/ui/tabs/tab_strip_model.h"
#include "components/prefs/pref_service.h"
#include "content/public/browser/web_contents.h"
#include "rumba/archivo/archivo.h"
#include "rumba/carpetas/carpetas.h"
#include "rumba/espacios/modelo_espacios.h"

namespace rumba::archivo {

void Archivar(TabStripModel* modelo, int indice, bool recuperable) {
  content::WebContents* const contenido = modelo->GetWebContentsAt(indice);
  const std::optional<tab_groups::TabGroupId> espacio =
      modelo->GetTabGroupForTab(indice);
  Anadir(modelo->profile(), carpetas::TituloDe(contenido),
         contenido->GetVisibleURL(),
         espacio ? espacios::NombreDe(modelo, *espacio) : std::u16string());
  modelo->CloseWebContentsAt(
      indice, recuperable ? TabCloseTypes::CLOSE_USER_GESTURE |
                                TabCloseTypes::CLOSE_CREATE_HISTORICAL_TAB
                          : TabCloseTypes::CLOSE_NONE);
}

void Revisar(TabStripModel* modelo, const Ultimas& ultimas) {
  if (!modelo || modelo->empty() || modelo->profile()->IsOffTheRecord()) {
    return;
  }
  PrefService* const preferencias = modelo->profile()->GetPrefs();
  const int horas = preferencias->GetInteger(kPrefHoras);
  if (horas <= 0) {
    return;
  }
  const base::Time ahora = base::Time::Now();
  base::Time desde = preferencias->GetTime(kPrefDesde);
  if (desde.is_null() || desde > ahora) {
    desde = ahora;
    preferencias->SetTime(kPrefDesde, desde);
  }
  const base::TimeDelta plazo = base::Hours(horas);

  std::set<tabs::TabHandle> guardadas;
  std::set<tab_groups::TabGroupId> con_ultima;
  for (const auto& [espacio, pestana] : ultimas) {
    const int indice = modelo->GetIndexOfTab(pestana);
    if (indice != TabStripModel::kNoTab &&
        modelo->GetTabGroupForTab(indice) == espacio) {
      guardadas.insert(pestana);
      con_ultima.insert(espacio);
    }
  }

  // De atrás adelante, para que no cambien los índices que faltan.
  for (int i = modelo->count() - 1; i >= 0; --i) {
    tabs::TabInterface* const pestana = modelo->GetTabAtIndex(i);
    const std::optional<tab_groups::TabGroupId> espacio = pestana->GetGroup();
    if (!espacio || pestana->IsPinned() || pestana->IsSplit() ||
        i == modelo->active_index() || carpetas::FijadaEn(modelo, i)) {
      continue;
    }
    // Un espacio sin pestañas desaparece: siempre se queda una.
    if (!con_ultima.contains(*espacio)) {
      con_ultima.insert(*espacio);
      continue;
    }
    content::WebContents* const contenido = pestana->GetContents();
    const base::Time usada =
        std::max(contenido->GetLastActiveTime(), desde);
    if (guardadas.contains(pestana->GetHandle()) || ahora - usada < plazo ||
        contenido->IsCurrentlyAudible() || contenido->IsBeingCaptured() ||
        contenido->GetCurrentlyPlayingVideoCount() > 0 ||
        contenido->NeedToFireBeforeUnload()) {
      continue;
    }
    Archivar(modelo, i, /*recuperable=*/false);
  }
}

}  // namespace rumba::archivo
