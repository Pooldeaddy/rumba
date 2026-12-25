// Decide qué se manda y qué se repone del lateral, comparando lo que se ve en
// las ventanas con lo guardado. Sin navegador, para poder probarlo.
//
// La regla: que algo no se vea no quiere decir que se haya borrado. Una
// ventana cerrada, una sesión que no se recupera o una ventana en blanco se
// ven igual que un borrado. Solo cuenta como borrado lo que desaparece de una
// ventana que sigue abierta. Ver docs/sincronizacion.md.

#ifndef RUMBA_SINCRO_VIGIA_H_
#define RUMBA_SINCRO_VIGIA_H_

#include <map>
#include <optional>
#include <set>
#include <string>
#include <utility>
#include <vector>

#include "base/values.h"
#include "rumba/sincro/almacen.h"

namespace rumba::sincro::lateral {

inline constexpr char kTipoEspacio[] = "espacio";
inline constexpr char kTipoFavoritos[] = "favoritos";
inline constexpr char kIdFavoritos[] = "favoritos";

// --- Listas de webs ({"u","t","n"}) y carpetas ({"id","n","c","h"}) ---

// Si en `guardada` hay webs (http o https) que no están en `aqui`. Las
// repetidas cuentan. Lo demás (archivos del equipo) no viaja, y no cuenta.
bool FaltaAlgo(const base::ListValue& aqui, const base::ListValue& guardada);

// `lista` con las webs de `otra` que le faltan, cada una en su carpeta (la del
// mismo identificador o, si no, la del mismo nombre; si no hay, se crea). Con
// `todo`, también las que no son webs.
base::ListValue Unir(const base::ListValue& lista,
                     const base::ListValue& otra,
                     bool todo = false);

// Si tiene alguna web, a cualquier profundidad.
bool TieneWebs(const base::ListValue& lista);

// --- Lo que se ve en las ventanas ---

struct EspacioVisto {
  std::string valor;  // Como en el registro: {"n","c","o","f"}.
  int ventana = 0;
  // Acaba de recibir el identificador de uno guardado que se llama igual.
  bool adoptado = false;
};

struct Retrato {
  Retrato();
  Retrato(Retrato&&);
  Retrato& operator=(Retrato&&);
  ~Retrato();

  std::vector<int> ventanas;  // La última usada, la primera.
  std::map<std::string, EspacioVisto> espacios;
  std::map<int, base::ListValue> pines;  // De cada ventana.
};

struct Cambio {
  std::string tipo;
  std::string id;
  std::string valor;
};

struct Plan {
  Plan();
  Plan(Plan&&);
  Plan& operator=(Plan&&);
  ~Plan();

  std::vector<Cambio> publicar;
  std::vector<std::string> borrar;  // Espacios.
  std::vector<Cambio> poner;        // En las ventanas de este equipo.
};

using Claves = std::set<std::pair<std::string, std::string>>;

class Vigia {
 public:
  Vigia();
  Vigia(const Vigia&) = delete;
  Vigia& operator=(const Vigia&) = delete;
  ~Vigia();

  // Lo que hay que hacer con lo que se ve ahora.
  Plan Revisar(const Almacen& almacen, const Retrato& retrato);

  // `claves` se acaban de poner en las ventanas: así como están no se mandan
  // de vuelta. Si aquí hay webs de más (se han juntado con las que había),
  // sí: la próxima revisión las publica.
  void TrasPoner(const Almacen& almacen,
                 const Retrato& retrato,
                 const Claves& claves);

  void Olvidar();

 private:
  void RevisarEspacios(const Almacen& almacen,
                       const Retrato& retrato,
                       Plan& plan);
  void RevisarPines(const Almacen& almacen, const Retrato& retrato, Plan& plan);

  std::map<std::string, EspacioVisto> vistos_;
  std::map<int, base::ListValue> pines_vistos_;
  // Lo repuesto en cada ventana: una sola vez, para no insistir si no se puede.
  std::set<std::pair<int, std::string>> repuestos_;
};

}  // namespace rumba::sincro::lateral

#endif  // RUMBA_SINCRO_VIGIA_H_
