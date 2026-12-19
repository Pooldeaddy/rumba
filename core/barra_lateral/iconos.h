#ifndef RUMBA_BARRA_LATERAL_ICONOS_H_
#define RUMBA_BARRA_LATERAL_ICONOS_H_

#include "third_party/skia/include/core/SkColor.h"
#include "ui/gfx/vector_icon_types.h"

// Iconos propios de Rumba que Chromium no trae, en el formato de sus iconos
// vectoriales (lienzo de 20 × 20).
namespace rumba {

// Luna: modo oscuro para webs.
extern const gfx::VectorIcon kIconoLuna;
// Escudo: bloqueo de anuncios y rastreadores. Relleno, de color y con una
// marca blanca cuando protege la web actual; en contorno y tachado cuando se
// ha quitado en ella; solo en contorno donde no actúa.
extern const gfx::VectorIcon kIconoEscudo;
extern const gfx::VectorIcon kIconoEscudoApagado;
extern const gfx::VectorIcon kIconoEscudoContorno;
// Chispa: el asistente.
extern const gfx::VectorIcon kIconoChispa;

// La ola de Rumba en un solo color: botón del menú principal.
extern const gfx::VectorIcon kIconoRumba;
// Para el menú: un espacio, navegador predeterminado e importar.
extern const gfx::VectorIcon kIconoPunto;
extern const gfx::VectorIcon kIconoCorazon;
extern const gfx::VectorIcon kIconoImportar;

// Color del escudo activo: el coral de Rumba.
inline constexpr SkColor kColorEscudoActivo = SkColorSetRGB(0xFF, 0x6B, 0x57);

}  // namespace rumba

#endif  // RUMBA_BARRA_LATERAL_ICONOS_H_
