#include "rumba/concentracion/pildora.h"

#include <memory>

#include "base/functional/bind.h"
#include "base/memory/raw_ptr.h"
#include "base/memory/weak_ptr.h"
#include "base/scoped_observation.h"
#include "base/task/single_thread_task_runner.h"
#include "base/timer/timer.h"
#include "chrome/browser/browser_process.h"
#include "chrome/browser/profiles/profile.h"
#include "components/prefs/pref_change_registrar.h"
#include "components/prefs/pref_service.h"
#include "chrome/browser/ui/browser_window/public/browser_window_interface.h"
#include "chrome/browser/ui/browser_window/public/browser_window_interface_iterator.h"
#include "chrome/browser/ui/tabs/vertical_tab_strip_state_controller.h"
#include "chrome/browser/ui/views/frame/browser_view.h"
#include "chrome/browser/ui/views/frame/multi_contents_view.h"
#include "rumba/barra_lateral/iconos.h"
#include "rumba/concentracion/concentracion.h"
#include "ui/base/models/image_model.h"
#include "ui/views/controls/image_view.h"
#include "ui/base/class_property.h"
#include "ui/base/l10n/l10n_util.h"
#include "ui/color/color_id.h"
#include "ui/gfx/geometry/insets.h"
#include "ui/views/background.h"
#include "ui/views/controls/button/image_button.h"
#include "ui/views/controls/button/image_button_factory.h"
#include "ui/views/controls/label.h"
#include "ui/views/layout/box_layout.h"
#include "ui/views/style/typography.h"
#include "ui/views/view.h"
#include "ui/views/view_observer.h"
#include "ui/views/widget/widget.h"
#include "ui/views/widget/widget_delegate.h"
#include "components/vector_icons/vector_icons.h"

namespace rumba::concentracion {
namespace {

constexpr int kArriba = 10;

bool EnEspanol() {
  return base::StartsWith(g_browser_process->GetApplicationLocale(), "es");
}

// Lo que se ve: ◎ 24:13 · sin lateral ni distracciones ✕
class Pildora : public views::View {
 public:
  explicit Pildora(PrefService* prefs) : prefs_(prefs) {
    auto* caja = SetLayoutManager(std::make_unique<views::BoxLayout>(
        views::BoxLayout::Orientation::kHorizontal, gfx::Insets::TLBR(4, 14, 4, 6),
        8));
    caja->set_cross_axis_alignment(
        views::BoxLayout::CrossAxisAlignment::kCenter);
    SetBackground(views::CreateRoundedRectBackground(
        ui::kColorSysTonalContainer, 16));
    auto* diana = AddChildView(std::make_unique<views::ImageView>(
        ui::ImageModel::FromVectorIcon(kIconoDiana, ui::kColorSysOnTonalContainer,
                                       16)));
    diana->SetCanProcessEventsWithinSubtree(false);
    tiempo_ = AddChildView(std::make_unique<views::Label>(
        TextoQuedan(prefs_), views::style::CONTEXT_LABEL,
        views::style::STYLE_BODY_3_EMPHASIS));
    AddChildView(std::make_unique<views::Label>(
        EnEspanol() ? u"sin lateral ni distracciones"
                    : u"no sidebar, no distractions",
        views::style::CONTEXT_LABEL, views::style::STYLE_SECONDARY));
    auto cerrar = views::CreateVectorImageButtonWithNativeTheme(
        base::BindRepeating(&Terminar, base::Unretained(prefs_)),
        vector_icons::kCloseIcon, 14);
    cerrar->SetTooltipText(EnEspanol() ? u"Dejar de concentrarme"
                                       : u"Stop focusing");
    AddChildView(std::move(cerrar));
    temporizador_.Start(FROM_HERE, base::Seconds(1),
                        base::BindRepeating(&Pildora::Actualizar,
                                            base::Unretained(this)));
  }

 private:
  // Al acabar el tiempo se quita la preferencia, y con ella la píldora.
  void Actualizar() {
    if (!Activa(prefs_)) {
      temporizador_.Stop();
      Terminar(prefs_);
      return;
    }
    tiempo_->SetText(TextoQuedan(prefs_));
  }

