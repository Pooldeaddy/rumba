// Submenú «Recuérdamela» del clic derecho en una pestaña: la cierra y la
// vuelve a abrir cuando toca, con un aviso. Lo hace avisos.cc, que se compila
// con la ventana y se registra aquí al arrancar.

#ifndef RUMBA_RECORDATORIOS_MENU_H_
#define RUMBA_RECORDATORIOS_MENU_H_

#include <memory>
#include <string>
#include <vector>

#include "base/time/time.h"
#include "components/tabs/public/tab_interface.h"

class TabStripModel;

namespace ui {
class SimpleMenuModel;
}

namespace rumba::recordatorios {

using Posponer = void (*)(TabStripModel* modelo,
                          const std::vector<tabs::TabHandle>& pestanas,
                          base::Time cuando);
void RegistrarPosponer(Posponer posponer);

// Nulo si aún no hay quien pospone o el perfil es de incógnito.
std::unique_ptr<ui::SimpleMenuModel> CrearMenu(
    TabStripModel* modelo,
    std::vector<tabs::TabHandle> pestanas);
std::u16string TituloMenu();

// Las horas que ofrece el menú (y la barra de comandos): dentro de una hora,
// esta tarde o esta noche, mañana a las 9 y el lunes a las 9.
struct Opcion {
  std::u16string nombre;
  base::Time cuando;
};
std::vector<Opcion> Opciones(base::Time ahora);

}  // namespace rumba::recordatorios

#endif  // RUMBA_RECORDATORIOS_MENU_H_
