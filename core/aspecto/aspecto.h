// Aspecto de Rumba: la paleta de color y otros ajustes de la ventana.
// Ver docs/aspecto.md.

#ifndef RUMBA_ASPECTO_ASPECTO_H_
#define RUMBA_ASPECTO_ASPECTO_H_

#include <optional>
#include <string>
#include <vector>

#include "third_party/skia/include/core/SkColor.h"
#include "ui/color/color_provider_key.h"

class PrefRegistrySimple;
class PrefService;

namespace views {
class View;
}

namespace rumba {

// Preferencias, en cada perfil. Las cambia Configuración > Aspecto.
//
// Clave de la paleta: «rumba», «sistema», «personal» o una de kPaletas.
inline constexpr char kPrefPaleta[] = "rumba.aspecto.paleta";
// Color de la paleta «personal», como «#RRGGBB».
inline constexpr char kPrefColor[] = "rumba.aspecto.color";
// Cuánto color lleva la ventana, de 0 a 100.
inline constexpr char kPrefIntensidad[] = "rumba.aspecto.intensidad";
// Si el color va en degradado o liso.
inline constexpr char kPrefDegradado[] = "rumba.aspecto.degradado";
// Si cada espacio añade su color al degradado.
inline constexpr char kPrefColorEspacios[] = "rumba.aspecto.color_espacios";
// Con el lateral: la barra de direcciones centrada respecto a la web (si no,
// respecto a toda la ventana, como al principio).
inline constexpr char kPrefDireccionEnLaWeb[] =
    "rumba.aspecto.direccion_en_la_web";
// La barra de direcciones en el lateral, encima de los favoritos, en vez de en
// la barra superior. Solo con el lateral desplegado: en iconos u oculto vuelve
// arriba, para que siempre se vea.
inline constexpr char kPrefDireccionEnLateral[] =
    "rumba.aspecto.direccion_en_lateral";
// Los botones de la barra superior con un fondo redondo y una sombra suave,
// como si tuvieran el ratón encima; con el ratón, más marcado.
inline constexpr char kPrefSombraIconos[] = "rumba.aspecto.sombra_iconos";
// El icono de Rumba en el Dock (Mac, común a todos los perfiles):
// rumba::icono_mac::Icono.
inline constexpr char kPrefIconoMac[] = "rumba.icono_mac";
// En Mac, con el lateral desplegado: los botones de encima del lateral debajo de
// los de la ventana (el semáforo), en vez de a su lado.
inline constexpr char kPrefIconosBajoSemaforo[] =
    "rumba.aspecto.iconos_bajo_semaforo";
// Si se enseñan en la barra superior los botones de los espacios y grupos
// guardados, de buscar pestañas y de las extensiones (las fijadas se siguen
// viendo sin él).
inline constexpr char kPrefBotonGrupos[] = "rumba.aspecto.boton_grupos";
inline constexpr char kPrefBotonBuscar[] = "rumba.aspecto.boton_buscar";
inline constexpr char kPrefBotonExtensiones[] =
    "rumba.aspecto.boton_extensiones";
// Y los demás de «Personalizar la barra»: el del lateral, recargar, el modo
// oscuro de la web y los escudos (que protegen igual sin el botón).
inline constexpr char kPrefBotonLateral[] = "rumba.aspecto.boton_lateral";
inline constexpr char kPrefBotonRecargar[] = "rumba.aspecto.boton_recargar";
inline constexpr char kPrefBotonOscuro[] = "rumba.aspecto.boton_oscuro";
inline constexpr char kPrefBotonEscudos[] = "rumba.aspecto.boton_escudos";

struct Paleta {
  // Color de botones, selección y enlaces.
  SkColor acento;
  // Degradado de la ventana, de arriba a la izquierda a abajo a la derecha.
  SkColor inicio;
  SkColor fin;
};

struct Aspecto {
  Paleta paleta;
  int intensidad = 50;
  bool degradado = true;
  bool color_espacios = true;
};

void RegistrarPreferenciasAspecto(PrefRegistrySimple* registry);

Aspecto LeerAspecto(const PrefService* prefs);

// La paleta en variables CSS (--pal-acento, --pal-segundo y --pal-sobre, el
// color del texto sobre el acento), para las páginas internas.
std::string PaletaCss(const PrefService* prefs);

// Todas las preferencias de arriba, para vigilarlas.
std::vector<std::string> PreferenciasAspecto();

// Deja `color` como paleta «personal» (desde los selectores de Chromium).
void UsarColorPersonal(PrefService* prefs, SkColor color);
void UsarPaletaDelSistema(PrefService* prefs);

// Pone en `key` el color de la paleta, para que todos los controles y las
// páginas internas lo sigan.
void AplicarPaleta(const PrefService* prefs, ui::ColorProviderKey& key);

// Si la ventana de `vista` lleva ahora el cristal detrás. Entonces el
// color lo pinta una sola vez el marco de la ventana y los fondos de encima no
// pintan nada.
bool MaterialActivo(const views::View* vista);

}  // namespace rumba

#endif  // RUMBA_ASPECTO_ASPECTO_H_
