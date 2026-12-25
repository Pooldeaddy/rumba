#include "rumba/barra_lateral/personalizar.h"

#include <algorithm>
#include <memory>
#include <utility>

#include "base/functional/bind.h"
#include "base/task/single_thread_task_runner.h"
#include "rumba/barra_lateral/barra_lateral.h"
#include "rumba/barra_lateral/panel_cristal.h"
#include "rumba/idioma/idioma.h"
#include "ui/base/metadata/metadata_header_macros.h"
#include "ui/base/metadata/metadata_impl_macros.h"
#include "ui/base/mojom/dialog_button.mojom.h"
#include "ui/color/color_id.h"
#include "ui/display/screen.h"
#include "ui/events/event.h"
#include "ui/gfx/geometry/insets.h"
#include "ui/gfx/geometry/rect.h"
#include "ui/views/accessibility/view_accessibility.h"
#include "ui/views/background.h"
#include "ui/views/border.h"
#include "ui/views/bubble/bubble_border.h"
#include "ui/views/bubble/bubble_dialog_delegate_view.h"
#include "ui/views/controls/button/toggle_button.h"
#include "ui/views/controls/image_view.h"
#include "ui/views/controls/label.h"
#include "ui/views/controls/link.h"
#include "ui/views/layout/box_layout.h"
#include "ui/views/style/typography.h"
#include "ui/views/widget/widget.h"

namespace rumba {
namespace {

constexpr int kAnchoFila = 268;
constexpr int kLadoIcono = 18;

std::unique_ptr<views::Label> Etiqueta(const std::u16string& texto,
                                       int estilo) {
  auto etiqueta = std::make_unique<views::Label>(
      texto, views::style::CONTEXT_LABEL, estilo);
  etiqueta->SetHorizontalAlignment(gfx::ALIGN_LEFT);
  // Va sobre cristal: el suavizado por subpíxel necesita un fondo liso.
  etiqueta->SetSubpixelRenderingEnabled(false);
  return etiqueta;
}

// Icono, nombre e interruptor. Vale pulsar en cualquier parte de la fila.
class Fila : public views::View {
  METADATA_HEADER(Fila, views::View)

 public:
  explicit Fila(BotonPersonalizable boton) : poner_(std::move(boton.poner)) {
    auto* fila = SetLayoutManager(std::make_unique<views::BoxLayout>(
        views::BoxLayout::Orientation::kHorizontal, gfx::Insets::VH(6, 10),
        12));
    fila->set_cross_axis_alignment(
        views::BoxLayout::CrossAxisAlignment::kCenter);
    AddChildView(std::make_unique<views::ImageView>(boton.icono))
        ->SetImageSize(gfx::Size(kLadoIcono, kLadoIcono));
    auto* nombre = AddChildView(
        Etiqueta(boton.nombre, views::style::STYLE_PRIMARY));
    nombre->SetElideBehavior(gfx::ELIDE_TAIL);
    fila->SetFlexForView(nombre, 1);
    interruptor_ = AddChildView(std::make_unique<views::ToggleButton>(
        base::BindRepeating(&Fila::Avisar, base::Unretained(this))));
    interruptor_->SetIsOn(boton.puesto);
    interruptor_->GetViewAccessibility().SetName(boton.nombre);
    SetNotifyEnterExitOnChild(true);
  }

  // views::View:
  gfx::Size CalculatePreferredSize(
      const views::SizeBounds& hueco) const override {
    return gfx::Size(
        kAnchoFila,
        views::View::CalculatePreferredSize(hueco).height());
  }
  bool OnMousePressed(const ui::MouseEvent& evento) override {
    return evento.IsOnlyLeftMouseButton();
  }
  void OnMouseReleased(const ui::MouseEvent& evento) override {
    if (evento.IsOnlyLeftMouseButton() && HitTestPoint(evento.location())) {
      interruptor_->AnimateIsOn(!interruptor_->GetIsOn());
      Avisar();
    }
  }
  void OnMouseEntered(const ui::MouseEvent& evento) override {
    SetBackground(views::CreateRoundedRectBackground(
        ui::kColorMenuItemBackgroundHighlighted, 8));
  }
  void OnMouseExited(const ui::MouseEvent& evento) override {
    SetBackground(nullptr);
  }

 private:
  void Avisar() { poner_.Run(interruptor_->GetIsOn()); }

