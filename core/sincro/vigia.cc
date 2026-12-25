#include "rumba/sincro/vigia.h"

#include <algorithm>
#include <string_view>

#include "base/json/json_reader.h"
#include "base/json/json_writer.h"
#include "base/no_destructor.h"

namespace rumba::sincro::lateral {
namespace {

constexpr int kNivelMaximo = 16;

using Cuenta = std::map<std::string, int>;

struct Rama {
  std::string id;
  std::string nombre;
  int color = -1;
};

std::string Texto(const base::DictValue& dict, std::string_view clave) {
  const std::string* texto = dict.FindString(clave);
  return texto ? *texto : std::string();
}

bool EsCarpeta(const base::DictValue& dict) {
  return dict.FindString("id") != nullptr;
}

bool EsWeb(const std::string& url) {
  return url.starts_with("http://") || url.starts_with("https://");
}

void Contar(const base::ListValue& lista, Cuenta& cuenta, int nivel = 0) {
  for (const base::Value& valor : lista) {
    const base::DictValue* dict = valor.GetIfDict();
    if (!dict) {
      continue;
    }
    if (!EsCarpeta(*dict)) {
      ++cuenta[Texto(*dict, "u")];
    } else if (const base::ListValue* hijos = dict->FindList("h");
               hijos && nivel < kNivelMaximo) {
      Contar(*hijos, cuenta, nivel + 1);
    }
  }
}

// La lista de la carpeta con ese identificador, a cualquier profundidad.
base::ListValue* BuscarCarpeta(base::ListValue& lista, const std::string& id) {
  for (base::Value& valor : lista) {
    base::DictValue* dict = valor.GetIfDict();
    if (!dict || !EsCarpeta(*dict)) {
      continue;
    }
    base::ListValue* hijos = dict->EnsureList("h");
    if (Texto(*dict, "id") == id) {
      return hijos;
    }
    if (base::ListValue* dentro = BuscarCarpeta(*hijos, id)) {
      return dentro;
    }
  }
  return nullptr;
}

// Pone `web` en la carpeta de ese camino, que se crea si no está.
void Colocar(base::ListValue& raiz,
             const std::vector<Rama>& camino,
             base::Value web) {
  base::ListValue* destino = &raiz;
  for (const Rama& rama : camino) {
    if (base::ListValue* suya = BuscarCarpeta(raiz, rama.id)) {
      destino = suya;
      continue;
    }
    base::ListValue* con_nombre = nullptr;
    for (base::Value& valor : *destino) {
      base::DictValue* dict = valor.GetIfDict();
      if (dict && EsCarpeta(*dict) && Texto(*dict, "n") == rama.nombre) {
        con_nombre = dict->EnsureList("h");
        break;
      }
    }
    if (!con_nombre) {
      destino->Append(base::DictValue()
                          .Set("id", rama.id)
                          .Set("n", rama.nombre)
                          .Set("c", rama.color)
                          .Set("h", base::ListValue()));
      con_nombre = destino->back().GetDict().FindList("h");
    }
    destino = con_nombre;
  }
  destino->Append(std::move(web));
}

void UnirRama(base::ListValue& raiz,
              const base::ListValue& otra,
              bool todo,
              Cuenta& cuenta,
              std::vector<Rama>& camino) {
  for (const base::Value& valor : otra) {
    const base::DictValue* dict = valor.GetIfDict();
    if (!dict) {
      continue;
    }
    if (EsCarpeta(*dict)) {
      const base::ListValue* hijos = dict->FindList("h");
      if (hijos && camino.size() < kNivelMaximo) {
        camino.push_back({Texto(*dict, "id"), Texto(*dict, "n"),
                          dict->FindInt("c").value_or(-1)});
        UnirRama(raiz, *hijos, todo, cuenta, camino);
        camino.pop_back();
      }
      continue;
    }
    const std::string url = Texto(*dict, "u");
    if (int& quedan = cuenta[url]; quedan > 0) {
      --quedan;
    } else if (todo || EsWeb(url)) {
      Colocar(raiz, camino, valor.Clone());
    }
  }
}

std::optional<base::DictValue> Leer(const Registro* registro) {
  if (!registro || registro->borrado()) {
    return std::nullopt;
  }
  return base::JSONReader::ReadDict(*registro->valor, base::JSON_PARSE_RFC);
}

const base::ListValue& Lista(const std::optional<base::DictValue>& espacio) {
  static const base::NoDestructor<base::ListValue> vacia;
  const base::ListValue* lista = espacio ? espacio->FindList("f") : nullptr;
  return lista ? *lista : *vacia;
}

std::string Escribir(base::ValueView valor) {
  return base::WriteJson(valor).value_or(std::string());
}

base::ListValue::iterator Encontrar(base::ListValue& lista,
                                    const std::string& url) {
  return std::ranges::find_if(lista, [&](const base::Value& valor) {
    return valor.is_dict() && Texto(valor.GetDict(), "u") == url;
  });
}

bool Tiene(const base::ListValue& lista, const std::string& url) {
  return std::ranges::any_of(lista, [&](const base::Value& valor) {
    return valor.is_dict() && Texto(valor.GetDict(), "u") == url;
  });
}

// Las webs de `lista` que no están en `otra`.
std::vector<const base::DictValue*> DeMas(const base::ListValue& lista,
                                          const base::ListValue& otra) {
  Cuenta cuenta;
  Contar(otra, cuenta);
  std::vector<const base::DictValue*> de_mas;
  for (const base::Value& valor : lista) {
    if (!valor.is_dict()) {
      continue;
    }
    if (int& quedan = cuenta[Texto(valor.GetDict(), "u")]; quedan > 0) {
      --quedan;
    } else {
      de_mas.push_back(&valor.GetDict());
    }
  }
  return de_mas;
}

}  // namespace

Retrato::Retrato() = default;
Retrato::Retrato(Retrato&&) = default;
Retrato& Retrato::operator=(Retrato&&) = default;
Retrato::~Retrato() = default;

Plan::Plan() = default;
Plan::Plan(Plan&&) = default;
Plan& Plan::operator=(Plan&&) = default;
Plan::~Plan() = default;

bool FaltaAlgo(const base::ListValue& aqui, const base::ListValue& guardada) {
  Cuenta suyas;
  Contar(aqui, suyas);
  Cuenta todas;
  Contar(guardada, todas);
  return std::ranges::any_of(todas, [&](const auto& web) {
    return EsWeb(web.first) && web.second > suyas[web.first];
  });
}

base::ListValue Unir(const base::ListValue& lista,
                     const base::ListValue& otra,
                     bool todo) {
  base::ListValue unida = lista.Clone();
  Cuenta cuenta;
  Contar(lista, cuenta);
  std::vector<Rama> camino;
  UnirRama(unida, otra, todo, cuenta, camino);
  return unida;
}

bool TieneWebs(const base::ListValue& lista) {
  Cuenta cuenta;
  Contar(lista, cuenta);
  return !cuenta.empty();
}

Vigia::Vigia() = default;
Vigia::~Vigia() = default;

Plan Vigia::Revisar(const Almacen& almacen, const Retrato& retrato) {
  Plan plan;
  if (retrato.ventanas.empty()) {
    return plan;
  }
  RevisarEspacios(almacen, retrato, plan);
  RevisarPines(almacen, retrato, plan);
  return plan;
}

void Vigia::RevisarEspacios(const Almacen& almacen,
                            const Retrato& retrato,
                            Plan& plan) {
  std::map<std::string, EspacioVisto> ahora;
  for (const auto& [id, visto] : retrato.espacios) {
    const auto antes = vistos_.find(id);
    // Seguía a la vista en su ventana: lo que haya cambiado lo ha cambiado la
    // persona. Si no, acaba de aparecer, y puede venir incompleto.
    const bool seguido =
        antes != vistos_.end() && antes->second.ventana == visto.ventana;
    ahora[id] = visto;
    if (seguido) {
      if (antes->second.valor != visto.valor) {
        plan.publicar.push_back({kTipoEspacio, id, visto.valor});
      }
      continue;
    }
    const std::optional<base::DictValue> guardado = Leer(almacen.Buscar(
        kTipoEspacio, id));
    std::optional<base::DictValue> suyo =
        base::JSONReader::ReadDict(visto.valor, base::JSON_PARSE_RFC);
    if (!guardado || !suyo || !FaltaAlgo(Lista(suyo), Lista(guardado)) ||
        !repuestos_.emplace(visto.ventana, id).second) {
      plan.publicar.push_back({kTipoEspacio, id, visto.valor});
      continue;
    }
    // Le faltan webs que están guardadas: se le ponen.
    base::DictValue completo =
        visto.adoptado ? guardado->Clone() : suyo->Clone();
    completo.Set("f", Unir(Lista(suyo), Lista(guardado)));
    const std::string texto = Escribir(completo);
    plan.publicar.push_back({kTipoEspacio, id, texto});
    plan.poner.push_back({kTipoEspacio, id, texto});
  }

  // Los que ya no están. Borrado, solo si su ventana sigue abierta.
  for (const auto& [id, antes] : vistos_) {
    if (!retrato.espacios.contains(id) &&
        std::ranges::contains(retrato.ventanas, antes.ventana)) {
      plan.borrar.push_back(id);
    }
  }

  // Ninguno de los guardados sigue a la vista: se ha abierto una ventana en
  // blanco en su lugar. Se reponen todos.
  bool alguno = false;
  std::vector<const Registro*> ausentes;
  for (const Registro* registro : almacen.DeTipo(kTipoEspacio)) {
    if (registro->borrado()) {
      continue;
    }
    const auto visto = retrato.espacios.find(registro->id);
    if (visto == retrato.espacios.end()) {
      if (!std::ranges::contains(plan.borrar, registro->id)) {
        ausentes.push_back(registro);
      }
    } else if (!visto->second.adoptado) {
      alguno = true;
    }
  }
  if (!alguno && plan.borrar.empty()) {
    for (const Registro* registro : ausentes) {
      if (TieneWebs(Lista(Leer(registro))) &&
          repuestos_.emplace(retrato.ventanas.front(), registro->id).second) {
        plan.poner.push_back({kTipoEspacio, registro->id, *registro->valor});
      }
    }
  }
  vistos_ = std::move(ahora);
}

void Vigia::RevisarPines(const Almacen& almacen,
                         const Retrato& retrato,
                         Plan& plan) {
  static const base::NoDestructor<base::ListValue> ninguno;
  const auto de_ventana = [&](int ventana) -> const base::ListValue& {
    const auto suyos = retrato.pines.find(ventana);
    return suyos == retrato.pines.end() ? *ninguno : suyos->second;
  };

  const Registro* registro = almacen.Buscar(kTipoFavoritos, kIdFavoritos);
  std::optional<base::ListValue> guardados;
  if (registro && !registro->borrado()) {
    guardados =
        base::JSONReader::ReadList(*registro->valor, base::JSON_PARSE_RFC);
  }
  base::ListValue pines = guardados ? guardados->Clone() : base::ListValue();

  // Si ha aparecido en una ventana que no lo tenía: se ha llevado allí.
  const auto mudado = [&](const std::string& url) {
    return std::ranges::any_of(retrato.ventanas, [&](int ventana) {
      const auto vistos = pines_vistos_.find(ventana);
      return Tiene(de_ventana(ventana), url) &&
             (vistos == pines_vistos_.end() || !Tiene(vistos->second, url));
    });
  };

  // Cada ventana tiene los suyos: a los guardados se les hace el cambio que se
  // ha hecho en ella, no se les pone su lista encima.
  const int primera = retrato.ventanas.front();
  for (int ventana : retrato.ventanas) {
    const base::ListValue& ahora = de_ventana(ventana);
    const auto vistos = pines_vistos_.find(ventana);
    const bool nueva = vistos == pines_vistos_.end();
    if (nueva ? ventana != primera : vistos->second == ahora) {
      continue;
    }
    if (nueva) {
      for (const base::DictValue* web : DeMas(ahora, pines)) {
        pines.Append(web->Clone());
      }
    } else {
      for (const base::DictValue* web : DeMas(vistos->second, ahora)) {
        const std::string url = Texto(*web, "u");
        const auto sitio = Encontrar(pines, url);
        if (sitio != pines.end() && !mudado(url)) {
          pines.erase(sitio);
        }
      }
      for (const base::DictValue* web : DeMas(ahora, vistos->second)) {
        if (Encontrar(pines, Texto(*web, "u")) == pines.end()) {
          pines.Append(web->Clone());
        }
      }
      // Los que siguen pueden haber cambiado de nombre.
      for (const base::Value& web : ahora) {
        const auto sitio = Encontrar(pines, Texto(web.GetDict(), "u"));
        if (sitio != pines.end()) {
          *sitio = web.Clone();
        }
      }
    }
    if (DeMas(ahora, pines).empty() && DeMas(pines, ahora).empty()) {
      pines = ahora.Clone();  // Los mismos: en su orden.
    }
  }

  // Los que no se ven en ninguna ventana y nadie ha quitado, a la primera.
  base::ListValue completos = de_ventana(primera).Clone();
  bool faltan = false;
  for (const base::Value& web : pines) {
    const std::string url =
        web.is_dict() ? Texto(web.GetDict(), "u") : std::string();
    const bool a_la_vista =
        std::ranges::any_of(retrato.ventanas, [&](int ventana) {
          return Tiene(de_ventana(ventana), url);
        });
    if (!a_la_vista && EsWeb(url) &&
        repuestos_.emplace(primera, url).second) {
      completos.Append(web.Clone());
      faltan = true;
    }
  }
  if (faltan) {
    // Si no tenía ninguno, en el orden guardado, que es el de `pines`.
    plan.poner.push_back({kTipoFavoritos, kIdFavoritos, Escribir(completos)});
  }
  if (guardados ? *guardados != pines : !pines.empty()) {
    plan.publicar.push_back({kTipoFavoritos, kIdFavoritos, Escribir(pines)});
  }

  pines_vistos_.clear();
  for (int ventana : retrato.ventanas) {
    pines_vistos_[ventana] = de_ventana(ventana).Clone();
  }
}

void Vigia::TrasPoner(const Almacen& almacen,
                      const Retrato& retrato,
                      const Claves& claves) {
  for (const auto& [tipo, id] : claves) {
    const Registro* const registro = almacen.Buscar(tipo, id);
    if (tipo == kTipoEspacio) {
      const auto visto = retrato.espacios.find(id);
      vistos_.erase(id);
      if (visto == retrato.espacios.end()) {
        continue;
      }
      const std::optional<base::DictValue> suyo = base::JSONReader::ReadDict(
          visto->second.valor, base::JSON_PARSE_RFC);
      if (!FaltaAlgo(Lista(Leer(registro)), Lista(suyo))) {
        vistos_[id] = visto->second;
      }
    } else if (tipo == kTipoFavoritos) {
      std::optional<base::ListValue> guardados;
      if (registro && !registro->borrado()) {
        guardados =
            base::JSONReader::ReadList(*registro->valor, base::JSON_PARSE_RFC);
      }
      pines_vistos_.clear();
      for (const auto& [ventana, pines] : retrato.pines) {
        if (!guardados || retrato.ventanas.empty() ||
            ventana != retrato.ventanas.front() ||
            !FaltaAlgo(*guardados, pines)) {
          pines_vistos_[ventana] = pines.Clone();
        }
      }
    }
  }
}

void Vigia::Olvidar() {
  vistos_.clear();
  pines_vistos_.clear();
  repuestos_.clear();
}

}  // namespace rumba::sincro::lateral
