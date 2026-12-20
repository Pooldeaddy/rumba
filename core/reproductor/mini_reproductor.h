#ifndef RUMBA_REPRODUCTOR_MINI_REPRODUCTOR_H_
#define RUMBA_REPRODUCTOR_MINI_REPRODUCTOR_H_

#include "base/memory/raw_ptr.h"
#include "base/memory/weak_ptr.h"
#include "base/timer/timer.h"
#include "chrome/browser/ui/tabs/tab_strip_model_observer.h"
#include "ui/base/metadata/metadata_header_macros.h"
#include "ui/views/view.h"

class BrowserWindowInterface;
class TabStripModel;

namespace content {
class WebContents;
}

namespace views {
class Button;
class ImageButton;
class ImageView;
class Label;
}  // namespace views

// Mini reproductor del lateral, como el de Arc: cuando dejas una pestaña que
// suena (música, un vídeo), aparece al pie del lateral con su título y los
// botones de reproducir o pausar, anterior, siguiente, ver flotando y cerrar.
// Un clic en el título vuelve a la pestaña. Ver docs/mini-reproductor.md.
//
// Va en VerticalTabStripBottomContainer, sobre la barra de los espacios.
namespace rumba {

class MiniReproductor : public views::View, public TabStripModelObserver {
  METADATA_HEADER(MiniReproductor, views::View)

 public:
  explicit MiniReproductor(BrowserWindowInterface* browser);
  MiniReproductor(const MiniReproductor&) = delete;
  MiniReproductor& operator=(const MiniReproductor&) = delete;
  ~MiniReproductor() override;

  // Con el lateral plegado no se enseña.
  void PonerPlegado(bool plegado);

  // TabStripModelObserver:
  void OnTabStripModelChanged(TabStripModel* modelo,
                              const TabStripModelChange& cambio,
                              const TabStripSelectionChange& seleccion) override;
  void OnTabAudioChanged(tabs::TabInterface* tab) override;
  void OnTabChangedAt(tabs::TabInterface* tab,
                      TabChangeType change_type) override;

  // views::View:
  void OnThemeChanged() override;

 private:
  class Titulo;

  // Elige la pestaña que se enseña y lo pinta.
  void Revisar();
  void Pintar();
  void IrALaPestana();
  void ReproducirOPausar();
  void Anterior();
  void Siguiente();
  void Flotar();
  void Cerrar();

  raw_ptr<BrowserWindowInterface> browser_;
  raw_ptr<TabStripModel> modelo_;
  base::WeakPtr<content::WebContents> pestana_;
  bool plegado_ = false;
  base::RepeatingTimer refresco_;

  raw_ptr<views::Button> zona_ = nullptr;
  raw_ptr<views::ImageView> icono_ = nullptr;
  raw_ptr<views::Label> titulo_ = nullptr;
  raw_ptr<views::Label> fuente_ = nullptr;
  raw_ptr<views::ImageButton> anterior_ = nullptr;
  raw_ptr<views::ImageButton> reproducir_ = nullptr;
  raw_ptr<views::ImageButton> siguiente_ = nullptr;
  raw_ptr<views::ImageButton> flotar_ = nullptr;
  raw_ptr<views::ImageButton> cerrar_ = nullptr;
  bool sonando_ = false;
};

}  // namespace rumba

#endif  // RUMBA_REPRODUCTOR_MINI_REPRODUCTOR_H_
