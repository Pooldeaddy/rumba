#include "rumba/importar_arc/lector_arc.h"

#include <algorithm>
#include <cmath>
#include <functional>
#include <map>
#include <set>
#include <utility>

#include "base/files/file_enumerator.h"
#include "base/files/file_util.h"
#include "base/json/json_reader.h"
#include "base/json/json_writer.h"
#include "base/path_service.h"
#include "base/strings/escape.h"
#include "base/strings/strcat.h"
#include "base/strings/string_number_conversions.h"
#include "base/strings/string_util.h"
#include "base/strings/stringprintf.h"
#include "base/strings/utf_string_conversion_utils.h"
#include "base/values.h"
#include "sql/database.h"
#include "sql/statement.h"
#include "build/build_config.h"

#if BUILDFLAG(IS_WIN)
#include "base/base_paths_win.h"
#elif BUILDFLAG(IS_MAC)
#include "base/base_paths_mac.h"
#endif

namespace rumba::arc {

Elemento::Elemento() = default;
Elemento::Elemento(const Elemento&) = default;
Elemento::Elemento(Elemento&&) = default;
Elemento& Elemento::operator=(const Elemento&) = default;
Elemento& Elemento::operator=(Elemento&&) = default;
Elemento::~Elemento() = default;

Espacio::Espacio() = default;
Espacio::Espacio(const Espacio&) = default;
Espacio::Espacio(Espacio&&) = default;
Espacio& Espacio::operator=(const Espacio&) = default;
Espacio& Espacio::operator=(Espacio&&) = default;
Espacio::~Espacio() = default;

Datos::Datos() = default;
Datos::Datos(const Datos&) = default;
Datos::Datos(Datos&&) = default;
Datos& Datos::operator=(const Datos&) = default;
Datos& Datos::operator=(Datos&&) = default;
Datos::~Datos() = default;

namespace {

constexpr char kArchivoBarra[] = "StorableSidebar.json";
constexpr char kArchivoVentanas[] = "StorableWindows.json";
constexpr char kEspacioPorDefecto[] = "thebrowser.company.defaultPersonalSpaceID";
// Arc no debería anidar tanto; es solo una protección contra ciclos.
constexpr int kProfundidadMaxima = 32;

int Contar(const std::vector<Elemento>& elementos) {
  int n = 0;
  for (const Elemento& e : elementos) {
    n += e.tipo == Elemento::Tipo::kPestana ? 1 : Contar(e.hijos);
  }
  return n;
}

// Swift guarda los diccionarios como listas que alternan clave y valor.
std::vector<std::pair<const base::Value*, const base::Value*>> Pares(
    const base::ListValue* lista) {
  std::vector<std::pair<const base::Value*, const base::Value*>> pares;
  if (!lista) {
    return pares;
  }
  for (size_t i = 0; i + 1 < lista->size(); i += 2) {
    pares.emplace_back(&(*lista)[i], &(*lista)[i + 1]);
  }
  return pares;
}

// Un perfil de Arc es {"default": true} o la descripción de otro perfil.
bool EsPerfilPorDefecto(const base::Value* perfil) {
  if (!perfil) {
    return true;  // Versiones antiguas de Arc no lo guardan.
  }
  const base::DictValue* dict = perfil->GetIfDict();
  return dict && dict->contains("default");
}

// Busca dentro de la descripción de un perfil la carpeta que usa en
// «User Data»: el valor de «directoryBasename» o, si no está, una cadena
// como «Profile 3».
std::string BuscarCarpetaDePerfil(const base::Value& valor, int profundidad) {
  if (profundidad > 8) {
    return std::string();
  }
  if (const base::DictValue* dict = valor.GetIfDict()) {
    if (const std::string* carpeta = dict->FindString("directoryBasename")) {
      return *carpeta;
    }
    for (auto [clave, hijo] : *dict) {
      std::string carpeta = BuscarCarpetaDePerfil(hijo, profundidad + 1);
      if (!carpeta.empty()) {
        return carpeta;
      }
    }
  } else if (const base::ListValue* lista = valor.GetIfList()) {
    for (const base::Value& hijo : *lista) {
      std::string carpeta = BuscarCarpetaDePerfil(hijo, profundidad + 1);
      if (!carpeta.empty()) {
        return carpeta;
      }
    }
  } else if (valor.is_string() &&
             base::StartsWith(valor.GetString(), "Profile ")) {
    return valor.GetString();
  }
  return std::string();
}

// Clave de un perfil que no es el por defecto: su carpeta o, si no se
// encuentra, su descripción en JSON (siempre la misma para el mismo perfil).
std::string ClavePerfil(const base::Value& perfil) {
  std::string carpeta = BuscarCarpetaDePerfil(perfil, 0);
  if (!carpeta.empty()) {
    return carpeta;
  }
  return base::WriteJson(perfil).value_or("otro");
}

// Una carpeta de perfil válida: sin separadores ni «..».
bool CarpetaSegura(const std::string& carpeta) {
  return !carpeta.empty() && carpeta != "." && carpeta != ".." &&
         carpeta.find_first_of("/\\:") == std::string::npos;
}

class Interprete {
 public:
  explicit Interprete(const base::DictValue& contenedor) {
    for (auto [clave, valor] : Pares(contenedor.FindList("items"))) {
      if (clave->is_string() && valor->is_dict()) {
        elementos_[clave->GetString()] = &valor->GetDict();
      }
    }
  }

