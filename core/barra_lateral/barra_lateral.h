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
class LayoutManagerBase;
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

// La barra de herramientas en el lateral: arriba los botones, en tantas filas
// como haga falta para que no se oculte ninguno; debajo, la barra de
// direcciones a todo el ancho. Los botones que van antes de `direcciones` en
// la barra, a la izquierda; los de después, a la derecha (así salen todos los
// que el usuario tenga configurados: adelante, página principal, extensiones,
// acciones fijadas...). `gestor`, el reparto de la barra, dice qué botones
// están ocultos a propósito; si es nulo, cuentan los visibles.
gfx::Size TamanoEnFilas(const views::View* barra,
                        int ancho,
                        const views::View* direcciones,
                        const views::LayoutManagerBase* gestor);
// Coloca los hijos de `barra` así. Los que se quedan fuera, sin tamaño.
void ColocarEnFilas(views::View* barra,
                    views::View* direcciones,
                    const views::LayoutManagerBase* gestor);

// Barra lateral oculta del todo (Ctrl+Mayús+S), en la BrowserView. La barra
// de herramientas vuelve arriba y la web ocupa todo el ancho.
bool BarraOculta(const views::View* browser_view);
void AlternarBarraOculta(views::View* browser_view);

// Color del espacio activo, guardado en la BrowserView; transparente si no
// hay espacios. Lo pone el selector de espacios y lo usa el degradado.
// Devuelve si ha cambiado.
bool PonerColorEspacio(views::View* browser_view, SkColor color);
SkColor ColorEspacio(const views::View* browser_view);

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
                     bool activa,
                     SkColor espacio = SK_ColorTRANSPARENT);

}  // namespace rumba

#endif  // RUMBA_BARRA_LATERAL_BARRA_LATERAL_H_
