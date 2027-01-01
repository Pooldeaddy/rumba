#include "rumba/importar_navegadores/importar_navegadores.h"

#include <algorithm>
#include <optional>
#include <string_view>
#include <utility>

#include "base/files/file_path.h"
#include "base/files/file_util.h"
#include "base/functional/bind.h"
#include "base/functional/callback.h"
#include "base/json/json_reader.h"
#include "base/memory/raw_ptr.h"
#include "base/memory/weak_ptr.h"
#include "base/path_service.h"
#include "base/strings/string_util.h"
#include "base/strings/utf_string_conversions.h"
#include "base/task/thread_pool.h"
#include "base/values.h"
#include "build/build_config.h"
#include "chrome/browser/bookmarks/bookmark_model_factory.h"
#include "chrome/browser/browser_process.h"
#include "chrome/browser/history/history_service_factory.h"
#include "chrome/browser/profiles/profile.h"
#include "components/bookmarks/browser/bookmark_model.h"
#include "components/bookmarks/browser/bookmark_node.h"
#include "components/bookmarks/common/bookmark_metrics.h"
#include "components/history/core/browser/history_service.h"
#include "components/history/core/browser/history_types.h"
#include "components/history/core/browser/url_row.h"
#include "components/keyed_service/core/service_access_type.h"
#include "rumba/importar_arc/aviso.h"
#include "rumba/importar_arc/lector_arc.h"
#include "url/gurl.h"
#include "rumba/idioma/idioma.h"

namespace rumba::importar_navegadores {

namespace {

// Páginas del historial que se traen de cada perfil, como mucho.
constexpr int kMaximoHistorial = 50000;
// Protección contra archivos de marcadores mal formados.
constexpr int kProfundidadMaxima = 32;

// Un navegador basado en Chromium: dónde guarda sus perfiles.
struct Conocido {
  const char16_t* nombre;
  int base;  // Clave de base::PathService.
  const char* ruta;
  // Opera guarda un único perfil directamente en esa carpeta.
  bool un_perfil = false;
};

constexpr Conocido kConocidos[] = {
#if BUILDFLAG(IS_WIN)
    {u"Google Chrome", base::DIR_LOCAL_APP_DATA, "Google/Chrome/User Data"},
    {u"Microsoft Edge", base::DIR_LOCAL_APP_DATA, "Microsoft/Edge/User Data"},
    {u"Brave", base::DIR_LOCAL_APP_DATA,
     "BraveSoftware/Brave-Browser/User Data"},
    {u"Vivaldi", base::DIR_LOCAL_APP_DATA, "Vivaldi/User Data"},
    {u"Chromium", base::DIR_LOCAL_APP_DATA, "Chromium/User Data"},
    {u"Opera", base::DIR_ROAMING_APP_DATA, "Opera Software/Opera Stable",
     true},
#elif BUILDFLAG(IS_MAC)
    {u"Google Chrome", base::DIR_APP_DATA, "Google/Chrome"},
    {u"Microsoft Edge", base::DIR_APP_DATA, "Microsoft Edge"},
    {u"Brave", base::DIR_APP_DATA, "BraveSoftware/Brave-Browser"},
    {u"Vivaldi", base::DIR_APP_DATA, "Vivaldi"},
    {u"Chromium", base::DIR_APP_DATA, "Chromium"},
    {u"Opera", base::DIR_APP_DATA, "com.operasoftware.Opera", true},
#endif
};

bool TieneDatos(const base::FilePath& carpeta) {
  return base::PathExists(carpeta.AppendASCII("Bookmarks")) ||
         base::PathExists(carpeta.AppendASCII("History"));
}

base::FilePath Ruta(const base::FilePath& base, std::string_view ruta) {
  base::FilePath resultado = base;
  size_t inicio = 0;
  while (inicio <= ruta.size()) {
    const size_t fin = std::min(ruta.find('/', inicio), ruta.size());
    resultado = resultado.AppendASCII(ruta.substr(inicio, fin - inicio));
    inicio = fin + 1;
  }
  return resultado;
}

// Perfiles de una carpeta «User Data»: los que dice Local State y tienen
// datos, «Default» primero.
void DetectarPerfiles(const Conocido& conocido,
                      const base::FilePath& datos,
                      std::vector<Fuente>& fuentes) {
  std::vector<std::pair<std::string, std::u16string>> perfiles;
  std::string texto;
  if (base::ReadFileToString(datos.AppendASCII("Local State"), &texto)) {
    std::optional<base::DictValue> estado =
        base::JSONReader::ReadDict(texto, base::JSON_PARSE_RFC);
    const base::DictValue* cache =
        estado ? estado->FindDictByDottedPath("profile.info_cache") : nullptr;
    if (cache) {
      for (auto [carpeta, info] : *cache) {
        // Solo carpetas sencillas dentro de «User Data».
        if (carpeta.empty() || carpeta.find_first_of("/\\:") !=
                                   std::string::npos ||
            carpeta == "." || carpeta == "..") {
          continue;
        }
        std::u16string nombre;
        if (const base::DictValue* dict = info.GetIfDict()) {
          if (const std::string* n = dict->FindString("name")) {
            nombre = base::UTF8ToUTF16(*n);
          }
        }
        perfiles.emplace_back(carpeta, nombre);
      }
    }
  }
  if (perfiles.empty()) {
    perfiles.emplace_back("Default", std::u16string());
  }
  std::sort(perfiles.begin(), perfiles.end(), [](const auto& a, const auto& b) {
    if ((a.first == "Default") != (b.first == "Default")) {
      return a.first == "Default";
    }
    return a.first < b.first;
  });
  std::vector<Fuente> encontradas;
  for (const auto& [carpeta, nombre] : perfiles) {
    const base::FilePath ruta = datos.AppendASCII(carpeta);
    if (!TieneDatos(ruta)) {
      continue;
    }
    Fuente fuente;
    fuente.nombre = conocido.nombre;
    fuente.perfil = nombre.empty() ? base::UTF8ToUTF16(carpeta) : nombre;
    fuente.carpeta = ruta;
    encontradas.push_back(std::move(fuente));
  }
  // Con un solo perfil no hace falta decir cuál.
  if (encontradas.size() == 1) {
    encontradas[0].perfil.clear();
  }
  std::move(encontradas.begin(), encontradas.end(),
            std::back_inserter(fuentes));
}

// Lo que se lee del disco antes de escribir en el perfil.
struct Lectura {
  Lectura() = default;
  Lectura(Lectura&&) = default;
  Lectura& operator=(Lectura&&) = default;
  ~Lectura() = default;

