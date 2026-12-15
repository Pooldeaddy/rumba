// Panel del asistente: chrome://rumba-asistente.top-chrome. Ver
// docs/asistente.md.

#ifndef RUMBA_ASISTENTE_ASISTENTE_UI_H_
#define RUMBA_ASISTENTE_ASISTENTE_UI_H_

#include <memory>
#include <string>
#include <string_view>

#include "chrome/browser/ui/webui/top_chrome/top_chrome_web_ui_controller.h"
#include "chrome/browser/ui/webui/top_chrome/top_chrome_webui_config.h"
#include "mojo/public/cpp/bindings/pending_receiver.h"
#include "mojo/public/cpp/bindings/pending_remote.h"
#include "mojo/public/cpp/bindings/receiver.h"
#include "rumba/asistente/asistente.mojom.h"

namespace rumba {

inline constexpr char kAsistenteHost[] = "rumba-asistente.top-chrome";
inline constexpr char kAsistenteURL[] = "chrome://rumba-asistente.top-chrome/";

class AsistenteHandler;
class AsistenteUI;

class AsistenteUIConfig : public DefaultTopChromeWebUIConfig<AsistenteUI> {
 public:
  AsistenteUIConfig();
};

class AsistenteUI : public TopChromeWebUIController,
                    public asistente::mojom::PageHandlerFactory {
 public:
  explicit AsistenteUI(content::WebUI* web_ui);
  AsistenteUI(const AsistenteUI&) = delete;
  AsistenteUI& operator=(const AsistenteUI&) = delete;
  ~AsistenteUI() override;

  void BindInterface(
      mojo::PendingReceiver<asistente::mojom::PageHandlerFactory> receiver);

  // Una orden de fuera del panel. Si la página aún no está lista, la recibe
  // al estarlo.
  void Ordenar(const std::string& orden);

  // La página ya se ha cargado y pintado alguna vez.
  bool lista() const { return lista_; }
  void PonerLista() { lista_ = true; }

  // Chromium exige un nombre de su lista de estadísticas (que Rumba no
  // envía): se usa el del panel del historial.
  static constexpr std::string_view GetWebUIName() {
    return "HistorySidePanel";
  }

 private:
  // asistente::mojom::PageHandlerFactory:
  void CreatePageHandler(
      mojo::PendingRemote<asistente::mojom::Page> page,
      mojo::PendingReceiver<asistente::mojom::PageHandler> receiver) override;

  bool lista_ = false;
  std::string orden_pendiente_;
  std::unique_ptr<AsistenteHandler> handler_;
  mojo::Receiver<asistente::mojom::PageHandlerFactory> page_factory_receiver_{
      this};

  WEB_UI_CONTROLLER_TYPE_DECL();
};

}  // namespace rumba

#endif  // RUMBA_ASISTENTE_ASISTENTE_UI_H_
