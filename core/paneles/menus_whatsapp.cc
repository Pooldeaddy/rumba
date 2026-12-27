#include "rumba/paneles/menus_whatsapp.h"

#include <string_view>

#include "base/functional/callback_helpers.h"
#include "base/strings/utf_string_conversions.h"
#include "chrome/common/chrome_isolated_world_ids.h"
#include "content/public/browser/render_frame_host.h"
#include "content/public/browser/web_contents.h"

namespace rumba {
namespace {

// Los menús de WhatsApp solo se abren hacia arriba si ahí caben enteros. Si no
// caben ni arriba ni abajo, los corta el borde y no se llega al final. Aquí se
// mueven lo justo para que quepan y, si ni así, su lista se desplaza.
constexpr char kScript[] = R"JS((() => {
if (self.__rumbaMenus) return;
self.__rumbaMenus = true;
const MARGEN = 8;
// Lo que se ha movido se descuenta: la web sigue colocando el suyo.
const ajustar = menu => {
  const antes = parseFloat(menu.dataset.rumbaSube || 0);
  const r = menu.getBoundingClientRect();
  const arriba = r.top - antes, abajo = r.bottom - antes;
  const hueco = innerHeight - 2 * MARGEN;
  if (!r.height || (arriba >= 0 && abajo <= innerHeight)) return;
  const lista = [...menu.querySelectorAll('[role=menu] *')].find(
      e => /auto|scroll/.test(getComputedStyle(e).overflowY));
  let alto = r.height;
  if (lista) {
    const cabe = Math.max(100, lista.clientHeight + hueco - alto);
    lista.style.setProperty('max-height', cabe + 'px', 'important');
    alto = menu.getBoundingClientRect().height;
  }
  const sitio = Math.max(MARGEN, Math.min(arriba, innerHeight - MARGEN - alto));
  menu.dataset.rumbaSube = sitio - arriba;
  menu.style.translate = `0 ${sitio - arriba}px`;
};
const vistos = new WeakSet();
const vigilar = menu => {
  if (vistos.has(menu)) return;
  vistos.add(menu);
  const otra = () => ajustar(menu);
  new ResizeObserver(otra).observe(menu);
  const capa = menu.parentElement && menu.parentElement.parentElement;
  if (capa) new MutationObserver(otra).observe(capa, {attributes: true, attributeFilter: ['style']});
};
new MutationObserver(cambios => {
  for (const cambio of cambios) for (const n of cambio.addedNodes) {
    if (n.nodeType !== 1) continue;
    if (n.matches('[data-menu-content]')) vigilar(n);
    n.querySelectorAll('[data-menu-content]').forEach(vigilar);
  }
}).observe(document, {childList: true, subtree: true});
})();)JS";

}  // namespace

MenusWhatsApp::MenusWhatsApp(content::WebContents* web)
    : content::WebContentsObserver(web),
      content::WebContentsUserData<MenusWhatsApp>(*web) {}

MenusWhatsApp::~MenusWhatsApp() = default;

void MenusWhatsApp::PrimaryMainDocumentElementAvailable() {
  content::RenderFrameHost* marco = web_contents()->GetPrimaryMainFrame();
  const GURL& url = marco->GetLastCommittedURL();
  if (!url.SchemeIs("https") || url.host() != "web.whatsapp.com") {
    return;
  }
  marco->ExecuteJavaScriptInIsolatedWorld(
      base::UTF8ToUTF16(std::string_view(kScript)), base::DoNothing(),
      ISOLATED_WORLD_ID_CHROME_INTERNAL);
}

WEB_CONTENTS_USER_DATA_KEY_IMPL(MenusWhatsApp);

}  // namespace rumba
