// Sesiones separadas: un espacio puede tener las suyas, con sus propias
// cookies, inicios de sesión y datos de las webs, aparte de los demás. Así se
// puede estar en dos cuentas de la misma web a la vez, sin otro perfil ni otra
// ventana.
//
// Cada sesión es una partición de almacenamiento de Chromium. La pestaña lleva
// puesto de qué sesión es y la navegación la usa (parche de
// content/browser/renderer_host/navigation_request.cc). La sesión vacía es la
// normal del perfil. Ver docs/sesiones-por-espacio.md.

#ifndef RUMBA_SESIONES_SESIONES_H_
#define RUMBA_SESIONES_SESIONES_H_

#include <map>
#include <string>
#include <unordered_set>

#include "base/files/file_path.h"
#include "base/functional/callback_forward.h"
#include "base/time/time.h"
#include "components/tab_groups/tab_group_id.h"

class PrefRegistrySimple;
class PrefService;

namespace content {
class BrowserContext;
class WebContents;
}

namespace rumba::sesiones {

// Clave de los datos de una pestaña en la sesión guardada.
inline constexpr char kClaveSesion[] = "rumba_sesion";

void RegistrarPreferencias(PrefRegistrySimple* registro);

// La sesión de una pestaña; vacía si es la del perfil.
std::string IdDe(const content::WebContents* contenido);

// Le pone la sesión a una pestaña, sin recargarla. Para una pestaña que ya
// tiene una página abierta, usa Cambiar().
void Asignar(content::WebContents* contenido, const std::string& id);

// Le cambia la sesión a una pestaña y, si tenía una web abierta, la vuelve a
// cargar con la nueva. Se pierde su historial de atrás y adelante, que era de
// la otra sesión.
void Cambiar(content::WebContents* contenido, const std::string& id);

// La sesión de un espacio. Falso si aún no se conoce.
bool DeEspacio(const tab_groups::TabGroupId& espacio, std::string* id);
void PonerEspacio(const tab_groups::TabGroupId& espacio,
                  const std::string& id);
void OlvidarEspacio(const tab_groups::TabGroupId& espacio);

// Una sesión nueva, sin datos. Devuelve su identificador y lo apunta en las
// preferencias del perfil.
std::string Nueva(PrefService* preferencias);

// Apunta que la sesión se sigue usando. Las que llevan un mes sin usarse se
// borran con BorrarAbandonadas().
void MarcarUso(PrefService* preferencias, const std::string& id);
void BorrarAbandonadas(content::BrowserContext* contexto,
                       PrefService* preferencias);

// Borra los datos de una sesión para siempre.
void Eliminar(content::BrowserContext* contexto,
              PrefService* preferencias,
              const std::string& id);

// «Borrar datos de navegación» también borra los de todas las sesiones.
// `datos`: los tipos de BrowsingDataRemover. Llama siempre a `al_terminar`.
void BorrarDatos(content::BrowserContext* contexto,
                 PrefService* preferencias,
                 uint64_t datos,
                 base::Time desde,
                 base::Time hasta,
                 base::OnceClosure al_terminar);

// Carpetas de las sesiones conocidas, para que la limpieza de Chromium no las
// borre por no ser de ninguna extensión.
std::unordered_set<base::FilePath> Carpetas(content::BrowserContext* contexto,
                                            PrefService* preferencias);

// Guardar y recuperar con la pestaña.
std::string ParaSesion(const content::WebContents* contenido);
void RestaurarDeSesion(content::WebContents* contenido,
                       const std::map<std::string, std::string>& datos);

// Verdadero si la pestaña viene de una sesión guardada y aún no se ha mirado.
// Lo retira.
bool TomarRestaurada(content::WebContents* contenido);

}  // namespace rumba::sesiones

#endif  // RUMBA_SESIONES_SESIONES_H_