  // Hijos del elemento `id`, convertidos.
  std::vector<Elemento> Hijos(const std::string& id, int profundidad = 0) {
    std::vector<Elemento> hijos;
    auto it = elementos_.find(id);
    if (it == elementos_.end() || profundidad > kProfundidadMaxima) {
      return hijos;
    }
    const base::ListValue* ids = it->second->FindList("childrenIds");
    if (!ids) {
      return hijos;
    }
    for (const base::Value& hijo : *ids) {
      if (hijo.is_string()) {
        Convertir(hijo.GetString(), profundidad + 1, hijos);
      }
    }
    return hijos;
  }

 private:
  void Convertir(const std::string& id,
                 int profundidad,
                 std::vector<Elemento>& destino) {
    auto it = elementos_.find(id);
    if (it == elementos_.end()) {
      return;
    }
    const base::DictValue& elemento = *it->second;
    const base::DictValue* datos = elemento.FindDict("data");
    if (!datos) {
      return;
    }
    const std::string* titulo = elemento.FindString("title");

    if (const base::DictValue* pestana = datos->FindDict("tab")) {
      const std::string* url = pestana->FindString("savedURL");
      if (!url) {
        return;
      }
      GURL gurl(*url);
      // Solo webs y archivos locales: nada de páginas internas de Arc.
      if (!gurl.is_valid() ||
          !(gurl.SchemeIsHTTPOrHTTPS() || gurl.SchemeIsFile())) {
        return;
      }
      Elemento e;
      e.tipo = Elemento::Tipo::kPestana;
      e.url = std::move(gurl);
      if (titulo && !titulo->empty()) {
        e.titulo = *titulo;
        e.nombre = *titulo;
      } else if (const std::string* guardado =
                     pestana->FindString("savedTitle")) {
        e.titulo = *guardado;
      }
      destino.push_back(std::move(e));
      return;
    }

    const bool carpeta = datos->contains("list");
    const bool dividida = datos->contains("splitView");
    if (!carpeta && !dividida) {
      // Otros tipos de Arc (notas, dibujos…) no tienen equivalente.
      return;
    }
    Elemento e;
    e.tipo = carpeta ? Elemento::Tipo::kCarpeta : Elemento::Tipo::kDividida;
    e.plegada = carpeta;
    if (titulo) {
      e.titulo = *titulo;
    }
    e.hijos = Hijos(id, profundidad);
    // Las carpetas vacías también se traen.
    if (carpeta || !e.hijos.empty()) {
      destino.push_back(std::move(e));
    }
  }

