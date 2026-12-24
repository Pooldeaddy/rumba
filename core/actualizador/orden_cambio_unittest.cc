// El actualizador encuentra la orden de cambiar de versión que deja el
// instalador, y solo la da por buena si está en «Archivos de programa».

#include "rumba/actualizador/orden_cambio.h"

#include <memory>
#include <string>
#include <vector>

#include "base/base_paths.h"
#include "base/command_line.h"
#include "base/files/file_path.h"
#include "base/files/scoped_temp_dir.h"
#include "base/test/scoped_path_override.h"
#include "base/test/test_reg_util_win.h"
#include "chrome/install_static/install_util.h"
#include "chrome/install_static/test/scoped_install_details.h"
#include "chrome/installer/util/util_constants.h"
#include "chrome/installer/util/work_item_list.h"
#include "chrome/updater/updater_scope.h"
#include "chrome/updater/win/app_command_runner.h"
#include "testing/gtest/include/gtest/gtest.h"

namespace rumba::actualizador {
namespace {

class OrdenCambioTest : public testing::Test {
 protected:
  void SetUp() override {
    ASSERT_TRUE(programas_.CreateUniqueTempDir());
    for (int clave : {base::DIR_PROGRAM_FILES, base::DIR_PROGRAM_FILESX86,
                      base::DIR_PROGRAM_FILES6432}) {
      rutas_.push_back(std::make_unique<base::ScopedPathOverride>(
          clave, programas_.GetPath()));
    }
    ASSERT_NO_FATAL_FAILURE(registro_.OverrideRegistry(HKEY_LOCAL_MACHINE));
  }

  bool Poner(const base::FilePath& programa) {
    base::CommandLine orden(programa);
    orden.AppendSwitch(installer::switches::kRenameChromeExe);
    orden.AppendSwitch(installer::switches::kSystemLevel);
    std::unique_ptr<WorkItemList> tareas(WorkItem::CreateWorkItemList());
    PonerOrdenCambio(HKEY_LOCAL_MACHINE, orden.GetCommandLineString(),
                     tareas.get());
    return tareas->Do();
  }

  bool Quitar() {
    std::unique_ptr<WorkItemList> tareas(WorkItem::CreateWorkItemList());
    QuitarOrdenCambio(HKEY_LOCAL_MACHINE, tareas.get());
    return tareas->Do();
  }

  bool LaAcepta() {
    return updater::AppCommandRunner::LoadAppCommand(
               updater::UpdaterScope::kSystem, install_static::GetAppGuid(),
               installer::kCmdRenameChromeExe)
        .has_value();
  }

  base::ScopedTempDir programas_;
  std::vector<std::unique_ptr<base::ScopedPathOverride>> rutas_;
  registry_util::RegistryOverrideManager registro_;
  install_static::ScopedInstallDetails detalles_{/*system_level=*/true};
};

TEST_F(OrdenCambioTest, ElActualizadorLaEncuentra) {
  EXPECT_FALSE(LaAcepta());
  ASSERT_TRUE(Poner(programas_.GetPath().Append(
      L"Rumba\\Application\\160.0.8195.1912\\Installer\\setup.exe")));
  EXPECT_TRUE(LaAcepta());
  ASSERT_TRUE(Quitar());
  EXPECT_FALSE(LaAcepta());
  // Quitarla cuando no está no es un error: pasa en cada instalación normal.
  EXPECT_TRUE(Quitar());
}

TEST_F(OrdenCambioTest, FueraDeArchivosDeProgramaNo) {
  ASSERT_TRUE(Poner(base::FilePath(L"C:\\Users\\Public\\setup.exe")));
  EXPECT_FALSE(LaAcepta());
}

}  // namespace
}  // namespace rumba::actualizador
