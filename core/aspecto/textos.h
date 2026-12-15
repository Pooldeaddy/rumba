#ifndef RUMBA_ASPECTO_TEXTOS_H_
#define RUMBA_ASPECTO_TEXTOS_H_

#include <string>
#include <string_view>
#include <utility>
#include <vector>

namespace rumba {

// Textos de Aspecto y de las excepciones de los escudos en Configuración:
// clave para la página y texto en el idioma de Rumba (español o inglés).
std::vector<std::pair<std::string, std::u16string>> TextosAjustes(
    std::string_view idioma);

}  // namespace rumba

#endif  // RUMBA_ASPECTO_TEXTOS_H_
