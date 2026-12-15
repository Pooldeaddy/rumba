// «Abrir en <espacio>»: el botón de las ventanas pequeñas y de la vista previa
// de enlaces, para pasar la página a un espacio o a la vista dividida. Se
// compila con la barra de herramientas (parche 0025).

#ifndef RUMBA_ENLACES_BOTON_MINI_H_
#define RUMBA_ENLACES_BOTON_MINI_H_

class BrowserWindowInterface;

namespace rumba::enlaces {

// Lo pone a la derecha de la barra de direcciones de esa ventana.
void PonerBotonMini(BrowserWindowInterface* ventana);

}  // namespace rumba::enlaces

#endif  // RUMBA_ENLACES_BOTON_MINI_H_
