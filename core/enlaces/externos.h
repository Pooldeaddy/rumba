// Enlaces que llegan de otra aplicación con Rumba ya abierto.

#ifndef RUMBA_ENLACES_EXTERNOS_H_
#define RUMBA_ENLACES_EXTERNOS_H_

class GURL;
class Profile;

namespace rumba::enlaces {

// Abre `url` en el espacio que diga su regla o, si no hay regla, en una
// ventana pequeña. Falso si no le toca ninguna de las dos cosas: entonces se
// abre como siempre, en una pestaña.
//
// `no_fiable`: lo ha lanzado otra aplicación, no el usuario desde el sistema.
bool AbrirExterno(Profile* perfil, const GURL& url, bool no_fiable);

}  // namespace rumba::enlaces

#endif  // RUMBA_ENLACES_EXTERNOS_H_
