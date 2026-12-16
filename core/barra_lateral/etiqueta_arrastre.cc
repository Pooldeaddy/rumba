#include "rumba/barra_lateral/etiqueta_arrastre.h"

#include <algorithm>
#include <memory>

#include "ui/base/metadata/metadata_impl_macros.h"
#include "ui/base/models/image_model.h"
#include "ui/color/color_id.h"
#include "ui/compositor/layer.h"
#include "ui/gfx/geometry/insets.h"
#include "ui/gfx/geometry/point.h"
#include "ui/gfx/geometry/rect.h"
#include "ui/gfx/geometry/size.h"
#include "ui/gfx/text_constants.h"
#include "ui/views/accessibility/view_accessibility.h"
#include "ui/views/background.h"
#include "ui/views/border.h"
#include "ui/views/controls/image_view.h"
#include "ui/views/controls/label.h"
#include "ui/views/layout/box_layout.h"
#include "ui/views/view_class_properties.h"

namespace rumba {
namespace {

constexpr int kIcono = 16;
constexpr int kRadio = 10;
constexpr int kAnchoNombre = 200;
constexpr int kSeparacion = 14;
constexpr float kOpacidad = 0.95f;

}  // namespace

EtiquetaArrastre::EtiquetaArrastre(const ui::ImageModel& icono,
                                   const std::u16string& nombre) {
  SetPaintToLayer();
  layer()->SetFillsBoundsOpaquely(false);
  layer()->SetOpacity(kOpacidad);
  SetCanProcessEventsWithinSubtree(false);
  SetProperty(views::kViewIgnoredByLayoutKey, true);
  GetViewAccessibility().SetIsIgnored(true);
  SetBackground(views::CreateRoundedRectBackground(ui::kColorSysSurface,
                                                   kRadio));
  SetBorder(views::CreateRoundedRectBorder(1, kRadio, ui::kColorSysOutline));
  auto* caja = SetLayoutManager(std::make_unique<views::BoxLayout>(
      views::BoxLayout::Orientation::kHorizontal, gfx::Insets::VH(8, 12), 8));
  caja->set_cross_axis_alignment(views::BoxLayout::CrossAxisAlignment::kCenter);

  auto* imagen = AddChildView(std::make_unique<views::ImageView>(icono));
  imagen->SetImageSize(gfx::Size(kIcono, kIcono));
  auto* texto = AddChildView(std::make_unique<views::Label>(nombre));
  texto->SetBackgroundColor(ui::kColorSysSurface);
  texto->SetEnabledColor(ui::kColorSysOnSurface);
  texto->SetElideBehavior(gfx::ELIDE_TAIL);
  texto->SetMaximumWidthSingleLine(kAnchoNombre);
}

EtiquetaArrastre::~EtiquetaArrastre() = default;

void EtiquetaArrastre::Seguir(const gfx::Point& punto) {
  const gfx::Size tamano = GetPreferredSize();
  const gfx::Size zona = parent()->size();
  SetBoundsRect(gfx::Rect(
      gfx::Point(std::clamp(punto.x() + kSeparacion, 0,
                            std::max(0, zona.width() - tamano.width())),
                 std::clamp(punto.y() + kSeparacion, 0,
                            std::max(0, zona.height() - tamano.height()))),
      tamano));
}

BEGIN_METADATA(EtiquetaArrastre)
END_METADATA

}  // namespace rumba
