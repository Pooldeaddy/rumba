#ifndef RUMBA_BARRA_LATERAL_BARRA_SUPERIOR_H_
#define RUMBA_BARRA_LATERAL_BARRA_SUPERIOR_H_

#include <memory>
#include <optional>
#include <string>
#include <vector>

#include "base/memory/raw_ptr.h"
#include "rumba/barra_lateral/barra_lateral.h"
#include "ui/base/class_property.h"
#include "ui/events/event_handler.h"
#include "ui/gfx/geometry/point.h"
#include "ui/menus/simple_menu_model.h"

class PrefService;

namespace views {
class Button;
class LayoutManagerBase;
class MenuRunner;
class View;
}  // namespace views

// Barra superior de Rumba: una fila fina arriba de la ventana, a todo lo
// ancho. A la izquierda, sobre el lateral, los botones (atrás, recargar,
// página principal, vista dividida, extensiones...) en el orden que elija el
// usuario arrastrándolos; los que no caben en el ancho del lateral van a un
// menú «»». En el centro, la barra de direcciones. A la derecha, los botones
// de la ventana (los pone el marco). Ver docs/barra-lateral.md.
namespace rumba {

// Ancho de la zona de los botones, en la barra de herramientas: el del lateral
// desplegado. Lo pone la colocación de la ventana.
extern const ui::ClassProperty<int>* const kAnchoZonaBotones;

class BarraSuperior : public ui::EventHandler,
                      public ui::SimpleMenuModel::Delegate {
 public:
  // `barra`: la barra de herramientas. `direcciones`: la barra de
  // direcciones, centrada. `menu`: el menú principal, siempre al final de la
  // zona de botones. `desborde`: el botón «»», hijo de `barra`, que debe
  // llamar a MostrarDesborde(). `fuera`: hijos que no son botones
  // (separadores...). `gestor`: el reparto de Chromium de la barra, que dice
  // qué botones están ocultos a propósito.
  BarraSuperior(views::View* barra,
                views::View* direcciones,
                views::View* menu,
                views::View* desborde,
                std::vector<views::View*> fuera,
                const views::LayoutManagerBase* gestor,
                PrefService* preferencias);
  BarraSuperior(const BarraSuperior&) = delete;
  BarraSuperior& operator=(const BarraSuperior&) = delete;
  ~BarraSuperior() override;

  // Coloca todos los hijos de la barra.
  void Colocar();

  // Si la barra está en modo Rumba (si no, no se reordena nada).
  void SetActiva(bool activa);

  // Menú con los botones que no caben.
  void MostrarDesborde();

  // ui::EventHandler: arrastrar un botón para cambiarlo de sitio.
  void OnMouseEvent(ui::MouseEvent* evento) override;

  // ui::SimpleMenuModel::Delegate:
  void ExecuteCommand(int id, int event_flags) override;

 private:
  // Botones que se pueden mostrar, en el orden del usuario.
  std::vector<views::View*> Unidades() const;
  // Hijo directo de la barra que contiene `vista`, si es un botón.
  views::View* UnidadDe(views::View* vista) const;
  static std::string Clave(const views::View* vista);
  void GuardarOrden(const std::vector<views::View*>& unidades);
  void TerminarArrastre(bool guardar);

  raw_ptr<views::View> barra_;
  raw_ptr<views::View> direcciones_;
  raw_ptr<views::View> menu_;
  raw_ptr<views::View> desborde_;
  std::vector<raw_ptr<views::View>> fuera_;
  raw_ptr<const views::LayoutManagerBase> gestor_;
  raw_ptr<PrefService> preferencias_;
  bool activa_ = false;

  // Los que no caben, y lo que se puede pulsar de ellos en el menú.
  std::vector<raw_ptr<views::View>> desbordados_;
  std::vector<raw_ptr<views::Button>> objetivos_;
  std::unique_ptr<ui::SimpleMenuModel> modelo_menu_;
  std::unique_ptr<views::MenuRunner> menu_runner_;

  // Arrastre: el botón que se mueve, dónde se pulsó y el orden provisional.
  raw_ptr<views::View> pulsado_;
  gfx::Point punto_pulsado_;
  bool arrastrando_ = false;
  int desplazamiento_ = 0;
  int x_raton_ = 0;
  std::optional<std::vector<raw_ptr<views::View>>> orden_provisional_;
};

}  // namespace rumba

#endif  // RUMBA_BARRA_LATERAL_BARRA_SUPERIOR_H_
