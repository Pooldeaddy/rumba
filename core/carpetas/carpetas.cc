#include "rumba/carpetas/carpetas.h"

#include <algorithm>
#include <map>
#include <optional>
#include <set>

#include "base/containers/adapters.h"
#include "base/no_destructor.h"
#include "base/strings/string_util.h"
#include "chrome/browser/browser_process.h"
#include "chrome/browser/profiles/profile.h"
#include "chrome/browser/sessions/session_service.h"
#include "chrome/browser/sessions/session_service_factory.h"
#include "chrome/browser/ui/tabs/tab_enums.h"
#include "chrome/browser/ui/tabs/tab_group_model.h"
#include "chrome/browser/ui/tabs/tab_strip_model.h"
#include "components/sessions/content/session_tab_helper.h"
#include "components/split_tabs/split_tab_id.h"
#include "components/tabs/public/tab_group.h"
#include "content/public/browser/web_contents.h"
#include "ui/gfx/range/range.h"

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

void GuardarEnSesion(content::WebContents* contenido) {
  if (!contenido) {
    return;
  }
  SessionService* sesion = SessionServiceFactory::GetForProfileIfExisting(
      Profile::FromBrowserContext(contenido->GetBrowserContext()));
  if (!sesion) {
    return;
  }
  const SessionID ventana =
      sessions::SessionTabHelper::IdForWindowContainingTab(contenido);
  const SessionID pestana = sessions::SessionTabHelper::IdForTab(contenido);
  if (ventana.is_valid() && pestana.is_valid()) {
    sesion->AddTabExtraData(ventana, pestana, kClaveSesion,
                            ParaSesion(contenido));
  }
}

void AsignarYGuardar(content::WebContents* contenido, const std::string& id) {
  if (contenido && IdDe(contenido) != id) {
    Asignar(contenido, id);
    GuardarEnSesion(contenido);
  }
}

// Vuelve a guardar las pestañas de una carpeta, al cambiar su nombre o su
// estado.
void GuardarCarpeta(TabStripModel* modelo, const std::string& id) {
  for (int i = 0; i < modelo->count(); ++i) {
    if (IdEn(modelo, i) == id) {
      GuardarEnSesion(modelo->GetWebContentsAt(i));
    }
  }
}

// Las pestañas que siguen en la ventana, en su orden, con las vistas
// divididas completas.
std::vector<tabs::TabHandle> Completar(
    const TabStripModel* modelo,
    const std::vector<tabs::TabHandle>& pestanas) {
  std::set<int> indices;
  for (const tabs::TabHandle& pestana : pestanas) {
    const int indice = modelo->GetIndexOfTab(pestana);
    if (indice == TabStripModel::kNoTab) {
      continue;
    }
    const Unidad unidad = UnidadEn(modelo, indice);
    for (int i = 0; i < unidad.cuantas; ++i) {
      indices.insert(unidad.primera + i);
    }
  }
  std::vector<tabs::TabHandle> completas;
  for (int indice : indices) {
    completas.push_back(modelo->GetTabAtIndex(indice)->GetHandle());
  }
  return completas;
}

// Saca cada pestaña de la carpeta en la que esté, sin avisar.
void SacarSinAvisar(TabStripModel* modelo,
                    const std::vector<tabs::TabHandle>& pestanas) {
  // De abajo arriba: así quedan en el mismo orden bajo la carpeta.
  for (const tabs::TabHandle& pestana : base::Reversed(pestanas)) {
    const int indice = modelo->GetIndexOfTab(pestana);
    const std::string id = IdEn(modelo, indice);
    if (id.empty()) {
      continue;
    }
    const Unidad unidad = UnidadEn(modelo, indice);
    const Tramo tramo = TramoDe(modelo, id);
    for (int i = 0; i < unidad.cuantas; ++i) {
      AsignarYGuardar(modelo->GetWebContentsAt(unidad.primera + i),
                      std::string());
    }
    const int fin = tramo.primera + tramo.cuantas;
    if (unidad.primera + unidad.cuantas < fin) {
      MoverUnidad(modelo, unidad, fin - unidad.cuantas,
                  modelo->GetTabGroupForTab(unidad.primera));
    }
  }
}

}  // namespace

bool EnEspanol() {
  return base::StartsWith(g_browser_process->GetApplicationLocale(), "es");
}

std::string IdEn(const TabStripModel* modelo, int indice) {
  return modelo->ContainsIndex(indice) ? IdDe(modelo->GetWebContentsAt(indice))
                                       : std::string();
}

std::vector<std::string> Lista(const TabStripModel* modelo,
                               const tab_groups::TabGroupId& espacio) {
  std::vector<std::string> lista;
  if (!modelo->group_model() ||
      !modelo->group_model()->ContainsTabGroup(espacio)) {
    return lista;
  }
  const gfx::Range rango =
      modelo->group_model()->GetTabGroup(espacio)->ListTabs();
  for (size_t i = rango.start(); i < rango.end(); ++i) {
    const std::string id = IdEn(modelo, static_cast<int>(i));
    if (!id.empty() && !std::ranges::contains(lista, id)) {
      lista.push_back(id);
    }
  }
  return lista;
}

