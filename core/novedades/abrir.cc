#include "rumba/novedades/abrir.h"

#include <string>

#include "base/strings/strcat.h"
#include "chrome/browser/ui/browser_window/public/browser_window_interface.h"
#include "chrome/browser/ui/navigator/browser_navigator.h"
#include "chrome/browser/ui/navigator/browser_navigator_params.h"
#include "chrome/browser/ui/tabs/tab_strip_model.h"
#include "content/public/browser/navigation_controller.h"
#include "content/public/browser/web_contents.h"
#include "ui/base/mojom/window_open_disposition.mojom.h"
#include "ui/base/page_transition_types.h"
#include "url/gurl.h"

namespace rumba::novedades {

void Abrir(BrowserWindowInterface* ventana,
           bool detras,
           std::string_view desde) {
  if (!ventana) {
    return;
  }
  const GURL url(base::StrCat({"chrome://", kHost, "/",
                               desde.empty() ? "" : "#", desde}));
  TabStripModel* const modelo = ventana->GetTabStripModel();
  for (int i = 0; i < modelo->count(); ++i) {
    content::WebContents* const contenido = modelo->GetWebContentsAt(i);
    const GURL& abierta = contenido->GetVisibleURL();
    if (!abierta.SchemeIs("chrome") || abierta.host() != kHost ||
        modelo->GetTabGroupForTab(i) != modelo->GetFocusedGroup()) {
      continue;
    }
    if (detras) {
      // De la actualización anterior: que enseñe la de ahora.
      contenido->GetController().LoadURL(url, content::Referrer(),
                                         ui::PAGE_TRANSITION_AUTO_TOPLEVEL,
                                         std::string());
    } else {
      modelo->ActivateTabAt(i);
    }
    return;
  }
  NavigateParams params(ventana, url, ui::PAGE_TRANSITION_AUTO_BOOKMARK);
  params.disposition =
      detras ? ui::mojom::WindowOpenDisposition::kNewBackgroundTab
             : ui::mojom::WindowOpenDisposition::kNewForegroundTab;
  Navigate(&params);
}

}  // namespace rumba::novedades
