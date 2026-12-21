#include "rumba/biblioteca/abrir.h"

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

namespace rumba::biblioteca {

void Abrir(BrowserWindowInterface* ventana, const char* seccion) {
  if (!ventana) {
    return;
  }
  const GURL url(base::StrCat(
      {"chrome://", kHost, "/#", seccion ? seccion : "inicio"}));
  TabStripModel* const modelo = ventana->GetTabStripModel();
  for (int i = 0; i < modelo->count(); ++i) {
    content::WebContents* const contenido = modelo->GetWebContentsAt(i);
    const GURL& abierta = contenido->GetVisibleURL();
    if (!abierta.SchemeIs("chrome") || abierta.host() != kHost ||
        modelo->GetTabGroupForTab(i) != modelo->GetFocusedGroup()) {
      continue;
    }
    if (seccion) {
      contenido->GetController().LoadURL(url, content::Referrer(),
                                         ui::PAGE_TRANSITION_AUTO_TOPLEVEL,
                                         std::string());
    }
    modelo->ActivateTabAt(i);
    return;
  }
  NavigateParams params(ventana, url, ui::PAGE_TRANSITION_AUTO_BOOKMARK);
  params.disposition = ui::mojom::WindowOpenDisposition::kNewForegroundTab;
  Navigate(&params);
}

}  // namespace rumba::biblioteca
