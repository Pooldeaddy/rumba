// Novedades y correcciones de cada versión: chrome://rumba-novedades. La
// página está en //rumba/paginas. Ver docs/novedades.md.

#ifndef RUMBA_NOVEDADES_NOVEDADES_UI_H_
#define RUMBA_NOVEDADES_NOVEDADES_UI_H_

#include "content/public/browser/web_ui_controller.h"
#include "content/public/browser/webui_config.h"

namespace rumba {

class NovedadesUI;

class NovedadesUIConfig : public content::DefaultWebUIConfig<NovedadesUI> {
 public:
  NovedadesUIConfig();
};

class NovedadesUI : public content::WebUIController {
 public:
  explicit NovedadesUI(content::WebUI* web_ui);
  NovedadesUI(const NovedadesUI&) = delete;
  NovedadesUI& operator=(const NovedadesUI&) = delete;
  ~NovedadesUI() override;

  WEB_UI_CONTROLLER_TYPE_DECL();
};

}  // namespace rumba

#endif  // RUMBA_NOVEDADES_NOVEDADES_UI_H_
