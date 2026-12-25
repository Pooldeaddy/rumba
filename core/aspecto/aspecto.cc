#include "rumba/aspecto/aspecto.h"

#include <algorithm>
#include <string_view>

#include "base/strings/string_number_conversions.h"
#include "base/strings/stringprintf.h"
#include "components/prefs/pref_registry_simple.h"
#include "components/prefs/pref_service.h"
#include "ui/gfx/color_utils.h"
#include "ui/native_theme/native_theme.h"
#include "ui/views/view.h"
#include "ui/views/widget/widget.h"

namespace rumba {

namespace {

constexpr std::string_view kPaletaRumba = "rumba";
constexpr std::string_view kPaletaSistema = "sistema";
constexpr std::string_view kPaletaPersonal = "personal";
constexpr char kColorPorDefecto[] = "#6E56F7";

struct PaletaConNombre {
  std::string_view clave;
  Paleta paleta;
};

constexpr SkColor Rgb(uint32_t rgb) {
  return SkColorSetRGB((rgb >> 16) & 0xFF, (rgb >> 8) & 0xFF, rgb & 0xFF);
}

// Las mismas, con sus nombres, en rumba_aspecto.ts (página de Configuración).
constexpr PaletaConNombre kPaletas[] = {
    {kPaletaRumba, {Rgb(0x6E56F7), Rgb(0xFF6B57), Rgb(0x6E56F7)}},
    {"oceano", {Rgb(0x0F6CBD), Rgb(0x00B7C3), Rgb(0x0F6CBD)}},
    {"bosque", {Rgb(0x2E8B57), Rgb(0x9BC53D), Rgb(0x1F7A5A)}},
    {"atardecer", {Rgb(0xE8590C), Rgb(0xFFB347), Rgb(0xE8456B)}},
    {"lavanda", {Rgb(0x8764B8), Rgb(0xC8A2FF), Rgb(0x7A8CFF)}},
    {"cereza", {Rgb(0xC2185B), Rgb(0xFF7BA5), Rgb(0xB3123E)}},
    {"arena", {Rgb(0x9A6B3F), Rgb(0xE9C9A0), Rgb(0xC08A5A)}},
    {"grafito", {Rgb(0x5C6670), Rgb(0x8A949E), Rgb(0x4A5560)}},
};

// Una paleta a partir de un solo color: el degradado va de ese color al mismo
// girado 35° en el círculo cromático.
Paleta DesdeColor(SkColor color) {
  color = SkColorSetA(color, SK_AlphaOPAQUE);
  color_utils::HSL hsl;
  color_utils::SkColorToHSL(color, &hsl);
  hsl.h += 35.0 / 360.0;
  if (hsl.h >= 1.0) {
    hsl.h -= 1.0;
  }
  return {color, color, color_utils::HSLToSkColor(hsl, SK_AlphaOPAQUE)};
}

std::optional<SkColor> LeerColor(std::string_view texto) {
  uint32_t rgb = 0;
  if (texto.size() != 7 || texto[0] != '#' ||
      !base::HexStringToUInt(texto.substr(1), &rgb)) {
    return std::nullopt;
  }
  return Rgb(rgb);
}

SkColor ColorDelSistema() {
  return ui::NativeTheme::GetInstanceForNativeUi()->user_color().value_or(
      Rgb(0x0078D4));
}

Paleta LeerPaleta(const PrefService* prefs) {
  const std::string& clave = prefs->GetString(kPrefPaleta);
  if (clave == kPaletaSistema) {
    return DesdeColor(ColorDelSistema());
  }
  if (clave == kPaletaPersonal) {
    return DesdeColor(LeerColor(prefs->GetString(kPrefColor))
                          .value_or(*LeerColor(kColorPorDefecto)));
  }
  for (const PaletaConNombre& p : kPaletas) {
    if (p.clave == clave) {
      return p.paleta;
    }
  }
  return kPaletas[0].paleta;
}

}  // namespace

void RegistrarPreferenciasAspecto(PrefRegistrySimple* registry) {
  registry->RegisterStringPref(kPrefPaleta, std::string(kPaletaRumba));
  registry->RegisterStringPref(kPrefColor, kColorPorDefecto);
  registry->RegisterIntegerPref(kPrefIntensidad, 50);
  registry->RegisterBooleanPref(kPrefDegradado, true);
  registry->RegisterBooleanPref(kPrefColorEspacios, true);
  registry->RegisterBooleanPref(kPrefDireccionEnLaWeb, true);
  registry->RegisterBooleanPref(kPrefDireccionEnLateral, false);
  registry->RegisterBooleanPref(kPrefSombraIconos, false);
  registry->RegisterBooleanPref(kPrefIconosBajoSemaforo, true);
  registry->RegisterBooleanPref(kPrefBotonGrupos, true);
  registry->RegisterBooleanPref(kPrefBotonBuscar, true);
  registry->RegisterBooleanPref(kPrefBotonExtensiones, true);
  registry->RegisterBooleanPref(kPrefBotonLateral, true);
  registry->RegisterBooleanPref(kPrefBotonRecargar, true);
  registry->RegisterBooleanPref(kPrefBotonOscuro, true);
  registry->RegisterBooleanPref(kPrefBotonEscudos, true);
}

std::string PaletaCss(const PrefService* prefs) {
  const auto css = [](SkColor color) {
    return base::StringPrintf("#%06X", color & 0xFFFFFF);
  };
  const Paleta paleta = LeerAspecto(prefs).paleta;
  // El segundo es el color del degradado que no es el acento.
  const SkColor segundo =
      paleta.inicio == paleta.acento ? paleta.fin : paleta.inicio;
  // Blanco mientras se lea, como en el resto de Rumba.
  const SkColor sobre =
      color_utils::GetContrastRatio(paleta.acento, SK_ColorWHITE) >= 3.0f
          ? SK_ColorWHITE
          : SkColorSetRGB(0x1E, 0x1B, 0x24);
  return base::StringPrintf(
      "html{--pal-acento:%s;--pal-segundo:%s;--pal-sobre:%s}",
      css(paleta.acento), css(segundo), css(sobre));
}

std::vector<std::string> PreferenciasAspecto() {
  return {kPrefPaleta, kPrefColor, kPrefIntensidad, kPrefDegradado,
          kPrefColorEspacios};
}

Aspecto LeerAspecto(const PrefService* prefs) {
  Aspecto aspecto;
  aspecto.paleta = LeerPaleta(prefs);
  aspecto.intensidad = std::clamp(prefs->GetInteger(kPrefIntensidad), 0, 100);
  aspecto.degradado = prefs->GetBoolean(kPrefDegradado);
  aspecto.color_espacios = prefs->GetBoolean(kPrefColorEspacios);
  return aspecto;
}

void UsarColorPersonal(PrefService* prefs, SkColor color) {
  prefs->SetString(
      kPrefColor, base::StringPrintf("#%02X%02X%02X", SkColorGetR(color),
                                     SkColorGetG(color), SkColorGetB(color)));
  prefs->SetString(kPrefPaleta, std::string(kPaletaPersonal));
}

void UsarPaletaDelSistema(PrefService* prefs) {
  prefs->SetString(kPrefPaleta, std::string(kPaletaSistema));
}

void AplicarPaleta(const PrefService* prefs, ui::ColorProviderKey& key) {
  const Aspecto aspecto = LeerAspecto(prefs);
  key.user_color = aspecto.paleta.acento;
  key.user_color_source = ui::ColorProviderKey::UserColorSource::kAccent;
  // Con poca intensidad, controles casi grises; con mucha, vivos.
  key.scheme_variant =
      aspecto.intensidad < 20
          ? ui::ColorProviderKey::SchemeVariant::kNeutral
          : (aspecto.intensidad > 75
                 ? ui::ColorProviderKey::SchemeVariant::kVibrant
                 : ui::ColorProviderKey::SchemeVariant::kTonalSpot);
}

bool MaterialActivo(const views::View* vista) {
  const views::Widget* const ventana = vista->GetWidget();
  return ventana && ventana->ShouldWindowContentsBeTransparent();
}

}  // namespace rumba
