// Los espacios de una ventana, para quien no es el lateral: las reglas de
// enlaces, las ventanas pequeñas, la biblioteca. Un espacio es un grupo de
// pestañas (ver selector_espacios.h).

#ifndef RUMBA_ESPACIOS_MODELO_ESPACIOS_H_
#define RUMBA_ESPACIOS_MODELO_ESPACIOS_H_

#include <optional>
#include <string>
#include <vector>

#include "components/tab_groups/tab_group_color.h"
#include "components/tab_groups/tab_group_id.h"

class BrowserWindowInterface;
class Profile;
class TabStripModel;

namespace rumba::espacios {

struct Espacio {
  tab_groups::TabGroupId id;
  std::u16string nombre;
  tab_groups::TabGroupColorId color;
  bool activo = false;
  int pestanas = 0;
};

// En el orden en que están en el lateral.
std::vector<Espacio> Lista(const TabStripModel* modelo);

// El espacio con ese nombre, sin distinguir mayúsculas.
std::optional<tab_groups::TabGroupId> Buscar(const TabStripModel* modelo,
                                             const std::u16string& nombre);

std::u16string NombreDe(const TabStripModel* modelo,
                        const tab_groups::TabGroupId& id);

// La última ventana normal que se ha usado de ese perfil, o nula.
BrowserWindowInterface* UltimaVentana(Profile* perfil);

}  // namespace rumba::espacios

#endif  // RUMBA_ESPACIOS_MODELO_ESPACIOS_H_
