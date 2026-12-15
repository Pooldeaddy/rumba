// Carpetas de pestañas del lateral: qué carpeta tiene cada pestaña.
//
// Una carpeta no es un objeto aparte: son las pestañas seguidas de un espacio
// que llevan el mismo identificador. Cada pestaña lo guarda con la sesión
// (junto al nombre de la carpeta y si está plegada), así que las carpetas
// vuelven al abrir Rumba y al recuperar una pestaña cerrada. Ver
// docs/carpetas.md.

#ifndef RUMBA_CARPETAS_DATOS_CARPETA_H_
#define RUMBA_CARPETAS_DATOS_CARPETA_H_

#include <map>
#include <string>

#include "base/callback_list.h"
#include "base/functional/callback_forward.h"

namespace content {
class WebContents;
}

namespace rumba::carpetas {

struct Carpeta {
  std::u16string nombre;
  bool plegada = false;
};

// Clave de los datos de una pestaña en la sesión.
inline constexpr char kClaveSesion[] = "rumba_carpeta";

// Identificador de la carpeta de una pestaña, o vacío si no está en ninguna.
std::string IdDe(const content::WebContents* contenido);

// Mete la pestaña en la carpeta `id`, o la saca de la suya si va vacío. No la
// cambia de sitio: ver carpetas.h.
void Asignar(content::WebContents* contenido, const std::string& id);

// Nombre y estado de una carpeta. Sin nombre si no se conoce.
Carpeta Buscar(const std::string& id);
void Guardar(const std::string& id, const Carpeta& carpeta);

// Una carpeta nueva, sin pestañas. Devuelve su identificador.
std::string Nueva(const Carpeta& carpeta);

// Lo que se guarda con la sesión: texto JSON, o vacío si no está en ninguna.
std::string ParaSesion(const content::WebContents* contenido);
void RestaurarDeSesion(content::WebContents* contenido,
                       const std::map<std::string, std::string>& datos);

// Avisa al lateral de todas las ventanas de que ha cambiado alguna carpeta.
base::CallbackListSubscription AlCambiar(base::RepeatingClosure aviso);
void Avisar();

}  // namespace rumba::carpetas

#endif  // RUMBA_CARPETAS_DATOS_CARPETA_H_
