#ifndef RUMBA_AJUSTES_ESTADO_H_
#define RUMBA_AJUSTES_ESTADO_H_

#include "base/values.h"
#include "chrome/browser/ui/webui/settings/settings_page_ui_handler.h"

// Lo que la portada de Configuración no puede leer de las preferencias: lo que
// han parado los escudos esta semana y la sincronización. Se compila en
// chrome/browser/ui/webui/settings/BUILD.gn. Ver docs/configuracion.md.
namespace rumba {

class EstadoAjustes : public settings::SettingsPageUIHandler {
 public:
  EstadoAjustes() = default;
  EstadoAjustes(const EstadoAjustes&) = delete;
  EstadoAjustes& operator=(const EstadoAjustes&) = delete;

  // content::WebUIMessageHandler:
  void RegisterMessages() override;

 private:
  // settings::SettingsPageUIHandler:
  void OnJavascriptAllowed() override {}
  void OnJavascriptDisallowed() override {}

  void Leer(const base::ListValue& args);
};

}  // namespace rumba

#endif  // RUMBA_AJUSTES_ESTADO_H_
