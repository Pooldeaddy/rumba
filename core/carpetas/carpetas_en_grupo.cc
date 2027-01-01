#include "rumba/carpetas/carpetas_en_grupo.h"

#include <algorithm>
#include <cstdlib>
#include <memory>
#include <optional>
#include <set>
#include <utility>
#include <variant>

#include "base/functional/bind.h"
#include "base/no_destructor.h"
#include "base/task/single_thread_task_runner.h"
#include "base/time/time.h"
#include "chrome/browser/profiles/profile.h"
#include "chrome/browser/ui/browser_tabstrip.h"
#include "chrome/browser/ui/browser_window/public/browser_window_interface.h"
#include "chrome/browser/ui/layout_constants.h"
#include "chrome/browser/ui/tabs/tab_group_model.h"
#include "chrome/browser/ui/tabs/tab_strip_model.h"
#include "chrome/browser/ui/views/tabs/common/tab_collection_node.h"
#include "components/tab_groups/tab_group_visual_data.h"
#include "components/tabs/public/tab_collection.h"
#include "components/tabs/public/tab_group.h"
#include "components/tabs/public/tab_interface.h"
#include "content/public/browser/invalidate_type.h"
#include "content/public/browser/web_contents.h"
#include "rumba/carpetas/cabecera_espacio.h"
#include "rumba/carpetas/carpetas.h"
#include "rumba/carpetas/ordenar.h"
#include "cc/paint/paint_flags.h"
#include "ui/base/metadata/metadata_impl_macros.h"
#include "ui/gfx/canvas.h"
#include "ui/gfx/geometry/rect.h"
#include "ui/gfx/geometry/rect_f.h"
#include "ui/gfx/range/range.h"
#include "ui/views/accessibility/view_accessibility.h"
#include "ui/views/layout/proposed_layout.h"
#include "ui/views/view.h"
#include "ui/views/widget/widget.h"
#include "url/gurl.h"
#include "rumba/idioma/idioma.h"

namespace rumba {
namespace {

// Separación entre filas en el lateral (kTabVerticalPadding de
// tab_group_view_vertical_layout.cc).
constexpr int kSeparacion = 2;
// Lo que se mete hacia dentro cada nivel, hasta un tope: muy adentro no
// quedaría sitio para el título.
constexpr int kSangria = 14;
constexpr int kNivelesConSangria = 6;
constexpr base::TimeDelta kEsperaParaAbrir = base::Milliseconds(600);

// El espacio por el que se está arrastrando un enlace.
base::WeakPtr<CarpetasEnGrupo>& ConEnlace() {
  static base::NoDestructor<base::WeakPtr<CarpetasEnGrupo>> espacio;
  return *espacio;
}

int SangriaDe(int nivel) {
  return std::min(nivel, kNivelesConSangria) * kSangria;
}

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

// El número con el que está en el árbol.
int NumeroDe(const TabCollectionNode& nodo) {
  const std::vector<const tabs::TabInterface*> pestanas = PestanasDe(nodo);
  return pestanas.empty() ? 0 : pestanas.front()->GetHandle().raw_value();
}

bool EstaActiva(const TabCollectionNode& nodo) {
  return std::ranges::any_of(PestanasDe(nodo),
                             [](const tabs::TabInterface* pestana) {
                               return pestana->IsActivated();
                             });
}

}  // namespace

// El fondo de una carpeta abierta y de lo que lleva dentro, con el lateral en
// iconos: ahí no hay sitio para sangrías.
class FondoCarpeta : public views::View {
  METADATA_HEADER(FondoCarpeta, views::View)

 public:
  FondoCarpeta() {
    SetCanProcessEventsWithinSubtree(false);
    GetViewAccessibility().SetIsIgnored(true);
  }

  void PonerColor(SkColor color) {
    if (color != color_) {
      color_ = color;
      SchedulePaint();
    }
  }

  void OnPaint(gfx::Canvas* lienzo) override {
    cc::PaintFlags pincel;
    pincel.setAntiAlias(true);
    pincel.setColor(SkColorSetA(color_, 0x38));
    lienzo->DrawRoundRect(
        gfx::RectF(GetLocalBounds()),
        GetLayoutConstant(LayoutConstant::kVerticalTabCornerRadius), pincel);
  }

