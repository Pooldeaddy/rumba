#include "rumba/actualizador/orden_cambio.h"

#include "base/strings/strcat.h"
#include "chrome/install_static/install_util.h"
#include "chrome/installer/util/google_update_constants.h"
#include "chrome/installer/util/util_constants.h"
#include "chrome/installer/util/work_item_list.h"
#include "rumba/actualizador/registro.h"

namespace rumba::actualizador {

namespace {

// Donde la busca el actualizador (chrome/updater/win/app_command_runner.cc).
std::wstring Clave() {
  return base::StrCat({kClaveClients, install_static::GetAppGuid(), L"\\",
                       google_update::kRegCommandsKey, L"\\",
                       installer::kCmdRenameChromeExe});
}

}  // namespace

void PonerOrdenCambio(HKEY raiz,
                      const std::wstring& orden,
                      WorkItemList* tareas) {
  tareas->AddCreateRegKeyWorkItem(raiz, Clave(), KEY_WOW64_32KEY);
  tareas->AddSetRegValueWorkItem(raiz, Clave(), KEY_WOW64_32KEY,
                                 google_update::kRegCommandLineField, orden,
                                 /*overwrite=*/true);
}

void QuitarOrdenCambio(HKEY raiz, WorkItemList* tareas) {
  tareas->AddDeleteRegKeyWorkItem(raiz, Clave(), KEY_WOW64_32KEY);
}

}  // namespace rumba::actualizador
