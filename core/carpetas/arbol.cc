#include "rumba/carpetas/arbol.h"

#include <algorithm>
#include <cmath>
#include <cstdlib>
#include <iterator>
#include <optional>
#include <set>
#include <utility>

#include "base/containers/adapters.h"
#include "base/memory/raw_ref.h"

namespace rumba::carpetas {
namespace {

// Cuánto hay que pasarse de la línea para dejar de estar fijada.
constexpr int kMargenLinea = 8;

Arbol::iterator Buscar(Arbol& hermanos, const Clave& clave) {
  return std::ranges::find(hermanos, clave, &Nodo::clave);
}

void Recorrer(const Arbol& arbol,
              const std::string& padre,
              int nivel,
              std::vector<Plano>& lista) {
  for (const Nodo& nodo : arbol) {
    lista.push_back({nodo.clave, padre, nivel});
    Recorrer(nodo.hijos, nodo.clave.carpeta, nivel + 1, lista);
  }
}

// Construye el árbol de Rehacer(), carpeta a carpeta.
class Constructor {
 public:
  Constructor(const Arbol& anterior,
              const std::vector<Fijada>& pestanas,
              const std::vector<CarpetaDelArbol>& carpetas)
      : anterior_(anterior), pestanas_(pestanas) {
    for (const CarpetaDelArbol& carpeta : carpetas) {
      padres_[carpeta.id] = carpeta.padre;
    }
    // Una carpeta cuyo padre no está, o que acabaría dentro de sí misma, va
    // fuera de las demás.
    for (auto& [id, padre] : padres_) {
      std::set<std::string> vistas = {id};
      for (std::string actual = padre; !actual.empty();) {
        const auto it = padres_.find(actual);
        if (it == padres_.end() || !vistas.insert(actual).second) {
          padre.clear();
          break;
        }
        actual = it->second;
      }
    }
    for (const CarpetaDelArbol& carpeta : carpetas) {
      hijas_[padres_[carpeta.id]].push_back(carpeta);
    }
    for (size_t i = 0; i < pestanas.size(); ++i) {
      const std::string& carpeta = pestanas[i].carpeta;
      sueltas_[padres_.contains(carpeta) ? carpeta : std::string()].push_back(
          static_cast<int>(i));
    }
  }

  Arbol Hacer(const std::string& carpeta) {
    struct Hermano {
      Nodo nodo;
      // Puesto de su primera pestaña en la tira, o -1 si no tiene ninguna.
      int puesto = -1;
    };
    std::vector<Hermano> hermanos;
    std::vector<std::pair<Hermano, int>> vacias;
    for (int indice : sueltas_[carpeta]) {
      hermanos.push_back(
          {Nodo(Clave{.pestana = (*pestanas_)[indice].pestana}), indice});
    }
    for (const CarpetaDelArbol& hija : hijas_[carpeta]) {
      Hermano hermano{Nodo(Clave{.carpeta = hija.id})};
      hermano.nodo.hijos = Hacer(hija.id);
      hermano.puesto = Primera(hermano.nodo);
      if (hermano.puesto >= 0) {
        hermanos.push_back(std::move(hermano));
      } else {
        vacias.emplace_back(std::move(hermano), hija.antes);
      }
    }
    std::ranges::stable_sort(hermanos, {}, &Hermano::puesto);

    // Las vacías, en el orden que tenían.
    Arbol copia = *anterior_;
    const Arbol* const antes = HijosDe(copia, carpeta);
    auto puesto_antes = [&](const Clave& clave) -> int {
      if (!antes) {
        return -1;
      }
      const auto it = std::ranges::find(*antes, clave, &Nodo::clave);
      return it != antes->end() ? static_cast<int>(it - antes->begin()) : -1;
    };
    std::ranges::stable_sort(vacias, [&](const auto& a, const auto& b) {
      const int pa = puesto_antes(a.first.nodo.clave);
      const int pb = puesto_antes(b.first.nodo.clave);
      return pa >= 0 && (pb < 0 || pa < pb);
    });
    for (auto& [vacia, hint] : vacias) {
      auto sitio = hermanos.end();
      const int puesto = puesto_antes(vacia.nodo.clave);
      if (puesto >= 0) {
        // Detrás de lo más cercano que tenía delante y sigue aquí.
        sitio = hermanos.begin();
        for (int i = puesto - 1; i >= 0; --i) {
          const auto it =
              std::ranges::find(hermanos, (*antes)[i].clave,
                                [](const Hermano& h) { return h.nodo.clave; });
          if (it != hermanos.end()) {
            sitio = std::next(it);
            break;
          }
        }
      } else if (hint >= 0) {
        sitio = std::ranges::find_if(
            hermanos, [&](const Hermano& h) { return h.puesto >= hint; });
      }
      hermanos.insert(sitio, std::move(vacia));
    }

    Arbol arbol;
    for (Hermano& hermano : hermanos) {
      arbol.push_back(std::move(hermano.nodo));
    }
    return arbol;
  }

