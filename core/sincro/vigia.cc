#include "rumba/sincro/vigia.h"

#include <algorithm>
#include <iterator>
#include <string_view>

#include "base/json/json_reader.h"
#include "base/json/json_writer.h"
#include "base/no_destructor.h"
#include "base/strings/string_number_conversions.h"
#include "rumba/sincro/mezcla.h"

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

void Aplanar(const base::ListValue& lista,
             std::vector<const base::DictValue*>& webs,
             int nivel = 0) {
  for (const base::Value& valor : lista) {
    const base::DictValue* dict = valor.GetIfDict();
    if (!dict) {
      continue;
    }
    if (!EsCarpeta(*dict)) {
      webs.push_back(dict);
    } else if (const base::ListValue* hijos = dict->FindList("h");
               hijos && nivel < kNivelMaximo) {
      Aplanar(*hijos, webs, nivel + 1);
    }
  }
}

// La pareja de cada web de `lista` en `otra`, o nada. De las que tienen la misma
// dirección, primero las que se llaman igual.
std::map<const base::DictValue*, const base::DictValue*> Parejas(
    const base::ListValue& lista,
    const base::ListValue& otra) {
  std::vector<const base::DictValue*> webs;
  Aplanar(lista, webs);
  std::vector<const base::DictValue*> libres;
  Aplanar(otra, libres);
  std::map<const base::DictValue*, const base::DictValue*> parejas;
  for (const bool con_nombre : {true, false}) {
    for (const base::DictValue* web : webs) {
      if (parejas.contains(web)) {
        continue;
      }
      const auto suya =
          std::ranges::find_if(libres, [&](const base::DictValue* libre) {
            return Texto(*libre, "u") == Texto(*web, "u") &&
                   (!con_nombre || Texto(*libre, "n") == Texto(*web, "n"));
          });
      if (suya != libres.end()) {
        parejas[web] = *suya;
        libres.erase(suya);
      }
    }
  }
  return parejas;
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
              const std::map<const base::DictValue*, const base::DictValue*>&
                  estan,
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
        UnirRama(raiz, *hijos, todo, estan, camino);
        camino.pop_back();
      }
      continue;
    }
    if (!estan.contains(dict) && (todo || EsWeb(Texto(*dict, "u")))) {
      Colocar(raiz, camino, valor.Clone());
    }
  }
}

// Lo que hay en un espacio.
base::ListValue LeerLista(const std::string& espacio) {
  std::optional<base::DictValue> dict =
      base::JSONReader::ReadDict(espacio, base::JSON_PARSE_RFC);
  base::ListValue* const lista = dict ? dict->FindList("f") : nullptr;
  return lista ? std::move(*lista) : base::ListValue();
}

// El mismo contenido, sin mirar en qué orden van los espacios.
bool Iguales(const std::string& uno, const std::string& otro) {
  std::optional<base::DictValue> a =
      base::JSONReader::ReadDict(uno, base::JSON_PARSE_RFC);
  std::optional<base::DictValue> b =
      base::JSONReader::ReadDict(otro, base::JSON_PARSE_RFC);
  if (!a || !b) {
    return uno == otro;
  }
  a->Remove("o");
  b->Remove("o");
  return *a == *b;
}

// Había varias cosas y de golpe no queda ninguna.
bool Vaciado(const base::ListValue& antes, const base::ListValue& ahora) {
  if (!ahora.empty() || antes.empty()) {
    return false;
  }
  Cuenta cuenta;
  Contar(antes, cuenta);
  return antes.size() + cuenta.size() > 2;
}

std::string Escribir(base::ValueView valor) {
  return base::WriteJson(valor).value_or(std::string());
}

// La que se llame igual o, si no hay, otra con esa dirección.
base::ListValue::iterator Encontrar(base::ListValue& lista,
                                    const base::DictValue& web) {
  const auto igual = [&](const base::Value& valor, bool con_nombre) {
    return valor.is_dict() &&
           Texto(valor.GetDict(), "u") == Texto(web, "u") &&
           (!con_nombre || Texto(valor.GetDict(), "n") == Texto(web, "n"));
  };
  const auto con_nombre = std::ranges::find_if(
      lista, [&](const base::Value& valor) { return igual(valor, true); });
  return con_nombre != lista.end()
             ? con_nombre
             : std::ranges::find_if(lista, [&](const base::Value& valor) {
                 return igual(valor, false);
               });
}

