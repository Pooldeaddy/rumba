// Valores por defecto de Rumba para preferencias que ya registra Chromium.
//
// Solo cambia el valor por defecto: si el usuario lo cambia en Configuración,
// manda lo que elija. Se llama cuando ya están registradas todas las
// preferencias: las de perfil desde
// chrome/browser/profiles/pref_service_builder_utils.cc (parche 0003) y las
// generales desde chrome/browser/prefs/browser_prefs.cc (parche 0011).

#ifndef RUMBA_PREFERENCIAS_PREFERENCIAS_H_
#define RUMBA_PREFERENCIAS_PREFERENCIAS_H_

class PrefRegistry;

namespace rumba {

// Preferencias de cada perfil.
void CambiarPreferenciasDePerfil(PrefRegistry* registry);

// Preferencias generales del navegador («Local State»), comunes a todos los
// perfiles.
void CambiarPreferenciasGenerales(PrefRegistry* registry);

}  // namespace rumba

#endif  // RUMBA_PREFERENCIAS_PREFERENCIAS_H_
