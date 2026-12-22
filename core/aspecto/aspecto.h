// Aspecto de Rumba: material nativo de la ventana y paleta de color.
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
// Material de la ventana (enum Material).
inline constexpr char kPrefMaterial[] = "rumba.aspecto.material";
// Cuánto deja ver cada material lo que hay detrás, de 0 (nada) a 100 (todo lo
// que permite el sistema).
inline constexpr char kPrefTransparenciaMica[] =
    "rumba.aspecto.transparencia_mica";
inline constexpr char kPrefTransparenciaAcrilico[] =
    "rumba.aspecto.transparencia_acrilico";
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
// Si se enseñan en la barra superior los botones de los espacios y grupos
// guardados y de buscar pestañas.
inline constexpr char kPrefBotonGrupos[] = "rumba.aspecto.boton_grupos";
inline constexpr char kPrefBotonBuscar[] = "rumba.aspecto.boton_buscar";

// Se guarda en las preferencias: no cambiar los números.
enum class Material {
  kMica = 0,      // El de las ventanas de Windows 11; en Mac, el del lateral.
  // El 1 era Mica Alt, que se quitó: quien lo tuviera pasa a Mica.
  kAcrilico = 2,  // Translúcido: se ve lo que hay detrás.
  kSolido = 3,    // Sin transparencia.
};

struct Paleta {
  // Color de botones, selección y enlaces.
  SkColor acento;
  // Degradado de la ventana, de arriba a la izquierda a abajo a la derecha.
  SkColor inicio;
  SkColor fin;
};

struct Aspecto {
  Material material = Material::kMica;
  int transparencia = 100;  // La del material elegido.
  Paleta paleta;
  int intensidad = 50;
  bool degradado = true;
  bool color_espacios = true;
};

void RegistrarPreferenciasAspecto(PrefRegistrySimple* registry);

Aspecto LeerAspecto(const PrefService* prefs);

// Todas las preferencias de arriba, para vigilarlas.
std::vector<std::string> PreferenciasAspecto();

// Deja `color` como paleta «personal» (desde los selectores de Chromium).
void UsarColorPersonal(PrefService* prefs, SkColor color);
void UsarPaletaDelSistema(PrefService* prefs);

// Pone en `key` el color de la paleta, para que todos los controles y las
// páginas internas lo sigan.
void AplicarPaleta(const PrefService* prefs, ui::ColorProviderKey& key);

// Si la ventana de `vista` deja ver ahora el material del sistema. Entonces el
// color lo pinta una sola vez el marco de la ventana y los fondos de encima no
// pintan nada.
bool MaterialActivo(const views::View* vista);

}  // namespace rumba

#endif  // RUMBA_ASPECTO_ASPECTO_H_
