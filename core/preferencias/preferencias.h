// Valores por defecto de Rumba para preferencias que ya registra Chromium.
//
// Solo cambia el valor por defecto: si el usuario lo cambia en Configuración,
// manda lo que elija. Se llama desde
// chrome/browser/profiles/pref_service_builder_utils.cc (parche 0003) cuando ya
// están registradas todas las preferencias, también las de los servicios.

#ifndef RUMBA_PREFERENCIAS_PREFERENCIAS_H_
#define RUMBA_PREFERENCIAS_PREFERENCIAS_H_

class PrefRegistry;

namespace rumba {

// Preferencias de cada perfil.
void CambiarPreferenciasDePerfil(PrefRegistry* registry);

}  // namespace rumba

#endif  // RUMBA_PREFERENCIAS_PREFERENCIAS_H_
