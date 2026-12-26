#ifndef RUMBA_BIENVENIDA_LOGOS_H_
#define RUMBA_BIENVENIDA_LOGOS_H_

#include <string>

class TemplateURL;

namespace rumba {

// Nombre del logotipo de `buscador` en recursos/logos (sin «.png»), o vacío si
// no es de los que trae Chromium.
std::string LogoDe(const TemplateURL& buscador);

// El mismo logotipo como dirección «data:», para las páginas de Chromium
// (elección de buscador y Configuración). Va dentro del navegador: no se pide
// a ninguna web. Vacía si no hay.
std::string DireccionLogoDe(const TemplateURL& buscador);

}  // namespace rumba

#endif  // RUMBA_BIENVENIDA_LOGOS_H_