Tramo TramoDe(const TabStripModel* modelo, const std::string& id) {
  Tramo tramo;
  for (int i = 0; i < modelo->count(); ++i) {
    if (IdEn(modelo, i) == id) {
      if (tramo.primera < 0) {
        tramo.primera = i;
      }
      // Hasta la última, aunque haya alguna suelta en medio.
      tramo.cuantas = i - tramo.primera + 1;
    }
  }
  return tramo;
}

std::string Crear(TabStripModel* modelo,
                  const std::vector<tabs::TabHandle>& pestanas,
                  const std::u16string& nombre) {
  std::vector<tabs::TabHandle> completas = Completar(modelo, pestanas);
  if (completas.empty()) {
    return std::string();
  }
  SacarSinAvisar(modelo, completas);
  const std::string id = Nueva(
      {.nombre = !nombre.empty() ? nombre
                 : EnEspanol()   ? std::u16string(u"Carpeta nueva")
                                 : std::u16string(u"New folder")});
  // La primera (con su vista dividida) marca el sitio; las demás van detrás.
  const Unidad unidad =
      UnidadEn(modelo, modelo->GetIndexOfTab(completas.front()));
  for (int i = 0; i < unidad.cuantas; ++i) {
    AsignarYGuardar(modelo->GetWebContentsAt(unidad.primera + i), id);
  }
  Meter(modelo, completas, id);
  return id;
}

void Meter(TabStripModel* modelo,
           const std::vector<tabs::TabHandle>& pestanas,
           const std::string& id) {
  const std::vector<tabs::TabHandle> completas = Completar(modelo, pestanas);
  const Tramo inicial = TramoDe(modelo, id);
  if (inicial.primera < 0) {
    return;
  }
  const std::optional<tab_groups::TabGroupId> espacio =
      modelo->GetTabGroupForTab(inicial.primera);
  for (const tabs::TabHandle& pestana : completas) {
    int indice = modelo->GetIndexOfTab(pestana);
    if (IdEn(modelo, indice) == id) {
      continue;
    }
    if (modelo->IsTabPinned(indice)) {
      indice = modelo->SetTabPinned(indice, false);
    }
    const Unidad unidad = UnidadEn(modelo, indice);
    const Tramo tramo = TramoDe(modelo, id);
    const int fin = tramo.primera + tramo.cuantas;
    MoverUnidad(modelo, unidad,
                unidad.primera < fin ? fin - unidad.cuantas : fin, espacio);
    const Unidad movida = UnidadEn(modelo, modelo->GetIndexOfTab(pestana));
    for (int i = 0; i < movida.cuantas; ++i) {
      AsignarYGuardar(modelo->GetWebContentsAt(movida.primera + i), id);
    }
  }
  Avisar();
}

void Sacar(TabStripModel* modelo,
           const std::vector<tabs::TabHandle>& pestanas) {
  SacarSinAvisar(modelo, Completar(modelo, pestanas));
  Avisar();
}

void AsignarSinMover(const std::vector<tabs::TabHandle>& pestanas,
                     const std::string& id) {
  for (const tabs::TabHandle& pestana : pestanas) {
    if (pestana.Get()) {
      AsignarYGuardar(pestana.Get()->GetContents(), id);
    }
  }
  Avisar();
}

void Renombrar(TabStripModel* modelo,
               const std::string& id,
               const std::u16string& nombre) {
  Carpeta carpeta = Buscar(id);
  const std::u16string limpio(
      base::TrimWhitespace(nombre, base::TRIM_ALL));
  if (limpio.empty() || limpio == carpeta.nombre) {
    return;
  }
  carpeta.nombre = limpio;
  Guardar(id, carpeta);
  GuardarCarpeta(modelo, id);
  Avisar();
}

void Plegar(TabStripModel* modelo, const std::string& id, bool plegada) {
  Carpeta carpeta = Buscar(id);
  if (carpeta.plegada == plegada) {
    return;
  }
  carpeta.plegada = plegada;
  Guardar(id, carpeta);
  GuardarCarpeta(modelo, id);
  Avisar();
}

void Deshacer(TabStripModel* modelo, const std::string& id) {
  for (int i = 0; i < modelo->count(); ++i) {
    if (IdEn(modelo, i) == id) {
      AsignarYGuardar(modelo->GetWebContentsAt(i), std::string());
    }
  }
  Avisar();
}

