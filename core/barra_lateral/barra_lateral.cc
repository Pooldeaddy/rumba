#include "rumba/barra_lateral/barra_lateral.h"

#include <algorithm>
#include <vector>

#include "base/command_line.h"
#include "base/memory/raw_ptr.h"
#include "cc/paint/paint_flags.h"
#include "cc/paint/paint_shader.h"
#include "third_party/skia/include/core/SkPoint.h"
#include "ui/base/class_properties.h"
#include "ui/gfx/canvas.h"
#include "ui/gfx/color_utils.h"
#include "ui/gfx/geometry/rect.h"
#include "ui/gfx/geometry/vector2d.h"
#include "ui/views/layout/layout_manager_base.h"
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

namespace {

// Un botón de la barra, en el orden en que va de izquierda a derecha, y si va
// pegado a la derecha (los que en la barra van después de la de direcciones).
struct Boton {
  raw_ptr<views::View> vista;
  bool a_la_derecha;
};

// Los botones que se pueden mostrar, en orden. Cuenta también los que el
// reparto en una fila de Chromium ocultó por falta de sitio: en el lateral
// pasan a otra fila. No cuenta los que están ocultos a propósito (los que el
// usuario no tiene configurados).
std::vector<Boton> BotonesMostrables(const views::View* barra,
                                     const views::View* direcciones,
                                     const views::LayoutManagerBase* gestor) {
  std::vector<Boton> botones;
  bool despues = false;
  for (views::View* hijo : barra->children()) {
    if (hijo == direcciones) {
      despues = true;
      continue;
    }
    const bool mostrable =
        gestor ? gestor->CanBeVisible(hijo) : hijo->GetVisible();
    if (mostrable && !hijo->GetPreferredSize().IsEmpty()) {
      botones.push_back({hijo, despues});
    }
  }
  return botones;
}

// Reparte los botones en filas del ancho dado; devuelve dónde empieza cada
// fila (índices en `botones`).
std::vector<size_t> RepartirEnFilas(const std::vector<Boton>& botones,
                                    int ancho) {
  std::vector<size_t> inicios;
  const int disponible = std::max(0, ancho - 2 * kRelleno);
  int ocupado = 0;
  for (size_t i = 0; i < botones.size(); ++i) {
    const int w = botones[i].vista->GetPreferredSize().width();
    if (inicios.empty() || (ocupado > 0 && ocupado + kEntreBotones + w >
                                               disponible)) {
      inicios.push_back(i);
      ocupado = w;
    } else {
      ocupado += kEntreBotones + w;
    }
  }
  return inicios;
}

int AltoBotones(const std::vector<Boton>& botones) {
  int alto = 0;
  for (const Boton& boton : botones) {
    alto = std::max(alto, boton.vista->GetPreferredSize().height());
  }
  return alto ? alto : 32;
}

}  // namespace

gfx::Size TamanoEnFilas(const views::View* barra,
                        int ancho,
                        const views::View* direcciones,
                        const views::LayoutManagerBase* gestor) {
  const std::vector<Boton> botones =
      BotonesMostrables(barra, direcciones, gestor);
  const int filas =
      std::max<int>(1, RepartirEnFilas(botones, ancho).size());
  const int alto_direcciones =
      direcciones ? direcciones->GetPreferredSize().height() : 0;
  return gfx::Size(ancho, kRelleno + filas * AltoBotones(botones) +
                              (filas - 1) * kEntreBotones + kEntreFilas +
                              alto_direcciones + kAbajo);
}

void ColocarEnFilas(views::View* barra,
                    views::View* direcciones,
                    const views::LayoutManagerBase* gestor) {
  const int ancho = barra->width();
  const std::vector<Boton> botones =
      BotonesMostrables(barra, direcciones, gestor);
  std::vector<size_t> inicios = RepartirEnFilas(botones, ancho);
  const int alto_fila = AltoBotones(botones);

  auto colocar = [barra](views::View* vista, const gfx::Rect& logico) {
    // Los que el reparto en una fila ocultó por falta de sitio vuelven a
    // verse aquí. Como la barra lateral no hace ese reparto, no se repite.
    if (!vista->GetVisible()) {
      vista->SetVisible(true);
    }
    vista->SetBoundsRect(barra->GetMirroredRect(logico));
  };

  // Cada fila: los de antes de la barra de direcciones desde la izquierda y
  // los de después pegados a la derecha (el menú, siempre en la esquina).
  int y = kRelleno;
  inicios.push_back(botones.size());
  for (size_t f = 0; f + 1 < inicios.size(); ++f) {
    int x = kRelleno;
    for (size_t i = inicios[f]; i < inicios[f + 1]; ++i) {
      if (botones[i].a_la_derecha) {
        break;
      }
      const gfx::Size tam = botones[i].vista->GetPreferredSize();
      colocar(botones[i].vista,
              gfx::Rect(x, y + (alto_fila - tam.height()) / 2, tam.width(),
                        tam.height()));
      x += tam.width() + kEntreBotones;
    }
    int derecha = ancho - kRelleno;
    for (size_t i = inicios[f + 1]; i-- > inicios[f];) {
      if (!botones[i].a_la_derecha) {
        break;
      }
      const gfx::Size tam = botones[i].vista->GetPreferredSize();
      colocar(botones[i].vista,
              gfx::Rect(derecha - tam.width(),
                        y + (alto_fila - tam.height()) / 2, tam.width(),
                        tam.height()));
      derecha -= tam.width() + kEntreBotones;
    }
    y += alto_fila + kEntreBotones;
  }
  if (inicios.size() > 1) {
    y -= kEntreBotones;
  } else {
    y += alto_fila;  // sin botones, se guarda igualmente su fila
  }

  // Debajo, la barra de direcciones a todo el ancho.
  if (direcciones) {
    const int alto = direcciones->GetPreferredSize().height();
    colocar(direcciones, gfx::Rect(kRelleno, y + kEntreFilas,
                                   std::max(0, ancho - 2 * kRelleno), alto));
  }

  // El resto (ocultos a propósito, separadores vacíos...) sin tamaño.
  for (views::View* hijo : barra->children()) {
    if (hijo != direcciones &&
        std::ranges::none_of(botones, [hijo](const Boton& boton) {
          return boton.vista == hijo;
        })) {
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
