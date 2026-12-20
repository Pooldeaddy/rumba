// La tabla de traducciones (generada por scripts/traducciones.py a partir de
// traducciones.json; no se edita a mano).

#ifndef RUMBA_IDIOMA_TRADUCCIONES_H_
#define RUMBA_IDIOMA_TRADUCCIONES_H_

namespace rumba::idioma {

struct Traduccion {
  const char16_t* es;
  const char16_t* pt;
  const char16_t* fr;
};

// Por el texto en español; nullptr si no está.
const Traduccion* BuscarTraduccion(const char16_t* es);

}  // namespace rumba::idioma

#endif  // RUMBA_IDIOMA_TRADUCCIONES_H_
