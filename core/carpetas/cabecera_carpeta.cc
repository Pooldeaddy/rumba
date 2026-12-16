#include "rumba/carpetas/cabecera_carpeta.h"

#include <algorithm>
#include <cstdlib>
#include <memory>
#include <utility>

#include "base/functional/bind.h"
#include "base/strings/string_number_conversions.h"
#include "base/task/single_thread_task_runner.h"
#include "chrome/app/vector_icons/vector_icons.h"
#include "chrome/browser/ui/color/chrome_color_id.h"
#include "chrome/browser/ui/layout_constants.h"
#include "components/vector_icons/vector_icons.h"
#include "rumba/carpetas/carpetas.h"
#include "ui/accessibility/ax_enums.mojom.h"
#include "ui/base/metadata/metadata_impl_macros.h"
#include "ui/base/mojom/menu_source_type.mojom.h"
#include "ui/color/color_provider.h"
#include "ui/events/event.h"
#include "ui/events/keycodes/keyboard_codes.h"
#include "ui/gfx/canvas.h"
#include "ui/gfx/geometry/rect.h"
#include "ui/gfx/geometry/rect_f.h"
#include "ui/gfx/image/image_skia.h"
#include "ui/gfx/paint_vector_icon.h"
#include "ui/views/accessibility/view_accessibility.h"
#include "ui/views/border.h"
#include "ui/views/controls/focus_ring.h"
#include "ui/views/controls/label.h"
#include "ui/views/controls/menu/menu_runner.h"
#include "ui/views/controls/textfield/textfield.h"
#include "ui/views/widget/widget.h"

namespace rumba {
namespace {

// Las mismas medidas que las pestañas: el icono cae sobre los suyos.
constexpr int kMargen = 8;
constexpr int kIcono = 16;
constexpr int kEntre = 8;
constexpr int kFlecha = 14;
// Lo que hay que mover el ratón para que cuente como arrastre.
constexpr int kUmbralArrastre = 5;

enum Comando { kRenombrar, kNuevaPestana, kNuevaCarpeta, kDeshacer, kCerrar };

// Avisa al perder el foco, que es cuando se da por bueno el nombre.
class Casilla : public views::Textfield {
  METADATA_HEADER(Casilla, views::Textfield)

 public:
  explicit Casilla(base::RepeatingClosure al_salir)
      : al_salir_(std::move(al_salir)) {}

  void OnBlur() override {
    views::Textfield::OnBlur();
    al_salir_.Run();
  }

