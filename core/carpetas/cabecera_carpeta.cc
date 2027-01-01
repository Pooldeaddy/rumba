#include "rumba/carpetas/cabecera_carpeta.h"

#include <array>
#include <algorithm>
#include <cstdlib>
#include <memory>
#include <utility>

#include "base/functional/bind.h"
#include "base/strings/string_number_conversions.h"
#include "base/task/single_thread_task_runner.h"
#include "chrome/app/vector_icons/vector_icons.h"
#include "chrome/browser/ui/color/chrome_color_id.h"
#include "chrome/browser/ui/layout_constants.h"
#include "components/vector_icons/vector_icons.h"
#include "rumba/carpetas/carpetas.h"
#include "ui/accessibility/ax_enums.mojom.h"
#include "ui/base/metadata/metadata_impl_macros.h"
#include "ui/base/mojom/menu_source_type.mojom.h"
#include "ui/base/models/image_model.h"
#include "ui/color/color_id.h"
#include "ui/color/color_provider.h"
#include "ui/events/event.h"
#include "ui/events/keycodes/keyboard_codes.h"
#include "ui/gfx/animation/tween.h"
#include "ui/gfx/canvas.h"
#include "ui/gfx/scoped_canvas.h"
#include "ui/gfx/color_utils.h"
#include "ui/gfx/geometry/transform.h"
#include "ui/gfx/image/canvas_image_source.h"
#include "ui/gfx/geometry/rect.h"
#include "ui/gfx/geometry/rect_f.h"
#include "ui/gfx/image/image_skia.h"
#include "ui/gfx/paint_vector_icon.h"
#include "ui/views/accessibility/view_accessibility.h"
#include "ui/views/border.h"
#include "ui/views/controls/focus_ring.h"
#include "ui/views/controls/label.h"
#include "ui/views/controls/menu/menu_runner.h"
#include "ui/views/controls/textfield/textfield.h"
#include "ui/views/widget/widget.h"
#include "rumba/idioma/idioma.h"

namespace rumba {
namespace {

// Las mismas medidas que las pestañas: el icono cae sobre los suyos.
constexpr int kMargen = 8;
constexpr int kIcono = 16;
// La carpeta pintada es algo mayor que un icono, y la fila algo más alta
// que una pestaña.
constexpr int kAnchoCarpeta = 19;
constexpr int kAltoCarpeta = 16;
constexpr int kAltoDeMas = 6;
constexpr int kEntre = 8;
constexpr int kFlecha = 14;
// Con menos ancho, el lateral está en iconos.
constexpr int kAnchoEstrecha = 72;
// Lo que hay que mover el ratón para que cuente como arrastre.
constexpr int kUmbralArrastre = 5;

enum Comando {
  kRenombrar,
  kNuevaPestana,
  kNuevaCarpeta,
  kDeshacer,
  kCerrar,
  kMenuColores,
  // kColor + n: el color n; kColor - 1: el que le toca.
  kColor = 100,
};

struct ColorCarpeta {
  SkColor color;
  const char16_t* es;
  const char16_t* en;
};
constexpr auto kColores = std::to_array<ColorCarpeta>({
    {SkColorSetRGB(0x4C, 0x8D, 0xF6), u"Azul", u"Blue"},
    {SkColorSetRGB(0x8B, 0x5C, 0xF6), u"Morado", u"Purple"},
    {SkColorSetRGB(0xE8, 0x5D, 0xA8), u"Rosa", u"Pink"},
    {SkColorSetRGB(0xEF, 0x5A, 0x5A), u"Rojo", u"Red"},
    {SkColorSetRGB(0xF5, 0x8A, 0x3C), u"Naranja", u"Orange"},
    {SkColorSetRGB(0xF2, 0xBE, 0x2E), u"Amarillo", u"Yellow"},
    {SkColorSetRGB(0x3C, 0xC1, 0x6E), u"Verde", u"Green"},
    {SkColorSetRGB(0x26, 0xB5, 0xB0), u"Turquesa", u"Teal"},
    {SkColorSetRGB(0x8E, 0x9A, 0xAD), u"Gris", u"Gray"},
});

// Una muestra redonda del color para el menú; la elegida, con un aro.
class Muestra : public gfx::CanvasImageSource {
 public:
  Muestra(SkColor color, bool elegida)
      : gfx::CanvasImageSource(gfx::Size(16, 16)),
        color_(color),
        elegida_(elegida) {}

