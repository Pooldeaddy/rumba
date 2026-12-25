#include "rumba/novedades/novedades_ui.h"

#include "components/version_info/version_info.h"
#include "content/public/browser/web_contents.h"
#include "content/public/browser/web_ui.h"
#include "content/public/browser/web_ui_data_source.h"
#include "content/public/common/url_constants.h"
#include "rumba/grit/rumba_paginas_resources.h"
#include "rumba/grit/rumba_paginas_resources_map.h"
#include "rumba/novedades/abrir.h"
#include "rumba/novedades/versiones.h"
#include "ui/webui/webui_util.h"

namespace rumba {

NovedadesUIConfig::NovedadesUIConfig()
    : DefaultWebUIConfig(content::kChromeUIScheme, novedades::kHost) {}

NovedadesUI::NovedadesUI(content::WebUI* web_ui)
    : content::WebUIController(web_ui) {
  content::WebUIDataSource* const source =
      content::WebUIDataSource::CreateAndAdd(
          web_ui->GetWebContents()->GetBrowserContext(), novedades::kHost);
  source->AddString("rumbaVersion",
                    novedades::VersionActual(novedades::Todas(),
                                             version_info::GetVersionNumber()));
  webui::SetupWebUIDataSource(source, kRumbaPaginasResources,
                              IDR_RUMBA_PAGINAS_NOVEDADES_HTML);
}

NovedadesUI::~NovedadesUI() = default;

WEB_UI_CONTROLLER_TYPE_IMPL(NovedadesUI)

}  // namespace rumba
