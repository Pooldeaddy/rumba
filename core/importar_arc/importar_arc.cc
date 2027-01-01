#include "rumba/importar_arc/importar_arc.h"

#include <algorithm>
#include <iterator>
#include <map>
#include <optional>
#include <set>
#include <string>
#include <utility>
#include <vector>

#include "base/functional/bind.h"
#include "base/memory/raw_ptr.h"
#include "base/memory/weak_ptr.h"
#include "base/strings/utf_string_conversions.h"
#include "base/task/single_thread_task_runner.h"
#include "base/task/thread_pool.h"
#include "base/time/time.h"
#include "base/timer/timer.h"
#include "chrome/browser/bookmarks/bookmark_model_factory.h"
#include "chrome/browser/history/history_service_factory.h"
#include "chrome/browser/profiles/profile.h"
#include "chrome/browser/ui/browser_tabrestore.h"
#include "chrome/browser/ui/browser_window/public/browser_window_interface.h"
#include "chrome/browser/ui/browser_window/public/browser_window_interface_iterator.h"
#include "chrome/browser/ui/tabs/split_tab_metrics.h"
#include "chrome/browser/ui/tabs/tab_enums.h"
#include "chrome/browser/ui/tabs/tab_group_model.h"
#include "chrome/browser/ui/tabs/tab_strip_model.h"
#include "chrome/browser/ui/tabs/tab_strip_model_observer.h"
#include "chrome/common/webui_url_constants.h"
#include "components/bookmarks/browser/bookmark_model.h"
#include "components/bookmarks/browser/bookmark_model_observer.h"
#include "components/bookmarks/browser/bookmark_node.h"
#include "components/bookmarks/browser/bookmark_utils.h"
#include "components/history/core/browser/history_service.h"
#include "components/history/core/browser/url_row.h"
#include "components/keyed_service/core/service_access_type.h"
#include "components/sessions/core/serialized_navigation_entry.h"
#include "components/sessions/core/serialized_user_agent_override.h"
#include "components/split_tabs/split_tab_id.h"
#include "components/split_tabs/split_tab_visual_data.h"
#include "components/tab_groups/tab_group_color.h"
#include "components/tab_groups/tab_group_id.h"
#include "components/tab_groups/tab_group_visual_data.h"
#include "components/tabs/public/tab_group.h"
#include "components/tabs/public/tab_interface.h"
#include "content/public/browser/web_contents.h"
#include "rumba/carpetas/carpetas.h"
#include "rumba/importar_arc/lector_arc.h"
#include "rumba/importar_arc/lector_zen.h"
#include "ui/base/page_transition_types.h"
#include "ui/gfx/color_utils.h"
#include "ui/gfx/range/range.h"

namespace rumba::importar_arc {
namespace {

using arc::Elemento;
using tab_groups::TabGroupColorId;

// Páginas del historial de Arc que se traen, como mucho.
constexpr int kMaximoHistorial = 50000;

struct Lectura {
  Lectura() = default;
  Lectura(Lectura&&) = default;
  Lectura& operator=(Lectura&&) = default;
  ~Lectura() = default;

