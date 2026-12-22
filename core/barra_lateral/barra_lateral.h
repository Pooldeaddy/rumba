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

struct Aspecto;

// Interruptor para volver a la barra de herramientas de Chromium encima de la
// web, aunque las pestañas estén en el lateral.
inline constexpr char kInterruptorBarraClasica[] = "rumba-barra-clasica";

// Barra superior (barra_superior.h): su alto, el de los botones y la barra
// de direcciones que van dentro, y el ancho máximo de la barra de direcciones.
inline constexpr int kAltoBarraSuperior = 34;
inline constexpr int kAltoControlesBarraSuperior = 28;
inline constexpr int kAnchoMaximoDirecciones = 480;
// Altura de la fila de botones propia del lateral (plegar, buscar pestañas).
inline constexpr int kAlturaFilaPestanas = 36;

// Separación entre la web y el borde de la ventana.
inline constexpr int kMargenContenido = 8;
// Con el lateral oculto, al asomar flota con todo el alto, como una tarjeta
// encima de la web: kSeparacionFlotante lo aparta del borde izquierdo,
// kSeparacionFlotanteArriba de la barra superior y kRecorteFlotante del borde
// de abajo. kRadioFlotante es el de sus cuatro esquinas.
inline constexpr int kSeparacionFlotante = 20;
inline constexpr int kSeparacionFlotanteArriba = 12;
inline constexpr int kRecorteFlotante = 12;
inline constexpr int kRadioFlotante = 16;
// El cristal, igual que en los menús: lo opaco que es el velo (0–255) y, en el
// lateral flotante, lo que desenfoca la web y lo que se ve su borde.
inline constexpr int kOpacidadCristal = 0xB3;
inline constexpr float kOpacidadBordeCristal = 0.12f;
inline constexpr float kDesenfoqueFlotante = 30.0f;

// Grosor de la línea que rodea la web (borde_web.h).
inline constexpr int kBordeWeb = 1;

// Radio de las esquinas de la web.
inline constexpr int kRadioContenido = 10;

// Favoritos (pestañas fijadas): cuadrícula de 4 columnas con casillas altas.
inline constexpr int kColumnasFavoritos = 4;
inline constexpr int kAltoFavorito = 44;
inline constexpr int kSeparacionFavoritos = 8;

// Marca la barra de herramientas de Chromium cuando es la barra superior de
// Rumba (rumba/barra_lateral/barra_superior.h).
extern const ui::ClassProperty<bool>* const kBarraEnLateral;

// true salvo que se arranque con --rumba-barra-clasica.
bool BarraLateralActiva();

// Color del espacio activo, guardado en la BrowserView; transparente si no
// hay espacios. Lo pone el selector de espacios y lo usa el degradado.
// Devuelve si ha cambiado.
bool PonerColorEspacio(views::View* browser_view, SkColor color);
SkColor ColorEspacio(const views::View* browser_view);

// Pinta el fondo del marco con la paleta elegida (rumba/aspecto/aspecto.h), de
// arriba a la izquierda a abajo a la derecha. Con `material`, solo el color,
// translúcido, para que se vea debajo el material del sistema; sin él, el
// color mezclado con `base`.
// `zona` está en coordenadas de la vista que se pinta, `origen` es la posición
// de esa vista dentro de la ventana y `ventana` el tamaño de la ventana, para
// que el degradado siga de una vista a otra sin cortes.
void PintarDegradado(gfx::Canvas* lienzo,
                     const gfx::Rect& zona,
                     const gfx::Vector2d& origen,
                     const gfx::Size& ventana,
                     SkColor base,
                     bool activa,
                     const Aspecto& aspecto,
                     bool material,
                     SkColor espacio);

}  // namespace rumba

#endif  // RUMBA_BARRA_LATERAL_BARRA_LATERAL_H_