 private:
  // El menor puesto de las pestañas de un nodo: el árbol aún no está en orden.
  int Primera(const Nodo& nodo) const {
    if (!nodo.clave.es_carpeta()) {
      const auto it = std::ranges::find(*pestanas_, nodo.clave.pestana,
                                        &Fijada::pestana);
      return it != pestanas_->end() ? static_cast<int>(it - pestanas_->begin())
                                   : -1;
    }
    int menor = -1;
    for (const Nodo& hijo : nodo.hijos) {
      const int puesto = Primera(hijo);
      if (puesto >= 0 && (menor < 0 || puesto < menor)) {
        menor = puesto;
      }
    }
    return menor;
  }

  const raw_ref<const Arbol> anterior_;
  const raw_ref<const std::vector<Fijada>> pestanas_;
  std::map<std::string, std::string> padres_;
  std::map<std::string, std::vector<CarpetaDelArbol>> hijas_;
  std::map<std::string, std::vector<int>> sueltas_;
};

}  // namespace

Nodo::Nodo() = default;
Nodo::Nodo(Clave clave) : clave(std::move(clave)) {}
Nodo::Nodo(const Nodo&) = default;
Nodo::Nodo(Nodo&&) = default;
Nodo& Nodo::operator=(const Nodo&) = default;
Nodo& Nodo::operator=(Nodo&&) = default;
Nodo::~Nodo() = default;

Arbol Rehacer(const Arbol& anterior,
              const std::vector<Fijada>& pestanas,
              const std::vector<CarpetaDelArbol>& carpetas) {
  return Constructor(anterior, pestanas, carpetas).Hacer(std::string());
}

std::vector<int> Pestanas(const Arbol& arbol) {
  std::vector<int> lista;
  for (const Plano& plano : Aplanar(arbol)) {
    if (!plano.clave.es_carpeta()) {
      lista.push_back(plano.clave.pestana);
    }
  }
  return lista;
}

const Nodo* Encontrar(const Arbol& arbol, const Clave& clave) {
  for (const Nodo& nodo : arbol) {
    if (nodo.clave == clave) {
      return &nodo;
    }
    if (const Nodo* dentro = Encontrar(nodo.hijos, clave)) {
      return dentro;
    }
  }
  return nullptr;
}

Arbol* HijosDe(Arbol& arbol, const std::string& carpeta) {
  if (carpeta.empty()) {
    return &arbol;
  }
  for (Nodo& nodo : arbol) {
    if (nodo.clave.carpeta == carpeta) {
      return &nodo.hijos;
    }
    if (Arbol* dentro = nodo.clave.es_carpeta() ? HijosDe(nodo.hijos, carpeta)
                                                : nullptr) {
      return dentro;
    }
  }
  return nullptr;
}

std::optional<std::string> PadreDe(const Arbol& arbol, const Clave& clave) {
  for (const Plano& plano : Aplanar(arbol)) {
    if (plano.clave == clave) {
      return plano.padre;
    }
  }
  return std::nullopt;
}

std::optional<Nodo> Quitar(Arbol& arbol, const Clave& clave) {
  const auto it = Buscar(arbol, clave);
  if (it != arbol.end()) {
    Nodo nodo = std::move(*it);
    arbol.erase(it);
    return nodo;
  }
  for (Nodo& nodo : arbol) {
    if (std::optional<Nodo> quitado = Quitar(nodo.hijos, clave)) {
      return quitado;
    }
  }
  return std::nullopt;
}

void Poner(Arbol& arbol,
           Nodo nodo,
           const std::string& padre,
           const std::optional<Clave>& antes_de) {
  Arbol* hermanos = HijosDe(arbol, padre);
  if (!hermanos) {
    hermanos = &arbol;
  }
  hermanos->insert(antes_de ? Buscar(*hermanos, *antes_de) : hermanos->end(),
                   std::move(nodo));
}

std::vector<Plano> Aplanar(const Arbol& arbol) {
  std::vector<Plano> lista;
  Recorrer(arbol, std::string(), 0, lista);
  return lista;
}

std::optional<Destino> SitioDe(const Arbol& arbol,
                               const Clave& clave,
                               const std::vector<Clave>& sin) {
  const std::optional<std::string> padre = PadreDe(arbol, clave);
  if (!padre) {
    return std::nullopt;
  }
  Destino sitio{.fijada = true, .padre = *padre};
  const Nodo* const carpeta =
      padre->empty() ? nullptr : Encontrar(arbol, {.carpeta = *padre});
  const Arbol& hermanos = carpeta ? carpeta->hijos : arbol;
  auto it = std::ranges::find(hermanos, clave, &Nodo::clave);
  while (it != hermanos.end() &&
         (it->clave == clave || std::ranges::contains(sin, it->clave))) {
    ++it;
  }
  if (it != hermanos.end()) {
    sitio.antes_de = it->clave;
  }
  return sitio;
}

Destino ElegirDestino(const std::vector<Fila>& filas,
                      int arriba,
                      const std::optional<Destino>& ahora) {
  // Dónde se pasa una fila: en el centro, con dos ayudas para que quepan los
  // niveles de las carpetas. En una abierta se entra antes y, desde las fijadas,
  // la línea se cruza algo después.
  auto paso = [&](const Fila& fila) {
    if (fila.tipo == Fila::Tipo::kCarpeta && !fila.plegada) {
      return fila.y + fila.alto / 4;
    }
    if (fila.tipo == Fila::Tipo::kLinea && ahora && ahora->fijada) {
      return fila.y + fila.alto + kMargenLinea;
    }
    return fila.centro();
  };

  // El hueco: delante de la primera fila que no se ha pasado.
  const auto siguiente = std::ranges::find_if(
      filas, [&](const Fila& fila) { return arriba < paso(fila); });
  const Fila* const despues =
      siguiente != filas.end() ? &*siguiente : nullptr;
  const Fila* const antes =
      siguiente != filas.begin() ? &*std::prev(siguiente) : nullptr;

  if ((antes && (antes->tipo == Fila::Tipo::kLinea ||
                 antes->tipo == Fila::Tipo::kDia)) ||
      (despues && despues->tipo == Fila::Tipo::kDia)) {
    Destino destino;
    if (despues) {
      destino.antes_de = despues->clave;
    }
    return destino;
  }
  const bool hay_fijada_detras =
      despues && despues->tipo != Fila::Tipo::kLinea;
  auto en = [&](const std::string& padre) {
    Destino destino{.fijada = true, .padre = padre};
    if (hay_fijada_detras && despues->padre == padre) {
      destino.antes_de = despues->clave;
    }
    return destino;
  };
  if (!antes) {
    return en(std::string());
  }

  // Los sitios posibles, de dentro afuera, hasta donde está lo de detrás.
  auto carpeta = [&](const std::string& id) -> const Fila* {
    const auto it = std::ranges::find_if(filas, [&](const Fila& fila) {
      return fila.tipo == Fila::Tipo::kCarpeta && fila.clave.carpeta == id;
    });
    return it != filas.end() ? &*it : nullptr;
  };
  const std::string tope = hay_fijada_detras ? despues->padre : std::string();
  std::vector<std::string> sitios;
  std::string actual = antes->tipo == Fila::Tipo::kCarpeta && !antes->plegada
                           ? antes->clave.carpeta
                           : antes->padre;
  while (true) {
    const Fila* const suya = actual.empty() ? nullptr : carpeta(actual);
    // En una cerrada solo se ve su pestaña activa: ahí no se suelta.
    if (actual == tope || !suya || !suya->plegada) {
      sitios.push_back(actual);
    }
    if (actual == tope || !suya) {
      break;
    }
    actual = suya->padre;
  }

  const int recorrido = std::max(
      1, (despues ? paso(*despues) : antes->y + antes->alto * 3 / 2) -
             paso(*antes));
  const double punto =
      static_cast<double>(std::clamp(arriba - paso(*antes), 0, recorrido)) *
      sitios.size() / recorrido;
  if (ahora && ahora->fijada) {
    const auto mismo = std::ranges::find(sitios, ahora->padre);
    // Para cambiar hay que pasarse bastante de la mitad.
    if (mismo != sitios.end() &&
        std::abs(punto - (mismo - sitios.begin()) - 0.5) < 0.9) {
      return en(*mismo);
    }
  }
  return en(sitios[std::min<size_t>(static_cast<size_t>(punto),
                                    sitios.size() - 1)]);
}

bool EncimaDe(const Fila& carpeta, int y_vista, int arriba) {
  const int cerca = carpeta.alto / 2;
  const int lejos = carpeta.alto / 4;
  const int hay = arriba - y_vista;
  return y_vista > carpeta.y + cerca ? hay >= -cerca && hay <= lejos
                                     : hay >= -lejos && hay <= cerca;
}

}  // namespace rumba::carpetas