  base::RepeatingCallback<void(bool)> poner_;
  raw_ptr<views::ToggleButton> interruptor_ = nullptr;
};

BEGIN_METADATA(Fila)
END_METADATA

}  // namespace

void AbrirPersonalizar(views::View* barra,
                       std::vector<ColumnaPersonalizable> columnas,
                       base::OnceClosure aspecto) {
  views::Widget* const ventana = barra->GetWidget();
  if (!ventana) {
    return;
  }
  auto panel = std::make_unique<PanelDeCristal>();
  panel->SetLayoutManager(std::make_unique<views::BoxLayout>(
      views::BoxLayout::Orientation::kVertical, gfx::Insets(), 4));
  const std::u16string titulo =
      idioma::Texto(u"Personalizar la barra", u"Customize the bar");
  panel->AddChildView(Etiqueta(titulo, views::style::STYLE_BODY_2_EMPHASIS))
      ->SetBorder(views::CreateEmptyBorder(gfx::Insets::TLBR(6, 10, 4, 10)));

  auto* lado_a_lado = panel->AddChildView(std::make_unique<views::View>());
  lado_a_lado
      ->SetLayoutManager(std::make_unique<views::BoxLayout>(
          views::BoxLayout::Orientation::kHorizontal, gfx::Insets(), 12))
      ->set_cross_axis_alignment(views::BoxLayout::CrossAxisAlignment::kStart);
  for (ColumnaPersonalizable& columna : columnas) {
    auto* caja = lado_a_lado->AddChildView(std::make_unique<views::View>());
    caja->SetLayoutManager(std::make_unique<views::BoxLayout>(
        views::BoxLayout::Orientation::kVertical));
    caja->AddChildView(Etiqueta(columna.titulo, views::style::STYLE_SECONDARY))
        ->SetBorder(views::CreateEmptyBorder(gfx::Insets::TLBR(6, 10, 4, 10)));
    for (BotonPersonalizable& boton : columna.botones) {
      caja->AddChildView(std::make_unique<Fila>(std::move(boton)));
    }
  }

  auto* pie = panel->AddChildView(std::make_unique<views::View>());
  auto* reparto = pie->SetLayoutManager(std::make_unique<views::BoxLayout>(
      views::BoxLayout::Orientation::kHorizontal,
      gfx::Insets::TLBR(8, 10, 6, 10), 16));
  auto* nota = pie->AddChildView(
      Etiqueta(idioma::Texto(u"Arrastra los iconos en la barra para ordenarlos.",
                             u"Drag the icons on the bar to reorder them."),
               views::style::STYLE_SECONDARY));
  reparto->SetFlexForView(nota, 1);
  auto* mas = pie->AddChildView(std::make_unique<views::Link>(
      idioma::Texto(u"Más en Aspecto…", u"More in Appearance…")));
  mas->SetSubpixelRenderingEnabled(false);

  // Donde está el ratón: ahí se acaba de abrir el menú.
  const gfx::Rect sitio = barra->GetBoundsInScreen();
  const gfx::Point raton = display::Screen::Get()->GetCursorScreenPoint();
  const int x = raton.x() >= sitio.x() && raton.x() < sitio.right()
                    ? raton.x()
                    : sitio.CenterPoint().x();
  auto delegado = std::make_unique<views::BubbleDialogDelegate>(
      nullptr, views::BubbleBorder::TOP_LEFT,
      views::BubbleBorder::DIALOG_SHADOW, /*autosize=*/true);
  delegado->set_parent_window(ventana->GetNativeView());
  delegado->SetAnchorRect(gfx::Rect(x, sitio.y() + kAltoBarraSuperior, 1, 1));
  delegado->SetButtons(static_cast<int>(ui::mojom::DialogButton::kNone));
  delegado->SetShowCloseButton(false);
  delegado->set_margins(gfx::Insets(8));
  delegado->SetAccessibleTitle(titulo);
  delegado->set_corner_radius(PanelDeCristal::kRadio);
  PanelDeCristal* const contenido = delegado->SetContentsView(std::move(panel));
  views::BubbleDialogDelegate* const burbuja = delegado.get();
  views::Widget* const suya =
      views::BubbleDialogDelegate::CreateBubbleDeprecated(
          std::move(delegado),
          views::Widget::InitParams::NATIVE_WIDGET_OWNS_WIDGET);
  mas->SetCallback(base::BindRepeating(
      [](base::WeakPtr<views::Widget> suya, base::OnceClosure* aspecto) {
        if (suya && *aspecto) {
          suya->Close();
          base::SingleThreadTaskRunner::GetCurrentDefault()->PostTask(
              FROM_HERE, std::move(*aspecto));
        }
      },
      suya->GetWeakPtr(),
      base::Owned(std::make_unique<base::OnceClosure>(std::move(aspecto)))));
  contenido->PonerCristal(burbuja);
  suya->Show();
}

}  // namespace rumba
