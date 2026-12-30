#include "rumba/preferencias/preferencias.h"

#include <string>
#include <string_view>
#include <utility>

#include "base/logging.h"
#include "base/values.h"
#include "build/build_config.h"
#include "components/prefs/pref_registry.h"
#include "components/prefs/pref_registry_simple.h"
#include "components/prefs/pref_store.h"
#include "rumba/archivo/archivo.h"
#include "rumba/asistente/ajustes.h"
#include "rumba/atajos/atajos.h"
#include "rumba/aspecto/aspecto.h"
#include "rumba/carpetas/datos_carpeta.h"
#include "rumba/enlaces/reglas.h"
#include "rumba/escudos/cookies.h"
#include "rumba/concentracion/concentracion.h"
#include "rumba/escudos/estadisticas.h"
#include "rumba/descargas/preferencias.h"
#include "rumba/paneles/paneles.h"
#include "rumba/sesiones/sesiones.h"
#include "rumba/sesiones/tras_fallo.h"

namespace rumba {
namespace {

// Los nombres van como texto para no depender de chrome/browser (que depende
// de nosotros). Si Chromium renombra o cambia de tipo una preferencia, no se
// toca y queda un aviso en el registro en vez de un cierre inesperado.
void CambiarPorDefecto(PrefRegistry* registry,
                       std::string_view nombre,
                       base::Value valor) {
  const base::Value* actual = nullptr;
  if (!registry->defaults()->GetValue(nombre, &actual) ||
      actual->type() != valor.type()) {
    LOG(ERROR) << "Rumba: la preferencia " << nombre
               << " no existe o ha cambiado de tipo; se deja como esta.";
    return;
  }
  registry->SetDefaultPrefValue(nombre, std::move(valor));
}

}  // namespace

void RegistrarPreferenciasDePerfil(PrefRegistrySimple* registry) {
  registry->RegisterListPref(kOrdenBotonesBarraSuperior);
  registry->RegisterListPref(kEnlacesCalendario);
  registry->RegisterListPref(kEspaciosConCandado);
  registry->RegisterIntegerPref(kBuscadoresWebPuestos, 0);
  registry->RegisterStringPref(kNovedadesVistas, std::string());
  registry->RegisterListPref(kOrdenBotonesEncimaDeLaWeb);
  registry->RegisterListPref(kOrdenBotonesAntesDireccion);
  registry->RegisterListPref(kOrdenBotonesTrasDireccion);
  registry->RegisterListPref(kOrdenBotonesDerecha);
  registry->RegisterBooleanPref(kLateralOculto, false);
  RegistrarPreferenciasAspecto(registry);
  archivo::RegistrarPreferencias(registry);
  carpetas::RegistrarPreferencias(registry);
  enlaces::RegistrarPreferencias(registry);
  sesiones::RegistrarPreferencias(registry);
  sesiones::RegistrarPreferenciasTrasFallo(registry);
  asistente::RegistrarPreferencias(registry);
  registry->RegisterBooleanPref(escudos::kPrefRechazarCookies, true);
  escudos::RegistrarEstadisticas(registry);
  concentracion::Registrar(registry);
  paneles::Registrar(registry);
  descargas::Registrar(registry);
  atajos::Registrar(registry);
}

void CambiarPreferenciasDePerfil(PrefRegistry* registry) {
  // Bloquear las cookies de terceros (CookieControlsMode::kBlockThirdParty).
  CambiarPorDefecto(registry, "profile.cookie_controls_mode", base::Value(1));

  // No precargar páginas ni conectar por adelantado con sitios que quizá no
  // se visiten (NetworkPredictionOptions::kDisabled).
  CambiarPorDefecto(registry, "net.network_prediction_options", base::Value(2));

  // No avisar a terceros cuando se pulsa un enlace (<a ping>).
  CambiarPorDefecto(registry, "enable_a_ping", base::Value(false));

  // No pedir a Google sugerencias cuando una página no carga.
  CambiarPorDefecto(registry, "alternate_error_pages.enabled",
                    base::Value(false));

  // Sin inicio de sesión con cuenta de Google: no funciona sin las claves de
  // Google y Rumba tendrá su propia sincronización.
  CambiarPorDefecto(registry, "signin.allowed", base::Value(false));

  // Pestañas en la barra lateral, como en Arc. Se puede volver a las de
  // arriba en Configuración > Aspecto > Posición de las pestañas.
  CambiarPorDefecto(registry, "vertical_tabs.enabled", base::Value(true));

  // Al abrir Rumba, seguir donde se dejó (SessionStartupPref::kPrefValueLast),
  // como Arc: los espacios son grupos de pestañas y, si no se restauran, se
  // pierden al cerrar.
  CambiarPorDefecto(registry, "session.restore_on_startup", base::Value(1));
}

void CambiarPreferenciasGenerales(PrefRegistrySimple* registry) {
#if BUILDFLAG(IS_MAC)
  registry->RegisterIntegerPref(kPrefIconoMac, 0);
#endif
  // Ahorro de memoria encendido (MemorySaverModeState::kEnabled): descarta
  // las pestañas que no se usan y las recarga al volver a ellas.
  CambiarPorDefecto(registry, "performance_tuning.high_efficiency_mode.state",
                    base::Value(2));
  // En su modo intenso (MemorySaverModeAggressiveness::kAggressive): a las 2
  // horas sin usar una pestaña, en vez de a las 4.
  CambiarPorDefecto(registry,
                    "performance_tuning.high_efficiency_mode.aggressiveness",
                    base::Value(2));
}

}  // namespace rumba
