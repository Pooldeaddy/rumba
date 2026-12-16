// Qué hacer al abrir Rumba después de un cierre brusco (un fallo, un corte de
// luz...).
//
// Chromium abre una ventana vacía y pregunta si se quieren restaurar las
// páginas. En Rumba los espacios, las carpetas y los favoritos son la sesión:
// parecería que se han perdido. Por eso se restaura sola, como Arc. Para no
// entrar en bucle si el fallo es justo al restaurar, si se repite enseguida
// se deja la pregunta de Chromium.

#ifndef RUMBA_SESIONES_TRAS_FALLO_H_
#define RUMBA_SESIONES_TRAS_FALLO_H_

class PrefRegistrySimple;
class PrefService;

namespace rumba::sesiones {

void RegistrarPreferenciasTrasFallo(PrefRegistrySimple* registro);

// Si hay que restaurar sin preguntar. Se llama una vez por perfil al arrancar,
// desde chrome/browser/sessions/exit_type_service.cc, si la última vez acabó
// mal; queda apuntado para la siguiente.
bool RestaurarTrasFallo(PrefService* preferencias);

}  // namespace rumba::sesiones

#endif  // RUMBA_SESIONES_TRAS_FALLO_H_
