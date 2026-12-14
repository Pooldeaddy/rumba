// Lee lo que Arc guarda en el equipo: espacios, favoritos, pestañas fijadas y
// carpetas. Ver docs/importar-arc.md.
//
// No depende de la interfaz del navegador, así que se puede probar con
// archivos de ejemplo (lector_arc_unittest.cc).

#ifndef RUMBA_IMPORTAR_ARC_LECTOR_ARC_H_
#define RUMBA_IMPORTAR_ARC_LECTOR_ARC_H_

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
  // Solo en las pestañas.
  GURL url;
  // En carpetas y vistas divididas, en orden.
  std::vector<Elemento> hijos;
};

struct Espacio {
  Espacio();
  Espacio(const Espacio&);
  Espacio(Espacio&&);
  Espacio& operator=(const Espacio&);
  Espacio& operator=(Espacio&&);
  ~Espacio();

  std::string id;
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
  // En el orden de Arc.
  std::vector<Espacio> espacios;
  // Id del espacio que estaba activo, si se sabe.
  std::string espacio_activo;
  // Arc tenía espacios o favoritos de otros perfiles, que no se importan.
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

// Historial del perfil por defecto de Arc (User Data/Default/History), de
// la visita más reciente a la más antigua, hasta `maximo` páginas. Bloquea.
std::vector<Pagina> LeerHistorial(const base::FilePath& carpeta, int maximo);

}  // namespace rumba::arc

#endif  // RUMBA_IMPORTAR_ARC_LECTOR_ARC_H_
