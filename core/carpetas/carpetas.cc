#include "rumba/carpetas/carpetas.h"

#include <algorithm>
#include <functional>
#include <memory>
#include <optional>
#include <set>
#include <utility>

#include "base/memory/raw_ptr.h"
#include "base/no_destructor.h"
#include "base/strings/string_util.h"
#include "base/strings/utf_string_conversions.h"
#include "chrome/browser/browser_process.h"
#include "chrome/browser/profiles/profile.h"
#include "chrome/browser/sessions/session_service.h"
#include "chrome/browser/sessions/session_service_factory.h"
#include "chrome/browser/ui/browser_window/public/browser_window_interface.h"
#include "chrome/browser/ui/browser_window/public/browser_window_interface_iterator.h"
#include "chrome/browser/ui/tabs/tab_enums.h"
#include "chrome/browser/ui/tabs/tab_group_model.h"
#include "chrome/browser/ui/tabs/tab_strip_model.h"
#include "chrome/browser/ui/tabs/tab_strip_model_delegate.h"
#include "components/sessions/content/session_tab_helper.h"
#include "components/split_tabs/split_tab_id.h"
#include "components/tabs/public/tab_group.h"
#include "content/public/browser/invalidate_type.h"
#include "content/public/browser/back_forward_cache.h"
#include "content/public/browser/navigation_controller.h"
#include "content/public/browser/web_contents.h"
#include "ui/gfx/range/range.h"
#include "url/gurl.h"
#include "rumba/carpetas/cerrar_fijada.h"
#include "rumba/idioma/idioma.h"

