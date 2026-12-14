// Aviso entre quien pide importar desde Arc (la bienvenida, la barra de
// comandos) y quien lo hace (la ventana del navegador, que tiene las
// pestañas). La petición se guarda hasta que una ventana de ese perfil la
// recoge: en el primer arranque, la ventana aún no existe al pedirla.

#ifndef RUMBA_IMPORTAR_ARC_AVISO_H_
#define RUMBA_IMPORTAR_ARC_AVISO_H_

#include "base/callback_list.h"
#include "base/functional/callback_forward.h"

namespace rumba::importar_arc {

// `perfil` solo se usa para comparar (es el Profile o BrowserContext).
void Pedir(const void* perfil);

// Verdadero si había una petición para `perfil`; la retira.
bool Tomar(const void* perfil);

// Avisa a las ventanas abiertas de que hay una petición nueva.
base::CallbackListSubscription AlPedir(base::RepeatingClosure aviso);

}  // namespace rumba::importar_arc

#endif  // RUMBA_IMPORTAR_ARC_AVISO_H_
