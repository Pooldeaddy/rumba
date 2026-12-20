#ifndef RUMBA_ESCUDOS_ESTADISTICAS_H_
#define RUMBA_ESCUDOS_ESTADISTICAS_H_

#include "base/values.h"

class PrefRegistrySimple;
class PrefService;

// Lo que han hecho los escudos cada día, para la página de la Biblioteca.
// Solo números por día: ni webs ni direcciones. Ver docs/escudos.md.
namespace rumba::escudos {

inline constexpr char kPrefEstadisticas[] = "rumba.escudos.estadisticas";

enum class Dato {
  kBloqueos = 0,    // peticiones y marcos bloqueados
  kCookies = 1,     // avisos de cookies rechazados
  kPeligrosas = 2,  // webs peligrosas paradas
};

void RegistrarEstadisticas(PrefRegistrySimple* registry);

// Suma al día de hoy. Guarda los últimos 60 días.
void Sumar(PrefService* prefs, Dato dato, int cuantos);

// Los últimos `dias` días, del más antiguo a hoy: cada uno es
// {"dia": "2026-12-20", "bloqueos": n, "cookies": n, "peligrosas": n}.
base::ListValue Ultimos(const PrefService* prefs, int dias);

}  // namespace rumba::escudos

#endif  // RUMBA_ESCUDOS_ESTADISTICAS_H_
