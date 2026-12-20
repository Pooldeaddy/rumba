#include "rumba/carpetas/menu_lateral.h"

#include <optional>

#include "base/strings/utf_string_conversions.h"
#include "chrome/browser/profiles/profile.h"
#include "chrome/browser/ui/browser_window/public/browser_window_interface.h"
#include "chrome/browser/ui/tabs/tab_strip_model.h"
#include "chrome/browser/ui/tabs/tab_strip_model_delegate.h"
#include "components/tab_groups/tab_group_id.h"
#include "content/public/browser/web_contents.h"
#include "rumba/carpetas/carpetas.h"
#include "rumba/carpetas/ordenar.h"
#include "rumba/paneles/paneles.h"
#include "rumba/idioma/idioma.h"

namespace rumba {
namespace {

enum Comando {
  kNuevaPestana,
  kNuevaVentana,
  kNuevaCarpeta,
  kEditar,
  kLimpiar,
  kOrdenar,
  kPanel,
  kNuevoEspacio,
};

}  // namespace

// static
std::unique_ptr<MenuLateral> MenuLateral::Crear(TabStripModel* modelo) {
  const std::optional<tab_groups::TabGroupId> espacio =
      modelo ? modelo->GetFocusedGroup() : std::nullopt;
  if (!espacio || modelo->IsEphemeralTabGroup(*espacio)) {
    return nullptr;
  }
  return std::make_unique<MenuLateral>(modelo);
}

MenuLateral::MenuLateral(TabStripModel* modelo)
    : ui::SimpleMenuModel(this),
      ventana_(modelo->delegate()->GetBrowserWindowInterface()->GetWeakPtr()) {
  AddItem(kNuevaPestana, idioma::Texto(u"Nueva pestaña", u"New tab"));
  AddItem(kNuevaVentana, idioma::Texto(u"Nueva ventana", u"New window"));
  AddItem(kNuevaCarpeta, idioma::Texto(u"Nueva carpeta", u"New folder"));
  AddSeparator(ui::NORMAL_SEPARATOR);
  AddItem(kEditar, idioma::Texto(u"Nombre y color del espacio…", u"Space name and color…"));
  if (!modelo->profile()->IsOffTheRecord()) {
    AddItem(kLimpiar, idioma::Texto(u"Archivar las pestañas sin fijar", u"Archive unpinned tabs"));
    AddItem(kOrdenar, idioma::Texto(u"Ordenar las pestañas del día con IA", u"Tidy today's tabs with AI"));
    AddItem(kPanel, idioma::Texto(u"Añadir esta web como panel", u"Add this site as a panel"));
  }
  AddSeparator(ui::NORMAL_SEPARATOR);
  AddItem(kNuevoEspacio, idioma::Texto(u"Nuevo espacio", u"New space"));
}

MenuLateral::~MenuLateral() = default;

void MenuLateral::ExecuteCommand(int comando, int event_flags) {
  TabStripModel* const modelo =
      ventana_ ? ventana_->GetTabStripModel() : nullptr;
  const std::optional<tab_groups::TabGroupId> espacio =
      modelo ? modelo->GetFocusedGroup() : std::nullopt;
  if (!espacio) {
    return;
  }
  switch (comando) {
    case kNuevaPestana:
      carpetas::Pedir(*espacio, carpetas::Peticion::kNuevaPestana);
      break;
    case kNuevaVentana:
      carpetas::Pedir(*espacio, carpetas::Peticion::kNuevaVentana);
      break;
    case kNuevaCarpeta:
      carpetas::PedirNombre(carpetas::CrearVacia(modelo, *espacio));
      carpetas::Avisar();
      break;
    case kEditar:
      carpetas::Pedir(*espacio, carpetas::Peticion::kEditarEspacio);
      break;
    case kLimpiar:
      carpetas::Pedir(*espacio, carpetas::Peticion::kLimpiar);
      break;
    case kOrdenar:
      carpetas::OrdenarODeshacer(modelo, *espacio);
      break;
    case kPanel:
      if (content::WebContents* web = modelo->GetActiveWebContents()) {
        paneles::Anadir(modelo->profile()->GetPrefs(),
                        web->GetLastCommittedURL(),
                        base::UTF16ToUTF8(web->GetTitle()));
      }
      break;
    case kNuevoEspacio:
      carpetas::Pedir(*espacio, carpetas::Peticion::kNuevoEspacio);
      break;
  }
}

}  // namespace rumba
