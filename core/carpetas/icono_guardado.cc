#include "rumba/carpetas/icono_guardado.h"

#include "base/functional/bind.h"
#include "base/task/cancelable_task_tracker.h"
#include "chrome/browser/favicon/favicon_service_factory.h"
#include "chrome/browser/profiles/profile.h"
#include "components/favicon/core/favicon_service.h"
#include "components/favicon_base/favicon_types.h"
#include "components/keyed_service/core/service_access_type.h"
#include "content/public/browser/favicon_status.h"
#include "content/public/browser/invalidate_type.h"
#include "content/public/browser/navigation_controller.h"
#include "content/public/browser/navigation_entry.h"
#include "content/public/browser/web_contents.h"
#include "content/public/browser/web_contents_user_data.h"
#include "third_party/skia/include/core/SkBitmap.h"
#include "ui/gfx/codec/png_codec.h"
#include "ui/gfx/favicon_size.h"
#include "ui/gfx/image/image.h"
#include "ui/gfx/image/image_skia.h"
#include "url/gurl.h"

namespace rumba::carpetas {
namespace {

// La página en la que está, si le falta el icono.
content::NavigationEntry* SinIcono(content::WebContents* contenido) {
  content::NavigationEntry* const entrada =
      contenido->GetController().GetLastCommittedEntry();
  return entrada && entrada->GetURL().SchemeIsHTTPOrHTTPS() &&
                 !entrada->GetFavicon().valid
             ? entrada
             : nullptr;
}

class IconoGuardado : public content::WebContentsUserData<IconoGuardado> {
 public:
  ~IconoGuardado() override = default;

  void Pedir(favicon::FaviconService* iconos, const GURL& url) {
    // Con el de otra página de la misma web si no está el suyo.
    iconos->GetRawFaviconForPageURL(
        url, {favicon_base::IconType::kFavicon}, kPuntos * gfx::kFaviconSize,
        /*fallback_to_host=*/true,
        base::BindOnce(&IconoGuardado::AlTener, base::Unretained(this), url),
        &pedidos_);
  }

 private:
  friend content::WebContentsUserData<IconoGuardado>;
  explicit IconoGuardado(content::WebContents* contenido)
      : content::WebContentsUserData<IconoGuardado>(*contenido) {}

  // Para que se vea bien en las pantallas de doble densidad.
  static constexpr int kPuntos = 2;

  void AlTener(const GURL& url,
               const favicon_base::FaviconRawBitmapResult& icono) {
    content::WebContents* const contenido = &GetWebContents();
    content::NavigationEntry* const entrada = SinIcono(contenido);
    if (!icono.is_valid() || !entrada || entrada->GetURL() != url) {
      return;
    }
    const SkBitmap mapa = gfx::PNGCodec::Decode(*icono.bitmap_data);
    if (mapa.drawsNothing()) {
      return;
    }
    content::FaviconStatus& suyo = entrada->GetFavicon();
    suyo.valid = true;
    suyo.url = icono.icon_url;
    suyo.image = gfx::Image(gfx::ImageSkia::CreateFromBitmap(
        mapa, static_cast<float>(mapa.width()) / gfx::kFaviconSize));
    contenido->NotifyNavigationStateChanged(content::INVALIDATE_TYPE_TAB);
  }

  base::CancelableTaskTracker pedidos_;

  WEB_CONTENTS_USER_DATA_KEY_DECL();
};

WEB_CONTENTS_USER_DATA_KEY_IMPL(IconoGuardado);

}  // namespace

void PonerIconoGuardado(content::WebContents* contenido) {
  content::NavigationEntry* const entrada = SinIcono(contenido);
  if (!entrada) {
    return;
  }
  favicon::FaviconService* const iconos =
      FaviconServiceFactory::GetForProfile(
          Profile::FromBrowserContext(contenido->GetBrowserContext()),
          ServiceAccessType::IMPLICIT_ACCESS);
  if (iconos) {
    IconoGuardado::GetOrCreateForWebContents(contenido)->Pedir(
        iconos, entrada->GetURL());
  }
}

}  // namespace rumba::carpetas
