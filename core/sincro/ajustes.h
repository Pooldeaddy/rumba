// Los ajustes que viajan entre los equipos de una persona.

#ifndef RUMBA_SINCRO_AJUSTES_H_
#define RUMBA_SINCRO_AJUSTES_H_

#include <string>
#include <vector>

class PrefService;

namespace rumba::sincro {

// Solo los que este perfil tiene registrados.
std::vector<std::string> AjustesQueViajan(const PrefService* preferencias);

}  // namespace rumba::sincro

#endif  // RUMBA_SINCRO_AJUSTES_H_
