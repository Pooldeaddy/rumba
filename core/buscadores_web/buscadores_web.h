// Buscar dentro de una web con Tab: escribe «wikipedia», pulsa Tab y lo que
// escribas después se busca en Wikipedia. Rumba añade una vez las webs más
// útiles en España (Wikipedia, Amazon.es, RAE, BOE, Idealista) y otras
// (YouTube, GitHub, Reddit). Se cambian o quitan en Configuración → Motores de
// búsqueda. Ver docs/buscar-en-webs.md.
//
// Se compila con el marco de la ventana: chrome/browser/ui/views/frame.

#ifndef RUMBA_BUSCADORES_WEB_BUSCADORES_WEB_H_
#define RUMBA_BUSCADORES_WEB_BUSCADORES_WEB_H_

class Profile;

namespace rumba::buscadores_web {

// Los añade si aún no se hizo en este perfil (y no está ya esa palabra).
void Poner(Profile* perfil);

}  // namespace rumba::buscadores_web

#endif  // RUMBA_BUSCADORES_WEB_BUSCADORES_WEB_H_