  std::optional<base::DictValue> marcadores;
  std::vector<arc::Pagina> historial;
  std::vector<arc::Extension> extensiones;
};

Lectura Leer(base::FilePath carpeta, bool marcadores, bool historial) {
  Lectura lectura;
  if (marcadores) {
    std::string texto;
    if (base::ReadFileToString(carpeta.AppendASCII("Bookmarks"), &texto)) {
      lectura.marcadores =
          base::JSONReader::ReadDict(texto, base::JSON_PARSE_RFC);
    }
    lectura.extensiones = arc::LeerExtensionesDePerfiles({carpeta});
  }
  if (historial) {
    lectura.historial = arc::LeerHistorialDeArchivo(
        carpeta.AppendASCII("History"), kMaximoHistorial);
  }
  return lectura;
}

class Escritor {
 public:
  explicit Escritor(bookmarks::BookmarkModel* modelo) : modelo_(modelo) {}

  // Carpeta `titulo` dentro de `padre`; si ya existe (se importa otra vez),
  // se reutiliza.
  const bookmarks::BookmarkNode* Carpeta(const bookmarks::BookmarkNode* padre,
                                         const std::u16string& titulo) {
    for (const auto& hijo : padre->children()) {
      if (hijo->is_folder() && hijo->GetTitle() == titulo) {
        return hijo.get();
      }
    }
    return modelo_->AddFolder(padre, padre->children().size(), titulo);
  }

