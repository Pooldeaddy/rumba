// Mantiene cada pestaña de una ventana en la sesión de su espacio. Lo llama
// el selector de espacios cuando cambian las pestañas.

#ifndef RUMBA_SESIONES_SESIONES_VENTANA_H_
#define RUMBA_SESIONES_SESIONES_VENTANA_H_

#include <optional>

#include "components/tab_groups/tab_group_id.h"
#include "rumba/sesiones/sesiones.h"

class BrowserWindowInterface;
class TabStripModel;

namespace rumba::sesiones {

// Repasa todas las pestañas: las de un espacio toman su sesión; los favoritos,
// que se comparten entre espacios, la del perfil.
void Sincronizar(TabStripModel* modelo);

// Antes de que una pestaña nueva cargue nada. `espacio`: en el que se va a
// abrir, si se sabe; si no, el activo. `origen`: la pestaña que la abre, para
// las ventanas emergentes, que no tienen espacios.
void AlCrearPestana(content::WebContents* contenido,
                    BrowserWindowInterface* ventana,
                    std::optional<tab_groups::TabGroupId> espacio,
                    const content::WebContents* origen);

// Enciende o apaga la sesión propia de un espacio, y recarga sus pestañas. Al
// apagarla se borran sus datos.
void PonerSesionPropia(TabStripModel* modelo,
                       const tab_groups::TabGroupId& espacio,
                       bool propia);
bool TieneSesionPropia(const tab_groups::TabGroupId& espacio);

}  // namespace rumba::sesiones

#endif  // RUMBA_SESIONES_SESIONES_VENTANA_H_
