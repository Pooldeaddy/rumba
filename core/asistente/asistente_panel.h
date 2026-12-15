// El asistente en el panel lateral de una ventana. Se compila con el panel
// lateral de Chromium (parche 0025). La conversación vive lo que la ventana,
// aunque se cierre el panel.

#ifndef RUMBA_ASISTENTE_ASISTENTE_PANEL_H_
#define RUMBA_ASISTENTE_ASISTENTE_PANEL_H_

#include <memory>
#include <string>

#include "base/memory/raw_ptr.h"
#include "base/memory/weak_ptr.h"

class BrowserWindowInterface;
class SidePanelEntryScope;

namespace actions {
class ActionItem;
}

namespace views {
class View;
}

namespace rumba {

class AsistentePanel {
 public:
  explicit AsistentePanel(BrowserWindowInterface* ventana);
  AsistentePanel(const AsistentePanel&) = delete;
  AsistentePanel& operator=(const AsistentePanel&) = delete;
  ~AsistentePanel();

  // En ventanas normales que no sean de incógnito.
  static bool Puede(BrowserWindowInterface* ventana);

 private:
  class Contenido;

  std::unique_ptr<views::View> Crear(SidePanelEntryScope& ambito);
  void Abrir(const std::string& orden, bool alternar);
  Contenido* ObtenerContenido();

  const raw_ptr<BrowserWindowInterface> ventana_;
  std::unique_ptr<Contenido> contenido_;
  base::WeakPtrFactory<AsistentePanel> weak_factory_{this};
};

// El título y el icono que el panel lateral enseña en su cabecera.
std::unique_ptr<actions::ActionItem> CrearAccionAsistente(
    BrowserWindowInterface* ventana);

}  // namespace rumba

#endif  // RUMBA_ASISTENTE_ASISTENTE_PANEL_H_
