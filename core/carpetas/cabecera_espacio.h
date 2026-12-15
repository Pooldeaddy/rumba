// Lo que enmarca las webs fijadas de un espacio en el lateral: arriba, su
// nombre; debajo, la línea que las separa de las pestañas del día.

#ifndef RUMBA_CARPETAS_CABECERA_ESPACIO_H_
#define RUMBA_CARPETAS_CABECERA_ESPACIO_H_

#include <memory>
#include <string>

#include "base/functional/callback.h"
#include "base/memory/raw_ptr.h"
#include "ui/base/metadata/metadata_header_macros.h"
#include "ui/menus/simple_menu_model.h"
#include "ui/views/context_menu_controller.h"
#include "ui/views/view.h"

class TabStripModel;

namespace views {
class MenuRunner;
}

namespace rumba {

// El nombre, en pequeño. Clic, con cualquier botón: el menú del lateral.
class CabeceraEspacio : public views::View,
                        public views::ContextMenuController {
  METADATA_HEADER(CabeceraEspacio, views::View)

 public:
  static constexpr int kAlto = 26;

  explicit CabeceraEspacio(TabStripModel* modelo);
  CabeceraEspacio(const CabeceraEspacio&) = delete;
  CabeceraEspacio& operator=(const CabeceraEspacio&) = delete;
  ~CabeceraEspacio() override;

  void Poner(const std::u16string& nombre);
  // Mientras se arrastra algo: qué pasa si se suelta. Vacío, el nombre.
  void Avisar(const std::u16string& aviso);
  // La ventana se cierra.
  void Soltar() { modelo_ = nullptr; }

  // views::View:
  void OnPaint(gfx::Canvas* lienzo) override;
  void OnMouseEntered(const ui::MouseEvent& evento) override;
  void OnMouseExited(const ui::MouseEvent& evento) override;
  bool OnMousePressed(const ui::MouseEvent& evento) override;
  void OnMouseReleased(const ui::MouseEvent& evento) override;

  // views::ContextMenuController:
  void ShowContextMenuForViewImpl(views::View* origen,
                                  const gfx::Point& punto,
                                  ui::mojom::MenuSourceType tipo) override;

 private:
  raw_ptr<TabStripModel> modelo_;
  std::u16string nombre_;
  std::u16string aviso_;
  bool encima_ = false;
  std::unique_ptr<ui::SimpleMenuModel> menu_;
  std::unique_ptr<views::MenuRunner> menu_abierto_;
};

// La línea, con «Limpiar», que archiva las del día. Apagada, solo la línea.
class LineaEspacio : public views::View {
  METADATA_HEADER(LineaEspacio, views::View)

 public:
  static constexpr int kAlto = 18;

  // `limpiar` va vacío si no se puede (en incógnito no se archiva).
  explicit LineaEspacio(base::RepeatingClosure limpiar);
  LineaEspacio(const LineaEspacio&) = delete;
  LineaEspacio& operator=(const LineaEspacio&) = delete;
  ~LineaEspacio() override;

  // views::View:
  void OnPaint(gfx::Canvas* lienzo) override;
  void OnMouseEntered(const ui::MouseEvent& evento) override;
  void OnMouseExited(const ui::MouseEvent& evento) override;
  bool OnMousePressed(const ui::MouseEvent& evento) override;
  void OnMouseReleased(const ui::MouseEvent& evento) override;
  ui::Cursor GetCursor(const ui::MouseEvent& evento) override;

 private:
  gfx::Rect SitioDelTexto() const;

  base::RepeatingClosure limpiar_;
  bool encima_ = false;
};

}  // namespace rumba

#endif  // RUMBA_CARPETAS_CABECERA_ESPACIO_H_
