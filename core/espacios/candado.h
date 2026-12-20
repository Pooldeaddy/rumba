// Espacios con candado: para entrar hace falta Windows Hello (PIN, cara o
// huella) o, en Mac, Touch ID o la contraseña del equipo. Mientras está
// cerrado se tapan la web y la lista de pestañas. Se vuelve a cerrar al
// suspender o bloquear el equipo, tras 5 minutos sin usarlo y con «Bloquear
// ahora». Ver docs/espacios-con-candado.md.
//
// Se compila con el marco de la ventana: chrome/browser/ui/views/frame.

#ifndef RUMBA_ESPACIOS_CANDADO_H_
#define RUMBA_ESPACIOS_CANDADO_H_

#include <string>

class BrowserView;
class BrowserWindowInterface;
class Profile;

namespace rumba::candado {

// Lo engancha a la ventana (desde BrowserView::AddedToWidget).
void Vigilar(BrowserView* vista);

bool ConCandado(Profile* perfil, const std::u16string& espacio);

// Pone o quita el candado del espacio de delante.
void AlternarEnActivo(BrowserWindowInterface* ventana);

// Cierra todos los espacios con candado.
void BloquearAhora(Profile* perfil);

}  // namespace rumba::candado

#endif  // RUMBA_ESPACIOS_CANDADO_H_
