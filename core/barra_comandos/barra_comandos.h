#ifndef RUMBA_BARRA_COMANDOS_BARRA_COMANDOS_H_
#define RUMBA_BARRA_COMANDOS_BARRA_COMANDOS_H_

#include "base/functional/callback_forward.h"

class BrowserWindowInterface;

namespace views {
class View;
}

// Barra de comandos de Rumba (Ctrl+T), como la de Arc: un cuadro centrado
// sobre la web para escribir una dirección o una búsqueda, o elegir una
// acción de Rumba. Ver docs/barra-comandos.md.
//
// Se compila dentro del destino `browser_view` de Chromium (parche 0008)
// para poder usar el autocompletado sin dependencias circulares.
namespace rumba {

// Abre la barra centrada sobre `ancla` (la web). `ocultar_barra` oculta o
// enseña el lateral.
void AbrirBarraComandos(views::View* ancla,
                        BrowserWindowInterface* browser,
                        base::RepeatingClosure ocultar_barra);

}  // namespace rumba

#endif  // RUMBA_BARRA_COMANDOS_BARRA_COMANDOS_H_
