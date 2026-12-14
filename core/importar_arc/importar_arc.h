// Importa en una ventana de Rumba lo que Arc guarda en el equipo: favoritos,
// espacios con sus pestañas, carpetas (como marcadores) e historial. Ver
// docs/importar-arc.md.
//
// Se compila dentro de chrome/browser/ui/views/tabs/vertical (parche 0012),
// junto al selector de espacios, que es quien lo llama.

#ifndef RUMBA_IMPORTAR_ARC_IMPORTAR_ARC_H_
#define RUMBA_IMPORTAR_ARC_IMPORTAR_ARC_H_

class BrowserWindowInterface;

namespace rumba::importar_arc {

// Lee Arc en segundo plano y, si hay datos, los añade a `ventana`. Las
// pestañas se crean sin cargar: solo se cargan al abrirlas.
void Importar(BrowserWindowInterface* ventana);

}  // namespace rumba::importar_arc

#endif  // RUMBA_IMPORTAR_ARC_IMPORTAR_ARC_H_
