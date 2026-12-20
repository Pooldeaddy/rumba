#include "rumba/concentracion/freno.h"

#include <algorithm>
#include <set>
#include <string_view>

#include "base/no_destructor.h"
#include "base/strings/escape.h"
#include "base/strings/strcat.h"
#include "base/strings/string_number_conversions.h"
#include "base/strings/string_util.h"
#include "base/strings/stringprintf.h"
#include "base/unguessable_token.h"
#include "base/values.h"
#include "chrome/browser/browser_process.h"
#include "chrome/browser/profiles/profile.h"
#include "components/prefs/pref_service.h"
#include "content/public/browser/navigation_handle.h"
#include "content/public/browser/navigation_throttle.h"
#include "content/public/browser/navigation_throttle_registry.h"
#include "content/public/browser/web_contents.h"
#include "net/base/net_errors.h"
#include "rumba/concentracion/concentracion.h"
#include "url/gurl.h"
#include "rumba/idioma/idioma.h"

namespace rumba::concentracion {
namespace {

// Las abiertas con «Entrar igual», mientras dura la concentración que las
// dejó pasar (se reconoce por su hora de fin).
struct Permitidas {
  base::Time fin;
  std::set<std::string> dominios;
};

std::set<std::string>& PermitidasHasta(base::Time fin) {
  static base::NoDestructor<Permitidas> permitidas;
  if (permitidas->fin != fin) {
    permitidas->fin = fin;
    permitidas->dominios.clear();
  }
  return permitidas->dominios;
}

// Marca del enlace «Entrar igual», distinta en cada sesión.
const std::string& Ficha() {
  static const base::NoDestructor<std::string> ficha(
      "rumba-concentracion-" + base::UnguessableToken::Create().ToString());
  return *ficha;
}

// El dominio de la lista que coincide con `host`, o vacío.
std::string Distrae(const PrefService* prefs, std::string_view host) {
  if (base::StartsWith(host, "www.")) {
    host.remove_prefix(4);
  }
  for (const base::Value& valor : prefs->GetList(kPrefWebs)) {
    const std::string* dominio = valor.GetIfString();
    if (!dominio || dominio->empty()) {
      continue;
    }
    if (host == *dominio ||
        (host.size() > dominio->size() && host.ends_with(*dominio) &&
         host[host.size() - dominio->size() - 1] == '.')) {
      return *dominio;
    }
  }
  return std::string();
}

std::string Pagina(const PrefService* prefs,
                   const GURL& url,
                   const std::string& dominio) {
  GURL::Replacements cambio;
  cambio.SetRefStr(Ficha());
  const std::string entrar =
      base::EscapeForHTML(url.ReplaceComponents(cambio).spec());
  const int minutos =
      std::max<int>(1, (Quedan(prefs) + base::Seconds(59)).InMinutes());
  std::string quedan = idioma::Texto8("Quedan $1 min", "$1 min left");
  base::ReplaceFirstSubstringAfterOffset(&quedan, 0, "$1",
                                         base::NumberToString(minutos));
  return base::StrCat(
      {"<!doctype html><html lang=\"", idioma::Codigo(),
       "\"><head><meta charset=\"utf-8\">"
       "<meta name=\"viewport\" content=\"width=device-width\"><title>",
       idioma::Texto8("Estás concentrado", "You're focusing"),
       "</title><style>"
       ":root{color-scheme:light dark;--fondo:#f6f5f2;--texto:#22211f;"
       "--suave:#6b6861;--acento:#e0533d}"
       "@media (prefers-color-scheme:dark){:root{--fondo:#1c1b1a;"
       "--texto:#f2efe9;--suave:#a9a49b;--acento:#ff6b57}}"
       "body{margin:0;min-height:100vh;display:grid;place-items:center;"
       "background:var(--fondo);color:var(--texto);"
       "font:16px/1.5 system-ui,sans-serif;text-align:center}"
       "main{max-width:32rem;padding:2rem}"
       "svg{width:52px;height:52px;color:var(--acento)}"
       "h1{font-size:1.6rem;margin:.6rem 0 .2rem}"
       ".quedan{font-size:1.1rem;font-weight:600;color:var(--acento)}"
       "p{color:var(--suave)}b{color:var(--texto)}"
       ".botones{display:flex;gap:1.2rem;align-items:center;"
       "justify-content:center;margin-top:2rem;flex-wrap:wrap}"
       "button{font:inherit;font-weight:600;border:0;border-radius:999px;"
       "padding:.7rem 1.4rem;background:var(--acento);color:#fff;"
       "cursor:pointer}"
       "a{color:var(--suave);font-size:.9rem}"
       "</style></head><body><main>"
       "<svg viewBox=\"0 0 24 24\" fill=\"none\" stroke=\"currentColor\" "
       "stroke-width=\"2\" aria-hidden=\"true\"><circle cx=\"12\" cy=\"12\" "
       "r=\"9\"/><circle cx=\"12\" cy=\"12\" r=\"5\"/><circle cx=\"12\" "
       "cy=\"12\" r=\"1\" fill=\"currentColor\"/></svg>"
       "<h1>",
       idioma::Texto8("Estás concentrado", "You're focusing"),
       "</h1><div class=\"quedan\">", quedan, "</div><p><b>",
       base::EscapeForHTML(dominio), "</b>",
       idioma::Texto8(" está en tu lista de webs que distraen. Vuelve cuando acabes.", " is on your list of distracting sites. Come back when you're "
            "done."),
       "</p><div class=\"botones\"><button id=\"volver\" autofocus>",
       idioma::Texto8("Volver", "Go back"), "</button><a href=\"", entrar, "\">",
       idioma::Texto8("Entrar igual", "Visit anyway"),
       "</a></div></main><script>"
       "document.getElementById('volver').onclick=function(){"
       "if(history.length>1){history.back();}else{location.replace("
       "'about:blank');}};"
       "</script></body></html>"});
}

class Freno : public content::NavigationThrottle {
 public:
  explicit Freno(content::NavigationThrottleRegistry& registro)
      : content::NavigationThrottle(registro) {}

  // content::NavigationThrottle:
  ThrottleCheckResult WillStartRequest() override { return Comprobar(); }
  ThrottleCheckResult WillRedirectRequest() override { return Comprobar(); }
  const char* GetNameForLogging() override { return "RumbaConcentracion"; }

 private:
  ThrottleCheckResult Comprobar() {
    const GURL& url = navigation_handle()->GetURL();
    if (!url.SchemeIsHTTPOrHTTPS()) {
      return PROCEED;
    }
    const PrefService* prefs =
        Profile::FromBrowserContext(
            navigation_handle()->GetWebContents()->GetBrowserContext())
            ->GetPrefs();
    if (!Activa(prefs)) {
      return PROCEED;
    }
    const std::string dominio = Distrae(prefs, url.host());
    std::set<std::string>& permitidas =
        PermitidasHasta(prefs->GetTime(kPrefFin));
    if (dominio.empty() || permitidas.contains(dominio)) {
      return PROCEED;
    }
    if (url.has_ref() && url.ref() == Ficha()) {
      permitidas.insert(dominio);
      return PROCEED;
    }
    return ThrottleCheckResult(BLOCK_REQUEST, net::ERR_BLOCKED_BY_CLIENT,
                               Pagina(prefs, url, dominio));
  }
};

}  // namespace

void FrenarDistracciones(content::NavigationThrottleRegistry& registro) {
  if (!registro.GetNavigationHandle().IsInOutermostMainFrame()) {
    return;
  }
  registro.AddThrottle(std::make_unique<Freno>(registro));
}

}  // namespace rumba::concentracion
