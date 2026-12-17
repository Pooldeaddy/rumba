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
#include "ui/base/class_property.h"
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
#include "ui/color/color_id.h"
#include "ui/color/color_provider.h"
#include "ui/gfx/canvas.h"
#include "ui/gfx/color_utils.h"
#include "ui/gfx/shadow_value.h"
#include "ui/gfx/skia_paint_util.h"
#include "ui/views/background.h"
#include "ui/views/controls/button/button.h"
#include "ui/views/controls/button/button_controller.h"
#include "ui/views/controls/button/image_button.h"
#include "ui/views/controls/button/label_button.h"
#include "ui/views/controls/menu/menu_runner.h"
#include "ui/views/controls/menu/menu_types.h"
#include "ui/views/layout/layout_manager_base.h"
#include "ui/views/view.h"
#include "ui/views/view_utils.h"
#include "ui/views/widget/widget.h"

namespace rumba {

DEFINE_UI_CLASS_PROPERTY_KEY(int, kAnchoZonaBotones, 0)
DEFINE_UI_CLASS_PROPERTY_KEY(int, kInicioWeb, 0)
DEFINE_UI_CLASS_PROPERTY_KEY(int, kFinWeb, 0)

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

constexpr int kMargen = 6;       // a los lados de la zona de botones
constexpr int kEntreBotones = 2;
// Lo que siempre se guarda para la barra de direcciones, y hasta dónde encoge
// para seguir centrada; más estrecha que eso, se aparta del centro.
constexpr int kAnchoMinimoDirecciones = 160;
constexpr int kAnchoCentradaDirecciones = 320;

}  // namespace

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
}

BarraSuperior::~BarraSuperior() = default;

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
  // El botón de los escudos era un ToolbarButton cualquiera: se guarda con
  // ese nombre para no perder el orden guardado antes.
  if (clase == "BotonEscudos") {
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
  if (orden_provisional_) {
    // Durante un arrastre, el orden provisional (solo con los que siguen).
    for (views::View* vista : orden_provisional_->lateral) {
      if (std::ranges::contains(unidades, vista)) {
        zonas.lateral.push_back(vista);
      }
    }
    for (views::View* vista : orden_provisional_->web) {
      if (std::ranges::contains(unidades, vista)) {
        zonas.web.push_back(vista);
      }
    }
    for (views::View* vista : unidades) {
      if (!std::ranges::contains(zonas.lateral, vista) &&
          !std::ranges::contains(zonas.web, vista)) {
        zonas.lateral.push_back(vista);
      }
    }
    return zonas;
  }

  if (!preferencias_ ||
      !preferencias_->HasPrefPath(kOrdenBotonesEncimaDeLaWeb)) {
    for (views::View* vista : encima_de_la_web_) {
      if (std::ranges::contains(unidades, vista)) {
        zonas.web.push_back(vista);
      }
    }
  } else {
    for (const base::Value& clave :
         preferencias_->GetList(kOrdenBotonesEncimaDeLaWeb)) {
      for (views::View* vista : unidades) {
        if (clave.is_string() && clave.GetString() == Clave(vista) &&
            !std::ranges::contains(zonas.web, vista)) {
          zonas.web.push_back(vista);
        }
      }
    }
  }
  for (views::View* vista : unidades) {
    if (!std::ranges::contains(zonas.web, vista)) {
      zonas.lateral.push_back(vista);
    }
  }
  return zonas;
}

