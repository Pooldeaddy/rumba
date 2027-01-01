// Las ventanas de un perfil enseñan los mismos espacios, con las mismas webs
// fijadas y carpetas, y los mismos favoritos. Las pestañas del día son de cada
// una. Una ventana nueva sale ya con todo, también si es la primera que se abre
// después de cerrarlas todas (en Mac, Rumba sigue abierta). Ver
// docs/espacios.md.

#ifndef RUMBA_SINCRO_VENTANAS_H_
#define RUMBA_SINCRO_VENTANAS_H_

#include <optional>

#include "components/tab_groups/tab_group_id.h"

class BrowserWindowInterface;
class Profile;
class TabStripModel;

namespace rumba::ventanas {

// Mira qué ha cambiado en cada ventana y lo lleva a las demás. False si ahora
// no se puede (se está arrastrando, recuperando la sesión o cerrando una
// ventana): se vuelve a intentar solo.
bool PonerAlDia(Profile* perfil);
// Lo mismo, dentro de un momento.
void Programar(Profile* perfil);

// En una ventana recién rellenada, el espacio que se estaba viendo en la otra.
std::optional<tab_groups::TabGroupId> EspacioAlAbrir(Profile* perfil,
                                                     TabStripModel* modelo);

// Se va a quitar ese espacio a propósito: también de las demás ventanas. Si
// solo desaparece de una (se cierra su última pestaña), vuelve a salir.
void Quitar(Profile* perfil, const tab_groups::TabGroupId& espacio);

// La que habla por todas al sincronizar con otros dispositivos y al hacer
// copias: la que lleva más tiempo abierta. Nula si no hay ninguna.
BrowserWindowInterface* Principal(Profile* perfil);

}  // namespace rumba::ventanas

#endif  // RUMBA_SINCRO_VENTANAS_H_
