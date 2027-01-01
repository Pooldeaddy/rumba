#include "rumba/enlaces/ctrl_clic.h"

#include <string>

#include "base/functional/callback_helpers.h"
#include "base/strings/utf_string_conversions.h"
#include "build/build_config.h"
#include "chrome/common/chrome_isolated_world_ids.h"
#include "content/public/browser/render_frame_host.h"
#include "content/public/browser/web_contents.h"
#include "content/public/browser/web_contents_observer.h"
#include "content/public/browser/web_contents_user_data.h"
#include "url/gurl.h"

namespace rumba::enlaces {
namespace {

#if BUILDFLAG(IS_MAC)
#define RUMBA_TECLA "metaKey"
#else
#define RUMBA_TECLA "ctrlKey"
#endif

// No abre nada: solo evita que la web oiga el clic. Así Chromium hace lo de
// siempre, que es abrir el enlace en una pestaña detrás.
constexpr char kScript[] = R"JS((() => {
if (self.__rumbaCtrlClic) return;
self.__rumbaCtrlClic = true;
// Donde Ctrl+clic es otra cosa: mandos, texto que se edita y listas en las que
// se marcan varios.
const MANDO = 'button,input,select,textarea,summary,[contenteditable=""],' +
    '[contenteditable=true],[role=button],[role=tab],[role=switch],' +
    '[role=checkbox],[aria-haspopup],[aria-expanded]';
const LISTA = '[contenteditable=""],[contenteditable=true],[aria-selected],' +
    '[role=option],[role=treeitem]';
const sin_ancla = u => u.split('#')[0];
addEventListener('click', e => {
  if (!e.isTrusted || e.button || !e.)JS" RUMBA_TECLA R"JS( || e.altKey) return;
  for (const n of e.composedPath()) {
    if (n.nodeType !== 1) continue;
    if (n.matches(MANDO)) return;
    if ((n.localName === 'a' || n.localName === 'area') && typeof n.href === 'string' && n.href) {
      if (/^https?:/.test(n.href) && !n.hasAttribute('download') && !n.closest(LISTA) &&
          sin_ancla(n.href) !== sin_ancla(location.href)) {
        e.stopImmediatePropagation();
      }
      return;
    }
  }
}, true);
})();)JS";

#undef RUMBA_TECLA

class CtrlClic : public content::WebContentsObserver,
                 public content::WebContentsUserData<CtrlClic> {
 public:
  ~CtrlClic() override = default;

  // content::WebContentsObserver:
  void PrimaryMainDocumentElementAvailable() override {
    Poner(web_contents()->GetPrimaryMainFrame());
  }

  void DOMContentLoaded(content::RenderFrameHost* marco) override {
    if (!marco->IsInPrimaryMainFrame()) {
      Poner(marco);
    }
  }

 private:
  friend content::WebContentsUserData<CtrlClic>;
  explicit CtrlClic(content::WebContents* contenido)
      : content::WebContentsObserver(contenido),
        content::WebContentsUserData<CtrlClic>(*contenido) {}

  void Poner(content::RenderFrameHost* marco) {
    if (marco->IsRenderFrameLive() && marco->IsActive() &&
        marco->GetLastCommittedURL().SchemeIsHTTPOrHTTPS()) {
      marco->ExecuteJavaScriptInIsolatedWorld(
          base::UTF8ToUTF16(std::string(kScript)), base::DoNothing(),
          ISOLATED_WORLD_ID_CHROME_INTERNAL);
    }
  }

  WEB_CONTENTS_USER_DATA_KEY_DECL();
};

WEB_CONTENTS_USER_DATA_KEY_IMPL(CtrlClic);

}  // namespace

void AdjuntarCtrlClic(content::WebContents* contenido) {
  CtrlClic::CreateForWebContents(contenido);
}

}  // namespace rumba::enlaces
