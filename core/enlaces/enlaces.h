// Reglas de enlaces: las webs que se abren siempre en un espacio. Y las
// ventanas pequeñas, para mirar un enlace sin meterlo en ningún espacio. Ver
// docs/enlaces.md.

#ifndef RUMBA_ENLACES_ENLACES_H_
#define RUMBA_ENLACES_ENLACES_H_

#include <optional>

#include "components/tab_groups/tab_group_id.h"
#include "rumba/enlaces/reglas.h"
#include "ui/gfx/geometry/rect.h"

class BrowserWindowInterface;
class GURL;

namespace rumba::enlaces {

// El espacio al que va una dirección en esa ventana. Sin valor si no hay
// regla o si el espacio no existe.
std::optional<tab_groups::TabGroupId> EspacioPara(
    BrowserWindowInterface* ventana,
    const GURL& url);

// El botón «Abrir en…» de las ventanas pequeñas. Lo pone boton_mini.cc, que se
// compila con la barra de herramientas y se registra aquí.
using PonerBoton = void (*)(BrowserWindowInterface*);
void RegistrarBoton(PonerBoton poner);
void PrepararVentanaPequena(BrowserWindowInterface* ventana);

// Vista previa de un enlace (docs/vista-previa.md): si Mayús+clic en esa
// ventana la abre en lugar de una ventana nueva, y el sitio que ocupa, centrada
// sobre ella.
bool MayusAbreVistaPrevia(BrowserWindowInterface* ventana, const GURL& url);
gfx::Rect ZonaVistaPrevia(BrowserWindowInterface* ventana);

}  // namespace rumba::enlaces

#endif  // RUMBA_ENLACES_ENLACES_H_
