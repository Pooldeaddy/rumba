#include "rumba/carpetas/proteger_fijada.h"

#include <memory>
#include <utility>

#include "base/functional/bind.h"
#include "base/functional/callback_helpers.h"
#include "base/memory/weak_ptr.h"
#include "base/task/sequenced_task_runner.h"
#include "content/public/browser/navigation_controller.h"
#include "content/public/browser/navigation_handle.h"
#include "content/public/browser/navigation_throttle.h"
#include "content/public/browser/navigation_throttle_registry.h"
#include "content/public/browser/page_navigator.h"
#include "content/public/browser/reload_type.h"
#include "content/public/browser/restore_type.h"
#include "content/public/browser/web_contents.h"
#include "content/public/common/referrer.h"
#include "rumba/carpetas/datos_carpeta.h"
#include "rumba/carpetas/quedarse.h"
#include "ui/base/page_transition_types.h"
#include "ui/base/window_open_disposition.h"

namespace rumba::carpetas {
namespace {

void Abrir(base::WeakPtr<content::WebContents> contenido,
           content::OpenURLParams params) {
  if (contenido) {
    contenido->OpenURL(params, base::DoNothing());
  }
}

class Proteger : public content::NavigationThrottle {
 public:
  explicit Proteger(content::NavigationThrottleRegistry& registro)
      : content::NavigationThrottle(registro) {}

  // content::NavigationThrottle:
  ThrottleCheckResult WillStartRequest() override {
    content::NavigationHandle* const viaje = navigation_handle();
    content::WebContents* const contenido = viaje->GetWebContents();
    // Mientras se arrastra una pestaña puede dejar de estar fijada: se mira
    // ahora y no al crear esto.
    const GURL casa = PaginaFijada(contenido).url;
    if (!EsFijada(contenido) || !casa.is_valid()) {
      return PROCEED;
    }
    if (viaje->IsInPrerenderedMainFrame()) {
      // Una página preparada de antemano se pondría sin pasar por aquí. Sin
      // ella, el enlace se carga como cualquier otro.
      return CANCEL_AND_IGNORE;
    }
    const bool de_la_web = viaje->IsRendererInitiated();
    if (SeQueda({.destino = viaje->GetURL(),
                 .casa = casa,
                 .ahora = contenido->GetController().IsInitialNavigation()
                              ? GURL()
                              : contenido->GetLastCommittedURL(),
                 .recarga =
                     viaje->GetReloadType() != content::ReloadType::NONE ||
                     viaje->GetRestoreType() !=
                         content::RestoreType::kNotRestored,
                 .historial = viaje->IsHistory(),
                 .envio = viaje->IsPost(),
                 .sola = de_la_web && !viaje->HasUserGesture()})) {
      return PROCEED;
    }

    // Atrás y adelante no dicen quién los pide, y Chromium lo exige en lo que
    // viene de una web: van como una dirección cualquiera, sin su origen.
    content::OpenURLParams params =
        viaje->IsHistory()
            ? content::OpenURLParams(viaje->GetURL(), content::Referrer(),
                                     WindowOpenDisposition::kNewForegroundTab,
                                     ui::PAGE_TRANSITION_LINK,
                                     /*is_renderer_initiated=*/false)
            : content::OpenURLParams::FromNavigationHandle(viaje);
    params.disposition = WindowOpenDisposition::kNewForegroundTab;
    params.frame_tree_node_id = content::FrameTreeNodeId();
    params.redirect_chain.clear();
    // Lo que no pide la web (una dirección escrita) lo pide el usuario. Sin
    // esto, el bloqueador de ventanas emergentes no deja abrirlo.
    params.user_gesture = !de_la_web || viaje->HasUserGesture();
    base::SequencedTaskRunner::GetCurrentDefault()->PostTask(
        FROM_HERE,
        base::BindOnce(&Abrir, contenido->GetWeakPtr(), std::move(params)));
    return CANCEL_AND_IGNORE;
  }
  const char* GetNameForLogging() override { return "RumbaFijada"; }
};

}  // namespace

void ProtegerFijadas(content::NavigationThrottleRegistry& registro) {
  content::NavigationHandle& viaje = registro.GetNavigationHandle();
  if ((viaje.IsInPrimaryMainFrame() || viaje.IsInPrerenderedMainFrame()) &&
      EsFijada(viaje.GetWebContents())) {
    registro.AddThrottle(std::make_unique<Proteger>(registro));
  }
}

}  // namespace rumba::carpetas
