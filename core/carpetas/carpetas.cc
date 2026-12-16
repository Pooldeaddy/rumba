#include "rumba/carpetas/carpetas.h"

#include <algorithm>
#include <optional>
#include <set>
#include <utility>

#include "base/no_destructor.h"
#include "base/strings/string_util.h"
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
#include "content/public/browser/web_contents.h"
#include "ui/gfx/range/range.h"
#include "url/gurl.h"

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

// La página que se queda fijada: la que se está viendo. Las del navegador (una
// pestaña nueva) no valen.
Pagina PaginaDe(content::WebContents* contenido) {
  const GURL& url = contenido->GetVisibleURL();
  if (!url.SchemeIsHTTPOrHTTPS() && !url.SchemeIsFile()) {
    return Pagina();
  }
  return {url, contenido->GetTitle()};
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
    for (Leida& leida :
         TomarArbolLeido(modelo->GetWebContentsAt(static_cast<int>(i)))) {
      const Carpeta conocida = Buscar(leida.id);
      if (Vivo(conocida.espacio)) {
        continue;
      }
      // Si ha cambiado desde que se abrió Rumba, vale lo nuevo.
      Carpeta carpeta = conocida.espacio ? conocida : leida.carpeta;
      carpeta.antes = leida.carpeta.antes;
      carpeta.espacio = espacio;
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
  const std::string texto = EscribirArbol(arbol);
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

std::u16string NombreNuevo() {
  return EnEspanol() ? u"Carpeta nueva" : u"New folder";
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

void HacerFavoritas(TabStripModel* modelo,
                    const std::vector<tabs::TabHandle>& pestanas) {
  for (const tabs::TabHandle& pestana : Primeras(modelo, pestanas)) {
    const int indice = modelo->GetIndexOfTab(pestana);
    if (modelo->IsTabPinned(indice)) {
      continue;
    }
    const std::optional<tab_groups::TabGroupId> espacio =
        modelo->GetTabGroupForTab(indice);
    if (espacio && static_cast<int>(RangoDe(modelo, *espacio).length()) ==
                       UnidadEn(modelo, indice).cuantas) {
      modelo->delegate()->AddTabAt(GURL(), -1, /*foreground=*/false, espacio);
    }
    modelo->RumbaSetTabsPinned(
        PestanasEn(modelo, UnidadEn(modelo, indice)), true);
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

void PonerArrastre(bool en_curso) {
  arrastre_en_curso = en_curso;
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

}  // namespace rumba::carpetas
