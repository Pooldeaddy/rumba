// Aviso entre quien pide importar desde Arc (la bienvenida, la barra de
// comandos) y quien lo hace (la ventana del navegador, que tiene las
// pestañas). La petición se guarda hasta que una ventana de ese perfil la
// recoge: en el primer arranque, la ventana aún no existe al pedirla.

#ifndef RUMBA_IMPORTAR_ARC_AVISO_H_
#define RUMBA_IMPORTAR_ARC_AVISO_H_

#include "base/callback_list.h"
#include "base/functional/callback_forward.h"

class BrowserWindowInterface;

namespace rumba::importar_arc {

// `perfil` solo se usa para comparar (es el Profile o BrowserContext).
void Pedir(const void* perfil);

// Verdadero si había una petición para `perfil`; la retira.
bool Tomar(const void* perfil);

// Avisa a las ventanas abiertas de que hay una petición nueva.
base::CallbackListSubscription AlPedir(base::RepeatingClosure aviso);

// Exportar e importar el archivo de espacios de una ventana. Lo hace
// archivo.cc, que se compila con el selector de espacios; este lo registra al
// crearse, y así la barra de comandos puede pedirlo sin depender de él.
using AccionVentana = void (*)(BrowserWindowInterface*);
void RegistrarArchivo(AccionVentana exportar, AccionVentana importar);
void ExportarArchivo(BrowserWindowInterface* ventana);
void ImportarArchivo(BrowserWindowInterface* ventana);

}  // namespace rumba::importar_arc

#endif  // RUMBA_IMPORTAR_ARC_AVISO_H_
