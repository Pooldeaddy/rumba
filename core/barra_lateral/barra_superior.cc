#include "rumba/barra_lateral/barra_superior.h"

#include <algorithm>
#include <limits>
#include <string>
#include <utility>
#include <vector>

#include "base/strings/string_number_conversions.h"
#include "base/values.h"
#include "components/prefs/pref_service.h"
#include "rumba/aspecto/aspecto.h"
#include "rumba/barra_lateral/indicador_carga.h"
#include "rumba/preferencias/preferencias.h"
#include "cc/paint/paint_flags.h"
#include "ui/base/class_property.h"
#include "ui/base/metadata/metadata_header_macros.h"
#include "ui/base/metadata/metadata_impl_macros.h"
#include "ui/base/models/image_model.h"
#include "ui/base/mojom/menu_source_type.mojom.h"
#include "ui/compositor/layer.h"
#include "ui/compositor/layer_animation_element.h"
#include "ui/compositor/layer_animation_sequence.h"
#include "ui/compositor/layer_animator.h"
#include "ui/compositor/scoped_layer_animation_settings.h"
#include "ui/gfx/animation/animation.h"
#include "ui/gfx/animation/tween.h"
#include "ui/gfx/geometry/transform.h"
#include "ui/events/base_event_utils.h"
#include "ui/events/event.h"
#include "ui/gfx/geometry/rect.h"
#include "ui/gfx/geometry/size.h"
#include "ui/views/accessibility/view_accessibility.h"
#include "ui/views/animation/ink_drop.h"
#include "ui/views/animation/ink_drop_host.h"
#include "ui/color/color_id.h"
#include "ui/color/color_provider.h"
#include "ui/gfx/canvas.h"
#include "ui/gfx/color_utils.h"
#include "ui/gfx/shadow_value.h"
#include "ui/gfx/geometry/skia_conversions.h"
#include "ui/gfx/skia_paint_util.h"
#include "third_party/skia/include/core/SkPath.h"
#include "third_party/skia/include/core/SkPathBuilder.h"
#include "ui/views/background.h"
#include "ui/views/view_class_properties.h"
#include "ui/views/controls/button/button.h"
#include "ui/views/controls/button/button_controller.h"
#include "ui/views/controls/button/image_button.h"
#include "ui/views/controls/button/label_button.h"
#include "ui/views/controls/menu/menu_runner.h"
#include "ui/views/controls/menu/menu_types.h"
#include "ui/views/layout/layout_manager_base.h"
#include "ui/views/view.h"
#include "ui/views/view_targeter.h"
#include "ui/views/view_targeter_delegate.h"
#include "ui/views/view_utils.h"
#include "ui/views/widget/widget.h"

