// Copyright 2026 Codingvibe. Rumba.

#include "rumba/escudos/peligrosas.h"

#include "rumba/escudos/actualizar_listas.h"
#include "rumba/escudos/estadisticas.h"

#include <algorithm>
#include <memory>
#include <set>
#include <string>
#include <string_view>
#include <utility>
#include <vector>

#include "base/files/file_path.h"
#include "base/files/file_util.h"
#include "base/functional/bind.h"
#include "base/functional/callback.h"
#include "base/logging.h"
#include "base/memory/weak_ptr.h"
#include "base/no_destructor.h"
#include "base/path_service.h"
#include "base/strings/escape.h"
#include "base/strings/strcat.h"
#include "base/strings/string_split.h"
#include "base/strings/string_util.h"
#include "base/task/thread_pool.h"
#include "base/unguessable_token.h"
#include "chrome/browser/browser_process.h"
#include "chrome/browser/profiles/profile.h"
#include "content/public/browser/navigation_controller.h"
#include "content/public/browser/navigation_handle.h"
#include "content/public/browser/navigation_throttle.h"
#include "content/public/browser/navigation_throttle_registry.h"
#include "content/public/browser/web_contents.h"
#include "content/public/common/referrer.h"
#include "third_party/blink/public/mojom/loader/referrer.mojom.h"
#include "net/base/net_errors.h"
#include "url/gurl.h"
#include "url/url_constants.h"

namespace rumba::escudos {

namespace {

// La lista: dominios ordenados, uno por línea, en una sola cadena (menos
// memoria que un conjunto de cadenas: unos 270 000 dominios ocupan ~9 MB).
struct Datos {
  std::string texto;
  std::vector<uint32_t> inicios;
};

// Lee rumba_peligrosas.txt: un dominio por línea; # empieza un comentario.
// También admite el formato hosts («0.0.0.0 dominio»).
Datos Leer() {
  Datos datos;
  const base::FilePath ruta = RutaLista("rumba_peligrosas.txt");
  std::string contenido;
  if (ruta.empty() || !base::ReadFileToString(ruta, &contenido)) {
    LOG(WARNING) << "Escudos: no se ha podido leer rumba_peligrosas.txt";
    return datos;
  }
  std::vector<std::string> dominios;
  for (std::string_view linea : base::SplitStringPiece(
           contenido, "\n", base::TRIM_WHITESPACE, base::SPLIT_WANT_NONEMPTY)) {
    if (linea.starts_with('#') || linea.starts_with('!')) {
      continue;
    }
    const size_t espacio = linea.find_last_of(" \t");
    if (espacio != std::string_view::npos) {
      linea = linea.substr(espacio + 1);
    }
    if (linea.empty() || linea.find('.') == std::string_view::npos) {
      continue;
    }
    dominios.push_back(base::ToLowerASCII(linea));
  }
  std::sort(dominios.begin(), dominios.end());
  dominios.erase(std::unique(dominios.begin(), dominios.end()),
                 dominios.end());
  datos.inicios.reserve(dominios.size());
  for (const std::string& d : dominios) {
    datos.inicios.push_back(static_cast<uint32_t>(datos.texto.size()));
    datos.texto += d;
    datos.texto += '\n';
  }
  VLOG(1) << "Escudos: " << dominios.size() << " webs peligrosas en la lista";
  return datos;
}

class Lista {
 public:
  static Lista& Get() {
    static base::NoDestructor<Lista> lista;
    return *lista;
  }

  bool cargada() const { return cargada_; }

  void CargarSiHaceFalta() {
    if (!cargada_) {
      Recargar();
    }
  }

  // También tras descargar una lista nueva: la anterior vale mientras tanto.
  void Recargar() {
    if (cargando_) {
      return;
    }
    cargando_ = true;
    base::ThreadPool::PostTaskAndReplyWithResult(
        FROM_HERE,
        {base::MayBlock(), base::TaskPriority::USER_BLOCKING,
         base::TaskShutdownBehavior::CONTINUE_ON_SHUTDOWN},
        base::BindOnce(&Leer),
        base::BindOnce(&Lista::AlLeer, base::Unretained(this)));
  }

  void AlCargar(base::OnceClosure callback) {
    if (cargada_) {
      std::move(callback).Run();
      return;
    }
    esperando_.push_back(std::move(callback));
    CargarSiHaceFalta();
  }