  std::optional<arc::Datos> datos;
  std::vector<arc::Pagina> historial;
  std::vector<arc::Extension> extensiones;
};

Lectura LeerArc() {
  Lectura lectura;
  const base::FilePath carpeta = arc::BuscarCarpeta();
  if (carpeta.empty()) {
    return lectura;
  }
  lectura.datos = arc::Leer(carpeta);
  if (lectura.datos) {
    // El de todos los perfiles, de la visita más reciente a la más antigua.
    const std::vector<std::string> perfiles =
        arc::CarpetasDePerfiles(carpeta, *lectura.datos);
    for (const std::string& perfil : perfiles) {
      std::vector<arc::Pagina> paginas =
          arc::LeerHistorial(carpeta, perfil, kMaximoHistorial);
      std::move(paginas.begin(), paginas.end(),
                std::back_inserter(lectura.historial));
    }
    if (perfiles.size() > 1) {
      std::stable_sort(lectura.historial.begin(), lectura.historial.end(),
                       [](const arc::Pagina& a, const arc::Pagina& b) {
                         return a.ultima_visita > b.ultima_visita;
                       });
      if (lectura.historial.size() > kMaximoHistorial) {
        lectura.historial.resize(kMaximoHistorial);
      }
    }
    lectura.extensiones = arc::LeerExtensiones(carpeta, perfiles);
  }
  return lectura;
}

// Las pestañas de una lista, sacadas de carpetas y vistas divididas, en
// orden.
void Aplanar(const std::vector<Elemento>& elementos,
             std::vector<const Elemento*>& destino) {
  for (const Elemento& e : elementos) {
    if (e.tipo == Elemento::Tipo::kPestana) {
      destino.push_back(&e);
    } else {
      Aplanar(e.hijos, destino);
    }
  }
}

// De los 9 colores de grupo de Chromium, el más parecido por tono.
TabGroupColorId ColorParecido(SkColor color) {
  color_utils::HSL hsl;
  color_utils::SkColorToHSL(color, &hsl);
  if (hsl.s < 0.15) {
    return TabGroupColorId::kGrey;
  }
  struct Tono {
    double grados;
    TabGroupColorId color;
  };
  static constexpr Tono kTonos[] = {
      {0, TabGroupColorId::kRed},      {30, TabGroupColorId::kOrange},
      {55, TabGroupColorId::kYellow},  {125, TabGroupColorId::kGreen},
      {185, TabGroupColorId::kCyan},   {220, TabGroupColorId::kBlue},
      {275, TabGroupColorId::kPurple}, {325, TabGroupColorId::kPink},
      {360, TabGroupColorId::kRed},
  };
  const double grados = hsl.h * 360;
  const Tono* mejor = &kTonos[0];
  for (const Tono& tono : kTonos) {
    if (std::abs(tono.grados - grados) < std::abs(mejor->grados - grados)) {
      mejor = &tono;
    }
  }
  return mejor->color;
}

// Un color con el tono de cada color de grupo, que ColorParecido() vuelve a
// convertir en el mismo.
SkColor ColorDe(TabGroupColorId id) {
  struct Tono {
    TabGroupColorId color;
    double grados;
  };
  static constexpr Tono kTonos[] = {
      {TabGroupColorId::kRed, 0},     {TabGroupColorId::kOrange, 30},
      {TabGroupColorId::kYellow, 55}, {TabGroupColorId::kGreen, 125},
      {TabGroupColorId::kCyan, 185},  {TabGroupColorId::kBlue, 220},
      {TabGroupColorId::kPurple, 275}, {TabGroupColorId::kPink, 325},
  };
  for (const Tono& tono : kTonos) {
    if (tono.color == id) {
      return color_utils::HSLToSkColor({tono.grados / 360, 0.6, 0.5},
                                       SK_AlphaOPAQUE);
    }
  }
  return SkColorSetRGB(0x80, 0x80, 0x80);  // Gris.
}

// Para los espacios sin tema: el primero que aún no use otro espacio.
TabGroupColorId ColorLibre(const std::set<TabGroupColorId>& usados) {
  static constexpr TabGroupColorId kOrden[] = {
      TabGroupColorId::kBlue,   TabGroupColorId::kOrange,
      TabGroupColorId::kGreen,  TabGroupColorId::kPurple,
      TabGroupColorId::kPink,   TabGroupColorId::kCyan,
      TabGroupColorId::kYellow, TabGroupColorId::kRed,
      TabGroupColorId::kGrey,
  };
  for (TabGroupColorId color : kOrden) {
    if (!usados.contains(color)) {
      return color;
    }
  }
  return TabGroupColorId::kBlue;
}

// Añade una pestaña sin cargar, con una sola entrada de historial.
content::WebContents* AnadirPestana(BrowserWindowInterface* ventana,
                   const GURL& url,
                   const std::string& titulo,
                   int indice,
                   std::optional<tab_groups::TabGroupId> grupo,
                   bool fijar,
                   const std::string& nombre = std::string()) {
  std::map<std::string, std::string> datos;
  if (!nombre.empty()) {
    datos[carpetas::kClaveNombre] = nombre;
  }
  sessions::SerializedNavigationEntry entrada;
  entrada.set_index(0);
  entrada.set_virtual_url(url);
  entrada.set_original_request_url(url);
  entrada.set_title(base::UTF8ToUTF16(titulo));
  entrada.set_transition_type(ui::PAGE_TRANSITION_AUTO_BOOKMARK);
  entrada.set_timestamp(base::Time::Now());
  std::vector<sessions::SerializedNavigationEntry> entradas = {entrada};
  return chrome::AddRestoredTab(
      ventana, entradas, indice, /*selected_navigation=*/0,
      /*extension_app_id=*/std::string(), grupo,
      /*select=*/false, fijar, base::TimeTicks(), base::Time(),
      /*storage_namespace=*/nullptr, sessions::SerializedUserAgentOverride(),
      datos, /*from_session_restore=*/false,
      /*is_active_browser=*/std::nullopt);
}

// El servicio de grupos guardados de Chromium devuelve a veces a un grupo
// recién creado su aspecto inicial, sin nombre. Durante unos segundos se le
// vuelve a poner (como hace el selector de espacios).
class GuardaAspecto : public TabStripModelObserver {
 public:
  GuardaAspecto(TabStripModel* modelo,
                std::map<tab_groups::TabGroupId, tab_groups::TabGroupVisualData>
                    aspectos)
      : modelo_(modelo), aspectos_(std::move(aspectos)) {
    modelo_->AddObserver(this);
    fin_.Start(FROM_HERE, base::Seconds(5),
               base::BindOnce([](GuardaAspecto* g) { delete g; },
                              base::Unretained(this)));
  }

