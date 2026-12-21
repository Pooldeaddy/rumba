#include "rumba/barra_lateral/indicador_carga.h"

#include <memory>
#include <utility>

#include "base/functional/bind.h"
#include "base/numerics/safe_conversions.h"
#include "base/time/time.h"
#include "ui/base/metadata/metadata_impl_macros.h"
#include "ui/color/color_id.h"
#include "ui/color/color_provider.h"
#include "ui/compositor/layer.h"
#include "ui/compositor/layer_animation_element.h"
#include "ui/compositor/layer_animation_sequence.h"
#include "ui/compositor/layer_animator.h"
#include "ui/compositor/scoped_layer_animation_settings.h"
#include "ui/gfx/animation/animation.h"
#include "ui/gfx/animation/tween.h"
#include "ui/gfx/geometry/rounded_corners_f.h"
#include "ui/gfx/geometry/transform.h"
#include "ui/views/accessibility/view_accessibility.h"
#include "ui/views/background.h"
#include "ui/views/view_class_properties.h"

namespace rumba {
namespace {

constexpr base::TimeDelta kEspera = base::Milliseconds(120);
constexpr base::TimeDelta kFundido = base::Milliseconds(220);
// De un lado a otro.
constexpr base::TimeDelta kViaje = base::Milliseconds(1000);
// Lo que ocupa el trazo en el centro; en los extremos, encogido.
constexpr float kParte = 0.30f;
constexpr float kEncogido = 0.45f;

}  // namespace

IndicadorCarga::IndicadorCarga() {
  SetCanProcessEventsWithinSubtree(false);
  SetProperty(views::kViewIgnoredByLayoutKey, true);
  GetViewAccessibility().SetIsIgnored(true);
  SetPaintToLayer(ui::LAYER_NOT_DRAWN);
  layer()->SetMasksToBounds(true);
  layer()->SetOpacity(0);
  trazo_ = AddChildView(std::make_unique<views::View>());
  trazo_->SetBackground(views::CreateSolidBackground(ui::kColorSysPrimary));
  trazo_->SetPaintToLayer();
  trazo_->layer()->SetRoundedCornerRadius(gfx::RoundedCornersF(kAlto / 2.f));
}

IndicadorCarga::~IndicadorCarga() = default;

// static
gfx::Rect IndicadorCarga::Sitio(const gfx::Rect& direccion) {
  gfx::Rect sitio = direccion;
  sitio.Inset(gfx::Insets::VH(0, direccion.height() / 2));
  sitio.set_y(direccion.bottom() - kAlto);
  sitio.set_height(kAlto);
  return sitio;
}

void IndicadorCarga::SetCargando(bool cargando, bool ya) {
  if (cargando_ == cargando && !ya) {
    return;
  }
  cargando_ = cargando;
  if (!cargando) {
    espera_.Stop();
    if (ya || !gfx::Animation::ShouldRenderRichAnimation()) {
      Parar();
      return;
    }
    ui::ScopedLayerAnimationSettings fundido(layer()->GetAnimator());
    fundido.SetTransitionDuration(kFundido);
    fundido.SetPreemptionStrategy(
        ui::LayerAnimator::IMMEDIATELY_ANIMATE_TO_NEW_TARGET);
    layer()->SetOpacity(0);
    // Cuando ya no se ve, se para el movimiento.
    espera_.Start(FROM_HERE, kFundido,
                  base::BindOnce(&IndicadorCarga::Parar,
                                 base::Unretained(this)));
    return;
  }
  if (ya) {
    Mostrar();
    return;
  }
  espera_.Start(
      FROM_HERE, kEspera,
      base::BindOnce(&IndicadorCarga::Mostrar, base::Unretained(this)));
}

void IndicadorCarga::Mostrar() {
  espera_.Stop();
  Mover();
  ui::ScopedLayerAnimationSettings fundido(layer()->GetAnimator());
  fundido.SetTransitionDuration(
      gfx::Animation::ShouldRenderRichAnimation() ? kFundido
                                                  : base::TimeDelta());
  fundido.SetPreemptionStrategy(
      ui::LayerAnimator::IMMEDIATELY_ANIMATE_TO_NEW_TARGET);
  layer()->SetOpacity(1);
}

void IndicadorCarga::Mover() {
  trazo_->layer()->GetAnimator()->AbortAllAnimations();
  const int largo = base::ClampRound(width() * kParte);
  trazo_->SetBounds(0, 0, largo, height());
  const auto en = [largo](float x, float escala) {
    gfx::Transform sitio;
    sitio.Translate(x + largo * (1 - escala) / 2, 0);
    sitio.Scale(escala, 1);
    return sitio;
  };
  const float centro = (width() - largo) / 2.f;
  if (!gfx::Animation::ShouldRenderRichAnimation() || width() <= 0) {
    // Sin animaciones en el sistema: quieto en el centro.
    trazo_->layer()->SetTransform(en(centro, 1));
    return;
  }
  const gfx::Transform izquierda = en(-largo * (1 - kEncogido) / 2, kEncogido);
  const gfx::Transform derecha =
      en(width() - largo + largo * (1 - kEncogido) / 2, kEncogido);
  trazo_->layer()->SetTransform(izquierda);

  auto secuencia = std::make_unique<ui::LayerAnimationSequence>();
  const auto paso = [&secuencia](const gfx::Transform& hasta,
                                 gfx::Tween::Type curva) {
    auto elemento =
        ui::LayerAnimationElement::CreateTransformElement(hasta, kViaje / 2);
    elemento->set_tween_type(curva);
    secuencia->AddElement(std::move(elemento));
  };
  paso(en(centro, 1), gfx::Tween::EASE_IN);
  paso(derecha, gfx::Tween::EASE_OUT);
  paso(en(centro, 1), gfx::Tween::EASE_IN);
  paso(izquierda, gfx::Tween::EASE_OUT);
  secuencia->set_is_repeating(true);
  trazo_->layer()->GetAnimator()->StartAnimation(secuencia.release());
}

void IndicadorCarga::Parar() {
  layer()->GetAnimator()->AbortAllAnimations();
  layer()->SetOpacity(0);
  trazo_->layer()->GetAnimator()->AbortAllAnimations();
}

void IndicadorCarga::OnBoundsChanged(const gfx::Rect& antes) {
  if (antes.size() != size() && cargando_ && !espera_.IsRunning()) {
    Mover();
  }
}

void IndicadorCarga::OnThemeChanged() {
  views::View::OnThemeChanged();
  trazo_->SchedulePaint();
}

BEGIN_METADATA(IndicadorCarga)
END_METADATA

}  // namespace rumba
