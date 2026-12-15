#include "rumba/asistente/asistente_panel.h"

#include <utility>

#include "base/functional/bind.h"
#include "base/strings/string_util.h"
#include "chrome/browser/browser_process.h"
#include "chrome/browser/profiles/profile.h"
#include "chrome/browser/ui/actions/chrome_action_id.h"
#include "chrome/browser/ui/browser_window/public/browser_window_interface.h"
#include "chrome/browser/ui/side_panel/side_panel_entry.h"
#include "chrome/browser/ui/side_panel/side_panel_enums.h"
#include "chrome/browser/ui/side_panel/side_panel_registry.h"
#include "chrome/browser/ui/side_panel/side_panel_ui.h"
#include "chrome/browser/ui/views/side_panel/side_panel_web_ui_view.h"
#include "chrome/browser/ui/webui/top_chrome/webui_contents_wrapper.h"
#include "chrome/grit/branded_strings.h"
#include "rumba/asistente/abrir.h"
#include "rumba/asistente/asistente_ui.h"
#include "rumba/barra_lateral/iconos.h"
#include "ui/actions/actions.h"
#include "ui/base/models/image_model.h"
#include "ui/color/color_id.h"
#include "url/gurl.h"

namespace rumba {

class AsistentePanel::Contenido : public WebUIContentsWrapperT<AsistenteUI> {
 public:
  explicit Contenido(Profile* perfil)
      : WebUIContentsWrapperT<AsistenteUI>(GURL(kAsistenteURL),
                                           perfil,
                                           IDS_PRODUCT_NAME,
                                           /*esc_closes_ui=*/false) {}
};

// static
bool AsistentePanel::Puede(BrowserWindowInterface* ventana) {
  return ventana->GetType() == BrowserWindowInterface::Type::TYPE_NORMAL &&
         !ventana->GetProfile()->IsOffTheRecord();
}

AsistentePanel::AsistentePanel(BrowserWindowInterface* ventana)
    : ventana_(ventana) {
  SidePanelRegistry::From(ventana)->Register(std::make_unique<SidePanelEntry>(
      SidePanelEntry::Key(SidePanelEntry::Id::kAssistant),
      base::BindRepeating(&AsistentePanel::Crear, base::Unretained(this)),
      /*default_content_width_callback=*/base::NullCallback()));
  asistente::RegistrarVentana(ventana,
                              base::BindRepeating(&AsistentePanel::Abrir,
                                                  weak_factory_.GetWeakPtr()));
}

AsistentePanel::~AsistentePanel() {
  asistente::OlvidarVentana(ventana_);
}

AsistentePanel::Contenido* AsistentePanel::ObtenerContenido() {
  // Si la página se ha caído, se empieza de nuevo.
  if (contenido_ && contenido_->web_contents()->IsCrashed()) {
    contenido_.reset();
  }
  if (!contenido_) {
    contenido_ = std::make_unique<Contenido>(ventana_->GetProfile());
  }
  return contenido_.get();
}

std::unique_ptr<views::View> AsistentePanel::Crear(
    SidePanelEntryScope& ambito) {
  Contenido* const contenido = ObtenerContenido();
  auto vista = std::make_unique<SidePanelWebUIView>(
      ambito, base::RepeatingClosure(), base::RepeatingClosure(), contenido);
  // Al cerrar el panel se tira la vista pero no la página, para no perder la
  // conversación. La página solo avisa de que está lista la primera vez: si ya
  // lo estaba, sin esto el panel no se volvería a abrir.
  if (AsistenteUI* ui = contenido->GetWebUIController(); ui && ui->lista()) {
    vista->ShowUI();
  }
  return vista;
}

void AsistentePanel::Abrir(const std::string& orden, bool alternar) {
  SidePanelUI* const panel = SidePanelUI::From(ventana_);
  if (!panel) {
    return;
  }
  const SidePanelEntry::Key clave(SidePanelEntry::Id::kAssistant);
  if (alternar) {
    panel->Toggle(clave, SidePanelOpenTrigger::kToolbarButton);
    return;
  }
  panel->Show(clave);
  if (!orden.empty()) {
    if (AsistenteUI* ui = ObtenerContenido()->GetWebUIController()) {
      ui->Ordenar(orden);
    }
  }
}

std::unique_ptr<actions::ActionItem> CrearAccionAsistente(
    BrowserWindowInterface* ventana) {
  const std::u16string titulo =
      base::StartsWith(g_browser_process->GetApplicationLocale(), "es")
          ? u"Asistente"
          : u"Assistant";
  return actions::ActionItem::Builder(
             base::BindRepeating(
                 [](BrowserWindowInterface* ventana, actions::ActionItem*,
                    actions::ActionInvocationContext) {
                   asistente::Alternar(ventana);
                 },
                 base::Unretained(ventana)))
      .SetActionId(kActionSidePanelShowAssistant)
      .SetText(titulo)
      .SetTooltipText(titulo)
      .SetImage(ui::ImageModel::FromVectorIcon(kIconoChispa, ui::kColorIcon))
      .Build();
}

}  // namespace rumba
