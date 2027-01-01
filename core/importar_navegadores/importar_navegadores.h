// Importar desde otros navegadores: Arc y los basados en Chromium (Chrome,
// Edge, Brave, Vivaldi, Opera, Chromium), que Chromium no sabe importar.
// Salen en Configuración → «Importar marcadores y configuración», junto a los
// que sí importa Chromium (Firefox y archivos de marcadores). Ver
// docs/importar-navegadores.md.
//
// Se compila dentro de chrome/browser/ui/webui/settings (parche 0016).

#ifndef RUMBA_IMPORTAR_NAVEGADORES_IMPORTAR_NAVEGADORES_H_
#define RUMBA_IMPORTAR_NAVEGADORES_IMPORTAR_NAVEGADORES_H_

#include <string>
#include <vector>

#include "base/files/file_path.h"
#include "base/functional/callback_forward.h"

class Profile;

namespace rumba::importar_navegadores {

struct Fuente {
  // Nombre del navegador, como «Google Chrome».
  std::u16string nombre;
  // Nombre del perfil en ese navegador; vacío si solo tiene uno.
  std::u16string perfil;
  // Carpeta del perfil (con Bookmarks e History). Vacía en Arc.
  base::FilePath carpeta;
  // Arc: se importa con el importador de Arc (espacios incluidos).
  bool arc = false;
};

// Navegadores y perfiles que hay en este equipo. Bloquea: llamar fuera del
// hilo de la interfaz.
std::vector<Fuente> Detectar();

// Lo que ha venido, para contarlo.
struct Resultado {
  bool bien = false;
  // La carpeta del lateral y de «Otros marcadores». Vacía si no hay.
  std::u16string carpeta;
  int marcadores = 0;
  int historial = 0;
};

// Importa `fuente` en `perfil`: marcadores (con enlaces para reinstalar sus
// extensiones) e historial. Nunca contraseñas, cookies ni tarjetas. Llama a
// `hecho` al terminar.
void Importar(Profile* perfil,
              const Fuente& fuente,
              bool marcadores,
              bool historial,
              base::OnceCallback<void(const Resultado&)> hecho);

}  // namespace rumba::importar_navegadores

#endif  // RUMBA_IMPORTAR_NAVEGADORES_IMPORTAR_NAVEGADORES_H_
