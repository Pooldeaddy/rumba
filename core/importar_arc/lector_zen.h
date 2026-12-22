// Lee lo que Zen guarda en el equipo: espacios, esenciales, pestañas fijadas,
// carpetas y vistas divididas. Devuelve lo mismo que el lector de Arc, así que
// lo importa el mismo código. Ver docs/importar-navegadores.md.

#ifndef RUMBA_IMPORTAR_ARC_LECTOR_ZEN_H_
#define RUMBA_IMPORTAR_ARC_LECTOR_ZEN_H_

#include <optional>
#include <string>
#include <string_view>

#include "base/files/file_path.h"
#include "rumba/importar_arc/lector_arc.h"

namespace rumba::zen {

// Los .jsonlz4 de Mozilla: «mozLz40\0», el tamaño y un bloque LZ4. Con datos
// que no encajan, nullopt.
std::optional<std::string> DescomprimirMozLz4(std::string_view datos);

// Interpreta el contenido, ya descomprimido, de zen-sessions.jsonlz4.
// `activo` es el id del espacio que se estaba usando (puede ir vacío). Sin
// espacios, nullopt.
std::optional<arc::Datos> Interpretar(std::string_view sesiones,
                                      const std::string& activo);

// Lee los archivos de un perfil de Zen. Bloquea: llamar fuera del hilo de la
// interfaz. Si el archivo principal no sirve, prueba con sus copias.
std::optional<arc::Datos> Leer(const base::FilePath& perfil);

}  // namespace rumba::zen

#endif  // RUMBA_IMPORTAR_ARC_LECTOR_ZEN_H_
