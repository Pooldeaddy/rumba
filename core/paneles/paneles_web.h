#ifndef RUMBA_PANELES_PANELES_WEB_H_
#define RUMBA_PANELES_PANELES_WEB_H_

#include <map>
#include <memory>
#include <optional>
#include <string>

#include "base/memory/raw_ptr.h"
#include "base/memory/weak_ptr.h"
#include "base/scoped_observation.h"
#include "base/task/cancelable_task_tracker.h"
#include "components/prefs/pref_change_registrar.h"
#include "content/public/browser/web_contents_delegate.h"
#include "ui/base/metadata/metadata_header_macros.h"
#include "ui/views/controls/resize_area_delegate.h"
#include "ui/views/controls/webview/unhandled_keyboard_event_handler.h"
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
// web. Un clic abre la web en un panel encima de la página; otro, lo minimiza a
// su icono. Minimizada sigue viva (WhatsApp sigue conectado) y se vuelve a
// abrir tal como estaba; al cerrarla se descarta. Ver docs/paneles.md.
class PanelesWeb : public views::View,
                   public views::ViewObserver,
                   public views::ResizeAreaDelegate,
                   public content::WebContentsDelegate {
  METADATA_HEADER(PanelesWeb, views::View)

 public:
  explicit PanelesWeb(BrowserWindowInterface* browser);
  PanelesWeb(const PanelesWeb&) = delete;
  PanelesWeb& operator=(const PanelesWeb&) = delete;
  ~PanelesWeb() override;

  // Con el lateral en iconos, los paneles van en columna.
  void PonerPlegado(bool plegado);

  // Abre un panel de la lista en esa ventana.
  static void AbrirEn(BrowserWindowInterface* browser, const GURL& url);

  // views::ResizeAreaDelegate:
  void OnResize(int cuanto, bool terminado) override;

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
  // El título (con los no leídos) o el icono de la web han cambiado.
  void NavigationStateChanged(content::WebContents* source,
                              content::InvalidateTypes changed_flags) override;
  // Las teclas que la web no usa siguen a los atajos de la ventana.
  bool HandleKeyboardEvent(content::WebContents* source,
                           const input::NativeWebKeyboardEvent& event) override;
  // Al pulsar un aviso, la web pide ponerse delante.
  void ActivateContents(content::WebContents* contents) override;
  void RunFileChooser(content::RenderFrameHost* render_frame_host,
                      scoped_refptr<content::FileSelectListener> listener,
                      const blink::mojom::FileChooserParams& params) override;
  void RequestMediaAccessPermission(
      content::WebContents* web_contents,
      const content::MediaStreamRequest& request,
      content::MediaResponseCallback callback) override;
  bool CheckMediaAccessPermission(
      content::RenderFrameHost* render_frame_host,
      const url::Origin& security_origin,
      blink::mojom::MediaStreamType type) override;

 private:
  void Rehacer();
  void Alternar(const GURL& url);
  void Abrir(const GURL& url);
  // Guarda el panel en su icono, con la web viva.
  void Minimizar();
  // Cierra también la web: la próxima vez, carga de nuevo.
  void Cerrar(const GURL& url);
  // La web de un panel, creándola si hace falta. Si la tiene otra ventana del
  // mismo perfil, se trae: WhatsApp solo funciona en un sitio a la vez.
  content::WebContents* Preparar(const GURL& url);
  void Adoptar(const GURL& url, std::unique_ptr<content::WebContents> web);
  std::unique_ptr<content::WebContents> Soltar(const GURL& url);
  // Al abrir la ventana, carga las webs que tienen permiso para avisar.
  void PrepararLasQueAvisan();
  // Pone en su botón los no leídos y el icono de la web, en todas las
  // ventanas del perfil.
  void Pintar(const GURL& url);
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
  views::UnhandledKeyboardEventHandler teclas_;
  GURL abierto_;
  // Ancho del panel al empezar a arrastrar su borde.
  std::optional<int> ancho_inicial_;
  base::ScopedObservation<views::View, views::ViewObserver> observacion_{this};
  base::CancelableTaskTracker tareas_iconos_;
  base::WeakPtrFactory<PanelesWeb> weak_factory_{this};
};

}  // namespace rumba

#endif  // RUMBA_PANELES_PANELES_WEB_H_
