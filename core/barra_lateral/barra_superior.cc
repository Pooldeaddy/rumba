#include "rumba/barra_lateral/barra_superior.h"

#include <algorithm>
#include <limits>
#include <string>
#include <utility>
#include <vector>

#include "base/scoped_observation.h"
#include "base/strings/string_number_conversions.h"
#include "base/task/single_thread_task_runner.h"
#include "base/values.h"
#include "components/prefs/pref_service.h"
#include "rumba/aspecto/aspecto.h"
#include "build/build_config.h"
#include "rumba/barra_lateral/barra_lateral.h"
#include "rumba/barra_lateral/indicador_carga.h"
#include "rumba/idioma/idioma.h"
#include "rumba/preferencias/preferencias.h"
#include "cc/paint/paint_flags.h"
#include "ui/base/class_property.h"
#include "ui/base/metadata/metadata_header_macros.h"
#include "ui/base/metadata/metadata_impl_macros.h"
#include "ui/base/models/image_model.h"
#include "ui/base/mojom/dialog_button.mojom.h"
#include "ui/base/mojom/menu_source_type.mojom.h"
#include "ui/compositor/compositor.h"
#include "ui/compositor/layer.h"
#include "ui/compositor/layer_animation_element.h"
#include "ui/compositor/layer_animation_sequence.h"
#include "ui/compositor/layer_animator.h"
#include "ui/compositor/scoped_layer_animation_settings.h"
#include "ui/gfx/animation/animation.h"
#include "ui/gfx/animation/tween.h"
#include "ui/gfx/geometry/transform.h"
#include "ui/gfx/image/image_skia_operations.h"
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
#include "ui/native_theme/native_theme.h"
#include "ui/gfx/color_utils.h"
#include "ui/gfx/shadow_value.h"
#include "ui/gfx/geometry/skia_conversions.h"
#include "ui/gfx/skia_paint_util.h"
#include "third_party/skia/include/core/SkPath.h"
#include "third_party/skia/include/core/SkPathBuilder.h"
#include "ui/views/background.h"
#include "ui/views/border.h"
#include "ui/views/context_menu_controller.h"
#include "ui/views/view_class_properties.h"
#include "ui/views/controls/button/button.h"
#include "ui/views/controls/button/button_controller.h"
#include "ui/views/controls/button/image_button.h"
#include "ui/views/controls/button/label_button.h"
#include "ui/views/bubble/bubble_border.h"
#include "ui/views/bubble/bubble_dialog_delegate_view.h"
#include "ui/views/controls/label.h"
#include "ui/views/layout/box_layout.h"
#include "ui/views/style/typography.h"
#include "ui/views/widget/widget.h"
#include "ui/views/layout/layout_manager_base.h"
#include "ui/views/view.h"
#include "ui/views/view_targeter.h"
#include "ui/views/view_targeter_delegate.h"
#include "ui/views/view_utils.h"
#include "ui/views/widget/widget_observer.h"
#include "ui/views/window/non_client_view.h"
#include "ui/views/widget/widget.h"

#if BUILDFLAG(IS_WIN)
#include "rumba/cristal/cristal.h"
#include "ui/views/win/hwnd_util.h"
#endif

DEFINE_UI_CLASS_PROPERTY_TYPE(std::string*)

