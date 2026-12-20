// Pestañas llegadas de otro dispositivo de la cadena: se abren en segundo
// plano en la última ventana y sale un aviso con «Ver». Se compila con la
// interfaz (chrome/browser/ui/views/tabs/vertical/BUILD.gn). Ver
// docs/sincronizacion.md, «Enviar una pestaña».

#ifndef RUMBA_SINCRO_PESTANAS_H_
#define RUMBA_SINCRO_PESTANAS_H_

#include <string>

class GURL;
class Profile;

namespace rumba::sincro::pestanas {

bool Recibir(Profile* perfil,
             const GURL& url,
             const std::string& titulo,
             const std::string& de);

}  // namespace rumba::sincro::pestanas

#endif  // RUMBA_SINCRO_PESTANAS_H_