namespace rumba {

DEFINE_UI_CLASS_PROPERTY_KEY(int, kAnchoZonaBotones, 0)
DEFINE_UI_CLASS_PROPERTY_KEY(int, kInicioWeb, 0)
DEFINE_UI_CLASS_PROPERTY_KEY(int, kFinWeb, 0)
DEFINE_UI_CLASS_PROPERTY_KEY(int, kBajadaBotones, 0)
DEFINE_UI_CLASS_PROPERTY_KEY(int, kHuecoVentana, 0)
DEFINE_UI_CLASS_PROPERTY_KEY(int, kAnchoSegundaFila, 0)
DEFINE_UI_CLASS_PROPERTY_KEY(bool, kCabeDireccionEnLateral, false)
DEFINE_UI_CLASS_PROPERTY_KEY(bool, kDireccionEnLateral, false)

gfx::Rect SitioDireccionEnLateral(int ancho, int margen) {
  return gfx::Rect(margen, kAireSobreDireccion, std::max(0, ancho - 2 * margen),
                   kAltoControlesBarraSuperior);
}

namespace {

// Opacidad de las capas propias de `vista` y de lo que lleva dentro.
void Opacidad(views::View* vista, float opacidad) {
  if (vista->layer()) {
    vista->layer()->SetOpacity(opacidad);
    return;
  }
  for (views::View* hijo : vista->children()) {
    Opacidad(hijo, opacidad);
  }
}

// Al arrastrar: cuánto crece el botón cogido y lo que tardan los demás en
// hacerle sitio.
constexpr float kEscalaLevantado = 1.18f;
constexpr base::TimeDelta kDeslizar = base::Milliseconds(220);

// Fondo redondo con sombra suave bajo un botón, como si tuviera el ratón
// encima; con el ratón, algo más marcado. Va en el propio botón, así que se
// mueve con él al arrastrarlo.
class FondoConSombra : public views::Background {
 public:
  void Paint(gfx::Canvas* lienzo, views::View* vista) const override {
    const ui::ColorProvider* colores = vista->GetColorProvider();
    if (!colores) {
      return;
    }
    const auto* boton = views::AsViewClass<views::Button>(vista);
    const bool encima =
        boton && (boton->GetState() == views::Button::STATE_HOVERED ||
                  boton->GetState() == views::Button::STATE_PRESSED);
    const SkColor icono = colores->GetColor(ui::kColorIcon);
    const bool oscuro = color_utils::IsDark(icono);
    gfx::RectF sitio(vista->GetLocalBounds());
    sitio.Inset(2.0f);
    const float radio = std::min(sitio.width(), sitio.height()) / 2.0f;
    cc::PaintFlags pincel;
    pincel.setAntiAlias(true);
    // Fondo claro sobre ventanas claras (iconos oscuros) y al revés.
    pincel.setColor(oscuro ? SkColorSetA(SK_ColorWHITE, encima ? 0xE6 : 0x99)
                           : SkColorSetA(SK_ColorWHITE, encima ? 0x2E : 0x17));
    pincel.setLooper(gfx::CreateShadowDrawLooper(
        {gfx::ShadowValue(gfx::Vector2d(0, encima ? 1 : 1), encima ? 4 : 2,
                          SkColorSetA(SK_ColorBLACK, encima ? 0x40 : 0x24))}));
    lienzo->DrawRoundRect(sitio, radio, pincel);
  }
};

// Deja `vista` y los botones que lleve dentro como si el ratón no los
// hubiera tocado: sin pulsar, sin resaltar y sin la mancha de la pulsación.
// Hace falta al arrastrar, porque la suelta no les llega y se quedaban
// marcados.
void Apagar(views::View* vista) {
  if (auto* boton = views::AsViewClass<views::Button>(vista)) {
    boton->SetState(views::Button::STATE_NORMAL);
    views::InkDropHost* host = views::InkDrop::Get(boton);
    if (host && host->HasInkDrop()) {
      if (views::InkDrop* mancha = host->GetInkDrop()) {
        mancha->SetHovered(false);
        mancha->SnapToHidden();
      }
    }
    boton->SchedulePaint();
  }
  for (views::View* hijo : vista->children()) {
    Apagar(hijo);
  }
}

// Una capa propia, para moverlo sin repintar la barra.
ui::Layer* Capa(views::View* vista) {
  if (!vista->layer()) {
    vista->SetPaintToLayer();
    vista->layer()->SetFillsBoundsOpaquely(false);
  }
  return vista->layer();
}

// Desplazado `dx` y a escala `escala`, sobre su centro.
gfx::Transform Transformacion(const views::View* vista, float dx, float escala) {
  gfx::Transform t;
  t.Translate(dx + vista->width() / 2.0f, vista->height() / 2.0f);
  t.Scale(escala, escala);
  t.Translate(-vista->width() / 2.0f, -vista->height() / 2.0f);
  return t;
}

// Deja pasar el ratón a la web a la derecha de la segunda fila.
class ConFormaDeL : public views::ViewTargeterDelegate {
 public:
  bool DoesIntersectRect(const views::View* vista,
                         const gfx::Rect& rect) const override {
    if (vista->GetProperty(kBajadaBotones) > 0 &&
        rect.y() >= kAltoBarraSuperior &&
        vista->GetMirroredRect(rect).x() >=
            vista->GetProperty(kAnchoSegundaFila)) {
      return false;
    }
    return ViewTargeterDelegate::DoesIntersectRect(vista, rect);
  }
};

constexpr int kMargen = 6;       // a los lados de la zona de botones
constexpr int kEntreBotones = 2;
// Lo que siempre se guarda para la barra de direcciones, y hasta dónde encoge
// para seguir centrada; más estrecha que eso, se aparta del centro.
constexpr int kAnchoMinimoDirecciones = 160;
constexpr int kAnchoCentradaDirecciones = 320;

}  // namespace

void DarForma(views::View* vista, int bajada, int ancho_fila) {
  if (bajada > 0 && !vista->targeter()) {
    vista->SetEventTargeter(
        std::make_unique<views::ViewTargeter>(std::make_unique<ConFormaDeL>()));
  }
  vista->SetProperty(kBajadaBotones, bajada);
  vista->SetProperty(kAnchoSegundaFila, ancho_fila);
  SkPath forma;
  if (bajada > 0) {
    const gfx::Rect fila = vista->GetMirroredRect(gfx::Rect(
        0, kAltoBarraSuperior, std::min(ancho_fila, vista->width()), bajada));
    SkPathBuilder trazo;
    trazo.addRect(SkRect::MakeWH(vista->width(), kAltoBarraSuperior));
    trazo.addRect(gfx::RectToSkRect(fila));
    forma = trazo.detach();
  }
  if (vista->clip_path() != forma) {
    vista->SetClipPath(forma);
    vista->SchedulePaint();
  }
}

// Las zonas de la barra, pintadas mientras se arrastra un botón: dónde se
// puede dejar. La de debajo del ratón, más marcada.
class BarraSuperior::Guia : public views::View {
  METADATA_HEADER(Guia, views::View)

 public:
  explicit Guia(const BarraSuperior* barra) : barra_(barra) {
    SetCanProcessEventsWithinSubtree(false);
    SetVisible(false);
  }

  void OnPaint(gfx::Canvas* lienzo) override {
    const ui::ColorProvider* colores = GetColorProvider();
    if (!colores) {
      return;
    }
    const SkColor tinta = colores->GetColor(ui::kColorIcon);
    for (int z = 0; z < kZonas; ++z) {
      const auto [inicio, fin] = barra_->limites_[z];
      if (fin - inicio < 16) {
        continue;
      }
      const bool destino = barra_->zona_destino_ == z;
      gfx::RectF caja(GetMirroredRect(
          gfx::Rect(inicio + 1,
                    3 + (z == kLateral
                             ? barra_->barra_->GetProperty(kBajadaBotones)
                             : 0),
                    fin - inicio - 2,
                    std::min(height(), kAltoBarraSuperior) - 6)));
      cc::PaintFlags pincel;
      pincel.setAntiAlias(true);
      pincel.setColor(SkColorSetA(tinta, destino ? 0x24 : 0x0C));
      lienzo->DrawRoundRect(caja, 8.0f, pincel);
      pincel.setStyle(cc::PaintFlags::kStroke_Style);
      pincel.setStrokeWidth(1.0f);
      pincel.setColor(SkColorSetA(tinta, destino ? 0x70 : 0x30));
      caja.Inset(0.5f);
      lienzo->DrawRoundRect(caja, 8.0f, pincel);
    }
  }

