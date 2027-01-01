// Una web fijada no se va de su página: lo que la cambiaría se abre en una
// pestaña del día. Aquí se decide qué se queda y qué sale, sin nada de la
// interfaz. Ver docs/carpetas.md.

#ifndef RUMBA_CARPETAS_QUEDARSE_H_
#define RUMBA_CARPETAS_QUEDARSE_H_

#include "url/gurl.h"

namespace rumba::carpetas {

struct Viaje {
  // A dónde va, la página de la web fijada y la que se está viendo (vacía si
  // aún no ha cargado ninguna).
  GURL destino;
  GURL casa;
  GURL ahora;
  // Recargar, o volver a cargarla tras apagarla o al abrir Rumba.
  bool recarga = false;
  // Atrás o adelante.
  bool historial = false;
  // Un formulario que se envía (POST): entrar en una cuenta, por ejemplo.
  bool envio = false;
  // Lo hace la web sola, sin que nadie pulse nada.
  bool sola = false;
};

bool SeQueda(const Viaje& viaje);

// ¿Es `url`, escrita o elegida en una barra, la página de la web fijada? No
// cuentan el «www.», http o https, la barra del final ni el ancla.
bool EsSuPagina(const GURL& url, const GURL& casa);

}  // namespace rumba::carpetas

#endif  // RUMBA_CARPETAS_QUEDARSE_H_