 private:
  base::RepeatingClosure al_salir_;
};

BEGIN_METADATA(Casilla)
END_METADATA

}  // namespace

CabeceraCarpeta::CabeceraCarpeta(const std::string& id,
                                 base::WeakPtr<Delegado> delegado)
    : id_(id), delegado_(std::move(delegado)) {
  nombre_ = AddChildView(std::make_unique<views::Label>());
  nombre_->SetHorizontalAlignment(gfx::ALIGN_LEFT);
  nombre_->SetAutoColorReadabilityEnabled(false);
  nombre_->SetSubpixelRenderingEnabled(false);
  nombre_->SetCanProcessEventsWithinSubtree(false);
  nombre_->GetViewAccessibility().SetIsIgnored(true);

  set_context_menu_controller(this);
  SetFocusBehavior(FocusBehavior::ACCESSIBLE_ONLY);
  views::FocusRing::Install(this);
  GetViewAccessibility().SetRole(ax::mojom::Role::kButton);
}

CabeceraCarpeta::~CabeceraCarpeta() = default;

void CabeceraCarpeta::Poner(const std::u16string& nombre,
                            bool plegada,
                            int pestanas) {
  plegada_ = plegada;
  pestanas_ = pestanas;
  nombre_->SetText(nombre);
  const bool es = carpetas::EnEspanol();
  const std::u16string que = es ? (pestanas == 1 ? u" pestaña" : u" pestañas")
                                : (pestanas == 1 ? u" tab" : u" tabs");
  GetViewAccessibility().SetName((es ? u"Carpeta " : u"Folder ") + nombre +
                                 u", " + base::NumberToString16(pestanas) +
                                 que);
  if (plegada) {
    GetViewAccessibility().SetIsCollapsed();
  } else {
    GetViewAccessibility().SetIsExpanded();
  }
  SchedulePaint();
}

void CabeceraCarpeta::EditarNombre() {
  if (casilla_ || !GetWidget()) {
    return;
  }
  auto casilla = std::make_unique<Casilla>(
      base::BindRepeating(&CabeceraCarpeta::TerminarNombre,
                          weak_factory_.GetWeakPtr(), /*guardar=*/true));
  casilla->SetText(nombre_->GetText());
  casilla->set_controller(this);
  casilla->SetBorder(views::CreateEmptyBorder(gfx::Insets::VH(0, 4)));
  casilla->GetViewAccessibility().SetName(std::u16string(
      carpetas::EnEspanol() ? u"Nombre de la carpeta" : u"Folder name"));
  casilla_ = AddChildView(std::move(casilla));
  nombre_->SetVisible(false);
  InvalidateLayout();
  casilla_->RequestFocus();
  casilla_->SelectAll(/*reversed=*/false);
}

void CabeceraCarpeta::TerminarNombre(bool guardar) {
  if (!casilla_) {
    return;
  }
  const std::u16string texto(casilla_->GetText());
  // Al quitarla pierde el foco y vuelve a llamar aquí: que ya no la
  // encuentre. Se borra fuera de su propio aviso.
  views::Textfield* casilla = std::exchange(casilla_, nullptr);
  casilla->set_controller(nullptr);
  base::SingleThreadTaskRunner::GetCurrentDefault()->DeleteSoon(
      FROM_HERE, RemoveChildViewT(casilla));
  nombre_->SetVisible(true);
  InvalidateLayout();
  SchedulePaint();
  if (guardar && delegado_) {
    delegado_->RenombrarCarpeta(id_, texto);
  }
}

void CabeceraCarpeta::Layout(PassKey) {
  const int x = kMargen + kIcono + kEntre;
  const int fin = width() - kMargen - kFlecha - kEntre / 2;
  nombre_->SetBounds(x, 0, std::max(0, fin - x), height());
  if (casilla_) {
    const int alto = std::clamp(height() - 4, 0, 24);
    casilla_->SetBounds(x - 4, (height() - alto) / 2,
                        std::max(0, width() - kMargen / 2 - x + 4), alto);
  }
}

void CabeceraCarpeta::OnPaint(gfx::Canvas* lienzo) {
  views::View::OnPaint(lienzo);
  const ui::ColorProvider* colores = GetColorProvider();
  if (!colores || height() <= 0) {
    return;
  }
  const bool activa = GetWidget() && GetWidget()->ShouldPaintAsActive();
  if (encima_ || arrastrando_) {
    cc::PaintFlags fondo;
    fondo.setAntiAlias(true);
    fondo.setColor(
        colores->GetColor(activa ? kColorTabBackgroundInactiveHoverFrameActive
                                 : kColorTabBackgroundInactiveHoverFrameInactive));
    lienzo->DrawRoundRect(
        gfx::RectF(GetLocalBounds()),
        GetLayoutConstant(LayoutConstant::kVerticalTabCornerRadius), fondo);
  }

  const SkColor color =
      colores->GetColor(activa ? kColorTabForegroundInactiveFrameActive
                               : kColorTabForegroundInactiveFrameInactive);
  auto pintar = [&](const gfx::VectorIcon& icono, int x, int tamano) {
    lienzo->DrawImageInt(gfx::CreateVectorIcon(icono, tamano, color),
                         GetMirroredXWithWidthInView(x, tamano),
                         (height() - tamano) / 2);
  };
  pintar(plegada_ ? vector_icons::kFolderFilledIcon
                  : vector_icons::kFolderOpenIcon,
         kMargen, kIcono);
  if (casilla_) {
    return;
  }
  const int x_flecha = width() - kMargen - kFlecha;
  if (encima_) {
    pintar(plegada_ ? kKeyboardArrowRightIcon : kKeyboardArrowDownIcon,
           x_flecha, kFlecha);
  } else if (plegada_ && pestanas_ > 0) {
    // Cuántas pestañas guarda.
    lienzo->DrawStringRectWithFlags(
        base::NumberToString16(pestanas_),
        nombre_->font_list().DeriveWithSizeDelta(-1),
        SkColorSetA(color, SkColorGetA(color) * 2 / 3),
        GetMirroredRect(
            gfx::Rect(x_flecha - kEntre, 0, kFlecha + kEntre, height())),
        gfx::Canvas::TEXT_ALIGN_RIGHT | gfx::Canvas::NO_SUBPIXEL_RENDERING);
  }
}

void CabeceraCarpeta::AddedToWidget() {
  aviso_activa_ = GetWidget()->RegisterPaintAsActiveChangedCallback(
      base::BindRepeating(&CabeceraCarpeta::OnThemeChanged,
                          base::Unretained(this)));
}

void CabeceraCarpeta::RemovedFromWidget() {
  aviso_activa_ = {};
}

void CabeceraCarpeta::OnThemeChanged() {
  views::View::OnThemeChanged();
  if (const ui::ColorProvider* colores = GetColorProvider()) {
    nombre_->SetEnabledColor(colores->GetColor(
        GetWidget()->ShouldPaintAsActive()
            ? kColorTabForegroundInactiveFrameActive
            : kColorTabForegroundInactiveFrameInactive));
  }
  SchedulePaint();
}

void CabeceraCarpeta::OnMouseEntered(const ui::MouseEvent& evento) {
  encima_ = true;
  SchedulePaint();
}

void CabeceraCarpeta::OnMouseExited(const ui::MouseEvent& evento) {
  encima_ = false;
  SchedulePaint();
}

bool CabeceraCarpeta::OnMousePressed(const ui::MouseEvent& evento) {
  if (evento.IsOnlyLeftMouseButton()) {
    y_pulsado_ = evento.y();
    arrastrando_ = false;
    doble_clic_ = evento.GetClickCount() == 2;
  }
  return true;
}

bool CabeceraCarpeta::OnMouseDragged(const ui::MouseEvent& evento) {
  if (casilla_ || !evento.IsLeftMouseButton()) {
    return true;
  }
  if (!arrastrando_ && std::abs(evento.y() - y_pulsado_) < kUmbralArrastre) {
    return true;
  }
  arrastrando_ = true;
  if (delegado_) {
    delegado_->ArrastrarCarpeta(id_, evento.y() + y());
  }
  return true;
}

void CabeceraCarpeta::OnMouseReleased(const ui::MouseEvent& evento) {
  if (std::exchange(arrastrando_, false)) {
    SchedulePaint();
    return;
  }
  if (!evento.IsOnlyLeftMouseButton() || casilla_ ||
      !HitTestPoint(evento.location()) || !delegado_) {
    return;
  }
  // El segundo clic del doble deja la carpeta como estaba antes del primero.
  const bool editar = std::exchange(doble_clic_, false);
  base::WeakPtr<CabeceraCarpeta> esta = weak_factory_.GetWeakPtr();
  delegado_->AlternarCarpeta(id_);
  if (editar && esta) {
    EditarNombre();
  }
}

void CabeceraCarpeta::OnMouseCaptureLost() {
  arrastrando_ = false;
  SchedulePaint();
}

void CabeceraCarpeta::OnGestureEvent(ui::GestureEvent* evento) {
  if (evento->type() == ui::EventType::kGestureTap && delegado_) {
    delegado_->AlternarCarpeta(id_);
    evento->SetHandled();
  }
}

bool CabeceraCarpeta::OnKeyPressed(const ui::KeyEvent& evento) {
  switch (evento.key_code()) {
    case ui::VKEY_RETURN:
    case ui::VKEY_SPACE:
      if (delegado_) {
        delegado_->AlternarCarpeta(id_);
      }
      return true;
    case ui::VKEY_LEFT:
    case ui::VKEY_RIGHT:
      if (delegado_ && plegada_ == (evento.key_code() == ui::VKEY_RIGHT)) {
        delegado_->AlternarCarpeta(id_);
      }
      return true;
    case ui::VKEY_F2:
      EditarNombre();
      return true;
    default:
      return false;
  }
}

void CabeceraCarpeta::OnFocus() {
  views::View::OnFocus();
  ScrollViewToVisible();
}

bool CabeceraCarpeta::HandleKeyEvent(views::Textfield* casilla,
                                     const ui::KeyEvent& evento) {
  if (evento.type() != ui::EventType::kKeyPressed ||
      (evento.key_code() != ui::VKEY_RETURN &&
       evento.key_code() != ui::VKEY_ESCAPE)) {
    return false;
  }
  // Fuera del evento, que aún usa la casilla.
  base::SingleThreadTaskRunner::GetCurrentDefault()->PostTask(
      FROM_HERE,
      base::BindOnce(&CabeceraCarpeta::TerminarNombre,
                     weak_factory_.GetWeakPtr(),
                     /*guardar=*/evento.key_code() == ui::VKEY_RETURN));
  return true;
}

void CabeceraCarpeta::ShowContextMenuForViewImpl(
    views::View* origen,
    const gfx::Point& punto,
    ui::mojom::MenuSourceType tipo) {
  const bool es = carpetas::EnEspanol();
  menu_ = std::make_unique<ui::SimpleMenuModel>(this);
  menu_->AddItem(kNuevaPestana, es ? u"Nueva pestaña en la carpeta"
                                   : u"New tab in folder");
  menu_->AddItem(kNuevaCarpeta, es ? u"Nueva carpeta dentro"
                                   : u"New folder inside");
  menu_->AddItem(kRenombrar, es ? u"Cambiar el nombre" : u"Rename");
  menu_->AddSeparator(ui::NORMAL_SEPARATOR);
  if (pestanas_ > 0) {
    menu_->AddItem(kDeshacer, es ? u"Deshacer la carpeta (deja las pestañas)"
                                 : u"Ungroup folder (keep tabs)");
    menu_->AddItem(kCerrar, es ? u"Cerrar la carpeta y sus pestañas"
                               : u"Close folder and its tabs");
  } else {
    menu_->AddItem(kCerrar, es ? u"Eliminar la carpeta" : u"Delete folder");
  }
  menu_abierto_ = std::make_unique<views::MenuRunner>(
      menu_.get(),
      views::MenuRunner::HAS_MNEMONICS | views::MenuRunner::CONTEXT_MENU);
  menu_abierto_->RunMenuAt(GetWidget(), nullptr, gfx::Rect(punto, gfx::Size()),
                           views::MenuAnchorPosition::kTopLeft, tipo);
}

void CabeceraCarpeta::ExecuteCommand(int comando, int event_flags) {
  if (!delegado_) {
    return;
  }
  switch (comando) {
    case kRenombrar:
      // Cuando se haya cerrado el menú, que devuelve el foco a la página.
      base::SingleThreadTaskRunner::GetCurrentDefault()->PostTask(
          FROM_HERE, base::BindOnce(&CabeceraCarpeta::EditarNombre,
                                    weak_factory_.GetWeakPtr()));
      break;
    case kNuevaPestana:
      delegado_->NuevaPestanaEnCarpeta(id_);
      break;
    case kNuevaCarpeta:
      delegado_->NuevaCarpetaEnCarpeta(id_);
      break;
    case kDeshacer:
      delegado_->DeshacerCarpeta(id_);
      break;
    case kCerrar:
      delegado_->CerrarCarpeta(id_);
      break;
  }
}

BEGIN_METADATA(CabeceraCarpeta)
END_METADATA

}  // namespace rumba
