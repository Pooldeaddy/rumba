#include "rumba/sincro/mezcla.h"

#include <algorithm>
#include <map>
#include <set>
#include <string_view>
#include <tuple>
#include <utility>
#include <vector>

#include "base/json/json_reader.h"
#include "base/json/json_writer.h"
#include "base/strings/strcat.h"
#include "base/strings/string_number_conversions.h"
#include "base/values.h"

namespace rumba::sincro::mezcla {
namespace {

constexpr int kNivelMaximo = 16;
// Lo quitado se recuerda este tiempo, como las lápidas del almacén.
constexpr base::TimeDelta kOlvidar = base::Days(90);

// Una web o una carpeta.
struct Cosa {
  bool carpeta = false;
  std::string id;      // De la carpeta.
  std::string url;     // De la web.
  std::string titulo;  // De la web.
  std::string nombre;
  int color = -1;
  std::string padre;  // Id de la carpeta que la contiene, o vacío.
  Marca marca;
  bool quitada = false;
  int64_t cuando = 0;  // Cuándo se quitó, en segundos.

  auto Datos() const {
    return std::tie(carpeta, id, url, titulo, nombre, color, padre);
  }
  auto Todo() const {
    return std::tie(marca, quitada, carpeta, id, url, titulo, nombre, color,
                    padre, cuando);
  }
};

using Orden = std::vector<std::string>;

struct Estado {
  bool pines = false;
  std::string nombre;
  int color = 0;
  Marca marca_aspecto;
  int sitio = 0;
  Marca marca_sitio;
  std::map<std::string, Cosa> cosas;
  Orden orden;  // Las que hay, cada carpeta delante de lo suyo.
  Marca marca_orden;
};

std::string Texto(const base::DictValue& dict, std::string_view clave) {
  const std::string* texto = dict.FindString(clave);
  return texto ? *texto : std::string();
}

std::string DeMarca(const Marca& marca) {
  return base::StrCat(
      {base::NumberToString(marca.contador), ".", marca.dispositivo});
}

// Sin marca (de una versión anterior): la del registro.
Marca AMarca(const base::DictValue& dict,
             std::string_view clave,
             const Marca& si_no) {
  const std::string* texto = dict.FindString(clave);
  const size_t punto = texto ? texto->find('.') : std::string::npos;
  Marca marca;
  if (punto == std::string::npos ||
      !base::StringToUint64(std::string_view(*texto).substr(0, punto),
                            &marca.contador)) {
    return si_no;
  }
  marca.dispositivo = texto->substr(punto + 1);
  return marca;
}

std::string ClaveWeb(const std::string& url, int numero) {
  return base::StrCat({"w", base::NumberToString(numero), ":", url});
}

std::string ClaveCarpeta(const std::string& id) {
  return base::StrCat({"c:", id});
}

Cosa ACosa(const base::DictValue& dict, const Marca& si_no) {
  Cosa cosa;
  cosa.nombre = Texto(dict, "n");
  cosa.marca = AMarca(dict, "m", si_no);
  if (const std::string* id = dict.FindString("id")) {
    cosa.carpeta = true;
    cosa.id = *id;
    cosa.color = dict.FindInt("c").value_or(-1);
  } else {
    cosa.url = Texto(dict, "u");
    cosa.titulo = Texto(dict, "t");
  }
  return cosa;
}

void LeerLista(const base::ListValue& lista,
               const std::string& padre,
               const Marca& si_no,
               int nivel,
               std::map<std::string, int>& cuenta,
               Estado& estado) {
  for (const base::Value& valor : lista) {
    const base::DictValue* dict = valor.GetIfDict();
    if (!dict) {
      continue;
    }
    Cosa cosa = ACosa(*dict, si_no);
    cosa.padre = padre;
    if (cosa.carpeta ? cosa.id.empty() : cosa.url.empty()) {
      continue;
    }
    const std::string id = cosa.id;
    const bool carpeta = cosa.carpeta;
    const std::string clave = carpeta ? ClaveCarpeta(id)
                                      : ClaveWeb(cosa.url, ++cuenta[cosa.url]);
    // Una carpeta repetida no debería pasar: lo suyo va a la primera.
    if (estado.cosas.emplace(clave, std::move(cosa)).second) {
      estado.orden.push_back(clave);
    }
    const base::ListValue* hijos = carpeta ? dict->FindList("h") : nullptr;
    if (hijos && nivel < kNivelMaximo) {
      LeerLista(*hijos, id, si_no, nivel + 1, cuenta, estado);
    }
  }
}

std::optional<Estado> Leer(const std::string& texto, const Marca& si_no) {
  std::optional<base::Value> valor =
      base::JSONReader::Read(texto, base::JSON_PARSE_RFC);
  if (!valor) {
    return std::nullopt;
  }
  Estado estado;
  estado.marca_aspecto = estado.marca_sitio = estado.marca_orden = si_no;
  const base::ListValue* lista = nullptr;
  const base::DictValue* meta = nullptr;
  if (valor->is_list()) {
    estado.pines = true;
    lista = &valor->GetList();
    if (!lista->empty() && lista->back().is_dict()) {
      meta = lista->back().GetDict().FindDict("meta");
    }
  } else if (valor->is_dict()) {
    const base::DictValue& dict = valor->GetDict();
    estado.nombre = Texto(dict, "n");
    estado.color = dict.FindInt("c").value_or(0);
    estado.sitio = dict.FindInt("o").value_or(0);
    lista = dict.FindList("f");
    meta = dict.FindDict("meta");
  } else {
    return std::nullopt;
  }
  if (lista) {
    std::map<std::string, int> cuenta;
    LeerLista(*lista, std::string(), si_no, 0, cuenta, estado);
  }
  if (meta) {
    estado.marca_aspecto = AMarca(*meta, "a", si_no);
    estado.marca_sitio = AMarca(*meta, "s", si_no);
    estado.marca_orden = AMarca(*meta, "o", si_no);
    if (const base::ListValue* quitadas = meta->FindList("x")) {
      for (const base::Value& elemento : *quitadas) {
        const base::DictValue* dict = elemento.GetIfDict();
        const std::string* clave = dict ? dict->FindString("k") : nullptr;
        if (!clave) {
          continue;
        }
        Cosa cosa = ACosa(*dict, si_no);
        cosa.padre = Texto(*dict, "p");
        cosa.quitada = true;
        base::StringToInt64(Texto(*dict, "e"), &cosa.cuando);
        estado.cosas.emplace(*clave, std::move(cosa));
      }
    }
  }
  return estado;
}

base::DictValue DeCosa(const Cosa& cosa, bool marcas) {
  base::DictValue dict;
  if (cosa.carpeta) {
    dict.Set("id", cosa.id);
    dict.Set("n", cosa.nombre);
    dict.Set("c", cosa.color);
  } else {
    dict.Set("u", cosa.url);
    dict.Set("t", cosa.titulo);
    if (!cosa.nombre.empty()) {
      dict.Set("n", cosa.nombre);
    }
  }
  if (marcas) {
    dict.Set("m", DeMarca(cosa.marca));
  }
  return dict;
}

std::string Escribir(const Estado& estado, bool marcas) {
  std::map<std::string, std::vector<const Cosa*>> hijos;
  for (const std::string& clave : estado.orden) {
    const Cosa& cosa = estado.cosas.at(clave);
    hijos[cosa.padre].push_back(&cosa);
  }
  auto lista_de = [&](auto& lista_de,
                      const std::string& padre) -> base::ListValue {
    base::ListValue lista;
    for (const Cosa* cosa : hijos[padre]) {
      base::DictValue dict = DeCosa(*cosa, marcas);
      if (cosa->carpeta) {
        dict.Set("h", lista_de(lista_de, cosa->id));
      }
      lista.Append(std::move(dict));
    }
    return lista;
  };
  base::ListValue lista = lista_de(lista_de, std::string());

  base::DictValue meta;
  if (marcas) {
    meta.Set("o", DeMarca(estado.marca_orden));
    base::ListValue quitadas;
    for (const auto& [clave, cosa] : estado.cosas) {
      if (cosa.quitada) {
        base::DictValue dict = DeCosa(cosa, /*marcas=*/true);
        dict.Set("k", clave);
        dict.Set("p", cosa.padre);
        dict.Set("e", base::NumberToString(cosa.cuando));
        quitadas.Append(std::move(dict));
      }
    }
    meta.Set("x", std::move(quitadas));
  }
  if (estado.pines) {
    if (marcas) {
      lista.Append(base::DictValue().Set("meta", std::move(meta)));
    }
    return base::WriteJson(lista).value_or("[]");
  }
  base::DictValue dict;
  dict.Set("n", estado.nombre);
  dict.Set("c", estado.color);
  dict.Set("o", estado.sitio);
  dict.Set("f", std::move(lista));
  if (marcas) {
    meta.Set("a", DeMarca(estado.marca_aspecto));
    meta.Set("s", DeMarca(estado.marca_sitio));
    dict.Set("meta", std::move(meta));
  }
  return base::WriteJson(dict).value_or("{}");
}

// `base` con lo de `otra` que le falta, cada cosa detrás de la que tenía
// delante.
Orden JuntarOrden(const Orden& primero, const Orden& otra) {
  Orden orden = primero;
  std::set<std::string> puestas(orden.begin(), orden.end());
  std::string anterior;
  for (const std::string& clave : otra) {
    if (puestas.insert(clave).second) {
      auto sitio = orden.begin();
      if (!anterior.empty()) {
        sitio = std::ranges::find(orden, anterior) + 1;
      }
      orden.insert(sitio, clave);
    }
    anterior = clave;
  }
  return orden;
}

// Deja el estado con sentido: nada cuelga de una carpeta que no está, ni de sí
// mismo, y las webs repetidas van numeradas seguidas. El resultado depende solo
// de lo que hay, no de quién lo hace.
void Arreglar(Estado& estado) {
  // Una web repetida que se ha quedado con un número salteado.
  std::map<std::string, std::vector<std::string>> repetidas;
  for (const auto& [clave, cosa] : estado.cosas) {
    if (!cosa.carpeta && !cosa.quitada) {
      repetidas[cosa.url].push_back(clave);
    }
  }
  for (auto& [url, claves] : repetidas) {
    std::ranges::sort(claves, {}, [](const std::string& clave) {
      return std::make_pair(clave.size(), clave);
    });
    for (size_t i = 0; i < claves.size(); ++i) {
      const std::string nueva = ClaveWeb(url, static_cast<int>(i) + 1);
      if (claves[i] == nueva) {
        continue;
      }
      Cosa movida = estado.cosas.at(claves[i]);
      const auto hueco = estado.cosas.find(nueva);
      Cosa resto = hueco == estado.cosas.end() ? movida : hueco->second;
      resto.quitada = true;
      const Marca mayor = std::max(movida.marca, resto.marca);
      movida.marca = resto.marca = mayor;
      std::ranges::replace(estado.orden, claves[i], nueva);
      estado.cosas[nueva] = std::move(movida);
      estado.cosas[claves[i]] = std::move(resto);
    }
  }

  // Lo que está dentro de una carpeta quitada: si es posterior, la carpeta
  // sigue; si no, sube a donde estaba ella.
  int vueltas = 0;
  for (bool cambio = true; cambio;) {
    cambio = false;
    ++vueltas;
    for (auto& [clave, cosa] : estado.cosas) {
      if (cosa.quitada || cosa.padre.empty()) {
        continue;
      }
      const auto padre = estado.cosas.find(ClaveCarpeta(cosa.padre));
      if (padre == estado.cosas.end() || vueltas > 2 * kNivelMaximo) {
        cosa.padre.clear();
      } else if (padre->second.quitada && cosa.marca > padre->second.marca) {
        padre->second.quitada = false;
        padre->second.cuando = 0;
        padre->second.marca = cosa.marca;
        cambio = true;
      } else if (padre->second.quitada) {
        cosa.padre =
            padre->second.padre == cosa.id ? std::string() : padre->second.padre;
        cambio = true;
      }
    }
  }

  // Dos carpetas metidas cada una en la otra: una sale fuera.
  for (auto& [clave, cosa] : estado.cosas) {
    if (!cosa.carpeta || cosa.quitada) {
      continue;
    }
    std::set<std::string> camino = {cosa.id};
    std::string arriba = cosa.padre;
    while (!arriba.empty() && camino.insert(arriba).second) {
      const auto padre = estado.cosas.find(ClaveCarpeta(arriba));
      arriba =
          padre == estado.cosas.end() ? std::string() : padre->second.padre;
    }
    if (arriba == cosa.id) {
      cosa.padre.clear();
    }
  }

  std::erase_if(estado.orden, [&](const std::string& clave) {
    const auto cosa = estado.cosas.find(clave);
    return cosa == estado.cosas.end() || cosa->second.quitada;
  });
  // Las que han vuelto, al final; y todas, en el orden en que se escriben.
  std::set<std::string> puestas(estado.orden.begin(), estado.orden.end());
  for (const auto& [clave, cosa] : estado.cosas) {
    if (!cosa.quitada && puestas.insert(clave).second) {
      estado.orden.push_back(clave);
    }
  }
  std::map<std::string, Orden> hijos;
  for (const std::string& clave : estado.orden) {
    hijos[estado.cosas.at(clave).padre].push_back(clave);
  }
  Orden orden;
  auto recorrer = [&](auto& recorrer, const std::string& padre) -> void {
    for (const std::string& clave : hijos[padre]) {
      orden.push_back(clave);
      if (const Cosa& cosa = estado.cosas.at(clave); cosa.carpeta) {
        recorrer(recorrer, cosa.id);
      }
    }
  };
  recorrer(recorrer, std::string());
  estado.orden = std::move(orden);
}

}  // namespace

std::string Limpiar(const std::string& valor) {
  const std::optional<Estado> estado = Leer(valor, Marca());
  return estado ? Escribir(*estado, /*marcas=*/false) : valor;
}

std::string Anotar(const Registro* guardado,
                   const Cambios& cambios,
                   const Marca& marca,
                   base::Time ahora) {
  const std::optional<Estado> visto = Leer(cambios.ahora, marca);
  if (!visto) {
    return guardado && guardado->valor ? *guardado->valor : cambios.ahora;
  }
  std::optional<Estado> estado =
      guardado && guardado->valor ? Leer(*guardado->valor, guardado->marca)
                                  : std::nullopt;
  if (!estado) {
    Estado nuevo = *visto;
    Arreglar(nuevo);
    return Escribir(nuevo, /*marcas=*/true);
  }
  const std::optional<Estado> antes =
      cambios.antes ? Leer(*cambios.antes, Marca()) : std::nullopt;

  bool cambio = false;
  bool cambia_orden = false;
  for (const auto& [clave, cosa] : visto->cosas) {
    const Cosa* previa = nullptr;
    if (antes) {
      const auto it = antes->cosas.find(clave);
      previa = it == antes->cosas.end() ? nullptr : &it->second;
    }
    const auto it = estado->cosas.find(clave);
    if (it == estado->cosas.end() ||
        (it->second.quitada && !previa && (antes || cambios.revivir))) {
      estado->cosas[clave] = cosa;  // Nueva, con `marca`.
      cambio = cambia_orden = true;
      continue;
    }
    Cosa& suya = it->second;
    if (suya.quitada || !previa || previa->Datos() == cosa.Datos()) {
      continue;
    }
    // Solo lo que se ha cambiado aquí.
    if (previa->nombre != cosa.nombre) {
      suya.nombre = cosa.nombre;
    }
    if (previa->titulo != cosa.titulo) {
      suya.titulo = cosa.titulo;
    }
    if (previa->color != cosa.color) {
      suya.color = cosa.color;
    }
    if (previa->padre != cosa.padre) {
      suya.padre = cosa.padre;
      cambia_orden = true;
    }
    suya.marca = marca;
    cambio = true;
  }
  if (antes && cambios.quitar) {
    for (const auto& [clave, cosa] : antes->cosas) {
      const auto it = estado->cosas.find(clave);
      if (visto->cosas.contains(clave) || it == estado->cosas.end() ||
          it->second.quitada) {
        continue;
      }
      it->second.quitada = true;
      it->second.marca = marca;
      it->second.cuando =
          ahora.ToDeltaSinceWindowsEpoch().InSeconds();
      cambio = true;
    }
  }
  if (antes && !cambia_orden) {
    // Si las que siguen están en otro orden.
    Orden de_antes = antes->orden;
    Orden de_ahora = visto->orden;
    std::erase_if(de_antes, [&](const std::string& clave) {
      return !visto->cosas.contains(clave);
    });
    std::erase_if(de_ahora, [&](const std::string& clave) {
      return !antes->cosas.contains(clave);
    });
    cambia_orden = de_antes != de_ahora;
  }
  if (cambia_orden) {
    estado->orden = antes ? JuntarOrden(visto->orden, estado->orden)
                          : JuntarOrden(estado->orden, visto->orden);
    estado->marca_orden = marca;
    cambio = true;
  }
  if (antes && !estado->pines) {
    if (antes->nombre != visto->nombre || antes->color != visto->color) {
      estado->nombre = visto->nombre;
      estado->color = visto->color;
      estado->marca_aspecto = marca;
      cambio = true;
    }
    // Con la sesión a medias, el orden de los espacios no dice nada.
    if (cambios.quitar && antes->sitio != visto->sitio) {
      estado->sitio = visto->sitio;
      estado->marca_sitio = marca;
      cambio = true;
    }
  }
  if (!cambio) {
    return *guardado->valor;
  }
  const int64_t limite =
      (ahora - kOlvidar).ToDeltaSinceWindowsEpoch().InSeconds();
  std::erase_if(estado->cosas, [&](const auto& par) {
    return par.second.quitada && par.second.cuando < limite;
  });
  Arreglar(*estado);
  return Escribir(*estado, /*marcas=*/true);
}

std::string Juntar(const Registro& una, const Registro& otra) {
  std::optional<Estado> a = Leer(una.valor.value_or(""), una.marca);
  std::optional<Estado> b = Leer(otra.valor.value_or(""), otra.marca);
  if (!a || !b || a->pines != b->pines) {
    const Registro& mayor = una.marca > otra.marca ? una : otra;
    return mayor.valor.value_or("");
  }
  // El orden, del que lo cambió el último; a igualdad, siempre el mismo.
  if (std::tie(a->marca_orden, a->orden) < std::tie(b->marca_orden, b->orden)) {
    std::swap(a, b);
  }
  a->orden = JuntarOrden(a->orden, b->orden);
  for (auto& [clave, cosa] : b->cosas) {
    const auto it = a->cosas.find(clave);
    if (it == a->cosas.end()) {
      a->cosas.emplace(clave, std::move(cosa));
    } else if (it->second.Todo() < cosa.Todo()) {
      it->second = std::move(cosa);
    }
  }
  if (std::tie(a->marca_aspecto, a->nombre, a->color) <
      std::tie(b->marca_aspecto, b->nombre, b->color)) {
    a->marca_aspecto = b->marca_aspecto;
    a->nombre = b->nombre;
    a->color = b->color;
  }
  if (std::tie(a->marca_sitio, a->sitio) <
      std::tie(b->marca_sitio, b->sitio)) {
    a->marca_sitio = b->marca_sitio;
    a->sitio = b->sitio;
  }
  Arreglar(*a);
  return Escribir(*a, /*marcas=*/true);
}

Resultado Recibir(Almacen& almacen, const Registro& llegado) {
  const Registro* const guardado = almacen.Buscar(llegado.tipo, llegado.id);
  if (!guardado || guardado->borrado() || llegado.borrado()) {
    // Nada que juntar: vale el último.
    return {.cambio = almacen.Mezclar(llegado)};
  }
  const std::string mio = *guardado->valor;
  const bool gana_mio = guardado->marca > llegado.marca;
  std::string junta = Juntar(*guardado, llegado);
  Resultado resultado{.cambio = Limpiar(junta) != Limpiar(mio)};
  almacen.Mezclar(llegado);
  if (gana_mio ? junta != mio : junta != *llegado.valor) {
    resultado.mandar =
        almacen.Cambiar(llegado.tipo, llegado.id, std::move(junta));
  }
  return resultado;
}

}  // namespace rumba::sincro::mezcla
