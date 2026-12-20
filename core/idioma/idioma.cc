#include "rumba/idioma/idioma.h"

#include <string_view>

#include "base/strings/string_util.h"
#include "base/strings/utf_string_conversions.h"
#include "chrome/browser/browser_process.h"
#include "rumba/idioma/traducciones.h"

namespace rumba::idioma {

Idioma Actual() {
  const std::string& idioma = g_browser_process->GetApplicationLocale();
  if (base::StartsWith(idioma, "es")) {
    return Idioma::kEspanol;
  }
  if (base::StartsWith(idioma, "pt")) {
    return Idioma::kPortugues;
  }
  if (base::StartsWith(idioma, "fr")) {
    return Idioma::kFrances;
  }
  return Idioma::kIngles;
}

bool EnEspanol() {
  return Actual() == Idioma::kEspanol;
}

const char* Codigo() {
  switch (Actual()) {
    case Idioma::kEspanol:
      return "es";
    case Idioma::kPortugues:
      return "pt";
    case Idioma::kFrances:
      return "fr";
    case Idioma::kIngles:
      return "en";
  }
}

const char16_t* Texto(const char16_t* es, const char16_t* en) {
  const Idioma idioma = Actual();
  if (idioma == Idioma::kEspanol) {
    return es;
  }
  if (idioma == Idioma::kIngles) {
    return en;
  }
  if (const Traduccion* t = BuscarTraduccion(es)) {
    return idioma == Idioma::kPortugues ? t->pt : t->fr;
  }
  return en;
}

std::string Texto8(const char* es, const char* en) {
  const Idioma idioma = Actual();
  if (idioma == Idioma::kEspanol) {
    return es;
  }
  if (idioma != Idioma::kIngles) {
    const std::u16string clave = base::UTF8ToUTF16(es);
    if (const Traduccion* t = BuscarTraduccion(clave.c_str())) {
      return base::UTF16ToUTF8(idioma == Idioma::kPortugues ? t->pt : t->fr);
    }
  }
  return en;
}

}  // namespace rumba::idioma
