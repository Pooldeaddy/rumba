// Sincronización de las extensiones (ver extensiones.cc).

#ifndef RUMBA_SINCRO_EXTENSIONES_H_
#define RUMBA_SINCRO_EXTENSIONES_H_

#include <string>

#include "rumba/sincro/lateral.h"

class Profile;

namespace rumba::sincro::extensiones {

inline constexpr char kTipo[] = "extension";

// Añade a `foto` un registro por extensión de la tienda instalada.
void Hacer(Profile* perfil, lateral::Foto& foto);

// Si la extensión está instalada (activa o no) en este dispositivo.
bool Instalada(Profile* perfil, const std::string& id);

}  // namespace rumba::sincro::extensiones

#endif  // RUMBA_SINCRO_EXTENSIONES_H_
