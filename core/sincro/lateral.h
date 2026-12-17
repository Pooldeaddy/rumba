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

#include "rumba/sincro/almacen.h"

class Profile;

namespace rumba::sincro::lateral {

inline constexpr char kTipoEspacio[] = "espacio";
inline constexpr char kTipoFavoritos[] = "favoritos";
inline constexpr char kIdFavoritos[] = "favoritos";

// (tipo, id) → valor, como texto JSON.
using Foto = std::map<std::pair<std::string, std::string>, std::string>;

// Espacios sincronizados que se conocen: identificador y nombre.
using Conocidos = std::vector<std::pair<std::string, std::u16string>>;

// Cómo está ahora el lateral de las ventanas del perfil. Sin valor si no se
// puede saber todavía (se está abriendo Rumba). Da identificador a los
// espacios que aún no tienen: el de un espacio conocido con el mismo nombre
// que no esté abierto o, si no hay, uno nuevo.
std::optional<Foto> Hacer(Profile* perfil, const Conocidos& conocidos);

// Cuántas ventanas normales tiene abiertas el perfil.
int Ventanas(Profile* perfil);

// Lleva al lateral lo que ha llegado de otros dispositivos. False si no hay
// ninguna ventana donde ponerlo (se vuelve a intentar al abrirse una).
bool Aplicar(Profile* perfil, const std::vector<Registro>& registros);

}  // namespace rumba::sincro::lateral

#endif  // RUMBA_SINCRO_LATERAL_H_
