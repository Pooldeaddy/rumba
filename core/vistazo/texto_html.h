// Lo legible de una página HTML sin abrirla: título, descripción y texto, a
// lo bruto (sin DOM). Sin dependencias del navegador, para probarlo aparte.

#ifndef RUMBA_VISTAZO_TEXTO_HTML_H_
#define RUMBA_VISTAZO_TEXTO_HTML_H_

#include <string>

namespace rumba::vistazo {

struct Legible {
  std::string titulo;
  std::string descripcion;
  std::string texto;
};

Legible LeerHtml(const std::string& html, size_t maximo);

}  // namespace rumba::vistazo

#endif  // RUMBA_VISTAZO_TEXTO_HTML_H_