int CuantasCon(const base::ListValue& lista, const std::string& url) {
  Cuenta cuenta;
  Contar(lista, cuenta);
  return cuenta[url];
}

// Si ya hay una con esa dirección y ese nombre, nada. Si no, se le pone a una
// que no tenga nombre.
bool PonerNombreEn(base::ListValue& lista,
                   const base::DictValue& web,
                   bool solo_mirar) {
  for (base::Value& valor : lista) {
    base::DictValue* dict = valor.GetIfDict();
    if (!dict) {
      continue;
    }
    if (EsCarpeta(*dict)) {
      if (PonerNombreEn(*dict->EnsureList("h"), web, solo_mirar)) {
        return true;
      }
    } else if (Texto(*dict, "u") == Texto(web, "u")) {
      if (Texto(*dict, "n") == Texto(web, "n")) {
        return true;
      }
      if (!solo_mirar && Texto(*dict, "n").empty()) {
        dict->Set("n", Texto(web, "n"));
        return true;
      }
    }
  }
  return false;
}

bool Tiene(const base::ListValue& lista, const std::string& url) {
  return std::ranges::any_of(lista, [&](const base::Value& valor) {
    return valor.is_dict() && Texto(valor.GetDict(), "u") == url;
  });
}

// Las webs de `lista` que no están en `otra`.
std::vector<const base::DictValue*> DeMas(const base::ListValue& lista,
                                          const base::ListValue& otra) {
  const auto parejas = Parejas(lista, otra);
  std::vector<const base::DictValue*> de_mas;
  for (const base::Value& valor : lista) {
    if (valor.is_dict() && !parejas.contains(&valor.GetDict())) {
      de_mas.push_back(&valor.GetDict());
    }
  }
  return de_mas;
}

// Las direcciones, en orden.
std::vector<std::string> Direcciones(const base::ListValue& lista) {
  std::vector<std::string> urls;
  for (const base::Value& valor : lista) {
    if (valor.is_dict()) {
      urls.push_back(Texto(valor.GetDict(), "u"));
    }
  }
  return urls;
}

// Lleva a `pines` los nombres y títulos que han cambiado de `antes` a `ahora`,
// y nada más: los demás pueden haber cambiado en otro equipo.
void PonerLoCambiado(base::ListValue& pines,
                     const base::ListValue& antes,
                     const base::ListValue& ahora) {
  std::vector<std::pair<base::DictValue*, const base::DictValue*>> cambios;
  std::set<const base::DictValue*> usados;
  const auto parejas = Parejas(antes, ahora);
  for (const base::Value& valor : antes) {
    const auto suya = parejas.find(valor.GetIfDict());
    if (suya == parejas.end() || *suya->first == *suya->second) {
      continue;
    }
    // El guardado que se llamaba como este antes o, si no, otro igual.
    base::DictValue* pin = nullptr;
    for (const bool con_nombre : {true, false}) {
      for (base::Value& guardado : pines) {
        base::DictValue* dict = guardado.GetIfDict();
        if (!pin && dict && !usados.contains(dict) &&
            Texto(*dict, "u") == Texto(*suya->first, "u") &&
            (!con_nombre || Texto(*dict, "n") == Texto(*suya->first, "n"))) {
          pin = dict;
        }
      }
    }
    if (pin) {
      usados.insert(pin);
      cambios.emplace_back(pin, suya->second);
    }
  }
  for (const auto& [pin, web] : cambios) {
    const base::DictValue* previa = nullptr;
    for (const auto& [de, a] : parejas) {
      if (a == web) {
        previa = de;
      }
    }
    if (Texto(*previa, "t") != Texto(*web, "t")) {
      pin->Set("t", Texto(*web, "t"));
    }
    if (Texto(*previa, "n") == Texto(*web, "n")) {
      continue;
    }
    if (Texto(*web, "n").empty()) {
      pin->Remove("n");
    } else {
      pin->Set("n", Texto(*web, "n"));
    }
  }
}

