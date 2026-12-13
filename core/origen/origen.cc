#include "rumba/origen/origen.h"

#include <string>

#include "base/strings/string_util.h"

namespace rumba {

std::u16string TextoOrigen(std::string_view idioma) {
  if (base::StartsWith(idioma, "es")) {
    return u"Hecho en Málaga, Andalucía, con amor para el mundo";
  }
  return u"Made in Málaga, Andalusia, with love for the world";
}

}  // namespace rumba
