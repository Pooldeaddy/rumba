// Archiva las pestañas de una ventana que llevan tiempo sin usarse.

#ifndef RUMBA_ARCHIVO_ARCHIVADOR_H_
#define RUMBA_ARCHIVO_ARCHIVADOR_H_

#include <map>

#include "components/tab_groups/tab_group_id.h"
#include "components/tabs/public/tab_interface.h"

class TabStripModel;

namespace rumba::archivo {

// Última pestaña usada de cada espacio.
using Ultimas = std::map<tab_groups::TabGroupId, tabs::TabHandle>;

// Archiva las que llevan sin usarse las horas elegidas. Nunca los favoritos,
// las de carpetas, la activa, la última de cada espacio, las que suenan o se
// están compartiendo, las de una vista dividida ni las que tienen algo a medio
// escribir.
void Revisar(TabStripModel* modelo, const Ultimas& ultimas);

// Apunta la pestaña en el archivo y la cierra. `recuperable`: se puede volver
// a abrir también con Ctrl+Mayús+T.
void Archivar(TabStripModel* modelo, int indice, bool recuperable);

}  // namespace rumba::archivo

#endif  // RUMBA_ARCHIVO_ARCHIVADOR_H_
