// Bienvenida de Rumba: la página chrome://rumba-bienvenida que se muestra en
// el primer arranque en lugar de los pasos de Chromium (parche 0006).
//
// La página (recursos/) habla con el navegador por Mojo (bienvenida.mojom):
// pide la lista de buscadores, el tema y si puede ofrecer ser el navegador
// predeterminado, y comunica lo que el usuario elige.

#ifndef RUMBA_BIENVENIDA_BIENVENIDA_UI_H_
#define RUMBA_BIENVENIDA_BIENVENIDA_UI_H_

#include <memory>

#include "base/functional/callback.h"
#include "content/public/browser/webui_config.h"
#include "content/public/common/url_constants.h"
#include "mojo/public/cpp/bindings/pending_receiver.h"
#include "mojo/public/cpp/bindings/receiver.h"
#include "rumba/bienvenida/bienvenida.mojom.h"
#include "ui/webui/mojo_web_ui_controller.h"

namespace rumba {

inline constexpr char kBienvenidaHost[] = "rumba-bienvenida";
inline constexpr char kBienvenidaUrl[] = "chrome://rumba-bienvenida/";

// Si se arranca con este interruptor, el primer arranque muestra los pasos
// originales de Chromium. Útil para comparar o depurar.
inline constexpr char kInterruptorBienvenidaChromium[] =
    "rumba-bienvenida-chromium";

// Verdadero si el primer arranque debe usar la bienvenida de Rumba.
bool UsarBienvenidaPropia();

class BienvenidaUI;

class BienvenidaUIConfig : public content::DefaultWebUIConfig<BienvenidaUI> {
 public:
  BienvenidaUIConfig()
      : DefaultWebUIConfig(content::kChromeUIScheme, kBienvenidaHost) {}
};

class BienvenidaUI : public ui::MojoWebUIController,
                     public bienvenida::mojom::PageHandlerFactory {
 public:
  explicit BienvenidaUI(content::WebUI* web_ui);
  BienvenidaUI(const BienvenidaUI&) = delete;
  BienvenidaUI& operator=(const BienvenidaUI&) = delete;
  ~BienvenidaUI() override;

  // Lo registra el parche 0006 en los enlazadores de Mojo de Chromium.
  void BindInterface(
      mojo::PendingReceiver<bienvenida::mojom::PageHandlerFactory> receiver);

  // Lo llama el primer arranque: `al_terminar` se ejecuta cuando el usuario
  // pulsa «Empezar a navegar» y abre el navegador.
  void AlTerminar(base::OnceClosure al_terminar);

  // Lo llama la página al terminar. Fuera del primer arranque (abierta en una
  // pestaña) lleva a la página de nueva pestaña.
  void Terminar();

 private:
  // bienvenida::mojom::PageHandlerFactory:
  void CreatePageHandler(
      mojo::PendingReceiver<bienvenida::mojom::PageHandler> receiver) override;

  std::unique_ptr<bienvenida::mojom::PageHandler> page_handler_;
  mojo::Receiver<bienvenida::mojom::PageHandlerFactory> page_factory_receiver_{
      this};
  base::OnceClosure al_terminar_;

  WEB_UI_CONTROLLER_TYPE_DECL();
};

}  // namespace rumba

#endif  // RUMBA_BIENVENIDA_BIENVENIDA_UI_H_
