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

#include "base/time/time.h"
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

// Lo de dos espacios que son el mismo, sin repetir webs ni perder los nombres
// que se les hayan puesto.
base::ListValue UnirEspacios(const base::ListValue& uno,
                             const base::ListValue& otro);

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
  std::string valor;  // Vacío: hay que quitarlo.
};

struct Plan {
  Plan();
  Plan(Plan&&);
  Plan& operator=(Plan&&);
  ~Plan();

  std::vector<Registro> mandar;  // Ya apuntado en el almacén.
  std::vector<Cambio> poner;     // En las ventanas de este equipo.
  // Falta algo que quizá se ha borrado: hay que volver a mirar pronto.
  bool en_duda = false;
};

// Lo que tiene que durar una ausencia para darla por un borrado.
inline constexpr base::TimeDelta kDuda = base::Seconds(3);

using Claves = std::set<std::pair<std::string, std::string>>;

class Vigia {
 public:
  Vigia();
  Vigia(const Vigia&) = delete;
  Vigia& operator=(const Vigia&) = delete;
  ~Vigia();

  // Apunta en el almacén lo que ha cambiado en las ventanas desde la última
  // vez, y dice qué hay que mandar y qué reponer. Va siempre antes de aplicar
  // lo que llega: así un cambio de aquí nunca se pierde. Con `revivir` (recién
  // unido a una cadena) lo de aquí se queda aunque otro lo borrara.
  Plan Revisar(Almacen& almacen,
               const Retrato& retrato,
               base::Time ahora,
               bool revivir = false);

  // `claves` se acaban de poner en las ventanas: lo que se ve ahora no es un
  // cambio de la persona.
  void TrasPoner(const Retrato& retrato, const Claves& claves);

  void Olvidar();

  // Lo último que se vio, para guardarlo con el almacén: al abrir Rumba dice
  // qué se cambió aquí y qué ha llegado de fuera.
  base::DictValue AValor() const;
  void CargarDeValor(const base::DictValue& valor);

 private:
  void RevisarEspacios(Almacen& almacen,
                       const Retrato& retrato,
                       base::Time ahora,
                       bool revivir,
                       Plan& plan);
  // Dos espacios guardados con el mismo nombre y color son el mismo.
  void UnirIguales(Almacen& almacen,
                   const Retrato& retrato,
                   base::Time ahora,
                   Plan& plan);
  void RevisarPines(Almacen& almacen,
                    const Retrato& retrato,
                    base::Time ahora,
                    Plan& plan);
  // Verdadero la primera vez, y hasta que la ausencia dure lo bastante.
  bool EnDuda(const std::string& que, base::Time ahora, Plan& plan);

  std::map<std::string, EspacioVisto> vistos_;
  // `vistos_` viene de la última vez que Rumba estuvo abierta.
  bool de_antes_ = false;
  std::map<int, base::ListValue> pines_vistos_;
  // Los pines que se vieron la última vez que Rumba estuvo abierta.
  std::optional<base::ListValue> pines_de_antes_;
  std::map<std::string, base::Time> dudas_;
  // Lo repuesto en cada ventana: una sola vez, para no insistir si no se puede.
  std::set<std::pair<int, std::string>> repuestos_;
};

}  // namespace rumba::sincro::lateral

#endif  // RUMBA_SINCRO_VIGIA_H_
