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
#include "chrome/browser/ui/tabs/split_tab_metrics.h"
#include "chrome/browser/ui/tabs/tab_enums.h"
#include "chrome/browser/ui/tabs/tab_group_model.h"
#include "chrome/browser/ui/tabs/tab_strip_model.h"
#include "chrome/browser/ui/tabs/tab_strip_model_observer.h"
#include "chrome/common/webui_url_constants.h"
#include "components/bookmarks/browser/bookmark_model.h"
#include "components/bookmarks/browser/bookmark_model_observer.h"
#include "components/bookmarks/browser/bookmark_node.h"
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

// Una pestaña de un espacio y, si estaba en una vista dividida, su número.
struct EnEspacio {
  raw_ptr<const Elemento> pestana;
  int vista = -1;
  // Su carpeta. Rumba no anida carpetas: lo que haya en una de dentro va a la
  // de fuera.
  raw_ptr<const Elemento> carpeta = nullptr;
};

// Como Aplanar, pero recordando qué pestañas iban juntas en una vista
// dividida y en qué carpeta.
void AplanarConVistas(const std::vector<Elemento>& elementos,
                      std::vector<EnEspacio>& destino,
                      int& siguiente_vista,
                      int vista = -1,
                      const Elemento* carpeta = nullptr) {
  for (const Elemento& e : elementos) {
    if (e.tipo == Elemento::Tipo::kPestana) {
      destino.push_back({&e, vista, carpeta});
    } else if (e.tipo == Elemento::Tipo::kDividida && vista < 0) {
      const int nueva = siguiente_vista++;
      AplanarConVistas(e.hijos, destino, siguiente_vista, nueva, carpeta);
    } else {
      const bool de_fuera =
          e.tipo == Elemento::Tipo::kCarpeta && carpeta == nullptr;
      AplanarConVistas(e.hijos, destino, siguiente_vista, vista,
                       de_fuera ? &e : carpeta);
    }
  }
}

