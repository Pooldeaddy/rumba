// Recordatorios: guardados en el perfil (y en la sincronización, si está
// encendida). Los avisa avisador.h. Ver docs/recordatorios.md.

#ifndef RUMBA_RECORDATORIOS_RECORDATORIOS_H_
#define RUMBA_RECORDATORIOS_RECORDATORIOS_H_

#include <string>
#include <vector>

#include "base/callback_list.h"
#include "base/functional/callback.h"
#include "base/time/time.h"

namespace content {
class BrowserContext;
}

namespace rumba::recordatorios {

// Nombre del almacén (rumba/datos/almacen.h): «Rumba Recordatorios.json».
inline constexpr char kAlmacen[] = "Recordatorios";

struct Recordatorio {
  std::string id;
  // Qué hay que recordar. En una pestaña, su título.
  std::string texto;
  base::Time cuando;
  // Si es una pestaña: su dirección y el nombre de su espacio.
  std::string url;
  std::string espacio;
  bool hecho = false;
  // Ya ha saltado el aviso.
  bool avisado = false;
};

// Ordenados por fecha.
void Obtener(content::BrowserContext* contexto,
             base::OnceCallback<void(std::vector<Recordatorio>)> listo);

// Crea el recordatorio si `id` va vacío; si no, lo cambia. Devuelve su id
// (vacío en incógnito, donde no se guardan).
std::string Guardar(content::BrowserContext* contexto, Recordatorio r);
void Borrar(content::BrowserContext* contexto, const std::string& id);

// Cómo se dice ese momento: «hoy a las 17:30», «mañana a las 9:00», «el lunes
// a las 9:00», «el 24 de diciembre a las 10:00».
std::u16string Describir(base::Time cuando, base::Time ahora);

base::CallbackListSubscription AlCambiar(content::BrowserContext* contexto,
                                         base::RepeatingClosure aviso);

}  // namespace rumba::recordatorios

#endif  // RUMBA_RECORDATORIOS_RECORDATORIOS_H_
