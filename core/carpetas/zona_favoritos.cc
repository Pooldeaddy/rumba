#include "rumba/carpetas/zona_favoritos.h"

#include <algorithm>
#include <cmath>

#include "base/numerics/safe_conversions.h"
#include "base/time/time.h"
#include "cc/paint/paint_flags.h"
#include "chrome/browser/ui/color/chrome_color_id.h"
#include "chrome/browser/ui/layout_constants.h"
#include "rumba/barra_lateral/barra_lateral.h"
#include "ui/base/metadata/metadata_impl_macros.h"
#include "ui/color/color_id.h"
#include "ui/color/color_provider.h"
#include "ui/gfx/canvas.h"
#include "ui/gfx/color_utils.h"
#include "ui/gfx/geometry/point_f.h"
#include "ui/gfx/geometry/rect_f.h"
#include "ui/views/accessibility/view_accessibility.h"
#include "ui/views/view_class_properties.h"

namespace rumba {
namespace {

constexpr base::TimeDelta kDuracion = base::Milliseconds(160);
constexpr float kBorde = 2;

// Con letra clara, la ventana es oscura: también en incógnito y con temas.
bool Oscuro(const views::View* vista) {
  return !color_utils::IsDark(vista->GetColorProvider()->GetColor(
      kColorTabForegroundInactiveFrameActive));
}

SkColor Atenuar(SkColor color, double parte) {
  return SkColorSetA(color, base::ClampRound(SkColorGetA(color) * parte));
}

}  // namespace

int ColumnasFavoritos(int ancho, int minimo) {
  return std::clamp(
      (ancho + kSeparacionFavoritos) / (minimo + kSeparacionFavoritos), 1,
      kColumnasFavoritos);
}

gfx::Rect CasillaFavorito(int indice, int total, int columnas, int ancho) {
  const int filas = (total + columnas - 1) / columnas;
  const int por_fila = total / filas;
  // Las primeras filas llevan una más si no salen iguales.
  const int largas = total % filas;
  int fila = 0;
  int en_fila = por_fila + (largas > 0 ? 1 : 0);
  while (indice >= en_fila) {
    indice -= en_fila;
    ++fila;
    en_fila = por_fila + (fila < largas ? 1 : 0);
  }
  // Los bordes se redondean aquí para que la última llegue justo al final.
  const int util = ancho - kSeparacionFavoritos * (en_fila - 1);
  const int x = util * indice / en_fila;
  const int fin = util * (indice + 1) / en_fila;
  return gfx::Rect(x + indice * kSeparacionFavoritos,
                   fila * (kAltoFavorito + kSeparacionFavoritos), fin - x,
                   kAltoFavorito);
}

SkColor ColorCasillaFavorito(const views::View* vista,
                             bool activa,
                             double encima) {
  if (!vista->GetColorProvider()) {
    return SK_ColorTRANSPARENT;
  }
  const bool oscuro = Oscuro(vista);
  if (activa) {
    return SkColorSetA(SK_ColorWHITE, oscuro ? 0x4D : 0xF2);
  }
  return SkColorSetA(
      SK_ColorWHITE,
      base::ClampRound(oscuro ? std::lerp(0x1F, 0x33, encima)
                              : std::lerp(0x80, 0xB8, encima)));
}

ZonaFavoritos::ZonaFavoritos() : AnimationDelegateViews(this) {
  luz_.SetSlideDuration(kDuracion);
  SetCanProcessEventsWithinSubtree(false);
  SetProperty(views::kViewIgnoredByLayoutKey, true);
  GetViewAccessibility().SetIsIgnored(true);
}

ZonaFavoritos::~ZonaFavoritos() = default;

void ZonaFavoritos::Iluminar(bool si) {
  if (!gfx::Animation::ShouldRenderRichAnimation()) {
    luz_.Reset(si ? 1 : 0);
    SchedulePaint();
  } else if (si) {
    luz_.Show();
  } else {
    luz_.Hide();
  }
}

void ZonaFavoritos::PonerHueco(const std::optional<gfx::Rect>& hueco) {
  if (hueco_ != hueco) {
    hueco_ = hueco;
    SchedulePaint();
  }
}

void ZonaFavoritos::OnPaint(gfx::Canvas* lienzo) {
  const double luz = luz_.GetCurrentValue();
  if (luz <= 0 || GetContentsBounds().IsEmpty() || !GetColorProvider()) {
    return;
  }
  const bool oscuro = Oscuro(this);
  const SkColor acento = GetColorProvider()->GetColor(ui::kColorSysPrimary);
  const float radio =
      GetLayoutConstant(LayoutConstant::kVerticalTabCornerRadius);

  gfx::RectF zona(GetLocalBounds());
  zona.Inset(kBorde / 2);
  cc::PaintFlags pincel;
  pincel.setAntiAlias(true);
  // Primero luz y luego color: así se ve aunque la ventana sea del mismo tono
  // que el acento.
  pincel.setColor(
      Atenuar(SkColorSetA(SK_ColorWHITE, oscuro ? 0x1A : 0x8C), luz));
  lienzo->DrawRoundRect(zona, radio + kMargenZonaFavoritos, pincel);
  pincel.setColor(Atenuar(SkColorSetA(acento, oscuro ? 0x40 : 0x2E), luz));
  lienzo->DrawRoundRect(zona, radio + kMargenZonaFavoritos, pincel);
  pincel.setStyle(cc::PaintFlags::kStroke_Style);
  pincel.setStrokeWidth(kBorde);
  pincel.setColor(Atenuar(acento, luz));
  lienzo->DrawRoundRect(zona, radio + kMargenZonaFavoritos, pincel);

  // El hueco, con un «+». Mientras la zona se abre puede no caber aún.
  if (!hueco_ || hueco_->bottom() > height()) {
    return;
  }
  gfx::RectF hueco(*hueco_);
  pincel.setStyle(cc::PaintFlags::kFill_Style);
  pincel.setColor(Atenuar(SkColorSetA(acento, 0x40), luz));
  lienzo->DrawRoundRect(hueco, radio, pincel);
  constexpr float kBrazo = 6;
  const gfx::PointF centro = hueco.CenterPoint();
  pincel.setStyle(cc::PaintFlags::kStroke_Style);
  pincel.setStrokeCap(cc::PaintFlags::kRound_Cap);
  pincel.setColor(Atenuar(acento, luz));
  lienzo->DrawLine(gfx::PointF(centro.x() - kBrazo, centro.y()),
                   gfx::PointF(centro.x() + kBrazo, centro.y()), pincel);
  lienzo->DrawLine(gfx::PointF(centro.x(), centro.y() - kBrazo),
                   gfx::PointF(centro.x(), centro.y() + kBrazo), pincel);
}

void ZonaFavoritos::AnimationProgressed(const gfx::Animation* animacion) {
  SchedulePaint();
}

void ZonaFavoritos::AnimationEnded(const gfx::Animation* animacion) {
  SchedulePaint();
}

BEGIN_METADATA(ZonaFavoritos)
END_METADATA

}  // namespace rumba
