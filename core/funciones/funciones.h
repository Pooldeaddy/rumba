// Funciones (base::Feature) de Chromium que Rumba activa o desactiva por
// defecto, añadiéndolas a --enable-features y --disable-features al arrancar.
//
// Se llama desde ChromeMainDelegate::BasicStartupComplete (parche 0005), antes
// de que Chromium lea esas opciones. Si el usuario pasa una de estas funciones
// en la línea de órdenes, manda lo que haya pedido.

#ifndef RUMBA_FUNCIONES_FUNCIONES_H_
#define RUMBA_FUNCIONES_FUNCIONES_H_

namespace base {
class CommandLine;
}

namespace rumba {

void AjustarFunciones(base::CommandLine& linea_de_ordenes);

}  // namespace rumba

#endif  // RUMBA_FUNCIONES_FUNCIONES_H_
