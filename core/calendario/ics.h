// Lee calendarios en formato iCalendar (.ics): el enlace privado que dan
// Google Calendar, Outlook o iCloud. Sin red ni perfil: solo el texto.
// Ver docs/calendario.md.

#ifndef RUMBA_CALENDARIO_ICS_H_
#define RUMBA_CALENDARIO_ICS_H_

#include <string>
#include <string_view>
#include <vector>

#include "base/time/time.h"

namespace rumba::calendario {

struct Evento {
  std::string uid;
  std::string titulo;
  base::Time inicio;
  base::Time fin;
  bool todo_el_dia = false;
  std::string lugar;
  // El enlace para unirse (Meet, Teams, Zoom, Webex…), si lo hay.
  std::string enlace;
  // El nombre del calendario (X-WR-CALNAME).
  std::string calendario;
};

// Los eventos que tocan entre `desde` y `hasta` (también los que empezaron
// antes y aún no han acabado), con las repeticiones ya desplegadas y sin los
// cancelados. Ordenados por inicio.
std::vector<Evento> LeerIcs(std::string_view texto,
                            base::Time desde,
                            base::Time hasta);

// El primer enlace de reunión que aparezca en el texto, o vacío.
std::string EnlaceDeReunion(std::string_view texto);

}  // namespace rumba::calendario

#endif  // RUMBA_CALENDARIO_ICS_H_