  void OnTabGroupChanged(const TabGroupChange& cambio) override {
    if (cambio.type != TabGroupChange::kVisualsChanged ||
        !aspectos_.contains(cambio.group)) {
      return;
    }
    // No se puede tocar el modelo dentro de su aviso.
    base::SingleThreadTaskRunner::GetCurrentDefault()->PostTask(
        FROM_HERE, base::BindOnce(&GuardaAspecto::Reponer,
                                  weak_factory_.GetWeakPtr(), cambio.group));
  }

  void OnTabStripModelDestroyed(TabStripModel* modelo) override {
    modelo_ = nullptr;
  }

 private:
  void Reponer(tab_groups::TabGroupId grupo) {
    if (!modelo_ || !modelo_->group_model()->ContainsTabGroup(grupo)) {
      return;
    }
    const tab_groups::TabGroupVisualData& deseado = aspectos_.at(grupo);
    const tab_groups::TabGroupVisualData* actual =
        modelo_->group_model()->GetTabGroup(grupo)->visual_data();
    if (actual->title() != deseado.title() ||
        actual->color() != deseado.color()) {
      modelo_->ChangeTabGroupVisuals(grupo, deseado, /*is_customized=*/true);
    }
  }

  raw_ptr<TabStripModel> modelo_;
  std::map<tab_groups::TabGroupId, tab_groups::TabGroupVisualData> aspectos_;
  base::OneShotTimer fin_;
  base::WeakPtrFactory<GuardaAspecto> weak_factory_{this};
};

// Deja en Marcadores → «Arc» → «Extensiones» un enlace a cada extensión que
// había en Arc. Espera a que los marcadores estén cargados.
class Marcadores : public bookmarks::BookmarkModelObserver {
 public:
  static void Guardar(bookmarks::BookmarkModel* modelo,
                      std::vector<arc::Extension> extensiones) {
    if (!modelo || extensiones.empty()) {
      return;
    }
    auto* m = new Marcadores(modelo, std::move(extensiones));
    if (modelo->loaded()) {
      m->Escribir();
    }
  }

  ~Marcadores() override {
    if (modelo_) {
      modelo_->RemoveObserver(this);
    }
  }

  void BookmarkModelLoaded(bool ids_reassigned) override { Escribir(); }
  void BookmarkModelBeingDeleted() override {
    modelo_->RemoveObserver(this);
    modelo_ = nullptr;
    if (!escrito_) {
      delete this;
    }
  }
  void BookmarkNodeMoved(const bookmarks::BookmarkNode*, size_t,
                         const bookmarks::BookmarkNode*, size_t) override {}
  void BookmarkNodeAdded(const bookmarks::BookmarkNode*,
                         size_t,
                         bool) override {}
  void BookmarkNodeRemoved(const bookmarks::BookmarkNode*,
                           size_t,
                           const bookmarks::BookmarkNode*,
                           const std::set<GURL>&,
                           const base::Location&) override {}
  void BookmarkNodeChanged(const bookmarks::BookmarkNode*) override {}
  void BookmarkNodeFaviconChanged(const bookmarks::BookmarkNode*) override {}
  void BookmarkNodeChildrenReordered(const bookmarks::BookmarkNode*) override {
  }
  void BookmarkAllUserNodesRemoved(const std::set<GURL>&,
                                   const base::Location&) override {}

 private:
  Marcadores(bookmarks::BookmarkModel* modelo,
             std::vector<arc::Extension> extensiones)
      : modelo_(modelo), extensiones_(std::move(extensiones)) {
    modelo_->AddObserver(this);
  }
  void Escribir() {
    if (escrito_ || !modelo_) {
      return;
    }
    escrito_ = true;
    // Enlaces a su página de la Chrome Web Store, para volver a instalarlas
    // con un clic.
    const bookmarks::BookmarkNode* carpeta =
        Carpeta(Carpeta(modelo_->other_node(), "Arc"), "Extensiones");
    for (const arc::Extension& extension : extensiones_) {
      const GURL url("https://chromewebstore.google.com/detail/" +
                     extension.id);
      if (!Contiene(carpeta, url)) {
        modelo_->AddURL(carpeta, carpeta->children().size(),
                        base::UTF8ToUTF16(extension.nombre), url);
      }
    }
    // Se borra fuera del aviso del modelo.
    base::SingleThreadTaskRunner::GetCurrentDefault()->DeleteSoon(FROM_HERE,
                                                                  this);
  }

  // Si se importa otra vez, se reutilizan las carpetas y no se repiten los
  // enlaces que ya están.
  const bookmarks::BookmarkNode* Carpeta(const bookmarks::BookmarkNode* padre,
                                         const std::string& titulo) {
    const std::u16string nombre = base::UTF8ToUTF16(titulo);
    for (const auto& hijo : padre->children()) {
      if (hijo->is_folder() && hijo->GetTitle() == nombre) {
        return hijo.get();
      }
    }
    return modelo_->AddFolder(padre, padre->children().size(), nombre);
  }

  static bool Contiene(const bookmarks::BookmarkNode* carpeta, const GURL& url) {
    for (const auto& hijo : carpeta->children()) {
      if (hijo->is_url() && hijo->url() == url) {
        return true;
      }
    }
    return false;
  }

