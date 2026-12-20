// Nombres de archivo: cuándo un nombre de descarga no dice nada («document.pdf»,
// «download (3)», «IMG_20261220_1234.jpg», «8f3a2c1e…») y cómo dejar limpio el
// que propone la IA. Sin dependencias del navegador, para probarlo aparte.

#ifndef RUMBA_DESCARGAS_NOMBRES_H_
#define RUMBA_DESCARGAS_NOMBRES_H_

#include <string>

namespace rumba::descargas {

// `nombre` sin la extensión.
bool NombreGenerico(const std::u16string& nombre);

// Quita lo que Windows no admite, espacios de más y una extensión pegada;
// hasta 80 letras. Vacío si no queda nada útil.
std::u16string NombreLimpio(const std::u16string& propuesto);

}  // namespace rumba::descargas

#endif  // RUMBA_DESCARGAS_NOMBRES_H_
