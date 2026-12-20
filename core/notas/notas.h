// Notas de texto, guardadas en el perfil. Ver docs/notas.md.

#ifndef RUMBA_NOTAS_NOTAS_H_
#define RUMBA_NOTAS_NOTAS_H_

#include <string>
#include <vector>

#include "base/callback_list.h"
#include "base/functional/callback.h"
#include "base/time/time.h"

namespace content {
class BrowserContext;
}

namespace rumba::notas {

struct Nota {
  std::string id;
  std::string titulo;
  std::string texto;
  // La página de la que sale, si sale de alguna.
  std::string url;
  base::Time fecha;
  // Si lleva una captura: su id en rumba/captura (el de la nota).
  std::string imagen;
};

// De la última cambiada a la más antigua.
void Obtener(content::BrowserContext* contexto,
             base::OnceCallback<void(std::vector<Nota>)> listo);

// Crea la nota si `id` va vacío; si no, la cambia. Devuelve su identificador
// (vacío en incógnito, donde no se guardan).
std::string Guardar(content::BrowserContext* contexto, Nota nota);
void Borrar(content::BrowserContext* contexto, const std::string& id);

base::CallbackListSubscription AlCambiar(content::BrowserContext* contexto,
                                         base::RepeatingClosure aviso);

}  // namespace rumba::notas

#endif  // RUMBA_NOTAS_NOTAS_H_
