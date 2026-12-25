#ifndef RUMBA_BARRA_LATERAL_PANEL_CRISTAL_H_
#define RUMBA_BARRA_LATERAL_PANEL_CRISTAL_H_

#include <memory>

#include "base/scoped_observation.h"
#include "build/build_config.h"
#include "ui/base/metadata/metadata_header_macros.h"
#include "ui/views/view.h"
#include "ui/views/widget/widget.h"
#include "ui/views/widget/widget_observer.h"

namespace views {
class BubbleDialogDelegate;
}

namespace rumba {

class Cristal;

// El contenido de una burbuja que en Windows lleva detrás el mismo cristal que
// los menús: el panel de «»» y el de personalizar la barra.
class PanelDeCristal : public views::View, public views::WidgetObserver {
  METADATA_HEADER(PanelDeCristal, views::View)

 public:
  // Como los menús (MenuConfig, en menu_config_win.cc).
  static constexpr int kRadio = 14;

  PanelDeCristal();
  PanelDeCristal(const PanelDeCristal&) = delete;
  PanelDeCristal& operator=(const PanelDeCristal&) = delete;
  ~PanelDeCristal() override;

  // Con la burbuja ya creada y sin enseñar.
  void PonerCristal(views::BubbleDialogDelegate* delegado);

  // views::WidgetObserver:
  void OnWidgetBoundsChanged(views::Widget* widget,
                             const gfx::Rect& sitio) override;
  void OnWidgetDestroying(views::Widget* widget) override;

 private:
#if BUILDFLAG(IS_WIN)
  // El panel, sin su sombra, en píxeles de la ventana.
  void ColocarCristal();

  std::unique_ptr<Cristal> cristal_;
#endif
  base::ScopedObservation<views::Widget, views::WidgetObserver> ventana_{this};
};

}  // namespace rumba

#endif  // RUMBA_BARRA_LATERAL_PANEL_CRISTAL_H_
