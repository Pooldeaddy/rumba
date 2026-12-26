// Lee lo que Arc guarda en el equipo: espacios, favoritos, pestañas fijadas y
// carpetas. Ver docs/importar-arc.md.
//
// No depende de la interfaz del navegador, así que se puede probar con
// archivos de ejemplo (lector_arc_unittest.cc).

#ifndef RUMBA_IMPORTAR_ARC_LECTOR_ARC_H_
#define RUMBA_IMPORTAR_ARC_LECTOR_ARC_H_

#include <cstdint>
#include <map>
#include <optional>
#include <string>
#include <string_view>
#include <vector>

#include "base/files/file_path.h"
#include "base/time/time.h"
#include "third_party/skia/include/core/SkColor.h"
#include "url/gurl.h"

namespace rumba::arc {

struct Elemento {
  enum class Tipo {
    kPestana,
    kCarpeta,
    // Vista dividida: sus hijos son las pestañas que se ven a la vez.
    kDividida,
  };

  Elemento();
  Elemento(const Elemento&);
  Elemento(Elemento&&);
  Elemento& operator=(const Elemento&);
  Elemento& operator=(Elemento&&);
  ~Elemento();

  Tipo tipo = Tipo::kPestana;
  std::string titulo;
  // En las pestañas, el que se le puso a mano, si tiene. Entonces `titulo` es
  // el mismo.
  std::string nombre;
  // Solo en las pestañas.
  GURL url;
  // En carpetas y vistas divididas, en orden.
  std::vector<Elemento> hijos;
  // Solo en las carpetas: cerrada en el lateral. Arc no lo guarda de forma
  // fiable; las suyas llegan plegadas.
  bool plegada = false;
};

struct Espacio {
  Espacio();
  Espacio(const Espacio&);
  Espacio(Espacio&&);
  Espacio& operator=(const Espacio&);
  Espacio& operator=(Espacio&&);
  ~Espacio();

  std::string id;
  // Perfil de Arc del espacio: vacío en el perfil por defecto; si no, la
  // carpeta del perfil dentro de «User Data» (como «Profile 1») o, si Arc no
  // la dice, una descripción del perfil.
  std::string perfil;
  // Nunca vacío: si Arc no le puso nombre, «Personal» o «Espacio N».
  std::string titulo;
  // Emoji del espacio, si tiene.
  std::string emoji;
  // Color del tema del espacio, si tiene.
  std::optional<SkColor> color;
  // Pestañas fijadas del espacio (con sus carpetas).
  std::vector<Elemento> fijadas;
  // Pestañas abiertas sin fijar («hoy» en Arc).
  std::vector<Elemento> abiertas;
};

struct Datos {
  Datos();
  Datos(const Datos&);
  Datos(Datos&&);
  Datos& operator=(const Datos&);
  Datos& operator=(Datos&&);
  ~Datos();

  // Pestañas que hay en total, contando las de dentro de carpetas.
  int ContarFavoritos() const;
  int ContarPestanas() const;

  std::vector<Elemento> favoritos;
  // Favoritos de los otros perfiles de Arc, por Espacio::perfil.
  std::map<std::string, std::vector<Elemento>> favoritos_otros;
  // En el orden de Arc.
  std::vector<Espacio> espacios;
  // Id del espacio que estaba activo, si se sabe.
  std::string espacio_activo;
  // Arc tenía espacios o favoritos de otros perfiles. Se importan en la misma
  // ventana que los del perfil por defecto.
  bool otros_perfiles = false;
};

// Una página del historial de Arc.
struct Pagina {
  GURL url;
  std::u16string titulo;
  int visitas = 0;
  int tecleada = 0;
  base::Time ultima_visita;
};

// Una extensión instalada en Arc desde la Chrome Web Store.
struct Extension {
  std::string id;
  std::string nombre;
};

// Carpeta de datos de Arc en este equipo, o vacía si no hay.
base::FilePath BuscarCarpeta();

// Interpreta el contenido de StorableSidebar.json y, si se tiene, de
// StorableWindows.json (puede ir vacío). Sin espacios, devuelve nullopt.
std::optional<Datos> Interpretar(std::string_view barra_lateral,
                                 std::string_view ventanas);

// Lee los archivos de `carpeta`. Bloquea: llamar fuera del hilo de la
// interfaz. Si el archivo principal está a medias (Arc abierto), prueba con
// la copia con fecha más reciente.
std::optional<Datos> Leer(const base::FilePath& carpeta);

// Archivo de espacios de Rumba (exportar e importar entre equipos, hasta que
// haya sincronización propia). Usa las mismas estructuras que Arc, así que
// se importa con el mismo código. Formato: docs/exportar-importar.md.
std::string EscribirArchivoRumba(const Datos& datos);
// Los mismos datos como archivo HTML de marcadores, el que importan todos los
// navegadores: una carpeta `pines` y otra por espacio, con sus carpetas. Las
// pestañas del día no van: no son favoritos.
std::string EscribirMarcadoresHtml(const Datos& datos, std::string_view pines);
// Sin espacios o con otro formato, nullopt.
std::optional<Datos> LeerArchivoRumba(std::string_view contenido);

// Las copias automáticas se llaman por su fecha («2026-12-25 143421.json»). De
// todas, las que se pueden borrar: se quedan las diez últimas y, de cada uno de
// los treinta últimos días con copia, la más grande (la de antes de perder algo).
struct CopiaGuardada {
  std::string nombre;
  int64_t bytes = 0;
};
std::vector<std::string> CopiasQueSobran(std::vector<CopiaGuardada> copias);

// Carpetas de los perfiles de Arc dentro de «User Data» que se importan:
// «Default» y las de los otros perfiles que salen en `datos` y existen.
std::vector<std::string> CarpetasDePerfiles(const base::FilePath& carpeta,
                                            const Datos& datos);

// Historial de un perfil de Arc (User Data/<perfil>/History), de la visita
// más reciente a la más antigua, hasta `maximo` páginas. Bloquea.
std::vector<Pagina> LeerHistorial(const base::FilePath& carpeta,
                                  const std::string& perfil,
                                  int maximo);

// Extensiones de la Chrome Web Store instaladas en esos perfiles, sin
// repetir. Solo lee sus manifest.json. Bloquea.
std::vector<Extension> LeerExtensiones(const base::FilePath& carpeta,
                                       const std::vector<std::string>& perfiles);

// Lo mismo para cualquier navegador basado en Chromium (Chrome, Edge,
// Brave…), que guardan el historial y las extensiones igual que Arc.
//
// Historial de un archivo History de Chromium; lee una copia, porque el
// navegador puede tenerlo abierto. Bloquea.
std::vector<Pagina> LeerHistorialDeArchivo(const base::FilePath& history,
                                           int maximo);
// Extensiones de la tienda de las carpetas de perfil dadas. Bloquea.
std::vector<Extension> LeerExtensionesDePerfiles(
    const std::vector<base::FilePath>& carpetas_de_perfil);

}  // namespace rumba::arc

#endif  // RUMBA_IMPORTAR_ARC_LECTOR_ARC_H_
