#ifndef RUMBA_ESCUDOS_EXCEPCIONES_H_
#define RUMBA_ESCUDOS_EXCEPCIONES_H_

#include <string>

class GURL;
class HostContentSettingsMap;

// Webs en las que no actúan los escudos. Se guardan en el ajuste «Anuncios» de
// Chromium (Permitir quita los escudos), que ya tiene su lista en
// rumba://settings/content/ads. Valen para la web entera, con sus subdominios.
namespace rumba::escudos {

// Parte de la configuración con la lista, para chrome::ShowSettingsSubPage().
inline constexpr char kPaginaExcepciones[] = "content/ads";

// Si los escudos pueden actuar en `url` (http o https).
bool PuedenActuar(const GURL& url);

bool Quitados(const HostContentSettingsMap* mapa, const GURL& url);

// Quita los escudos en la web de `url`; con `solo_sesion`, hasta cerrar Rumba.
void Quitar(HostContentSettingsMap* mapa, const GURL& url, bool solo_sesion);

// Los vuelve a poner.
void Poner(HostContentSettingsMap* mapa, const GURL& url);

// El nombre de la web para enseñarlo: «elpais.com».
std::u16string NombreWeb(const GURL& url);

}  // namespace rumba::escudos

#endif  // RUMBA_ESCUDOS_EXCEPCIONES_H_