// `pines` en el orden de `orden`, que tiene las mismas webs.
base::ListValue EnOrden(const base::ListValue& pines,
                        const base::ListValue& orden) {
  const auto parejas = Parejas(orden, pines);
  base::ListValue lista;
  for (const base::Value& valor : orden) {
    if (const auto suya = parejas.find(valor.GetIfDict());
        suya != parejas.end()) {
      lista.Append(suya->second->Clone());
    }
  }
  return lista;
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
  std::vector<Rama> camino;
  UnirRama(unida, otra, todo, Parejas(otra, lista), camino);
  return unida;
}

base::ListValue UnirEspacios(const base::ListValue& uno,
                             const base::ListValue& otro) {
  base::ListValue unida = Unir(uno, otro, /*todo=*/true);
  std::vector<const base::DictValue*> webs;
  Aplanar(otro, webs);
  for (const base::DictValue* web : webs) {
    if (!Texto(*web, "n").empty() &&
        !PonerNombreEn(unida, *web, /*solo_mirar=*/true) &&
        !PonerNombreEn(unida, *web, /*solo_mirar=*/false)) {
      unida.Append(web->Clone());
    }
  }
  return unida;
}

bool TieneWebs(const base::ListValue& lista) {
  Cuenta cuenta;
  Contar(lista, cuenta);
  return !cuenta.empty();
}

Vigia::Vigia() = default;
Vigia::~Vigia() = default;

Plan Vigia::Revisar(Almacen& almacen,
                    const Retrato& retrato,
                    base::Time ahora,
                    bool revivir) {
  Plan plan;
  if (retrato.ventanas.empty()) {
    return plan;
  }
  RevisarEspacios(almacen, retrato, ahora, revivir, plan);
  UnirIguales(almacen, retrato, ahora, plan);
  RevisarPines(almacen, retrato, ahora, plan);
  return plan;
}

bool Vigia::EnDuda(const std::string& que, base::Time ahora, Plan& plan) {
  const auto [duda, nueva] = dudas_.emplace(que, ahora);
  // Si el reloj va para atrás, se vuelve a empezar.
  if (nueva || ahora < duda->second) {
    duda->second = ahora;
  } else if (ahora - duda->second >= kDuda) {
    dudas_.erase(duda);
    return false;
  }
  plan.en_duda = true;
  return true;
}

