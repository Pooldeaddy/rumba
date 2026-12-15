#include "rumba/carpetas/carpetas_en_grupo.h"

#include <algorithm>
#include <cstdlib>
#include <iterator>
#include <memory>
#include <optional>
#include <utility>
#include <variant>

#include "base/functional/bind.h"
#include "base/task/single_thread_task_runner.h"
#include "base/time/time.h"
#include "chrome/browser/ui/browser_tabstrip.h"
#include "chrome/browser/ui/browser_window/public/browser_window_interface.h"
#include "chrome/browser/ui/tabs/tab_strip_model.h"
#include "chrome/browser/ui/views/tabs/common/tab_collection_node.h"
#include "components/tabs/public/tab_collection.h"
#include "components/tabs/public/tab_interface.h"
#include "content/public/browser/web_contents.h"
#include "rumba/carpetas/carpetas.h"
#include "ui/gfx/geometry/rect.h"
#include "ui/views/layout/proposed_layout.h"
#include "ui/views/view.h"
#include "ui/views/widget/widget.h"
#include "url/gurl.h"

namespace rumba {
namespace {

// Separación entre pestañas en el lateral (kTabVerticalPadding de
// tab_group_view_vertical_layout.cc).
constexpr int kSeparacion = 2;
constexpr base::TimeDelta kEsperaParaAbrir = base::Milliseconds(600);

// Las pestañas de un hijo del espacio: una, o las de una vista dividida.
std::vector<const tabs::TabInterface*> PestanasDe(
    const TabCollectionNode& nodo) {
  std::vector<const tabs::TabInterface*> pestanas;
  if (nodo.type() == TabCollectionNode::Type::TAB) {
    const tabs::ConstChildPtr datos = nodo.GetNodeData();
    if (const auto* pestana =
            std::get_if<MayBeDangling<const tabs::TabInterface>>(&datos)) {
      pestanas.push_back(pestana->get());
    }
    return pestanas;
  }
  for (const auto& hijo : nodo.children()) {
    for (const tabs::TabInterface* pestana : PestanasDe(*hijo)) {
      pestanas.push_back(pestana);
    }
  }
  return pestanas;
}

std::string IdDeNodo(const TabCollectionNode& nodo) {
  for (const tabs::TabInterface* pestana : PestanasDe(nodo)) {
    if (pestana) {
      return carpetas::IdDe(pestana->GetContents());
    }
  }
  return std::string();
}

}  // namespace

CarpetasEnGrupo::CarpetasEnGrupo(
    views::View* vista,
    const TabCollectionNode* nodo,
    TabStripModel* modelo,
    BrowserWindowInterface* ventana,
    base::RepeatingCallback<const views::ProposedLayout&()> reparto)
    : vista_(vista),
      nodo_(nodo),
      modelo_(modelo),
      ventana_(ventana),
      reparto_(std::move(reparto)) {
  modelo_->AddObserver(this);
  aviso_ = carpetas::AlCambiar(base::BindRepeating(
      &CarpetasEnGrupo::Sincronizar, base::Unretained(this)));
  ProgramarSincronizar();
}

CarpetasEnGrupo::~CarpetasEnGrupo() {
  if (modelo_) {
    modelo_->RemoveObserver(this);
  }
}

CarpetasEnGrupo::Sitio CarpetasEnGrupo::SitioDe(
    const TabCollectionNode& hijo) const {
  Sitio sitio;
  const std::string id = IdDeNodo(hijo);
  const auto it = cabeceras_.find(id);
  if (id.empty() || it == cabeceras_.end()) {
    return sitio;
  }
  sitio.cabecera = it->second.get();
  if (carpetas::Buscar(id).plegada) {
    sitio.oculta = std::ranges::none_of(
        PestanasDe(hijo), [](const tabs::TabInterface* pestana) {
          return pestana && pestana->IsActivated();
        });
  }
  return sitio;
}

std::vector<views::View*> CarpetasEnGrupo::Cabeceras() const {
  std::vector<views::View*> vistas;
  for (const auto& [id, cabecera] : cabeceras_) {
    vistas.push_back(cabecera.get());
  }
  return vistas;
}

const TabCollectionNode* CarpetasEnGrupo::NodoDeCabecera(
    const views::View& vista,
    base::FunctionRef<bool(const views::View&)> arrastrada) const {
  for (const auto& [id, cabecera] : cabeceras_) {
    if (cabecera.get() != &vista) {
      continue;
    }
    for (const auto& hijo : nodo_->children()) {
      if (IdDeNodo(*hijo) == id && !arrastrada(*hijo->view())) {
        return hijo.get();
      }
    }
  }
  return nullptr;
}

void CarpetasEnGrupo::AlArrastrar(
    const gfx::Rect& bloque,
    base::FunctionRef<bool(const views::View&)> arrastrada) {
  carpetas::PonerArrastre(true);

  // Lo arrastrado y sus vecinas, en el orden del modelo.
  const TabCollectionNode* anterior = nullptr;
  const TabCollectionNode* siguiente = nullptr;
  std::vector<tabs::TabHandle> movidas;
  std::string actual;
  for (const auto& hijo : nodo_->children()) {
    if (arrastrada(*hijo->view())) {
      if (movidas.empty()) {
        actual = IdDeNodo(*hijo);
      }
      for (const tabs::TabInterface* pestana : PestanasDe(*hijo)) {
        movidas.push_back(pestana->GetHandle());
      }
      siguiente = nullptr;
    } else if (movidas.empty()) {
      anterior = hijo.get();
    } else if (!siguiente) {
      siguiente = hijo.get();
    }
  }
  if (movidas.empty()) {
    return;
  }

  // Dónde estaría cada vista si no estuviera lo arrastrado.
  std::map<const views::View*, gfx::Rect> sitios;
  int hueco = 0;
  for (const views::ChildLayout& puesto : reparto_.Run().child_layouts) {
    if (!puesto.visible) {
      continue;
    }
    if (arrastrada(*puesto.child_view)) {
      hueco += puesto.bounds.height() + kSeparacion;
      continue;
    }
    gfx::Rect sitio = puesto.bounds;
    sitio.Offset(0, -hueco);
    sitios[puesto.child_view.get()] = sitio;
  }
  auto sitio_de = [&](const views::View* vista) -> std::optional<gfx::Rect> {
    const auto it = sitios.find(vista);
    return it != sitios.end() ? std::make_optional(it->second) : std::nullopt;
  };
  auto cabecera_de = [&](const std::string& id) -> std::optional<gfx::Rect> {
    const auto it = cabeceras_.find(id);
    return it != cabeceras_.end() ? sitio_de(it->second.get()) : std::nullopt;
  };

  const int centro = bloque.CenterPoint().y();
  const int medio = bloque.height() / 2;
  // Lo que hay que pasarse del sitio para cambiar de carpeta: lo que ya está
  // dentro tarda en salir, y lo de fuera en entrar, así no parpadea.
  const int holgura = bloque.height() / 3;
  const std::string id_anterior =
      anterior ? IdDeNodo(*anterior) : std::string();
  const std::string id_siguiente =
      siguiente ? IdDeNodo(*siguiente) : std::string();

  // ¿Está por debajo de la cabecera de `id`?
  auto bajo_cabecera = [&](const std::string& id) {
    const std::optional<gfx::Rect> sitio = cabecera_de(id);
    return sitio && centro >= sitio->CenterPoint().y() + medio;
  };
  // ¿Está pegado a lo que acaba en `fin`?
  auto pegado_a = [&](int fin, bool dentro) {
    return centro <= fin + kSeparacion + medio + (dentro ? holgura : -holgura);
  };
  // En una carpeta plegada no se entra: antes hay que abrirla.
  auto se_puede = [&](const std::string& id) {
    return !id.empty() && (id == actual || !carpetas::Buscar(id).plegada);
  };

  std::string destino;
  if (!id_anterior.empty() && id_anterior == id_siguiente) {
    destino = id_anterior;
  } else if (se_puede(id_siguiente) && bajo_cabecera(id_siguiente)) {
    destino = id_siguiente;
  } else if (se_puede(id_anterior)) {
    std::optional<gfx::Rect> sitio = sitio_de(anterior->view());
    if (!sitio) {
      sitio = cabecera_de(id_anterior);
    }
    if (sitio && pegado_a(sitio->bottom(), id_anterior == actual)) {
      destino = id_anterior;
    }
  } else if (!actual.empty() && actual != id_anterior &&
             actual != id_siguiente) {
    // La carpeta entera va en el arrastre: se deshace si se aleja de ella.
    const std::optional<gfx::Rect> sitio = cabecera_de(actual);
    if (sitio && centro >= sitio->CenterPoint().y() &&
        pegado_a(sitio->bottom(), /*dentro=*/true)) {
      destino = actual;
    }
  }

  // Parado sobre una carpeta plegada: se abre, para poder soltar dentro.
  std::string plegada;
  if (destino.empty()) {
    for (const auto& [id, cabecera] : cabeceras_) {
      const std::optional<gfx::Rect> sitio = sitio_de(cabecera.get());
      if (sitio && carpetas::Buscar(id).plegada &&
          std::abs(centro - sitio->CenterPoint().y() - medio) <= medio) {
        plegada = id;
      }
    }
  }
  if (plegada != por_abrir_) {
    por_abrir_ = plegada;
    abrir_.Stop();
    if (!plegada.empty()) {
      abrir_.Start(FROM_HERE, kEsperaParaAbrir,
                   base::BindOnce(&CarpetasEnGrupo::AbrirPlegada,
                                  base::Unretained(this)));
    }
  }

  if (destino != actual) {
    carpetas::AsignarSinMover(movidas, destino);
  }
}

void CarpetasEnGrupo::AbrirPlegada() {
  const std::string id = std::exchange(por_abrir_, std::string());
  if (modelo_ && !id.empty()) {
    carpetas::Plegar(modelo_, id, false);
  }
}

void CarpetasEnGrupo::AlTerminarArrastre() {
  abrir_.Stop();
  por_abrir_.clear();
  carpetas::PonerArrastre(false);
  ProgramarSincronizar();
}

void CarpetasEnGrupo::OnTabStripModelChanged(
    TabStripModel* modelo,
    const TabStripModelChange& cambio,
    const TabStripSelectionChange& seleccion) {
  if (cambio.type() == TabStripModelChange::kReplaced) {
    // Chromium puede cambiar el contenido de una pestaña descartada: la
    // carpeta sigue con ella.
    const auto* reemplazo = cambio.GetReplace();
    const std::string id = carpetas::IdDe(reemplazo->old_contents);
    if (!id.empty()) {
      carpetas::Asignar(reemplazo->new_contents, id);
    }
  }
  // También al cambiar de pestaña: en una carpeta plegada solo se ve la
  // activa.
  if (cambio.type() != TabStripModelChange::kSelectionOnly) {
    ProgramarSincronizar();
  } else if (seleccion.active_tab_changed() && !cabeceras_.empty()) {
    vista_->InvalidateLayout();
  }
}

void CarpetasEnGrupo::TabGroupedStateChanged(
    TabStripModel* modelo,
    std::optional<tab_groups::TabGroupId> anterior,
    std::optional<tab_groups::TabGroupId> nuevo,
    tabs::TabHandle pestana) {
  ProgramarSincronizar();
}

void CarpetasEnGrupo::OnTabStripModelDestroyed(TabStripModel* modelo) {
  modelo_ = nullptr;
}

void CarpetasEnGrupo::AlternarCarpeta(const std::string& id) {
  if (modelo_) {
    carpetas::Plegar(modelo_, id, !carpetas::Buscar(id).plegada);
  }
}

void CarpetasEnGrupo::RenombrarCarpeta(const std::string& id,
                                       const std::u16string& nombre) {
  if (modelo_) {
    carpetas::Renombrar(modelo_, id, nombre);
  }
}

void CarpetasEnGrupo::NuevaPestanaEnCarpeta(const std::string& id) {
  if (!modelo_) {
    return;
  }
  const carpetas::Tramo tramo = carpetas::TramoDe(modelo_, id);
  if (tramo.primera < 0) {
    return;
  }
  carpetas::Plegar(modelo_, id, false);
  chrome::AddTabAt(ventana_, GURL(), tramo.primera + tramo.cuantas,
                   /*foreground=*/true,
                   modelo_->GetTabGroupForTab(tramo.primera));
  if (tabs::TabInterface* nueva = modelo_->GetActiveTab()) {
    carpetas::Meter(modelo_, {nueva->GetHandle()}, id);
  }
}

void CarpetasEnGrupo::DeshacerCarpeta(const std::string& id) {
  if (modelo_) {
    carpetas::Deshacer(modelo_, id);
  }
}

void CarpetasEnGrupo::CerrarCarpeta(const std::string& id) {
  if (modelo_) {
    carpetas::Cerrar(modelo_, id);
  }
}

void CarpetasEnGrupo::ArrastrarCarpeta(const std::string& id, int y) {
  const auto it = cabeceras_.find(id);
  if (!modelo_ || it == cabeceras_.end() || !vista_->GetWidget()) {
    return;
  }
  // El reparto de ahora, por si el último cambio aún no se ha colocado.
  vista_->GetWidget()->LayoutRootViewIfNecessary();

  // Alto de cada bloque del espacio: una pestaña suelta o una carpeta entera.
  const views::ProposedLayout& reparto = reparto_.Run();
  auto sitio_de = [&](const views::View* vista) {
    const auto puesto = std::ranges::find_if(
        reparto.child_layouts, [&](const views::ChildLayout& p) {
          return p.child_view == vista && p.visible;
        });
    return puesto != reparto.child_layouts.end() ? puesto->bounds
                                                 : gfx::Rect();
  };
  struct Bloque {
    std::string id;
    int alto = 0;
  };
  std::vector<Bloque> bloques;
  for (const auto& hijo : nodo_->children()) {
    const std::string suya = IdDeNodo(*hijo);
    if (suya.empty() || bloques.empty() || bloques.back().id != suya) {
      bloques.push_back({suya, 0});
      const auto cabecera = cabeceras_.find(suya);
      if (cabecera != cabeceras_.end()) {
        bloques.back().alto +=
            sitio_de(cabecera->second.get()).height() + kSeparacion;
      }
    }
    const gfx::Rect sitio = sitio_de(hijo->view());
    if (!sitio.IsEmpty()) {
      bloques.back().alto += sitio.height() + kSeparacion;
    }
  }
  const auto propio = std::ranges::find(bloques, id, &Bloque::id);
  if (propio == bloques.end()) {
    return;
  }

  // Al bajar, solo si la cabecera sigue quedando por encima del ratón: así no
  // va y viene.
  const gfx::Rect cabecera = sitio_de(it->second.get());
  const auto abajo = std::next(propio);
  if (y < cabecera.y() && propio != bloques.begin()) {
    carpetas::Mover(modelo_, id, /*arriba=*/true);
  } else if (abajo != bloques.end() && y >= cabecera.y() + abajo->alto) {
    carpetas::Mover(modelo_, id, /*arriba=*/false);
  }
}

void CarpetasEnGrupo::ProgramarSincronizar() {
  if (programado_) {
    return;
  }
  programado_ = true;
  base::SingleThreadTaskRunner::GetCurrentDefault()->PostTask(
      FROM_HERE,
      base::BindOnce(&CarpetasEnGrupo::Ordenar, weak_factory_.GetWeakPtr()));
}

void CarpetasEnGrupo::Ordenar() {
  programado_ = false;
  if (modelo_) {
    carpetas::Normalizar(modelo_);
    Sincronizar();
  }
}

void CarpetasEnGrupo::Sincronizar() {
  std::map<std::string, int> cuantas;
  for (const auto& hijo : nodo_->children()) {
    const std::string id = IdDeNodo(*hijo);
    if (!id.empty()) {
      cuantas[id] += static_cast<int>(PestanasDe(*hijo).size());
    }
  }

  bool cambios = false;
  for (auto it = cabeceras_.begin(); it != cabeceras_.end();) {
    if (cuantas.contains(it->first)) {
      ++it;
      continue;
    }
    CabeceraCarpeta* cabecera = it->second.get();
    it = cabeceras_.erase(it);
    // La cabecera puede ser quien ha pedido el cambio: se borra después.
    base::SingleThreadTaskRunner::GetCurrentDefault()->DeleteSoon(
        FROM_HERE, vista_->RemoveChildViewT(cabecera));
    cambios = true;
  }
  for (const auto& [id, pestanas] : cuantas) {
    raw_ptr<CabeceraCarpeta>& cabecera = cabeceras_[id];
    if (!cabecera) {
      cabecera = vista_->AddChildView(std::make_unique<CabeceraCarpeta>(
          id, weak_factory_.GetWeakPtr()));
      cambios = true;
    }
    const carpetas::Carpeta carpeta = carpetas::Buscar(id);
    cabecera->Poner(carpeta.nombre, carpeta.plegada, pestanas);
    if (carpetas::TomarPeticionDeNombre(id)) {
      base::SingleThreadTaskRunner::GetCurrentDefault()->PostTask(
          FROM_HERE, base::BindOnce(&CarpetasEnGrupo::EditarNombre,
                                    weak_factory_.GetWeakPtr(), id));
    }
  }
  if (cambios || !cuantas.empty()) {
    vista_->InvalidateLayout();
  }
}

void CarpetasEnGrupo::EditarNombre(const std::string& id) {
  const auto it = cabeceras_.find(id);
  if (it != cabeceras_.end()) {
    it->second->EditarNombre();
  }
}

}  // namespace rumba
