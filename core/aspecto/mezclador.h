#ifndef RUMBA_ASPECTO_MEZCLADOR_H_
#define RUMBA_ASPECTO_MEZCLADOR_H_

#include "ui/color/color_provider_key.h"

namespace ui {
class ColorProvider;
}

namespace rumba {

// Colores de la ventana de Rumba: los neutros de WinUI en Windows y los de
// macOS en Mac, en lugar de los tonos que calcula Chromium. Se llama al final
// de AddChromeColorMixers (parche 0021).
void AnadirMezclador(ui::ColorProvider* proveedor,
                     const ui::ColorProviderKey& key);

}  // namespace rumba

#endif  // RUMBA_ASPECTO_MEZCLADOR_H_