  void Draw(gfx::Canvas* lienzo) override {
    cc::PaintFlags pincel;
    pincel.setAntiAlias(true);
    pincel.setColor(color_);
    lienzo->DrawCircle(gfx::PointF(8, 8), elegida_ ? 4.5f : 6.0f, pincel);
    if (elegida_) {
      pincel.setStyle(cc::PaintFlags::kStroke_Style);
      pincel.setStrokeWidth(1.6f);
      lienzo->DrawCircle(gfx::PointF(8, 8), 7.0f, pincel);
    }
  }

 private:
  const SkColor color_;
  const bool elegida_;
};

ui::ImageModel MuestraDe(SkColor color, bool elegida) {
  return ui::ImageModel::FromImageSkia(
      gfx::CanvasImageSource::MakeImageSkia<Muestra>(color, elegida));
}

// La carpeta de Arc: el fondo con su pestaña, una hoja que asoma al abrirla
// y la tapa, que se inclina hacia delante. `abierta` va de 0 a 1.
void PintarCarpeta(gfx::Canvas* lienzo,
                   const gfx::RectF& sitio,
                   SkColor color,
                   float abierta) {
  cc::PaintFlags pincel;
  pincel.setAntiAlias(true);
  const float x = sitio.x();
  const float y = sitio.y();
  const float ancho = sitio.width();
  const float alto = sitio.height();

  // Fondo y pestaña, algo más oscuros.
  pincel.setColor(color_utils::AlphaBlend(SK_ColorBLACK, color, 0.22f));
  lienzo->DrawRoundRect(gfx::RectF(x, y, ancho * 0.45f, 4), 1.5f, pincel);
  lienzo->DrawRoundRect(gfx::RectF(x, y + 2, ancho, alto - 2), 2.5f, pincel);

  // La hoja de dentro.
  if (abierta > 0) {
    pincel.setColor(SkColorSetA(SK_ColorWHITE, 0xE6 * abierta));
    lienzo->DrawRoundRect(
        gfx::RectF(x + 2, y + 4 - abierta, ancho - 4, alto - 6), 1.5f, pincel);
  }

  // La tapa: al abrir se encoge hacia abajo y se inclina.
  const gfx::ScopedCanvas guardado(lienzo);
  gfx::Transform tapa;
  tapa.Translate(x, y + alto);
  tapa.Skew(-28.0f * abierta, 0);
  tapa.Scale(1.0f, 1.0f - 0.32f * abierta);
  tapa.Translate(-x, -(y + alto));
  lienzo->Transform(tapa);
  pincel.setColor(color);
  lienzo->DrawRoundRect(gfx::RectF(x, y + 5, ancho, alto - 5), 2.5f, pincel);
  // Un brillo arriba, para que tenga volumen.
  pincel.setColor(SkColorSetA(SK_ColorWHITE, 0x38));
  lienzo->DrawRoundRect(gfx::RectF(x + 1, y + 5.5f, ancho - 2, 1.6f), 0.8f,
                        pincel);
}

// Avisa al perder el foco, que es cuando se da por bueno el nombre.
class Casilla : public views::Textfield {
  METADATA_HEADER(Casilla, views::Textfield)

 public:
  explicit Casilla(base::RepeatingClosure al_salir)
      : al_salir_(std::move(al_salir)) {}

  void OnBlur() override {
    views::Textfield::OnBlur();
    al_salir_.Run();
  }

