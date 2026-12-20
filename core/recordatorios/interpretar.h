// Entender un recordatorio escrito como se dice: «recuérdame llamar a Ana
// mañana a las 5», «remind me to call Ana at 5pm», «recuérdame esta pestaña el
// lunes». En español e inglés, y lo básico en portugués y francés. No usa la
// red ni la IA: son reglas. Ver docs/recordatorios.md.

#ifndef RUMBA_RECORDATORIOS_INTERPRETAR_H_
#define RUMBA_RECORDATORIOS_INTERPRETAR_H_

#include <optional>
#include <string>
#include <string_view>

#include "base/time/time.h"

namespace rumba::recordatorios {

struct Interpretado {
  // Lo que hay que recordar, tal como se escribió (sin la fecha ni la hora).
  std::u16string que;
  // Cuándo; nada si no se ha dicho todavía.
  std::optional<base::Time> cuando;
  // «Esta pestaña»: lo que se recuerda es la pestaña de delante.
  bool pestana = false;
};

// Nada si el texto no empieza pidiendo un recordatorio («recuérdame…»,
// «remind me…», «lembra-me…», «rappelle-moi…»).
std::optional<Interpretado> Interpretar(std::u16string_view texto,
                                        base::Time ahora);

// Solo la fecha y la hora de un texto («mañana a las 9», «en 20 minutos»).
// Para el calendario y el menú de las pestañas.
std::optional<base::Time> Cuando(std::u16string_view texto, base::Time ahora);

// El día de `t` (hora local) más `dias`, a esa hora.
std::optional<base::Time> Dia(base::Time t, int dias, int hora, int minuto);

}  // namespace rumba::recordatorios

#endif  // RUMBA_RECORDATORIOS_INTERPRETAR_H_
