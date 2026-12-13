#include "rumba/barra_lateral/barra_lateral.h"

#include <algorithm>

#include "base/command_line.h"
#include "ui/gfx/geometry/rect.h"
#include "ui/views/view.h"

namespace rumba {

DEFINE_UI_CLASS_PROPERTY_KEY(bool, kBarraEnLateral, false)

namespace {

constexpr int kRelleno = 8;      // a los lados y arriba
constexpr int kEntreFilas = 6;   // entre los botones y la barra de direcciones
constexpr int kAbajo = 4;        // debajo de la barra de direcciones
constexpr int kEntreBotones = 2;

int AltoFila(const views::View* boton) {
  return boton ? boton->GetPreferredSize().height() : 32;
}

}  // namespace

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

}  // namespace rumba
