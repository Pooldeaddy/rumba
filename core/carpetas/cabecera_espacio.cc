#include "rumba/carpetas/cabecera_espacio.h"

#include <utility>

#include "cc/paint/paint_flags.h"
#include "chrome/browser/ui/color/chrome_color_id.h"
#include "chrome/browser/ui/layout_constants.h"
#include "chrome/browser/ui/tabs/tab_strip_model.h"
#include "rumba/carpetas/carpetas.h"
#include "rumba/carpetas/menu_lateral.h"
#include "rumba/carpetas/ordenar.h"
#include "ui/accessibility/ax_enums.mojom.h"
#include "ui/base/cursor/cursor.h"
#include "ui/base/cursor/mojom/cursor_type.mojom-shared.h"
#include "ui/base/metadata/metadata_impl_macros.h"
#include "ui/base/mojom/menu_source_type.mojom.h"
#include "ui/color/color_provider.h"
#include "ui/events/event.h"
#include "ui/gfx/canvas.h"
#include "ui/gfx/font_list.h"
#include "ui/gfx/geometry/rect.h"
#include "ui/gfx/geometry/rect_f.h"
#include "ui/gfx/text_constants.h"
#include "ui/gfx/text_elider.h"
#include "ui/gfx/text_utils.h"
#include "ui/views/accessibility/view_accessibility.h"
#include "ui/views/controls/menu/menu_runner.h"
#include "ui/views/style/typography.h"
#include "ui/views/style/typography_provider.h"
#include "ui/views/widget/widget.h"
#include "rumba/idioma/idioma.h"

