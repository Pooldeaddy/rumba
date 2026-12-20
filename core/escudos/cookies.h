#ifndef RUMBA_ESCUDOS_COOKIES_H_
#define RUMBA_ESCUDOS_COOKIES_H_

namespace content {
class NavigationHandle;
}

// Rechaza los avisos de cookies: busca en la página el botón de rechazar
// (o «solo las necesarias») de los gestores de consentimiento más usados, o
// uno con ese texto dentro de un aviso de cookies, y lo pulsa. Nunca pulsa
// «Aceptar». Ver docs/escudos.md, «Avisos de cookies».
//
// Lo llama cosmetico.cc al terminar cada navegación, en todos los marcos, si
// los escudos están puestos en la web.
namespace rumba::escudos {

inline constexpr char kPrefRechazarCookies[] =
    "rumba.escudos.rechazar_cookies";

void RechazarCookies(content::NavigationHandle* navegacion);

}  // namespace rumba::escudos

#endif  // RUMBA_ESCUDOS_COOKIES_H_
