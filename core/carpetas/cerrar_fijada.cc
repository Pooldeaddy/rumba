#include "rumba/carpetas/cerrar_fijada.h"

#include <memory>
#include <optional>
#include <utility>
#include <vector>

#include "base/time/time.h"
#include "chrome/browser/profiles/profile.h"
#include "chrome/browser/ui/tabs/tab_strip_model.h"
#include "chrome/browser/ui/tabs/tab_strip_model_delegate.h"
#include "components/sessions/content/content_serialized_navigation_builder.h"
#include "components/sessions/core/serialized_navigation_entry.h"
#include "components/tab_groups/tab_group_id.h"
#include "content/public/browser/favicon_status.h"
#include "content/public/browser/navigation_controller.h"
#include "content/public/browser/navigation_entry.h"
#include "content/public/browser/restore_type.h"
#include "content/public/browser/web_contents.h"
#include "rumba/barra_lateral/barra_lateral.h"
#include "rumba/carpetas/carpetas.h"
#include "rumba/sesiones/sesiones.h"
#include "ui/base/page_transition_types.h"
#include "url/gurl.h"

namespace rumba::carpetas {
namespace {

bool Apagada(content::WebContents* contenido) {
  return contenido->WasDiscarded() ||
         contenido->GetController().NeedsReload();
}

bool ValeComoPagina(const GURL& url) {
  return url.SchemeIsHTTPOrHTTPS() || url.SchemeIsFile();
}

// A la que vuelve: con la que se fijó o, si no se sabe, la que tiene.
Pagina PaginaA(content::WebContents* contenido) {
  Pagina pagina = PaginaFijada(contenido);
  if (!pagina.url.is_valid()) {
    pagina = {contenido->GetVisibleURL(), contenido->GetTitle()};
  }
  return pagina;
}

// Pasa a la última que se ha usado del espacio (o favorito) que siga
// encendida. Si no hay ninguna, a una pestaña nueva.
void IrAOtra(TabStripModel* modelo, int indice) {
  const std::optional<tab_groups::TabGroupId> espacio =
      modelo->GetTabGroupForTab(indice) ? modelo->GetTabGroupForTab(indice)
                                        : modelo->GetFocusedGroup();
  int mejor = TabStripModel::kNoTab;
  base::Time usada;
  for (int i = 0; i < modelo->count(); ++i) {
    content::WebContents* const contenido = modelo->GetWebContentsAt(i);
    if (i == indice || Apagada(contenido) ||
        (!modelo->IsTabPinned(i) &&
         modelo->GetTabGroupForTab(i) != espacio)) {
      continue;
    }
    if (mejor == TabStripModel::kNoTab ||
        contenido->GetLastActiveTime() > usada) {
      mejor = i;
      usada = contenido->GetLastActiveTime();
    }
  }
  if (mejor == TabStripModel::kNoTab) {
    modelo->delegate()->AddTabAt(GURL(), -1, /*foreground=*/true, espacio);
  } else {
    modelo->ActivateTabAt(mejor);
  }
}

}  // namespace

bool SeApagaAlCerrar(const TabStripModel* modelo, tabs::TabHandle pestana) {
  const int indice = modelo->GetIndexOfTab(pestana);
  if (!BarraLateralActiva() || indice == TabStripModel::kNoTab) {
    return false;
  }
  content::WebContents* const contenido = modelo->GetWebContentsAt(indice);
  return (modelo->IsTabPinned(indice) || EsFijada(contenido)) &&
         !modelo->GetSplitForTab(indice) && !Apagada(contenido) &&
         ValeComoPagina(PaginaA(contenido).url);
}

bool CerrarFijada(TabStripModel* modelo, tabs::TabHandle pestana) {
  if (!SeApagaAlCerrar(modelo, pestana)) {
    return false;
  }
  const int indice = modelo->GetIndexOfTab(pestana);
  content::WebContents* const contenido = modelo->GetWebContentsAt(indice);
  Pagina pagina = PaginaA(contenido);
  const bool activa = modelo->active_index() == indice;
  if (contenido->NeedToFireBeforeUnload()) {
    // Puede tener algo sin guardar: no se apaga. Se deja de ver o, si no se
    // estaba viendo, se enseña.
    if (activa) {
      IrAOtra(modelo, indice);
    } else {
      modelo->ActivateTabAt(indice);
    }
    return true;
  }
  const bool en_su_pagina = contenido->GetVisibleURL() == pagina.url;
  if (en_su_pagina) {
    pagina.titulo = contenido->GetTitle();
  }
  GuardarPagina(contenido, pagina);
  if (activa) {
    IrAOtra(modelo, indice);
  }

  // Otra en su sitio.
  std::unique_ptr<content::WebContents> nuevo =
      CrearApagada(modelo, contenido, pagina);
  Copiar(contenido, nuevo.get());
  contenido->AboutToBeDiscarded(nuevo.get());

  content::WebContents* const puesta = nuevo.get();
  std::unique_ptr<content::WebContents> vieja =
      modelo->DiscardWebContents(contenido, std::move(nuevo));
  vieja.reset();
  // El título, ya en su sitio: así se entera el lateral.
  puesta->UpdateTitleForEntry(puesta->GetController().GetLastCommittedEntry(),
                              pagina.titulo);
  return true;
}

std::unique_ptr<content::WebContents> CrearApagada(
    TabStripModel* modelo,
    content::WebContents* contenido,
    const Pagina& pagina) {
  content::WebContents::CreateParams crear(modelo->profile());
  crear.initially_hidden = true;
  crear.desired_renderer_state =
      content::WebContents::CreateParams::kNoRendererProcess;
  crear.last_active_time = contenido->GetLastActiveTime();
  crear.last_active_time_ticks = contenido->GetLastActiveTimeTicks();
  std::unique_ptr<content::WebContents> nuevo =
      content::WebContents::Create(crear);
  sesiones::Asignar(nuevo.get(), sesiones::IdDe(contenido));

  sessions::SerializedNavigationEntry entrada;
  entrada.set_index(0);
  entrada.set_virtual_url(pagina.url);
  entrada.set_original_request_url(pagina.url);
  entrada.set_transition_type(ui::PAGE_TRANSITION_AUTO_BOOKMARK);
  entrada.set_timestamp(base::Time::Now());
  std::vector<std::unique_ptr<content::NavigationEntry>> entradas =
      sessions::ContentSerializedNavigationBuilder::ToNavigationEntries(
          {entrada}, modelo->profile());
  // Su icono, si la web es la misma.
  if (content::NavigationEntry* vista =
          contenido->GetController().GetLastCommittedEntry();
      vista && vista->GetURL().host() == pagina.url.host()) {
    entradas.front()->GetFavicon() = vista->GetFavicon();
  }
  nuevo->GetController().Restore(0, content::RestoreType::kRestored,
                                 &entradas);
  return nuevo;
}

bool EstaEnOtraPagina(const TabStripModel* modelo, tabs::TabHandle pestana) {
  const int indice = modelo->GetIndexOfTab(pestana);
  if (indice == TabStripModel::kNoTab) {
    return false;
  }
  content::WebContents* const contenido = modelo->GetWebContentsAt(indice);
  const Pagina pagina = PaginaFijada(contenido);
  return EsFijada(contenido) && pagina.url.is_valid() &&
         pagina.url != contenido->GetVisibleURL();
}

void VolverASuPagina(TabStripModel* modelo, tabs::TabHandle pestana) {
  if (!EstaEnOtraPagina(modelo, pestana)) {
    return;
  }
  content::WebContents* const contenido =
      modelo->GetWebContentsAt(modelo->GetIndexOfTab(pestana));
  content::NavigationController::LoadURLParams carga(
      PaginaFijada(contenido).url);
  carga.transition_type = ui::PAGE_TRANSITION_AUTO_BOOKMARK;
  contenido->GetController().LoadURLWithParams(carga);
}

void FijarEstaPagina(TabStripModel* modelo, tabs::TabHandle pestana) {
  const int indice = modelo->GetIndexOfTab(pestana);
  if (indice == TabStripModel::kNoTab) {
    return;
  }
  content::WebContents* const contenido = modelo->GetWebContentsAt(indice);
  if (ValeComoPagina(contenido->GetVisibleURL())) {
    GuardarPagina(contenido,
                  {contenido->GetVisibleURL(), contenido->GetTitle()});
  }
}

}  // namespace rumba::carpetas
