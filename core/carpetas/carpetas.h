// Operaciones con las carpetas de una ventana. Mantienen juntas las pestañas
// de cada carpeta, dentro de su espacio, y lo guardan con la sesión.

#ifndef RUMBA_CARPETAS_CARPETAS_H_
#define RUMBA_CARPETAS_CARPETAS_H_

#include <string>
#include <vector>

#include "components/tab_groups/tab_group_id.h"
#include "components/tabs/public/tab_interface.h"
#include "rumba/carpetas/datos_carpeta.h"

class TabStripModel;

namespace rumba::carpetas {

bool EnEspanol();

std::string IdEn(const TabStripModel* modelo, int indice);

// Las carpetas de un espacio, en orden.
std::vector<std::string> Lista(const TabStripModel* modelo,
                               const tab_groups::TabGroupId& espacio);

// Una carpeta nueva con esas pestañas, donde esté la primera. Sin nombre, se
// llama «Carpeta nueva».
std::string Crear(TabStripModel* modelo,
                  const std::vector<tabs::TabHandle>& pestanas,
                  const std::u16string& nombre = std::u16string());

// Lleva las pestañas al final de la carpeta.
void Meter(TabStripModel* modelo,
           const std::vector<tabs::TabHandle>& pestanas,
           const std::string& id);

// Saca las pestañas de su carpeta y las deja justo debajo.
void Sacar(TabStripModel* modelo,
           const std::vector<tabs::TabHandle>& pestanas);

// Cambia la carpeta de las pestañas sin moverlas (al arrastrarlas, el sitio
// ya lo ha puesto el arrastre).
void AsignarSinMover(const std::vector<tabs::TabHandle>& pestanas,
                     const std::string& id);

void Renombrar(TabStripModel* modelo,
               const std::string& id,
               const std::u16string& nombre);
void Plegar(TabStripModel* modelo, const std::string& id, bool plegada);

// Quita la carpeta y deja sus pestañas donde están.
void Deshacer(TabStripModel* modelo, const std::string& id);

// Cierra la carpeta con sus pestañas. Se recuperan con Ctrl+Mayús+T.
void Cerrar(TabStripModel* modelo, const std::string& id);

// Sube o baja la carpeta entera un puesto dentro de su espacio.
bool Mover(TabStripModel* modelo, const std::string& id, bool arriba);

// Pestañas de la carpeta, por índices: [primera, primera + cuantas).
struct Tramo {
  int primera = -1;
  int cuantas = 0;
};
Tramo TramoDe(const TabStripModel* modelo, const std::string& id);

// Deja las carpetas en orden después de cambios que no pasan por aquí: una
// pestaña abierta en medio de una carpeta entra en ella, y una que se ha
// quedado lejos, fijada o en otro espacio, sale.
void Normalizar(TabStripModel* modelo);

// Mientras se arrastran pestañas, Normalizar() no hace nada.
void PonerArrastre(bool en_curso);

// La siguiente vez que el lateral dibuje esa carpeta, se abre para escribir
// su nombre.
void PedirNombre(const std::string& id);
bool TomarPeticionDeNombre(const std::string& id);

}  // namespace rumba::carpetas

#endif  // RUMBA_CARPETAS_CARPETAS_H_