void Vigia::RevisarEspacios(Almacen& almacen,
                            const Retrato& retrato,
                            base::Time ahora,
                            bool revivir,
                            Plan& plan) {
  std::map<std::string, EspacioVisto> vistos;
  const auto apuntar = [&](const std::string& id,
                           const mezcla::Cambios& cambios) {
    if (std::optional<Registro> registro = almacen.Cambiar(
            kTipoEspacio, id,
            mezcla::Anotar(almacen.Buscar(kTipoEspacio, id), cambios,
                           almacen.Proxima(), ahora))) {
      plan.mandar.push_back(std::move(*registro));
    }
  };
  for (const auto& [id, visto] : retrato.espacios) {
    const auto antes = vistos_.find(id);
    // Seguía a la vista en su ventana: lo que haya cambiado lo ha cambiado la
    // persona. Si no, acaba de aparecer, y puede venir incompleto.
    const bool seguido =
        antes != vistos_.end() && antes->second.ventana == visto.ventana;
    if (seguido) {
      const std::string que = "espacio " + id;
      if (antes->second.valor != visto.valor && !visto.adoptado &&
          Vaciado(LeerLista(antes->second.valor), LeerLista(visto.valor)) &&
          EnDuda(que, ahora, plan)) {
        // De golpe no queda nada: puede ser que se esté montando.
        vistos[id] = antes->second;
        continue;
      }
      dudas_.erase(que);
      vistos[id] = visto;
      if (antes->second.valor != visto.valor) {
        apuntar(id, {.antes = antes->second.valor,
                     .ahora = visto.valor,
                     .quitar = true});
      }
      continue;
    }
    vistos[id] = visto;
    if (const Registro* const registro = almacen.Buscar(kTipoEspacio, id);
        registro && registro->borrado() && !revivir && !visto.adoptado &&
        antes != vistos_.end() && Iguales(antes->second.valor, visto.valor)) {
      // Lo borró otro equipo mientras este estaba cerrado, y aquí no se ha
      // tocado desde entonces.
      plan.poner.push_back({kTipoEspacio, id, std::string()});
      continue;
    }
    // Lo que falte no se ha borrado: se le repone.
    mezcla::Cambios cambios{.ahora = visto.valor, .revivir = revivir};
    if (antes != vistos_.end() && !visto.adoptado) {
      cambios.antes = antes->second.valor;
    }
    apuntar(id, cambios);
    const Registro* const guardado = almacen.Buscar(kTipoEspacio, id);
    if (guardado && !guardado->borrado()) {
      const std::string completo = mezcla::Limpiar(*guardado->valor);
      if (!Iguales(completo, visto.valor) &&
          repuestos_.emplace(visto.ventana, id).second) {
        plan.poner.push_back({kTipoEspacio, id, completo});
      }
    }
  }

  // Los que ya no están. Borrado, solo si su ventana sigue abierta y no
  // vuelven enseguida.
  std::set<std::string> ausentes_ya;
  for (const auto& [id, antes] : vistos_) {
    if (retrato.espacios.contains(id)) {
      dudas_.erase("falta " + id);
      continue;
    }
    if (!std::ranges::contains(retrato.ventanas, antes.ventana)) {
      // Se ha cerrado su ventana: sigue guardado, y se recuerda.
      vistos[id] = {.valor = antes.valor, .ventana = -1};
      continue;
    }
    ausentes_ya.insert(id);
    if (EnDuda("falta " + id, ahora, plan)) {
      vistos[id] = antes;
    } else if (std::optional<Registro> lapida =
                   almacen.Borrar(kTipoEspacio, id, ahora)) {
      plan.mandar.push_back(std::move(*lapida));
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
      ausentes.push_back(registro);
    } else if (!visto->second.adoptado) {
      // El que se acaba de crear aquí no cuenta como uno de los guardados.
      alguno |= vistos_.contains(registro->id) || ausentes_ya.empty();
    }
  }
  const bool todos = !alguno && ausentes_ya.empty();
  if (todos || de_antes_) {
    for (const Registro* registro : ausentes) {
      if (!todos && vistos_.contains(registro->id)) {
        continue;  // De una ventana que se cerró.
      }
      // Uno que no se ha visto nunca llegó de otro equipo justo al cerrar.
      const std::string valor = mezcla::Limpiar(*registro->valor);
      if (!LeerLista(valor).empty() &&
          repuestos_.emplace(retrato.ventanas.front(), registro->id).second) {
        plan.poner.push_back({kTipoEspacio, registro->id, valor});
      }
    }
  }
  vistos_ = std::move(vistos);
  de_antes_ = false;
}