 private:
  raw_ptr<const BarraSuperior> barra_;
};

BEGIN_METADATA(BarraSuperior, Guia)
END_METADATA

BarraSuperior::BarraSuperior(views::View* barra,
                             views::View* direcciones,
                             views::View* menu,
                             views::View* desborde,
                             views::View* carga,
                             std::vector<views::View*> encima_de_la_web,
                             std::vector<views::View*> fuera,
                             const views::LayoutManagerBase* gestor,
                             PrefService* preferencias)
    : barra_(barra),
      direcciones_(direcciones),
      menu_(menu),
      desborde_(desborde),
      carga_(carga),
      gestor_(gestor),
      preferencias_(preferencias) {
  if (preferencias_) {
    aviso_aspecto_.Init(preferencias_);
    const base::RepeatingClosure recolocar = base::BindRepeating(
        [](views::View* barra) {
          barra->InvalidateLayout();
          barra->SchedulePaint();
        },
        base::Unretained(barra));
    aviso_aspecto_.Add(kPrefDireccionEnLaWeb, recolocar);
    aviso_aspecto_.Add(kPrefSombraIconos, recolocar);
  }
  for (views::View* vista : encima_de_la_web) {
    if (vista) {
      encima_de_la_web_.push_back(vista);
    }
  }
  for (views::View* vista : fuera) {
    if (vista) {
      fuera_.push_back(vista);
    }
  }
  // Debajo de todos los botones, y fuera del reparto de Chromium.
  guia_ = barra_->AddChildViewAt(std::make_unique<Guia>(this), 0);
  guia_->SetProperty(views::kViewIgnoredByLayoutKey, true);
  fuera_.push_back(guia_);
}

BarraSuperior::~BarraSuperior() {
  // La guía apunta aquí: se va antes.
  if (guia_) {
    std::erase_if(fuera_, [this](const raw_ptr<views::View>& v) {
      return v.get() == guia_.get();
    });
    barra_->RemoveChildViewT(guia_.ExtractAsDangling());
  }
}

void BarraSuperior::SetActiva(bool activa) {
  if (activa_ == activa) {
    return;
  }
  activa_ = activa;
  if (!activa_) {
    TerminarArrastre(/*guardar=*/false);
    if (desborde_) {
      desborde_->SetVisible(false);
    }
  }
}

std::string BarraSuperior::Clave(const views::View* vista) {
  std::string clase(vista->GetClassName());
  // Los botones de los escudos, los grupos y buscar pestañas eran un
  // ToolbarButton cualquiera: se guardan con ese nombre para no perder el orden guardado antes.
  if (clase == "BotonEscudos" || clase == "BotonOcultable") {
    clase = "ToolbarButton";
  }
  return clase + ":" + base::NumberToString(vista->GetID());
}

std::vector<views::View*> BarraSuperior::Unidades() const {
  std::vector<views::View*> unidades;
  for (views::View* hijo : barra_->children()) {
    if (hijo == direcciones_ || hijo == menu_ || hijo == desborde_ ||
        hijo == carga_ || std::ranges::contains(fuera_, hijo)) {
      continue;
    }
    // Los ocultos a propósito (los que el usuario no tiene configurados) no
    // cuentan; los que el reparto de Chromium ocultó por falta de sitio, sí.
    const bool mostrable =
        gestor_ ? gestor_->CanBeVisible(hijo) : hijo->GetVisible();
    if (!mostrable || hijo->GetPreferredSize().width() <= 0) {
      continue;
    }
    unidades.push_back(hijo);
  }

  // En el orden guardado; los que no están en él, al final, en el orden de
  // Chromium.
  if (preferencias_) {
    const base::ListValue& orden =
        preferencias_->GetList(kOrdenBotonesBarraSuperior);
    auto posicion = [&orden](const views::View* vista) {
      const std::string clave = Clave(vista);
      for (size_t i = 0; i < orden.size(); ++i) {
        if (orden[i].is_string() && orden[i].GetString() == clave) {
          return i;
        }
      }
      return std::numeric_limits<size_t>::max();
    };
    std::ranges::stable_sort(unidades, {}, posicion);
  }
  return unidades;
}

views::View* BarraSuperior::UnidadDe(views::View* vista) const {
  while (vista && vista->parent() != barra_) {
    vista = vista->parent();
  }
  if (!vista || vista == direcciones_ || vista == menu_ ||
      vista == desborde_ || vista == carga_ ||
      std::ranges::contains(fuera_, vista)) {
    return nullptr;
  }
  return vista;
}

BarraSuperior::Zonas BarraSuperior::Repartir() const {
  const std::vector<views::View*> unidades = Unidades();
  Zonas zonas;
  const auto puesta = [&zonas](views::View* vista) {
    return std::ranges::any_of(zonas, [vista](const auto& zona) {
      return std::ranges::contains(zona, vista);
    });
  };
  if (orden_provisional_) {
    // Durante un arrastre, el orden provisional (solo con los que siguen).
    for (int z = 0; z < kZonas; ++z) {
      for (views::View* vista : (*orden_provisional_)[z]) {
        if (std::ranges::contains(unidades, vista)) {
          zonas[z].push_back(vista);
        }
      }
    }
    for (views::View* vista : unidades) {
      if (!puesta(vista)) {
        zonas[kLateral].push_back(vista);
      }
    }
    return zonas;
  }

  // Los de una zona, en el orden de su lista guardada.
  const auto desde_lista = [&](const char* nombre, Zona z) {
    for (const base::Value& clave : preferencias_->GetList(nombre)) {
      for (views::View* vista : unidades) {
        if (clave.is_string() && clave.GetString() == Clave(vista) &&
            !puesta(vista)) {
          zonas[z].push_back(vista);
        }
      }
    }
  };
  if (!preferencias_ ||
      !preferencias_->HasPrefPath(kOrdenBotonesEncimaDeLaWeb)) {
    for (views::View* vista : encima_de_la_web_) {
      if (std::ranges::contains(unidades, vista)) {
        zonas[kWeb].push_back(vista);
      }
    }
  } else {
    desde_lista(kOrdenBotonesEncimaDeLaWeb, kWeb);
  }
  if (preferencias_) {
    desde_lista(kOrdenBotonesAntesDireccion, kAntesDireccion);
    desde_lista(kOrdenBotonesTrasDireccion, kTrasDireccion);
    desde_lista(kOrdenBotonesDerecha, kDerecha);
  }
  // Los que van con la web y el usuario no ha puesto en ningún sitio (acaba de
  // añadirlos al personalizar la barra): ahí caben; en el lateral, no.
  if (preferencias_) {
    const base::ListValue& lateral =
        preferencias_->GetList(kOrdenBotonesBarraSuperior);
    for (views::View* vista : encima_de_la_web_) {
      if (std::ranges::contains(unidades, vista) && !puesta(vista) &&
          !lateral.contains(Clave(vista))) {
        zonas[kWeb].push_back(vista);
      }
    }
  }
  for (views::View* vista : unidades) {
    if (!puesta(vista)) {
      zonas[kLateral].push_back(vista);
    }
  }
  return zonas;
}

BarraSuperior::Zona BarraSuperior::ZonaEn(int x) const {
  for (int z = kZonas - 1; z > 0; --z) {
    if (x >= limites_[z].first) {
      return static_cast<Zona>(z);
    }
  }
  return kLateral;
}

void BarraSuperior::Colocar() {
  const int ancho = barra_->width();
  const int alto = std::min(barra_->height(), kAltoBarraSuperior);
  // En Mac, los de encima del lateral bajan a una segunda fila, que empieza al
  // borde de la ventana. A medias, van de un sitio al otro.
  const int bajada = barra_->GetProperty(kBajadaBotones);
  const int hueco = barra_->GetProperty(kHuecoVentana);
  const double bajados = static_cast<double>(bajada) / kAltoBarraSuperior;
  const int zona = std::clamp(barra_->GetProperty(kAnchoZonaBotones), 0, ancho);

  auto tamano = [alto](views::View* vista) {
    gfx::Size tam = vista->GetPreferredSize();
    tam.set_height(std::min(tam.height(), alto));
    return tam;
  };
  auto poner = [this, alto](views::View* vista, int x, const gfx::Size& tam,
                            int y = 0) {
    // Los que el reparto de Chromium ocultó por falta de sitio vuelven a
    // verse; como aquí no se hace ese reparto, no se repite.
    if (!vista->GetVisible()) {
      vista->SetVisible(true);
    }
    Opacidad(vista, 1.0f);
    Sombrear(vista);
    Poner(vista, barra_->GetMirroredRect(gfx::Rect(
                     x, y + (alto - tam.height()) / 2, tam.width(),
                     tam.height())));
  };

  // Si la barra de direcciones está en el lateral, aquí no ocupa nada: los
  // botones que van pegados a ella se quedan juntos en el centro.
  const bool con_direccion =
      direcciones_ && direcciones_->parent() == barra_;
  const int minimo_direcciones = con_direccion ? kAnchoMinimoDirecciones : 0;

  Zonas zonas = Repartir();
  desbordados_.clear();
  std::vector<views::View*> puestos;
  // Coloca en fila desde `x` los que caben antes de `fin`, y apunta el resto.
  // Devuelve dónde acaba la fila.
  auto fila = [&](const std::vector<raw_ptr<views::View>>& vistas, int x,
                  int fin, int y = 0) {
    bool caben = true;
    for (views::View* vista : vistas) {
      const gfx::Size tam = tamano(vista);
      caben = caben && x + tam.width() <= fin;
      if (!caben) {
        desbordados_.push_back(vista);
        continue;
      }
      poner(vista, x, tam, y);
      puestos.push_back(vista);
      x += tam.width() + kEntreBotones;
    }
    return x;
  };
  // Lo que ocupa una fila, sin el hueco tras el último.
  const auto ancho_de = [&](const std::vector<raw_ptr<views::View>>& vistas) {
    int total = 0;
    for (views::View* vista : vistas) {
      total += tamano(vista).width() + kEntreBotones;
    }
    return std::max(0, total - kEntreBotones);
  };
  const auto con_hueco = [&](const std::vector<raw_ptr<views::View>>& vistas) {
    return vistas.empty() ? 0 : ancho_de(vistas) + kEntreBotones;
  };

  // El menú principal, a la izquierda del todo.
  int x = kMargen + gfx::Tween::IntValueBetween(bajados, hueco, 0);
  if (menu_) {
    const gfx::Size tam = tamano(menu_);
    poner(menu_, x, tam, bajada);
    x += tam.width() + kEntreBotones;
  }
  const int inicio_lateral = x;
  // Dónde sigue la primera fila detrás de los del lateral, que acaban en
  // `fin_fila`: si han bajado, tras los botones de la ventana.
  const auto sigue = [&](int fin_fila) {
    return gfx::Tween::IntValueBetween(bajados, fin_fila, hueco + kMargen);
  };

  // Los de la derecha (junto a la dirección y al borde): si con ellos no queda
  // sitio para la barra de direcciones, los últimos van a «»».
  const int tope = std::max(x, ancho - kMargen - minimo_direcciones -
                                   kMargen);
  const int fin_lateral = std::clamp(zona - kMargen, x, tope);
  const int inicio_web = barra_->GetProperty(kInicioWeb);
  const int x_web =
      std::max(inicio_web, sigue(std::min(x + con_hueco(zonas[kLateral]),
                                          fin_lateral)));
  const int fin_izquierda_previsto =
      std::min(x_web + con_hueco(zonas[kWeb]), tope);
  std::vector<views::View*> sobran;
  auto lado_derecho = [&]() {
    return ancho_de(zonas[kAntesDireccion]) + ancho_de(zonas[kTrasDireccion]) +
           con_hueco(zonas[kDerecha]) + 2 * kMargen;
  };
  while (ancho - kMargen - fin_izquierda_previsto - kMargen - lado_derecho() <
         minimo_direcciones) {
    std::vector<raw_ptr<views::View>>* de = nullptr;
    for (Zona z : {kDerecha, kTrasDireccion, kAntesDireccion}) {
      if (!zonas[z].empty()) {
        de = &zonas[z];
        break;
      }
    }
    if (!de) {
      break;
    }
    sobran.insert(sobran.begin(), de->back().get());
    de->pop_back();
  }

  // Sobre el lateral. Si no caben todos, aquí o al empezar la web, se guarda
  // sitio para «»».
  const bool con_desborde =
      !sobran.empty() ||
      x + con_hueco(zonas[kLateral]) > fin_lateral + kEntreBotones ||
      x_web + con_hueco(zonas[kWeb]) > tope + kEntreBotones;
  const int sitio_desborde =
      con_desborde && desborde_ ? tamano(desborde_).width() + kEntreBotones : 0;
  x = fila(zonas[kLateral], x, fin_lateral - sitio_desborde, bajada);
  const int x_desborde = x;
  x += sitio_desborde;

  // Al empezar la web; con el lateral plegado u oculto, a continuación de los
  // otros.
  x = std::max(sigue(x), inicio_web);
  if (!arrastrando_) {
    frontera_ = x;
  }
  x = fila(zonas[kWeb], x, tope);
  desbordados_.insert(desbordados_.end(), sobran.begin(), sobran.end());

  // Al borde derecho, de derecha a izquierda.
  const int fin = ancho - kMargen;
  const int inicio_derecha = fin - ancho_de(zonas[kDerecha]);
  fila(zonas[kDerecha], inicio_derecha, fin + kEntreBotones);

  // Los que no caben: en el menú «»». Se quedan visibles pero sin tamaño,
  // debajo de «»», para que lo que abran (menús, burbujas) salga ahí.
  if (!desbordados_.empty() && desborde_) {
    poner(desborde_, x_desborde, tamano(desborde_), bajada);
    const gfx::Rect ancla = desborde_->bounds();
    for (views::View* vista : desbordados_) {
      if (!vista->GetVisible()) {
        vista->SetVisible(true);
      }
      vista->SetBoundsRect(gfx::Rect(ancla.x(), ancla.bottom(), 0, 0));
      // Los que pintan en su propia capa (el perfil) no se recortan al quedarse
      // sin tamaño.
      Opacidad(vista, 0.0f);
    }
  } else if (desborde_ && desborde_->GetVisible()) {
    desborde_->SetVisible(false);
  }

  // La barra de direcciones, centrada respecto a la web mientras haya sitio,
  // con sus vecinos pegados a cada lado.
  int x_direccion = x + kMargen;
  int fin_direccion = x_direccion;
  if (direcciones_) {
    const int antes = con_hueco(zonas[kAntesDireccion]);
    const int tras = con_hueco(zonas[kTrasDireccion]);
    const int izquierda = x + kMargen + antes;
    const int derecha = std::max(
        izquierda, (zonas[kDerecha].empty() ? fin : inicio_derecha - kMargen) -
                       tras);
    const int fin_web = barra_->GetProperty(kFinWeb);
    // O respecto a toda la ventana, como al principio, si se prefiere.
    const bool en_la_web =
        !preferencias_ || preferencias_->GetBoolean(kPrefDireccionEnLaWeb);
    const int centro = en_la_web && fin_web > inicio_web
                           ? (inicio_web + fin_web) / 2
                           : barra_->width() / 2;
    const int disponible =
        std::min(derecha - izquierda, kAnchoMaximoDirecciones);
    const int centrada =
        2 * std::max(0, std::min(centro - izquierda, derecha - centro));
    const int ancho_direcciones =
        con_direccion
            ? std::min(disponible,
                       std::max(centrada, kAnchoCentradaDirecciones))
            : 0;
    const gfx::Size tam(ancho_direcciones,
                        std::min(direcciones_->GetPreferredSize().height(),
                                 kAltoControlesBarraSuperior));
    x_direccion = std::clamp(centro - ancho_direcciones / 2, izquierda,
                             derecha - ancho_direcciones);
    fin_direccion = x_direccion + ancho_direcciones;
    if (con_direccion) {
      poner(direcciones_, x_direccion, tam);
      if (carga_) {
        carga_->SetBoundsRect(IndicadorCarga::Sitio(direcciones_->bounds()));
      }
    }
    // Pegados a ella por fuera.
    fila(zonas[kAntesDireccion], x_direccion - antes, x_direccion);
    fila(zonas[kTrasDireccion], fin_direccion + kEntreBotones,
         fin_direccion + tras + kEntreBotones);
  }

  // Las zonas, para el arrastre: cada una llega hasta la mitad del hueco que
  // la separa de la siguiente.
  if (!arrastrando_) {
    const int medio_izquierda = (frontera_ + x_direccion) / 2;
    const int medio_direccion = (x_direccion + fin_direccion) / 2;
    const int medio_derecha =
        (fin_direccion + (zonas[kDerecha].empty() ? fin : inicio_derecha)) / 2;
    limites_[kLateral] = {inicio_lateral, frontera_};
    limites_[kWeb] = {frontera_, medio_izquierda};
    limites_[kAntesDireccion] = {medio_izquierda, medio_direccion};
    limites_[kTrasDireccion] = {medio_direccion, medio_derecha};
    limites_[kDerecha] = {medio_derecha, fin};
  }

  // El que se arrastra sigue al ratón, sin deslizarse.
  if (arrastrando_ && pulsado_ && std::ranges::contains(puestos, pulsado_)) {
    const gfx::Size tam = tamano(pulsado_);
    pulsado_->SetBoundsRect(barra_->GetMirroredRect(gfx::Rect(
        std::clamp(x_raton_ - desplazamiento_, kMargen,
                   std::max(kMargen, fin - tam.width())),
        (zona_destino_ == kLateral ? bajada : 0) + (alto - tam.height()) / 2,
        tam.width(), tam.height())));
  }
  soltado_ = nullptr;

  if (guia_) {
    guia_->SetBoundsRect(barra_->GetLocalBounds());
    guia_->SetVisible(arrastrando_);
    guia_->SchedulePaint();
  }

  // El resto (separadores...), sin tamaño. Los botones que el usuario ha
  // ocultado, debajo del menú: la búsqueda de pestañas cuelga del suyo y se
  // puede abrir con el teclado.
  const gfx::Point ancla_ocultos =
      menu_ ? menu_->bounds().bottom_left() : gfx::Point();
  for (views::View* hijo : barra_->children()) {
    if (hijo != direcciones_ && hijo != menu_ && hijo != desborde_ &&
        hijo != carga_ && hijo != guia_ &&
        !std::ranges::contains(puestos, hijo) &&
        !std::ranges::contains(desbordados_, hijo)) {
      hijo->SetBoundsRect(gfx::Rect(
          hijo->GetVisible() ? gfx::Point() : ancla_ocultos, gfx::Size()));
    }
  }
}

void BarraSuperior::MostrarDesborde() {
  if (desbordados_.empty() || !desborde_ || !barra_->GetWidget()) {
    return;
  }
  objetivos_.clear();
  modelo_menu_ = std::make_unique<ui::SimpleMenuModel>(this);

  auto anadir = [this](views::Button* boton, bool se_ve) {
    if (!boton || !se_ve || !boton->GetEnabled()) {
      return;
    }
    std::u16string nombre = boton->GetViewAccessibility().GetCachedName();
    if (nombre.empty()) {
      nombre = boton->GetTooltipText();
    }
    if (nombre.empty()) {
      return;
    }
    ui::ImageModel icono;
    if (auto* con_texto = views::AsViewClass<views::LabelButton>(boton)) {
      icono = ui::ImageModel::FromImageSkia(
          con_texto->GetImage(views::Button::STATE_NORMAL));
    } else if (auto* imagen = views::AsViewClass<views::ImageButton>(boton)) {
      icono = ui::ImageModel::FromImageSkia(
          imagen->GetImage(views::Button::STATE_NORMAL));
    }
    modelo_menu_->AddItemWithIcon(static_cast<int>(objetivos_.size()), nombre,
                                  icono);
    objetivos_.push_back(boton);
  };

  for (views::View* vista : desbordados_) {
    if (auto* boton = views::AsViewClass<views::Button>(vista)) {
      anadir(boton, boton->GetVisible());
      continue;
    }
    // Un grupo de botones (extensiones, acciones fijadas): cada uno. Sin sitio,
    // el grupo los tiene ocultos: vale con que el usuario los haya puesto.
    for (views::View* hijo : vista->children()) {
      anadir(views::AsViewClass<views::Button>(hijo),
             puesto_en_grupo_ ? puesto_en_grupo_.Run(vista, hijo)
                              : hijo->GetVisible());
    }
  }
  if (objetivos_.empty()) {
    return;
  }

  menu_runner_ = std::make_unique<views::MenuRunner>(
      modelo_menu_.get(), views::MenuRunner::HAS_MNEMONICS);
  menu_runner_->RunMenuAt(barra_->GetWidget(), nullptr,
                          desborde_->GetBoundsInScreen(),
                          views::MenuAnchorPosition::kTopLeft,
                          ui::mojom::MenuSourceType::kMouse);
}

void BarraSuperior::ExecuteCommand(int id, int event_flags) {
  if (id < 0 || static_cast<size_t>(id) >= objetivos_.size()) {
    return;
  }
  views::Button* boton = objetivos_[id];
  if (!boton || !barra_->Contains(boton)) {
    return;
  }
  // Como un clic en el botón.
  const gfx::Point centro = boton->GetLocalBounds().CenterPoint();
  ui::MouseEvent clic(ui::EventType::kMouseReleased, centro, centro,
                      ui::EventTimeForNow(), ui::EF_LEFT_MOUSE_BUTTON,
                      ui::EF_LEFT_MOUSE_BUTTON);
  views::Button::DefaultButtonControllerDelegate(boton).NotifyClick(clic);
}

void BarraSuperior::OnMouseEvent(ui::MouseEvent* evento) {
  if (!activa_) {
    return;
  }
  auto* destino = static_cast<views::View*>(evento->target());
  if (!destino) {
    return;
  }
  gfx::Point punto = evento->location();
  views::View::ConvertPointToTarget(destino, barra_, &punto);

  switch (evento->type()) {
    case ui::EventType::kMousePressed:
      pulsado_ = nullptr;
      movido_ = false;
      if (evento->IsOnlyLeftMouseButton()) {
        views::View* unidad = UnidadDe(destino);
        if (unidad && !std::ranges::contains(desbordados_, unidad)) {
          pulsado_ = unidad;
          punto_pulsado_ = punto;
        }
      }
      return;

    case ui::EventType::kMouseDragged: {
      if (!pulsado_) {
        return;
      }
      // En cuanto se mueve, ya no es «mantener pulsado»: ni menú del botón ni
      // nada que le llegue del arrastre.
      if (!movido_ && (punto - punto_pulsado_).Length() >= 2) {
        movido_ = true;
        if (al_empezar_) {
          al_empezar_.Run(pulsado_);
        }
      }
      if (movido_) {
        evento->StopPropagation();
      }
      if (!arrastrando_) {
        if (!views::View::ExceededDragThreshold(punto - punto_pulsado_)) {
          return;
        }
        arrastrando_ = true;
        desplazamiento_ = punto_pulsado_.x() - pulsado_->x();
        Levantar(pulsado_, true);
        // El botón no debe quedarse pulsado ni hacer clic al soltar.
        Apagar(pulsado_);
      }
      x_raton_ = punto.x();
      // Nuevo orden: en la zona del ratón, delante del primero cuyo centro
      // quede a su derecha.
      Zonas orden;
      const Zona bajo_raton = ZonaEn(x_raton_);
      zona_destino_ = bajo_raton;
      const Zonas actual = Repartir();
      auto copiar = [this](const std::vector<raw_ptr<views::View>>& de,
                           std::vector<raw_ptr<views::View>>& a, bool poner) {
        for (views::View* vista : de) {
          if (vista == pulsado_) {
            continue;
          }
          if (poner && !std::ranges::contains(desbordados_, vista) &&
              x_raton_ < vista->GetMirroredBounds().CenterPoint().x()) {
            a.push_back(pulsado_);
            poner = false;
          }
          a.push_back(vista);
        }
        if (poner) {
          a.push_back(pulsado_);
        }
      };
      for (int z = 0; z < kZonas; ++z) {
        copiar(actual[z], orden[z], z == bajo_raton);
      }
      orden_provisional_ = std::move(orden);
      barra_->InvalidateLayout();
      evento->StopPropagation();
      return;
    }

    case ui::EventType::kMouseReleased:
      if (arrastrando_) {
        // El botón no recibe la suelta (no debe actuar): que no se quede
        // dibujado como pulsado ni resaltado.
        Apagar(pulsado_);
        TerminarArrastre(/*guardar=*/true);
        evento->StopPropagation();
      }
      pulsado_ = nullptr;
      return;

    case ui::EventType::kMouseCaptureChanged:
      if (arrastrando_) {
        TerminarArrastre(/*guardar=*/false);
      }
      return;

    default:
      return;
  }
}

void BarraSuperior::TerminarArrastre(bool guardar) {
  if (guardar && orden_provisional_) {
    GuardarOrden(*orden_provisional_);
  }
  // Vuelve a su sitio deslizándose, con un pequeño rebote.
  soltado_ = pulsado_;
  arrastrando_ = false;
  zona_destino_.reset();
  orden_provisional_.reset();
  pulsado_ = nullptr;
  barra_->InvalidateLayout();
}

void BarraSuperior::Poner(views::View* vista, const gfx::Rect& rect) {
  const gfx::Rect antes = vista->bounds();
  vista->SetBoundsRect(rect);
  const bool es_soltado = vista == soltado_;
  const bool deslizar = (arrastrando_ && vista != pulsado_) || es_soltado;
  if (!deslizar || antes.IsEmpty() ||
      !gfx::Animation::ShouldRenderRichAnimation() ||
      (antes.x() == rect.x() && !es_soltado)) {
    return;
  }
  ui::Layer* const capa = Capa(vista);
  // Desde donde se ve ahora, que puede ser a medio camino de otro
  // deslizamiento.
  const float dx = antes.x() - rect.x() +
                   (es_soltado ? 0.0f : capa->transform().To2dTranslation().x());
  capa->GetAnimator()->StopAnimating();
  capa->SetTransform(
      Transformacion(vista, dx, es_soltado ? kEscalaLevantado : 1.0f));
  if (es_soltado) {
    if (capa->parent()) {
      capa->parent()->StackAtTop(capa);
    }
    auto ida = ui::LayerAnimationElement::CreateTransformElement(
        Transformacion(vista, 0, 0.92f), base::Milliseconds(170));
    ida->set_tween_type(gfx::Tween::FAST_OUT_SLOW_IN);
    auto vuelta = ui::LayerAnimationElement::CreateTransformElement(
        gfx::Transform(), base::Milliseconds(140));
    vuelta->set_tween_type(gfx::Tween::EASE_OUT);
    auto secuencia = std::make_unique<ui::LayerAnimationSequence>();
    secuencia->AddElement(std::move(ida));
    secuencia->AddElement(std::move(vuelta));
    capa->GetAnimator()->StartAnimation(secuencia.release());
    return;
  }
  ui::ScopedLayerAnimationSettings ajustes(capa->GetAnimator());
  ajustes.SetTransitionDuration(kDeslizar);
  ajustes.SetTweenType(gfx::Tween::FAST_OUT_SLOW_IN);
  ajustes.SetPreemptionStrategy(
      ui::LayerAnimator::IMMEDIATELY_ANIMATE_TO_NEW_TARGET);
  capa->SetTransform(gfx::Transform());
}

void BarraSuperior::Sombrear(views::View* vista) {
  views::Button* const boton = views::AsViewClass<views::Button>(vista);
  if (!boton || vista == direcciones_) {
    return;
  }
  // Todos actúan al soltar, no al pulsar: los que abren su menú al pulsar
  // (vista dividida, espacios y grupos…) no se podían arrastrar.
  if (boton->button_controller()) {
    boton->button_controller()->set_notify_action(
        views::ButtonController::NotifyAction::kOnRelease);
  }
  const bool quiere =
      preferencias_ && preferencias_->GetBoolean(kPrefSombraIconos);
  const views::Background* const actual = vista->GetBackground();
  const auto suyo = fondos_.find(vista);
  const bool lleva = actual && suyo != fondos_.end() && suyo->second == actual;
  if (quiere && !actual) {
    // Solo si no tiene otro: los resaltados de Chromium mandan.
    auto fondo = std::make_unique<FondoConSombra>();
    fondos_[vista] = fondo.get();
    vista->SetBackground(std::move(fondo));
  } else if (!quiere && lleva) {
    fondos_.erase(suyo);
    vista->SetBackground(nullptr);
  }
}

// static
void BarraSuperior::Levantar(views::View* vista, bool levantado) {
  ui::Layer* const capa = Capa(vista);
  if (capa->parent()) {
    capa->parent()->StackAtTop(capa);
  }
  if (!gfx::Animation::ShouldRenderRichAnimation()) {
    return;
  }
  ui::ScopedLayerAnimationSettings ajustes(capa->GetAnimator());
  ajustes.SetTransitionDuration(base::Milliseconds(140));
  ajustes.SetTweenType(gfx::Tween::FAST_OUT_SLOW_IN);
  ajustes.SetPreemptionStrategy(
      ui::LayerAnimator::IMMEDIATELY_ANIMATE_TO_NEW_TARGET);
  capa->SetTransform(
      Transformacion(vista, 0, levantado ? kEscalaLevantado : 1.0f));
}

void BarraSuperior::GuardarOrden(const Zonas& zonas) {
  if (!preferencias_) {
    return;
  }
  static constexpr std::array<const char*, kZonas> kListas = {
      kOrdenBotonesBarraSuperior, kOrdenBotonesEncimaDeLaWeb,
      kOrdenBotonesAntesDireccion, kOrdenBotonesTrasDireccion,
      kOrdenBotonesDerecha};
  std::array<base::ListValue, kZonas> listas;
  std::vector<std::string> puestas;
  for (int z = 0; z < kZonas; ++z) {
    for (const views::View* vista : zonas[z]) {
      puestas.push_back(Clave(vista));
      listas[z].Append(puestas.back());
    }
  }
  base::ListValue& web = listas[kWeb];
  // Los que ahora no se ven (por ejemplo, la página principal desactivada)
  // conservan su sitio guardado, al final.
  const auto conservar = [&](const char* nombre, base::ListValue& orden) {
    for (const base::Value& clave : preferencias_->GetList(nombre)) {
      if (clave.is_string() &&
          !std::ranges::contains(puestas, clave.GetString())) {
        orden.Append(clave.GetString());
      }
    }
  };
  for (int z = 0; z < kZonas; ++z) {
    conservar(kListas[z], listas[z]);
  }
  if (!preferencias_->HasPrefPath(kOrdenBotonesEncimaDeLaWeb)) {
    for (const views::View* vista : encima_de_la_web_) {
      if (!std::ranges::contains(puestas, Clave(vista))) {
        web.Append(Clave(vista));
      }
    }
  }
  for (int z = 0; z < kZonas; ++z) {
    preferencias_->SetList(kListas[z], std::move(listas[z]));
  }
}

}  // namespace rumba
