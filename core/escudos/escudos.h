#ifndef RUMBA_ESCUDOS_ESCUDOS_H_
#define RUMBA_ESCUDOS_ESCUDOS_H_

// Escudos de Rumba: bloqueo de anuncios y rastreadores con el filtro de
// subrecursos de Chromium, activo en todas las webs. Ver docs/escudos.md.
//
// Se compila dentro de //chrome/browser/component_updater:impl (parche
// 0010), en lugar del componente de Google que descarga su lista.
namespace content {
class NavigationThrottleRegistry;
}

namespace rumba {

// Escribe la lista de Rumba en el perfil de usuario (en segundo plano) y la
// publica en el filtro. Solo la vuelve a indexar si cambia su versión.
void PublicarListaEscudos();

// Hace esperar a las webs que se abren antes de que la lista esté publicada
// (justo al arrancar, y sobre todo la primera vez, que hay que indexarla):
// si no, se quedarían sin filtrar mientras sigan abiertas. Como mucho espera
// unos segundos.
void EsperarEscudos(content::NavigationThrottleRegistry& registro);

}  // namespace rumba

#endif  // RUMBA_ESCUDOS_ESCUDOS_H_
