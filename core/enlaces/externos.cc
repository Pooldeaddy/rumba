#include "rumba/enlaces/externos.h"

#include <algorithm>
#include <optional>

#include "chrome/browser/profiles/profile.h"
#include "chrome/browser/ui/browser_window/public/browser_window_interface.h"
#include "chrome/browser/ui/navigator/browser_navigator.h"
#include "chrome/browser/ui/navigator/browser_navigator_params.h"
#include "chrome/browser/ui/tabs/tab_strip_model.h"
#include "components/prefs/pref_service.h"
#include "rumba/enlaces/enlaces.h"
#include "rumba/espacios/modelo_espacios.h"
#include "ui/base/base_window.h"
#include "ui/base/page_transition_types.h"
#include "ui/base/mojom/window_open_disposition.mojom.h"
#include "ui/display/screen.h"
#include "ui/gfx/geometry/rect.h"
#include "url/gurl.h"
#include "url/origin.h"

namespace rumba::enlaces {
namespace {

constexpr int kAnchoVentana = 1040;
constexpr int kAltoVentana = 780;

}  // namespace

bool AbrirExterno(Profile* perfil, const GURL& url, bool no_fiable) {
  if (!perfil || perfil->IsOffTheRecord() || !url.SchemeIsHTTPOrHTTPS()) {
    return false;
  }
  BrowserWindowInterface* const ventana = espacios::UltimaVentana(perfil);
  if (!ventana || !ventana->GetWindow()) {
    return false;
  }

  if (const std::optional<tab_groups::TabGroupId> espacio =
          EspacioPara(ventana, url)) {
    // Con el espacio activo, la pestaña nueva entra en él.
    ventana->GetTabStripModel()->EnterFocusMode(*espacio);
    NavigateParams params(ventana, url, ui::PAGE_TRANSITION_AUTO_TOPLEVEL);
    if (no_fiable) {
      params.initiator_origin = url::Origin();
    }
    params.disposition = ui::mojom::WindowOpenDisposition::kNewForegroundTab;
    params.window_action = NavigateParams::WindowAction::kShowWindow;
    Navigate(&params);
    ventana->GetWindow()->Activate();
    return true;
  }

  if (!perfil->GetPrefs()->GetBoolean(kPrefVentanaPequena)) {
    return false;
  }
  // Centrada en la pantalla en la que está Rumba.
  gfx::Rect zona = display::Screen::Get()
                       ->GetDisplayNearestWindow(
                           ventana->GetWindow()->GetNativeWindow())
                       .work_area();
  zona.ClampToCenteredSize(
      gfx::Size(std::min(kAnchoVentana, zona.width() * 9 / 10),
                std::min(kAltoVentana, zona.height() * 9 / 10)));
  NavigateParams params(ventana, url, ui::PAGE_TRANSITION_AUTO_TOPLEVEL);
  if (no_fiable) {
    params.initiator_origin = url::Origin();
  }
  params.disposition = ui::mojom::WindowOpenDisposition::kNewPopup;
  params.window_features.bounds = zona;
  params.window_features.has_x = params.window_features.has_y = true;
  params.window_features.has_width = params.window_features.has_height = true;
  params.window_action = NavigateParams::WindowAction::kShowWindow;
  params.user_gesture = true;
  Navigate(&params);
  if (params.browser && params.browser != ventana) {
    PrepararVentanaPequena(params.browser);
    params.browser->GetWindow()->Activate();
  }
  return true;
}

}  // namespace rumba::enlaces
