#include "rumba/enlaces/enlaces.h"

#include "chrome/browser/profiles/profile.h"
#include "chrome/browser/ui/browser_window/public/browser_window_interface.h"
#include "chrome/browser/ui/tabs/tab_strip_model.h"
#include "components/prefs/pref_service.h"
#include "rumba/espacios/modelo_espacios.h"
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

}  // namespace rumba::enlaces
