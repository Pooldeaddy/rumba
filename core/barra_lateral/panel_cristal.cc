#include "rumba/barra_lateral/panel_cristal.h"

#include "rumba/barra_lateral/barra_lateral.h"
#include "ui/base/metadata/metadata_impl_macros.h"
#include "ui/color/color_id.h"
#include "ui/color/color_provider.h"
#include "ui/compositor/compositor.h"
#include "ui/gfx/geometry/insets_f.h"
#include "ui/gfx/geometry/rect_f.h"
#include "ui/native_theme/native_theme.h"
#include "ui/views/border.h"
#include "ui/views/bubble/bubble_dialog_delegate_view.h"
#include "ui/views/window/non_client_view.h"

#if BUILDFLAG(IS_WIN)
#include "rumba/cristal/cristal.h"
#include "ui/views/win/hwnd_util.h"
#endif

namespace rumba {

PanelDeCristal::PanelDeCristal() = default;
PanelDeCristal::~PanelDeCristal() = default;

void PanelDeCristal::PonerCristal(views::BubbleDialogDelegate* delegado) {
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

void PanelDeCristal::OnWidgetBoundsChanged(views::Widget* widget,
                                           const gfx::Rect& sitio) {
#if BUILDFLAG(IS_WIN)
  ColocarCristal();
#endif
}

void PanelDeCristal::OnWidgetDestroying(views::Widget* widget) {
  ventana_.Reset();
#if BUILDFLAG(IS_WIN)
  cristal_.reset();
#endif
}

#if BUILDFLAG(IS_WIN)
void PanelDeCristal::ColocarCristal() {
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
  cristal_->Colocar(sitio, kRadio * escala - 0.5f);
}
#endif

BEGIN_METADATA(PanelDeCristal)
END_METADATA

}  // namespace rumba
