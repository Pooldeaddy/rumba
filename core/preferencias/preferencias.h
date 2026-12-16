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
class PrefRegistrySimple;

namespace rumba {

// Preferencias propias de Rumba en cada perfil.
//
// Orden de los botones de la barra superior (lista de claves; ver
// rumba/barra_lateral/barra_superior.h).
inline constexpr char kOrdenBotonesBarraSuperior[] =
    "rumba.barra_superior.orden";
// Los que van a la derecha, encima de la web. Mientras no se mueva ninguno, las
// flechas de atrás y adelante.
inline constexpr char kOrdenBotonesEncimaDeLaWeb[] =
    "rumba.barra_superior.orden_web";

// Si el lateral estaba oculto del todo en la última ventana usada.
inline constexpr char kLateralOculto[] = "rumba.barra_lateral.oculta";

// Registra las preferencias propias de cada perfil. Se llama desde el mismo
// sitio que CambiarPreferenciasDePerfil(), justo antes.
void RegistrarPreferenciasDePerfil(PrefRegistrySimple* registry);

// Preferencias de cada perfil.
void CambiarPreferenciasDePerfil(PrefRegistry* registry);

// Preferencias generales del navegador («Local State»), comunes a todos los
// perfiles.
void CambiarPreferenciasGenerales(PrefRegistry* registry);

}  // namespace rumba

#endif  // RUMBA_PREFERENCIAS_PREFERENCIAS_H_
