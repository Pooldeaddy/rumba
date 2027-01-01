// Ir a una web fijada desde la barra de direcciones o la de comandos: si lo que
// se pide es su página, se va a ella en vez de abrir otra igual abajo, aunque
// esté apagada o ya no enseñe esa dirección (YouTube la cambia sin cargar
// nada). Ver docs/carpetas.md.

#ifndef RUMBA_CARPETAS_IR_A_FIJADA_H_
#define RUMBA_CARPETAS_IR_A_FIJADA_H_

class BrowserWindowInterface;
class GURL;

namespace rumba::carpetas {

// Dice si ha ido. Falso también si la pestaña de delante ya es la suya: ahí, la
// dirección se carga.
bool IrAFijada(BrowserWindowInterface* ventana, const GURL& url);

}  // namespace rumba::carpetas

#endif  // RUMBA_CARPETAS_IR_A_FIJADA_H_
