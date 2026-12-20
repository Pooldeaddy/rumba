// La parte de los recordatorios que toca la ventana: avisar cuando toca (aviso
// del sistema, en Windows y en Mac), reabrir las pestañas pospuestas y
// confirmar en la ventana lo que se acaba de guardar. Se compila con el marco
// de la ventana: chrome/browser/ui/views/frame/BUILD.gn.

#ifndef RUMBA_RECORDATORIOS_AVISOS_H_
#define RUMBA_RECORDATORIOS_AVISOS_H_

#include <string>

#include "base/functional/callback.h"
#include "base/time/time.h"

class BrowserWindowInterface;
class Profile;

namespace rumba::recordatorios {

// Empieza a vigilar los recordatorios del perfil (una vez por perfil; se
// llama al abrir cada ventana).
void Vigilar(Profile* perfil);

// Guarda un recordatorio de texto y lo confirma en la ventana.
void Crear(BrowserWindowInterface* ventana,
           const std::u16string& que,
           base::Time cuando);

// Cierra la pestaña de delante y la vuelve a abrir en `cuando`.
void PosponerActiva(BrowserWindowInterface* ventana, base::Time cuando);

}  // namespace rumba::recordatorios

namespace rumba {

// Un aviso corto abajo en el centro de la web, con «Deshacer» si se da.
// Se va solo a los pocos segundos.
void AvisoEnVentana(BrowserWindowInterface* ventana,
                    const std::u16string& texto,
                    base::OnceClosure deshacer = base::OnceClosure());

}  // namespace rumba

#endif  // RUMBA_RECORDATORIOS_AVISOS_H_