  // Si `host` o alguno de sus dominios padre está en la lista, devuelve cuál.
  std::string Buscar(std::string_view host) const {
    while (!host.empty()) {
      if (Esta(host)) {
        return std::string(host);
      }
      const size_t punto = host.find('.');
      if (punto == std::string_view::npos) {
        break;
      }
      host = host.substr(punto + 1);
    }
    return std::string();
  }

 private:
  friend class base::NoDestructor<Lista>;
  Lista() = default;

  std::string_view Dominio(size_t i) const {
    const size_t inicio = datos_.inicios[i];
    const size_t fin = datos_.texto.find('\n', inicio);
    return std::string_view(datos_.texto).substr(inicio, fin - inicio);
  }

  bool Esta(std::string_view host) const {
    size_t bajo = 0, alto = datos_.inicios.size();
    while (bajo < alto) {
      const size_t medio = (bajo + alto) / 2;
      const std::string_view d = Dominio(medio);
      if (d == host) {
        return true;
      }
      if (d < host) {
        bajo = medio + 1;
      } else {
        alto = medio;
      }
    }
    return false;
  }

  void AlLeer(Datos datos) {
    // Si una lista nueva no se puede leer, sigue la anterior.
    if (!datos.inicios.empty() || !cargada_) {
      datos_ = std::move(datos);
    }
    cargada_ = true;
    cargando_ = false;
    std::vector<base::OnceClosure> esperando;
    esperando.swap(esperando_);
    for (auto& callback : esperando) {
      std::move(callback).Run();
    }
  }

  Datos datos_;
  bool cargando_ = false;
  bool cargada_ = false;
  std::vector<base::OnceClosure> esperando_;
};

// Webs que el usuario ha decidido abrir de todos modos en esta sesión.
std::set<std::string>& Permitidas() {
  static base::NoDestructor<std::set<std::string>> permitidas;
  return *permitidas;
}

// Marca del enlace «Entrar de todos modos». Cambia en cada sesión, para que
// una web no pueda saltarse el aviso enlazando a sí misma con ella.
const std::string& Ficha() {
  static const base::NoDestructor<std::string> ficha(
      "rumba-continuar-" + base::UnguessableToken::Create().ToString());
  return *ficha;
}

std::string Pagina(const GURL& url, const std::string& dominio) {
  const bool es =
      base::StartsWith(g_browser_process->GetApplicationLocale(), "es");
  GURL::Replacements cambio;
  cambio.SetRefStr(Ficha());
  const std::string continuar =
      base::EscapeForHTML(url.ReplaceComponents(cambio).spec());
  const std::string web = base::EscapeForHTML(dominio);
  return base::StrCat(
      {"<!doctype html><html lang=\"", es ? "es" : "en",
       "\"><head><meta charset=\"utf-8\">"
       "<meta name=\"viewport\" content=\"width=device-width\">"
       "<title>",
       es ? "Web peligrosa" : "Dangerous site",
       "</title><style>"
       ":root{color-scheme:light dark;--fondo:#fff7f5;--texto:#3b1d17;"
       "--suave:#7a4b42;--coral:#e0533d}"
       "@media (prefers-color-scheme:dark){:root{--fondo:#2a1714;"
       "--texto:#fbe9e5;--suave:#d6aaa1;--coral:#ff6b57}}"
       "body{margin:0;min-height:100vh;display:grid;place-items:center;"
       "background:var(--fondo);color:var(--texto);"
       "font:16px/1.5 system-ui,sans-serif}"
       "main{max-width:34rem;padding:2rem}"
       "svg{width:56px;height:56px;color:var(--coral)}"
       "h1{font-size:1.6rem;margin:.6rem 0}"
       "p{color:var(--suave)}b{color:var(--texto)}"
       ".botones{display:flex;gap:1rem;align-items:center;margin-top:2rem;"
       "flex-wrap:wrap}"
       "button{font:inherit;font-weight:600;border:0;border-radius:999px;"
       "padding:.7rem 1.4rem;background:var(--coral);color:#fff;"
       "cursor:pointer}"
       "a{color:var(--suave);font-size:.9rem}"
       "</style></head><body><main>"
       "<svg viewBox=\"0 0 24 24\" fill=\"currentColor\" aria-hidden=\"true\">"
       "<path d=\"M12 2 4 5v6c0 5 3.4 9.7 8 11 4.6-1.3 8-6 8-11V5l-8-3zm-1 "
       "6h2v6h-2V8zm0 8h2v2h-2v-2z\"/></svg>"
       "<h1>",
       es ? "Rumba ha parado esta web" : "Rumba stopped this site",
       "</h1><p>",
       es ? "<b>" : "<b>", web,
       es ? "</b> aparece en una lista pública de webs de estafa o "
            "suplantación (<i>phishing</i>). Puede hacerse pasar por otra "
            "para robarte contraseñas, datos personales o dinero."
          : "</b> is on a public list of scam or phishing sites. It may "
            "pretend to be another site to steal your passwords, personal "
            "details or money.",
       "</p><div class=\"botones\">"
       "<button id=\"volver\" autofocus>",
       es ? "Volver a un sitio seguro" : "Back to safety",
       "</button><a href=\"", continuar, "\">",
       es ? "Entrar de todos modos" : "Visit anyway",
       "</a></div></main><script>"
       "document.getElementById('volver').onclick=function(){"
       "if(history.length>1){history.back();}else{location.replace("
       "'about:blank');}};"
       "</script></body></html>"});
}

class Aviso : public content::NavigationThrottle {
 public:
  explicit Aviso(content::NavigationThrottleRegistry& registro)
      : content::NavigationThrottle(registro) {}

