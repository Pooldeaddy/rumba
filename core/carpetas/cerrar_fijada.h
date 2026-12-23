// Cerrar una web fijada, como en Arc: no se va del lateral. Vuelve a su
// página y se apaga, sin gastar memoria, hasta que se pulse. Si ya estaba
// apagada, cerrarla la quita.

#ifndef RUMBA_CARPETAS_CERRAR_FIJADA_H_
#define RUMBA_CARPETAS_CERRAR_FIJADA_H_

#include <memory>

#include "components/tabs/public/tab_interface.h"
#include "rumba/carpetas/datos_carpeta.h"

class TabStripModel;

namespace content {
class WebContents;
}

namespace rumba::carpetas {

// Dice si lo ha hecho. Si no, hay que cerrar la pestaña de verdad: no está
// fijada, ya estaba apagada, es media vista dividida o no tiene página.
bool CerrarFijada(TabStripModel* modelo, tabs::TabHandle pestana);

// Otra pestaña como `contenido`, con su sesión, sin cargar y solo con esa
// página. Falta ponerla en la ventana y, después, darle el título.
std::unique_ptr<content::WebContents> CrearApagada(
    TabStripModel* modelo,
    content::WebContents* contenido,
    const Pagina& pagina);

// ¿Se quedaría en el lateral al cerrarla?
bool SeApagaAlCerrar(const TabStripModel* modelo, tabs::TabHandle pestana);

// ¿Se ha ido de la página con la que se fijó?
bool EstaEnOtraPagina(const TabStripModel* modelo, tabs::TabHandle pestana);
void VolverASuPagina(TabStripModel* modelo, tabs::TabHandle pestana);
// Deja fijada la que se está viendo.
void FijarEstaPagina(TabStripModel* modelo, tabs::TabHandle pestana);

}  // namespace rumba::carpetas

#endif  // RUMBA_CARPETAS_CERRAR_FIJADA_H_
