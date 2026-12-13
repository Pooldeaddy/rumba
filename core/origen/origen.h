// Frase de origen de Rumba: dónde y cómo está hecho.

#ifndef RUMBA_ORIGEN_ORIGEN_H_
#define RUMBA_ORIGEN_ORIGEN_H_

#include <string>
#include <string_view>

namespace rumba {

// «Hecho en Málaga, Andalucía, con amor para el mundo» en el idioma de la
// aplicación `idioma` («es», «es-419», «en-US»...): español o, si no, inglés.
std::u16string TextoOrigen(std::string_view idioma);

}  // namespace rumba

#endif  // RUMBA_ORIGEN_ORIGEN_H_