void Cerrar(TabStripModel* modelo, const std::string& id) {
  // De atrás adelante, para que no cambien los índices que faltan.
  for (int i = modelo->count() - 1; i >= 0; --i) {
    if (IdEn(modelo, i) == id) {
      modelo->CloseWebContentsAt(
          i, TabCloseTypes::CLOSE_USER_GESTURE |
                 TabCloseTypes::CLOSE_CREATE_HISTORICAL_TAB);
    }
  }
}

bool Mover(TabStripModel* modelo, const std::string& id, bool arriba) {
  const Tramo tramo = TramoDe(modelo, id);
  if (tramo.primera < 0) {
    return false;
  }
  const std::optional<tab_groups::TabGroupId> espacio =
      modelo->GetTabGroupForTab(tramo.primera);
  const int fin = tramo.primera + tramo.cuantas;
  const int vecina = arriba ? tramo.primera - 1 : fin;
  if (!modelo->ContainsIndex(vecina) || modelo->IsTabPinned(vecina) ||
      modelo->GetTabGroupForTab(vecina) != espacio) {
    return false;
  }
  // Se mueve la vecina (o su carpeta entera) al otro lado.
  Tramo bloque;
  const std::string otra = IdEn(modelo, vecina);
  if (!otra.empty()) {
    bloque = TramoDe(modelo, otra);
  } else {
    const Unidad unidad = UnidadEn(modelo, vecina);
    bloque = {unidad.primera, unidad.cuantas};
  }
  int faltan = bloque.cuantas;
  while (faltan > 0) {
    if (arriba) {
      const Unidad unidad = UnidadEn(modelo, bloque.primera);
      MoverUnidad(modelo, unidad, fin - unidad.cuantas, espacio);
      faltan -= unidad.cuantas;
    } else {
      const Unidad unidad =
          UnidadEn(modelo, bloque.primera + bloque.cuantas - 1);
      MoverUnidad(modelo, unidad, tramo.primera, espacio);
      faltan -= unidad.cuantas;
    }
  }
  Avisar();
  return true;
}

void Normalizar(TabStripModel* modelo) {
  if (arrastre_en_curso || !modelo) {
    return;
  }
  bool cambios = false;
  auto poner = [&](int indice, const std::string& id) {
    if (IdEn(modelo, indice) != id) {
      AsignarYGuardar(modelo->GetWebContentsAt(indice), id);
      cambios = true;
    }
  };

  // Los favoritos no van en carpetas.
  for (int i = 0; i < modelo->IndexOfFirstNonPinnedTab(); ++i) {
    poner(i, std::string());
  }

  // Las vistas divididas, enteras en la carpeta de su primera pestaña; y las
  // pestañas sueltas entre dos de la misma carpeta, dentro de ella.
  const int total = modelo->count();
  std::string anterior;
  std::optional<tab_groups::TabGroupId> espacio_anterior;
  for (int i = modelo->IndexOfFirstNonPinnedTab(); i < total;) {
    const Unidad unidad = UnidadEn(modelo, i);
    const std::optional<tab_groups::TabGroupId> espacio =
        modelo->GetTabGroupForTab(i);
    std::string id = IdEn(modelo, i);
    if (id.empty() && !anterior.empty() && espacio == espacio_anterior) {
      for (int j = i + unidad.cuantas;
           j < total && modelo->GetTabGroupForTab(j) == espacio; ++j) {
        const std::string siguiente = IdEn(modelo, j);
        if (!siguiente.empty()) {
          if (siguiente == anterior) {
            id = anterior;
          }
          break;
        }
      }
    }
    for (int j = 0; j < unidad.cuantas; ++j) {
      poner(i + j, id);
    }
    anterior = id;
    espacio_anterior = espacio;
    i += unidad.cuantas;
  }

  // Si una carpeta ha quedado partida, se queda con su trozo más largo.
  std::map<std::string, Tramo> mayores;
  auto recorrer = [&](auto trozo) {
    for (int i = modelo->IndexOfFirstNonPinnedTab(); i < total;) {
      const std::string id = IdEn(modelo, i);
      const std::optional<tab_groups::TabGroupId> espacio =
          modelo->GetTabGroupForTab(i);
      int fin = i + 1;
      while (fin < total && IdEn(modelo, fin) == id &&
             modelo->GetTabGroupForTab(fin) == espacio) {
        ++fin;
      }
      if (!id.empty()) {
        trozo(id, Tramo{i, fin - i});
      }
      i = fin;
    }
  };
  recorrer([&](const std::string& id, const Tramo& tramo) {
    Tramo& mayor = mayores[id];
    if (tramo.cuantas > mayor.cuantas) {
      mayor = tramo;
    }
  });
  recorrer([&](const std::string& id, const Tramo& tramo) {
    if (mayores[id].primera != tramo.primera) {
      for (int i = 0; i < tramo.cuantas; ++i) {
        poner(tramo.primera + i, std::string());
      }
    }
  });

  if (cambios) {
    Avisar();
  }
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
