// Submenú «Mover a una carpeta» del clic derecho en una pestaña.

#ifndef RUMBA_CARPETAS_MENU_CARPETAS_H_
#define RUMBA_CARPETAS_MENU_CARPETAS_H_

#include <memory>
#include <string>
#include <vector>

#include "base/memory/raw_ptr.h"
#include "components/tabs/public/tab_interface.h"
#include "rumba/carpetas/carpetas.h"
#include "ui/menus/simple_menu_model.h"

class TabStripModel;

namespace rumba {

class MenuCarpetas : public ui::SimpleMenuModel,
                     public ui::SimpleMenuModel::Delegate {
 public:
  // Nulo si las carpetas no valen para esas pestañas (los favoritos, o sin la
  // barra lateral de Rumba).
  static std::unique_ptr<MenuCarpetas> Crear(
      TabStripModel* modelo,
      const std::vector<tabs::TabHandle>& pestanas);

  MenuCarpetas(TabStripModel* modelo, std::vector<tabs::TabHandle> pestanas);
  MenuCarpetas(const MenuCarpetas&) = delete;
  MenuCarpetas& operator=(const MenuCarpetas&) = delete;
  ~MenuCarpetas() override;

  static std::u16string Titulo();

  // ui::SimpleMenuModel::Delegate:
  bool IsCommandIdChecked(int comando) const override;
  void ExecuteCommand(int comando, int event_flags) override;

 private:
  const raw_ptr<TabStripModel> modelo_;
  const std::vector<tabs::TabHandle> pestanas_;
  std::vector<carpetas::EnLista> carpetas_;
  // La carpeta en la que ya están todas, si es la misma.
  std::string comun_;
};

}  // namespace rumba

#endif  // RUMBA_CARPETAS_MENU_CARPETAS_H_
