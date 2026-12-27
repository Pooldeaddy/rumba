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
#include "base/memory/raw_ptr.h"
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
  // La del nombre va aparte: que una web cambie sola de título en un equipo no
  // quita el nombre que se le ha puesto en otro.
  Marca marca_nombre;
  bool quitada = false;
  int64_t cuando = 0;  // Cuándo se quitó, en segundos.

  auto Datos() const {
    return std::tie(carpeta, id, url, titulo, nombre, color, padre);
  }
  auto Resto() const {
    return std::tie(marca, quitada, carpeta, id, url, titulo, color, padre,
                    cuando);
  }
  auto Nombre() const { return std::tie(marca_nombre, nombre); }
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

// La primera de una dirección es siempre la 1, para que la misma web añadida en
// dos equipos sea una. Las repetidas llevan la suya escrita («k»), para que
// quitar o mover una no cambie quiénes son las demás.
std::string ClaveWeb(const std::string& url, std::string_view cual) {
  return base::StrCat({"w", cual, ":", url});
}

bool EsClaveDe(const std::string& clave, const std::string& url) {
  return clave.starts_with("w") && clave.ends_with(base::StrCat({":", url}));
}

std::string ClaveCarpeta(const std::string& id) {
  return base::StrCat({"c:", id});
}

Cosa ACosa(const base::DictValue& dict, const Marca& si_no) {
  Cosa cosa;
  cosa.nombre = Texto(dict, "n");
  cosa.marca = AMarca(dict, "m", si_no);
  cosa.marca_nombre = AMarca(dict, "mn", cosa.marca);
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
    std::string clave = carpeta ? ClaveCarpeta(id) : Texto(*dict, "k");
    if (!carpeta && (!EsClaveDe(clave, cosa.url) ||
                     estado.cosas.contains(clave))) {
      // Sin clave: lo que se ve en el lateral, o de una versión anterior.
      int numero = 1;
      do {
        clave = ClaveWeb(cosa.url, base::NumberToString(numero++));
      } while (estado.cosas.contains(clave));
    }
    // Una carpeta repetida no debería pasar: lo suyo va a la primera.
    if (estado.cosas.emplace(clave, std::move(cosa)).second) {
      estado.orden.push_back(clave);
    }
    const base::ListValue* hijos = carpeta ? dict->FindList("h") : nullptr;
    if (hijos && nivel < kNivelMaximo) {
      LeerLista(*hijos, id, si_no, nivel + 1, estado);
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
    LeerLista(*lista, std::string(), si_no, 0, estado);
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
    if (cosa.marca_nombre != cosa.marca) {
      dict.Set("mn", DeMarca(cosa.marca_nombre));
    }
  }
  return dict;
}

