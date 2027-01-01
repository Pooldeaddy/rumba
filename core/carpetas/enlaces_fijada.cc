#include "rumba/carpetas/enlaces_fijada.h"

#include <string>
#include <string_view>

#include "base/functional/callback_helpers.h"
#include "base/json/string_escape.h"
#include "base/strings/strcat.h"
#include "base/strings/utf_string_conversions.h"
#include "chrome/common/chrome_isolated_world_ids.h"
#include "content/public/browser/render_frame_host.h"
#include "content/public/browser/web_contents.h"
#include "content/public/browser/web_contents_observer.h"
#include "content/public/browser/web_contents_user_data.h"
#include "rumba/carpetas/datos_carpeta.h"
#include "url/gurl.h"

namespace rumba::carpetas {
namespace {

// `__rumbaCasa` es la página de la web fijada, o vacío si no lo está.
constexpr char kScript[] = R"JS((() => {
if (self.__rumbaEnlaces) return;
self.__rumbaEnlaces = true;
// Como EsSuPagina() en quedarse.cc.
const clave = u => {
  try {
    const d = new URL(u, location.href);
    return d.host.replace(/^www\./, '') + d.pathname.replace(/\/$/, '') + d.search;
  } catch { return ''; }
};
const web = u => new URL(u).hostname.replace(/^www\./, '');
// ¿Se va a otra página? Volver a la suya sí se deja a la web. Lo mismo que
// SeQueda(): de otra web (la de entrar en la cuenta) se vuelve a la suya.
const sale = u => {
  if (!self.__rumbaCasa || !/^https?:/.test(u)) return false;
  const casa = web(self.__rumbaCasa);
  if (web(u) === casa && web(location.href) !== casa) return false;
  const a = clave(u);
  return a !== clave(location.href) && a !== clave(self.__rumbaCasa);
};
// Lo que se pulsa para hacer algo, aunque esté dentro de un enlace o lo sea.
const MANDO = 'button,input,select,textarea,summary,[contenteditable=""],' +
    '[contenteditable=true],[role=button],[role=tab],[role=switch],' +
    '[role=checkbox],[aria-haspopup],[aria-expanded]';
addEventListener('click', e => {
  if (!e.isTrusted || e.button || e.ctrlKey || e.metaKey || e.shiftKey || e.altKey) return;
  for (const n of e.composedPath()) {
    if (n.nodeType !== 1) continue;
    if (n.matches(MANDO)) return;
    if ((n.localName === 'a' || n.localName === 'area') && typeof n.href === 'string' && n.href) {
      if (n.hasAttribute('download') || (n.target && n.target !== '_self') || !sale(n.href)) return;
      e.stopImmediatePropagation();
      e.preventDefault();
      open(n.href, '_blank', n.relList.contains('noreferrer') ? 'noreferrer' : 'noopener');
      return;
    }
  }
}, true);
if (!self.navigation) return;
// Una búsqueda en la caja de la web: la dirección nueva lleva lo escrito.
const buscado = u => {
  const d = new URL(u);
  const partes = [...d.searchParams.values()];
  try { partes.push(...d.pathname.split('/').map(p => decodeURIComponent(p.replace(/\+/g, ' ')))); } catch {}
  const llano = t => t.trim().toLowerCase();
  const dichas = new Set(partes.map(llano));
  return [...document.querySelectorAll('input,textarea')].some(c =>
      /^(search|text|textarea)$/.test(c.type) && llano(c.value).length > 1 &&
      c.getClientRects().length && dichas.has(llano(c.value)));
};
navigation.addEventListener('navigate', e => {
  const u = e.destination.url;
  if (e.hashChange || e.formData || !/^(push|replace)$/.test(e.navigationType) || !sale(u)) return;
  if (!e.destination.sameDocument) {
    // Que la web no se quede tampoco aquí con la navegación.
    if (e.userInitiated) e.stopImmediatePropagation();
    return;
  }
  if (e.navigationType !== 'push' || !navigator.userActivation.isActive || !buscado(u)) return;
  // Se busca en otra pestaña y el favorito vuelve a donde estaba.
  setTimeout(() => {
    if (clave(location.href) !== clave(u)) return;
    open(u, '_blank', 'noopener');
    history.back();
  });
});
})();)JS";

// En un chat cada conversación es un enlace: saldría una pestaña por cada una.
bool EsChat(const GURL& url) {
  return url.DomainIs("discord.com") || url.DomainIs("slack.com") ||
         url.DomainIs("messenger.com");
}

class Enlaces : public content::WebContentsObserver,
                public content::WebContentsUserData<Enlaces> {
 public:
  ~Enlaces() override = default;

  void Poner() {
    const std::string casa = Casa();
    content::RenderFrameHost* const marco =
        web_contents()->GetPrimaryMainFrame();
    if (casa == puesta_ || !marco->IsRenderFrameLive() ||
        !web_contents()->IsDocumentOnLoadCompletedInPrimaryMainFrame()) {
      // Si aún está cargando, se hace al terminar.
      return;
    }
    Ejecutar(casa);
  }

  // content::WebContentsObserver:
  void PrimaryMainDocumentElementAvailable() override {
    puesta_.clear();
    const std::string casa = Casa();
    if (!casa.empty()) {
      Ejecutar(casa);
    }
  }

  void DocumentOnLoadCompletedInPrimaryMainFrame() override { Poner(); }

 private:
  friend content::WebContentsUserData<Enlaces>;
  explicit Enlaces(content::WebContents* contenido)
      : content::WebContentsObserver(contenido),
        content::WebContentsUserData<Enlaces>(*contenido) {}

  std::string Casa() const {
    const GURL casa = EsFijada(web_contents())
                          ? PaginaFijada(web_contents()).url
                          : GURL();
    return casa.SchemeIsHTTPOrHTTPS() && !EsChat(casa) ? casa.spec()
                                                       : std::string();
  }

  void Ejecutar(const std::string& casa) {
    content::RenderFrameHost* const marco =
        web_contents()->GetPrimaryMainFrame();
    if (!marco->GetLastCommittedURL().SchemeIsHTTPOrHTTPS()) {
      return;
    }
    puesta_ = casa;
    marco->ExecuteJavaScriptInIsolatedWorld(
        base::UTF8ToUTF16(base::StrCat(
            {"self.__rumbaCasa = ", base::GetQuotedJSONString(casa), ";",
             kScript})),
        base::DoNothing(), ISOLATED_WORLD_ID_CHROME_INTERNAL);
  }

  // La que sabe el documento de ahora.
  std::string puesta_;

  WEB_CONTENTS_USER_DATA_KEY_DECL();
};

WEB_CONTENTS_USER_DATA_KEY_IMPL(Enlaces);

}  // namespace

void PonerEnlaces(content::WebContents* contenido) {
  Enlaces::GetOrCreateForWebContents(contenido)->Poner();
}

}  // namespace rumba::carpetas
