// Biblioteca de Rumba: chrome://rumba-biblioteca. Pestañas archivadas, notas,
// y los espacios con sus sesiones y sus enlaces. Ver docs/biblioteca.md.

#ifndef RUMBA_BIBLIOTECA_BIBLIOTECA_UI_H_
#define RUMBA_BIBLIOTECA_BIBLIOTECA_UI_H_

#include <memory>

#include "content/public/browser/webui_config.h"
#include "content/public/common/url_constants.h"
#include "mojo/public/cpp/bindings/pending_receiver.h"
#include "mojo/public/cpp/bindings/pending_remote.h"
#include "mojo/public/cpp/bindings/receiver.h"
#include "rumba/biblioteca/biblioteca.mojom.h"
#include "ui/webui/mojo_web_ui_controller.h"

namespace rumba {

class BibliotecaUI;

class BibliotecaUIConfig : public content::DefaultWebUIConfig<BibliotecaUI> {
 public:
  BibliotecaUIConfig();

  // No existe en incógnito, donde no se guarda nada de esto.
  bool IsWebUIEnabled(content::BrowserContext* contexto) override;
};

class BibliotecaUI : public ui::MojoWebUIController,
                     public biblioteca::mojom::PageHandlerFactory {
 public:
  explicit BibliotecaUI(content::WebUI* web_ui);
  BibliotecaUI(const BibliotecaUI&) = delete;
  BibliotecaUI& operator=(const BibliotecaUI&) = delete;
  ~BibliotecaUI() override;

  void BindInterface(
      mojo::PendingReceiver<biblioteca::mojom::PageHandlerFactory> receiver);

 private:
  // biblioteca::mojom::PageHandlerFactory:
  void CreatePageHandler(
      mojo::PendingRemote<biblioteca::mojom::Page> page,
      mojo::PendingReceiver<biblioteca::mojom::PageHandler> receiver) override;

  std::unique_ptr<biblioteca::mojom::PageHandler> page_handler_;
  mojo::Receiver<biblioteca::mojom::PageHandlerFactory> page_factory_receiver_{
      this};

  WEB_UI_CONTROLLER_TYPE_DECL();
};

}  // namespace rumba

#endif  // RUMBA_BIBLIOTECA_BIBLIOTECA_UI_H_
