// La sincronización del lateral: los espacios (nombre, color y orden), sus
// carpetas y webs fijadas, y los favoritos. Cada espacio es un registro
// aparte del almacén (almacen.h) con todo su contenido; los favoritos, otro.
// Ver docs/sincronizacion.md.

#ifndef RUMBA_SINCRO_LATERAL_H_
#define RUMBA_SINCRO_LATERAL_H_

#include <map>
#include <optional>
#include <string>
#include <utility>
#include <vector>

#include "components/tab_groups/tab_group_id.h"
#include "components/tab_groups/tab_group_visual_data.h"
#include "components/tabs/public/tab_interface.h"
#include "rumba/carpetas/carpetas.h"
#include "rumba/sincro/almacen.h"
#include "rumba/sincro/vigia.h"

class BrowserWindowInterface;
class Profile;
class TabStripModel;

namespace rumba::sincro::lateral {

// (tipo, id) → valor, como texto JSON: marcadores, extensiones y contraseñas.
using Foto = std::map<std::pair<std::string, std::string>, std::string>;

// Espacios sincronizados que se conocen: identificador y nombre.
using Conocidos = std::vector<std::pair<std::string, std::u16string>>;

struct Vista {
  Vista();
  Vista(Vista&&);
  Vista& operator=(Vista&&);
  ~Vista();

  Retrato lateral;
  Foto resto;
};

// Cómo están ahora las ventanas del perfil. Sin valor si no se puede saber
// (Rumba se está abriendo o se está cerrando una ventana). Con `conocidos`, da
// identificador a los espacios que aún no tienen: el de uno conocido con el
// mismo nombre que no esté abierto o, si no hay, uno nuevo. Sin él, los deja
// fuera.
std::optional<Vista> Hacer(Profile* perfil, const Conocidos* conocidos);

// Si las ventanas abiertas no tienen nada fijado, ni en los espacios ni arriba:
// se han abierto sin recuperar la sesión. False si se está recuperando.
bool EnBlanco(Profile* perfil);

// Lleva al lateral lo que ha llegado de otros dispositivos. False si ahora no
// se puede (no hay ventana, o se está arrastrando): se vuelve a intentar. Con
// `juntar` (recién unido a una cadena) no se cierra nada de lo de aquí: se
// suma a lo que llega.
bool Aplicar(Profile* perfil,
             const std::vector<Registro>& registros,
             bool juntar);

// --- También para igualar las ventanas entre sí (ventanas.h) ---

// Las ventanas normales del perfil, la última usada la primera.
std::vector<BrowserWindowInterface*> VentanasDe(Profile* perfil);

base::ListValue AValor(const std::vector<carpetas::Copia>& copia);
std::vector<carpetas::Copia> DeValor(const base::ListValue& lista);

// Abre una pestaña sin cargarla, ya fijada en el espacio o, sin él, entre los
// favoritos. Si el espacio no existe, lo crea.
std::optional<tabs::TabHandle> AbrirPestana(
    BrowserWindowInterface* ventana,
    const carpetas::Pagina& pagina,
    const std::optional<tab_groups::TabGroupId>& espacio);

// Nombre y color de un espacio. Con `nuevo`, acaba de crearse.
void PonerAspecto(TabStripModel* modelo,
                  const tab_groups::TabGroupId& espacio,
                  const tab_groups::TabGroupVisualData& aspecto,
                  bool nuevo);

}  // namespace rumba::sincro::lateral

#endif  // RUMBA_SINCRO_LATERAL_H_
