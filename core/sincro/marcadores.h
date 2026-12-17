// Sincronización de los marcadores (ver marcadores.cc).

#ifndef RUMBA_SINCRO_MARCADORES_H_
#define RUMBA_SINCRO_MARCADORES_H_

#include <vector>

#include "rumba/sincro/almacen.h"
#include "rumba/sincro/lateral.h"

class Profile;

namespace rumba::sincro::marcadores {

inline constexpr char kTipo[] = "marcador";

// Si los marcadores ya están cargados. Mientras no, no se mira nada.
bool Listos(Profile* perfil);

// Añade a `foto` un registro por marcador y por carpeta.
void Hacer(Profile* perfil, lateral::Foto& foto);

// Crea, cambia, mueve o borra los que llegan de otros dispositivos.
void Aplicar(Profile* perfil, const std::vector<Registro>& registros);

}  // namespace rumba::sincro::marcadores

#endif  // RUMBA_SINCRO_MARCADORES_H_