void Vigia::UnirIguales(Almacen& almacen,
                        const Retrato& retrato,
                        base::Time ahora,
                        Plan& plan) {
  std::map<std::pair<std::string, int>, std::vector<std::string>> por_aspecto;
  for (const Registro* registro : almacen.DeTipo(kTipoEspacio)) {
    if (registro->borrado()) {
      continue;
    }
    const std::optional<base::DictValue> valor =
        base::JSONReader::ReadDict(*registro->valor, base::JSON_PARSE_RFC);
    // Sin nombre no se sabe si son el mismo.
    if (valor && !Texto(*valor, "n").empty()) {
      por_aspecto[{Texto(*valor, "n"), valor->FindInt("c").value_or(0)}]
          .push_back(registro->id);
    }
  }
  for (auto& [aspecto, ids] : por_aspecto) {
    if (ids.size() < 2) {
      continue;
    }
    // Se queda siempre el mismo, para que todos los equipos hagan lo mismo.
    std::ranges::sort(ids);
    const std::string queda = ids.front();
    bool a_la_vista = retrato.espacios.contains(queda);
    std::vector<Cambio> quitar;
    for (size_t i = 1; i < ids.size(); ++i) {
      const std::string& sobra = ids[i];
      const Registro* const guardado = almacen.Buscar(kTipoEspacio, queda);
      const std::string antes = mezcla::Limpiar(*guardado->valor);
      std::optional<base::DictValue> nuevo =
          base::JSONReader::ReadDict(antes, base::JSON_PARSE_RFC);
      if (!nuevo) {
        break;
      }
      nuevo->Set("f", UnirEspacios(LeerLista(antes),
                                   LeerLista(mezcla::Limpiar(
                                       *almacen.Buscar(kTipoEspacio, sobra)
                                            ->valor))));
      if (std::optional<Registro> registro = almacen.Cambiar(
              kTipoEspacio, queda,
              mezcla::Anotar(guardado,
                             {.antes = antes, .ahora = Escribir(*nuevo)},
                             almacen.Proxima(), ahora))) {
        plan.mandar.push_back(std::move(*registro));
      }
      if (std::optional<Registro> lapida =
              almacen.Borrar(kTipoEspacio, sobra, ahora)) {
        plan.mandar.push_back(std::move(*lapida));
      }
      vistos_.erase(sobra);
      if (retrato.espacios.contains(sobra)) {
        a_la_vista = true;
        quitar.push_back({kTipoEspacio, sobra, std::string()});
      }
    }
    // Lo que se fuera a reponer de ellos ya no vale.
    std::erase_if(plan.poner, [&](const Cambio& cambio) {
      return cambio.tipo == kTipoEspacio &&
             std::ranges::contains(ids, cambio.id);
    });
    if (a_la_vista) {
      plan.poner.push_back(
          {kTipoEspacio, queda,
           mezcla::Limpiar(*almacen.Buscar(kTipoEspacio, queda)->valor)});
      std::ranges::move(quitar, std::back_inserter(plan.poner));
    }
  }
}

