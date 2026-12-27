#ifndef RUMBA_PANELES_MENUS_WHATSAPP_H_
#define RUMBA_PANELES_MENUS_WHATSAPP_H_

#include "content/public/browser/web_contents_observer.h"
#include "content/public/browser/web_contents_user_data.h"

namespace rumba {

// Hace que los menús de WhatsApp quepan en su panel, que es más bajo que una
// ventana. Ver docs/paneles.md.
class MenusWhatsApp : public content::WebContentsObserver,
                      public content::WebContentsUserData<MenusWhatsApp> {
 public:
  ~MenusWhatsApp() override;

 private:
  friend class content::WebContentsUserData<MenusWhatsApp>;
  explicit MenusWhatsApp(content::WebContents* web);

  // content::WebContentsObserver:
  void PrimaryMainDocumentElementAvailable() override;

  WEB_CONTENTS_USER_DATA_KEY_DECL();
};

}  // namespace rumba

#endif  // RUMBA_PANELES_MENUS_WHATSAPP_H_