 private:
  SkColor color_ = SK_ColorTRANSPARENT;
};

BEGIN_METADATA(FondoCarpeta)
END_METADATA

CarpetasEnGrupo::FilaVista::FilaVista() = default;
CarpetasEnGrupo::FilaVista::FilaVista(const FilaVista&) = default;
CarpetasEnGrupo::FilaVista& CarpetasEnGrupo::FilaVista::operator=(
    const FilaVista&) = default;
CarpetasEnGrupo::FilaVista::~FilaVista() = default;

CarpetasEnGrupo::CarpetasEnGrupo(
    views::View* vista,
    const TabCollectionNode* nodo,
    const tab_groups::TabGroupId& espacio,
    TabStripModel* modelo,
    BrowserWindowInterface* ventana,
    base::RepeatingCallback<const views::ProposedLayout&()> reparto)
    : vista_(vista),
      nodo_(nodo),
      espacio_(espacio),
      modelo_(modelo),
      ventana_(ventana),
      reparto_(std::move(reparto)) {
  nombre_ = vista_->AddChildView(std::make_unique<CabeceraEspacio>(modelo));
  const bool incognito = modelo->profile()->IsOffTheRecord();
  linea_ = vista_->AddChildView(std::make_unique<LineaEspacio>(
      incognito ? base::RepeatingClosure()
                : base::BindRepeating(&CarpetasEnGrupo::Limpiar,
                                      weak_factory_.GetWeakPtr()),
      incognito ? base::RepeatingClosure()
                : base::BindRepeating(&CarpetasEnGrupo::OrdenarConIA,
                                      weak_factory_.GetWeakPtr()),
      base::BindRepeating(&carpetas::TextoOrden, espacio)));
  despliegue_.SetSlideDuration(base::Milliseconds(240));
  despliegue_.SetTweenType(gfx::Tween::FAST_OUT_SLOW_IN);
  modelo_->AddObserver(this);
  aviso_ = carpetas::AlCambiar(base::BindRepeating(
      &CarpetasEnGrupo::Sincronizar, base::Unretained(this)));
  ProgramarSincronizar();
}

CarpetasEnGrupo::~CarpetasEnGrupo() {
  if (modelo_) {
    modelo_->RemoveObserver(this);
  }
  nombre_->Soltar();
}

std::vector<CarpetasEnGrupo::FilaVista> CarpetasEnGrupo::Filas(
    bool desplegado,
    bool con_nombre) const {
  using Tipo = carpetas::Fila::Tipo;
  std::vector<FilaVista> filas;
  std::set<const TabCollectionNode*> puestas;
  std::set<const views::View*> cabeceras_puestas;

  auto poner_pestana = [&](const TabCollectionNode& nodo, Tipo tipo,
                           const std::string& padre, int nivel, bool visible) {
    puestas.insert(&nodo);
    FilaVista fila;
    fila.vista = nodo.view();
    fila.sangria = desplegado ? SangriaDe(nivel) : 0;
    fila.visible = visible;
    fila.fila = {.tipo = tipo,
                 .clave = {.pestana = NumeroDe(nodo)},
                 .padre = padre};
    filas.push_back(fila);
  };

  {
    FilaVista nombre;
    nombre.vista = nombre_;
    nombre.visible = desplegado && con_nombre;
    nombre.alto = CabeceraEspacio::kAlto;
    filas.push_back(nombre);

    std::map<int, const TabCollectionNode*> nodos;
    for (const auto& hijo : nodo_->children()) {
      nodos[NumeroDe(*hijo)] = hijo.get();
    }
    const std::vector<carpetas::Plano> planos =
        carpetas::Aplanar(carpetas::ArbolDe(espacio_));
    // La carpeta plegada más de fuera que se está recorriendo.
    const carpetas::Plano* plegada = nullptr;
    // La que se está abriendo o cerrando, y cuánto se ve de su contenido.
    const carpetas::Plano* animada = nullptr;
    const bool animando = !animada_.empty() && despliegue_.is_animating();
    const float escala = static_cast<float>(despliegue_.GetCurrentValue());
    // Los fondos de las carpetas que se están recorriendo, con su nivel.
    std::vector<std::pair<int, raw_ptr<views::View>>> dentro_de;
    auto poner_fondos = [&](FilaVista& fila) {
      if (!desplegado) {
        for (const auto& [nivel, fondo] : dentro_de) {
          fila.fondos.push_back(fondo);
        }
      }
    };
    for (const carpetas::Plano& plano : planos) {
      while (!dentro_de.empty() && plano.nivel <= dentro_de.back().first) {
        dentro_de.pop_back();
      }
      if (plegada && plano.nivel <= plegada->nivel) {
        plegada = nullptr;
      }
      if (animada && plano.nivel <= animada->nivel) {
        animada = nullptr;
      }
      if (!plano.clave.es_carpeta()) {
        const auto it = nodos.find(plano.clave.pestana);
        if (it == nodos.end()) {
          continue;
        }
        // En una plegada solo se ve la pestaña activa.
        poner_pestana(*it->second, Tipo::kPestana,
                      plegada ? plegada->clave.carpeta : plano.padre,
                      plegada ? plegada->nivel + 1 : plano.nivel,
                      !plegada || EstaActiva(*it->second));
        // La activa se ve igual abierta o cerrada: no se anima.
        if (animada && !plegada && !EstaActiva(*it->second)) {
          filas.back().escala = escala;
        }
        poner_fondos(filas.back());
        continue;
      }
      const auto it = cabeceras_.find(plano.clave.carpeta);
      if (it == cabeceras_.end()) {
        continue;
      }
      const bool cerrada = carpetas::Buscar(plano.clave.carpeta).plegada;
      FilaVista fila;
      fila.vista = it->second.get();
      fila.sangria = desplegado ? SangriaDe(plano.nivel) : 0;
      fila.visible = !plegada;
      if (animada && !plegada) {
        fila.escala = escala;
      }
      fila.alto = CabeceraCarpeta::Alto();
      fila.fila = {.tipo = Tipo::kCarpeta,
                   .clave = plano.clave,
                   .padre = plano.padre,
                   .plegada = cerrada};
      if (const auto fondo = fondos_.find(plano.clave.carpeta);
          fondo != fondos_.end()) {
        dentro_de.emplace_back(plano.nivel, fondo->second.get());
      }
      poner_fondos(fila);
      filas.push_back(fila);
      cabeceras_puestas.insert(it->second.get());
      const bool es_animada =
          animando && !plegada && !animada && plano.clave.carpeta == animada_;
      if (es_animada) {
        animada = &plano;
      }
      // Mientras se cierra, su contenido se sigue viendo hasta encogerse.
      if (cerrada && !plegada && !(es_animada && cerrando_)) {
        plegada = &plano;
      }
    }

    // Sin nada fijado, la línea solo hace falta para arrastrar por encima.
    FilaVista linea;
    linea.vista = linea_;
    linea.visible = !planos.empty() || arrastrando_;
    linea.alto = LineaEspacio::kAlto;
    linea.fila = {.tipo = Tipo::kLinea};
    filas.push_back(linea);
  }

  for (const auto& hijo : nodo_->children()) {
    if (!puestas.contains(hijo.get())) {
      poner_pestana(*hijo, Tipo::kDia, std::string(), 0, true);
    }
  }

  // Todas las vistas tienen que estar, aunque no se vean.
  auto esconder = [&](views::View* vista) {
    FilaVista fila;
    fila.vista = vista;
    fila.visible = false;
    fila.alto = 0;
    filas.push_back(fila);
  };
  for (const auto& [id, cabecera] : cabeceras_) {
    if (!cabeceras_puestas.contains(cabecera.get())) {
      esconder(cabecera.get());
    }
  }
  return filas;
}

std::vector<views::View*> CarpetasEnGrupo::Propias() const {
  std::vector<views::View*> vistas = {nombre_, linea_};
  for (const auto& [id, cabecera] : cabeceras_) {
    vistas.push_back(cabecera.get());
  }
  return vistas;
}

std::vector<views::View*> CarpetasEnGrupo::Fondos() const {
  std::vector<views::View*> vistas;
  for (const auto& [id, fondo] : fondos_) {
    vistas.push_back(fondo.get());
  }
  return vistas;
}

std::vector<carpetas::Fila> CarpetasEnGrupo::FilasSin(
    base::FunctionRef<bool(const FilaVista&)> arrastrada) const {
  // Del reparto solo valen los altos y dónde empieza todo: si el último cambio
  // aún no se ha colocado, lo demás está sin actualizar.
  std::map<const views::View*, int> altos;
  int y = 0;
  bool con_nombre = false;
  for (const views::ChildLayout& puesto : reparto_.Run().child_layouts) {
    // Aunque no se vea (lateral en iconos), dice dónde empiezan las filas.
    if (puesto.child_view.get() == nombre_) {
      y = puesto.bounds.y();
      con_nombre = puesto.visible;
    }
    if (puesto.visible) {
      altos[puesto.child_view.get()] = puesto.bounds.height();
    }
  }
  std::vector<carpetas::Fila> filas;
  for (const FilaVista& vista : Filas(/*desplegado=*/true, con_nombre)) {
    if (!vista.visible || (vista.fila && arrastrada(vista))) {
      continue;
    }
    const auto it = altos.find(vista.vista.get());
    const int alto =
        vista.alto.value_or(it != altos.end() ? it->second
                                              : vista.vista->height());
    if (vista.fila) {
      carpetas::Fila fila = *vista.fila;
      fila.y = y;
      fila.alto = alto;
      filas.push_back(fila);
    }
    y += alto + kSeparacion;
  }
  return filas;
}

void CarpetasEnGrupo::MirarPlegadas(const std::vector<carpetas::Fila>& filas,
                                    int arriba,
                                    int alto) {
  std::string plegada;
  for (const carpetas::Fila& fila : filas) {
    if (fila.tipo == carpetas::Fila::Tipo::kCarpeta && fila.plegada &&
        std::abs(arriba - fila.centro()) <= alto / 2) {
      plegada = fila.clave.carpeta;
    }
  }
  if (plegada == por_abrir_) {
    return;
  }
  por_abrir_ = plegada;
  abrir_.Stop();
  if (!plegada.empty()) {
    abrir_.Start(FROM_HERE, kEsperaParaAbrir,
                 base::BindOnce(&CarpetasEnGrupo::AbrirPlegada,
                                base::Unretained(this)));
  }
}

const TabCollectionNode* CarpetasEnGrupo::AlArrastrar(
    const gfx::Rect& bloque,
    base::FunctionRef<bool(const views::View&)> arrastrada) {
  carpetas::PonerArrastre(true);

  std::vector<tabs::TabHandle> movidas;
  for (const auto& hijo : nodo_->children()) {
    if (hijo->view() && arrastrada(*hijo->view())) {
      for (const tabs::TabInterface* pestana : PestanasDe(*hijo)) {
        movidas.push_back(pestana->GetHandle());
      }
    }
  }
  if (movidas.empty() || !modelo_) {
    return nullptr;
  }
  const bool primera = !arrastrando_;
  if (primera) {
    arrastrando_ = true;
    // De dónde sale.
    origenes_ = carpetas::OrigenesDe(espacio_, movidas);
    const std::optional<std::string> padre = carpetas::PadreDe(
        carpetas::ArbolDe(espacio_), {.pestana = movidas.front().raw_value()});
    destino_ = carpetas::Destino{.fijada = padre.has_value(),
                                 .padre = padre.value_or(std::string())};
  }

  const std::vector<carpetas::Fila> filas = FilasSin(
      [&](const FilaVista& fila) { return arrastrada(*fila.vista); });
  // Encima de una carpeta cerrada el hueco no se mueve: se mete al soltar.
  std::string sobre;
  int arriba = bloque.y();
  for (const carpetas::Fila& fila : filas) {
    if (fila.tipo != carpetas::Fila::Tipo::kCarpeta) {
      continue;
    }
    if (fila.plegada) {
      const auto cabecera = cabeceras_.find(fila.clave.carpeta);
      const views::ChildLayout* const puesta =
          cabecera != cabeceras_.end()
              ? reparto_.Run().GetLayoutFor(cabecera->second.get())
              : nullptr;
      if (puesta && carpetas::EncimaDe(fila, puesta->bounds.y(), arriba)) {
        sobre = fila.clave.carpeta;
        break;
      }
    } else if (fila.clave.carpeta == abierta_) {
      // Se ha abierto bajo el ratón: se entra por arriba, no se salta.
      const int dentro = fila.y + fila.alto / 4;
      if (arriba < fila.y - fila.alto / 4) {
        abierta_.clear();
      } else if (arriba < dentro) {
        arriba = dentro;
      }
    }
  }
  PonerSobre(sobre);
  const carpetas::Destino destino =
      sobre.empty() || primera
          ? carpetas::ElegirDestino(filas, arriba, destino_)
          : *destino_;
  if (destino != destino_) {
    destino_ = destino;
    vista_->InvalidateLayout();
  }
  const std::optional<tabs::TabHandle> detras =
      carpetas::Soltar(modelo_, espacio_, movidas, destino);
  if (detras) {
    for (const auto& hijo : nodo_->children()) {
      if (NumeroDe(*hijo) == detras->raw_value()) {
        return hijo.get();
      }
    }
  }
  return nullptr;
}

void CarpetasEnGrupo::AbrirPlegada() {
  const std::string id = std::exchange(por_abrir_, std::string());
  if (modelo_ && !id.empty()) {
    if (arrastrando_) {
      abierta_ = id;
    }
    carpetas::Plegar(modelo_, id, false);
  }
}

void CarpetasEnGrupo::PonerSobre(const std::string& id) {
  if (id == sobre_) {
    return;
  }
  for (const std::string& una : {sobre_, id}) {
    if (const auto it = cabeceras_.find(una); it != cabeceras_.end()) {
      it->second->PonerDestino(una == id);
    }
  }
  sobre_ = id;
  abrir_.Stop();
  por_abrir_.clear();
  if (!id.empty() && carpetas::Buscar(id).plegada) {
    por_abrir_ = id;
    abrir_.Start(FROM_HERE, kEsperaParaAbrir,
                 base::BindOnce(&CarpetasEnGrupo::AbrirPlegada,
                                base::Unretained(this)));
  }
}

base::OnceClosure CarpetasEnGrupo::AlSoltarDentro(
    std::vector<tabs::TabHandle> pestanas) {
  if (!arrastrando_ || sobre_.empty()) {
    return base::OnceClosure();
  }
  return base::BindOnce(&CarpetasEnGrupo::MeterEn, weak_factory_.GetWeakPtr(),
                        std::move(pestanas), sobre_);
}

void CarpetasEnGrupo::MeterEn(std::vector<tabs::TabHandle> pestanas,
                              const std::string& id) {
  if (modelo_) {
    carpetas::Meter(modelo_, pestanas, id);
  }
}

std::optional<BrowserRootView::DropIndex> CarpetasEnGrupo::AlPasarEnlace(
    const gfx::Point& punto) {
  if (!modelo_ || !EstaEnLaTira()) {
    return std::nullopt;
  }
  const carpetas::Destino destino = DestinoEn(punto.y());
  if (!destino.fijada) {
    PonerSobre(std::string());
    return std::nullopt;
  }
  PonerSobre(destino.padre);
  ConEnlace() = weak_factory_.GetWeakPtr();

  // La flecha: a la carpeta o al borde entre las dos filas.
  int y = punto.y();
  std::optional<int> fin;
  for (const carpetas::Fila& fila :
       FilasSin([](const FilaVista&) { return false; })) {
    if (destino.antes_de ? fila.clave == *destino.antes_de
                         : fila.tipo == carpetas::Fila::Tipo::kCarpeta &&
                               fila.clave.carpeta == destino.padre) {
      fin = destino.antes_de ? fila.y : fila.centro();
      break;
    }
    if (!destino.antes_de && destino.padre.empty() &&
        fila.tipo == carpetas::Fila::Tipo::kLinea) {
      fin = fila.y;
      break;
    }
  }
  gfx::Point flecha(0, fin.value_or(y));
  views::View::ConvertPointToScreen(vista_, &flecha);
  return BrowserRootView::DropIndex{
      .index = static_cast<int>(
          modelo_->group_model()->GetTabGroup(espacio_)->ListTabs().end()),
      .relative_to_index =
          BrowserRootView::DropIndex::RelativeToIndex::kInsertBeforeIndex,
      .rumba_espacio = espacio_,
      .rumba_destino = destino,
      .rumba_y = flecha.y()};
}

// static
void CarpetasEnGrupo::PararEnlace() {
  if (ConEnlace()) {
    ConEnlace()->PonerSobre(std::string());
  }
  ConEnlace().reset();
}

bool CarpetasEnGrupo::EstaEnLaTira() const {
  return modelo_->group_model() &&
         modelo_->group_model()->ContainsTabGroup(espacio_);
}

void CarpetasEnGrupo::AlTerminarArrastre() {
  arrastrando_ = false;
  destino_.reset();
  origenes_.clear();
  abierta_.clear();
  PonerSobre(std::string());
  abrir_.Stop();
  por_abrir_.clear();
  carpetas::PonerArrastre(false);
  ProgramarSincronizar();
}

std::optional<int> CarpetasEnGrupo::Tope() const {
  return nombre_->GetVisible() ? std::make_optional(nombre_->bounds().bottom())
                               : std::nullopt;
}

carpetas::Destino CarpetasEnGrupo::DestinoEn(int y) const {
  std::vector<carpetas::Fila> filas =
      FilasSin([](const FilaVista&) { return false; });
  // Sin nada fijado no hay línea: está delante de las del día.
  if (!filas.empty() &&
      filas.front().tipo == carpetas::Fila::Tipo::kDia) {
    filas.insert(filas.begin(), {.tipo = carpetas::Fila::Tipo::kLinea,
                                 .y = filas.front().y});
  }
  // En el centro de una carpeta cerrada, dentro; en sus bordes, al lado.
  for (const carpetas::Fila& fila : filas) {
    if (fila.tipo == carpetas::Fila::Tipo::kCarpeta && fila.plegada &&
        std::abs(y - fila.centro()) <= fila.alto * 3 / 10) {
      return {.fijada = true, .padre = fila.clave.carpeta};
    }
  }
  // Como si el ratón llevara la fila por el centro.
  const int alto = GetLayoutConstant(LayoutConstant::kVerticalTabHeight);
  return carpetas::ElegirDestino(filas, y - alto / 2, std::nullopt);
}

bool CarpetasEnGrupo::AlCruzar(const std::optional<gfx::Point>& punto,
                               bool favoritas) {
  if (favoritas) {
    PonerSobre(std::string());
  }
  if (!punto || !modelo_ || !nombre_->GetVisible()) {
    nombre_->Avisar(std::u16string());
    return false;
  }
  const gfx::Rect sitio = nombre_->GetBoundsInScreen();
  const bool dentro = punto->y() >= sitio.CenterPoint().y();
  if (punto->x() < sitio.x() || punto->x() >= sitio.right() ||
      dentro != favoritas) {
    nombre_->Avisar(std::u16string());
    return false;
  }
  if (!favoritas) {
    // Sin texto: lo dice la zona de favoritos, que se enciende entera.
    nombre_->Avisar(std::u16string());
    return true;
  }
  const carpetas::Destino destino =
      DestinoEn(views::View::ConvertPointFromScreen(vista_, *punto).y());
  PonerSobre(destino.padre);
  if (!destino.fijada) {
    nombre_->Avisar(idioma::Texto(u"Suelta para dejarla en el espacio", u"Drop to keep it in the space"));
  } else if (destino.padre.empty()) {
    nombre_->Avisar(idioma::Texto(u"Suelta para fijarla en el espacio", u"Drop to pin it in the space"));
  } else {
    nombre_->Avisar((idioma::Texto(u"Suelta para meterla en ", u"Drop to move it to ")) +
                    carpetas::Buscar(destino.padre).nombre);
  }
  return true;
}

base::OnceClosure CarpetasEnGrupo::AlSoltarCruzando(
    const gfx::Point& punto,
    bool favoritas,
    std::vector<tabs::TabHandle> pestanas) {
  return base::BindOnce(
      &CarpetasEnGrupo::Cruzar, weak_factory_.GetWeakPtr(),
      std::move(pestanas), origenes_,
      favoritas ? std::make_optional(DestinoEn(
                      views::View::ConvertPointFromScreen(vista_, punto).y()))
                : std::nullopt);
}

void CarpetasEnGrupo::Cruzar(std::vector<tabs::TabHandle> pestanas,
                             std::vector<carpetas::Origen> origenes,
                             std::optional<carpetas::Destino> destino) {
  if (!modelo_) {
    return;
  }
  if (destino) {
    carpetas::Llevar(modelo_, pestanas, espacio_, *destino);
  } else {
    carpetas::HacerFavoritas(modelo_, pestanas, origenes);
  }
}

void CarpetasEnGrupo::OnTabStripModelChanged(
    TabStripModel* modelo,
    const TabStripModelChange& cambio,
    const TabStripSelectionChange& seleccion) {
  if (cambio.type() == TabStripModelChange::kReplaced) {
    // Chromium puede cambiar el contenido de una pestaña descartada: la marca
    // sigue con ella.
    const auto* reemplazo = cambio.GetReplace();
    if (!carpetas::EsFijada(reemplazo->new_contents)) {
      carpetas::Copiar(reemplazo->old_contents, reemplazo->new_contents);
      if (!carpetas::NombrePropio(reemplazo->new_contents).empty()) {
        // Ya se había pintado con el de la web. Fuera del aviso del modelo.
        base::SingleThreadTaskRunner::GetCurrentDefault()->PostTask(
            FROM_HERE,
            base::BindOnce(
                &content::WebContents::NotifyNavigationStateChanged,
                reemplazo->new_contents->GetWeakPtr(),
                content::INVALIDATE_TYPE_TITLE));
      }
    }
  }
  // También al cambiar de pestaña: en una carpeta plegada solo se ve la
  // activa.
  if (cambio.type() != TabStripModelChange::kSelectionOnly) {
    ProgramarSincronizar();
  } else if (seleccion.active_tab_changed() && !cabeceras_.empty()) {
    vista_->InvalidateLayout();
  }
  if (seleccion.active_tab_changed() && !cabeceras_.empty()) {
    base::SingleThreadTaskRunner::GetCurrentDefault()->PostTask(
        FROM_HERE, base::BindOnce(&CarpetasEnGrupo::EnsenarActiva,
                                  weak_factory_.GetWeakPtr()));
  }
}

void CarpetasEnGrupo::EnsenarActiva() {
  views::Widget* const ventana = vista_->GetWidget();
  if (!modelo_ || !ventana) {
    return;
  }
  ventana->LayoutRootViewIfNecessary();
  // La pestaña de delante cuelga de una carpeta cerrada: la fila que va justo
  // detrás de la suya.
  const views::View* cabecera = nullptr;
  const views::View* pestana = nullptr;
  for (const auto& hijo : nodo_->children()) {
    if (!EstaActiva(*hijo)) {
      continue;
    }
    for (const views::ChildLayout& puesto : reparto_.Run().child_layouts) {
      if (puesto.child_view == hijo->view() && puesto.visible) {
        pestana = hijo->view();
      }
    }
  }
  if (!pestana) {
    return;
  }
  for (const FilaVista& fila : Filas(/*desplegado=*/true, true)) {
    if (!fila.visible) {
      continue;
    }
    if (fila.vista == pestana) {
      break;
    }
    cabecera = fila.fila &&
                       fila.fila->tipo == carpetas::Fila::Tipo::kCarpeta &&
                       fila.fila->plegada
                   ? fila.vista.get()
                   : nullptr;
  }
  if (!cabecera) {
    return;
  }
  gfx::Rect zona;
  for (const views::ChildLayout& puesto : reparto_.Run().child_layouts) {
    if (puesto.child_view == cabecera || puesto.child_view == pestana) {
      zona.Union(puesto.bounds);
    }
  }
  vista_->ScrollRectToVisible(zona);
}

void CarpetasEnGrupo::OnTabGroupChanged(const TabGroupChange& cambio) {
  if (cambio.group == espacio_ &&
      cambio.type == TabGroupChange::kVisualsChanged) {
    ProgramarSincronizar();
  }
}

void CarpetasEnGrupo::TabGroupedStateChanged(
    TabStripModel* modelo,
    std::optional<tab_groups::TabGroupId> anterior,
    std::optional<tab_groups::TabGroupId> nuevo,
    tabs::TabHandle pestana) {
  ProgramarSincronizar();
}

void CarpetasEnGrupo::OnTabPinnedStateChanged(tabs::TabHandle pestana) {
  ProgramarSincronizar();
}

void CarpetasEnGrupo::OnTabStripModelDestroyed(TabStripModel* modelo) {
  modelo_ = nullptr;
  nombre_->Soltar();
}

void CarpetasEnGrupo::AlternarCarpeta(const std::string& id) {
  if (!modelo_) {
    return;
  }
  const bool cerrar = !carpetas::Buscar(id).plegada;
  animada_ = id;
  cerrando_ = cerrar;
  if (cerrar) {
    despliegue_.Reset(1.0);
    despliegue_.Hide();
  } else {
    despliegue_.Reset(0.0);
    despliegue_.Show();
  }
  carpetas::Plegar(modelo_, id, cerrar);
}

void CarpetasEnGrupo::AnimationProgressed(const gfx::Animation* animacion) {
  vista_->InvalidateLayout();
}

void CarpetasEnGrupo::AnimationEnded(const gfx::Animation* animacion) {
  animada_.clear();
  vista_->InvalidateLayout();
}

void CarpetasEnGrupo::AnimationCanceled(const gfx::Animation* animacion) {
  AnimationEnded(animacion);
}

void CarpetasEnGrupo::RenombrarCarpeta(const std::string& id,
                                       const std::u16string& nombre) {
  if (modelo_) {
    carpetas::Renombrar(modelo_, id, nombre);
  }
}

void CarpetasEnGrupo::ColorearCarpeta(const std::string& id, int color) {
  if (modelo_) {
    carpetas::Colorear(modelo_, id, color);
  }
}

void CarpetasEnGrupo::NuevaPestanaEnCarpeta(const std::string& id) {
  if (!modelo_) {
    return;
  }
  carpetas::Plegar(modelo_, id, false);
  chrome::AddTabAt(ventana_, GURL(), -1, /*foreground=*/true, espacio_);
  if (tabs::TabInterface* nueva = modelo_->GetActiveTab()) {
    carpetas::Meter(modelo_, {nueva->GetHandle()}, id);
  }
}

void CarpetasEnGrupo::NuevaCarpetaEnCarpeta(const std::string& id) {
  if (modelo_) {
    carpetas::PedirNombre(carpetas::CrearVacia(modelo_, espacio_, id));
    carpetas::Avisar();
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
  const auto cabecera = cabeceras_.find(id);
  if (!modelo_ || cabecera == cabeceras_.end()) {
    return;
  }
  // Lo que se mueve con ella.
  const carpetas::Arbol& arbol = carpetas::ArbolDe(espacio_);
  const carpetas::Clave clave{.carpeta = id};
  const carpetas::Nodo* const nodo = carpetas::Encontrar(arbol, clave);
  if (!nodo) {
    return;
  }
  std::vector<carpetas::Clave> suyas = {clave};
  for (const carpetas::Plano& plano : carpetas::Aplanar(nodo->hijos)) {
    suyas.push_back(plano.clave);
  }
  const std::vector<carpetas::Fila> filas =
      FilasSin([&](const FilaVista& fila) {
        return std::ranges::contains(suyas, fila.fila->clave);
      });

  // Dónde está ahora: con qué padre y delante de qué.
  carpetas::Destino ahora{.fijada = true,
                          .padre = carpetas::Buscar(id).padre};
  const std::vector<carpetas::Plano> planos = carpetas::Aplanar(arbol);
  bool pasada = false;
  for (const carpetas::Plano& plano : planos) {
    if (plano.clave == clave) {
      pasada = true;
    } else if (pasada && plano.padre == ahora.padre) {
      ahora.antes_de = plano.clave;
      break;
    }
  }

  const int alto = cabecera->second->height();
  const int arriba = y - alto / 2;
  MirarPlegadas(filas, arriba, alto);
  carpetas::Destino destino = carpetas::ElegirDestino(filas, arriba, ahora);
  if (!destino.fijada) {
    // Entre las del día no hay carpetas: la última de las fijadas.
    destino = {.fijada = true};
  }
  if (destino != ahora) {
    carpetas::MoverCarpeta(modelo_, id, destino);
  }
}

void CarpetasEnGrupo::Limpiar() {
  carpetas::Pedir(espacio_, carpetas::Peticion::kLimpiar);
}

void CarpetasEnGrupo::OrdenarConIA() {
  if (modelo_) {
    carpetas::OrdenarODeshacer(modelo_, espacio_);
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
  if (modelo_ && modelo_->group_model() &&
      modelo_->group_model()->ContainsTabGroup(espacio_)) {
    nombre_->Poner(modelo_->group_model()
                       ->GetTabGroup(espacio_)
                       ->visual_data()
                       ->title());
    const gfx::Range rango =
        modelo_->group_model()->GetTabGroup(espacio_)->ListTabs();
    bool hay_del_dia = false;
    for (size_t i = rango.start(); i < rango.end() && !hay_del_dia; ++i) {
      hay_del_dia = !carpetas::EsFijada(modelo_->GetWebContentsAt(i));
    }
    linea_->SetEnabled(hay_del_dia);
    linea_->SchedulePaint();
  }

  const std::vector<carpetas::EnLista> lista = carpetas::Lista(espacio_);
  for (auto it = cabeceras_.begin(); it != cabeceras_.end();) {
    if (std::ranges::contains(lista, it->first, &carpetas::EnLista::id)) {
      ++it;
      continue;
    }
    CabeceraCarpeta* cabecera = it->second.get();
    it = cabeceras_.erase(it);
    if (const auto fondo = fondos_.find(cabecera->id());
        fondo != fondos_.end()) {
      FondoCarpeta* const suyo = fondo->second.get();
      fondos_.erase(fondo);
      vista_->RemoveChildViewT(suyo);
    }
    // La cabecera puede ser quien ha pedido el cambio: se borra después.
    base::SingleThreadTaskRunner::GetCurrentDefault()->DeleteSoon(
        FROM_HERE, vista_->RemoveChildViewT(cabecera));
  }
  for (const carpetas::EnLista& una : lista) {
    raw_ptr<CabeceraCarpeta>& cabecera = cabeceras_[una.id];
    if (!cabecera) {
      cabecera = vista_->AddChildView(std::make_unique<CabeceraCarpeta>(
          una.id, weak_factory_.GetWeakPtr()));
      fondos_[una.id] =
          vista_->AddChildViewAt(std::make_unique<FondoCarpeta>(), 0);
    }
    const carpetas::Carpeta carpeta = carpetas::Buscar(una.id);
    cabecera->Poner(carpeta.nombre, carpeta.plegada,
                    static_cast<int>(carpetas::PestanasDe(una.id).size()),
                    carpeta.color);
    fondos_[una.id]->PonerColor(
        CabeceraCarpeta::ColorDe(una.id, carpeta.color));
    if (carpetas::TomarPeticionDeNombre(una.id)) {
      base::SingleThreadTaskRunner::GetCurrentDefault()->PostTask(
          FROM_HERE, base::BindOnce(&CarpetasEnGrupo::EditarNombre,
                                    weak_factory_.GetWeakPtr(), una.id));
    }
  }
  vista_->InvalidateLayout();
}

void CarpetasEnGrupo::EditarNombre(const std::string& id) {
  const auto it = cabeceras_.find(id);
  if (it == cabeceras_.end()) {
    return;
  }
  // Recién creada aún no tiene sitio: sin él no se puede escribir en ella.
  if (views::Widget* const ventana = vista_->GetWidget()) {
    ventana->LayoutRootViewIfNecessary();
  }
  it->second->ScrollViewToVisible();
  it->second->EditarNombre();
}

}  // namespace rumba