  std::map<std::string, const base::DictValue*> elementos_;
};

std::string Emoji(const base::DictValue& info) {
  const base::DictValue* icono = info.FindDict("iconType");
  if (!icono) {
    return std::string();
  }
  if (const std::string* emoji = icono->FindString("emoji_v2")) {
    return *emoji;
  }
  if (std::optional<int> punto = icono->FindInt("emoji")) {
    std::string emoji;
    base::WriteUnicodeCharacter(*punto, &emoji);
    return emoji;
  }
  return std::string();
}

std::optional<SkColor> Color(const base::DictValue& info) {
  const base::DictValue* tono = info.FindDictByDottedPath(
      "windowTheme.primaryColorPalette.midTone");
  if (!tono) {
    return std::nullopt;
  }
  auto canal = [&](std::string_view nombre) -> std::optional<U8CPU> {
    std::optional<double> v = tono->FindDouble(nombre);
    if (!v) {
      return std::nullopt;
    }
    return static_cast<U8CPU>(std::lround(std::clamp(*v, 0.0, 1.0) * 255));
  };
  auto r = canal("red"), g = canal("green"), b = canal("blue");
  if (!r || !g || !b) {
    return std::nullopt;
  }
  return SkColorSetRGB(*r, *g, *b);
}

std::string EspacioActivo(std::string_view ventanas) {
  std::optional<base::DictValue> raiz =
      base::JSONReader::ReadDict(ventanas, base::JSON_PARSE_RFC);
  if (!raiz) {
    return std::string();
  }
  const base::ListValue* lista = raiz->FindList("windows");
  if (!lista) {
    return std::string();
  }
  for (const base::Value& ventana : *lista) {
    if (const base::DictValue* dict = ventana.GetIfDict()) {
      if (const std::string* id = dict->FindString("focusedSpaceID")) {
        return *id;
      }
    }
  }
  return std::string();
}

}  // namespace

int Datos::ContarFavoritos() const {
  return Contar(favoritos);
}

int Datos::ContarPestanas() const {
  int n = 0;
  for (const Espacio& espacio : espacios) {
    n += Contar(espacio.fijadas) + Contar(espacio.abiertas);
  }
  return n;
}

base::FilePath BuscarCarpeta() {
#if BUILDFLAG(IS_WIN)
  // Arc para Windows es una aplicación empaquetada (MSIX): sus datos van a
  // %LOCALAPPDATA%\Packages\TheBrowserCompany.Arc_<editor>\LocalCache\Local.
  base::FilePath local;
  if (!base::PathService::Get(base::DIR_LOCAL_APP_DATA, &local)) {
    return base::FilePath();
  }
  base::FileEnumerator paquetes(local.AppendASCII("Packages"),
                                /*recursive=*/false,
                                base::FileEnumerator::DIRECTORIES,
                                FILE_PATH_LITERAL("TheBrowserCompany.Arc_*"));
  for (base::FilePath paquete = paquetes.Next(); !paquete.empty();
       paquete = paquetes.Next()) {
    base::FilePath carpeta = paquete.AppendASCII("LocalCache")
                                 .AppendASCII("Local")
                                 .AppendASCII("Arc");
    if (base::PathExists(carpeta.AppendASCII(kArchivoBarra))) {
      return carpeta;
    }
  }
#elif BUILDFLAG(IS_MAC)
  base::FilePath soporte;
  if (base::PathService::Get(base::DIR_APP_DATA, &soporte)) {
    base::FilePath carpeta = soporte.AppendASCII("Arc");
    if (base::PathExists(carpeta.AppendASCII(kArchivoBarra))) {
      return carpeta;
    }
  }
#endif
  return base::FilePath();
}

std::optional<Datos> Interpretar(std::string_view barra_lateral,
                                 std::string_view ventanas) {
  std::optional<base::DictValue> raiz =
      base::JSONReader::ReadDict(barra_lateral, base::JSON_PARSE_RFC);
  if (!raiz) {
    return std::nullopt;
  }
  const base::ListValue* contenedores =
      raiz->FindListByDottedPath("sidebar.containers");
  if (!contenedores) {
    return std::nullopt;
  }
  // El contenedor con los espacios (en Arc 1.136, el segundo).
  const base::DictValue* contenedor = nullptr;
  for (const base::Value& c : *contenedores) {
    if (c.is_dict() && c.GetDict().FindList("spaces")) {
      contenedor = &c.GetDict();
      break;
    }
  }
  if (!contenedor) {
    return std::nullopt;
  }

  Interprete interprete(*contenedor);
  Datos datos;

  for (auto [clave, valor] : Pares(contenedor->FindList("topAppsContainerIDs"))) {
    if (!valor->is_string()) {
      continue;
    }
    if (!EsPerfilPorDefecto(clave)) {
      std::vector<Elemento> favoritos = interprete.Hijos(valor->GetString());
      if (!favoritos.empty()) {
        datos.otros_perfiles = true;
        std::vector<Elemento>& destino =
            datos.favoritos_otros[ClavePerfil(*clave)];
        for (Elemento& f : favoritos) {
          destino.push_back(std::move(f));
        }
      }
      continue;
    }
    std::vector<Elemento> favoritos = interprete.Hijos(valor->GetString());
    for (Elemento& f : favoritos) {
      datos.favoritos.push_back(std::move(f));
    }
  }

  for (auto [clave, valor] : Pares(contenedor->FindList("spaces"))) {
    if (!valor->is_dict()) {
      continue;
    }
    const base::DictValue& dict = valor->GetDict();
    Espacio espacio;
    if (const base::Value* perfil = dict.Find("profile");
        !EsPerfilPorDefecto(perfil)) {
      datos.otros_perfiles = true;
      espacio.perfil = ClavePerfil(*perfil);
    }
    if (const std::string* id = dict.FindString("id")) {
      espacio.id = *id;
    }
    if (const std::string* titulo = dict.FindString("title")) {
      espacio.titulo = *titulo;
    }
    if (espacio.titulo.empty()) {
      espacio.titulo =
          espacio.id == kEspacioPorDefecto
              ? "Personal"
              : "Espacio " + base::NumberToString(datos.espacios.size() + 1);
    }
    if (const base::DictValue* info = dict.FindDict("customInfo")) {
      espacio.emoji = Emoji(*info);
      espacio.color = Color(*info);
    }
    for (auto [tipo, id] : Pares(dict.FindList("containerIDs"))) {
      if (!tipo->is_string() || !id->is_string()) {
        continue;
      }
      if (tipo->GetString() == "pinned") {
        espacio.fijadas = interprete.Hijos(id->GetString());
      } else if (tipo->GetString() == "unpinned") {
        espacio.abiertas = interprete.Hijos(id->GetString());
      }
    }
    datos.espacios.push_back(std::move(espacio));
  }

  if (datos.espacios.empty()) {
    return std::nullopt;
  }
  datos.espacio_activo = EspacioActivo(ventanas);
  return datos;
}

std::optional<Datos> Leer(const base::FilePath& carpeta) {
  std::string ventanas;
  base::ReadFileToString(carpeta.AppendASCII(kArchivoVentanas), &ventanas);

  std::string barra;
  if (base::ReadFileToString(carpeta.AppendASCII(kArchivoBarra), &barra)) {
    if (std::optional<Datos> datos = Interpretar(barra, ventanas)) {
      return datos;
    }
  }
  // Copias con fecha (StorableSidebar.2026-12-13-09-02-20-283.json): el
  // nombre ordena por fecha, así que se prueban de la más nueva a la más
  // antigua.
  std::vector<base::FilePath> copias;
  base::FileEnumerator lista(carpeta, /*recursive=*/false,
                             base::FileEnumerator::FILES,
                             FILE_PATH_LITERAL("StorableSidebar.*.json"));
  for (base::FilePath copia = lista.Next(); !copia.empty();
       copia = lista.Next()) {
    copias.push_back(copia);
  }
  std::sort(copias.rbegin(), copias.rend());
  for (const base::FilePath& copia : copias) {
    if (base::ReadFileToString(copia, &barra)) {
      if (std::optional<Datos> datos = Interpretar(barra, ventanas)) {
        return datos;
      }
    }
  }
  return std::nullopt;
}

std::vector<std::string> CarpetasDePerfiles(const base::FilePath& carpeta,
                                            const Datos& datos) {
  std::vector<std::string> perfiles = {"Default"};
  auto anadir = [&](const std::string& perfil) {
    if (!CarpetaSegura(perfil) ||
        std::find(perfiles.begin(), perfiles.end(), perfil) !=
            perfiles.end() ||
        !base::DirectoryExists(
            carpeta.AppendASCII("User Data").AppendASCII(perfil))) {
      return;
    }
    perfiles.push_back(perfil);
  };
  for (const Espacio& espacio : datos.espacios) {
    anadir(espacio.perfil);
  }
  for (const auto& [perfil, favoritos] : datos.favoritos_otros) {
    anadir(perfil);
  }
  return perfiles;
}

std::vector<Pagina> LeerHistorial(const base::FilePath& carpeta,
                                  const std::string& perfil,
                                  int maximo) {
  if (!CarpetaSegura(perfil)) {
    return {};
  }
  return LeerHistorialDeArchivo(carpeta.AppendASCII("User Data")
                                    .AppendASCII(perfil)
                                    .AppendASCII("History"),
                                maximo);
}

std::vector<Pagina> LeerHistorialDeArchivo(const base::FilePath& original,
                                           int maximo) {
  std::vector<Pagina> paginas;
  // Se lee una copia: Arc puede tener el archivo abierto y bloqueado.
  base::FilePath copia;
  if (!base::PathExists(original) || !base::CreateTemporaryFile(&copia)) {
    return paginas;
  }
  if (base::CopyFile(original, copia)) {
    // Es el mismo formato que usa el importador de Firefox; la etiqueta solo
    // sirve para las métricas, que Rumba no envía.
    sql::Database db(sql::Database::Tag("FirefoxImporter"));
    if (db.Open(copia)) {
      sql::Statement consulta(db.GetUniqueStatement(
          "SELECT url, title, visit_count, typed_count, last_visit_time "
          "FROM urls WHERE hidden = 0 ORDER BY last_visit_time DESC LIMIT ?"));
      consulta.BindInt(0, maximo);
      while (consulta.Step()) {
        Pagina pagina;
        pagina.url = GURL(consulta.ColumnString(0));
        if (!pagina.url.is_valid() || !pagina.url.SchemeIsHTTPOrHTTPS()) {
          continue;
        }
        pagina.titulo = consulta.ColumnString16(1);
        pagina.visitas = consulta.ColumnInt(2);
        pagina.tecleada = consulta.ColumnInt(3);
        pagina.ultima_visita = consulta.ColumnTime(4);
        paginas.push_back(std::move(pagina));
      }
    }
  }
  base::DeleteFile(copia);
  return paginas;
}

namespace {

// Nombre de una extensión: el de su manifest o, si es un texto traducido
// («__MSG_nombre__»), el de su idioma por defecto.
std::string NombreDeExtension(const base::FilePath& version,
                              const base::DictValue& manifest) {
  const std::string* nombre = manifest.FindString("name");
  if (!nombre) {
    return std::string();
  }
  if (!base::StartsWith(*nombre, "__MSG_") ||
      !base::EndsWith(*nombre, "__") || nombre->size() <= 8) {
    return *nombre;
  }
  const std::string clave = nombre->substr(6, nombre->size() - 8);
  const std::string* idioma = manifest.FindString("default_locale");
  if (!idioma || !CarpetaSegura(*idioma)) {
    return std::string();
  }
  std::string texto;
  if (!base::ReadFileToString(version.AppendASCII("_locales")
                                  .AppendASCII(*idioma)
                                  .AppendASCII("messages.json"),
                              &texto)) {
    return std::string();
  }
  std::optional<base::DictValue> mensajes =
      base::JSONReader::ReadDict(texto, base::JSON_PARSE_RFC);
  if (!mensajes) {
    return std::string();
  }
  // Las claves no distinguen mayúsculas.
  for (auto [nombre_mensaje, valor] : *mensajes) {
    if (base::EqualsCaseInsensitiveASCII(nombre_mensaje, clave) &&
        valor.is_dict()) {
      if (const std::string* mensaje = valor.GetDict().FindString("message")) {
        return *mensaje;
      }
    }
  }
  return std::string();
}

bool EsIdDeExtension(const std::string& id) {
  if (id.size() != 32) {
    return false;
  }
  for (char c : id) {
    if (c < 'a' || c > 'p') {
      return false;
    }
  }
  return true;
}

}  // namespace

std::vector<Extension> LeerExtensiones(
    const base::FilePath& carpeta,
    const std::vector<std::string>& perfiles) {
  std::vector<base::FilePath> carpetas;
  for (const std::string& perfil : perfiles) {
    if (CarpetaSegura(perfil)) {
      carpetas.push_back(carpeta.AppendASCII("User Data").AppendASCII(perfil));
    }
  }
  return LeerExtensionesDePerfiles(carpetas);
}

std::vector<Extension> LeerExtensionesDePerfiles(
    const std::vector<base::FilePath>& carpetas_de_perfil) {
  constexpr char kTienda[] = "https://clients2.google.com/service/update2/crx";
  std::vector<Extension> extensiones;
  std::set<std::string> vistas;
  for (const base::FilePath& carpeta_de_perfil : carpetas_de_perfil) {
    base::FileEnumerator ids(carpeta_de_perfil.AppendASCII("Extensions"),
                             /*recursive=*/false,
                             base::FileEnumerator::DIRECTORIES);
    for (base::FilePath dir = ids.Next(); !dir.empty(); dir = ids.Next()) {
      const std::string id = dir.BaseName().MaybeAsASCII();
      if (!EsIdDeExtension(id) || vistas.contains(id)) {
        continue;
      }
      // La versión más reciente: los nombres de carpeta son «1.2.3_0».
      std::vector<base::FilePath> versiones;
      base::FileEnumerator lista(dir, /*recursive=*/false,
                                 base::FileEnumerator::DIRECTORIES);
      for (base::FilePath v = lista.Next(); !v.empty(); v = lista.Next()) {
        versiones.push_back(v);
      }
      std::sort(versiones.begin(), versiones.end());
      for (auto v = versiones.rbegin(); v != versiones.rend(); ++v) {
        std::string texto;
        if (!base::ReadFileToString(v->AppendASCII("manifest.json"),
                                    &texto)) {
          continue;
        }
        std::optional<base::DictValue> manifest =
            base::JSONReader::ReadDict(texto, base::JSON_PARSE_RFC);
        if (!manifest) {
          continue;
        }
        // Solo las de la tienda: las demás no se pueden volver a instalar
        // desde un enlace.
        const std::string* actualizacion = manifest->FindString("update_url");
        if (actualizacion && base::StartsWith(*actualizacion, kTienda)) {
          std::string nombre = NombreDeExtension(*v, *manifest);
          vistas.insert(id);
          extensiones.push_back({id, nombre.empty() ? id : nombre});
        }
        break;
      }
    }
  }
  std::sort(extensiones.begin(), extensiones.end(),
            [](const Extension& a, const Extension& b) {
              return a.nombre < b.nombre;
            });
  return extensiones;
}

namespace {

constexpr char kFormatoRumba[] = "rumba-espacios";
constexpr int kVersionRumba = 1;

base::ListValue ElementosAJson(const std::vector<Elemento>& elementos) {
  base::ListValue lista;
  for (const Elemento& e : elementos) {
    base::DictValue dict;
    if (!e.titulo.empty()) {
      dict.Set("titulo", e.titulo);
    }
    switch (e.tipo) {
      case Elemento::Tipo::kPestana:
        dict.Set("url", e.url.spec());
        if (!e.nombre.empty()) {
          dict.Set("nombre", e.nombre);
        }
        break;
      case Elemento::Tipo::kCarpeta:
        dict.Set("carpeta", ElementosAJson(e.hijos));
        if (e.plegada) {
          dict.Set("plegada", true);
        }
        break;
      case Elemento::Tipo::kDividida:
        dict.Set("dividida", ElementosAJson(e.hijos));
        break;
    }
    lista.Append(std::move(dict));
  }
  return lista;
}

std::vector<Elemento> ElementosDeJson(const base::ListValue* lista,
                                      int profundidad = 0) {
  std::vector<Elemento> elementos;
  if (!lista || profundidad > kProfundidadMaxima) {
    return elementos;
  }
  for (const base::Value& valor : *lista) {
    const base::DictValue* dict = valor.GetIfDict();
    if (!dict) {
      continue;
    }
    Elemento e;
    if (const std::string* titulo = dict->FindString("titulo")) {
      e.titulo = *titulo;
    }
    if (const std::string* nombre = dict->FindString("nombre")) {
      e.nombre = *nombre;
    }
    if (const std::string* url = dict->FindString("url")) {
      GURL gurl(*url);
      // Las mismas que se traen de Arc: webs y archivos locales.
      if (!gurl.is_valid() ||
          !(gurl.SchemeIsHTTPOrHTTPS() || gurl.SchemeIsFile())) {
        continue;
      }
      e.tipo = Elemento::Tipo::kPestana;
      e.url = std::move(gurl);
    } else if (const base::ListValue* hijos = dict->FindList("carpeta")) {
      e.tipo = Elemento::Tipo::kCarpeta;
      e.hijos = ElementosDeJson(hijos, profundidad + 1);
      e.plegada = dict->FindBool("plegada").value_or(false);
    } else if (const base::ListValue* juntas = dict->FindList("dividida")) {
      e.tipo = Elemento::Tipo::kDividida;
      e.hijos = ElementosDeJson(juntas, profundidad + 1);
    } else {
      continue;
    }
    if (e.tipo == Elemento::Tipo::kDividida && e.hijos.empty()) {
      continue;
    }
    elementos.push_back(std::move(e));
  }
  return elementos;
}

void CarpetaAHtml(std::string_view titulo,
                  const std::vector<Elemento>& elementos,
                  int nivel,
                  std::string& html);

void ElementosAHtml(const std::vector<Elemento>& elementos,
                    int nivel,
                    std::string& html) {
  for (const Elemento& e : elementos) {
    switch (e.tipo) {
      case Elemento::Tipo::kPestana: {
        const std::string& titulo = e.nombre.empty() ? e.titulo : e.nombre;
        base::StrAppend(
            &html, {std::string(nivel * 4, ' '), "<DT><A HREF=\"",
                    base::EscapeForHTML(e.url.spec()), "\">",
                    base::EscapeForHTML(titulo.empty() ? e.url.spec() : titulo),
                    "</A>\n"});
        break;
      }
      case Elemento::Tipo::kCarpeta:
        CarpetaAHtml(e.titulo, e.hijos, nivel, html);
        break;
      case Elemento::Tipo::kDividida:
        // Los demás navegadores no guardan vistas divididas: van seguidas.
        ElementosAHtml(e.hijos, nivel, html);
        break;
    }
  }
}

void CarpetaAHtml(std::string_view titulo,
                  const std::vector<Elemento>& elementos,
                  int nivel,
                  std::string& html) {
  const std::string margen(nivel * 4, ' ');
  base::StrAppend(&html, {margen, "<DT><H3>", base::EscapeForHTML(titulo),
                          "</H3>\n", margen, "<DL><p>\n"});
  ElementosAHtml(elementos, nivel + 1, html);
  base::StrAppend(&html, {margen, "</DL><p>\n"});
}

}  // namespace

std::string EscribirMarcadoresHtml(const Datos& datos,
                                   std::string_view pines) {
  std::string html =
      "<!DOCTYPE NETSCAPE-Bookmark-file-1>\n"
      "<META HTTP-EQUIV=\"Content-Type\" CONTENT=\"text/html; "
      "charset=UTF-8\">\n"
      "<TITLE>Bookmarks</TITLE>\n"
      "<H1>Bookmarks</H1>\n"
      "<DL><p>\n";
  if (!datos.favoritos.empty()) {
    CarpetaAHtml(pines, datos.favoritos, 1, html);
  }
  for (const Espacio& espacio : datos.espacios) {
    if (!espacio.fijadas.empty()) {
      CarpetaAHtml(espacio.emoji.empty()
                       ? espacio.titulo
                       : base::StrCat({espacio.emoji, " ", espacio.titulo}),
                   espacio.fijadas, 1, html);
    }
  }
  html += "</DL><p>\n";
  return html;
}

std::string EscribirArchivoRumba(const Datos& datos) {
  base::DictValue raiz;
  raiz.Set("formato", kFormatoRumba);
  raiz.Set("version", kVersionRumba);
  raiz.Set("favoritos", ElementosAJson(datos.favoritos));
  base::ListValue espacios;
  for (const Espacio& espacio : datos.espacios) {
    base::DictValue dict;
    dict.Set("titulo", espacio.titulo);
    if (!espacio.emoji.empty()) {
      dict.Set("emoji", espacio.emoji);
    }
    if (espacio.color) {
      dict.Set("color", base::StringPrintf("#%02X%02X%02X",
                                           SkColorGetR(*espacio.color),
                                           SkColorGetG(*espacio.color),
                                           SkColorGetB(*espacio.color)));
    }
    dict.Set("fijadas", ElementosAJson(espacio.fijadas));
    dict.Set("abiertas", ElementosAJson(espacio.abiertas));
    if (espacio.id == datos.espacio_activo && !espacio.id.empty()) {
      dict.Set("activo", true);
    }
    espacios.Append(std::move(dict));
  }
  raiz.Set("espacios", std::move(espacios));
  return base::WriteJsonWithOptions(raiz, base::JSONWriter::OPTIONS_PRETTY_PRINT)
      .value_or(std::string());
}

std::optional<Datos> LeerArchivoRumba(std::string_view contenido) {
  std::optional<base::DictValue> raiz =
      base::JSONReader::ReadDict(contenido, base::JSON_PARSE_RFC);
  if (!raiz) {
    return std::nullopt;
  }
  const std::string* formato = raiz->FindString("formato");
  std::optional<int> version = raiz->FindInt("version");
  if (!formato || *formato != kFormatoRumba || !version ||
      *version > kVersionRumba) {
    return std::nullopt;
  }
  Datos datos;
  datos.favoritos = ElementosDeJson(raiz->FindList("favoritos"));
  const base::ListValue* espacios = raiz->FindList("espacios");
  if (!espacios) {
    return std::nullopt;
  }
  for (const base::Value& valor : *espacios) {
    const base::DictValue* dict = valor.GetIfDict();
    if (!dict) {
      continue;
    }
    Espacio espacio;
    espacio.id = base::NumberToString(datos.espacios.size() + 1);
    if (const std::string* titulo = dict->FindString("titulo")) {
      espacio.titulo = *titulo;
    }
    if (espacio.titulo.empty()) {
      espacio.titulo = "Espacio " + espacio.id;
    }
    if (const std::string* emoji = dict->FindString("emoji")) {
      espacio.emoji = *emoji;
    }
    if (const std::string* color = dict->FindString("color");
        color && color->size() == 7 && (*color)[0] == '#') {
      uint32_t rgb = 0;
      if (base::HexStringToUInt(std::string_view(*color).substr(1), &rgb)) {
        espacio.color = SkColorSetRGB((rgb >> 16) & 0xFF, (rgb >> 8) & 0xFF,
                                      rgb & 0xFF);
      }
    }
    espacio.fijadas = ElementosDeJson(dict->FindList("fijadas"));
    espacio.abiertas = ElementosDeJson(dict->FindList("abiertas"));
    if (dict->FindBool("activo").value_or(false)) {
      datos.espacio_activo = espacio.id;
    }
    datos.espacios.push_back(std::move(espacio));
  }
  if (datos.espacios.empty()) {
    return std::nullopt;
  }
  return datos;
}

std::vector<std::string> CopiasQueSobran(std::vector<CopiaGuardada> copias) {
  constexpr size_t kUltimas = 10;
  constexpr size_t kDias = 30;
  // De la más nueva a la más vieja.
  std::ranges::sort(copias, std::greater<>(), &CopiaGuardada::nombre);
  std::map<std::string, const CopiaGuardada*, std::greater<>> mejor_del_dia;
  for (const CopiaGuardada& copia : copias) {
    const CopiaGuardada*& mejor = mejor_del_dia[copia.nombre.substr(0, 10)];
    if (!mejor || copia.bytes > mejor->bytes) {
      mejor = &copia;
    }
  }
  std::set<std::string> guardar;
  for (size_t i = 0; i < std::min(kUltimas, copias.size()); ++i) {
    guardar.insert(copias[i].nombre);
  }
  size_t dias = 0;
  for (const auto& [dia, copia] : mejor_del_dia) {
    if (++dias > kDias) {
      break;
    }
    guardar.insert(copia->nombre);
  }
  std::vector<std::string> sobran;
  for (const CopiaGuardada& copia : copias) {
    if (!guardar.contains(copia.nombre)) {
      sobran.push_back(copia.nombre);
    }
  }
  return sobran;
}

}  // namespace rumba::arc
