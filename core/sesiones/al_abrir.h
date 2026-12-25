// Qué abre Rumba al arrancar. Chromium ofrece «Abrir la página Nueva pestaña»,
// «Continuar donde lo dejaste» y «Abrir páginas concretas». En Rumba los
// espacios son grupos de pestañas y se pierden si no se restauran, así que con
// las otras dos opciones se restaura igual y después el selector de espacios
// archiva las pestañas sueltas (se pueden recuperar) y abre lo elegido. Los
// espacios, las carpetas, las webs fijadas y los favoritos se quedan. Ver
// docs/sesiones-por-espacio.md, «Al abrir Rumba».

#ifndef RUMBA_SESIONES_AL_ABRIR_H_
#define RUMBA_SESIONES_AL_ABRIR_H_

#include <vector>

#include "url/gurl.h"

class PrefService;

namespace content {
class WebContents;
}

namespace rumba::sesiones {

enum class AlAbrir {
  kLoUltimo,
  kPestanaNueva,
  kPaginas,
};

// Lo llama el arranque de Chromium con lo elegido en Configuración → Al
// iniciar. Devuelve true si, en vez de eso, hay que restaurar la sesión
// (y se apunta lo que hay que hacer después).
bool RestaurarEnLugarDe(PrefService* preferencias, AlAbrir eleccion);

// Lo que queda pendiente para este perfil tras restaurar, y lo olvida: solo
// lo hace la primera ventana. kLoUltimo si no hay nada que hacer.
AlAbrir TomarPendiente(PrefService* preferencias);
// Lo mismo sin olvidarlo: cada ventana restaurada archiva lo suyo.
AlAbrir VerPendiente(PrefService* preferencias);

// Las páginas elegidas en «Abrir páginas concretas».
std::vector<GURL> PaginasAlAbrir(PrefService* preferencias);

// Las pestañas que no son de la sesión: el enlace que se pulsó en otra
// aplicación con Rumba cerrado. Ni se archivan ni se abre nada en su lugar. Lo
// marca el arranque de Chromium (session_restore.cc).
void MarcarEnlace(content::WebContents* contenido);
bool EsEnlace(content::WebContents* contenido);

}  // namespace rumba::sesiones

#endif  // RUMBA_SESIONES_AL_ABRIR_H_