 private:
  base::RepeatingClosure al_salir_;
};

BEGIN_METADATA(Casilla)
END_METADATA

}  // namespace

CabeceraCarpeta::CabeceraCarpeta(const std::string& id,
                                 base::WeakPtr<Delegado> delegado)
    : views::AnimationDelegateViews(this),
      id_(id),
      delegado_(std::move(delegado)) {
  nombre_ = AddChildView(std::make_unique<views::Label>());
  nombre_->SetHorizontalAlignment(gfx::ALIGN_LEFT);
  nombre_->SetAutoColorReadabilityEnabled(false);
  nombre_->SetSubpixelRenderingEnabled(false);
  nombre_->SetCanProcessEventsWithinSubtree(false);
  nombre_->GetViewAccessibility().SetIsIgnored(true);

  apertura_.SetSlideDuration(base::Milliseconds(260));
  apertura_.SetTweenType(gfx::Tween::FAST_OUT_SLOW_IN);
  apertura_.Reset(1.0);

  set_context_menu_controller(this);
  SetFocusBehavior(FocusBehavior::ACCESSIBLE_ONLY);
  views::FocusRing::Install(this);
  GetViewAccessibility().SetRole(ax::mojom::Role::kButton);
}

CabeceraCarpeta::~CabeceraCarpeta() = default;

// static
int CabeceraCarpeta::Alto() {
  return GetLayoutConstant(LayoutConstant::kVerticalTabHeight) + kAltoDeMas;
}

// static
int CabeceraCarpeta::NumeroDeColores() {
  return static_cast<int>(std::size(kColores));
}

// static
SkColor CabeceraCarpeta::ColorDe(const std::string& id, int color) {
  if (color < 0 || color >= NumeroDeColores()) {
    // Siempre el mismo para la misma carpeta, sin el gris.
    unsigned suma = 0;
    for (char c : carpetas::IdComun(id)) {
      suma = suma * 31 + static_cast<unsigned char>(c);
    }
    color = static_cast<int>(suma % (std::size(kColores) - 1));
  }
  return kColores[color].color;
}

void CabeceraCarpeta::Poner(const std::u16string& nombre,
                            bool plegada,
                            int pestanas,
                            int color) {
  if (plegada != plegada_) {
    // Si ya se ve, la tapa se abre o se cierra; si no, se queda como está.
    if (GetWidget() && GetVisible()) {
      if (plegada) {
        apertura_.Hide();
      } else {
        apertura_.Show();
      }
    } else {
      apertura_.Reset(plegada ? 0.0 : 1.0);
    }
  }
  plegada_ = plegada;
  pestanas_ = pestanas;
  color_ = color;
  nombre_->SetText(nombre);
  const std::u16string que = pestanas == 1
                                 ? idioma::Texto(u" pestaña", u" tab")
                                 : idioma::Texto(u" pestañas", u" tabs");
  GetViewAccessibility().SetName((idioma::Texto(u"Carpeta ", u"Folder ")) + nombre +
                                 u", " + base::NumberToString16(pestanas) +
                                 que);
  if (plegada) {
    GetViewAccessibility().SetIsCollapsed();
  } else {
    GetViewAccessibility().SetIsExpanded();
  }
  PonerAviso();
  SchedulePaint();
}

bool CabeceraCarpeta::Estrecha() const {
  return width() < kAnchoEstrecha;
}

void CabeceraCarpeta::PonerDestino(bool destino) {
  if (destino_ == destino) {
    return;
  }
  destino_ = destino;
  if (plegada_) {
    if (destino) {
      apertura_.Show();
    } else {
      apertura_.Hide();
    }
  }
  SchedulePaint();
}

void CabeceraCarpeta::PonerAviso() {
  if (!Estrecha()) {
    SetTooltipText(std::u16string());
    return;
  }
  std::u16string aviso(nombre_->GetText());
  if (pestanas_ > 0) {
    aviso += u" (" + base::NumberToString16(pestanas_) + u")";
  }
  SetTooltipText(aviso);
}

void CabeceraCarpeta::OnBoundsChanged(const gfx::Rect& antes) {
  if ((antes.width() < kAnchoEstrecha) != Estrecha()) {
    PonerAviso();
  }
}

void CabeceraCarpeta::EditarNombre() {
  if (casilla_ || !GetWidget() || Estrecha()) {
    return;
  }
  auto casilla = std::make_unique<Casilla>(
      base::BindRepeating(&CabeceraCarpeta::TerminarNombre,
                          weak_factory_.GetWeakPtr(), /*guardar=*/true));
  casilla->SetText(nombre_->GetText());
  casilla->set_controller(this);
  casilla->SetBorder(views::CreateEmptyBorder(gfx::Insets::VH(0, 4)));
  casilla->GetViewAccessibility().SetName(std::u16string(
      idioma::Texto(u"Nombre de la carpeta", u"Folder name")));
  casilla_ = AddChildView(std::move(casilla));
  nombre_->SetVisible(false);
  InvalidateLayout();
  casilla_->RequestFocus();
  casilla_->SelectAll(/*reversed=*/false);
}

void CabeceraCarpeta::TerminarNombre(bool guardar) {
  if (!casilla_) {
    return;
  }
  const std::u16string texto(casilla_->GetText());
  // Al quitarla pierde el foco y vuelve a llamar aquí: que ya no la
  // encuentre. Se borra fuera de su propio aviso.
  views::Textfield* casilla = std::exchange(casilla_, nullptr);
  casilla->set_controller(nullptr);
  base::SingleThreadTaskRunner::GetCurrentDefault()->DeleteSoon(
      FROM_HERE, RemoveChildViewT(casilla));
  nombre_->SetVisible(true);
  InvalidateLayout();
  SchedulePaint();
  if (guardar && delegado_) {
    delegado_->RenombrarCarpeta(id_, texto);
  }
}

void CabeceraCarpeta::Layout(PassKey) {
  const int x = kMargen + kIcono + kEntre;
  const int fin = width() - kMargen - kFlecha - kEntre / 2;
  nombre_->SetBounds(x, 0, std::max(0, fin - x), height());
  if (casilla_) {
    const int alto = std::clamp(height() - 4, 0, 24);
    casilla_->SetBounds(x - 4, (height() - alto) / 2,
                        std::max(0, width() - kMargen / 2 - x + 4), alto);
  }
}

void CabeceraCarpeta::OnPaint(gfx::Canvas* lienzo) {
  views::View::OnPaint(lienzo);
  const ui::ColorProvider* colores = GetColorProvider();
  if (!colores || height() <= 0) {
    return;
  }
  const bool activa = GetWidget() && GetWidget()->ShouldPaintAsActive();
  if (encima_ || arrastrando_) {
    cc::PaintFlags fondo;
    fondo.setAntiAlias(true);
    fondo.setColor(
        colores->GetColor(activa ? kColorTabBackgroundInactiveHoverFrameActive
                                 : kColorTabBackgroundInactiveHoverFrameInactive));
    lienzo->DrawRoundRect(
        gfx::RectF(GetLocalBounds()),
        GetLayoutConstant(LayoutConstant::kVerticalTabCornerRadius), fondo);
  }

  if (destino_) {
    const SkColor suyo = ColorDe(id_, color_);
    const float radio =
        GetLayoutConstant(LayoutConstant::kVerticalTabCornerRadius);
    gfx::RectF sitio(GetLocalBounds());
    cc::PaintFlags pincel;
    pincel.setAntiAlias(true);
    pincel.setColor(SkColorSetA(suyo, 0x4D));
    lienzo->DrawRoundRect(sitio, radio, pincel);
    sitio.Inset(1.0f);
    pincel.setStyle(cc::PaintFlags::kStroke_Style);
    pincel.setStrokeWidth(2.0f);
    pincel.setColor(suyo);
    lienzo->DrawRoundRect(sitio, radio - 1, pincel);
  }

  const SkColor color =
      colores->GetColor(activa ? kColorTabForegroundInactiveFrameActive
                               : kColorTabForegroundInactiveFrameInactive);
  const float abierta = static_cast<float>(apertura_.GetCurrentValue());
  {
    SkColor suyo = ColorDe(id_, color_);
    if (!activa) {
      suyo = color_utils::AlphaBlend(suyo, color, 0.7f);
    }
    const float x_carpeta = Estrecha()
                                ? (width() - kAnchoCarpeta) / 2.0f
                                : kMargen + (kIcono - kAnchoCarpeta) / 2.0f;
    PintarCarpeta(lienzo,
                  gfx::RectF(GetMirroredXWithWidthInView(
                                 static_cast<int>(x_carpeta), kAnchoCarpeta),
                             (height() - kAltoCarpeta) / 2.0f, kAnchoCarpeta,
                             kAltoCarpeta),
                  suyo, abierta);
  }
  if (casilla_ || Estrecha()) {
    return;
  }
  const int x_flecha = width() - kMargen - kFlecha;
  if (encima_) {
    // La flecha gira con la tapa.
    const gfx::ScopedCanvas guardado(lienzo);
    const gfx::PointF centro(
        GetMirroredXWithWidthInView(x_flecha, kFlecha) + kFlecha / 2.0f,
        height() / 2.0f);
    gfx::Transform giro;
    giro.Translate(centro.x(), centro.y());
    giro.Rotate(90.0f * abierta);
    giro.Translate(-kFlecha / 2.0f, -kFlecha / 2.0f);
    lienzo->Transform(giro);
    lienzo->DrawImageInt(
        gfx::CreateVectorIcon(kKeyboardArrowRightIcon, kFlecha, color), 0, 0);
  } else if (plegada_ && pestanas_ > 0) {
    // Cuántas pestañas guarda.
    lienzo->DrawStringRectWithFlags(
        base::NumberToString16(pestanas_),
        nombre_->font_list().DeriveWithSizeDelta(-1),
        SkColorSetA(color, SkColorGetA(color) * 2 / 3),
        GetMirroredRect(
            gfx::Rect(x_flecha - kEntre, 0, kFlecha + kEntre, height())),
        gfx::Canvas::TEXT_ALIGN_RIGHT | gfx::Canvas::NO_SUBPIXEL_RENDERING);
  }
}

void CabeceraCarpeta::AddedToWidget() {
  aviso_activa_ = GetWidget()->RegisterPaintAsActiveChangedCallback(
      base::BindRepeating(&CabeceraCarpeta::OnThemeChanged,
                          base::Unretained(this)));
}

void CabeceraCarpeta::RemovedFromWidget() {
  aviso_activa_ = {};
}

void CabeceraCarpeta::OnThemeChanged() {
  views::View::OnThemeChanged();
  if (const ui::ColorProvider* colores = GetColorProvider()) {
    nombre_->SetEnabledColor(colores->GetColor(
        GetWidget()->ShouldPaintAsActive()
            ? kColorTabForegroundInactiveFrameActive
            : kColorTabForegroundInactiveFrameInactive));
  }
  SchedulePaint();
}

void CabeceraCarpeta::OnMouseEntered(const ui::MouseEvent& evento) {
  encima_ = true;
  SchedulePaint();
}

void CabeceraCarpeta::OnMouseExited(const ui::MouseEvent& evento) {
  encima_ = false;
  SchedulePaint();
}

bool CabeceraCarpeta::OnMousePressed(const ui::MouseEvent& evento) {
  if (evento.IsOnlyLeftMouseButton()) {
    y_pulsado_ = evento.y();
    arrastrando_ = false;
    doble_clic_ = evento.GetClickCount() == 2;
  }
  return true;
}

bool CabeceraCarpeta::OnMouseDragged(const ui::MouseEvent& evento) {
  if (casilla_ || !evento.IsLeftMouseButton()) {
    return true;
  }
  if (!arrastrando_ && std::abs(evento.y() - y_pulsado_) < kUmbralArrastre) {
    return true;
  }
  arrastrando_ = true;
  if (delegado_) {
    delegado_->ArrastrarCarpeta(id_, evento.y() + y());
  }
  return true;
}

void CabeceraCarpeta::OnMouseReleased(const ui::MouseEvent& evento) {
  if (std::exchange(arrastrando_, false)) {
    SchedulePaint();
    return;
  }
  if (!evento.IsOnlyLeftMouseButton() || casilla_ ||
      !HitTestPoint(evento.location()) || !delegado_) {
    return;
  }
  // El segundo clic del doble deja la carpeta como estaba antes del primero.
  const bool editar = std::exchange(doble_clic_, false);
  base::WeakPtr<CabeceraCarpeta> esta = weak_factory_.GetWeakPtr();
  delegado_->AlternarCarpeta(id_);
  if (editar && esta) {
    EditarNombre();
  }
}

void CabeceraCarpeta::OnMouseCaptureLost() {
  arrastrando_ = false;
  SchedulePaint();
}

void CabeceraCarpeta::OnGestureEvent(ui::GestureEvent* evento) {
  if (evento->type() == ui::EventType::kGestureTap && delegado_) {
    delegado_->AlternarCarpeta(id_);
    evento->SetHandled();
  }
}

bool CabeceraCarpeta::OnKeyPressed(const ui::KeyEvent& evento) {
  if (casilla_) {
    return false;  // Lo que deja pasar la casilla no es para la carpeta.
  }
  switch (evento.key_code()) {
    case ui::VKEY_RETURN:
    case ui::VKEY_SPACE:
      if (delegado_) {
        delegado_->AlternarCarpeta(id_);
      }
      return true;
    case ui::VKEY_LEFT:
    case ui::VKEY_RIGHT:
      if (delegado_ && plegada_ == (evento.key_code() == ui::VKEY_RIGHT)) {
        delegado_->AlternarCarpeta(id_);
      }
      return true;
    case ui::VKEY_F2:
      EditarNombre();
      return true;
    default:
      return false;
  }
}

void CabeceraCarpeta::OnFocus() {
  views::View::OnFocus();
  ScrollViewToVisible();
}

bool CabeceraCarpeta::HandleKeyEvent(views::Textfield* casilla,
                                     const ui::KeyEvent& evento) {
  if (evento.type() != ui::EventType::kKeyPressed ||
      (evento.key_code() != ui::VKEY_RETURN &&
       evento.key_code() != ui::VKEY_ESCAPE)) {
    return false;
  }
  // Fuera del evento, que aún usa la casilla.
  base::SingleThreadTaskRunner::GetCurrentDefault()->PostTask(
      FROM_HERE,
      base::BindOnce(&CabeceraCarpeta::TerminarNombre,
                     weak_factory_.GetWeakPtr(),
                     /*guardar=*/evento.key_code() == ui::VKEY_RETURN));
  return true;
}

void CabeceraCarpeta::ShowContextMenuForViewImpl(
    views::View* origen,
    const gfx::Point& punto,
    ui::mojom::MenuSourceType tipo) {
  auto icono = [](const gfx::VectorIcon& icono) {
    return ui::ImageModel::FromVectorIcon(icono, ui::kColorMenuIcon, 16);
  };
  menu_colores_ = std::make_unique<ui::SimpleMenuModel>(this);
  const bool elegido = color_ >= 0 && color_ < NumeroDeColores();
  menu_colores_->AddItemWithIcon(
      kColor - 1, idioma::Texto(u"El que le toca", u"Automatic"),
      MuestraDe(ColorDe(id_, -1), !elegido));
  menu_colores_->AddSeparator(ui::NORMAL_SEPARATOR);
  for (int i = 0; i < NumeroDeColores(); ++i) {
    menu_colores_->AddItemWithIcon(kColor + i,
                                   idioma::Texto(kColores[i].es, kColores[i].en),
                                   MuestraDe(kColores[i].color, color_ == i));
  }

  menu_ = std::make_unique<ui::SimpleMenuModel>(this);
  menu_->AddItemWithIcon(
      kNuevaPestana, idioma::Texto(u"Nueva pestaña en la carpeta", u"New tab in folder"),
      icono(kAddIcon));
  menu_->AddItemWithIcon(
      kNuevaCarpeta, idioma::Texto(u"Nueva carpeta dentro", u"New folder inside"),
      icono(vector_icons::kFolderOpenIcon));
  if (!Estrecha()) {
    menu_->AddItemWithIcon(kRenombrar,
                           idioma::Texto(u"Cambiar el nombre", u"Rename"),
                           icono(vector_icons::kEditIcon));
  }
  menu_->AddSubMenuWithIcon(kMenuColores, idioma::Texto(u"Color", u"Color"),
                            menu_colores_.get(),
                            MuestraDe(ColorDe(id_, color_), false));
  menu_->AddSeparator(ui::NORMAL_SEPARATOR);
  if (pestanas_ > 0) {
    menu_->AddItemWithIcon(kDeshacer,
                           idioma::Texto(u"Deshacer la carpeta (deja las pestañas)", u"Ungroup folder (keep tabs)"),
                           icono(kTabIcon));
    menu_->AddItemWithIcon(kCerrar,
                           idioma::Texto(u"Eliminar la carpeta y sus pestañas", u"Delete folder and its tabs"),
                           icono(kDeleteIcon));
  } else {
    menu_->AddItemWithIcon(kCerrar,
                           idioma::Texto(u"Eliminar la carpeta", u"Delete folder"),
                           icono(kDeleteIcon));
  }
  menu_abierto_ = std::make_unique<views::MenuRunner>(
      menu_.get(),
      views::MenuRunner::HAS_MNEMONICS | views::MenuRunner::CONTEXT_MENU);
  menu_abierto_->RunMenuAt(GetWidget(), nullptr, gfx::Rect(punto, gfx::Size()),
                           views::MenuAnchorPosition::kTopLeft, tipo);
}

void CabeceraCarpeta::AnimationProgressed(const gfx::Animation* animacion) {
  SchedulePaint();
}

void CabeceraCarpeta::ExecuteCommand(int comando, int event_flags) {
  if (!delegado_) {
    return;
  }
  if (comando >= kColor - 1) {
    delegado_->ColorearCarpeta(id_, comando - kColor);
    return;
  }
  switch (comando) {
    case kRenombrar:
      // Cuando se haya cerrado el menú, que devuelve el foco a la página.
      base::SingleThreadTaskRunner::GetCurrentDefault()->PostTask(
          FROM_HERE, base::BindOnce(&CabeceraCarpeta::EditarNombre,
                                    weak_factory_.GetWeakPtr()));
      break;
    case kNuevaPestana:
      delegado_->NuevaPestanaEnCarpeta(id_);
      break;
    case kNuevaCarpeta:
      delegado_->NuevaCarpetaEnCarpeta(id_);
      break;
    case kDeshacer:
      delegado_->DeshacerCarpeta(id_);
      break;
    case kCerrar:
      delegado_->CerrarCarpeta(id_);
      break;
  }
}

BEGIN_METADATA(CabeceraCarpeta)
END_METADATA

}  // namespace rumba