// ¿Hay carpetas dentro de otras? Es lo que Rumba no puede repetir en el
// lateral.
bool TieneAnidadas(const std::vector<Elemento>& elementos,
                   bool dentro = false) {
  for (const Elemento& e : elementos) {
    const bool carpeta = e.tipo == Elemento::Tipo::kCarpeta;
    if ((carpeta && dentro) || TieneAnidadas(e.hijos, dentro || carpeta)) {
      return true;
    }
  }
  return false;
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
                   bool fijar) {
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
      /*extra_data=*/{}, /*from_session_restore=*/false,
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

// Copia las carpetas de Arc en Marcadores → «Arc» → espacio → carpeta cuando
// había unas dentro de otras, para no perder su estructura. Espera a que los
// marcadores estén cargados.
class Marcadores : public bookmarks::BookmarkModelObserver {
 public:
  static void Guardar(bookmarks::BookmarkModel* modelo,
                      arc::Datos datos,
                      std::vector<arc::Extension> extensiones) {
    if (!modelo) {
      return;
    }
    auto* m =
        new Marcadores(modelo, std::move(datos), std::move(extensiones));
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
             arc::Datos datos,
             std::vector<arc::Extension> extensiones)
      : modelo_(modelo),
        datos_(std::move(datos)),
        extensiones_(std::move(extensiones)) {
    modelo_->AddObserver(this);
  }
  void Escribir() {
    if (escrito_ || !modelo_) {
      return;
    }
    escrito_ = true;
    const bookmarks::BookmarkNode* raiz = nullptr;
    for (const arc::Espacio& espacio : datos_.espacios) {
      if (!TieneAnidadas(espacio.fijadas)) {
        continue;
      }
      if (!raiz) {
        raiz = Carpeta(modelo_->other_node(), "Arc");
      }
      const bookmarks::BookmarkNode* carpeta = Carpeta(raiz, espacio.titulo);
      Copiar(espacio.fijadas, carpeta);
    }
    // Extensiones de Arc: enlaces a su página de la Chrome Web Store, para
    // volver a instalarlas con un clic.
    if (!extensiones_.empty()) {
      if (!raiz) {
        raiz = Carpeta(modelo_->other_node(), "Arc");
      }
      const bookmarks::BookmarkNode* carpeta = Carpeta(raiz, "Extensiones");
      for (const arc::Extension& extension : extensiones_) {
        const GURL url("https://chromewebstore.google.com/detail/" +
                       extension.id);
        if (!Contiene(carpeta, url)) {
          modelo_->AddURL(carpeta, carpeta->children().size(),
                          base::UTF8ToUTF16(extension.nombre), url);
        }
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

  void Copiar(const std::vector<Elemento>& elementos,
              const bookmarks::BookmarkNode* destino) {
    for (const Elemento& e : elementos) {
      if (e.tipo == Elemento::Tipo::kPestana) {
        if (Contiene(destino, e.url)) {
          continue;
        }
        modelo_->AddURL(destino, destino->children().size(),
                        base::UTF8ToUTF16(e.titulo.empty() ? e.url.spec()
                                                           : e.titulo),
                        e.url);
      } else if (e.tipo == Elemento::Tipo::kCarpeta) {
        Copiar(e.hijos, Carpeta(destino, e.titulo.empty() ? "Carpeta"
                                                           : e.titulo));
      } else {
        Copiar(e.hijos, destino);
      }
    }
  }

  raw_ptr<bookmarks::BookmarkModel> modelo_;
  arc::Datos datos_;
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
  std::vector<const Elemento*> favoritos;
  Aplanar(datos.favoritos, favoritos);
  for (const Elemento* f : favoritos) {
    if (fijadas.insert(f->url).second) {
      AnadirPestana(ventana.get(), f->url, f->titulo,
                    modelo->IndexOfFirstNonPinnedTab(), std::nullopt,
                    /*fijar=*/true);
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

    std::vector<EnEspacio> pestanas;
    int vistas_leidas = 0;
    // Los favoritos de otro perfil de Arc van al principio de su primer
    // espacio: los favoritos de Rumba son los del perfil por defecto.
    if (!espacio.perfil.empty() &&
        perfiles_con_favoritos.insert(espacio.perfil).second) {
      auto favoritos_perfil = datos.favoritos_otros.find(espacio.perfil);
      if (favoritos_perfil != datos.favoritos_otros.end()) {
        AplanarConVistas(favoritos_perfil->second, pestanas, vistas_leidas);
      }
    }
    AplanarConVistas(espacio.fijadas, pestanas, vistas_leidas);
    AplanarConVistas(espacio.abiertas, pestanas, vistas_leidas);
    // Pestañas de cada vista dividida, para unirlas al final.
    std::map<int, std::vector<tabs::TabHandle>> vistas;
    // Y las de cada carpeta, en orden.
    std::vector<std::pair<const Elemento*, std::vector<tabs::TabHandle>>>
        carpetas_nuevas;

    // Un espacio con el mismo nombre (el «Personal» del primer arranque) se
    // completa en vez de repetirse.
    auto existente = existentes.find(titulo);
    tab_groups::TabGroupId grupo = existente != existentes.end()
                                       ? existente->second
                                       : tab_groups::TabGroupId::GenerateNew();
    const bool nuevo = existente == existentes.end();
    if (pestanas.empty() && nuevo) {
      // Los grupos de Chromium no pueden estar vacíos.
      AnadirPestana(ventana.get(), GURL(chrome::kChromeUINewTabURL),
                    std::string(), modelo->count(), grupo, /*fijar=*/false);
    }
    // Si el espacio ya existe (se importa otra vez), no se repiten las
    // pestañas que ya tiene.
    std::set<GURL> ya;
    if (!nuevo) {
      const gfx::Range rango = grupos->GetTabGroup(grupo)->ListTabs();
      for (size_t i = rango.start(); i < rango.end(); ++i) {
        ya.insert(modelo->GetWebContentsAt(static_cast<int>(i))->GetVisibleURL());
      }
    }
    for (const EnEspacio& p : pestanas) {
      if (!ya.insert(p.pestana->url).second) {
        continue;
      }
      int indice = modelo->count();
      if (!nuevo) {
        indice = static_cast<int>(
            grupos->GetTabGroup(grupo)->ListTabs().end());
      }
      content::WebContents* contenido =
          AnadirPestana(ventana.get(), p.pestana->url, p.pestana->titulo,
                        indice, grupo, /*fijar=*/false);
      const int en = contenido ? modelo->GetIndexOfWebContents(contenido)
                               : TabStripModel::kNoTab;
      if (p.vista >= 0 && en != TabStripModel::kNoTab) {
        vistas[p.vista].push_back(modelo->GetTabAtIndex(en)->GetHandle());
      }
      if (p.carpeta && en != TabStripModel::kNoTab) {
        if (carpetas_nuevas.empty() ||
            carpetas_nuevas.back().first != p.carpeta) {
          carpetas_nuevas.emplace_back(p.carpeta.get(),
                                       std::vector<tabs::TabHandle>());
        }
        carpetas_nuevas.back().second.push_back(
            modelo->GetTabAtIndex(en)->GetHandle());
      }
    }
    // Las vistas divididas de Arc pasan a ser vistas divididas de Rumba.
    // Chromium junta dos pestañas en cada una; si Arc tenía más, las demás
    // quedan detrás, sueltas.
    for (auto& [numero, juntas] : vistas) {
      if (juntas.size() < 2) {
        continue;
      }
      juntas.resize(2);
      modelo->AddToNewSplit(
          juntas,
          split_tabs::SplitTabVisualData(split_tabs::SplitTabLayout::kSideBySide),
          split_tabs::SplitTabCreatedSource::kTabContextMenu);
    }
    if (!grupos->ContainsTabGroup(grupo)) {
      continue;
    }
    // Las carpetas. Si el espacio ya tenía una con el mismo nombre, se
    // completa.
    for (const auto& [carpeta, pestanas_carpeta] : carpetas_nuevas) {
      const std::u16string nombre = base::UTF8ToUTF16(
          carpeta->titulo.empty() ? std::string("Carpeta") : carpeta->titulo);
      std::string id;
      for (const std::string& otra : carpetas::Lista(modelo, grupo)) {
        if (carpetas::Buscar(otra).nombre == nombre) {
          id = otra;
          break;
        }
      }
      if (!id.empty()) {
        carpetas::Meter(modelo, pestanas_carpeta, id);
      } else {
        carpetas::AsignarSinMover(
            pestanas_carpeta,
            carpetas::Nueva({.nombre = nombre, .plegada = carpeta->plegada}));
      }
    }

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
                      datos, std::move(lectura.extensiones));
  GuardarHistorial(perfil, lectura.historial);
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

  auto pestana = [&](int indice) {
    content::WebContents* contenido = modelo->GetWebContentsAt(indice);
    Elemento e;
    e.tipo = Elemento::Tipo::kPestana;
    e.url = contenido->GetVisibleURL();
    e.titulo = base::UTF16ToUTF8(contenido->GetTitle());
    return e;
  };
  // Las pestañas de [inicio, fin), con las vistas divididas juntas y dentro
  // de sus carpetas.
  auto pestanas = [&](int inicio, int fin) {
    std::vector<Elemento> todas;
    std::string id_carpeta;
    for (int i = inicio; i < fin; ++i) {
      const std::string id = carpetas::IdEn(modelo, i);
      if (!id.empty() && id != id_carpeta) {
        const carpetas::Carpeta datos_carpeta = carpetas::Buscar(id);
        Elemento carpeta;
        carpeta.tipo = Elemento::Tipo::kCarpeta;
        carpeta.titulo = base::UTF16ToUTF8(datos_carpeta.nombre);
        carpeta.plegada = datos_carpeta.plegada;
        todas.push_back(std::move(carpeta));
      }
      id_carpeta = id;
      std::vector<Elemento>& lista = id.empty() ? todas : todas.back().hijos;
      const std::optional<split_tabs::SplitTabId> vista =
          modelo->GetSplitForTab(i);
      if (!vista) {
        lista.push_back(pestana(i));
        continue;
      }
      Elemento dividida;
      dividida.tipo = Elemento::Tipo::kDividida;
      while (i < fin && modelo->GetSplitForTab(i) == vista) {
        dividida.hijos.push_back(pestana(i));
        ++i;
      }
      --i;
      lista.push_back(std::move(dividida));
    }
    return todas;
  };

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
    espacio.abiertas = pestanas(static_cast<int>(rango.start()),
                                static_cast<int>(rango.end()));
    if (activo == g) {
      datos.espacio_activo = espacio.id;
    }
    datos.espacios.push_back(std::move(espacio));
  }
  return datos;
}

void Importar(BrowserWindowInterface* ventana) {
  base::ThreadPool::PostTaskAndReplyWithResult(
      FROM_HERE, {base::MayBlock(), base::TaskPriority::USER_VISIBLE},
      base::BindOnce(&LeerArc),
      base::BindOnce(&Aplicar, ventana->GetWeakPtr()));
}

}  // namespace rumba::importar_arc