namespace rumba::carpetas {
namespace {

bool arrastre_en_curso = false;

std::string& NombrePedido() {
  static base::NoDestructor<std::string> id;
  return *id;
}

// Lo que se mueve junto: una pestaña o las de una vista dividida.
struct Unidad {
  int primera = 0;
  int cuantas = 1;
};

Unidad UnidadEn(const TabStripModel* modelo, int indice) {
  const std::optional<split_tabs::SplitTabId> vista =
      modelo->GetSplitForTab(indice);
  if (!vista) {
    return {indice, 1};
  }
  int primera = indice;
  while (primera > 0 && modelo->GetSplitForTab(primera - 1) == vista) {
    --primera;
  }
  int fin = indice + 1;
  while (fin < modelo->count() && modelo->GetSplitForTab(fin) == vista) {
    ++fin;
  }
  return {primera, fin - primera};
}

// Mueve la unidad para que empiece en `destino` (contado cuando ya está en su
// sitio) y quede en `espacio`.
void MoverUnidad(TabStripModel* modelo,
                 const Unidad& unidad,
                 int destino,
                 std::optional<tab_groups::TabGroupId> espacio) {
  if (unidad.primera == destino &&
      modelo->GetTabGroupForTab(unidad.primera) == espacio) {
    return;
  }
  if (const std::optional<split_tabs::SplitTabId> vista =
          modelo->GetSplitForTab(unidad.primera)) {
    modelo->MoveSplitTo(*vista, destino, /*pinned=*/false, espacio);
  } else {
    modelo->MoveWebContentsAt(unidad.primera, destino,
                              /*select_after_move=*/false, espacio);
  }
}

void GuardarEnSesion(content::WebContents* contenido,
                     const char* clave,
                     const std::string& texto) {
  SessionService* sesion = SessionServiceFactory::GetForProfileIfExisting(
      Profile::FromBrowserContext(contenido->GetBrowserContext()));
  if (!sesion) {
    return;
  }
  const SessionID ventana =
      sessions::SessionTabHelper::IdForWindowContainingTab(contenido);
  const SessionID pestana = sessions::SessionTabHelper::IdForTab(contenido);
  if (ventana.is_valid() && pestana.is_valid()) {
    sesion->AddTabExtraData(ventana, pestana, clave, texto);
  }
}

void GuardarMarca(content::WebContents* contenido) {
  GuardarEnSesion(contenido, kClaveSesion, ParaSesion(contenido));
}

// Lo pone tal cual, lo guarda y avisa al lateral y al título de la ventana.
void PonerNombre(content::WebContents* contenido,
                 const std::u16string& nombre) {
  if (NombrePropio(contenido) == nombre) {
    return;
  }
  PonerNombrePropio(contenido, nombre);
  GuardarEnSesion(contenido, kClaveNombre, base::UTF16ToUTF8(nombre));
  contenido->NotifyNavigationStateChanged(content::INVALIDATE_TYPE_TITLE);
}

// La página que se queda fijada: la que se está viendo. Las del navegador (una
// pestaña nueva) no valen.
Pagina PaginaDe(content::WebContents* contenido) {
  const GURL& url = contenido->GetVisibleURL();
  if (!url.SchemeIsHTTPOrHTTPS() && !url.SchemeIsFile()) {
    return Pagina();
  }
  return {url, contenido->GetTitle()};
}

// La página de una web fijada: la que recuerda o, si aún no tiene, la que se
// ve.
Pagina PaginaParaCopia(content::WebContents* contenido) {
  Pagina pagina = PaginaFijada(contenido);
  return pagina.url.is_valid() ? pagina : PaginaDe(contenido);
}

// Cambia la marca de una pestaña y la guarda, si hace falta.
bool Marcar(content::WebContents* contenido,
            bool fijada,
            const std::string& carpeta) {
  const bool sin_pagina = fijada &&
                          !PaginaFijada(contenido).url.is_valid() &&
                          PaginaDe(contenido).url.is_valid();
  if (EsFijada(contenido) == fijada && IdDe(contenido) == carpeta &&
      !sin_pagina) {
    return false;
  }
  if (fijada && !EsFijada(contenido)) {
    // Las páginas guardadas para ir atrás se pondrían sin preguntar (ver
    // proteger_fijada.h).
    contenido->GetController().GetBackForwardCache().Flush();
  }
  PonerFijada(contenido, fijada);
  Asignar(contenido, carpeta);
  if (sin_pagina) {
    PonerPaginaFijada(contenido, PaginaDe(contenido));
  }
  GuardarMarca(contenido);
  return true;
}

bool EstaEn(const TabStripModel* modelo,
            const tab_groups::TabGroupId& espacio) {
  return modelo->group_model() &&
         modelo->group_model()->ContainsTabGroup(espacio);
}

// ¿Hay alguna ventana con ese espacio?
bool Vivo(const std::optional<tab_groups::TabGroupId>& espacio) {
  if (!espacio) {
    return false;
  }
  bool vivo = false;
  ForEachCurrentBrowserWindowInterfaceOrderedByActivation(
      [&](BrowserWindowInterface* ventana) {
        vivo = EstaEn(ventana->GetTabStripModel(), *espacio);
        return !vivo;
      });
  return vivo;
}

gfx::Range RangoDe(const TabStripModel* modelo,
                   const tab_groups::TabGroupId& espacio) {
  return modelo->group_model()->GetTabGroup(espacio)->ListTabs();
}

int NumeroDe(const TabStripModel* modelo, int indice) {
  return modelo->GetTabAtIndex(indice)->GetHandle().raw_value();
}

Clave ClaveDe(const TabStripModel* modelo, const Unidad& unidad) {
  return {.pestana = NumeroDe(modelo, unidad.primera)};
}

// La primera pestaña de cada unidad de las que siguen en la ventana, en su
// orden.
std::vector<tabs::TabHandle> Primeras(
    const TabStripModel* modelo,
    const std::vector<tabs::TabHandle>& pestanas) {
  std::set<int> indices;
  for (const tabs::TabHandle& pestana : pestanas) {
    const int indice = modelo->GetIndexOfTab(pestana);
    if (indice != TabStripModel::kNoTab) {
      indices.insert(UnidadEn(modelo, indice).primera);
    }
  }
  std::vector<tabs::TabHandle> primeras;
  for (int indice : indices) {
    primeras.push_back(modelo->GetTabAtIndex(indice)->GetHandle());
  }
  return primeras;
}

std::vector<tabs::TabHandle> PestanasEn(const TabStripModel* modelo,
                                        const Unidad& unidad) {
  std::vector<tabs::TabHandle> pestanas;
  for (int i = 0; i < unidad.cuantas; ++i) {
    pestanas.push_back(
        modelo->GetTabAtIndex(unidad.primera + i)->GetHandle());
  }
  return pestanas;
}

// Lleva la unidad al espacio, si está en otro o es un favorito.
Unidad Traer(TabStripModel* modelo,
             const tabs::TabHandle& pestana,
             const tab_groups::TabGroupId& espacio) {
  int indice = modelo->GetIndexOfTab(pestana);
  if (modelo->IsTabPinned(indice)) {
    modelo->RumbaSetTabsPinned(PestanasEn(modelo, UnidadEn(modelo, indice)),
                               false);
    indice = modelo->GetIndexOfTab(pestana);
  }
  const Unidad unidad = UnidadEn(modelo, indice);
  if (modelo->GetTabGroupForTab(indice) != espacio) {
    const int fin = static_cast<int>(RangoDe(modelo, espacio).end());
    MoverUnidad(modelo, unidad,
                unidad.primera < fin ? fin - unidad.cuantas : fin, espacio);
  }
  return UnidadEn(modelo, modelo->GetIndexOfTab(pestana));
}

void MarcarUnidad(TabStripModel* modelo,
                  const Unidad& unidad,
                  bool fijada,
                  const std::string& carpeta) {
  for (int i = 0; i < unidad.cuantas; ++i) {
    Marcar(modelo->GetWebContentsAt(unidad.primera + i), fijada, carpeta);
  }
}

// Pone la tira del espacio en el orden del árbol, con las del día detrás.
bool Colocar(TabStripModel* modelo,
             const tab_groups::TabGroupId& espacio,
             const Arbol& arbol) {
  bool cambios = false;
  int sitio = static_cast<int>(RangoDe(modelo, espacio).start());
  for (int numero : Pestanas(arbol)) {
    const int indice = modelo->GetIndexOfTab(tabs::TabHandle(numero));
    if (indice == TabStripModel::kNoTab ||
        modelo->GetTabGroupForTab(indice) != espacio) {
      continue;
    }
    const Unidad unidad = UnidadEn(modelo, indice);
    if (unidad.primera != sitio) {
      MoverUnidad(modelo, unidad, sitio, espacio);
      cambios = true;
    }
    sitio += unidad.cuantas;
  }
  return cambios;
}

// El espacio de una carpeta, si está en esta ventana.
std::optional<tab_groups::TabGroupId> EspacioDe(const TabStripModel* modelo,
                                                const std::string& id) {
  const std::optional<tab_groups::TabGroupId> espacio = Buscar(id).espacio;
  return espacio && EstaEn(modelo, *espacio) ? espacio : std::nullopt;
}

// Ella y las carpetas que tiene dentro.
std::vector<std::string> ConLasDeDentro(const std::string& id) {
  std::vector<std::string> todas = {id};
  const std::optional<tab_groups::TabGroupId> espacio = Buscar(id).espacio;
  if (espacio) {
    if (const Nodo* nodo = Encontrar(ArbolDe(*espacio), {.carpeta = id})) {
      for (const Plano& plano : Aplanar(nodo->hijos)) {
        if (plano.clave.es_carpeta()) {
          todas.push_back(plano.clave.carpeta);
        }
      }
    }
  }
  return todas;
}

// Coloca las carpetas que las pestañas del espacio traen de la sesión.
bool TomarDeLaSesion(TabStripModel* modelo,
                     const tab_groups::TabGroupId& espacio) {
  bool cambios = false;
  const gfx::Range rango = RangoDe(modelo, espacio);
  for (size_t i = rango.start(); i < rango.end(); ++i) {
    std::string espacio_id;
    std::vector<Leida> leidas = TomarArbolLeido(
        modelo->GetWebContentsAt(static_cast<int>(i)), &espacio_id);
    if (!espacio_id.empty() && IdSincroDe(espacio).empty() &&
        !Vivo(EspacioDeIdSincro(espacio_id))) {
      PonerIdSincro(espacio, espacio_id);
    }
    for (Leida& leida : leidas) {
      const Carpeta conocida = Buscar(leida.id);
      if (Vivo(conocida.espacio)) {
        continue;
      }
      // Si ha cambiado desde que se abrió Rumba, vale lo nuevo.
      Carpeta carpeta = conocida.espacio ? conocida : leida.carpeta;
      carpeta.antes = leida.carpeta.antes;
      carpeta.espacio = espacio;
      // Al abrir Rumba o recuperar una ventana, todas cerradas.
      carpeta.plegada = true;
      Guardar(leida.id, carpeta);
      cambios = true;
    }
  }
  return cambios;
}

// La carpeta de una pestaña del espacio. Si es de otro que sigue abierto, la
// pestaña ha venido sin ella; si no es de ninguno, se queda en este, con las
// que la contienen.
std::string AdoptarCarpeta(const tab_groups::TabGroupId& espacio,
                           const std::string& id) {
  std::set<std::string> vistas;
  for (std::string actual = id;
       !actual.empty() && vistas.insert(actual).second;) {
    Carpeta carpeta = Buscar(actual);
    if (carpeta.espacio == espacio) {
      break;
    }
    if (!Existe(actual) || Vivo(carpeta.espacio)) {
      return actual == id ? std::string() : id;
    }
    carpeta.espacio = espacio;
    Guardar(actual, carpeta);
    actual = carpeta.padre;
  }
  return id;
}

bool NormalizarEspacio(TabStripModel* modelo,
                       const tab_groups::TabGroupId& espacio) {
  bool cambios = TomarDeLaSesion(modelo, espacio);

  std::vector<Fijada> fijadas;
  const gfx::Range rango = RangoDe(modelo, espacio);
  for (int i = static_cast<int>(rango.start());
       i < static_cast<int>(rango.end());) {
    const Unidad unidad = UnidadEn(modelo, i);
    content::WebContents* const contenido = modelo->GetWebContentsAt(i);
    const bool fijada = EsFijada(contenido);
    const std::string id = AdoptarCarpeta(espacio, IdDe(contenido));
    // Las de una vista dividida, como la primera.
    for (int j = 0; j < unidad.cuantas; ++j) {
      cambios |= Marcar(modelo->GetWebContentsAt(i + j), fijada, id);
    }
    if (fijada) {
      fijadas.push_back({NumeroDe(modelo, i), id});
    }
    i += unidad.cuantas;
  }

  Arbol& arbol = ArbolDe(espacio);
  arbol = Rehacer(arbol, fijadas, DeEspacio(espacio));
  // Las que tenían un padre que no vale han quedado fuera.
  for (const Plano& plano : Aplanar(arbol)) {
    if (plano.clave.es_carpeta()) {
      Carpeta carpeta = Buscar(plano.clave.carpeta);
      if (carpeta.padre != plano.padre) {
        carpeta.padre = plano.padre;
        Guardar(plano.clave.carpeta, carpeta);
        cambios = true;
      }
    }
  }
  cambios |= Colocar(modelo, espacio, arbol);

  // Las carpetas se guardan en la primera pestaña del espacio.
  const std::string texto = EscribirArbol(arbol, IdSincroDe(espacio));
  const gfx::Range ahora = RangoDe(modelo, espacio);
  for (size_t i = ahora.start(); i < ahora.end(); ++i) {
    content::WebContents* const contenido =
        modelo->GetWebContentsAt(static_cast<int>(i));
    const std::string suyo = i == ahora.start() ? texto : std::string();
    if (EncargarArbol(contenido, suyo)) {
      GuardarEnSesion(contenido, kClaveArbol, suyo);
      cambios = true;
    }
  }
  return cambios;
}

// Después de cambiar el árbol y las marcas: la tira y la sesión.
void Aplicar(TabStripModel* modelo, const tab_groups::TabGroupId& espacio) {
  Colocar(modelo, espacio, ArbolDe(espacio));
  NormalizarEspacio(modelo, espacio);
  Avisar();
}

// Vuelve a guardar las pestañas de unas carpetas, al cambiar su nombre, su
// estado o su sitio.
void GuardarCarpetas(TabStripModel* modelo,
                     const std::vector<std::string>& ids) {
  for (int i = 0; i < modelo->count(); ++i) {
    if (std::ranges::contains(ids, IdEn(modelo, i))) {
      GuardarMarca(modelo->GetWebContentsAt(i));
    }
  }
}

bool EsFavorita(const TabStripModel* modelo, const GURL& url) {
  for (int i = 0; i < modelo->IndexOfFirstNonPinnedTab(); ++i) {
    if (PaginaParaCopia(modelo->GetWebContentsAt(i)).url == url) {
      return true;
    }
  }
  return false;
}

// Deja en `sitio` otra igual que cada pestaña de la unidad, sin cargar. Van
// detrás de ella en la tira, que no cambia de número.
void DejarCopia(TabStripModel* modelo,
                const tab_groups::TabGroupId& espacio,
                const Unidad& unidad,
                const Destino& sitio) {
  int indice = unidad.primera + unidad.cuantas;
  for (int i = 0; i < unidad.cuantas; ++i) {
    content::WebContents* const contenido =
        modelo->GetWebContentsAt(unidad.primera + i);
    const Pagina pagina = PaginaParaCopia(contenido);
    if (!pagina.url.is_valid()) {
      continue;
    }
    std::unique_ptr<content::WebContents> nuevo =
        CrearApagada(modelo, contenido, pagina);
    content::WebContents* const copia = nuevo.get();
    PonerFijada(copia, true);
    Asignar(copia, sitio.padre);
    PonerPaginaFijada(copia, pagina);
    PonerNombrePropio(copia, NombrePropio(contenido));
    indice = modelo->InsertWebContentsAt(indice, std::move(nuevo),
                                         AddTabTypes::ADD_NONE, espacio);
    // El título, ya en su sitio: así se entera el lateral.
    copia->UpdateTitleForEntry(copia->GetController().GetLastCommittedEntry(),
                               pagina.titulo);
    // La sesión solo se entera de las páginas que se cargan, y esta no lo ha
    // hecho: sin la suya, al volver a abrir Rumba se perdería.
    if (SessionService* const sesion =
            SessionServiceFactory::GetForProfileIfExisting(modelo->profile())) {
      sesion->TabRestored(copia, /*pinned=*/false);
    }
    Poner(ArbolDe(espacio), Nodo(Clave{.pestana = NumeroDe(modelo, indice)}),
          sitio.padre, sitio.antes_de);
    ++indice;
  }
}

std::u16string NombreNuevo() {
  return idioma::Texto(u"Carpeta nueva", u"New folder");
}

void AnadirEn(TabStripModel* modelo,
              const tab_groups::TabGroupId& espacio,
              const std::string& padre,
              const std::vector<Rama>& nuevas) {
  Arbol& arbol = ArbolDe(espacio);
  for (const Rama& nueva : nuevas) {
    if (nueva.pestana) {
      if (modelo->GetIndexOfTab(*nueva.pestana) == TabStripModel::kNoTab) {
        continue;
      }
      const Unidad unidad = Traer(modelo, *nueva.pestana, espacio);
      const Clave clave = ClaveDe(modelo, unidad);
      Quitar(arbol, clave);
      MarcarUnidad(modelo, unidad, true, padre);
      Poner(arbol, Nodo(clave), padre, std::nullopt);
      continue;
    }
    std::string id;
    if (const Arbol* hermanos = HijosDe(arbol, padre)) {
      for (const Nodo& nodo : *hermanos) {
        if (nodo.clave.es_carpeta() &&
            Buscar(nodo.clave.carpeta).nombre == nueva.nombre) {
          id = nodo.clave.carpeta;
          break;
        }
      }
    }
    if (id.empty()) {
      id = Nueva({.nombre = nueva.nombre,
                  .plegada = nueva.plegada,
                  .padre = padre,
                  .espacio = espacio});
      Poner(arbol, Nodo(Clave{.carpeta = id}), padre, std::nullopt);
    } else if (!nueva.plegada && !nueva.hijos.empty()) {
      // Ya estaba: se abre para que se vea lo que se le añade.
      Carpeta carpeta = Buscar(id);
      carpeta.plegada = false;
      Guardar(id, carpeta);
    }
    AnadirEn(modelo, espacio, id, nueva.hijos);
  }
}

}  // namespace

Rama::Rama() = default;
Rama::Rama(const Rama&) = default;
Rama::Rama(Rama&&) = default;
Rama& Rama::operator=(const Rama&) = default;
Rama& Rama::operator=(Rama&&) = default;
Rama::~Rama() = default;

bool EnEspanol() {
  return base::StartsWith(g_browser_process->GetApplicationLocale(), "es");
}

std::string IdEn(const TabStripModel* modelo, int indice) {
  return modelo->ContainsIndex(indice) ? IdDe(modelo->GetWebContentsAt(indice))
                                       : std::string();
}

bool FijadaEn(const TabStripModel* modelo, int indice) {
  return modelo->ContainsIndex(indice) && !modelo->IsTabPinned(indice) &&
         EsFijada(modelo->GetWebContentsAt(indice));
}

std::vector<EnLista> Lista(const tab_groups::TabGroupId& espacio) {
  std::vector<EnLista> lista;
  for (const Plano& plano : Aplanar(ArbolDe(espacio))) {
    if (plano.clave.es_carpeta()) {
      lista.push_back({plano.clave.carpeta, plano.nivel});
    }
  }
  return lista;
}

std::vector<tabs::TabHandle> PestanasDe(const std::string& id) {
  std::vector<tabs::TabHandle> lista;
  const std::optional<tab_groups::TabGroupId> espacio = Buscar(id).espacio;
  const Nodo* const nodo =
      espacio ? Encontrar(ArbolDe(*espacio), {.carpeta = id}) : nullptr;
  if (nodo) {
    for (int numero : Pestanas(nodo->hijos)) {
      lista.push_back(tabs::TabHandle(numero));
    }
  }
  return lista;
}

std::string Crear(TabStripModel* modelo,
                  const std::vector<tabs::TabHandle>& pestanas,
                  const std::u16string& nombre) {
  const std::vector<tabs::TabHandle> primeras = Primeras(modelo, pestanas);
  if (primeras.empty()) {
    return std::string();
  }
  std::optional<tab_groups::TabGroupId> espacio =
      modelo->GetTabGroupForTab(modelo->GetIndexOfTab(primeras.front()));
  if (!espacio) {
    espacio = modelo->GetFocusedGroup();
  }
  if (!espacio) {
    return std::string();
  }
  Arbol& arbol = ArbolDe(*espacio);
  const Clave clave{.pestana = primeras.front().raw_value()};
  const std::optional<std::string> padre = PadreDe(arbol, clave);
  const std::string id =
      Nueva({.nombre = nombre.empty() ? NombreNuevo() : nombre,
             .padre = padre.value_or(std::string()),
             .espacio = espacio});
  Poner(arbol, Nodo(Clave{.carpeta = id}), padre.value_or(std::string()),
        padre ? std::make_optional(clave) : std::nullopt);
  Meter(modelo, primeras, id);
  return id;
}

std::string CrearVacia(TabStripModel* modelo,
                       const tab_groups::TabGroupId& espacio,
                       const std::string& padre) {
  if (!EstaEn(modelo, espacio)) {
    return std::string();
  }
  const std::string id =
      Nueva({.nombre = NombreNuevo(), .padre = padre, .espacio = espacio});
  Poner(ArbolDe(espacio), Nodo(Clave{.carpeta = id}), padre, std::nullopt);
  if (!padre.empty()) {
    Plegar(modelo, padre, false);
  }
  Aplicar(modelo, espacio);
  return id;
}

void Meter(TabStripModel* modelo,
           const std::vector<tabs::TabHandle>& pestanas,
           const std::string& id) {
  const std::optional<tab_groups::TabGroupId> espacio = EspacioDe(modelo, id);
  if (!espacio) {
    return;
  }
  for (const tabs::TabHandle& pestana : Primeras(modelo, pestanas)) {
    const Unidad unidad = Traer(modelo, pestana, *espacio);
    if (IdEn(modelo, unidad.primera) == id) {
      continue;
    }
    const Clave clave = ClaveDe(modelo, unidad);
    MarcarUnidad(modelo, unidad, true, id);
    Quitar(ArbolDe(*espacio), clave);
    Poner(ArbolDe(*espacio), Nodo(clave), id, std::nullopt);
  }
  Aplicar(modelo, *espacio);
}

void Sacar(TabStripModel* modelo,
           const std::vector<tabs::TabHandle>& pestanas) {
  std::set<tab_groups::TabGroupId> espacios;
  std::vector<tabs::TabHandle> primeras = Primeras(modelo, pestanas);
  // De abajo arriba: así quedan en el mismo orden bajo la carpeta.
  std::ranges::reverse(primeras);
  for (const tabs::TabHandle& pestana : primeras) {
    const Unidad unidad = UnidadEn(modelo, modelo->GetIndexOfTab(pestana));
    const std::string id = IdEn(modelo, unidad.primera);
    const std::optional<tab_groups::TabGroupId> espacio =
        id.empty() ? std::nullopt : EspacioDe(modelo, id);
    if (!espacio) {
      continue;
    }
    Arbol& arbol = ArbolDe(*espacio);
    const std::string padre = Buscar(id).padre;
    // Delante de lo que sigue a la carpeta.
    std::optional<Clave> detras;
    if (const Arbol* hermanos = HijosDe(arbol, padre)) {
      auto it =
          std::ranges::find(*hermanos, Clave{.carpeta = id}, &Nodo::clave);
      if (it != hermanos->end() && ++it != hermanos->end()) {
        detras = it->clave;
      }
    }
    const Clave clave = ClaveDe(modelo, unidad);
    MarcarUnidad(modelo, unidad, true, padre);
    Quitar(arbol, clave);
    Poner(arbol, Nodo(clave), padre, detras);
    espacios.insert(*espacio);
  }
  for (const tab_groups::TabGroupId& espacio : espacios) {
    Aplicar(modelo, espacio);
  }
}

void Fijar(TabStripModel* modelo,
           const std::vector<tabs::TabHandle>& pestanas,
           bool fijar) {
  std::set<tab_groups::TabGroupId> espacios;
  std::vector<tabs::TabHandle> primeras = Primeras(modelo, pestanas);
  if (!fijar) {
    // Cada una va la primera de las del día.
    std::ranges::reverse(primeras);
  }
  for (const tabs::TabHandle& pestana : primeras) {
    const int indice = modelo->GetIndexOfTab(pestana);
    std::optional<tab_groups::TabGroupId> espacio =
        modelo->GetTabGroupForTab(indice);
    if (!espacio) {
      espacio = modelo->GetFocusedGroup();
    }
    if (!espacio || FijadaEn(modelo, indice) == fijar) {
      continue;
    }
    const Unidad unidad = Traer(modelo, pestana, *espacio);
    const Clave clave = ClaveDe(modelo, unidad);
    Arbol& arbol = ArbolDe(*espacio);
    MarcarUnidad(modelo, unidad, fijar, std::string());
    Quitar(arbol, clave);
    if (fijar) {
      Poner(arbol, Nodo(clave), std::string(), std::nullopt);
    } else {
      // Justo detrás de la zona fijada, que ya no la cuenta.
      int fin = static_cast<int>(RangoDe(modelo, *espacio).start());
      for (int numero : Pestanas(arbol)) {
        const int otra = modelo->GetIndexOfTab(tabs::TabHandle(numero));
        if (otra != TabStripModel::kNoTab) {
          fin += UnidadEn(modelo, otra).cuantas;
        }
      }
      MoverUnidad(modelo, unidad, fin, espacio);
    }
    espacios.insert(*espacio);
  }
  for (const tab_groups::TabGroupId& espacio : espacios) {
    Aplicar(modelo, espacio);
  }
}

void Llevar(TabStripModel* modelo,
            const std::vector<tabs::TabHandle>& pestanas,
            const tab_groups::TabGroupId& espacio,
            const Destino& destino) {
  if (!EstaEn(modelo, espacio)) {
    return;
  }
  for (const tabs::TabHandle& pestana : Primeras(modelo, pestanas)) {
    const Unidad unidad = Traer(modelo, pestana, espacio);
    const Clave clave = ClaveDe(modelo, unidad);
    Arbol& arbol = ArbolDe(espacio);
    MarcarUnidad(modelo, unidad, destino.fijada, destino.padre);
    Quitar(arbol, clave);
    if (destino.fijada) {
      Poner(arbol, Nodo(clave), destino.padre, destino.antes_de);
      continue;
    }
    int sitio = destino.antes_de ? modelo->GetIndexOfTab(tabs::TabHandle(
                                       destino.antes_de->pestana))
                                 : TabStripModel::kNoTab;
    if (sitio == TabStripModel::kNoTab) {
      sitio = static_cast<int>(RangoDe(modelo, espacio).end());
    }
    MoverUnidad(modelo, unidad,
                unidad.primera < sitio ? sitio - unidad.cuantas : sitio,
                espacio);
  }
  Aplicar(modelo, espacio);
}

std::vector<Origen> OrigenesDe(const tab_groups::TabGroupId& espacio,
                               const std::vector<tabs::TabHandle>& pestanas) {
  std::vector<Clave> claves;
  for (const tabs::TabHandle& pestana : pestanas) {
    claves.push_back({.pestana = pestana.raw_value()});
  }
  std::vector<Origen> origenes;
  for (size_t i = 0; i < pestanas.size(); ++i) {
    if (const std::optional<Destino> sitio =
            SitioDe(ArbolDe(espacio), claves[i], claves)) {
      origenes.push_back({pestanas[i], *sitio});
    }
  }
  return origenes;
}

void HacerFavoritas(TabStripModel* modelo,
                    const std::vector<tabs::TabHandle>& pestanas,
                    const std::optional<std::vector<Origen>>& origenes) {
  const std::vector<tabs::TabHandle> primeras = Primeras(modelo, pestanas);
  for (const tabs::TabHandle& pestana : primeras) {
    const int indice = modelo->GetIndexOfTab(pestana);
    if (modelo->IsTabPinned(indice)) {
      continue;
    }
    const std::optional<tab_groups::TabGroupId> espacio =
        modelo->GetTabGroupForTab(indice);
    bool con_copia = false;
    if (espacio) {
      const std::vector<Origen> donde =
          origenes ? *origenes : OrigenesDe(*espacio, primeras);
      const auto origen =
          std::ranges::find(donde, pestana, &Origen::pestana);
      if (origen != donde.end()) {
        const Unidad unidad = UnidadEn(modelo, indice);
        if (unidad.cuantas == 1 &&
            EsFavorita(modelo, PaginaParaCopia(modelo->GetWebContentsAt(indice))
                                   .url)) {
          // Ya hay una: esta se queda donde estaba.
          Llevar(modelo, {pestana}, *espacio, origen->sitio);
          continue;
        }
        DejarCopia(modelo, *espacio, unidad, origen->sitio);
        Quitar(ArbolDe(*espacio), ClaveDe(modelo, unidad));
        con_copia = true;
      }
    }
    if (espacio && static_cast<int>(RangoDe(modelo, *espacio).length()) ==
                       UnidadEn(modelo, indice).cuantas) {
      modelo->delegate()->AddTabAt(GURL(), -1, /*foreground=*/false, espacio);
    }
    modelo->RumbaSetTabsPinned(
        PestanasEn(modelo, UnidadEn(modelo, indice)), true);
    if (con_copia) {
      Aplicar(modelo, *espacio);
    }
  }
}

std::optional<tabs::TabHandle> Soltar(
    TabStripModel* modelo,
    const tab_groups::TabGroupId& espacio,
    const std::vector<tabs::TabHandle>& pestanas,
    const Destino& destino) {
  Arbol& arbol = ArbolDe(espacio);
  const std::vector<tabs::TabHandle> primeras = Primeras(modelo, pestanas);
  for (const tabs::TabHandle& pestana : primeras) {
    const Clave clave{.pestana = pestana.raw_value()};
    Quitar(arbol, clave);
    if (destino.fijada) {
      Poner(arbol, Nodo(clave), destino.padre, destino.antes_de);
    }
    MarcarUnidad(modelo, UnidadEn(modelo, modelo->GetIndexOfTab(pestana)),
                 destino.fijada, destino.padre);
  }
  if (!destino.fijada) {
    return destino.antes_de ? std::make_optional(tabs::TabHandle(
                                  destino.antes_de->pestana))
                            : std::nullopt;
  }

  // La siguiente del árbol o, si no hay, la primera del día.
  const std::vector<int> orden = Pestanas(arbol);
  bool pasada = false;
  for (int numero : orden) {
    if (std::ranges::contains(primeras, tabs::TabHandle(numero))) {
      pasada = true;
    } else if (pasada) {
      return tabs::TabHandle(numero);
    }
  }
  const gfx::Range rango = RangoDe(modelo, espacio);
  for (int i = static_cast<int>(rango.start());
       i < static_cast<int>(rango.end()); i += UnidadEn(modelo, i).cuantas) {
    const int numero = NumeroDe(modelo, i);
    if (!std::ranges::contains(orden, numero)) {
      return tabs::TabHandle(numero);
    }
  }
  return std::nullopt;
}

void Renombrar(TabStripModel* modelo,
               const std::string& id,
               const std::u16string& nombre) {
  Carpeta carpeta = Buscar(id);
  const std::u16string limpio(base::TrimWhitespace(nombre, base::TRIM_ALL));
  const std::optional<tab_groups::TabGroupId> espacio = EspacioDe(modelo, id);
  if (!espacio || limpio.empty() || limpio == carpeta.nombre) {
    return;
  }
  carpeta.nombre = limpio;
  Guardar(id, carpeta);
  GuardarCarpetas(modelo, ConLasDeDentro(id));
  Aplicar(modelo, *espacio);
}

void Colorear(TabStripModel* modelo, const std::string& id, int color) {
  Carpeta carpeta = Buscar(id);
  const std::optional<tab_groups::TabGroupId> espacio = EspacioDe(modelo, id);
  if (!espacio || carpeta.color == color) {
    return;
  }
  carpeta.color = color;
  Guardar(id, carpeta);
  GuardarCarpetas(modelo, ConLasDeDentro(id));
  Aplicar(modelo, *espacio);
}

void Plegar(TabStripModel* modelo, const std::string& id, bool plegada) {
  Carpeta carpeta = Buscar(id);
  const std::optional<tab_groups::TabGroupId> espacio = EspacioDe(modelo, id);
  if (!espacio || carpeta.plegada == plegada) {
    return;
  }
  carpeta.plegada = plegada;
  Guardar(id, carpeta);
  GuardarCarpetas(modelo, ConLasDeDentro(id));
  if (arrastre_en_curso) {
    Avisar();
  } else {
    Aplicar(modelo, *espacio);
  }
}

void Deshacer(TabStripModel* modelo, const std::string& id) {
  const std::optional<tab_groups::TabGroupId> espacio = EspacioDe(modelo, id);
  if (!espacio) {
    return;
  }
  Arbol& arbol = ArbolDe(*espacio);
  const std::string padre = Buscar(id).padre;
  const Clave clave{.carpeta = id};
  std::vector<Nodo> hijos;
  if (const Nodo* nodo = Encontrar(arbol, clave)) {
    hijos = nodo->hijos;
  }
  for (const Nodo& hijo : hijos) {
    if (hijo.clave.es_carpeta()) {
      Carpeta carpeta = Buscar(hijo.clave.carpeta);
      carpeta.padre = padre;
      Guardar(hijo.clave.carpeta, carpeta);
      GuardarCarpetas(modelo, ConLasDeDentro(hijo.clave.carpeta));
    } else {
      const int indice =
          modelo->GetIndexOfTab(tabs::TabHandle(hijo.clave.pestana));
      if (indice != TabStripModel::kNoTab) {
        MarcarUnidad(modelo, UnidadEn(modelo, indice), true, padre);
      }
    }
    Poner(arbol, hijo, padre, clave);
  }
  Quitar(arbol, clave);
  Borrar(id);
  Aplicar(modelo, *espacio);
}

void Cerrar(TabStripModel* modelo, const std::string& id) {
  const std::optional<tab_groups::TabGroupId> espacio = EspacioDe(modelo, id);
  if (!espacio) {
    return;
  }
  std::vector<tabs::TabHandle> pestanas;
  for (const tabs::TabHandle& pestana : PestanasDe(id)) {
    const int indice = modelo->GetIndexOfTab(pestana);
    if (indice == TabStripModel::kNoTab) {
      continue;
    }
    const Unidad unidad = UnidadEn(modelo, indice);
    for (int i = 0; i < unidad.cuantas; ++i) {
      pestanas.push_back(
          modelo->GetTabAtIndex(unidad.primera + i)->GetHandle());
    }
  }
  // Un espacio sin pestañas desaparece: se queda con una nueva.
  if (!pestanas.empty() &&
      pestanas.size() == RangoDe(modelo, *espacio).length()) {
    modelo->delegate()->AddTabAt(GURL(), -1, /*foreground=*/true, espacio);
  }
  // Las pestañas recuerdan sus carpetas y, si se recuperan, vuelven con ellas.
  const std::vector<std::string> carpetas = ConLasDeDentro(id);
  for (const tabs::TabHandle& pestana : pestanas) {
    const int indice = modelo->GetIndexOfTab(pestana);
    if (indice != TabStripModel::kNoTab) {
      modelo->CloseWebContentsAt(
          indice, TabCloseTypes::CLOSE_USER_GESTURE |
                      TabCloseTypes::CLOSE_CREATE_HISTORICAL_TAB);
    }
  }
  if (!EstaEn(modelo, *espacio)) {
    return;
  }
  // Alguna puede haber pedido confirmación: se queda, con su carpeta.
  if (std::ranges::none_of(pestanas, [&](const tabs::TabHandle& pestana) {
        return modelo->GetIndexOfTab(pestana) != TabStripModel::kNoTab;
      })) {
    Quitar(ArbolDe(*espacio), {.carpeta = id});
    for (const std::string& carpeta : carpetas) {
      Borrar(carpeta);
    }
  }
  Aplicar(modelo, *espacio);
}

void MoverCarpeta(TabStripModel* modelo,
                  const std::string& id,
                  const Destino& destino) {
  const std::optional<tab_groups::TabGroupId> espacio = EspacioDe(modelo, id);
  const std::vector<std::string> dentro = ConLasDeDentro(id);
  if (!espacio || !destino.fijada ||
      std::ranges::contains(dentro, destino.padre) ||
      (!destino.padre.empty() && Buscar(destino.padre).espacio != espacio)) {
    return;
  }
  Arbol& arbol = ArbolDe(*espacio);
  std::optional<Nodo> nodo = Quitar(arbol, {.carpeta = id});
  if (!nodo) {
    return;
  }
  Poner(arbol, std::move(*nodo), destino.padre, destino.antes_de);
  Carpeta carpeta = Buscar(id);
  if (carpeta.padre != destino.padre) {
    carpeta.padre = destino.padre;
    Guardar(id, carpeta);
    GuardarCarpetas(modelo, dentro);
  }
  Aplicar(modelo, *espacio);
}

void Anadir(TabStripModel* modelo,
            const tab_groups::TabGroupId& espacio,
            const std::vector<Rama>& nuevas) {
  if (!EstaEn(modelo, espacio)) {
    return;
  }
  // Por si hay cambios sin ordenar.
  NormalizarEspacio(modelo, espacio);
  AnadirEn(modelo, espacio, std::string(), nuevas);
  Aplicar(modelo, espacio);
}

void Normalizar(TabStripModel* modelo) {
  if (arrastre_en_curso || !modelo || !modelo->group_model()) {
    return;
  }
  bool cambios = false;
  // Los favoritos no van en carpetas, pero recuerdan su página.
  for (int i = 0; i < modelo->IndexOfFirstNonPinnedTab(); ++i) {
    cambios |= Marcar(modelo->GetWebContentsAt(i), true, std::string());
  }
  for (const tab_groups::TabGroupId& espacio :
       modelo->group_model()->ListTabGroups()) {
    if (!modelo->IsEphemeralTabGroup(espacio)) {
      cambios |= NormalizarEspacio(modelo, espacio);
    }
  }
  if (cambios) {
    Avisar();
  }
}

void GuardarPagina(content::WebContents* contenido, const Pagina& pagina) {
  PonerPaginaFijada(contenido, pagina);
  GuardarMarca(contenido);
}

void RenombrarPestana(content::WebContents* contenido, std::u16string nombre) {
  constexpr size_t kLargoNombre = 100;
  nombre = std::u16string(
      base::TrimWhitespace(base::CollapseWhitespace(nombre, true),
                           base::TRIM_ALL));
  if (nombre.size() > kLargoNombre) {
    nombre.resize(kLargoNombre);
  }
  // Abrir la casilla y darle a Intro no deja fijo el título de ahora. En un
  // favorito sin abrir sí: el que se ve puede no ser el de la web.
  if (nombre == contenido->GetTitle() && !FavoritoApagado(contenido)) {
    nombre.clear();
  }
  PonerNombre(contenido, nombre);
}

void PonerArrastre(bool en_curso) {
  arrastre_en_curso = en_curso;
}

bool Arrastrando() {
  return arrastre_en_curso;
}

void PedirNombre(const std::string& id) {
  NombrePedido() = id;
}

bool TomarPeticionDeNombre(const std::string& id) {
  if (id.empty() || NombrePedido() != id) {
    return false;
  }
  NombrePedido().clear();
  return true;
}

namespace {
base::RepeatingCallbackList<void(tabs::TabHandle)>& PeticionesDeNombre() {
  static base::NoDestructor<
      base::RepeatingCallbackList<void(tabs::TabHandle)>>
      peticiones;
  return *peticiones;
}
}  // namespace

void PedirNombreDe(tabs::TabHandle pestana) {
  PeticionesDeNombre().Notify(pestana);
}

base::CallbackListSubscription AlPedirNombreDe(
    base::RepeatingCallback<void(tabs::TabHandle)> aviso) {
  return PeticionesDeNombre().Add(std::move(aviso));
}

}  // namespace rumba::carpetas