  // Añade un enlace si la carpeta no lo tiene ya. Devuelve si lo añadió.
  bool Enlace(const bookmarks::BookmarkNode* carpeta,
              const std::u16string& titulo,
              const GURL& url) {
    if (!url.is_valid()) {
      return false;
    }
    for (const auto& hijo : carpeta->children()) {
      if (hijo->is_url() && hijo->url() == url) {
        return false;
      }
    }
    modelo_->AddURL(carpeta, carpeta->children().size(),
                    titulo.empty() ? base::UTF8ToUTF16(url.spec()) : titulo,
                    url);
    return true;
  }

  // Copia los hijos de un nodo del archivo Bookmarks de Chromium.
  int Copiar(const base::DictValue& nodo,
             const bookmarks::BookmarkNode* destino,
             int profundidad = 0) {
    const base::ListValue* hijos = nodo.FindList("children");
    if (!hijos || profundidad > kProfundidadMaxima) {
      return 0;
    }
    int copiados = 0;
    for (const base::Value& valor : *hijos) {
      const base::DictValue* hijo = valor.GetIfDict();
      if (!hijo) {
        continue;
      }
      const std::string* tipo = hijo->FindString("type");
      const std::string* nombre = hijo->FindString("name");
      const std::u16string titulo =
          nombre ? base::UTF8ToUTF16(*nombre) : std::u16string();
      if (tipo && *tipo == "url") {
        const std::string* url = hijo->FindString("url");
        if (url && Enlace(destino, titulo, GURL(*url))) {
          ++copiados;
        }
      } else if (tipo && *tipo == "folder") {
        copiados += Copiar(*hijo, Carpeta(destino, titulo), profundidad + 1);
      }
    }
    return copiados;
  }

