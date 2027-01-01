#include "rumba/carpetas/ir_a_fijada.h"

#include "chrome/browser/ui/browser_window/public/browser_window_interface.h"
#include "chrome/browser/ui/tabs/tab_enums.h"
#include "chrome/browser/ui/tabs/tab_strip_model.h"
#include "components/tabs/public/tab_interface.h"
#include "content/public/browser/navigation_controller.h"
#include "content/public/browser/web_contents.h"
#include "rumba/carpetas/datos_carpeta.h"
#include "rumba/carpetas/quedarse.h"
#include "url/gurl.h"

namespace rumba::carpetas {

bool IrAFijada(BrowserWindowInterface* ventana, const GURL& url) {
  TabStripModel* const modelo = ventana ? ventana->GetTabStripModel() : nullptr;
  if (!modelo || !modelo->SupportsTabGroups() || modelo->empty()) {
    return false;
  }
  const auto es = [&](int indice) {
    content::WebContents* const contenido = modelo->GetWebContentsAt(indice);
    return EsFijada(contenido) &&
           EsSuPagina(url, PaginaFijada(contenido).url);
  };
  const int activa = modelo->active_index();
  if (es(activa)) {
    return false;
  }
  // Primero las del espacio en el que se está; luego los pines y las demás.
  const auto espacio = modelo->GetFocusedGroup();
  int mejor = TabStripModel::kNoTab;
  for (int i = 0; i < modelo->count(); ++i) {
    if (!es(i)) {
      continue;
    }
    if (espacio && modelo->GetTabGroupForTab(i) == espacio) {
      mejor = i;
      break;
    }
    if (mejor == TabStripModel::kNoTab) {
      mejor = i;
    }
  }
  if (mejor == TabStripModel::kNoTab) {
    return false;
  }
  // Una pestaña nueva en blanco desde la que se ha buscado ya no hace falta,
  // como al elegir en Chromium «Cambiar a esta pestaña».
  content::WebContents* const de = modelo->GetWebContentsAt(activa);
  const GURL& suya = de->GetLastCommittedURL();
  const bool sobra = !EsFijada(de) && !de->GetController().CanGoBack() &&
                     suya.SchemeIs("chrome") && suya.host() == "newtab";
  const tabs::TabHandle vacia = modelo->GetTabAtIndex(activa)->GetHandle();
  modelo->ActivateTabAt(
      mejor, TabStripUserGestureDetails(
                 TabStripUserGestureDetails::GestureType::kOther));
  if (sobra) {
    if (const int indice = modelo->GetIndexOfTab(vacia);
        indice != TabStripModel::kNoTab) {
      modelo->CloseWebContentsAt(indice, TabCloseTypes::CLOSE_NONE);
    }
  }
  return true;
}

}  // namespace rumba::carpetas
