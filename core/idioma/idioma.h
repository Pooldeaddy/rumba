// Los textos propios de Rumba en el idioma de la interfaz. Se escriben en
// español y en inglés donde se usan; el portugués y el francés salen de la
// tabla de traducciones.json (por el texto en español). Cualquier otro idioma
// va en inglés. Ver docs/idiomas.md.

#ifndef RUMBA_IDIOMA_IDIOMA_H_
#define RUMBA_IDIOMA_IDIOMA_H_

#include <string>

namespace rumba::idioma {

enum class Idioma { kEspanol, kIngles, kPortugues, kFrances };

// El de la interfaz del navegador.
Idioma Actual();
bool EnEspanol();
// "es", "en", "pt" o "fr", para el lang de las páginas.
const char* Codigo();

// El texto en el idioma de la interfaz. Si falta la traducción, en inglés.
// Devuelve uno de los dos que se le pasan o uno de la tabla, que vive siempre.
const char16_t* Texto(const char16_t* es, const char16_t* en);
std::string Texto8(const char* es, const char* en);

}  // namespace rumba::idioma

#endif  // RUMBA_IDIOMA_IDIOMA_H_
