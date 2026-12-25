// La ventanita que sale tras actualizar, abajo a la derecha, con lo principal
// de la versión. Ver docs/novedades.md.

#ifndef RUMBA_NOVEDADES_VENTANA_H_
#define RUMBA_NOVEDADES_VENTANA_H_

class BrowserView;

namespace rumba::novedades {

// Al abrirse una ventana: si hay novedades sin ver, las enseña en cuanto esté
// a la vista, una sola vez, y deja la página en una pestaña detrás.
void Vigilar(BrowserView* vista);

}  // namespace rumba::novedades

#endif  // RUMBA_NOVEDADES_VENTANA_H_