void Vigia::RevisarPines(Almacen& almacen,
                         const Retrato& retrato,
                         base::Time ahora_es,
                         Plan& plan) {
  static const base::NoDestructor<base::ListValue> ninguno;
  const auto de_ventana = [&](int ventana) -> const base::ListValue& {
    const auto suyos = retrato.pines.find(ventana);
    return suyos == retrato.pines.end() ? *ninguno : suyos->second;
  };

  const Registro* registro = almacen.Buscar(kTipoFavoritos, kIdFavoritos);
  std::optional<base::ListValue> guardados;
  if (registro && !registro->borrado()) {
    guardados = base::JSONReader::ReadList(mezcla::Limpiar(*registro->valor),
                                           base::JSON_PARSE_RFC);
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
  std::set<int> dudosas;
  for (int ventana : retrato.ventanas) {
    const base::ListValue& ahora = de_ventana(ventana);
    const auto vistos = pines_vistos_.find(ventana);
    const bool nueva = vistos == pines_vistos_.end();
    if (nueva ? ventana != primera : vistos->second == ahora) {
      dudas_.erase("pines " + base::NumberToString(ventana));
      continue;
    }
    if (!nueva && Vaciado(vistos->second, ahora) &&
        EnDuda("pines " + base::NumberToString(ventana), ahora_es, plan)) {
      dudosas.insert(ventana);
      continue;
    }
    // Con qué se compara, si se sabe: lo que tenía, o lo de la última vez.
    const base::ListValue* const antes =
        !nueva ? &vistos->second
               : (guardados && pines_de_antes_ ? &*pines_de_antes_ : nullptr);
    if (antes) {
      PonerLoCambiado(pines, *antes, ahora);
    }
    if (nueva) {
      for (const base::DictValue* web : DeMas(ahora, pines)) {
        // Ya estaba la última vez y no está guardado: lo quitó otro equipo.
        if (guardados && pines_de_antes_ &&
            Tiene(*pines_de_antes_, Texto(*web, "u"))) {
          continue;
        }
        pines.Append(web->Clone());
      }
    } else {
      for (const base::DictValue* web : DeMas(vistos->second, ahora)) {
        const std::string url = Texto(*web, "u");
        const auto sitio = Encontrar(pines, *web);
        if (sitio != pines.end() && !mudado(url)) {
          pines.erase(sitio);
        }
      }
      for (const base::DictValue* web : DeMas(ahora, vistos->second)) {
        const std::string url = Texto(*web, "u");
        if (CuantasCon(pines, url) < CuantasCon(ahora, url)) {
          pines.Append(web->Clone());
        }
      }
    }
    // Los mismos: en su orden, si es aquí donde se ha cambiado.
    if (DeMas(ahora, pines).empty() && DeMas(pines, ahora).empty() &&
        (antes ? Direcciones(*antes) != Direcciones(ahora) : !guardados)) {
      pines = EnOrden(pines, ahora);
    }
  }

  // Los que no se ven en ninguna ventana y nadie ha quitado, a la primera.
  base::ListValue completos = de_ventana(primera).Clone();
  bool faltan = false;
  if (guardados && !pines_vistos_.contains(primera) && dudosas.empty() &&
      completos != pines && DeMas(completos, pines).empty() &&
      DeMas(pines, completos).empty()) {
    // Mientras no se veía, otro equipo les ha cambiado el nombre o el orden.
    completos = pines.Clone();
    faltan = true;
  }
  for (const base::Value& web : pines) {
    const std::string url =
        web.is_dict() ? Texto(web.GetDict(), "u") : std::string();
    const bool a_la_vista =
        std::ranges::any_of(retrato.ventanas, [&](int ventana) {
          return Tiene(de_ventana(ventana), url);
        });
    if (!a_la_vista && EsWeb(url) && dudosas.empty() &&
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
    mezcla::Cambios cambios{.ahora = Escribir(pines), .quitar = true};
    if (guardados) {
      cambios.antes = Escribir(*guardados);
    }
    if (std::optional<Registro> nuevo = almacen.Cambiar(
            kTipoFavoritos, kIdFavoritos,
            mezcla::Anotar(registro, cambios, almacen.Proxima(), ahora_es))) {
      plan.mandar.push_back(std::move(*nuevo));
    }
  }

  std::map<int, base::ListValue> vistos;
  for (int ventana : retrato.ventanas) {
    vistos[ventana] = dudosas.contains(ventana)
                          ? pines_vistos_[ventana].Clone()
                          : de_ventana(ventana).Clone();
  }
  pines_vistos_ = std::move(vistos);
  pines_de_antes_ = pines_vistos_[primera].Clone();
}

void Vigia::TrasPoner(const Retrato& retrato, const Claves& claves) {
  for (const auto& [tipo, id] : claves) {
    if (tipo == kTipoEspacio) {
      dudas_.erase("espacio " + id);
      dudas_.erase("falta " + id);
      const auto visto = retrato.espacios.find(id);
      if (visto == retrato.espacios.end()) {
        vistos_.erase(id);
      } else {
        vistos_[id] = visto->second;
      }
    } else if (tipo == kTipoFavoritos) {
      pines_vistos_.clear();
      for (const auto& [ventana, pines] : retrato.pines) {
        pines_vistos_[ventana] = pines.Clone();
      }
      if (!retrato.ventanas.empty()) {
        pines_de_antes_ = pines_vistos_[retrato.ventanas.front()].Clone();
      }
    }
  }
}

void Vigia::Olvidar() {
  vistos_.clear();
  de_antes_ = false;
  pines_vistos_.clear();
  pines_de_antes_.reset();
  dudas_.clear();
  repuestos_.clear();
}

base::DictValue Vigia::AValor() const {
  base::DictValue espacios;
  for (const auto& [id, visto] : vistos_) {
    espacios.Set(id, visto.valor);
  }
  base::DictValue valor;
  valor.Set("espacios", std::move(espacios));
  if (pines_de_antes_) {
    valor.Set("pines", pines_de_antes_->Clone());
  }
  return valor;
}

void Vigia::CargarDeValor(const base::DictValue& valor) {
  Olvidar();
  if (const base::DictValue* espacios = valor.FindDict("espacios")) {
    de_antes_ = true;
    for (const auto [id, visto] : *espacios) {
      if (visto.is_string()) {
        // De ninguna ventana de ahora: lo que falte no se ha borrado.
        vistos_[id] = {.valor = visto.GetString(), .ventana = -1};
      }
    }
  }
  if (const base::ListValue* pines = valor.FindList("pines")) {
    pines_de_antes_ = pines->Clone();
  }
}

}  // namespace rumba::sincro::lateral
