#ifndef RUMBA_CONCENTRACION_PILDORA_H_
#define RUMBA_CONCENTRACION_PILDORA_H_

#include "base/time/time.h"

class BrowserWindowInterface;

// La parte de la ventana del modo concentración: oculta el lateral y pone
// arriba, sobre la web, una píldora con el tiempo que queda y ✕. Se compila con
// el marco de la ventana (chrome/browser/ui/views/frame/BUILD.gn).
namespace rumba::concentracion {

// Empieza en las ventanas abiertas del perfil de `ventana`.
void EmpezarEnVentanas(BrowserWindowInterface* ventana,
                       base::TimeDelta duracion);

}  // namespace rumba::concentracion

#endif  // RUMBA_CONCENTRACION_PILDORA_H_
