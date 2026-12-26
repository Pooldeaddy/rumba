// La zona fijada de un espacio: sus webs fijadas y sus carpetas, unas dentro
// de otras, en el orden en que se ven. Como en Arc, las carpetas existen
// aunque estén vacías.
//
// Aquí solo está la estructura, sin nada de la interfaz: ver carpetas.h para
// lo que se hace con ella y docs/carpetas.md para el conjunto.

#ifndef RUMBA_CARPETAS_ARBOL_H_
#define RUMBA_CARPETAS_ARBOL_H_

#include <map>
#include <optional>
#include <string>
#include <vector>

namespace rumba::carpetas {

// Una pestaña (el número de su tabs::TabHandle; en una vista dividida, el de
// la primera) o una carpeta.
struct Clave {
  std::string carpeta;
  int pestana = 0;

  bool es_carpeta() const { return !carpeta.empty(); }
  bool operator==(const Clave&) const = default;
};

struct Nodo {
  Nodo();
  explicit Nodo(Clave clave);
  Nodo(const Nodo&);
  Nodo(Nodo&&);
  Nodo& operator=(const Nodo&);
  Nodo& operator=(Nodo&&);
  ~Nodo();

  Clave clave;
  // Solo en las carpetas.
  std::vector<Nodo> hijos;
};

using Arbol = std::vector<Nodo>;

// Una web fijada, con la carpeta en la que está (vacía: suelta).
struct Fijada {
  int pestana = 0;
  std::string carpeta;
};

// Una carpeta del espacio. `antes` solo cuenta la primera vez que se ve: las
// pestañas fijadas que tenía por delante cuando se guardó, o -1.
struct CarpetaDelArbol {
  std::string id;
  std::string padre;
  int antes = -1;
};

// El árbol con las pestañas y las carpetas que hay ahora. Las pestañas mandan:
// van en el orden dado, y las carpetas con alguna, donde esté la primera. Las
// vacías se quedan junto a lo que tenían delante en `anterior`.
Arbol Rehacer(const Arbol& anterior,
              const std::vector<Fijada>& pestanas,
              const std::vector<CarpetaDelArbol>& carpetas);

// Las pestañas del árbol, en orden.
std::vector<int> Pestanas(const Arbol& arbol);

const Nodo* Encontrar(const Arbol& arbol, const Clave& clave);
// Los hijos de una carpeta, o los de fuera si va vacía. Nulo si no existe.
Arbol* HijosDe(Arbol& arbol, const std::string& carpeta);
std::optional<std::string> PadreDe(const Arbol& arbol, const Clave& clave);

std::optional<Nodo> Quitar(Arbol& arbol, const Clave& clave);
// Lo pone en `padre`, delante de `antes_de` o al final. Si `padre` no existe,
// fuera de las carpetas.
void Poner(Arbol& arbol,
           Nodo nodo,
           const std::string& padre,
           const std::optional<Clave>& antes_de);

// Cada nodo, con su carpeta y lo hondo que está (0: suelto).
struct Plano {
  Clave clave;
  std::string padre;
  int nivel = 0;
};
std::vector<Plano> Aplanar(const Arbol& arbol);

// Una fila del lateral, de arriba abajo, sin contar lo que se arrastra.
struct Fila {
  enum class Tipo {
    kPestana,
    kCarpeta,
    // La línea entre las webs fijadas y las pestañas del día.
    kLinea,
    // Una pestaña del día.
    kDia,
  };
  Tipo tipo = Tipo::kPestana;
  Clave clave;
  std::string padre;
  // Una carpeta cerrada: no se entra en ella sin abrirla.
  bool plegada = false;
  int y = 0;
  int alto = 0;

  int centro() const { return y + alto / 2; }
};

struct Destino {
  // En la zona fijada, o entre las pestañas del día.
  bool fijada = false;
  std::string padre;
  // Lo que queda justo detrás, dentro del mismo sitio.
  std::optional<Clave> antes_de;

  bool operator==(const Destino&) const = default;
};

// Dónde está una web fijada, para poder volver a ponerla ahí. Lo que queda
// detrás no es ninguna de `sin`, que se van con ella. Vacío si no está fijada.
std::optional<Destino> SitioDe(const Arbol& arbol,
                               const Clave& clave,
                               const std::vector<Clave>& sin);

// Dónde cae lo que se arrastra, con su borde de arriba en `arriba`. Entre el
// final de una carpeta y lo siguiente caben varios sitios: cuanto más abajo,
// más afuera. `ahora` es donde ya está, que tira un poco para no parpadear.
Destino ElegirDestino(const std::vector<Fila>& filas,
                      int arriba,
                      const std::optional<Destino>& ahora);

// ¿Está encima de una carpeta cerrada, para meterse en ella al soltar? La
// carpeta se ve en `y_vista`: en su sitio, o más abajo si el hueco de lo que se
// arrastra le queda delante. Desde el lado del hueco se entra pronto, y por el
// otro se sale pronto: así también se puede pasar de largo.
bool EncimaDe(const Fila& carpeta, int y_vista, int arriba);

}  // namespace rumba::carpetas

#endif  // RUMBA_CARPETAS_ARBOL_H_
