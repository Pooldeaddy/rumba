// Cómo se llaman las cosas de los espacios. Chromium los llama «grupos de
// pestañas»; en el editor del punto y al eliminarlos se dicen así.

#ifndef RUMBA_ESPACIOS_TEXTOS_H_
#define RUMBA_ESPACIOS_TEXTOS_H_

#include <string>

namespace rumba::espacios {

std::u16string TextoNombre();
std::u16string TextoNuevaPestana();
std::u16string TextoVentana();
std::u16string TextoSesion();
std::u16string TextoEliminar(int espacios = 1);

// Los avisos de antes de eliminarlos.
std::u16string TituloEliminar(int espacios);
std::u16string CuerpoEliminar(int espacios);
// Cerrar la última pestaña de un espacio también lo elimina.
std::u16string TituloUltimaPestana(int espacios);
std::u16string CuerpoUltimaPestana(int espacios);

}  // namespace rumba::espacios

#endif  // RUMBA_ESPACIOS_TEXTOS_H_