void BarraSuperior::Colocar() {
  const int ancho = barra_->width();
  const int alto = barra_->height();
  const int zona = std::clamp(barra_->GetProperty(kAnchoZonaBotones), 0, ancho);

  auto tamano = [alto](views::View* vista) {
    gfx::Size tam = vista->GetPreferredSize();
    tam.set_height(std::min(tam.height(), alto));
    return tam;
  };
  auto poner = [this, alto](views::View* vista, int x, const gfx::Size& tam) {
    // Los que el reparto de Chromium ocultó por falta de sitio vuelven a
    // verse; como aquí no se hace ese reparto, no se repite.
    if (!vista->GetVisible()) {
      vista->SetVisible(true);
    }
    Opacidad(vista, 1.0f);
    Sombrear(vista);
    Poner(vista, barra_->GetMirroredRect(gfx::Rect(
                     x, (alto - tam.height()) / 2, tam.width(), tam.height())));
  };

  const Zonas zonas = Repartir();
  desbordados_.clear();
  std::vector<views::View*> puestos;
  // Coloca en fila desde `x` los que caben antes de `fin`, y apunta el resto.
  // Devuelve dónde acaba la fila.
  auto fila = [&](const std::vector<raw_ptr<views::View>>& vistas, int x,
                  int fin) {
    bool caben = true;
    for (views::View* vista : vistas) {
      const gfx::Size tam = tamano(vista);
      caben = caben && x + tam.width() <= fin;
      if (!caben) {
        desbordados_.push_back(vista);
        continue;
      }
      poner(vista, x, tam);
      puestos.push_back(vista);
      x += tam.width() + kEntreBotones;
    }
    return x;
  };
  const auto ancho_de = [&](const std::vector<raw_ptr<views::View>>& vistas) {
    int total = 0;
    for (views::View* vista : vistas) {
      total += tamano(vista).width() + kEntreBotones;
    }
    return total;
  };

  // El menú principal, a la izquierda del todo.
  int x = kMargen;
  if (menu_) {
    const gfx::Size tam = tamano(menu_);
    poner(menu_, x, tam);
    x += tam.width() + kEntreBotones;
  }

  // Sobre el lateral. Si no caben todos, aquí o encima de la web, se guarda
  // sitio para «»».
  const int tope = std::max(x, ancho - kMargen - kAnchoMinimoDirecciones -
                                   kMargen);
  const int fin_lateral = std::clamp(zona - kMargen, x, tope);
  const int inicio_web = barra_->GetProperty(kInicioWeb);
  const int x_web =
      std::max(inicio_web, std::min(x + ancho_de(zonas.lateral), fin_lateral));
  const bool con_desborde =
      x + ancho_de(zonas.lateral) > fin_lateral + kEntreBotones ||
      x_web + ancho_de(zonas.web) > tope + kEntreBotones;
  const int sitio_desborde =
      con_desborde && desborde_ ? tamano(desborde_).width() + kEntreBotones : 0;
  x = fila(zonas.lateral, x, fin_lateral - sitio_desborde);
  const int x_desborde = x;
  x += sitio_desborde;

  // Encima de la esquina de la web; con el lateral plegado u oculto, a
  // continuación de los otros.
  x = std::max(x, inicio_web);
  if (!arrastrando_) {
    frontera_ = x;
  }
  x = fila(zonas.web, x, tope);

  // Los que no caben: en el menú «»». Se quedan visibles pero sin tamaño,
  // debajo de «»», para que lo que abran (menús, burbujas) salga ahí.
  if (!desbordados_.empty() && desborde_) {
    poner(desborde_, x_desborde, tamano(desborde_));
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

  // El que se arrastra sigue al ratón, sin deslizarse.
  if (arrastrando_ && pulsado_ && std::ranges::contains(puestos, pulsado_)) {
    const gfx::Size tam = tamano(pulsado_);
    pulsado_->SetBoundsRect(barra_->GetMirroredRect(gfx::Rect(
        std::clamp(x_raton_ - desplazamiento_, kMargen,
                   std::max(kMargen, tope - tam.width())),
        (alto - tam.height()) / 2, tam.width(), tam.height())));
  }
  soltado_ = nullptr;

  // La barra de direcciones, centrada respecto a la web mientras haya sitio.
  if (direcciones_) {
    const int izquierda = x + kMargen;
    const int derecha = std::max(izquierda, ancho - kMargen);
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
        std::min(disponible, std::max(centrada, kAnchoCentradaDirecciones));
    const gfx::Size tam(ancho_direcciones,
                        std::min(direcciones_->GetPreferredSize().height(),
                                 kAltoControlesBarraSuperior));
    poner(direcciones_,
          std::clamp(centro - ancho_direcciones / 2, izquierda,
                     derecha - ancho_direcciones),
          tam);
    if (carga_) {
      // Pegado por dentro al borde de abajo, sin llegar a las curvas.
      gfx::Rect trazo = direcciones_->bounds();
      trazo.Inset(gfx::Insets::VH(0, trazo.height() / 2));
      trazo.set_y(trazo.bottom() - IndicadorCarga::kAlto);
      trazo.set_height(IndicadorCarga::kAlto);
      carga_->SetBoundsRect(trazo);
    }
  }

  // El resto (separadores...), sin tamaño.
  for (views::View* hijo : barra_->children()) {
    if (hijo != direcciones_ && hijo != menu_ && hijo != desborde_ &&
        hijo != carga_ && !std::ranges::contains(puestos, hijo) &&
        !std::ranges::contains(desbordados_, hijo)) {
      hijo->SetBoundsRect(gfx::Rect());
    }
  }
}

void BarraSuperior::MostrarDesborde() {
  if (desbordados_.empty() || !desborde_ || !barra_->GetWidget()) {
    return;
  }
  objetivos_.clear();
  modelo_menu_ = std::make_unique<ui::SimpleMenuModel>(this);

  auto anadir = [this](views::Button* boton) {
    if (!boton || !boton->GetVisible() || !boton->GetEnabled()) {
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
      anadir(boton);
      continue;
    }
    // Un grupo de botones (extensiones, acciones fijadas): cada uno.
    for (views::View* hijo : vista->children()) {
      anadir(views::AsViewClass<views::Button>(hijo));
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
        if (auto* boton = views::AsViewClass<views::Button>(destino)) {
          boton->SetState(views::Button::STATE_NORMAL);
        }
      }
      x_raton_ = punto.x();
      // Nuevo orden: en la zona del ratón, delante del primero cuyo centro
      // quede a su derecha.
      Zonas orden;
      const bool en_web = x_raton_ >= frontera_;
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
      copiar(actual.lateral, orden.lateral, !en_web);
      copiar(actual.web, orden.web, en_web);
      orden_provisional_ = std::move(orden);
      barra_->InvalidateLayout();
      evento->StopPropagation();
      return;
    }

    case ui::EventType::kMouseReleased:
      if (arrastrando_) {
        // El botón no recibe la suelta (no debe actuar): que no se quede
        // dibujado como pulsado.
        if (auto* boton = views::AsViewClass<views::Button>(pulsado_.get())) {
          boton->SetState(views::Button::STATE_NORMAL);
        }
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
  base::ListValue lateral;
  base::ListValue web;
  std::vector<std::string> puestas;
  for (const views::View* vista : zonas.lateral) {
    puestas.push_back(Clave(vista));
    lateral.Append(puestas.back());
  }
  for (const views::View* vista : zonas.web) {
    puestas.push_back(Clave(vista));
    web.Append(puestas.back());
  }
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
  conservar(kOrdenBotonesBarraSuperior, lateral);
  conservar(kOrdenBotonesEncimaDeLaWeb, web);
  if (!preferencias_->HasPrefPath(kOrdenBotonesEncimaDeLaWeb)) {
    for (const views::View* vista : encima_de_la_web_) {
      if (!std::ranges::contains(puestas, Clave(vista))) {
        web.Append(Clave(vista));
      }
    }
  }
  preferencias_->SetList(kOrdenBotonesBarraSuperior, std::move(lateral));
  preferencias_->SetList(kOrdenBotonesEncimaDeLaWeb, std::move(web));
}

}  // namespace rumba
