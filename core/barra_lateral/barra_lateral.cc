#include "rumba/barra_lateral/barra_lateral.h"

#include <algorithm>
#include <vector>

#include "base/command_line.h"
#include "base/numerics/safe_conversions.h"
#include "cc/paint/paint_flags.h"
#include "cc/paint/paint_shader.h"
#include "rumba/aspecto/aspecto.h"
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
                     const Aspecto& aspecto,
                     bool material,
                     SkColor espacio) {
  // Con la intensidad de serie (50): en oscuro, un toque de color; en claro,
  // tonos pastel. Con la ventana inactiva, la mitad.
  const bool oscuro = color_utils::IsDark(base);
  float tinte = (oscuro ? 0.36f : 0.60f) * aspecto.intensidad / 100.0f;
  if (!activa) {
    tinte /= 2;
  }
  SkColor color_inicio = aspecto.paleta.inicio;
  SkColor color_fin = aspecto.paleta.fin;
  if (!aspecto.degradado) {
    color_inicio = color_fin = aspecto.paleta.acento;
  }
  // Manda la paleta; el espacio activo pone su color al final.
  const bool con_espacio = aspecto.degradado && aspecto.color_espacios &&
                           SkColorGetA(espacio) != 0;
  if (con_espacio) {
    // El lateral solo llega a medio degradado: si el color del espacio no
    // entra ya ahí, al cambiar de espacio no se nota.
    color_fin = color_utils::AlphaBlend(espacio, color_fin, 0.6f);
  }
  const auto tenir = [&](SkColor color) {
    return material ? SkColorSetA(color, base::ClampRound(tinte * 255))
                    : color_utils::AlphaBlend(color, base, tinte);
  };

  // De la esquina superior izquierda a la inferior derecha de la ventana,
  // pasado a las coordenadas de la vista.
  const SkPoint puntos[2] = {
      SkPoint::Make(-origen.x(), -origen.y()),
      SkPoint::Make(ventana.width() - origen.x(),
                    ventana.height() - origen.y())};
  const SkColor4f colores[3] = {
      SkColor4f::FromColor(tenir(color_inicio)),
      SkColor4f::FromColor(tenir(color_fin)),
      SkColor4f::FromColor(tenir(con_espacio ? espacio : color_fin))};
  const SkScalar sitios[3] = {0, 0.55f, 1};
  cc::PaintFlags pincel;
  pincel.setShader(cc::PaintShader::MakeLinearGradient(puntos, colores, sitios,
                                                       3, SkTileMode::kClamp));
  pincel.setAntiAlias(false);
  lienzo->DrawRect(zona, pincel);
}

}  // namespace rumba
