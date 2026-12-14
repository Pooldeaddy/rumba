#ifndef RUMBA_ESCUDOS_COSMETICO_H_
#define RUMBA_ESCUDOS_COSMETICO_H_

#include "base/callback_list.h"
#include "base/functional/callback_forward.h"

namespace content {
class WebContents;
}

// Escudos de Rumba en cada pestaña:
// - oculta los huecos que dejan los anuncios bloqueados, con las reglas de
//   ocultar elementos de EasyList (rumba_cosmetico.json, junto al ejecutable);
// - cuenta lo que bloquea el filtro en la página actual.
// Ver docs/escudos.md.
//
// Se compila dentro de //chrome/browser/ui/tabs:impl (parche 0018), que lo
// engancha a cada pestaña.
namespace rumba::escudos {

void AdjuntarCosmetico(content::WebContents* web_contents);

// Vuelve a leer las reglas (tras descargar una lista nueva).
void RecargarCosmetico();

// Contador de los escudos: peticiones y marcos bloqueados en la página actual
// de la pestaña (se pone a cero al cambiar de página).
int BloqueadosEn(content::WebContents* web_contents);

// Avisa cuando cambia el contador de alguna pestaña.
base::CallbackListSubscription AlCambiarBloqueados(
    base::RepeatingCallback<void(content::WebContents*)> callback);

}  // namespace rumba::escudos

#endif  // RUMBA_ESCUDOS_COSMETICO_H_
