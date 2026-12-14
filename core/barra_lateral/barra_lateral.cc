#include "rumba/barra_lateral/barra_lateral.h"

#include <algorithm>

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

constexpr int kRelleno = 8;      // a los lados y arriba
constexpr int kEntreFilas = 6;   // entre los botones y la barra de direcciones
constexpr int kAbajo = 4;        // debajo de la barra de direcciones
constexpr int kEntreBotones = 2;

// Colores de la marca.
constexpr SkColor kCoral = SkColorSetRGB(0xFF, 0x6B, 0x57);
constexpr SkColor kVioleta = SkColorSetRGB(0x6E, 0x56, 0xF7);

int AltoFila(const views::View* boton) {
  return boton ? boton->GetPreferredSize().height() : 32;
}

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

gfx::Size TamanoEnDosFilas(int ancho,
                           const views::View* direcciones,
                           const views::View* boton) {
  const int alto_direcciones =
      direcciones ? direcciones->GetPreferredSize().height() : 0;
  return gfx::Size(ancho, kRelleno + AltoFila(boton) + kEntreFilas +
                              alto_direcciones + kAbajo);
}

void ColocarEnDosFilas(views::View* barra,
                       views::View* direcciones,
                       const std::vector<views::View*>& inicio,
                       const std::vector<views::View*>& final) {
  const int ancho = barra->width();
  const views::View* referencia = inicio.empty() ? nullptr : inicio.front();
  const int alto_fila = AltoFila(referencia);
  const int arriba = kRelleno;

  auto colocar = [barra](views::View* vista, const gfx::Rect& logico) {
    vista->SetBoundsRect(barra->GetMirroredRect(logico));
  };

  // Fila de arriba, desde la izquierda.
  int x = kRelleno;
  for (views::View* vista : inicio) {
    if (!vista || !vista->GetVisible()) {
      continue;
    }
    const gfx::Size tam = vista->GetPreferredSize();
    colocar(vista, gfx::Rect(x, arriba + (alto_fila - tam.height()) / 2,
                             tam.width(), tam.height()));
    x += tam.width() + kEntreBotones;
  }
  const int fin_inicio = x;

  // Fila de arriba, desde la derecha, mientras quepa.
  int derecha = ancho - kRelleno;
  for (views::View* vista : final) {
    if (!vista || !vista->GetVisible()) {
      continue;
    }
    const gfx::Size tam = vista->GetPreferredSize();
    const int hueco = derecha - fin_inicio;
    const int ancho_vista = std::min(tam.width(), std::max(0, hueco));
    colocar(vista, gfx::Rect(derecha - ancho_vista,
                             arriba + (alto_fila - tam.height()) / 2,
                             ancho_vista, tam.height()));
    derecha -= ancho_vista + (ancho_vista ? kEntreBotones : 0);
  }

  // Fila de abajo: la barra de direcciones a todo el ancho.
  if (direcciones) {
    const int alto = direcciones->GetPreferredSize().height();
    colocar(direcciones,
            gfx::Rect(kRelleno, arriba + alto_fila + kEntreFilas,
                      std::max(0, ancho - 2 * kRelleno), alto));
  }

  // El resto (separadores, botones que no caben en el lateral...) sin tamaño.
  for (views::View* hijo : barra->children()) {
    if (hijo != direcciones && !std::ranges::contains(inicio, hijo) &&
        !std::ranges::contains(final, hijo)) {
      hijo->SetBoundsRect(gfx::Rect());
    }
  }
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
