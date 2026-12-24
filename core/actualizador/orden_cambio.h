// La orden que cambia rumba.exe por la versión nueva cuando se actualizó con
// Rumba abierta. En una instalación para todo el equipo hacen falta permisos:
// Rumba se la pide a su actualizador (chrome/browser/first_run/
// upgrade_util_win.cc), que la busca en su propia clave del registro. Aquí el
// instalador la pone y la quita de ahí. Ver docs/actualizaciones.md.

#ifndef RUMBA_ACTUALIZADOR_ORDEN_CAMBIO_H_
#define RUMBA_ACTUALIZADOR_ORDEN_CAMBIO_H_

#include <windows.h>

#include <string>

class WorkItemList;

namespace rumba::actualizador {

void PonerOrdenCambio(HKEY raiz,
                      const std::wstring& orden,
                      WorkItemList* tareas);
void QuitarOrdenCambio(HKEY raiz, WorkItemList* tareas);

}  // namespace rumba::actualizador

#endif  // RUMBA_ACTUALIZADOR_ORDEN_CAMBIO_H_
