// Menú del lateral: con el clic derecho en un sitio vacío, o en el nombre del
// espacio.

#ifndef RUMBA_CARPETAS_MENU_LATERAL_H_
#define RUMBA_CARPETAS_MENU_LATERAL_H_

#include <memory>

#include "base/memory/weak_ptr.h"
#include "ui/menus/simple_menu_model.h"

class BrowserWindowInterface;
class TabStripModel;

namespace rumba {

class MenuLateral : public ui::SimpleMenuModel,
                    public ui::SimpleMenuModel::Delegate {
 public:
  // Nulo si la ventana no está en ningún espacio.
  static std::unique_ptr<MenuLateral> Crear(TabStripModel* modelo);

  explicit MenuLateral(TabStripModel* modelo);
  MenuLateral(const MenuLateral&) = delete;
  MenuLateral& operator=(const MenuLateral&) = delete;
  ~MenuLateral() override;

  // ui::SimpleMenuModel::Delegate:
  void ExecuteCommand(int comando, int event_flags) override;

 private:
  const base::WeakPtr<BrowserWindowInterface> ventana_;
  // «Paneles web».
  std::unique_ptr<ui::SimpleMenuModel> paneles_;
};

}  // namespace rumba

#endif  // RUMBA_CARPETAS_MENU_LATERAL_H_
