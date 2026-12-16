// Los favoritos en el lateral: el color de sus casillas y la zona iluminada que
// los rodea mientras se lleva una pestaña hacia ellos.

#ifndef RUMBA_CARPETAS_ZONA_FAVORITOS_H_
#define RUMBA_CARPETAS_ZONA_FAVORITOS_H_

#include <optional>

#include "third_party/skia/include/core/SkColor.h"
#include "ui/base/metadata/metadata_header_macros.h"
#include "ui/gfx/animation/slide_animation.h"
#include "ui/gfx/geometry/rect.h"
#include "ui/views/animation/animation_delegate_views.h"
#include "ui/views/view.h"

namespace rumba {

// Lo que sobresale la zona iluminada alrededor de las casillas.
inline constexpr int kMargenZonaFavoritos = 6;

// Cuántas columnas de favoritos caben en `ancho`, con casillas de al menos
// `minimo`. Como mucho, kColumnasFavoritos.
int ColumnasFavoritos(int ancho, int minimo);

// Sitio de la casilla `indice` de `total`. Cada fila ocupa todo el ancho, y las
// casillas se reparten entre las filas (5 son 3 y 2, no 4 y 1) para que no
// quede una sola estirada debajo de las demás.
gfx::Rect CasillaFavorito(int indice, int total, int columnas, int ancho);

// Fondo de la casilla de un favorito. Translúcido: va encima del color de la
// ventana, sea el que sea, y siempre se distingue de él.
// `encima`: cuánto se nota el ratón, de 0 a 1.
SkColor ColorCasillaFavorito(const views::View* vista,
                             bool activa,
                             double encima);

// Se pinta detrás de las casillas. No recibe el ratón.
class ZonaFavoritos : public views::View, public views::AnimationDelegateViews {
  METADATA_HEADER(ZonaFavoritos, views::View)

 public:
  ZonaFavoritos();
  ZonaFavoritos(const ZonaFavoritos&) = delete;
  ZonaFavoritos& operator=(const ZonaFavoritos&) = delete;
  ~ZonaFavoritos() override;

  void Iluminar(bool si);
  // Dónde caerá la pestaña, en coordenadas de esta vista.
  void PonerHueco(const std::optional<gfx::Rect>& hueco);

  // views::View:
  void OnPaint(gfx::Canvas* lienzo) override;

  // views::AnimationDelegateViews:
  void AnimationProgressed(const gfx::Animation* animacion) override;
  void AnimationEnded(const gfx::Animation* animacion) override;

 private:
  gfx::SlideAnimation luz_{this};
  std::optional<gfx::Rect> hueco_;
};

}  // namespace rumba

#endif  // RUMBA_CARPETAS_ZONA_FAVORITOS_H_
