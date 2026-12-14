// Copyright 2026 Codingvibe. Rumba.
//
// Escudos de Rumba: listas al día sin esperar a una versión nueva. Cada pocas
// horas mira el índice de listas del servidor de Rumba y descarga las que han
// cambiado (sin cookies ni identificadores). Ver docs/escudos.md.

#ifndef RUMBA_ESCUDOS_ACTUALIZAR_LISTAS_H_
#define RUMBA_ESCUDOS_ACTUALIZAR_LISTAS_H_

#include <string_view>

#include "base/files/file_path.h"

namespace rumba::escudos {

// En segundo plano (lee el disco). Ruta de una lista de los escudos
// («rumba_escudos.dat», «rumba_cosmetico.json» o «rumba_peligrosas.txt»):
// la descargada, si la hay y es de esta versión de Rumba; si no, la que va
// junto al ejecutable.
base::FilePath RutaLista(std::string_view nombre);

// Empieza a mirar si hay listas nuevas: a los 2 minutos de arrancar y luego
// cada 6 horas. Solo la primera llamada cuenta.
void ProgramarActualizacionListas();

}  // namespace rumba::escudos

#endif  // RUMBA_ESCUDOS_ACTUALIZAR_LISTAS_H_
