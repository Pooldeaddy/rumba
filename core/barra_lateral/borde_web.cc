#include "rumba/barra_lateral/borde_web.h"

#include <algorithm>
#include <memory>

#include "base/numerics/safe_conversions.h"
#include "cc/paint/paint_flags.h"
#include "rumba/barra_lateral/barra_lateral.h"
#include "ui/base/metadata/metadata_impl_macros.h"
#include "ui/color/color_id.h"
#include "ui/color/color_provider.h"
#include "ui/compositor/layer.h"
#include "ui/gfx/canvas.h"
#include "ui/gfx/color_utils.h"
#include "ui/gfx/geometry/rect_f.h"
#include "ui/gfx/scoped_canvas.h"
#include "ui/views/accessibility/view_accessibility.h"
#include "ui/views/view_class_properties.h"
#include "ui/views/view_utils.h"

namespace rumba {

BordeWeb::BordeWeb() {
  SetCanProcessEventsWithinSubtree(false);
  SetProperty(views::kViewIgnoredByLayoutKey, true);
  GetViewAccessibility().SetIsIgnored(true);
  // Con capa propia, su origen cae en un píxel entero. Pintada en la del fondo
  // quedaba a medio píxel, y más gruesa por la izquierda que por abajo.
  SetPaintToLayer();
  layer()->SetFillsBoundsOpaquely(false);
}

BordeWeb::~BordeWeb() = default;

// static
void BordeWeb::Colocar(views::View* fondo, const views::View* web) {
  BordeWeb* borde = nullptr;
  for (views::View* hijo : fondo->children()) {
    if (auto* suyo = views::AsViewClass<BordeWeb>(hijo)) {
      borde = suyo;
      break;
    }
  }
  if (!web || !web->GetVisible()) {
    if (borde) {
      borde->SetVisible(false);
    }
    return;
  }
  if (!borde) {
    borde = fondo->AddChildView(std::make_unique<BordeWeb>());
  }
  gfx::Rect zona =
      views::View::ConvertRectToTarget(web, fondo, web->GetLocalBounds());
  // Un punto de más para cuadrar la línea con los píxeles al pintarla.
  zona.Outset(kBordeWeb + 1);
  borde->SetBoundsRect(zona);
  borde->SetVisible(true);
}

void BordeWeb::OnPaint(gfx::Canvas* lienzo) {
  if (!GetColorProvider()) {
    return;
  }
  // Negro translúcido: sale el color que tenga la ventana en cada punto, más
  // oscuro. Con una ventana oscura hace falta más para que se note.
  const bool oscuro =
      color_utils::IsDark(GetColorProvider()->GetColor(ui::kColorFrameActive));
  cc::PaintFlags pincel;
  pincel.setAntiAlias(true);
  pincel.setColor(SkColorSetA(SK_ColorBLACK, oscuro ? 0x60 : 0x38));
  // La web empieza en un píxel entero aunque la escala sea del 125 % o el 150 %,
  // pero puede acabar a mitad de uno. La línea empieza en el siguiente, para que
  // no la tape y salga igual de gruesa en los cuatro lados.
  gfx::ScopedCanvas guarda(lienzo);
  const float escala = lienzo->UndoDeviceScaleFactor();
  const gfx::Rect aqui = ConvertRectToWidget(GetLocalBounds());
  gfx::Rect web = aqui;
  web.Inset(kBordeWeb + 1);
  gfx::Rect linea(base::ClampRound(web.x() * escala),
                  base::ClampRound(web.y() * escala),
                  base::ClampCeil(web.width() * escala - 0.01f),
                  base::ClampCeil(web.height() * escala - 0.01f));
  linea.Offset(-base::ClampRound(aqui.x() * escala),
               -base::ClampRound(aqui.y() * escala));
  // Hacia abajo: un solo píxel hasta la escala del 200 %.
  const int grueso = std::max(1, base::ClampFloor(kBordeWeb * escala));
  linea.Outset(grueso);
  lienzo->DrawRoundRect(gfx::RectF(linea), kRadioContenido * escala + grueso,
                        pincel);
}

void BordeWeb::OnThemeChanged() {
  views::View::OnThemeChanged();
  SchedulePaint();
}

BEGIN_METADATA(BordeWeb)
END_METADATA

}  // namespace rumba