namespace rumba {

DEFINE_UI_CLASS_PROPERTY_KEY(int, kAnchoZonaBotones, 0)
DEFINE_UI_CLASS_PROPERTY_KEY(int, kInicioWeb, 0)
DEFINE_UI_CLASS_PROPERTY_KEY(int, kFinWeb, 0)
DEFINE_UI_CLASS_PROPERTY_KEY(int, kBajadaBotones, 0)
DEFINE_UI_CLASS_PROPERTY_KEY(int, kHuecoVentana, 0)
DEFINE_UI_CLASS_PROPERTY_KEY(bool, kQuiereSegundaFila, true)
DEFINE_UI_CLASS_PROPERTY_KEY(int, kAnchoSegundaFila, 0)
DEFINE_UI_CLASS_PROPERTY_KEY(bool, kCabeDireccionEnLateral, false)
DEFINE_UI_CLASS_PROPERTY_KEY(bool, kDireccionEnLateral, false)
DEFINE_OWNED_UI_CLASS_PROPERTY_KEY(std::string, kClaveBoton)
DEFINE_OWNED_UI_CLASS_PROPERTY_KEY(std::string, kClaveVecino)

gfx::Rect SitioDireccionEnLateral(int ancho, int margen) {
  return gfx::Rect(margen, kAireSobreDireccion, std::max(0, ancho - 2 * margen),
                   kAltoControlesBarraSuperior);
}

namespace {

// Opacidad de las capas propias de `vista` y de lo que lleva dentro. De todas:
// al arrastrarlo, el botón pasa a tener una capa suya, y si solo se cambiara
// esa, las de dentro se quedarían transparentes al sacarlo de «»».
void Opacidad(views::View* vista, float opacidad) {
  if (vista->layer()) {
    vista->layer()->SetOpacity(opacidad);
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
// Al sacar un botón del panel de «»»: a esta distancia de la barra ya cuenta.
constexpr int kCercaDeLaBarra = 24;
// Lo que siempre se guarda para la barra de direcciones, y hasta dónde encoge
// para seguir centrada; más estrecha que eso, se aparta del centro.
constexpr int kAnchoMinimoDirecciones = 160;
constexpr int kAnchoCentradaDirecciones = 320;

// El orden guardado de cada zona, como en BarraSuperior::Zona.
constexpr std::array<const char*, 5> kListas = {
    kOrdenBotonesBarraSuperior, kOrdenBotonesEncimaDeLaWeb,
    kOrdenBotonesAntesDireccion, kOrdenBotonesTrasDireccion,
    kOrdenBotonesDerecha};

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

// Un botón del panel de «»»: el icono y el nombre.
class FilaDelPanel : public views::LabelButton,
                     public views::ContextMenuController {
  METADATA_HEADER(FilaDelPanel, views::LabelButton)

 public:
  FilaDelPanel(PressedCallback pulsar,
               const std::u16string& nombre,
               const ui::ImageModel& icono,
               views::View* unidad,
               base::RepeatingCallback<void(gfx::Point)> menu)
      : LabelButton(std::move(pulsar), nombre), menu_(std::move(menu)) {
    unidad_.SetView(unidad);
    if (menu_) {
      set_context_menu_controller(this);
    }
    SetImageModel(views::Button::STATE_NORMAL, icono);
    SetImageLabelSpacing(12);
    SetBorder(views::CreateEmptyBorder(gfx::Insets::VH(6, 10)));
    SetMinSize(gfx::Size(220, 34));
    // Va sobre cristal: el suavizado por subpíxel necesita un fondo liso.
    label()->SetSubpixelRenderingEnabled(false);
  }

  // El botón de la barra, o el grupo que lo lleva. Nulo si ya no existe.
  views::View* unidad() const {
    return const_cast<views::View*>(unidad_.view());
  }

  // LabelButton:
  void StateChanged(ButtonState antes) override {
    LabelButton::StateChanged(antes);
    const bool marcado =
        GetState() == STATE_HOVERED || GetState() == STATE_PRESSED;
    SetBackground(marcado ? views::CreateRoundedRectBackground(
                                ui::kColorMenuItemBackgroundHighlighted, 8)
                          : nullptr);
  }

  // views::ContextMenuController:
  void ShowContextMenuForViewImpl(views::View* origen,
                                  const gfx::Point& punto,
                                  ui::mojom::MenuSourceType tipo) override {
    menu_.Run(punto);
  }

 private:
  views::ViewTracker unidad_;
  // El menú del botón, en ese punto de la pantalla. Nulo si no tiene.
  base::RepeatingCallback<void(gfx::Point)> menu_;
};

BEGIN_METADATA(FilaDelPanel)
END_METADATA

// Como los menús (MenuConfig, en menu_config_win.cc).
constexpr int kRadioPanel = 14;
// El icono de cada fila del panel.
constexpr int kIconoFila = 20;

// El contenido del panel de «»».
class BarraSuperior::Panel : public views::View, public views::WidgetObserver {
  METADATA_HEADER(Panel, views::View)

 public:
  explicit Panel(base::OnceClosure al_cerrar)
      : al_cerrar_(std::move(al_cerrar)) {
    SetLayoutManager(std::make_unique<views::BoxLayout>(
        views::BoxLayout::Orientation::kVertical, gfx::Insets(), kEntreFilas));
  }
  ~Panel() override { std::move(al_cerrar_).Run(); }

  // El mismo cristal que los menús, detrás del panel ya creado y sin enseñar.
  void PonerCristal(views::BubbleDialogDelegate* delegado) {
#if BUILDFLAG(IS_WIN)
    const ui::NativeTheme* const tema = GetNativeTheme();
    if (tema->prefers_reduced_transparency() ||
        tema->forced_colors() != ui::ColorProviderKey::ForcedColors::kNone) {
      return;
    }
    cristal_ = Cristal::Crear(views::HWNDForWidget(GetWidget()));
    if (!cristal_) {
      return;
    }
    delegado->SetBackgroundColor(
        SkColorSetA(GetColorProvider()->GetColor(ui::kColorMenuBackground),
                    kOpacidadCristal));
    ventana_.Observe(GetWidget());
    ColocarCristal();
#endif
  }

  // views::WidgetObserver:
  void OnWidgetBoundsChanged(views::Widget* widget,
                             const gfx::Rect& sitio) override {
#if BUILDFLAG(IS_WIN)
    ColocarCristal();
#endif
  }
  void OnWidgetDestroying(views::Widget* widget) override {
    ventana_.Reset();
#if BUILDFLAG(IS_WIN)
    cristal_.reset();
#endif
  }

  void Vaciar() {
    hueco_.reset();
    filas_.clear();
    RemoveAllChildViews();
  }

  void Anadir(std::unique_ptr<FilaDelPanel> fila) {
    filas_.push_back(AddChildView(std::move(fila)));
  }

  void Explicar(const std::u16string& texto) {
    auto* nota = AddChildView(std::make_unique<views::Label>(
        texto, views::style::CONTEXT_LABEL, views::style::STYLE_SECONDARY));
    nota->SetSubpixelRenderingEnabled(false);
    nota->SetMultiLine(true);
    nota->SetMaximumWidth(220);
    nota->SetHorizontalAlignment(gfx::ALIGN_LEFT);
    nota->SetBorder(views::CreateEmptyBorder(gfx::Insets::TLBR(6, 10, 4, 10)));
  }

  const std::vector<raw_ptr<FilaDelPanel>>& filas() const { return filas_; }

  FilaDelPanel* FilaDe(views::View* vista) const {
    for (FilaDelPanel* fila : filas_) {
      if (fila->Contains(vista)) {
        return fila;
      }
    }
    return nullptr;
  }

  // El hueco entre filas más cercano a `y`: 0, encima de la primera.
  size_t HuecoEn(int y) const {
    return std::ranges::count_if(filas_, [y](const FilaDelPanel* fila) {
      return fila->bounds().CenterPoint().y() < y;
    });
  }

  // Dónde quedaría el que se arrastra.
  void Marcar(std::optional<size_t> hueco) {
    if (hueco_ != hueco) {
      hueco_ = hueco;
      SchedulePaint();
    }
  }

  // views::View:
  void OnPaint(gfx::Canvas* lienzo) override {
    if (!hueco_ || filas_.empty() || !GetColorProvider()) {
      return;
    }
    const int y = *hueco_ == 0 ? 0 : filas_[*hueco_ - 1]->bounds().bottom();
    cc::PaintFlags pincel;
    pincel.setAntiAlias(true);
    pincel.setColor(GetColorProvider()->GetColor(ui::kColorSysPrimary));
    lienzo->DrawRoundRect(gfx::RectF(6, y + (y ? 1 : 0), width() - 12, 2), 1,
                          pincel);
  }

 private:
  static constexpr int kEntreFilas = 4;

#if BUILDFLAG(IS_WIN)
  // El panel, sin su sombra, en píxeles de la ventana.
  void ColocarCristal() {
    const views::NonClientView* const marco = GetWidget()->non_client_view();
    if (!cristal_ || !marco || !marco->frame_view() ||
        !marco->frame_view()->GetBorder()) {
      return;
    }
    // El de la ventana: las vistas pueden no tener el suyo todavía.
    gfx::RectF sitio(
        gfx::SizeF(GetWidget()->GetClientAreaBoundsInScreen().size()));
    sitio.Inset(gfx::InsetsF(marco->frame_view()->GetBorder()->GetInsets()));
    const float escala = GetWidget()->GetCompositor()->device_scale_factor();
    sitio.Scale(escala);
    sitio.Inset(0.5f);
    cristal_->Colocar(sitio, kRadioPanel * escala - 0.5f);
  }

  std::unique_ptr<Cristal> cristal_;
#endif

  base::ScopedObservation<views::Widget, views::WidgetObserver> ventana_{this};
  std::vector<raw_ptr<FilaDelPanel>> filas_;
  std::optional<size_t> hueco_;
  base::OnceClosure al_cerrar_;
};

BEGIN_METADATA(BarraSuperior, Panel)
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
    const base::RepeatingClosure segunda_fila = base::BindRepeating(
        [](views::View* barra, PrefService* preferencias) {
          barra->SetProperty(kQuiereSegundaFila,
                             preferencias->GetBoolean(kPrefIconosBajoSemaforo));
          barra->InvalidateLayout();
        },
        base::Unretained(barra), base::Unretained(preferencias));
    aviso_aspecto_.Add(kPrefIconosBajoSemaforo, segunda_fila);
    segunda_fila.Run();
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
  hijos_.Observe(barra_);
}

BarraSuperior::~BarraSuperior() {
  hijos_.Reset();
  CerrarPanel();
  // La guía apunta aquí: se va antes.
  if (guia_) {
    std::erase_if(fuera_, [this](const raw_ptr<views::View>& v) {
      return v.get() == guia_.get();
    });
    barra_->RemoveChildViewT(guia_.ExtractAsDangling());
  }
}

void BarraSuperior::OnChildViewRemoved(views::View* barra, views::View* hijo) {
  if (pulsado_ == hijo) {
    TerminarArrastre(/*guardar=*/false);
  }
  if (soltado_ == hijo) {
    soltado_ = nullptr;
  }
  const auto es_ese = [hijo](const raw_ptr<views::View>& vista) {
    return vista.get() == hijo;
  };
  std::erase_if(desbordados_, es_ese);
  for (auto* orden : {&orden_provisional_, &orden_en_panel_}) {
    if (*orden) {
      for (auto& zona : **orden) {
        std::erase_if(zona, es_ese);
      }
    }
  }
  fondos_.erase(hijo);
}

void BarraSuperior::SetActiva(bool activa) {
  if (activa_ == activa) {
    return;
  }
  activa_ = activa;
  if (!activa_) {
    TerminarArrastre(/*guardar=*/false);
    CerrarPanel();
    if (desborde_) {
      desborde_->SetVisible(false);
    }
  }
}

// static
std::string BarraSuperior::Clave(const views::View* vista) {
  if (const std::string* const clave = vista->GetProperty(kClaveBoton)) {
    return *clave;
  }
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
    auto buscar = [&orden](const std::string& clave) {
      for (size_t i = 0; i < orden.size(); ++i) {
        if (orden[i].is_string() && orden[i].GetString() == clave) {
          return i;
        }
      }
      return std::numeric_limits<size_t>::max();
    };
    // Los que aún no tienen sitio, con su vecino. Van delante porque también lo
    // están entre los hijos de la barra.
    auto posicion = [&buscar](const views::View* vista) {
      const size_t suya = buscar(Clave(vista));
      const std::string* const vecino = vista->GetProperty(kClaveVecino);
      return suya == std::numeric_limits<size_t>::max() && vecino
                 ? buscar(*vecino)
                 : suya;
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

  // Los que el usuario ya ha puesto en algún sitio.
  const auto con_sitio = [this](const views::View* vista) {
    const std::string clave = Clave(vista);
    return std::ranges::any_of(kListas, [&](const char* nombre) {
      return preferencias_->GetList(nombre).contains(clave);
    });
  };
  // Los de una zona, en el orden de su lista guardada.
  const auto desde_lista = [&](const char* nombre, Zona z) {
    for (const base::Value& clave : preferencias_->GetList(nombre)) {
      for (views::View* vista : unidades) {
        const std::string* const vecino = vista->GetProperty(kClaveVecino);
        if (vecino && clave.is_string() && clave.GetString() == *vecino &&
            !puesta(vista) && !con_sitio(vista)) {
          zonas[z].push_back(vista);
        }
      }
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

  // Los que no caben: en el panel de «»». Se quedan visibles pero sin tamaño,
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

  // El que se arrastra sigue al ratón, sin deslizarse. También sobre «»», que
  // es donde se quedaría.
  if (arrastrando_ && pulsado_ && !fuera_de_la_barra_ &&
      (std::ranges::contains(puestos, pulsado_) ||
       std::ranges::contains(desbordados_, pulsado_))) {
    Opacidad(pulsado_, 1.0f);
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

  // El resto (separadores...), sin tamaño y debajo del menú: ahí sale lo que
  // cuelga de los botones que el usuario ha ocultado (la búsqueda de pestañas,
  // que se puede abrir con el teclado, o los avisos de las extensiones).
  const gfx::Point ancla_ocultos =
      menu_ ? menu_->bounds().bottom_left() : gfx::Point();
  for (views::View* hijo : barra_->children()) {
    if (hijo != direcciones_ && hijo != menu_ && hijo != desborde_ &&
        hijo != carga_ && hijo != guia_ &&
        !std::ranges::contains(puestos, hijo) &&
        !std::ranges::contains(desbordados_, hijo)) {
      hijo->SetBoundsRect(gfx::Rect(ancla_ocultos, gfx::Size()));
    }
  }
}

BarraSuperior::Panel* BarraSuperior::panel() const {
  return static_cast<Panel*>(const_cast<views::View*>(panel_.view()));
}

void BarraSuperior::CerrarPanel() {
  Panel* const abierto = panel();
  if (!abierto) {
    return;
  }
  panel_.SetView(nullptr);
  abierto->RemovePreTargetHandler(this);
  if (abierto->GetWidget()) {
    abierto->GetWidget()->Close();
  }
}

void BarraSuperior::MostrarDesborde() {
  // Un clic en «»» con el panel abierto lo cierra, porque la ventana del panel
  // pierde el foco.
  if (panel() || base::TimeTicks::Now() - panel_cerrado_ <
                     base::Milliseconds(300)) {
    CerrarPanel();
    return;
  }
  if (desbordados_.empty() || !desborde_ || !barra_->GetWidget()) {
    return;
  }
  auto delegado = std::make_unique<views::BubbleDialogDelegate>(
      desborde_.get(), views::BubbleBorder::TOP_LEFT,
      views::BubbleBorder::DIALOG_SHADOW, /*autosize=*/true);
  delegado->SetButtons(static_cast<int>(ui::mojom::DialogButton::kNone));
  delegado->SetShowCloseButton(false);
  delegado->set_margins(gfx::Insets(6));
  delegado->SetEnableArrowKeyTraversal(true);
  delegado->SetAccessibleTitle(
      idioma::Texto(u"Más botones", u"More buttons"));
  Panel* const nuevo =
      delegado->SetContentsView(std::make_unique<Panel>(base::BindOnce(
          [](base::WeakPtr<BarraSuperior> barra) {
            if (barra) {
              barra->panel_cerrado_ = base::TimeTicks::Now();
              if (barra->tras_cerrar_panel_) {
                base::SingleThreadTaskRunner::GetCurrentDefault()->PostTask(
                    FROM_HERE, std::move(barra->tras_cerrar_panel_));
              }
              // Cerrado a medio arrastre (Esc): se queda como estaba.
              if (barra->desde_panel_ && barra->arrastrando_) {
                barra->TerminarArrastre(/*guardar=*/false);
              }
            }
          },
          weak_factory_.GetWeakPtr())));
  panel_.SetView(nuevo);
  nuevo->AddPreTargetHandler(this);
  RellenarPanel();
  if (nuevo->filas().empty()) {
    panel_.SetView(nullptr);
    return;
  }
  delegado->set_corner_radius(kRadioPanel);
  views::BubbleDialogDelegate* const burbuja = delegado.get();
  views::Widget* const ventana =
      views::BubbleDialogDelegate::CreateBubbleDeprecated(
          std::move(delegado),
          views::Widget::InitParams::NATIVE_WIDGET_OWNS_WIDGET);
  nuevo->PonerCristal(burbuja);
  ventana->Show();
}

void BarraSuperior::RellenarPanel() {
  Panel* const abierto = panel();
  if (!abierto) {
    return;
  }
  abierto->Vaciar();
  objetivos_.clear();

  auto anadir = [this, abierto](views::View* unidad, views::Button* boton,
                                bool se_ve) {
    if (!boton || !se_ve || !boton->GetEnabled()) {
      return;
    }
    std::u16string nombre(boton->GetViewAccessibility().GetCachedName());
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
    // El de una extensión lleva aire alrededor para sus avisos: solo el centro,
    // para que quede en línea con los demás.
    if (icono.IsImage()) {
      const gfx::ImageSkia imagen = icono.GetImage().AsImageSkia();
      if (imagen.width() > kIconoFila) {
        gfx::Rect centro(imagen.size());
        centro.ClampToCenteredSize(gfx::Size(kIconoFila, kIconoFila));
        icono = ui::ImageModel::FromImageSkia(
            gfx::ImageSkiaOperations::ExtractSubset(imagen, centro));
      }
    }
    const int id = static_cast<int>(objetivos_.size());
    objetivos_.push_back(std::make_unique<views::ViewTracker>(boton));
    // Primero se cierra el panel: lo que abra el botón (un menú, una burbuja)
    // tiene que quedarse con el foco.
    base::RepeatingCallback<void(gfx::Point)> menu;
    if (boton->context_menu_controller()) {
      menu = base::BindRepeating(
          [](base::WeakPtr<BarraSuperior> barra, int id, gfx::Point punto) {
            if (!barra) {
              return;
            }
            // Con el panel ya destruido: un menú se cierra si cambia la ventana
            // activa.
            barra->tras_cerrar_panel_ =
                base::BindOnce(&BarraSuperior::AbrirMenu, barra, id, punto);
            barra->CerrarPanel();
          },
          weak_factory_.GetWeakPtr(), id);
    }
    abierto->Anadir(std::make_unique<FilaDelPanel>(
        base::BindRepeating(
            [](base::WeakPtr<BarraSuperior> barra, int id) {
              if (!barra) {
                return;
              }
              barra->CerrarPanel();
              base::SingleThreadTaskRunner::GetCurrentDefault()->PostTask(
                  FROM_HERE,
                  base::BindOnce(&BarraSuperior::Accionar, barra, id));
            },
            weak_factory_.GetWeakPtr(), id),
        nombre, icono, unidad, std::move(menu)));
  };

  for (views::View* vista : desbordados_) {
    if (auto* boton = views::AsViewClass<views::Button>(vista)) {
      anadir(vista, boton, boton->GetVisible());
      continue;
    }
    // Un grupo de botones (extensiones, acciones fijadas): cada uno. Sin sitio,
    // el grupo los tiene ocultos: vale con que el usuario los haya puesto.
    for (views::View* hijo : vista->children()) {
      anadir(vista, views::AsViewClass<views::Button>(hijo),
             puesto_en_grupo_ ? puesto_en_grupo_.Run(vista, hijo)
                              : hijo->GetVisible());
    }
  }
  if (abierto->filas().empty()) {
    if (abierto->GetWidget()) {
      CerrarPanel();
    }
    return;
  }
  abierto->Explicar(
      idioma::Texto(u"Arrástralos para ordenarlos o llevarlos a la barra.",
                    u"Drag them to reorder them or move them to the bar."));
}

void BarraSuperior::Accionar(int id) {
  if (id < 0 || static_cast<size_t>(id) >= objetivos_.size()) {
    return;
  }
  auto* boton = views::AsViewClass<views::Button>(objetivos_[id]->view());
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

void BarraSuperior::AbrirMenu(int id, gfx::Point punto) {
  if (id < 0 || static_cast<size_t>(id) >= objetivos_.size()) {
    return;
  }
  views::View* const boton = objetivos_[id]->view();
  if (boton && barra_->Contains(boton)) {
    boton->ShowContextMenu(punto, ui::mojom::MenuSourceType::kMouse);
  }
}

std::optional<BarraSuperior::Zonas> BarraSuperior::OrdenEnPanel(
    size_t hueco) const {
  const Panel* const abierto = panel();
  if (!abierto || !pulsado_) {
    return std::nullopt;
  }
  // Delante del primero que haya desde el hueco; si no hay, detrás del último
  // de antes.
  views::View* junto = nullptr;
  bool delante = false;
  const auto& filas = abierto->filas();
  for (size_t i = 0; i < filas.size(); ++i) {
    views::View* const unidad = filas[i]->unidad();
    if (!unidad || unidad == pulsado_) {
      continue;
    }
    junto = unidad;
    if (i >= hueco) {
      delante = true;
      break;
    }
  }
  if (!junto) {
    return std::nullopt;
  }
  Zonas zonas = Repartir();
  for (auto& zona : zonas) {
    std::erase_if(zona, [this](const raw_ptr<views::View>& vista) {
      return vista.get() == pulsado_.get();
    });
  }
  for (auto& zona : zonas) {
    const auto sitio = std::ranges::find(zona, junto);
    if (sitio != zona.end()) {
      zona.insert(delante ? sitio : sitio + 1, pulsado_);
      return zonas;
    }
  }
  return std::nullopt;
}

void BarraSuperior::OnMouseEvent(ui::MouseEvent* evento) {
  if (!activa_) {
    return;
  }
  auto* destino = static_cast<views::View*>(evento->target());
  if (!destino) {
    return;
  }
  // El panel de «»» es otra ventana: se pasa por la pantalla.
  Panel* const abierto = panel();
  const bool en_panel = abierto && abierto->Contains(destino);
  gfx::Point punto = evento->location();
  gfx::Point en_pantalla = punto;
  views::View::ConvertPointToScreen(destino, &en_pantalla);
  if (en_panel) {
    punto = en_pantalla;
    views::View::ConvertPointFromScreen(barra_, &punto);
  } else {
    views::View::ConvertPointToTarget(destino, barra_, &punto);
  }

  switch (evento->type()) {
    case ui::EventType::kMousePressed:
      pulsado_ = nullptr;
      movido_ = false;
      desde_panel_ = en_panel;
      fuera_de_la_barra_ = false;
      if (en_panel) {
        const FilaDelPanel* const fila = abierto->FilaDe(destino);
        if (fila && evento->IsOnlyLeftMouseButton()) {
          pulsado_ = fila->unidad();
          punto_pulsado_ = punto;
        }
        return;
      }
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
        if (desde_panel_) {
          // En la barra no tiene tamaño: se coge por el centro.
          desplazamiento_ = pulsado_->GetPreferredSize().width() / 2;
          ui::Layer* const capa = Capa(pulsado_);
          if (capa->parent()) {
            capa->parent()->StackAtTop(capa);
          }
        } else {
          desplazamiento_ = punto_pulsado_.x() - pulsado_->x();
          Levantar(pulsado_, true);
        }
        // El botón no debe quedarse pulsado ni hacer clic al soltar.
        Apagar(pulsado_);
      }
      x_raton_ = punto.x();
      if (desde_panel_) {
        // Sobre el panel, se ordena en él. Lejos de los dos, nada.
        const bool sobre_panel =
            abierto && abierto->GetWidget() &&
            abierto->GetWidget()->GetWindowBoundsInScreen().Contains(
                en_pantalla);
        fuera_de_la_barra_ =
            sobre_panel || punto.y() < -kCercaDeLaBarra ||
            punto.y() > barra_->height() + kCercaDeLaBarra;
        if (abierto) {
          gfx::Point dentro = en_pantalla;
          views::View::ConvertPointFromScreen(abierto, &dentro);
          abierto->Marcar(sobre_panel ? std::optional<size_t>(
                                            abierto->HuecoEn(dentro.y()))
                                      : std::nullopt);
          if (sobre_panel) {
            orden_provisional_.reset();
            orden_en_panel_ = OrdenEnPanel(abierto->HuecoEn(dentro.y()));
          } else {
            orden_en_panel_.reset();
          }
        }
        if (fuera_de_la_barra_) {
          orden_provisional_.reset();
          zona_destino_.reset();
          barra_->InvalidateLayout();
          evento->StopPropagation();
          return;
        }
      }
      // Nuevo orden: en la zona del ratón, delante del primero cuyo centro
      // quede a su derecha.
      Zonas orden;
      const Zona bajo_raton = ZonaEn(x_raton_);
      zona_destino_ = bajo_raton;
      const Zonas actual = Repartir();
      // Sobre «»» (o más allá), se queda dentro: el último. Antes de «»», entre
      // los que se ven, aunque el último de ellos pase a no caber.
      const bool en_desborde =
          desborde_ && desborde_->GetVisible() && bajo_raton == kLateral &&
          x_raton_ >= desborde_->GetMirroredBounds().x();
      const bool no_se_veia = std::ranges::contains(desbordados_, pulsado_);
      auto copiar = [&](const std::vector<raw_ptr<views::View>>& de,
                        std::vector<raw_ptr<views::View>>& a, bool poner) {
        for (views::View* vista : de) {
          if (vista == pulsado_) {
            continue;
          }
          const bool no_cabe = std::ranges::contains(desbordados_, vista);
          if (poner && no_cabe && !en_desborde) {
            a.insert(no_se_veia && !a.empty() ? a.end() - 1 : a.end(),
                     pulsado_);
            poner = false;
          }
          if (poner && !no_cabe &&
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
        if (orden_en_panel_) {
          orden_provisional_ = std::move(orden_en_panel_);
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
  soltado_ = fuera_de_la_barra_ ? nullptr : pulsado_.get();
  arrastrando_ = false;
  fuera_de_la_barra_ = false;
  orden_en_panel_.reset();
  zona_destino_.reset();
  orden_provisional_.reset();
  pulsado_ = nullptr;
  barra_->InvalidateLayout();
  // El panel sigue abierto, por si se quiere sacar otro. Se rehace después: la
  // fila arrastrada todavía está atendiendo al ratón.
  if (desde_panel_ && panel()) {
    desde_panel_ = false;
    base::SingleThreadTaskRunner::GetCurrentDefault()->PostTask(
        FROM_HERE, base::BindOnce(
                       [](base::WeakPtr<BarraSuperior> barra) {
                         if (barra && barra->panel()) {
                           barra->barra_->DeprecatedLayoutImmediately();
                           barra->RellenarPanel();
                         }
                       },
                       weak_factory_.GetWeakPtr()));
  }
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
