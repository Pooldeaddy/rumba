// Cabecera de una carpeta en el lateral: icono, nombre y flecha.
//
// Clic: plegar o desplegar. Doble clic o F2: cambiar el nombre ahí mismo.
// Clic derecho: menú. Arrastrar: cambiar la carpeta de sitio.

#ifndef RUMBA_CARPETAS_CABECERA_CARPETA_H_
#define RUMBA_CARPETAS_CABECERA_CARPETA_H_

#include <memory>
#include <string>

#include "base/callback_list.h"
#include "base/memory/raw_ptr.h"
#include "base/memory/weak_ptr.h"
#include "ui/base/metadata/metadata_header_macros.h"
#include "ui/menus/simple_menu_model.h"
#include "ui/views/context_menu_controller.h"
#include "ui/views/controls/textfield/textfield_controller.h"
#include "ui/views/view.h"

namespace views {
class Label;
class MenuRunner;
class Textfield;
}  // namespace views

namespace rumba {

class CabeceraCarpeta : public views::View,
                        public views::ContextMenuController,
                        public views::TextfieldController,
                        public ui::SimpleMenuModel::Delegate {
  METADATA_HEADER(CabeceraCarpeta, views::View)

 public:
  // Lo que hace la carpeta al usar su cabecera.
  class Delegado {
   public:
    virtual void AlternarCarpeta(const std::string& id) = 0;
    virtual void RenombrarCarpeta(const std::string& id,
                                  const std::u16string& nombre) = 0;
    virtual void NuevaPestanaEnCarpeta(const std::string& id) = 0;
    virtual void NuevaCarpetaEnCarpeta(const std::string& id) = 0;
    virtual void DeshacerCarpeta(const std::string& id) = 0;
    virtual void CerrarCarpeta(const std::string& id) = 0;
    // El ratón está en `y`, en coordenadas de la vista que contiene la
    // cabecera.
    virtual void ArrastrarCarpeta(const std::string& id, int y) = 0;

   protected:
    virtual ~Delegado() = default;
  };

  CabeceraCarpeta(const std::string& id, base::WeakPtr<Delegado> delegado);
  CabeceraCarpeta(const CabeceraCarpeta&) = delete;
  CabeceraCarpeta& operator=(const CabeceraCarpeta&) = delete;
  ~CabeceraCarpeta() override;

  const std::string& id() const { return id_; }

  void Poner(const std::u16string& nombre, bool plegada, int pestanas);

  // Cambia el nombre por una casilla para escribirlo.
  void EditarNombre();

  // views::View:
  void Layout(PassKey) override;
  void OnPaint(gfx::Canvas* lienzo) override;
  void AddedToWidget() override;
  void RemovedFromWidget() override;
  void OnThemeChanged() override;
  void OnMouseEntered(const ui::MouseEvent& evento) override;
  void OnMouseExited(const ui::MouseEvent& evento) override;
  bool OnMousePressed(const ui::MouseEvent& evento) override;
  bool OnMouseDragged(const ui::MouseEvent& evento) override;
  void OnMouseReleased(const ui::MouseEvent& evento) override;
  void OnMouseCaptureLost() override;
  void OnGestureEvent(ui::GestureEvent* evento) override;
  bool OnKeyPressed(const ui::KeyEvent& evento) override;
  void OnFocus() override;

  // views::ContextMenuController:
  void ShowContextMenuForViewImpl(views::View* origen,
                                  const gfx::Point& punto,
                                  ui::mojom::MenuSourceType tipo) override;

  // views::TextfieldController:
  bool HandleKeyEvent(views::Textfield* casilla,
                      const ui::KeyEvent& evento) override;

  // ui::SimpleMenuModel::Delegate:
  void ExecuteCommand(int comando, int event_flags) override;

 private:
  void TerminarNombre(bool guardar);

  const std::string id_;
  const base::WeakPtr<Delegado> delegado_;
  raw_ptr<views::Label> nombre_ = nullptr;
  raw_ptr<views::Textfield> casilla_ = nullptr;
  bool plegada_ = false;
  int pestanas_ = 0;
  bool encima_ = false;
  bool arrastrando_ = false;
  bool doble_clic_ = false;
  int y_pulsado_ = 0;
  std::unique_ptr<ui::SimpleMenuModel> menu_;
  std::unique_ptr<views::MenuRunner> menu_abierto_;
  // Con la ventana en segundo plano, los colores son más suaves.
  base::CallbackListSubscription aviso_activa_;
  base::WeakPtrFactory<CabeceraCarpeta> weak_factory_{this};
};

}  // namespace rumba

#endif  // RUMBA_CARPETAS_CABECERA_CARPETA_H_
