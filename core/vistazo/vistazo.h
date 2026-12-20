// Un vistazo a un enlace sin abrirlo: con el ratón encima de un enlace, al
// pulsar Mayúsculas sale una tarjeta con el título de la página y un resumen
// hecho por la IA de este equipo. Ver docs/vistazo.md.

#ifndef RUMBA_VISTAZO_VISTAZO_H_
#define RUMBA_VISTAZO_VISTAZO_H_

class BrowserWindowInterface;

namespace rumba::vistazo {

// Desde BrowserView::PreHandleKeyboardEvent, al pulsar Mayúsculas sola.
void AlPulsarMayusculas(BrowserWindowInterface* ventana);
// Cualquier otra tecla cierra la tarjeta.
void Cerrar();

}  // namespace rumba::vistazo

#endif  // RUMBA_VISTAZO_VISTAZO_H_