  raw_ptr<bookmarks::BookmarkModel> modelo_;
  std::vector<arc::Extension> extensiones_;
  bool escrito_ = false;
};

void GuardarHistorial(Profile* perfil, const std::vector<arc::Pagina>& paginas) {
  if (paginas.empty()) {
    return;
  }
  history::HistoryService* historial = HistoryServiceFactory::GetForProfile(
      perfil, ServiceAccessType::EXPLICIT_ACCESS);
  if (!historial) {
    return;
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
  // Chromium no tiene un origen «importado» genérico; cualquiera de los de
  // importación hace que esas visitas cuenten como importadas.
  historial->AddPagesWithDetails(filas, history::SOURCE_SAFARI_IMPORTED);
}

bool EsNuevaPestana(content::WebContents* contenido) {
  const GURL url = contenido->GetVisibleURL();
  return url.is_empty() || url == GURL(chrome::kChromeUINewTabURL) ||
         url == GURL(chrome::kChromeUINewTabPageURL) ||
         url.spec() == "about:blank";
}

void Dividir(TabStripModel* modelo, const std::vector<tabs::TabHandle>& juntas) {
  modelo->AddToNewSplit(
      juntas,
      split_tabs::SplitTabVisualData(split_tabs::SplitTabLayout::kSideBySide),
      split_tabs::SplitTabCreatedSource::kTabContextMenu);
}

// Pone en un espacio lo que tenía en Arc.
class RellenarEspacio {
 public:
  RellenarEspacio(BrowserWindowInterface* ventana,
                  const tab_groups::TabGroupId& grupo)
      : ventana_(ventana),
        modelo_(ventana->GetTabStripModel()),
        grupo_(grupo) {
    // Si el espacio ya existe (se importa otra vez), no se repiten las
    // pestañas que ya tiene.
    if (modelo_->group_model()->ContainsTabGroup(grupo_)) {
      const gfx::Range rango =
          modelo_->group_model()->GetTabGroup(grupo_)->ListTabs();
      for (size_t i = rango.start(); i < rango.end(); ++i) {
        const int indice = static_cast<int>(i);
        const tabs::TabHandle pestana =
            modelo_->GetTabAtIndex(indice)->GetHandle();
        content::WebContents* const contenido =
            modelo_->GetWebContentsAt(indice);
        ya_.emplace(carpetas::PaginaFijada(contenido).url, pestana);
        ya_.emplace(contenido->GetVisibleURL(), pestana);
      }
    }
  }

  // Las webs fijadas, con sus carpetas.
  std::vector<carpetas::Rama> Fijadas(const std::vector<Elemento>& elementos) {
    std::vector<carpetas::Rama> ramas;
    for (const Elemento& e : elementos) {
      if (e.tipo == Elemento::Tipo::kCarpeta) {
        carpetas::Rama carpeta;
        carpeta.nombre =
            base::UTF8ToUTF16(e.titulo.empty() ? "Carpeta" : e.titulo);
        carpeta.plegada = e.plegada;
        carpeta.hijos = Fijadas(e.hijos);
        ramas.push_back(std::move(carpeta));
        continue;
      }
      for (const tabs::TabHandle& pestana : Pestanas(e)) {
        carpetas::Rama rama;
        rama.pestana = pestana;
        ramas.push_back(std::move(rama));
      }
    }
    return ramas;
  }

  // Las de «hoy», sin fijar. Los archivos de las primeras versiones de Rumba
  // traen aquí también las carpetas: esas sí quedan fijadas, en `fijadas`.
  void Abiertas(const std::vector<Elemento>& elementos,
                std::vector<carpetas::Rama>& fijadas) {
    for (const Elemento& e : elementos) {
      if (e.tipo == Elemento::Tipo::kCarpeta) {
        for (carpetas::Rama& rama : Fijadas({e})) {
          fijadas.push_back(std::move(rama));
        }
      } else {
        Pestanas(e);
      }
    }
  }

 private:
  // Una pestaña, o las de una vista dividida.
  std::vector<tabs::TabHandle> Pestanas(const Elemento& elemento) {
    if (elemento.tipo == Elemento::Tipo::kPestana) {
      const std::optional<tabs::TabHandle> pestana = Poner(elemento);
      return pestana ? std::vector<tabs::TabHandle>{*pestana}
                     : std::vector<tabs::TabHandle>();
    }
    std::vector<const Elemento*> dentro;
    Aplanar(elemento.hijos, dentro);
    std::vector<tabs::TabHandle> pestanas;
    for (const Elemento* e : dentro) {
      if (const std::optional<tabs::TabHandle> pestana = Poner(*e)) {
        pestanas.push_back(*pestana);
      }
    }
    // Las vistas divididas de Arc pasan a ser vistas divididas de Rumba, con
    // hasta cuatro pestañas; si Arc tenía más, las demás quedan detrás,
    // sueltas.
    std::vector<tabs::TabHandle> juntas;
    for (const tabs::TabHandle& pestana : pestanas) {
      if (static_cast<int>(juntas.size()) < split_tabs::kRumbaMaxPaneles &&
          !EnVista(pestana)) {
        juntas.push_back(pestana);
      }
    }
    if (juntas.size() >= 2) {
      Dividir(modelo_, juntas);
    }
    return pestanas;
  }

  bool EnVista(const tabs::TabHandle& pestana) const {
    return modelo_->GetSplitForTab(modelo_->GetIndexOfTab(pestana)).has_value();
  }

  // Nada si esa página ya ha salido en el espacio.
  std::optional<tabs::TabHandle> Poner(const Elemento& e) {
    if (!puestas_.insert(e.url).second) {
      return std::nullopt;
    }
    if (const auto it = ya_.find(e.url); it != ya_.end()) {
      return it->second;
    }
    TabGroupModel* const grupos = modelo_->group_model();
    const int indice =
        grupos->ContainsTabGroup(grupo_)
            ? static_cast<int>(grupos->GetTabGroup(grupo_)->ListTabs().end())
            : modelo_->count();
    content::WebContents* const contenido = AnadirPestana(
        ventana_, e.url, e.titulo, indice, grupo_, /*fijar=*/false, e.nombre);
    const int en = contenido ? modelo_->GetIndexOfWebContents(contenido)
                             : TabStripModel::kNoTab;
    return en == TabStripModel::kNoTab
               ? std::nullopt
               : std::make_optional(modelo_->GetTabAtIndex(en)->GetHandle());
  }

  const raw_ptr<BrowserWindowInterface> ventana_;
  const raw_ptr<TabStripModel> modelo_;
  const tab_groups::TabGroupId grupo_;
  std::map<GURL, tabs::TabHandle> ya_;
  std::set<GURL> puestas_;
};

void Aplicar(base::WeakPtr<BrowserWindowInterface> ventana, Lectura lectura) {
  if (!ventana || !lectura.datos) {
    return;
  }
  const arc::Datos& datos = *lectura.datos;
  TabStripModel* modelo = ventana->GetTabStripModel();
  TabGroupModel* grupos = modelo->group_model();
  if (!grupos) {
    return;
  }

  // Si la ventana solo tiene una pestaña nueva vacía, se cierra al final.
  std::optional<tabs::TabHandle> vacia;
  if (modelo->count() == 1 && EsNuevaPestana(modelo->GetWebContentsAt(0))) {
    vacia = modelo->GetTabAtIndex(0)->GetHandle();
  }

  // Favoritos → pestañas fijadas, sin repetir las que ya están.
  std::set<GURL> fijadas;
  for (int i = 0; i < modelo->IndexOfFirstNonPinnedTab(); ++i) {
    fijadas.insert(modelo->GetWebContentsAt(i)->GetVisibleURL());
  }
  auto anadir_favorito = [&](const Elemento& f) {
    return fijadas.insert(f.url).second
               ? AnadirPestana(ventana.get(), f.url, f.titulo,
                               modelo->IndexOfFirstNonPinnedTab(),
                               std::nullopt, /*fijar=*/true, f.nombre)
               : nullptr;
  };
  for (const Elemento& elemento : datos.favoritos) {
    std::vector<const Elemento*> favoritos;
    if (elemento.tipo == Elemento::Tipo::kPestana) {
      favoritos.push_back(&elemento);
    } else {
      Aplanar(elemento.hijos, favoritos);
    }
    std::vector<int> nuevas;
    for (const Elemento* f : favoritos) {
      if (content::WebContents* const contenido = anadir_favorito(*f)) {
        nuevas.push_back(modelo->GetIndexOfWebContents(contenido));
      }
    }
    if (elemento.tipo == Elemento::Tipo::kDividida && nuevas.size() >= 2) {
      // Hasta cuatro, seguidas.
      std::vector<tabs::TabHandle> juntas = {
          modelo->GetTabAtIndex(nuevas[0])->GetHandle()};
      for (size_t i = 1; i < nuevas.size() &&
                         static_cast<int>(juntas.size()) <
                             split_tabs::kRumbaMaxPaneles &&
                         nuevas[i] == nuevas[i - 1] + 1;
           ++i) {
        juntas.push_back(modelo->GetTabAtIndex(nuevas[i])->GetHandle());
      }
      if (juntas.size() >= 2) {
        Dividir(modelo, juntas);
      }
    }
  }

  // Espacios que ya hay en la ventana, por nombre, y sus colores.
  std::map<std::u16string, tab_groups::TabGroupId> existentes;
  std::set<TabGroupColorId> usados;
  for (const tab_groups::TabGroupId& g : grupos->ListTabGroups()) {
    if (modelo->IsEphemeralTabGroup(g)) {
      continue;
    }
    const tab_groups::TabGroupVisualData* v =
        grupos->GetTabGroup(g)->visual_data();
    existentes.emplace(v->title(), g);
    usados.insert(v->color());
  }

  std::map<tab_groups::TabGroupId, tab_groups::TabGroupVisualData> aspectos;
  std::optional<tab_groups::TabGroupId> activo;
  // Perfiles de Arc cuyos favoritos ya se han puesto en un espacio.
  std::set<std::string> perfiles_con_favoritos;
  for (const arc::Espacio& espacio : datos.espacios) {
    std::u16string titulo = base::UTF8ToUTF16(
        espacio.emoji.empty() ? espacio.titulo
                              : espacio.emoji + " " + espacio.titulo);

    // Un espacio con el mismo nombre (el «Personal» del primer arranque) se
    // completa en vez de repetirse.
    auto existente = existentes.find(titulo);
    const bool nuevo = existente == existentes.end();
    const tab_groups::TabGroupId grupo =
        nuevo ? tab_groups::TabGroupId::GenerateNew() : existente->second;

    RellenarEspacio rellenar(ventana.get(), grupo);
    std::vector<carpetas::Rama> webs_fijadas;
    // Los favoritos de otro perfil de Arc van al principio de su primer
    // espacio: los favoritos de Rumba son los del perfil por defecto.
    if (!espacio.perfil.empty() &&
        perfiles_con_favoritos.insert(espacio.perfil).second) {
      auto favoritos_perfil = datos.favoritos_otros.find(espacio.perfil);
      if (favoritos_perfil != datos.favoritos_otros.end()) {
        webs_fijadas = rellenar.Fijadas(favoritos_perfil->second);
      }
    }
    std::vector<carpetas::Rama> suyas = rellenar.Fijadas(espacio.fijadas);
    std::move(suyas.begin(), suyas.end(), std::back_inserter(webs_fijadas));
    rellenar.Abiertas(espacio.abiertas, webs_fijadas);
    if (!grupos->ContainsTabGroup(grupo)) {
      // Los grupos de Chromium no pueden estar vacíos.
      AnadirPestana(ventana.get(), GURL(chrome::kChromeUINewTabURL),
                    std::string(), modelo->count(), grupo, /*fijar=*/false);
    }
    if (!grupos->ContainsTabGroup(grupo)) {
      continue;
    }
    // Si el espacio ya tenía una carpeta con el mismo nombre en el mismo
    // sitio, se completa.
    carpetas::Anadir(modelo, grupo, webs_fijadas);

    if (nuevo) {
      const TabGroupColorId color = espacio.color
                                        ? ColorParecido(*espacio.color)
                                        : ColorLibre(usados);
      usados.insert(color);
      tab_groups::TabGroupVisualData aspecto(titulo, color);
      modelo->ChangeTabGroupVisuals(grupo, aspecto, /*is_customized=*/true);
      aspectos.emplace(grupo, aspecto);
      existentes.emplace(titulo, grupo);
    }
    if (espacio.id == datos.espacio_activo || !activo) {
      activo = grupo;
    }
  }

  if (vacia) {
    const int indice = modelo->GetIndexOfTab(*vacia);
    if (indice != TabStripModel::kNoTab && modelo->count() > 1) {
      modelo->CloseWebContentsAt(indice, TabCloseTypes::CLOSE_NONE);
    }
  }

  if (activo && grupos->ContainsTabGroup(*activo)) {
    modelo->EnterFocusMode(*activo);
    modelo->ActivateTabAt(
        static_cast<int>(grupos->GetTabGroup(*activo)->ListTabs().start()));
  }
  if (!aspectos.empty()) {
    new GuardaAspecto(modelo, std::move(aspectos));
  }

  Profile* perfil = ventana->GetProfile();
  Marcadores::Guardar(BookmarkModelFactory::GetForBrowserContext(perfil),
                      std::move(lectura.extensiones));
  GuardarHistorial(perfil, lectura.historial);
}

// La última ventana normal de ese perfil, que es la que se está usando.
BrowserWindowInterface* VentanaDe(Profile* perfil) {
  BrowserWindowInterface* ventana = nullptr;
  ForEachCurrentBrowserWindowInterfaceOrderedByActivation(
      [&](BrowserWindowInterface* una) {
        if (una->GetProfile() == perfil &&
            una->GetType() == BrowserWindowInterface::TYPE_NORMAL &&
            una->GetTabStripModel() &&
            una->GetTabStripModel()->SupportsTabGroups()) {
          ventana = una;
          return false;
        }
        return true;
      });
  return ventana;
}

}  // namespace

void ImportarDatos(BrowserWindowInterface* ventana, arc::Datos datos) {
  Lectura lectura;
  lectura.datos = std::move(datos);
  Aplicar(ventana->GetWeakPtr(), std::move(lectura));
}

arc::Datos DatosDeVentana(BrowserWindowInterface* ventana) {
  arc::Datos datos;
  TabStripModel* modelo = ventana->GetTabStripModel();
  TabGroupModel* grupos = modelo->group_model();

  // De una web fijada, la página con la que se fijó.
  auto pestana = [&](int indice) {
    content::WebContents* contenido = modelo->GetWebContentsAt(indice);
    const carpetas::Pagina pagina = carpetas::PaginaFijada(contenido);
    const bool fijada =
        carpetas::EsFijada(contenido) && pagina.url.is_valid();
    Elemento e;
    e.tipo = Elemento::Tipo::kPestana;
    e.url = fijada ? pagina.url : contenido->GetVisibleURL();
    e.titulo = base::UTF16ToUTF8(fijada && !pagina.titulo.empty()
                                     ? pagina.titulo
                                     : contenido->GetTitle());
    e.nombre = base::UTF16ToUTF8(carpetas::NombrePropio(contenido));
    return e;
  };
  // La de `indice` o, si está en una vista dividida, todas las de la vista.
  auto pestana_o_vista = [&](int indice) {
    const std::optional<split_tabs::SplitTabId> vista =
        modelo->GetSplitForTab(indice);
    if (!vista) {
      return pestana(indice);
    }
    Elemento dividida;
    dividida.tipo = Elemento::Tipo::kDividida;
    for (int i = indice;
         i < modelo->count() && modelo->GetSplitForTab(i) == vista; ++i) {
      dividida.hijos.push_back(pestana(i));
    }
    return dividida;
  };
  // Las páginas internas (nueva pestaña, configuración…) no se importan, así
  // que tampoco se guardan.
  auto guardar = [](Elemento e, std::vector<Elemento>& en) {
    auto interna = [](const Elemento& p) {
      return !p.url.SchemeIsHTTPOrHTTPS() && !p.url.SchemeIsFile();
    };
    if (e.tipo == Elemento::Tipo::kDividida) {
      std::erase_if(e.hijos, interna);
      if (e.hijos.size() == 1) {
        en.push_back(std::move(e.hijos.front()));
      } else if (!e.hijos.empty()) {
        en.push_back(std::move(e));
      }
    } else if (!interna(e)) {
      en.push_back(std::move(e));
    }
  };
  // Las pestañas de [inicio, fin) que no están fijadas en su espacio.
  auto pestanas = [&](int inicio, int fin) {
    std::vector<Elemento> todas;
    for (int i = inicio; i < fin; ++i) {
      if (!carpetas::FijadaEn(modelo, i)) {
        Elemento e = pestana_o_vista(i);
        if (e.tipo == Elemento::Tipo::kDividida) {
          i += static_cast<int>(e.hijos.size()) - 1;
        }
        guardar(std::move(e), todas);
      }
    }
    return todas;
  };
  // Las fijadas, con sus carpetas.
  auto fijadas = [&](auto&& esta, const carpetas::Arbol& arbol)
      -> std::vector<Elemento> {
    std::vector<Elemento> elementos;
    for (const carpetas::Nodo& nodo : arbol) {
      if (!nodo.clave.es_carpeta()) {
        const int indice =
            modelo->GetIndexOfTab(tabs::TabHandle(nodo.clave.pestana));
        if (indice != TabStripModel::kNoTab) {
          guardar(pestana_o_vista(indice), elementos);
        }
        continue;
      }
      const carpetas::Carpeta suya = carpetas::Buscar(nodo.clave.carpeta);
      Elemento carpeta;
      carpeta.tipo = Elemento::Tipo::kCarpeta;
      carpeta.titulo = base::UTF16ToUTF8(suya.nombre);
      carpeta.plegada = suya.plegada;
      carpeta.hijos = esta(esta, nodo.hijos);
      elementos.push_back(std::move(carpeta));
    }
    return elementos;
  };
  carpetas::Normalizar(modelo);

  datos.favoritos = pestanas(0, modelo->IndexOfFirstNonPinnedTab());

  if (!grupos) {
    return datos;
  }
  // Los espacios, en el orden en que están sus pestañas.
  std::vector<std::pair<int, tab_groups::TabGroupId>> orden;
  for (const tab_groups::TabGroupId& g : grupos->ListTabGroups()) {
    if (!modelo->IsEphemeralTabGroup(g)) {
      orden.emplace_back(grupos->GetTabGroup(g)->ListTabs().start(), g);
    }
  }
  std::sort(orden.begin(), orden.end());
  const std::optional<tab_groups::TabGroupId> activo =
      modelo->GetFocusedGroup();
  for (const auto& [inicio, g] : orden) {
    const TabGroup* grupo = grupos->GetTabGroup(g);
    arc::Espacio espacio;
    espacio.id = g.ToString();
    espacio.titulo = base::UTF16ToUTF8(grupo->visual_data()->title());
    espacio.color = ColorDe(grupo->visual_data()->color());
    const gfx::Range rango = grupo->ListTabs();
    espacio.fijadas = fijadas(fijadas, carpetas::ArbolDe(g));
    espacio.abiertas = pestanas(static_cast<int>(rango.start()),
                                static_cast<int>(rango.end()));
    if (activo == g) {
      datos.espacio_activo = espacio.id;
    }
    datos.espacios.push_back(std::move(espacio));
  }
  return datos;
}

void MarcadoresEnCarpetas(Profile* perfil, int64_t id) {
  bookmarks::BookmarkModel* const marcadores =
      BookmarkModelFactory::GetForBrowserContext(perfil);
  if (!marcadores || !marcadores->loaded()) {
    return;
  }
  const bookmarks::BookmarkNode* const raiz =
      bookmarks::GetBookmarkNodeByID(marcadores, id);
  if (!raiz || !raiz->is_folder()) {
    return;
  }
  BrowserWindowInterface* const ventana = VentanaDe(perfil);
  if (!ventana) {
    return;
  }
  TabStripModel* const modelo = ventana->GetTabStripModel();
  std::optional<tab_groups::TabGroupId> grupo;
  if (tabs::TabInterface* activa = modelo->GetActiveTab()) {
    grupo = activa->GetGroup();
  }
  if (!grupo && !modelo->group_model()->ListTabGroups().empty()) {
    grupo = modelo->group_model()->ListTabGroups().front();
  }
  if (!grupo) {
    return;
  }

  // Lo que ya está en el espacio no se repite ni se mueve.
  std::set<GURL> ya;
  const gfx::Range rango =
      modelo->group_model()->GetTabGroup(*grupo)->ListTabs();
  for (size_t i = rango.start(); i < rango.end(); ++i) {
    content::WebContents* const contenido =
        modelo->GetWebContentsAt(static_cast<int>(i));
    ya.insert(carpetas::PaginaFijada(contenido).url);
    ya.insert(contenido->GetVisibleURL());
  }

  // Cada web fijada es una pestaña (sin cargar hasta abrirla): con muchos
  // miles se haría pesado. Las que pasen de aquí siguen en Marcadores.
  constexpr int kMaximo = 600;
  int quedan = kMaximo;
  auto copiar = [&](auto&& copiar_,
                    const bookmarks::BookmarkNode* carpeta) -> Elemento {
    Elemento e;
    e.tipo = Elemento::Tipo::kCarpeta;
    e.titulo = base::UTF16ToUTF8(carpeta->GetTitle());
    e.plegada = true;
    for (const auto& hijo : carpeta->children()) {
      if (hijo->is_folder()) {
        Elemento dentro = copiar_(copiar_, hijo.get());
        if (!dentro.hijos.empty()) {
          e.hijos.push_back(std::move(dentro));
        }
      } else if (hijo->is_url() && hijo->url().is_valid() &&
                 !hijo->url().SchemeIs("javascript") &&
                 // Los enlaces para reinstalar extensiones no son webs.
                 hijo->url().host() != "chromewebstore.google.com" &&
                 quedan > 0 &&
                 ya.insert(hijo->url()).second) {
        Elemento web;
        web.tipo = Elemento::Tipo::kPestana;
        web.titulo = base::UTF16ToUTF8(hijo->GetTitle());
        // El nombre del marcador lo ha puesto el usuario: se queda al abrirla.
        web.nombre = web.titulo;
        web.url = hijo->url();
        e.hijos.push_back(std::move(web));
        --quedan;
      }
    }
    return e;
  };
  Elemento todo = copiar(copiar, raiz);
  if (todo.hijos.empty()) {
    return;
  }
  // Abierta, para que se vea lo que ha venido; cerrada si llenaría el lateral.
  todo.plegada = todo.hijos.size() > 30;
  RellenarEspacio rellenar(ventana, *grupo);
  carpetas::Anadir(modelo, *grupo, rellenar.Fijadas({todo}));
}

void MisMarcadoresAlPanel(BrowserWindowInterface* ventana) {
  Profile* const perfil = ventana->GetProfile();
  bookmarks::BookmarkModel* const marcadores =
      BookmarkModelFactory::GetForBrowserContext(perfil);
  if (!marcadores || !marcadores->loaded()) {
    return;
  }
  for (const bookmarks::BookmarkNode* raiz :
       {marcadores->bookmark_bar_node(), marcadores->other_node(),
        marcadores->mobile_node()}) {
    if (raiz && !raiz->children().empty()) {
      MarcadoresEnCarpetas(perfil, raiz->id());
    }
  }
}

void EspaciosDeZen(Profile* perfil, const base::FilePath& carpeta) {
  BrowserWindowInterface* const ventana = VentanaDe(perfil);
  if (!ventana) {
    return;
  }
  base::ThreadPool::PostTaskAndReplyWithResult(
      FROM_HERE, {base::MayBlock(), base::TaskPriority::USER_VISIBLE},
      base::BindOnce(
          [](const base::FilePath& carpeta_zen) {
            // El historial y los marcadores los trae Chromium.
            Lectura lectura;
            lectura.datos = zen::Leer(carpeta_zen);
            return lectura;
          },
          carpeta),
      base::BindOnce(&Aplicar, ventana->GetWeakPtr()));
}

void Importar(BrowserWindowInterface* ventana) {
  base::ThreadPool::PostTaskAndReplyWithResult(
      FROM_HERE, {base::MayBlock(), base::TaskPriority::USER_VISIBLE},
      base::BindOnce(&LeerArc),
      base::BindOnce(&Aplicar, ventana->GetWeakPtr()));
}

}  // namespace rumba::importar_arc
