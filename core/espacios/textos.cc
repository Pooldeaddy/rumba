#include "rumba/espacios/textos.h"

#include "base/strings/string_util.h"
#include "chrome/browser/browser_process.h"

namespace rumba::espacios {
namespace {

std::u16string T(const char16_t* es, const char16_t* en) {
  return base::StartsWith(g_browser_process->GetApplicationLocale(), "es") ? es
                                                                           : en;
}

}  // namespace

std::u16string TextoNombre() {
  return T(u"Nombre del espacio", u"Space name");
}

std::u16string TextoNuevaPestana() {
  return T(u"Nueva pestaña en el espacio", u"New tab in this space");
}

std::u16string TextoVentana() {
  return T(u"Mover el espacio a una ventana nueva",
           u"Move this space to a new window");
}

std::u16string TextoSesion() {
  return T(u"Sesión propia y enlaces…", u"Own session and links…");
}

std::u16string TextoEliminar(int espacios) {
  return espacios > 1 ? T(u"Eliminar los espacios", u"Delete spaces")
                      : T(u"Eliminar el espacio", u"Delete space");
}

std::u16string TituloEliminar(int espacios) {
  return espacios > 1 ? T(u"¿Eliminar los espacios?", u"Delete these spaces?")
                      : T(u"¿Eliminar el espacio?", u"Delete this space?");
}

std::u16string CuerpoEliminar(int espacios) {
  return espacios > 1
             ? T(u"Se cierran sus pestañas, también las de sus carpetas. Si "
                 u"tienen sesión propia, habrá que volver a entrar en sus "
                 u"cuentas.",
                 u"Their tabs are closed, including those in folders. If they "
                 u"have their own session, you will have to sign in again.")
             : T(u"Se cierran sus pestañas, también las de sus carpetas. Si "
                 u"tiene sesión propia, habrá que volver a entrar en sus "
                 u"cuentas.",
                 u"Its tabs are closed, including those in folders. If it has "
                 u"its own session, you will have to sign in again.");
}

std::u16string TituloUltimaPestana(int espacios) {
  return espacios > 1
             ? T(u"¿Cerrar y eliminar los espacios?",
                 u"Close and delete these spaces?")
             : T(u"¿Cerrar y eliminar el espacio?",
                 u"Close and delete this space?");
}

std::u16string CuerpoUltimaPestana(int espacios) {
  return espacios > 1
             ? T(u"No les quedan más pestañas, y un espacio sin pestañas "
                 u"desaparece.",
                 u"They have no other tabs, and a space without tabs goes "
                 u"away.")
             : T(u"No le quedan más pestañas, y un espacio sin pestañas "
                 u"desaparece.",
                 u"It has no other tabs, and a space without tabs goes away.");
}

}  // namespace rumba::espacios
