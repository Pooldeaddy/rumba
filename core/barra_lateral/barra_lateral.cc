#include "rumba/barra_lateral/barra_lateral.h"

#include <algorithm>
#include <vector>

#include "base/command_line.h"
#include "cc/paint/paint_flags.h"
#include "cc/paint/paint_shader.h"
#include "third_party/skia/include/core/SkPoint.h"
#include "ui/base/class_properties.h"
#include "ui/gfx/canvas.h"
#include "ui/gfx/color_utils.h"
#include "ui/gfx/geometry/rect.h"
#include "ui/gfx/geometry/vector2d.h"
#include "ui/views/view.h"

namespace rumba {

DEFINE_UI_CLASS_PROPERTY_KEY(bool, kBarraEnLateral, false)
DEFINE_UI_CLASS_PROPERTY_KEY(bool, kBarraOculta, false)
// Se guarda como int: es el tipo que Chromium ya sabe guardar.
DEFINE_UI_CLASS_PROPERTY_KEY(int, kColorEspacio, 0)

namespace {

// Colores de la marca.
constexpr SkColor kCoral = SkColorSetRGB(0xFF, 0x6B, 0x57);
constexpr SkColor kVioleta = SkColorSetRGB(0x6E, 0x56, 0xF7);

}  // namespace

bool BarraOculta(const views::View* browser_view) {
  return browser_view->GetProperty(kBarraOculta);
}

void AlternarBarraOculta(views::View* browser_view) {
  browser_view->SetProperty(kBarraOculta,
                            !browser_view->GetProperty(kBarraOculta));
  browser_view->InvalidateLayout();
  browser_view->SchedulePaint();
}

bool PonerColorEspacio(views::View* browser_view, SkColor color) {
  const int valor = static_cast<int>(color);
  if (browser_view->GetProperty(kColorEspacio) == valor) {
    return false;
  }
  browser_view->SetProperty(kColorEspacio, valor);
  return true;
}

SkColor ColorEspacio(const views::View* browser_view) {
  return static_cast<SkColor>(browser_view->GetProperty(kColorEspacio));
}

bool BarraLateralActiva() {
  return !base::CommandLine::ForCurrentProcess()->HasSwitch(
      kInterruptorBarraClasica);
}

void PintarDegradado(gfx::Canvas* lienzo,
                     const gfx::Rect& zona,
                     const gfx::Vector2d& origen,
                     const gfx::Size& ventana,
                     SkColor base,
                     bool activa,
                     SkColor espacio) {
  // En oscuro, un toque de color; en claro, tonos pastel como en el
  // prototipo. Con la ventana inactiva, la mitad.
  const bool oscuro = color_utils::IsDark(base);
  float tinte = oscuro ? 0.16f : 0.34f;
  if (!activa) {
    tinte /= 2;
  }
  // Sin espacio, coral y violeta; con espacio, su color y el mismo girado
  // 35° en el círculo cromático, como los degradados del prototipo.
  SkColor color_inicio = kCoral;
  SkColor color_fin = kVioleta;
  if (SkColorGetA(espacio) != 0) {
    color_inicio = espacio;
    color_utils::HSL hsl;
    color_utils::SkColorToHSL(espacio, &hsl);
    hsl.h = hsl.h + 35.0 / 360.0;
    if (hsl.h >= 1.0) {
      hsl.h -= 1.0;
    }
    color_fin = color_utils::HSLToSkColor(hsl, SK_AlphaOPAQUE);
  }
  const SkColor inicio = color_utils::AlphaBlend(color_inicio, base, tinte);
  const SkColor fin = color_utils::AlphaBlend(color_fin, base, tinte);

  // De la esquina superior izquierda a la inferior derecha de la ventana,
  // pasado a las coordenadas de la vista.
  const SkPoint puntos[2] = {
      SkPoint::Make(-origen.x(), -origen.y()),
      SkPoint::Make(ventana.width() - origen.x(),
                    ventana.height() - origen.y())};
  const SkColor4f colores[2] = {SkColor4f::FromColor(inicio),
                                SkColor4f::FromColor(fin)};
  cc::PaintFlags pincel;
  pincel.setShader(cc::PaintShader::MakeLinearGradient(puntos, colores, nullptr,
                                                       2, SkTileMode::kClamp));
  pincel.setAntiAlias(false);
  lienzo->DrawRect(zona, pincel);
}

}  // namespace rumba
