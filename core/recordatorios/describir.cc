#include "rumba/recordatorios/recordatorios.h"

#include <algorithm>
#include <memory>

#include "base/i18n/time_formatting.h"
#include "base/i18n/unicodestring.h"
#include "third_party/icu/source/common/unicode/locid.h"
#include "third_party/icu/source/i18n/unicode/dtptngen.h"
#include "third_party/icu/source/i18n/unicode/smpdtfmt.h"
#include "base/strings/strcat.h"
#include "base/strings/string_number_conversions.h"
#include "rumba/idioma/idioma.h"
#include "rumba/recordatorios/interpretar.h"

namespace rumba::recordatorios {
namespace {

// La fecha con un esqueleto de ICU («EEEE»: el día de la semana; «MMMMd»: día
// y mes), en el idioma de la interfaz.
std::u16string ConPatron(base::Time t, const char* esqueleto) {
  UErrorCode estado = U_ZERO_ERROR;
  std::unique_ptr<icu::DateTimePatternGenerator> generador(
      icu::DateTimePatternGenerator::createInstance(icu::Locale::getDefault(),
                                                    estado));
  if (U_FAILURE(estado)) {
    return base::TimeFormatShortDate(t);
  }
  const icu::UnicodeString patron =
      generador->getBestPattern(icu::UnicodeString(esqueleto), estado);
  icu::SimpleDateFormat formato(patron, estado);
  if (U_FAILURE(estado)) {
    return base::TimeFormatShortDate(t);
  }
  icu::UnicodeString texto;
  formato.format(t.InMillisecondsFSinceUnixEpoch(), texto);
  return base::i18n::UnicodeStringToString16(texto);
}

}  // namespace

std::u16string Describir(base::Time cuando, base::Time ahora) {
  const std::u16string hora = base::TimeFormatTimeOfDay(cuando);
  const base::TimeDelta falta = cuando - ahora;
  if (falta.is_positive() && falta < base::Minutes(60)) {
    return base::StrCat({idioma::Texto(u"dentro de ", u"in "),
                         base::NumberToString16(std::max<int64_t>(
                             1, falta.InMinutes())),
                         idioma::Texto(u" min", u" min"), u" (", hora, u")"});
  }
  std::optional<base::Time> hoy = Dia(ahora, 0, 0, 0);
  const int dias =
      hoy ? static_cast<int>((cuando - *hoy).InDaysFloored()) : 99;
  std::u16string dia;
  if (dias == 0) {
    dia = idioma::Texto(u"hoy", u"today");
  } else if (dias == 1) {
    dia = idioma::Texto(u"mañana", u"tomorrow");
  } else if (dias > 1 && dias < 7) {
    dia = base::StrCat({idioma::Texto(u"el ", u""),
                        ConPatron(cuando, "EEEE")});
  } else {
    dia = base::StrCat({idioma::Texto(u"el ", u""),
                        ConPatron(cuando, "MMMMd")});
  }
  return base::StrCat({dia, idioma::Texto(u" a las ", u" at "), hora});
}

}  // namespace rumba::recordatorios