std::string Escribir(const Estado& estado, bool marcas) {
  std::map<std::string, std::vector<std::pair<const Cosa*, std::string>>> hijos;
  std::map<std::string, int> cuantas;
  for (const std::string& clave : estado.orden) {
    const Cosa& cosa = estado.cosas.at(clave);
    hijos[cosa.padre].emplace_back(&cosa, clave);
    if (!cosa.carpeta) {
      ++cuantas[cosa.url];
    }
  }
  auto lista_de = [&](auto& lista_de,
                      const std::string& padre) -> base::ListValue {
    base::ListValue lista;
    for (const auto& [cosa, clave] : hijos[padre]) {
      base::DictValue dict = DeCosa(*cosa, marcas);
      if (marcas && !cosa->carpeta &&
          (cuantas[cosa->url] > 1 || clave != ClaveWeb(cosa->url, "1"))) {
        dict.Set("k", clave);
      }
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
// mismo. El resultado depende solo de lo que hay, no de quién lo hace.
void Arreglar(Estado& estado) {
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

// Lo que se ve en el lateral no trae claves: a cada web de `nuevo` se le da la
// de la suya. Primero, las que se llaman igual; luego, las que quedan de
// `antes`, por orden, que habrán cambiado de nombre. `guardado` tiene además lo
// que aún no se ve y lo quitado. Una de más es nueva, y su clave no se repite en
// otro equipo.
void Emparejar(Estado& nuevo,
               const Estado* antes,
               const Estado& guardado,
               const Marca& marca) {
  struct Candidata {
    std::string clave;
    raw_ptr<const Cosa> cosa;
    bool por_orden;  // Vale aunque se llame de otra manera.
    bool libre = true;
  };
  std::map<std::string, std::vector<Candidata>> candidatas;
  std::set<std::string> puestas;
  const auto anadir = [&](const Estado& estado, const std::string& clave,
                          bool por_orden) {
    const Cosa& cosa = estado.cosas.at(clave);
    if (!cosa.carpeta && puestas.insert(clave).second) {
      candidatas[cosa.url].push_back({clave, &cosa, por_orden});
    }
  };
  if (antes) {
    for (const std::string& clave : antes->orden) {
      anadir(*antes, clave, /*por_orden=*/true);
    }
  }
  for (const std::string& clave : guardado.orden) {
    anadir(guardado, clave, /*por_orden=*/!antes);
  }
  for (const auto& [clave, cosa] : guardado.cosas) {
    // El hueco de una quitada solo lo ocupa otra si era la única: si no, dos
    // equipos podrían ocupar el mismo a la vez.
    if (cosa.quitada) {
      const auto suyas = candidatas.find(cosa.url);
      const bool hay = suyas != candidatas.end() &&
                       std::ranges::any_of(suyas->second, [](const auto& otra) {
                         return !otra.cosa->quitada;
                       });
      anadir(guardado, clave, /*por_orden=*/!hay);
    }
  }

  std::map<std::string, std::vector<std::string>> webs;
  for (const std::string& clave : nuevo.orden) {
    if (const Cosa& cosa = nuevo.cosas.at(clave); !cosa.carpeta) {
      webs[cosa.url].push_back(clave);
    }
  }
  std::map<std::string, std::string> claves;  // De la que tenía, la suya.
  int nuevas = 0;
  for (const auto& [url, suyas] : webs) {
    std::vector<Candidata>& de_url = candidatas[url];
    const auto repartir = [&](auto vale) {
      for (const std::string& clave : suyas) {
        if (claves.contains(clave)) {
          continue;
        }
        const Cosa& cosa = nuevo.cosas.at(clave);
        const auto it =
            std::ranges::find_if(de_url, [&](const Candidata& candidata) {
              return candidata.libre && vale(cosa, candidata);
            });
        if (it != de_url.end()) {
          it->libre = false;
          claves[clave] = it->clave;
        }
      }
    };
    repartir([](const Cosa& cosa, const Candidata& otra) {
      return cosa.Datos() == otra.cosa->Datos();
    });
    repartir([](const Cosa& cosa, const Candidata& otra) {
      return cosa.nombre == otra.cosa->nombre &&
             cosa.titulo == otra.cosa->titulo;
    });
    repartir([](const Cosa& cosa, const Candidata& otra) {
      return cosa.nombre == otra.cosa->nombre;
    });
    repartir([](const Cosa& cosa, const Candidata& otra) {
      return otra.por_orden;
    });
    for (const std::string& clave : suyas) {
      if (claves.contains(clave)) {
        continue;
      }
      const std::string primera = ClaveWeb(url, "1");
      claves[clave] =
          puestas.insert(primera).second
              ? primera
              : ClaveWeb(url, base::StrCat({DeMarca(marca), "-",
                                            base::NumberToString(++nuevas)}));
    }
  }

  std::map<std::string, Cosa> cosas;
  for (auto& [clave, cosa] : nuevo.cosas) {
    const auto suya = claves.find(clave);
    cosas.emplace(suya == claves.end() ? clave : suya->second, std::move(cosa));
  }
  nuevo.cosas = std::move(cosas);
  for (std::string& clave : nuevo.orden) {
    if (const auto suya = claves.find(clave); suya != claves.end()) {
      clave = suya->second;
    }
  }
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
  std::optional<Estado> visto = Leer(cambios.ahora, marca);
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
  std::optional<Estado> antes =
      cambios.antes ? Leer(*cambios.antes, Marca()) : std::nullopt;
  if (antes) {
    Emparejar(*antes, nullptr, *estado, marca);
  }
  Emparejar(*visto, antes ? &*antes : nullptr, *estado, marca);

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
      const bool primera_vez = it == estado->cosas.end();
      Cosa& nueva = estado->cosas[clave];
      nueva = cosa;  // Con `marca`.
      if (primera_vez && !nueva.carpeta && nueva.nombre.empty()) {
        // Sin nombre no quita el que le haya puesto otro equipo.
        nueva.marca_nombre = Marca();
      }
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
      suya.marca_nombre = marca;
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
      continue;
    }
    Cosa& suya = it->second;
    if (suya.Nombre() < cosa.Nombre()) {
      suya.nombre = cosa.nombre;
      suya.marca_nombre = cosa.marca_nombre;
    }
    if (suya.Resto() < cosa.Resto()) {
      cosa.nombre = suya.nombre;
      cosa.marca_nombre = suya.marca_nombre;
      suya = std::move(cosa);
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