// --- Sincronización ---

namespace rumba::carpetas {
namespace {

Pagina PaginaParaSincro(content::WebContents* contenido) {
  Pagina pagina = PaginaParaCopia(contenido);
  pagina.nombre = NombrePropio(contenido);
  return pagina;
}

// Una pestaña que ya estaba toma el nombre que tiene en el otro dispositivo.
void IgualarNombre(TabStripModel* modelo,
                   const std::optional<tabs::TabHandle>& pestana,
                   const Pagina& pagina) {
  const int indice =
      pestana ? modelo->GetIndexOfTab(*pestana) : TabStripModel::kNoTab;
  if (indice != TabStripModel::kNoTab) {
    PonerNombre(modelo->GetWebContentsAt(indice), pagina.nombre);
  }
}

void RetratarEn(const TabStripModel* modelo,
                const Arbol& arbol,
                std::vector<Copia>& copia) {
  for (const Nodo& nodo : arbol) {
    if (nodo.clave.es_carpeta()) {
      const Carpeta carpeta = Buscar(nodo.clave.carpeta);
      Copia rama;
      rama.carpeta = IdComun(nodo.clave.carpeta);
      rama.nombre = carpeta.nombre;
      rama.color = carpeta.color;
      RetratarEn(modelo, nodo.hijos, rama.hijos);
      copia.push_back(std::move(rama));
      continue;
    }
    const int indice =
        modelo->GetIndexOfTab(tabs::TabHandle(nodo.clave.pestana));
    if (indice == TabStripModel::kNoTab) {
      continue;
    }
    // Las de una vista dividida van juntas.
    const Unidad unidad = UnidadEn(modelo, indice);
    for (int i = 0; i < unidad.cuantas; ++i) {
      Copia web;
      web.pagina = PaginaParaSincro(modelo->GetWebContentsAt(unidad.primera + i));
      if (web.pagina.url.is_valid()) {
        copia.push_back(std::move(web));
      }
    }
  }
}

// Las webs de la copia, en orden, con su carpeta; y las carpetas que tiene.
struct WebDeCopia {
  raw_ptr<const Copia> copia;
  std::string padre;
  std::optional<tabs::TabHandle> pestana;
};

void Recorrer(const std::vector<Copia>& copia,
              const std::string& padre,
              std::vector<WebDeCopia>& webs,
              std::vector<std::pair<const Copia*, std::string>>& carpetas) {
  for (const Copia& rama : copia) {
    if (rama.carpeta.empty()) {
      webs.push_back({&rama, padre, std::nullopt});
      continue;
    }
    carpetas.emplace_back(&rama, padre);
    Recorrer(rama.hijos, rama.carpeta, webs, carpetas);
  }
}

// La misma carpeta en otra ventana tiene otro identificador (IdComun).
void PonerIdsDeAqui(const tab_groups::TabGroupId& espacio,
                    std::vector<Copia>& copia,
                    std::set<std::string>& usadas) {
  for (Copia& rama : copia) {
    if (rama.carpeta.empty()) {
      continue;
    }
    const std::string comun = IdComun(rama.carpeta);
    std::string id;
    for (const CarpetaDelArbol& suya : DeEspacio(espacio)) {
      if (IdComun(suya.id) == comun && !usadas.contains(suya.id)) {
        id = suya.id;
        break;
      }
    }
    if (id.empty()) {
      const Carpeta otra = Buscar(comun);
      id = comun;
      if (usadas.contains(comun) ||
          (Existe(comun) && otra.espacio && otra.espacio != espacio)) {
        // Es de otra ventana: aquí, otra igual, abierta o cerrada como allí. Si
        // ya se ha cerrado, es como volver a abrir Rumba: cerrada.
        Carpeta carpeta = otra;
        carpeta.plegada = otra.plegada || !Vivo(otra.espacio);
        id = OtroId(comun);
        Guardar(id, carpeta);
      }
    }
    usadas.insert(id);
    rama.carpeta = id;
    PonerIdsDeAqui(espacio, rama.hijos, usadas);
  }
}

// Busca entre `libres` una pestaña con esa dirección y la quita de ahí. Con
// `con_nombre`, solo si además se llama igual.
std::optional<tabs::TabHandle> Tomar(
    const TabStripModel* modelo,
    std::vector<std::pair<tabs::TabHandle, GURL>>& libres,
    const Pagina& pagina,
    bool con_nombre) {
  const auto it = std::ranges::find_if(libres, [&](const auto& par) {
    const int indice = modelo->GetIndexOfTab(par.first);
    return par.second == pagina.url && indice != TabStripModel::kNoTab &&
           (!con_nombre ||
            NombrePropio(modelo->GetWebContentsAt(indice)) == pagina.nombre);
  });
  if (it == libres.end()) {
    return std::nullopt;
  }
  const tabs::TabHandle pestana = it->first;
  libres.erase(it);
  return pestana;
}

void CerrarPestanas(TabStripModel* modelo,
                    const std::vector<std::pair<tabs::TabHandle, GURL>>& cuales) {
  for (const auto& [pestana, url] : cuales) {
    const int indice = modelo->GetIndexOfTab(pestana);
    if (indice != TabStripModel::kNoTab) {
      modelo->CloseWebContentsAt(indice, TabCloseTypes::CLOSE_NONE);
    }
  }
}

}  // namespace

Copia::Copia() = default;
Copia::Copia(const Copia&) = default;
Copia::Copia(Copia&&) = default;
Copia& Copia::operator=(const Copia&) = default;
Copia& Copia::operator=(Copia&&) = default;
Copia::~Copia() = default;

bool Copia::operator==(const Copia& otra) const {
  return carpeta == otra.carpeta && nombre == otra.nombre &&
         color == otra.color && pagina.url == otra.pagina.url &&
         pagina.titulo == otra.pagina.titulo &&
         pagina.nombre == otra.pagina.nombre && hijos == otra.hijos;
}

std::vector<Copia> Retratar(const TabStripModel* modelo,
                            const tab_groups::TabGroupId& espacio) {
  std::vector<Copia> copia;
  if (EstaEn(modelo, espacio)) {
    RetratarEn(modelo, ArbolDe(espacio), copia);
  }
  return copia;
}

std::vector<Pagina> RetratarFavoritos(const TabStripModel* modelo) {
  std::vector<Pagina> paginas;
  for (int i = 0; i < modelo->IndexOfFirstNonPinnedTab(); ++i) {
    Pagina pagina = PaginaParaSincro(modelo->GetWebContentsAt(i));
    if (pagina.url.is_valid()) {
      paginas.push_back(std::move(pagina));
    }
  }
  return paginas;
}

void Igualar(TabStripModel* modelo,
             const tab_groups::TabGroupId& espacio,
             const std::vector<Copia>& la_copia,
             const CrearPestana& crear) {
  if (arrastre_en_curso || !EstaEn(modelo, espacio)) {
    return;
  }
  NormalizarEspacio(modelo, espacio);

  // Con los identificadores que tienen las carpetas en esta ventana.
  std::vector<Copia> copia = la_copia;
  std::set<std::string> usadas;
  PonerIdsDeAqui(espacio, copia, usadas);

  // Las webs fijadas que ya hay, por su dirección. Las páginas de Rumba
  // (Ajustes, la Biblioteca) no viajan: se quedan donde estén.
  std::vector<std::pair<tabs::TabHandle, GURL>> libres;
  std::vector<std::pair<tabs::TabHandle, std::string>> de_aqui;
  const gfx::Range rango = RangoDe(modelo, espacio);
  for (size_t i = rango.start(); i < rango.end(); ++i) {
    const int indice = static_cast<int>(i);
    if (!FijadaEn(modelo, indice)) {
      continue;
    }
    content::WebContents* const contenido = modelo->GetWebContentsAt(indice);
    const tabs::TabHandle pestana = modelo->GetTabAtIndex(indice)->GetHandle();
    const GURL url = PaginaParaCopia(contenido).url;
    if (url.is_valid()) {
      libres.emplace_back(pestana, url);
    } else {
      de_aqui.emplace_back(pestana, IdDe(contenido));
    }
  }

  std::vector<WebDeCopia> webs;
  std::vector<std::pair<const Copia*, std::string>> nuevas_carpetas;
  Recorrer(copia, std::string(), webs, nuevas_carpetas);

  // Las carpetas, con el mismo identificador que en el otro dispositivo.
  std::set<std::string> ids;
  for (const auto& [rama, padre] : nuevas_carpetas) {
    ids.insert(rama->carpeta);
    Carpeta carpeta = Buscar(rama->carpeta);
    carpeta.nombre = rama->nombre;
    carpeta.color = rama->color;
    carpeta.padre = padre;
    carpeta.espacio = espacio;
    Guardar(rama->carpeta, carpeta);
  }

  // Primero se reaprovecha lo que hay; después se abre lo que falta (antes de
  // cerrar nada, para que el espacio no se quede sin pestañas).
  // De las que tienen la misma dirección, cada una con la que se llama igual.
  for (WebDeCopia& web : webs) {
    web.pestana = Tomar(modelo, libres, web.copia->pagina, /*con_nombre=*/true);
  }
  for (WebDeCopia& web : webs) {
    if (!web.pestana) {
      web.pestana =
          Tomar(modelo, libres, web.copia->pagina, /*con_nombre=*/false);
      IgualarNombre(modelo, web.pestana, web.copia->pagina);
    }
  }
  for (WebDeCopia& web : webs) {
    if (!web.pestana) {
      web.pestana = crear.Run(web.copia->pagina, espacio);
    }
  }
  // La que se está viendo no se cierra en la cara: pasa a las del día.
  std::erase_if(libres, [&](const auto& par) {
    const int indice = modelo->GetIndexOfTab(par.first);
    if (indice == TabStripModel::kNoTab || indice != modelo->active_index()) {
      return false;
    }
    MarcarUnidad(modelo, UnidadEn(modelo, indice), false, std::string());
    return true;
  });
  CerrarPestanas(modelo, libres);

  // El árbol nuevo, en el orden de la copia.
  size_t siguiente = 0;
  std::set<int> puestas;
  auto construir = [&](auto& construir, const std::vector<Copia>& ramas,
                       const std::string& padre, Arbol& destino) -> void {
    for (const Copia& rama : ramas) {
      if (!rama.carpeta.empty()) {
        Nodo nodo(Clave{.carpeta = rama.carpeta});
        construir(construir, rama.hijos, rama.carpeta, nodo.hijos);
        destino.push_back(std::move(nodo));
        continue;
      }
      const WebDeCopia& web = webs[siguiente++];
      if (!web.pestana ||
          modelo->GetIndexOfTab(*web.pestana) == TabStripModel::kNoTab) {
        continue;
      }
      const Unidad unidad = Traer(modelo, *web.pestana, espacio);
      MarcarUnidad(modelo, unidad, true, padre);
      const Clave clave = ClaveDe(modelo, unidad);
      if (puestas.insert(clave.pestana).second) {
        destino.push_back(Nodo(clave));
      }
    }
  };
  Arbol nuevo;
  construir(construir, copia, std::string(), nuevo);
  auto hijos_de = [](auto& hijos_de, Arbol& ramas,
                     const std::string& id) -> Arbol* {
    for (Nodo& nodo : ramas) {
      if (nodo.clave.carpeta.empty()) {
        continue;
      }
      if (nodo.clave.carpeta == id) {
        return &nodo.hijos;
      }
      if (Arbol* const dentro = hijos_de(hijos_de, nodo.hijos, id)) {
        return dentro;
      }
    }
    return nullptr;
  };
  for (const auto& [pestana, carpeta] : de_aqui) {
    const int indice = modelo->GetIndexOfTab(pestana);
    if (indice == TabStripModel::kNoTab) {
      continue;
    }
    // Si su carpeta se ha quitado, suelta.
    Arbol* const dentro =
        carpeta.empty() ? nullptr : hijos_de(hijos_de, nuevo, carpeta);
    const Unidad unidad = UnidadEn(modelo, indice);
    MarcarUnidad(modelo, unidad, true, dentro ? carpeta : std::string());
    const Clave clave = ClaveDe(modelo, unidad);
    if (puestas.insert(clave.pestana).second) {
      (dentro ? *dentro : nuevo).push_back(Nodo(clave));
    }
  }
  ArbolDe(espacio) = std::move(nuevo);

  // Las carpetas que ya no están en el otro dispositivo.
  for (const CarpetaDelArbol& vieja : DeEspacio(espacio)) {
    if (!ids.contains(vieja.id)) {
      Borrar(vieja.id);
    }
  }
  Aplicar(modelo, espacio);
}

void IgualarNombresDeFavoritos(TabStripModel* modelo,
                               const std::vector<Pagina>& paginas) {
  for (int i = 0; i < modelo->IndexOfFirstNonPinnedTab(); ++i) {
    content::WebContents* const contenido = modelo->GetWebContentsAt(i);
    const GURL url = PaginaParaCopia(contenido).url;
    const Pagina* suya = nullptr;
    int cuantas = 0;
    for (const Pagina& pagina : paginas) {
      if (pagina.url == url) {
        suya = &pagina;
        ++cuantas;
      }
    }
    // Con varias iguales no se sabe cuál es.
    if (cuantas == 1) {
      PonerNombre(contenido, suya->nombre);
    }
  }
}

void IgualarFavoritos(TabStripModel* modelo,
                      const std::vector<Pagina>& paginas,
                      const CrearPestana& crear) {
  if (arrastre_en_curso) {
    return;
  }
  std::vector<std::pair<tabs::TabHandle, GURL>> libres;
  for (int i = 0; i < modelo->IndexOfFirstNonPinnedTab(); ++i) {
    const GURL url = PaginaParaCopia(modelo->GetWebContentsAt(i)).url;
    if (url.is_valid()) {  // Las páginas de Rumba no viajan: se quedan.
      libres.emplace_back(modelo->GetTabAtIndex(i)->GetHandle(), url);
    }
  }
  std::vector<std::optional<tabs::TabHandle>> pestanas;
  for (const Pagina& pagina : paginas) {
    pestanas.push_back(Tomar(modelo, libres, pagina, /*con_nombre=*/true));
  }
  for (size_t i = 0; i < paginas.size(); ++i) {
    if (!pestanas[i]) {
      pestanas[i] = Tomar(modelo, libres, paginas[i], /*con_nombre=*/false);
      IgualarNombre(modelo, pestanas[i], paginas[i]);
    }
  }
  for (size_t i = 0; i < paginas.size(); ++i) {
    if (!pestanas[i]) {
      pestanas[i] = crear.Run(paginas[i], std::nullopt);
    }
  }
  CerrarPestanas(modelo, libres);
  // En el orden del otro dispositivo.
  int sitio = 0;
  for (const std::optional<tabs::TabHandle>& pestana : pestanas) {
    const int indice =
        pestana ? modelo->GetIndexOfTab(*pestana) : TabStripModel::kNoTab;
    if (indice == TabStripModel::kNoTab || !modelo->IsTabPinned(indice)) {
      continue;
    }
    if (indice != sitio) {
      modelo->MoveWebContentsAt(indice, sitio, /*select_after_move=*/false);
    }
    ++sitio;
  }
  Normalizar(modelo);
}

}  // namespace rumba::carpetas
