#include "rumba/sesiones/sesiones_ventana.h"

#include <string>

#include "chrome/browser/profiles/profile.h"
#include "chrome/browser/sessions/session_service.h"
#include "chrome/browser/sessions/session_service_factory.h"
#include "chrome/browser/ui/browser_window/public/browser_window_interface.h"
#include "chrome/browser/ui/tabs/tab_group_model.h"
#include "chrome/browser/ui/tabs/tab_strip_model.h"
#include "components/sessions/content/session_tab_helper.h"
#include "content/public/browser/web_contents.h"
#include "content/public/browser/web_contents_user_data.h"

namespace rumba::sesiones {
namespace {

// Que la sesión de la pestaña ya está en el archivo de recuperación.
class Apuntada : public content::WebContentsUserData<Apuntada> {
 private:
  friend class content::WebContentsUserData<Apuntada>;
  explicit Apuntada(content::WebContents* contenido)
      : content::WebContentsUserData<Apuntada>(*contenido) {}
  WEB_CONTENTS_USER_DATA_KEY_DECL();
};
WEB_CONTENTS_USER_DATA_KEY_IMPL(Apuntada);

// Deja escrito en la sesión guardada de qué sesión es la pestaña.
void Apuntar(content::WebContents* contenido) {
  SessionService* sesion = SessionServiceFactory::GetForProfileIfExisting(
      Profile::FromBrowserContext(contenido->GetBrowserContext()));
  if (!sesion) {
    return;
  }
  const SessionID ventana =
      sessions::SessionTabHelper::IdForWindowContainingTab(contenido);
  const SessionID pestana = sessions::SessionTabHelper::IdForTab(contenido);
  if (ventana.is_valid() && pestana.is_valid()) {
    Apuntada::CreateForWebContents(contenido);
    sesion->AddTabExtraData(ventana, pestana, kClaveSesion,
                            ParaSesion(contenido));
  }
}

}  // namespace

void Sincronizar(TabStripModel* modelo) {
  if (!modelo || !modelo->SupportsTabGroups() ||
      modelo->profile()->IsOffTheRecord()) {
    return;
  }
  for (int i = 0; i < modelo->count(); ++i) {
    content::WebContents* const contenido = modelo->GetWebContentsAt(i);
    const bool restaurada = TomarRestaurada(contenido);
    const std::string actual = IdDe(contenido);
    std::string debida;
    if (!modelo->IsTabPinned(i)) {
      const auto espacio = modelo->GetTabGroupForTab(i);
      if (!espacio) {
        continue;
      }
      if (!DeEspacio(*espacio, &debida)) {
        // Un espacio que se ve por primera vez: si sus pestañas vienen de la
        // última vez que se usó Rumba, con la sesión que tenían; si no, es un
        // espacio nuevo, con la del perfil.
        debida = restaurada ? actual : std::string();
        PonerEspacio(*espacio, debida);
      }
    }
    if (debida == actual) {
      // Una pestaña nueva: que se sepa de qué sesión es al volver a abrir
      // Rumba.
      if (!actual.empty() && !Apuntada::FromWebContents(contenido)) {
        Apuntar(contenido);
      }
      continue;
    }
    // Una ventana que otra página ha abierto y con la que sigue hablando (un
    // inicio de sesión, por ejemplo) se queda en la suya: cambiarla cortaría
    // esa relación.
    if (contenido->HasOpener()) {
      continue;
    }
    Cambiar(contenido, debida);
    Apuntar(contenido);
  }
}

void AlCrearPestana(content::WebContents* contenido,
                    BrowserWindowInterface* ventana,
                    std::optional<tab_groups::TabGroupId> espacio,
                    const content::WebContents* origen) {
  if (!contenido || contenido->GetBrowserContext()->IsOffTheRecord()) {
    return;
  }
  std::string id;
  TabStripModel* const modelo = ventana ? ventana->GetTabStripModel() : nullptr;
  if (modelo && modelo->SupportsTabGroups()) {
    if (!espacio) {
      espacio = modelo->GetFocusedGroup();
    }
    if (!espacio || !DeEspacio(*espacio, &id)) {
      return;
    }
  } else {
    id = IdDe(origen);
  }
  if (!id.empty()) {
    Asignar(contenido, id);
  }
}

void PonerSesionPropia(TabStripModel* modelo,
                       const tab_groups::TabGroupId& espacio,
                       bool propia) {
  if (!modelo || !modelo->SupportsTabGroups() ||
      !modelo->group_model()->ContainsTabGroup(espacio) ||
      TieneSesionPropia(espacio) == propia) {
    return;
  }
  PrefService* const preferencias = modelo->profile()->GetPrefs();
  std::string anterior;
  DeEspacio(espacio, &anterior);
  PonerEspacio(espacio, propia ? Nueva(preferencias) : std::string());
  Sincronizar(modelo);
  if (!anterior.empty()) {
    Eliminar(modelo->profile(), preferencias, anterior);
  }
}

bool TieneSesionPropia(const tab_groups::TabGroupId& espacio) {
  std::string id;
  return DeEspacio(espacio, &id) && !id.empty();
}

}  // namespace rumba::sesiones