  raw_ptr<PrefService> prefs_;
  raw_ptr<views::Label> tiempo_ = nullptr;
  base::RepeatingTimer temporizador_;
};

// Una por ventana mientras dura: la píldora y el lateral oculto.
class Vigia : public views::ViewObserver {
 public:
  explicit Vigia(BrowserView* ventana)
      : ventana_(ventana), prefs_(ventana->browser()->GetProfile()->GetPrefs()) {
    if (auto* lateral = tabs::VerticalTabStripStateController::From(
            ventana_->browser())) {
      if (!lateral->RumbaOculto()) {
        lateral->RumbaAlternarOculto();
        ocultado_ = true;
        prefs_->SetBoolean(kPrefOculto, true);
      }
    }
    widget_ = std::make_unique<views::Widget>();
    views::Widget::InitParams params(
        views::Widget::InitParams::CLIENT_OWNS_WIDGET,
        views::Widget::InitParams::TYPE_CONTROL);
    params.name = "RumbaConcentracion";
    params.parent = ventana_->GetWidget()->GetNativeView();
    params.opacity = views::Widget::InitParams::WindowOpacity::kTranslucent;
    params.activatable = views::Widget::InitParams::Activatable::kNo;
    widget_->Init(std::move(params));
    pildora_ = widget_->SetContentsView(std::make_unique<Pildora>(prefs_));
    observacion_.Observe(ventana_->multi_contents_view());
    Colocar();
    widget_->ShowInactive();
    cambios_.Init(prefs_);
    cambios_.Add(kPrefFin, base::BindRepeating(&Vigia::AlCambiarEstado,
                                               weak_factory_.GetWeakPtr()));
  }

  ~Vigia() override {
    if (ocultado_) {
      prefs_->ClearPref(kPrefOculto);
      if (auto* lateral = tabs::VerticalTabStripStateController::From(
              ventana_->browser());
          lateral && lateral->RumbaOculto()) {
        lateral->RumbaAlternarOculto();
      }
    }
  }

  // views::ViewObserver:
  void OnViewBoundsChanged(views::View* vista) override { Colocar(); }
  void OnViewIsDeleting(views::View* vista) override {
    // Se cierra la ventana: no queda lateral que devolver.
    // (kPrefOculto se queda: AlAbrirVentana() lo devolverá la próxima vez.)
    observacion_.Reset();
    widget_.reset();
    ocultado_ = false;
  }

 private:
  void Colocar() {
    if (!widget_) {
      return;
    }
    views::View* web = ventana_->multi_contents_view();
    const gfx::Rect zona = web->ConvertRectToWidget(web->GetLocalBounds());
    const gfx::Size tamano = pildora_->GetPreferredSize();
    widget_->SetBounds(gfx::Rect(zona.x() + (zona.width() - tamano.width()) / 2,
                                 zona.y() + kArriba, tamano.width(),
                                 tamano.height()));
  }

  void AlCambiarEstado();

  raw_ptr<BrowserView> ventana_;
  raw_ptr<PrefService> prefs_;
  PrefChangeRegistrar cambios_;
  std::unique_ptr<views::Widget> widget_;
  raw_ptr<Pildora> pildora_ = nullptr;
  bool ocultado_ = false;
  base::ScopedObservation<views::View, views::ViewObserver> observacion_{this};
  base::WeakPtrFactory<Vigia> weak_factory_{this};
};

}  // namespace
}  // namespace rumba::concentracion

DEFINE_UI_CLASS_PROPERTY_TYPE(rumba::concentracion::Vigia*)
DEFINE_OWNED_UI_CLASS_PROPERTY_KEY(rumba::concentracion::Vigia,
                                   kRumbaVigiaConcentracion)

namespace rumba::concentracion {
namespace {

void Vigia::AlCambiarEstado() {
  if (Activa(prefs_)) {
    return;
  }
  // Se borra después: ahora se está avisando de la preferencia.
  base::SingleThreadTaskRunner::GetCurrentDefault()->PostTask(
      FROM_HERE, base::BindOnce(
                     [](base::WeakPtr<BrowserView> ventana) {
                       if (ventana &&
                           !Activa(ventana->browser()->GetProfile()->GetPrefs())) {
                         ventana->ClearProperty(kRumbaVigiaConcentracion);
                       }
                     },
                     ventana_->GetAsWeakPtr()));
}

}  // namespace

void EmpezarEnVentanas(BrowserWindowInterface* actual,
                       base::TimeDelta duracion) {
  Profile* perfil = actual->GetProfile();
  Empezar(perfil->GetPrefs(), duracion);
  for (BrowserWindowInterface* navegador : GetAllBrowserWindowInterfaces()) {
    if (navegador->GetProfile() != perfil) {
      continue;
    }
    BrowserView* ventana = BrowserView::GetBrowserViewForBrowser(navegador);
    if (ventana && ventana->GetWidget() &&
        !ventana->GetProperty(kRumbaVigiaConcentracion)) {
      ventana->SetProperty(kRumbaVigiaConcentracion,
                           std::make_unique<Vigia>(ventana));
    }
  }
}

}  // namespace rumba::concentracion