namespace rumba {
namespace {

constexpr int kMargen = 8;

const gfx::FontList& Letra() {
  return views::TypographyProvider::Get().GetFont(
      views::style::CONTEXT_LABEL, views::style::STYLE_BODY_5);
}

// El color de las pestañas sin activar, más suave.
SkColor Color(const views::View* vista, int parte) {
  const ui::ColorProvider* colores = vista->GetColorProvider();
  if (!colores) {
    return SK_ColorTRANSPARENT;
  }
  const bool activa =
      vista->GetWidget() && vista->GetWidget()->ShouldPaintAsActive();
  const SkColor color =
      colores->GetColor(activa ? kColorTabForegroundInactiveFrameActive
                               : kColorTabForegroundInactiveFrameInactive);
  return SkColorSetA(color, SkColorGetA(color) * parte / 100);
}

std::u16string TextoLimpiar() {
  return idioma::Texto(u"Limpiar", u"Clear");
}

}  // namespace

CabeceraEspacio::CabeceraEspacio(TabStripModel* modelo) : modelo_(modelo) {
  set_context_menu_controller(this);
  SetFocusBehavior(FocusBehavior::ACCESSIBLE_ONLY);
  GetViewAccessibility().SetRole(ax::mojom::Role::kButton);
}

CabeceraEspacio::~CabeceraEspacio() = default;

void CabeceraEspacio::Poner(const std::u16string& nombre) {
  nombre_ = !nombre.empty()         ? nombre
                                    : std::u16string(idioma::Texto(
                                          u"Espacio sin nombre",
                                          u"Unnamed space"));
  GetViewAccessibility().SetName(
      (idioma::Texto(u"Espacio ", u"Space ")) + nombre_);
  SchedulePaint();
}

void CabeceraEspacio::Avisar(const std::u16string& aviso) {
  if (aviso_ != aviso) {
    aviso_ = aviso;
    SchedulePaint();
  }
}

void CabeceraEspacio::OnPaint(gfx::Canvas* lienzo) {
  views::View::OnPaint(lienzo);
  const bool con_aviso = !aviso_.empty();
  if ((encima_ || con_aviso) && GetColorProvider()) {
    cc::PaintFlags fondo;
    fondo.setAntiAlias(true);
    fondo.setColor(GetColorProvider()->GetColor(
        kColorTabBackgroundInactiveHoverFrameActive));
    lienzo->DrawRoundRect(
        gfx::RectF(GetLocalBounds()),
        GetLayoutConstant(LayoutConstant::kVerticalTabCornerRadius), fondo);
  }
  gfx::Rect sitio = GetLocalBounds();
  sitio.Inset(gfx::Insets::VH(0, kMargen));
  lienzo->DrawStringRectWithFlags(
      gfx::ElideText(con_aviso ? aviso_ : nombre_, Letra(), sitio.width(),
                     gfx::ELIDE_TAIL),
      Letra(), Color(this, con_aviso ? 100 : 70), sitio,
      gfx::Canvas::TEXT_ALIGN_LEFT | gfx::Canvas::NO_SUBPIXEL_RENDERING);
}

void CabeceraEspacio::OnMouseEntered(const ui::MouseEvent& evento) {
  encima_ = true;
  SchedulePaint();
}

void CabeceraEspacio::OnMouseExited(const ui::MouseEvent& evento) {
  encima_ = false;
  SchedulePaint();
}

bool CabeceraEspacio::OnMousePressed(const ui::MouseEvent& evento) {
  return true;
}

void CabeceraEspacio::OnMouseReleased(const ui::MouseEvent& evento) {
  if (evento.IsOnlyLeftMouseButton() && HitTestPoint(evento.location())) {
    ShowContextMenu(GetBoundsInScreen().bottom_left(),
                    ui::mojom::MenuSourceType::kMouse);
  }
}

void CabeceraEspacio::ShowContextMenuForViewImpl(
    views::View* origen,
    const gfx::Point& punto,
    ui::mojom::MenuSourceType tipo) {
  menu_abierto_.reset();
  menu_ = MenuLateral::Crear(modelo_);
  if (!menu_) {
    return;
  }
  menu_abierto_ = std::make_unique<views::MenuRunner>(
      menu_.get(),
      views::MenuRunner::HAS_MNEMONICS | views::MenuRunner::CONTEXT_MENU);
  menu_abierto_->RunMenuAt(GetWidget(), nullptr, gfx::Rect(punto, gfx::Size()),
                           views::MenuAnchorPosition::kTopLeft, tipo);
}

BEGIN_METADATA(CabeceraEspacio)
END_METADATA

LineaEspacio::LineaEspacio(
    base::RepeatingClosure limpiar,
    base::RepeatingClosure ordenar,
    base::RepeatingCallback<std::u16string()> texto_orden)
    : limpiar_(std::move(limpiar)),
      ordenar_(std::move(ordenar)),
      texto_orden_(std::move(texto_orden)) {
  if (ordenar_) {
    aviso_orden_ = carpetas::AlCambiarOrden(base::BindRepeating(
        &LineaEspacio::SchedulePaint, base::Unretained(this)));
  }
  if (limpiar_) {
    SetTooltipText(idioma::Texto(u"Archivar las pestañas sin fijar", u"Archive unpinned tabs"));
    GetViewAccessibility().SetRole(ax::mojom::Role::kButton);
    GetViewAccessibility().SetName(TextoLimpiar());
  }
}

LineaEspacio::~LineaEspacio() = default;

bool LineaEspacio::Estrecha() const {
  return width() < 72;
}

void LineaEspacio::OnBoundsChanged(const gfx::Rect& antes) {
  // En iconos es solo una raya.
  SetTooltipText(limpiar_ && !Estrecha()
                     ? idioma::Texto(u"Archivar las pestañas sin fijar",
                                     u"Archive unpinned tabs")
                     : std::u16string());
}

gfx::Rect LineaEspacio::SitioDelTexto() const {
  const int ancho = gfx::GetStringWidth(TextoLimpiar(), Letra());
  return gfx::Rect(width() - kMargen - ancho, 0, ancho, height());
}

gfx::Rect LineaEspacio::SitioOrdenar() const {
  if (!ordenar_) {
    return gfx::Rect();
  }
  const int ancho = gfx::GetStringWidth(texto_orden_.Run(), Letra());
  const int fin = limpiar_ ? SitioDelTexto().x() - 2 * kMargen
                           : width() - kMargen;
  return gfx::Rect(fin - ancho, 0, ancho, height());
}

int LineaEspacio::Encima(const gfx::Point& punto) const {
  if (!GetEnabled() || Estrecha()) {
    return 0;
  }
  if (limpiar_ && GetMirroredRect(SitioDelTexto()).Contains(punto)) {
    return 1;
  }
  if (ordenar_ && GetMirroredRect(SitioOrdenar()).Contains(punto)) {
    return 2;
  }
  return 0;
}

void LineaEspacio::OnPaint(gfx::Canvas* lienzo) {
  views::View::OnPaint(lienzo);
  int fin = width() - kMargen;
  if (limpiar_ && GetEnabled() && !Estrecha()) {
    fin = SitioDelTexto().x() - kMargen;
    lienzo->DrawStringRectWithFlags(
        TextoLimpiar(), Letra(), Color(this, encima_ == 1 ? 90 : 50),
        GetMirroredRect(SitioDelTexto()),
        gfx::Canvas::TEXT_ALIGN_CENTER | gfx::Canvas::NO_SUBPIXEL_RENDERING);
  }
  if (ordenar_ && GetEnabled() && !Estrecha()) {
    fin = SitioOrdenar().x() - kMargen;
    lienzo->DrawStringRectWithFlags(
        texto_orden_.Run(), Letra(), Color(this, encima_ == 2 ? 90 : 50),
        GetMirroredRect(SitioOrdenar()),
        gfx::Canvas::TEXT_ALIGN_CENTER | gfx::Canvas::NO_SUBPIXEL_RENDERING);
  }
  lienzo->FillRect(GetMirroredRect(gfx::Rect(kMargen, height() / 2,
                                             fin - kMargen, 1)),
                   Color(this, 25));
}

void LineaEspacio::OnMouseEntered(const ui::MouseEvent& evento) {
  OnMouseMoved(evento);
}

void LineaEspacio::OnMouseMoved(const ui::MouseEvent& evento) {
  const int encima = Encima(evento.location());
  if (encima == encima_) {
    return;
  }
  encima_ = encima;
  SetTooltipText(
      encima == 2
          ? (idioma::Texto(u"Repartir las pestañas del día en carpetas, con la IA de "
                  u"este equipo", u"Sort today's tabs into folders, with this device's AI"))
          : (idioma::Texto(u"Archivar las pestañas sin fijar", u"Archive unpinned tabs")));
  SchedulePaint();
}

void LineaEspacio::OnMouseExited(const ui::MouseEvent& evento) {
  encima_ = 0;
  SchedulePaint();
}

bool LineaEspacio::OnMousePressed(const ui::MouseEvent& evento) {
  return evento.IsOnlyLeftMouseButton() && Encima(evento.location()) != 0;
}

void LineaEspacio::OnMouseReleased(const ui::MouseEvent& evento) {
  if (!evento.IsOnlyLeftMouseButton()) {
    return;
  }
  switch (Encima(evento.location())) {
    case 1:
      limpiar_.Run();
      break;
    case 2:
      ordenar_.Run();
      break;
  }
}

ui::Cursor LineaEspacio::GetCursor(const ui::MouseEvent& evento) {
  return Encima(evento.location()) != 0 ? ui::mojom::CursorType::kHand
                                        : ui::Cursor();
}

BEGIN_METADATA(LineaEspacio)
END_METADATA

}  // namespace rumba
