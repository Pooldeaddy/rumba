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

// Enlaces privados de calendarios (.ics) de Google, Outlook o iCloud. No
// viajan con la sincronización: dan acceso a la agenda.
inline constexpr char kEnlacesCalendario[] = "rumba.calendario.enlaces";
// Espacios con candado (por nombre): piden Windows Hello o Touch ID.
inline constexpr char kEspaciosConCandado[] = "rumba.espacios.candado";
// Ya se añadieron las búsquedas en webs con Tab (rumba/buscadores_web).
inline constexpr char kBuscadoresWebPuestos[] = "rumba.buscadores_web.puestos";

// Orden de los botones de la barra superior, por zonas (listas de claves; ver
// rumba/barra_lateral/barra_superior.h). Sobre el lateral:
inline constexpr char kOrdenBotonesBarraSuperior[] =
    "rumba.barra_superior.orden";
// Al empezar la web. Mientras no se mueva ninguno, las flechas de atrás y
// adelante.
inline constexpr char kOrdenBotonesEncimaDeLaWeb[] =
    "rumba.barra_superior.orden_web";
// Pegados a la izquierda y a la derecha de la barra de direcciones, y al
// borde derecho de la ventana.
inline constexpr char kOrdenBotonesAntesDireccion[] =
    "rumba.barra_superior.orden_antes_direccion";
inline constexpr char kOrdenBotonesTrasDireccion[] =
    "rumba.barra_superior.orden_tras_direccion";
inline constexpr char kOrdenBotonesDerecha[] =
    "rumba.barra_superior.orden_derecha";

// Si el lateral estaba oculto del todo en la última ventana usada.
inline constexpr char kLateralOculto[] = "rumba.barra_lateral.oculta";
// Alto del lateral cuando asoma flotando, en tanto por ciento del que tiene
// la web (100, 85, 75 o 60). Lo cambia Configuración > Aspecto.
inline constexpr char kAltoLateralFlotante[] = "rumba.aspecto.alto_flotante";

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
