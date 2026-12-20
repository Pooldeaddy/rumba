// Buscar en el historial por lo que se recuerda («esa receta de arroz que vi
// la semana pasada»), con la IA de este equipo. Ver docs/recordar.md.

#ifndef RUMBA_RECORDAR_RECORDAR_H_
#define RUMBA_RECORDAR_RECORDAR_H_

#include <string>
#include <vector>

#include "base/functional/callback.h"
#include "base/time/time.h"
#include "url/gurl.h"

class Profile;

namespace rumba::recordar {

struct Pagina {
  std::u16string titulo;
  GURL url;
  base::Time cuando;
};

struct Recuerdo {
  // Si no se ha podido: qué decirle a la persona. Vacío si ha ido bien.
  std::string aviso;
  std::vector<Pagina> paginas;
};

// Dos preguntas al modelo local: qué palabras y fechas buscar, y cuáles de
// las páginas encontradas encajan. Nada sale del equipo.
void Buscar(Profile* perfil,
            const std::string& descripcion,
            base::OnceCallback<void(Recuerdo)> listo);

}  // namespace rumba::recordar

#endif  // RUMBA_RECORDAR_RECORDAR_H_
