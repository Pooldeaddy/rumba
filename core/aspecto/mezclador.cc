#include "rumba/aspecto/mezclador.h"

#include "build/build_config.h"
#include "chrome/browser/ui/color/chrome_color_id.h"
#include "rumba/barra_lateral/barra_lateral.h"
#include "third_party/skia/include/core/SkColor.h"
#include "ui/color/color_id.h"
#include "ui/color/color_mixer.h"
#include "ui/color/color_provider.h"
#include "ui/color/color_recipe.h"

namespace rumba {
namespace {

// Neutros del sistema. Los rellenos llevan transparencia a propósito: van
// encima del material de la ventana y del color de la paleta.
struct Neutros {
  SkColor fondo;            // Ventana sin material.
  SkColor fondo_inactivo;
  SkColor capa;             // Menús de la barra, paneles.
  SkColor texto;
  SkColor texto_secundario;
  SkColor texto_apagado;
  SkColor relleno;          // Barra de direcciones.
  SkColor relleno_encima;   // La misma con el ratón encima.
  SkColor borde;
  SkColor borde_favorito;   // Se tiene que ver también sin color de ventana.
  SkColor pestana;          // Pestaña activa.
  SkColor elegida;          // Pestañas seleccionadas a la vez.
  SkColor encima;           // Pestañas y botones con el ratón encima.
  SkColor pulsado;
};

#if BUILDFLAG(IS_MAC)
// Colores del sistema de macOS (windowBackground, label, secondaryLabel,
// quaternaryFill…).
constexpr Neutros kClaro = {
    .fondo = SkColorSetRGB(0xEC, 0xEC, 0xEC),
    .fondo_inactivo = SkColorSetRGB(0xF2, 0xF2, 0xF2),
    .capa = SkColorSetRGB(0xF6, 0xF6, 0xF6),
    .texto = SkColorSetRGB(0x1D, 0x1D, 0x1F),
    .texto_secundario = SkColorSetRGB(0x5A, 0x5A, 0x5F),
    .texto_apagado = SkColorSetRGB(0xA0, 0xA0, 0xA5),
    .relleno = SkColorSetARGB(0x14, 0x00, 0x00, 0x00),
    .relleno_encima = SkColorSetARGB(0x1C, 0x00, 0x00, 0x00),
    .borde = SkColorSetARGB(0x1A, 0x00, 0x00, 0x00),
    .borde_favorito = SkColorSetARGB(0x26, 0x00, 0x00, 0x00),
    .pestana = SkColorSetARGB(0xC8, 0xFF, 0xFF, 0xFF),
    .elegida = SkColorSetARGB(0x78, 0xFF, 0xFF, 0xFF),
    .encima = SkColorSetARGB(0x12, 0x00, 0x00, 0x00),
    .pulsado = SkColorSetARGB(0x1E, 0x00, 0x00, 0x00),
};
constexpr Neutros kOscuro = {
    .fondo = SkColorSetRGB(0x28, 0x28, 0x2A),
    .fondo_inactivo = SkColorSetRGB(0x2E, 0x2E, 0x30),
    .capa = SkColorSetRGB(0x32, 0x32, 0x34),
    .texto = SkColorSetRGB(0xF5, 0xF5, 0xF7),
    .texto_secundario = SkColorSetRGB(0xC2, 0xC2, 0xC7),
    .texto_apagado = SkColorSetRGB(0x7C, 0x7C, 0x80),
    .relleno = SkColorSetARGB(0x1A, 0xFF, 0xFF, 0xFF),
    .relleno_encima = SkColorSetARGB(0x24, 0xFF, 0xFF, 0xFF),
    .borde = SkColorSetARGB(0x1F, 0xFF, 0xFF, 0xFF),
    .borde_favorito = SkColorSetARGB(0x2E, 0xFF, 0xFF, 0xFF),
    .pestana = SkColorSetARGB(0x2E, 0xFF, 0xFF, 0xFF),
    .elegida = SkColorSetARGB(0x1C, 0xFF, 0xFF, 0xFF),
    .encima = SkColorSetARGB(0x16, 0xFF, 0xFF, 0xFF),
    .pulsado = SkColorSetARGB(0x22, 0xFF, 0xFF, 0xFF),
};
#else
// WinUI 3: SolidBackgroundFillColorBase, TextFillColorPrimary/Secondary,
// ControlFillColorDefault/Secondary, CardStrokeColorDefault y
// SubtleFillColorSecondary/Tertiary.
constexpr Neutros kClaro = {
    .fondo = SkColorSetRGB(0xF3, 0xF3, 0xF3),
    .fondo_inactivo = SkColorSetRGB(0xF3, 0xF3, 0xF3),
    .capa = SkColorSetRGB(0xF9, 0xF9, 0xF9),
    .texto = SkColorSetRGB(0x1B, 0x1B, 0x1B),
    .texto_secundario = SkColorSetRGB(0x4F, 0x4F, 0x4F),
    .texto_apagado = SkColorSetRGB(0x9B, 0x9B, 0x9B),
    .relleno = SkColorSetARGB(0xB3, 0xFF, 0xFF, 0xFF),
    .relleno_encima = SkColorSetARGB(0xD0, 0xFF, 0xFF, 0xFF),
    .borde = SkColorSetARGB(0x14, 0x00, 0x00, 0x00),
    .borde_favorito = SkColorSetARGB(0x26, 0x00, 0x00, 0x00),
    .pestana = SkColorSetARGB(0xB3, 0xFF, 0xFF, 0xFF),
    .elegida = SkColorSetARGB(0x70, 0xFF, 0xFF, 0xFF),
    .encima = SkColorSetARGB(0x0E, 0x00, 0x00, 0x00),
    .pulsado = SkColorSetARGB(0x16, 0x00, 0x00, 0x00),
};
constexpr Neutros kOscuro = {
    .fondo = SkColorSetRGB(0x20, 0x20, 0x20),
    .fondo_inactivo = SkColorSetRGB(0x20, 0x20, 0x20),
    .capa = SkColorSetRGB(0x2C, 0x2C, 0x2C),
    .texto = SkColorSetRGB(0xFF, 0xFF, 0xFF),
    .texto_secundario = SkColorSetRGB(0xCC, 0xCC, 0xCC),
    .texto_apagado = SkColorSetRGB(0x78, 0x78, 0x78),
    .relleno = SkColorSetARGB(0x14, 0xFF, 0xFF, 0xFF),
    .relleno_encima = SkColorSetARGB(0x1E, 0xFF, 0xFF, 0xFF),
    .borde = SkColorSetARGB(0x18, 0xFF, 0xFF, 0xFF),
    .borde_favorito = SkColorSetARGB(0x2E, 0xFF, 0xFF, 0xFF),
    .pestana = SkColorSetARGB(0x1E, 0xFF, 0xFF, 0xFF),
    .elegida = SkColorSetARGB(0x14, 0xFF, 0xFF, 0xFF),
    .encima = SkColorSetARGB(0x12, 0xFF, 0xFF, 0xFF),
    .pulsado = SkColorSetARGB(0x0C, 0xFF, 0xFF, 0xFF),
};
#endif

}  // namespace

void AnadirMezclador(ui::ColorProvider* proveedor,
                     const ui::ColorProviderKey& key) {
  // Se respetan el contraste alto, los temas instalados, las ventanas de
  // aplicación y el aspecto propio del modo incógnito.
  if (!BarraLateralActiva() || key.custom_theme || key.app_controller ||
      key.contrast_mode == ui::ColorProviderKey::ContrastMode::kHigh ||
      key.forced_colors != ui::ColorProviderKey::ForcedColors::kNone ||
      key.user_color_source != ui::ColorProviderKey::UserColorSource::kAccent) {
    return;
  }
  const Neutros& n =
      key.color_mode == ui::ColorProviderKey::ColorMode::kDark ? kOscuro
                                                               : kClaro;
  ui::ColorMixer& m = proveedor->AddMixer();

  m[ui::kColorFrameActive] = {n.fondo};
  m[ui::kColorFrameInactive] = {n.fondo_inactivo};
  m[kColorToolbar] = {n.capa};

#if BUILDFLAG(IS_WIN)
  // Menús: la marca del ratón deja ver el cristal.
  m[ui::kColorMenuItemBackgroundSelected] = {n.encima};
#endif

  // Pestañas.
  m[kColorTabBackgroundActiveFrameActive] = {n.pestana};
  m[kColorTabBackgroundActiveFrameInactive] = {n.pestana};
  m[kColorTabBackgroundInactiveFrameActive] = {SkColorSetA(n.encima, 0)};
  m[kColorTabBackgroundInactiveFrameInactive] = {SkColorSetA(n.encima, 0)};
  m[kColorTabBackgroundInactiveHoverFrameActive] = {n.encima};
  m[kColorTabBackgroundInactiveHoverFrameInactive] = {n.encima};
  m[kColorTabBackgroundSelectedFrameActive] = {n.elegida};
  m[kColorTabBackgroundSelectedFrameInactive] = {n.elegida};
  m[kColorTabBackgroundSelectedHoverFrameActive] = {n.pestana};
  m[kColorTabBackgroundSelectedHoverFrameInactive] = {n.pestana};
  m[kColorTabForegroundActiveFrameActive] = {n.texto};
  m[kColorTabForegroundActiveFrameInactive] = {n.texto_secundario};
  m[kColorTabForegroundInactiveFrameActive] = {n.texto};
  m[kColorTabForegroundInactiveFrameInactive] = {n.texto_secundario};
  m[kColorTabForegroundInactiveHoverFrameActive] = {n.texto};
  m[kColorTabForegroundInactiveHoverFrameInactive] = {n.texto_secundario};

  // Botones de la barra superior.
  m[kColorToolbarText] = {n.texto};
  m[kColorToolbarButtonIcon] = {n.texto};
  m[kColorToolbarButtonIconHovered] = {n.texto};
  m[kColorToolbarButtonIconPressed] = {n.texto_secundario};
  m[kColorToolbarButtonIconInactive] = {n.texto_apagado};
  m[kColorToolbarButtonIconDisabled] = {n.texto_apagado};
  m[kColorToolbarInkDropHover] = {n.encima};
  m[kColorToolbarInkDropRipple] = {n.pulsado};

  // Botones del lateral.
  m[kColorNewTabButtonCRBackgroundFrameActive] = {n.relleno};
  m[kColorNewTabButtonCRBackgroundFrameInactive] = {n.relleno};
  m[kColorNewTabButtonCRForegroundFrameActive] = {n.texto};
  m[kColorNewTabButtonCRForegroundFrameInactive] = {n.texto_secundario};
  m[kColorTabSearchButtonCRForegroundFrameActive] = {n.texto};
  m[kColorTabSearchButtonCRForegroundFrameInactive] = {n.texto_secundario};
  m[kColorTabStripControlButtonInkDrop] = {n.encima};
  m[kColorTabStripControlButtonInkDropFrameInactive] = {n.encima};
  m[kColorTabStripControlButtonInkDropRipple] = {n.pulsado};
  m[kColorTabStripControlButtonInkDropRippleFrameInactive] = {n.pulsado};
  m[kColorTabDividerFrameActive] = {n.borde};
  m[kColorTabDividerFrameInactive] = {n.borde};
  m[kColorVerticalTabPinnedOutline] = {n.borde_favorito};

  // Barra de direcciones.
  m[kColorOmniboxIconBackground] = {n.encima};
  m[kColorLocationBarBackground] = {n.relleno};
  m[kColorLocationBarBackgroundHovered] = {n.relleno_encima};
  m[kColorLocationBarBorder] = {n.borde};
}

}  // namespace rumba
