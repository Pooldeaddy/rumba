// Abrir la página de novedades, chrome://rumba-novedades.

#ifndef RUMBA_NOVEDADES_ABRIR_H_
#define RUMBA_NOVEDADES_ABRIR_H_

#include <string_view>

class BrowserWindowInterface;

namespace rumba::novedades {

inline constexpr char kHost[] = "rumba-novedades";

// Va a su pestaña si ya está abierta; si no, abre una. Con `detras`, la deja
// en segundo plano. `desde`: la última versión que se había visto; las
// posteriores salen desplegadas.
void Abrir(BrowserWindowInterface* ventana,
           bool detras = false,
           std::string_view desde = {});

}  // namespace rumba::novedades

#endif  // RUMBA_NOVEDADES_ABRIR_H_
