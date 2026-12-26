#include "rumba/sincro/ajustes.h"

#include <array>
#include <string_view>

#include "components/prefs/pref_service.h"

namespace rumba::sincro {
namespace {

// Van por su nombre, que es también el identificador del registro: si
// Chromium cambia uno, deja de viajar sin estropear nada.
//
// No están, a propósito: lo que depende del equipo (carpeta de descargas,
// tamaño de las ventanas y de los paneles, zoom, tipos de letra, icono del
// Dock), los permisos dados a cada web, y lo que da acceso a algo (calendarios,
// claves del asistente, espacios con candado).
constexpr auto kAjustes = std::to_array<std::string_view>({
    // Aspecto.
    "rumba.aspecto.paleta",
    "rumba.aspecto.color",
    "rumba.aspecto.intensidad",
    "rumba.aspecto.degradado",
    "rumba.aspecto.color_espacios",
    "rumba.aspecto.sombra_iconos",
    "rumba.aspecto.direccion_en_la_web",
    "rumba.aspecto.direccion_en_lateral",
    "rumba.aspecto.iconos_bajo_semaforo",
    "browser.theme.color_scheme2",
    "webkit.webprefs.force_dark_mode_enabled",
    // Botones de la barra: cuáles se ven y dónde está cada uno.
    "rumba.aspecto.boton_grupos",
    "rumba.aspecto.boton_buscar",
    "rumba.aspecto.boton_extensiones",
    "rumba.aspecto.boton_lateral",
    "rumba.aspecto.boton_recargar",
    "rumba.aspecto.boton_oscuro",
    "rumba.aspecto.boton_escudos",
    "rumba.asistente.boton",
    "rumba.barra_superior.orden",
    "rumba.barra_superior.orden_web",
    "rumba.barra_superior.orden_antes_direccion",
    "rumba.barra_superior.orden_tras_direccion",
    "rumba.barra_superior.orden_derecha",
    "toolbar.pinned_actions",
    "extensions.pinned_extensions",
    "browser.show_home_button",
    // Paneles, atajos y reglas de Rumba.
    "rumba.paneles.webs",
    "rumba.atajos.lista",
    "rumba.enlaces.reglas",
    "rumba.enlaces.ventana_pequena",
    "rumba.archivo.horas",
    "rumba.concentracion.webs",
    "rumba.descargas.renombrar",
    // Al abrir.
    "session.restore_on_startup",
    "session.startup_urls",
    "homepage",
    "homepage_is_newtabpage",
    // Idiomas, traducción y ortografía.
    "intl.selected_languages",
    "translate.enabled",
    "translate_blocked_languages",
    "translate_allowlists",
    "translate_site_blocklist_with_time",
    "translate_recent_target",
    "browser.enable_spellchecking",
    "spellcheck.dictionaries",
    // Privacidad y seguridad.
    "rumba.escudos.rechazar_cookies",
    "enable_do_not_track",
    "profile.cookie_controls_mode",
    "https_only_mode_enabled",
    "https_first_balanced_mode_enabled",
    "net.network_prediction_options",
    "search.suggest_enabled",
    "payments.can_make_payment_enabled",
    // Lo que se permite a las webs mientras no se diga otra cosa, y en cuáles
    // están quitados los escudos.
    "profile.default_content_setting_values.notifications",
    "profile.default_content_setting_values.geolocation",
    "profile.default_content_setting_values.media_stream_mic",
    "profile.default_content_setting_values.media_stream_camera",
    "profile.default_content_setting_values.popups",
    "profile.content_settings.exceptions.ads",
    // Autocompletar y contraseñas.
    "credentials_enable_service",
    "credentials_enable_autosignin",
    "profile.password_manager_leak_detection",
    "autofill.profile_enabled",
    "autofill.credit_card_enabled",
    // Lo demás.
    "download.prompt_for_download",
    "plugins.always_open_pdf_externally",
    "webkit.webprefs.default_font_size",
    "webkit.webprefs.minimum_font_size",
    "browser.hovercard.image_previews_enabled",
    "performance_tuning.tab_discarding.exceptions_with_time",
    "omnibox.keyword_space_triggering_enabled",
    "settings.a11y.caretbrowsing.enabled",
    "accessibility.captions.live_caption_enabled",
});

}  // namespace

std::vector<std::string> AjustesQueViajan(const PrefService* preferencias) {
  std::vector<std::string> ajustes;
  for (std::string_view nombre : kAjustes) {
    if (preferencias->FindPreference(nombre)) {
      ajustes.emplace_back(nombre);
    }
  }
  return ajustes;
}

}  // namespace rumba::sincro
