#include "rumba/barra_lateral/no_leidos.h"

#include <algorithm>

#include "base/strings/string_number_conversions.h"
#include "cc/paint/paint_flags.h"
#include "third_party/skia/include/core/SkColor.h"
#include "ui/gfx/canvas.h"
#include "ui/gfx/font_list.h"
#include "ui/gfx/geometry/rect.h"
#include "ui/gfx/geometry/rect_f.h"
#include "ui/gfx/text_utils.h"

namespace rumba {
namespace {

constexpr SkColor kCoral = SkColorSetRGB(0xE8, 0x4B, 0x36);
constexpr int kAlto = 14;
constexpr int kPunto = 8;

}  // namespace

std::u16string NoLeidos(std::u16string_view titulo) {
  // Slack y otros: «* Nombre» o «• Nombre» cuando hay algo nuevo sin número.
  if (titulo.starts_with(u"* ") || titulo.starts_with(u"• ") ||
      titulo.starts_with(u"! ")) {
    return u"•";
  }
  // El primer «(N)» o «(N+)» con hasta tres cifras. Cuatro serían un año.
  for (size_t abre = titulo.find(u'('); abre != std::u16string_view::npos;
       abre = titulo.find(u'(', abre + 1)) {
    size_t fin = abre + 1;
    while (fin < titulo.size() && fin - abre <= 3 && titulo[fin] >= u'0' &&
           titulo[fin] <= u'9') {
      ++fin;
    }
    const size_t cifras = fin - abre - 1;
    if (cifras == 0 || cifras > 3) {
      continue;
    }
    bool mas = false;
    if (fin < titulo.size() && titulo[fin] == u'+') {
      mas = true;
      ++fin;
    }
    if (fin >= titulo.size() || titulo[fin] != u')') {
      continue;
    }
    int numero = 0;
    if (!base::StringToInt(titulo.substr(abre + 1, cifras), &numero) ||
        numero <= 0) {
      return std::u16string();
    }
    if (numero > 99 || mas) {
      return numero > 99 ? u"99+" : base::NumberToString16(numero) + u"+";
    }
    return base::NumberToString16(numero);
  }
  return std::u16string();
}

void PintarNoLeidos(gfx::Canvas* lienzo,
                    const gfx::Rect& icono,
                    const std::u16string& aviso) {
  if (aviso.empty()) {
    return;
  }
  cc::PaintFlags pincel;
  pincel.setAntiAlias(true);
  if (aviso == u"•") {
    const gfx::RectF punto(icono.right() - kPunto / 2 - 1, icono.y() - 2,
                           kPunto, kPunto);
    // Un borde claro para que se separe del icono.
    pincel.setColor(SK_ColorWHITE);
    lienzo->DrawCircle(punto.CenterPoint(), kPunto / 2 + 1.5f, pincel);
    pincel.setColor(kCoral);
    lienzo->DrawCircle(punto.CenterPoint(), kPunto / 2, pincel);
    return;
  }
  const gfx::FontList letra =
      gfx::FontList().DeriveWithSizeDelta(-3).DeriveWithWeight(
          gfx::Font::Weight::BOLD);
  const int ancho =
      std::max(kAlto, gfx::GetStringWidth(aviso, letra) + 8);
  const gfx::Rect caja(icono.right() - ancho / 2 - 1, icono.y() - kAlto / 2 + 1,
                       ancho, kAlto);
  pincel.setColor(SK_ColorWHITE);
  lienzo->DrawRoundRect(gfx::RectF(caja), kAlto / 2.f + 1.5f, pincel);
  gfx::RectF dentro(caja);
  dentro.Inset(1.f);
  pincel.setColor(kCoral);
  lienzo->DrawRoundRect(dentro, (kAlto - 2) / 2.f, pincel);
  lienzo->DrawStringRectWithFlags(aviso, letra, SK_ColorWHITE, caja,
                                  gfx::Canvas::TEXT_ALIGN_CENTER);
}

}  // namespace rumba
