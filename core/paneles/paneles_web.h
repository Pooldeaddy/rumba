#ifndef RUMBA_PANELES_PANELES_WEB_H_
#define RUMBA_PANELES_PANELES_WEB_H_

#include <map>
#include <memory>

#include "base/memory/raw_ptr.h"
#include "base/memory/weak_ptr.h"
#include "base/scoped_observation.h"
#include "base/task/cancelable_task_tracker.h"
#include "components/prefs/pref_change_registrar.h"
#include "content/public/browser/web_contents_delegate.h"
#include "ui/base/metadata/metadata_header_macros.h"
#include "ui/views/view.h"
#include "ui/views/view_observer.h"
#include "url/gurl.h"

class BrowserWindowInterface;

namespace content {
class WebContents;
}

namespace favicon_base {
struct FaviconImageResult;
}

namespace views {
class Widget;
}

namespace rumba {

// La fila de paneles web al pie del lateral (sobre los espacios): un icono por
// web. Un clic abre la web en un panel encima de la página; otro, lo cierra.
// La web sigue viva al cerrarlo (WhatsApp sigue conectado). Ver
// docs/paneles.md.
class PanelesWeb : public views::View,
                   public views::ViewObserver,
                   public content::WebContentsDelegate {
  METADATA_HEADER(PanelesWeb, views::View)

 public:
  explicit PanelesWeb(BrowserWindowInterface* browser);
  PanelesWeb(const PanelesWeb&) = delete;
  PanelesWeb& operator=(const PanelesWeb&) = delete;
  ~PanelesWeb() override;

  void PonerPlegado(bool plegado);

  // views::ViewObserver:
  void OnViewBoundsChanged(views::View* vista) override;
  void OnViewIsDeleting(views::View* vista) override;

  // content::WebContentsDelegate:
  content::WebContents* OpenURLFromTab(
      content::WebContents* source,
      const content::OpenURLParams& params,
      base::OnceCallback<void(content::NavigationHandle&)>
          navigation_handle_callback) override;
  content::WebContents* AddNewContents(
      content::WebContents* source,
      std::unique_ptr<content::WebContents> new_contents,
      const GURL& target_url,
      WindowOpenDisposition disposition,
      const blink::mojom::WindowFeatures& window_features,
      bool user_gesture,
      bool* was_blocked) override;

 private:
  void Rehacer();
  void Alternar(const GURL& url);
  void Abrir(const GURL& url);
  void Cerrar();
  void AbrirEnPestana();
  void Colocar();
  void AlTenerIcono(const GURL& url,
                    const favicon_base::FaviconImageResult& resultado);

  raw_ptr<BrowserWindowInterface> browser_;
  PrefChangeRegistrar cambios_;
  bool plegado_ = false;
  // Las webs de los paneles, vivas mientras dura la ventana.
  std::map<GURL, std::unique_ptr<content::WebContents>> webs_;
  std::unique_ptr<views::Widget> panel_;
  GURL abierto_;
  base::ScopedObservation<views::View, views::ViewObserver> observacion_{this};
  base::CancelableTaskTracker tareas_iconos_;
  base::WeakPtrFactory<PanelesWeb> weak_factory_{this};
};

}  // namespace rumba

#endif  // RUMBA_PANELES_PANELES_WEB_H_