 private:
  raw_ptr<bookmarks::BookmarkModel> modelo_;
};

// Marcadores → Otros marcadores → «Importado de <navegador>»: los de su barra
// directamente, y sus otras carpetas raíz y sus extensiones como carpetas.
bool EscribirMarcadores(Profile* perfil,
                        const Fuente& fuente,
                        const Lectura& lectura,
                        int64_t* carpeta,
                        Resultado& resultado) {
  bookmarks::BookmarkModel* modelo =
      BookmarkModelFactory::GetForBrowserContext(perfil);
  if (!modelo || !modelo->loaded()) {
    return false;
  }
  std::u16string titulo =
      (idioma::Texto(u"Importado de ", u"Imported from ")) + fuente.nombre;
  if (!fuente.perfil.empty()) {
    titulo += u" (" + fuente.perfil + u")";
  }
  Escritor escritor(modelo);
  const bookmarks::BookmarkNode* raiz =
      escritor.Carpeta(modelo->other_node(), titulo);
  int copiados = 0;
  if (lectura.marcadores) {
    if (const base::DictValue* raices = lectura.marcadores->FindDict("roots")) {
      if (const base::DictValue* barra = raices->FindDict("bookmark_bar")) {
        copiados += escritor.Copiar(*barra, raiz);
      }
      struct Otra {
        const char* clave;
        const char16_t* es;
        const char16_t* en;
      };
      static constexpr Otra kOtras[] = {
          {"other", u"Otros marcadores", u"Other bookmarks"},
          {"synced", u"Marcadores del móvil", u"Mobile bookmarks"},
      };
      for (const Otra& otra : kOtras) {
        const base::DictValue* nodo = raices->FindDict(otra.clave);
        const base::ListValue* hijos = nodo ? nodo->FindList("children")
                                            : nullptr;
        if (hijos && !hijos->empty()) {
          copiados +=
              escritor.Copiar(*nodo, escritor.Carpeta(raiz, idioma::Texto(otra.es, otra.en)));
        }
      }
    }
  }
  if (!lectura.extensiones.empty()) {
    const bookmarks::BookmarkNode* de_extensiones =
        escritor.Carpeta(raiz, idioma::Texto(u"Extensiones", u"Extensions"));
    for (const arc::Extension& extension : lectura.extensiones) {
      if (escritor.Enlace(de_extensiones, base::UTF8ToUTF16(extension.nombre),
                          GURL("https://chromewebstore.google.com/detail/" +
                               extension.id))) {
        ++copiados;
      }
    }
  }
  // Si no había nada (ni siquiera de una importación anterior), fuera la
  // carpeta vacía.
  if (raiz->children().empty()) {
    modelo->Remove(raiz, bookmarks::metrics::BookmarkEditSource::kOther,
                   FROM_HERE);
  } else {
    *carpeta = raiz->id();
    resultado.carpeta = titulo;
  }
  resultado.marcadores = copiados;
  return copiados > 0 || lectura.marcadores.has_value();
}

bool EscribirHistorial(Profile* perfil, const std::vector<arc::Pagina>& paginas) {
  if (paginas.empty()) {
    return false;
  }
  history::HistoryService* servicio = HistoryServiceFactory::GetForProfile(
      perfil, ServiceAccessType::EXPLICIT_ACCESS);
  if (!servicio) {
    return false;
  }
  history::URLRows filas;
  filas.reserve(paginas.size());
  for (const arc::Pagina& pagina : paginas) {
    history::URLRow fila(pagina.url);
    fila.set_title(pagina.titulo);
    fila.set_visit_count(std::max(pagina.visitas, 1));
    fila.set_typed_count(pagina.tecleada);
    fila.set_last_visit(pagina.ultima_visita);
    filas.push_back(std::move(fila));
  }
  // Cualquiera de los orígenes de importación marca esas visitas como
  // importadas; Chromium no tiene uno genérico.
  servicio->AddPagesWithDetails(filas, history::SOURCE_FIREFOX_IMPORTED);
  return true;
}

void Escribir(base::WeakPtr<Profile> perfil,
              Fuente fuente,
              base::OnceCallback<void(const Resultado&)> hecho,
              Lectura lectura) {
  if (!perfil) {
    std::move(hecho).Run(Resultado());
    return;
  }
  int64_t carpeta = -1;
  Resultado resultado;
  resultado.bien =
      EscribirMarcadores(perfil.get(), fuente, lectura, &carpeta, resultado);
  // Y al lateral, como carpeta del espacio, que es donde se ven.
  if (carpeta >= 0) {
    importar_arc::MarcadoresACarpetas(perfil.get(), carpeta);
  }
  if (EscribirHistorial(perfil.get(), lectura.historial)) {
    resultado.bien = true;
    resultado.historial = static_cast<int>(lectura.historial.size());
  }
  std::move(hecho).Run(resultado);
}

}  // namespace

std::vector<Fuente> Detectar() {
  std::vector<Fuente> fuentes;
  if (!arc::BuscarCarpeta().empty()) {
    Fuente de_arc;
    de_arc.nombre = u"Arc";
    de_arc.arc = true;
    fuentes.push_back(std::move(de_arc));
  }
  for (const Conocido& conocido : kConocidos) {
    base::FilePath base;
    if (!base::PathService::Get(conocido.base, &base)) {
      continue;
    }
    const base::FilePath datos = Ruta(base, conocido.ruta);
    if (!base::DirectoryExists(datos)) {
      continue;
    }
    if (conocido.un_perfil) {
      if (TieneDatos(datos)) {
        Fuente fuente;
        fuente.nombre = conocido.nombre;
        fuente.carpeta = datos;
        fuentes.push_back(std::move(fuente));
      }
      continue;
    }
    DetectarPerfiles(conocido, datos, fuentes);
  }
  return fuentes;
}

void Importar(Profile* perfil,
              const Fuente& fuente,
              bool marcadores,
              bool historial,
              base::OnceCallback<void(const Resultado&)> hecho) {
  if (fuente.arc) {
    // Arc trae espacios y pestañas: lo hace la ventana del navegador
    // (selector de espacios), como desde la bienvenida.
    importar_arc::Pedir(perfil);
    Resultado resultado;
    resultado.bien = true;
    std::move(hecho).Run(resultado);
    return;
  }
  base::ThreadPool::PostTaskAndReplyWithResult(
      FROM_HERE, {base::MayBlock(), base::TaskPriority::USER_VISIBLE},
      base::BindOnce(&Leer, fuente.carpeta, marcadores, historial),
      base::BindOnce(&Escribir, perfil->GetWeakPtr(), fuente,
                     std::move(hecho)));
}

}  // namespace rumba::importar_navegadores
