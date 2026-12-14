#ifndef RUMBA_BARRA_LATERAL_BARRA_LATERAL_H_
#define RUMBA_BARRA_LATERAL_BARRA_LATERAL_H_

#include <vector>

#include "third_party/skia/include/core/SkColor.h"
#include "ui/base/class_property.h"
#include "ui/gfx/geometry/size.h"

namespace gfx {
class Canvas;
class Rect;
class Vector2d;
}  // namespace gfx

namespace views {
class View;
}

// Barra lateral de Rumba, como la de Arc: con las pestañas en el lateral, los
// botones y la barra de direcciones suben a la parte alta del lateral y la web
// ocupa toda la altura de la ventana. Ver docs/barra-lateral.md.
namespace rumba {

// Interruptor para volver a la barra de herramientas de Chromium encima de la
// web, aunque las pestañas estén en el lateral.
inline constexpr char kInterruptorBarraClasica[] = "rumba-barra-clasica";

// Altura de la fila de botones propia del lateral (plegar, buscar pestañas).
inline constexpr int kAlturaFilaPestanas = 36;

// Separación entre la web y el borde de la ventana.
inline constexpr int kMargenContenido = 8;

// Radio de las esquinas de la web.
inline constexpr int kRadioContenido = 10;

// Favoritos (pestañas fijadas): cuadrícula de 4 columnas con casillas altas.
inline constexpr int kColumnasFavoritos = 4;
inline constexpr int kAltoFavorito = 44;
inline constexpr int kSeparacionFavoritos = 8;

// Marca la barra de herramientas de Chromium cuando está en el lateral.
extern const ui::ClassProperty<bool>* const kBarraEnLateral;

// true salvo que se arranque con --rumba-barra-clasica.
bool BarraLateralActiva();

// Tamaño de la barra de herramientas en el lateral, en dos filas: los botones
// arriba y la barra de direcciones debajo, a todo el ancho.
gfx::Size TamanoEnDosFilas(int ancho,
                           const views::View* direcciones,
                           const views::View* boton);

// Coloca los hijos de `barra` en dos filas. Arriba, `inicio` desde la
// izquierda y `final` desde la derecha, mientras quepan; abajo, `direcciones`.
// El resto de hijos se queda sin tamaño. Los punteros nulos se saltan.
void ColocarEnDosFilas(views::View* barra,
                       views::View* direcciones,
                       const std::vector<views::View*>& inicio,
                       const std::vector<views::View*>& final);

// Pinta el fondo del marco con el degradado de Rumba: el color del tema
// teñido de coral arriba a la izquierda y de violeta abajo a la derecha.
// `zona` está en coordenadas de la vista que se pinta, `origen` es la posición
// de esa vista dentro de la ventana y `ventana` el tamaño de la ventana, para
// que el degradado siga de una vista a otra sin cortes.
void PintarDegradado(gfx::Canvas* lienzo,
                     const gfx::Rect& zona,
                     const gfx::Vector2d& origen,
                     const gfx::Size& ventana,
                     SkColor base,
                     bool activa);

}  // namespace rumba

#endif  // RUMBA_BARRA_LATERAL_BARRA_LATERAL_H_
