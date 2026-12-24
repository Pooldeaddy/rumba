#include "rumba/importar_arc/lector_zen.h"

#include <algorithm>
#include <map>
#include <memory>
#include <set>
#include <utility>
#include <vector>

#include "base/containers/adapters.h"
#include "base/files/file_util.h"
#include "base/json/json_reader.h"
#include "base/strings/string_number_conversions.h"
#include "base/strings/string_util.h"
#include "base/values.h"

namespace rumba::zen {

namespace {

using arc::Datos;
using arc::Elemento;
using arc::Espacio;

// El archivo de sesiones, comprimido y descomprimido, no debería pasar de aquí.
constexpr size_t kMaximo = 256 * 1024 * 1024;
// Protección contra carpetas que se contienen a sí mismas.
constexpr size_t kProfundidadMaxima = 32;

// Un grupo de Zen: carpeta, vista dividida o grupo de pestañas de Firefox.
struct Grupo {
  Elemento::Tipo tipo = Elemento::Tipo::kCarpeta;
  std::string nombre;
  std::string padre;
  bool plegada = false;
};

// Como Elemento, pero sin moverse de sitio al añadir hermanos.
struct Nodo {
  Elemento elemento;
  std::vector<std::unique_ptr<Nodo>> hijos;
};

// Las pestañas de un espacio (fijadas o abiertas), en construcción.
struct Lista {
  Nodo raiz;
  // Los grupos que ya han salido, por su id.
  std::map<std::string, Nodo*> grupos;
};

std::string Texto(const base::DictValue& d, std::string_view clave) {
  const std::string* const texto = d.FindString(clave);
  return texto ? *texto : std::string();
}

Elemento Terminar(Nodo& nodo) {
  Elemento e = std::move(nodo.elemento);
  for (std::unique_ptr<Nodo>& hijo : nodo.hijos) {
    e.hijos.push_back(Terminar(*hijo));
  }
  return e;
}

std::map<std::string, Grupo> LeerGrupos(const base::DictValue& sesiones) {
  std::map<std::string, Grupo> grupos;
  if (const base::ListValue* lista = sesiones.FindList("groups")) {
    for (const base::Value& v : *lista) {
      if (const base::DictValue* d = v.GetIfDict()) {
        Grupo grupo;
        grupo.nombre = Texto(*d, "name");
        grupo.plegada = d->FindBool("collapsed").value_or(false);
        grupos[Texto(*d, "id")] = std::move(grupo);
      }
    }
  }
  // Las carpetas pueden salir también como grupos: mandan las carpetas.
  if (const base::ListValue* lista = sesiones.FindList("folders")) {
    for (const base::Value& v : *lista) {
      if (const base::DictValue* d = v.GetIfDict()) {
        Grupo grupo;
        grupo.nombre = Texto(*d, "name");
        grupo.padre = Texto(*d, "parentId");
        grupo.plegada = d->FindBool("collapsed").value_or(false);
        if (d->FindBool("splitViewGroup").value_or(false)) {
          grupo.tipo = Elemento::Tipo::kDividida;
        }
        grupos[Texto(*d, "id")] = std::move(grupo);
      }
    }
  }
  if (const base::ListValue* lista = sesiones.FindList("splitViewData")) {
    for (const base::Value& v : *lista) {
      if (const base::DictValue* d = v.GetIfDict()) {
        grupos[Texto(*d, "groupId")].tipo = Elemento::Tipo::kDividida;
      }
    }
  }
  grupos.erase(std::string());
  return grupos;
}

// Dónde va una pestaña del grupo `id`: crea su carpeta y las que la contienen
// si aún no han salido. Zen guarda las pestañas en el orden del lateral, con
// una vacía al principio de cada carpeta, así que cada una queda en su sitio.
Nodo* SitioDe(const std::string& id,
              const std::map<std::string, Grupo>& grupos,
              Lista& lista) {
  std::vector<std::string> camino;
  for (std::string g = id; camino.size() < kProfundidadMaxima;) {
    const auto it = grupos.find(g);
    if (it == grupos.end() || std::ranges::contains(camino, g)) {
      break;
    }
    camino.push_back(g);
    g = it->second.padre;
  }
  Nodo* sitio = &lista.raiz;
  for (const std::string& g : base::Reversed(camino)) {
    const Grupo& grupo = grupos.at(g);
    // Un grupo de Firefox sin nombre no es una carpeta para nadie.
    if (grupo.tipo == Elemento::Tipo::kCarpeta && grupo.nombre.empty()) {
      continue;
    }
    Nodo*& suyo = lista.grupos[g];
    if (!suyo) {
      auto nuevo = std::make_unique<Nodo>();
      nuevo->elemento.tipo = grupo.tipo;
      nuevo->elemento.titulo = grupo.nombre;
      nuevo->elemento.plegada = grupo.plegada;
      suyo = nuevo.get();
      sitio->hijos.push_back(std::move(nuevo));
    }
    sitio = suyo;
  }
  return sitio;
}

// La página de una pestaña. En las fijadas, la que se fijó, no la última que
// se vio en ella.
std::optional<Elemento> Pagina(const base::DictValue& pestana, bool fijada) {
  const base::DictValue* entrada = nullptr;
  if (fijada) {
    if (const base::DictValue* inicial =
            pestana.FindDict("_zenPinnedInitialState")) {
      entrada = inicial->FindDict("entry");
    }
  }
  if (!entrada || Texto(*entrada, "url").empty()) {
    const base::ListValue* const entradas = pestana.FindList("entries");
    if (!entradas || entradas->empty()) {
      return std::nullopt;
    }
    const int ultima = static_cast<int>(entradas->size()) - 1;
    const int indice = std::clamp(
        pestana.FindInt("index").value_or(ultima + 1) - 1, 0, ultima);
    entrada = (*entradas)[static_cast<size_t>(indice)].GetIfDict();
    if (!entrada) {
      return std::nullopt;
    }
  }
  Elemento e;
  e.url = GURL(Texto(*entrada, "url"));
  if (!e.url.is_valid() ||
      !(e.url.SchemeIsHTTPOrHTTPS() || e.url.SchemeIsFile())) {
    return std::nullopt;
  }
  // El nombre que se le puso a mano, si tiene.
  e.nombre = Texto(pestana, "zenStaticLabel");
  e.titulo = e.nombre;
  if (e.titulo.empty()) {
    e.titulo = Texto(*entrada, "title");
  }
  return e;
}

// Los contenedores de Firefox son sesiones aparte, como los perfiles de Arc.
std::string PerfilDe(int contenedor) {
  return contenedor > 0 ? "Contenedor " + base::NumberToString(contenedor)
                        : std::string();
}

std::optional<SkColor> ColorDe(const base::DictValue& espacio) {
  const base::ListValue* const colores =
      espacio.FindListByDottedPath("theme.gradientColors");
  if (!colores) {
    return std::nullopt;
  }
  std::optional<SkColor> color;
  for (const base::Value& v : *colores) {
    const base::DictValue* const d = v.GetIfDict();
    const base::ListValue* const c = d ? d->FindList("c") : nullptr;
    if (!c || c->size() < 3 ||
        !std::ranges::all_of(*c, [](const base::Value& n) {
          return n.is_int() || n.is_double();
        })) {
      continue;
    }
    const bool principal = d->FindBool("isPrimary").value_or(false);
    if (!color || principal) {
      auto canal = [&](size_t i) {
        return static_cast<U8CPU>(std::clamp((*c)[i].GetDouble(), 0.0, 255.0));
      };
      color = SkColorSetRGB(canal(0), canal(1), canal(2));
    }
    if (principal) {
      break;
    }
  }
  return color;
}

// El icono de un espacio es un emoji o la ruta de un dibujo de Zen.
std::string EmojiDe(const std::string& icono) {
  const bool dibujo = icono.size() > 32 || icono.contains('/') ||
                      icono.contains(':') || icono.ends_with(".svg") ||
                      base::IsStringASCII(icono);
  return dibujo ? std::string() : icono;
}

// El espacio que se estaba usando, de prefs.js.
std::string LeerActivo(const base::FilePath& perfil) {
  std::string preferencias;
  if (!base::ReadFileToStringWithMaxSize(perfil.AppendASCII("prefs.js"),
                                         &preferencias, kMaximo)) {
    return std::string();
  }
  constexpr std::string_view kClave = "user_pref(\"zen.workspaces.active\", \"";
  const size_t inicio = preferencias.find(kClave);
  if (inicio == std::string::npos) {
    return std::string();
  }
  const size_t desde = inicio + kClave.size();
  const size_t hasta = preferencias.find('"', desde);
  return hasta == std::string::npos ? std::string()
                                    : preferencias.substr(desde, hasta - desde);
}

}  // namespace

std::optional<std::string> DescomprimirMozLz4(std::string_view datos) {
  constexpr std::string_view kMarca("mozLz40\0", 8);
  if (datos.size() < 12 || !datos.starts_with(kMarca)) {
    return std::nullopt;
  }
  size_t total = 0;
  for (size_t i = 0; i < 4; ++i) {
    total |= static_cast<size_t>(static_cast<uint8_t>(datos[8 + i])) << (8 * i);
  }
  if (total > kMaximo) {
    return std::nullopt;
  }
  datos.remove_prefix(12);

  std::string salida;
  salida.reserve(total);
  size_t i = 0;
  auto octeto = [&]() -> std::optional<size_t> {
    if (i >= datos.size()) {
      return std::nullopt;
    }
    return static_cast<uint8_t>(datos[i++]);
  };
  // Una longitud de 15 sigue en los octetos siguientes, mientras valgan 255.
  auto longitud = [&](size_t n) -> std::optional<size_t> {
    if (n != 15) {
      return n;
    }
    while (true) {
      const std::optional<size_t> mas = octeto();
      if (!mas) {
        return std::nullopt;
      }
      n += *mas;
      if (*mas != 255) {
        return n;
      }
    }
  };
  while (i < datos.size()) {
    const size_t ficha = *octeto();
    const std::optional<size_t> literales = longitud(ficha >> 4);
    if (!literales || *literales > datos.size() - i ||
        *literales > total - salida.size()) {
      return std::nullopt;
    }
    salida.append(datos.substr(i, *literales));
    i += *literales;
    if (i == datos.size()) {
      break;  // La última secuencia solo lleva literales.
    }
    const std::optional<size_t> bajo = octeto();
    const std::optional<size_t> alto = octeto();
    if (!bajo || !alto) {
      return std::nullopt;
    }
    const size_t atras = *bajo | (*alto << 8);
    std::optional<size_t> copia = longitud(ficha & 15);
    if (!copia || atras == 0 || atras > salida.size() ||
        *copia + 4 > total - salida.size()) {
      return std::nullopt;
    }
    // De uno en uno: lo copiado puede solaparse con lo que se escribe.
    for (size_t n = *copia + 4; n > 0; --n) {
      salida.push_back(salida[salida.size() - atras]);
    }
  }
  if (salida.size() != total) {
    return std::nullopt;
  }
  return salida;
}

std::optional<Datos> Interpretar(std::string_view sesiones,
                                 const std::string& activo) {
  std::optional<base::DictValue> todo =
      base::JSONReader::ReadDict(sesiones, base::JSON_PARSE_RFC);
  const base::ListValue* const espacios =
      todo ? todo->FindList("spaces") : nullptr;
  if (!espacios) {
    return std::nullopt;
  }

  Datos datos;
  datos.espacio_activo = activo;
  std::set<std::string> perfiles;
  for (const base::Value& v : *espacios) {
    const base::DictValue* const d = v.GetIfDict();
    if (!d || Texto(*d, "uuid").empty()) {
      continue;
    }
    Espacio espacio;
    espacio.id = Texto(*d, "uuid");
    espacio.titulo = Texto(*d, "name");
    if (espacio.titulo.empty()) {
      espacio.titulo =
          "Espacio " + base::NumberToString(datos.espacios.size() + 1);
    }
    espacio.emoji = EmojiDe(Texto(*d, "icon"));
    espacio.color = ColorDe(*d);
    espacio.perfil = PerfilDe(d->FindInt("containerTabId").value_or(0));
    perfiles.insert(espacio.perfil);
    datos.espacios.push_back(std::move(espacio));
  }
  if (datos.espacios.empty()) {
    return std::nullopt;
  }

  const std::map<std::string, Grupo> grupos = LeerGrupos(*todo);
  std::vector<Lista> fijadas(datos.espacios.size());
  std::vector<Lista> abiertas(datos.espacios.size());
  auto numero_de = [&](const std::string& id) -> size_t {
    for (const std::string& buscado : {id, activo}) {
      for (size_t i = 0; i < datos.espacios.size(); ++i) {
        if (datos.espacios[i].id == buscado) {
          return i;
        }
      }
    }
    return 0;
  };

  if (const base::ListValue* pestanas = todo->FindList("tabs")) {
    for (const base::Value& v : *pestanas) {
      const base::DictValue* const d = v.GetIfDict();
      // Las de vistazo son pasajeras.
      if (!d || d->FindBool("zenIsGlance").value_or(false)) {
        continue;
      }
      const bool esencial = d->FindBool("zenEssential").value_or(false);
      const bool fijada = esencial || d->FindBool("pinned").value_or(false);
      std::optional<Elemento> pagina;
      if (!d->FindBool("zenIsEmpty").value_or(false)) {
        pagina = Pagina(*d, fijada);
      }
      if (esencial) {
        if (pagina) {
          const std::string perfil =
              PerfilDe(d->FindInt("userContextId").value_or(0));
          // Los de un contenedor sin espacio propio, con los demás.
          (perfil.empty() || !perfiles.contains(perfil)
               ? datos.favoritos
               : datos.favoritos_otros[perfil])
              .push_back(std::move(*pagina));
        }
        continue;
      }
      const size_t n = numero_de(Texto(*d, "zenWorkspace"));
      Lista& lista = fijada ? fijadas[n] : abiertas[n];
      // También con las vacías: marcan el sitio de su carpeta.
      Nodo* const sitio = SitioDe(Texto(*d, "groupId"), grupos, lista);
      if (pagina) {
        auto nodo = std::make_unique<Nodo>();
        nodo->elemento = std::move(*pagina);
        sitio->hijos.push_back(std::move(nodo));
      }
    }
  }
  for (size_t i = 0; i < datos.espacios.size(); ++i) {
    datos.espacios[i].fijadas = Terminar(fijadas[i].raiz).hijos;
    datos.espacios[i].abiertas = Terminar(abiertas[i].raiz).hijos;
  }
  datos.otros_perfiles = !datos.favoritos_otros.empty();
  return datos;
}

std::optional<Datos> Leer(const base::FilePath& perfil) {
  const std::string activo = LeerActivo(perfil);
  const base::FilePath copias = perfil.AppendASCII("zen-sessions-backup");
  for (const base::FilePath& archivo :
       {perfil.AppendASCII("zen-sessions.jsonlz4"),
        copias.AppendASCII("clean.jsonlz4"),
        copias.AppendASCII("recovery.baklz4")}) {
    std::string contenido;
    if (!base::ReadFileToStringWithMaxSize(archivo, &contenido, kMaximo)) {
      continue;
    }
    if (const std::optional<std::string> json =
            DescomprimirMozLz4(contenido)) {
      if (std::optional<Datos> datos = Interpretar(*json, activo)) {
        return datos;
      }
    }
  }
  return std::nullopt;
}

}  // namespace rumba::zen
