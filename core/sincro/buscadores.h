// Sincronización de los buscadores añadidos a mano y del predeterminado (ver
// buscadores.cc).

#ifndef RUMBA_SINCRO_BUSCADORES_H_
#define RUMBA_SINCRO_BUSCADORES_H_

#include "rumba/sincro/almacen.h"
#include "rumba/sincro/lateral.h"

class Profile;

namespace rumba::sincro::buscadores {

inline constexpr char kTipo[] = "buscador";

// Si ya están cargados. Mientras no, no se mira nada.
bool Listos(Profile* perfil);

// Añade a `foto` un registro por buscador, y otro con el predeterminado.
void Hacer(Profile* perfil, lateral::Foto& foto);

// Pone, cambia o quita uno que llega de otro equipo.
void Aplicar(Profile* perfil, const Registro& registro);

}  // namespace rumba::sincro::buscadores

#endif  // RUMBA_SINCRO_BUSCADORES_H_
