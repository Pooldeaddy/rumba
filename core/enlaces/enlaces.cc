#include "rumba/enlaces/enlaces.h"

#include "chrome/browser/profiles/profile.h"
#include "chrome/browser/ui/browser_window/public/browser_window_interface.h"
#include "chrome/browser/ui/tabs/tab_strip_model.h"
#include "components/prefs/pref_service.h"
#include "rumba/barra_lateral/barra_lateral.h"
#include "rumba/espacios/modelo_espacios.h"
#include "ui/base/base_window.h"
#include "ui/gfx/geometry/size.h"
#include "url/gurl.h"

namespace rumba::enlaces {
namespace {

PonerBoton g_poner_boton = nullptr;

}  // namespace

std::optional<tab_groups::TabGroupId> EspacioPara(
    BrowserWindowInterface* ventana,
    const GURL& url) {
  if (!ventana || ventana->GetProfile()->IsOffTheRecord() ||
      ventana->GetType() != BrowserWindowInterface::Type::TYPE_NORMAL) {
    return std::nullopt;
  }
  TabStripModel* const modelo = ventana->GetTabStripModel();
  // Si hay varias, la más concreta.
  const std::vector<Regla> reglas = Reglas(ventana->GetProfile()->GetPrefs());
  const Regla* mejor = nullptr;
  for (const Regla& regla : reglas) {
    if (Coincide(regla.patron, url) &&
        (!mejor || regla.patron.size() > mejor->patron.size())) {
      mejor = &regla;
    }
  }
  if (!mejor) {
    return std::nullopt;
  }
  return espacios::Buscar(modelo, mejor->espacio);
}

void RegistrarBoton(PonerBoton poner) {
  g_poner_boton = poner;
}

void PrepararVentanaPequena(BrowserWindowInterface* ventana) {
  if (g_poner_boton && ventana) {
    g_poner_boton(ventana);
  }
}

bool MayusAbreVistaPrevia(BrowserWindowInterface* ventana, const GURL& url) {
  return BarraLateralActiva() && ventana && ventana->GetWindow() &&
         ventana->GetType() == BrowserWindowInterface::Type::TYPE_NORMAL &&
         url.SchemeIsHTTPOrHTTPS();
}

gfx::Rect ZonaVistaPrevia(BrowserWindowInterface* ventana) {
  gfx::Rect zona = ventana->GetWindow()->GetBounds();
  zona.ClampToCenteredSize(
      gfx::Size(zona.width() * 8 / 10, zona.height() * 85 / 100));
  return zona;
}

}  // namespace rumba::enlaces