  // content::NavigationThrottle:
  ThrottleCheckResult WillStartRequest() override { return Comprobar(); }
  ThrottleCheckResult WillRedirectRequest() override { return Comprobar(); }
  const char* GetNameForLogging() override { return "RumbaWebsPeligrosas"; }

 private:
  ThrottleCheckResult Comprobar() {
    const GURL& url = navigation_handle()->GetURL();
    if (!url.SchemeIsHTTPOrHTTPS()) {
      return PROCEED;
    }
    if (!Lista::Get().cargada()) {
      // Solo pasa justo al arrancar: se espera a la lista.
      Lista::Get().AlCargar(
          base::BindOnce(&Aviso::TrasCargar, weak_factory_.GetWeakPtr()));
      return DEFER;
    }
    return Decidir();
  }

  ThrottleCheckResult Decidir() {
    const GURL& url = navigation_handle()->GetURL();
    const std::string dominio = Lista::Get().Buscar(url.host());
    if (dominio.empty() || Permitidas().contains(dominio)) {
      return PROCEED;
    }
    if (url.has_ref() && url.ref() == Ficha()) {
      Permitidas().insert(dominio);
      return PROCEED;
    }
    Profile* perfil = Profile::FromBrowserContext(
        navigation_handle()->GetWebContents()->GetBrowserContext());
    if (perfil && !perfil->IsOffTheRecord()) {
      Sumar(perfil->GetPrefs(), Dato::kPeligrosas, 1);
    }
    return ThrottleCheckResult(BLOCK_REQUEST, net::ERR_BLOCKED_BY_CLIENT,
                               Pagina(url, dominio));
  }

  void TrasCargar() {
    const GURL& url = navigation_handle()->GetURL();
    if (Lista::Get().Buscar(url.host()).empty()) {
      Resume();  // Puede borrar este objeto.
      return;
    }
    // Una navegación en espera no puede acabar en una página de error: se
    // cancela y se vuelve a pedir, ya con la lista cargada.
    base::WeakPtr<content::WebContents> web =
        navigation_handle()->GetWebContents()->GetWeakPtr();
    content::NavigationController::LoadURLParams params(url);
    params.transition_type = navigation_handle()->GetPageTransition();
    params.referrer = content::Referrer(navigation_handle()->GetReferrer());
    CancelDeferredNavigation(CANCEL);  // Borra este objeto.
    if (web) {
      web->GetController().LoadURLWithParams(params);
    }
  }

  base::WeakPtrFactory<Aviso> weak_factory_{this};
};

}  // namespace

void RecargarPeligrosas() {
  Lista::Get().Recargar();
}

void AvisarDeWebsPeligrosas(content::NavigationThrottleRegistry& registro) {
  Lista::Get().CargarSiHaceFalta();
  content::NavigationHandle& navegacion = registro.GetNavigationHandle();
  if (!navegacion.IsInOutermostMainFrame()) {
    return;
  }
  registro.AddThrottle(std::make_unique<Aviso>(registro));
}

}  // namespace rumba::escudos
