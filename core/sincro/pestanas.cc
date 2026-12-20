#include "rumba/sincro/pestanas.h"

#include <memory>
#include <utility>

#include "base/functional/bind.h"
#include "base/memory/raw_ptr.h"
#include "base/memory/weak_ptr.h"
#include "base/no_destructor.h"
#include "base/scoped_observation.h"
#include "base/strings/string_util.h"
#include "base/strings/utf_string_conversions.h"
#include "base/task/single_thread_task_runner.h"
#include "base/timer/timer.h"
#include "chrome/browser/browser_process.h"
#include "chrome/browser/profiles/profile.h"
#include "chrome/browser/ui/browser_window/public/browser_window_interface.h"
#include "chrome/browser/ui/browser_window/public/browser_window_interface_iterator.h"
#include "chrome/browser/ui/navigator/browser_navigator.h"
#include "chrome/browser/ui/navigator/browser_navigator_params.h"
#include "chrome/browser/ui/tabs/tab_strip_model.h"
#include "chrome/browser/ui/views/frame/browser_view.h"
#include "chrome/browser/ui/views/frame/multi_contents_view.h"
#include "content/public/browser/web_contents.h"
#include "ui/color/color_id.h"
#include "ui/gfx/geometry/insets.h"
#include "ui/views/background.h"
#include "ui/views/controls/button/md_text_button.h"
#include "ui/views/controls/label.h"
#include "ui/views/layout/box_layout.h"
#include "ui/views/style/typography.h"
#include "ui/views/view.h"
#include "ui/views/view_observer.h"
#include "ui/views/widget/widget.h"
#include "url/gurl.h"

namespace rumba::sincro::pestanas {
namespace {

constexpr int kMargen = 10;
constexpr base::TimeDelta kDura = base::Seconds(10);

bool EnEspanol() {
  return base::StartsWith(g_browser_process->GetApplicationLocale(), "es");
}

class Aviso : public views::View {
 public:
  Aviso(const std::u16string& de,
        const std::u16string& titulo,
        base::RepeatingClosure ver,
        base::RepeatingClosure cerrar) {
    auto* caja = SetLayoutManager(std::make_unique<views::BoxLayout>(
        views::BoxLayout::Orientation::kVertical, gfx::Insets::VH(12, 14), 6));
    caja->set_cross_axis_alignment(
        views::BoxLayout::CrossAxisAlignment::kStart);
    SetBackground(
        views::CreateRoundedRectBackground(ui::kColorSysTonalContainer, 14));
    auto linea = [&](const std::u16string& texto, int estilo) {
      auto* l = AddChildView(std::make_unique<views::Label>(
          texto, views::style::CONTEXT_LABEL, estilo));
      l->SetHorizontalAlignment(gfx::ALIGN_LEFT);
      l->SetElideBehavior(gfx::ELIDE_TAIL);
      l->SetMaximumWidthSingleLine(320);
    };
    linea((EnEspanol() ? u"Pestaña enviada desde " : u"Tab sent from ") + de,
          views::style::STYLE_SECONDARY);
    linea(titulo, views::style::STYLE_BODY_3_EMPHASIS);
    auto* botones = AddChildView(std::make_unique<views::View>());
    botones->SetLayoutManager(std::make_unique<views::BoxLayout>(
        views::BoxLayout::Orientation::kHorizontal, gfx::Insets(), 6));
    botones
        ->AddChildView(std::make_unique<views::MdTextButton>(
            std::move(ver), EnEspanol() ? u"Ver" : u"Show"))
        ->SetStyle(ui::ButtonStyle::kProminent);
    botones->AddChildView(std::make_unique<views::MdTextButton>(
        std::move(cerrar), EnEspanol() ? u"Luego" : u"Later"));
  }
};

class Avisador : public views::ViewObserver {
 public:
  static Avisador& Get() {
    static base::NoDestructor<Avisador> avisador;
    return *avisador;
  }

  void Mostrar(BrowserView* ventana,
               content::WebContents* web,
               const std::u16string& de,
               const std::u16string& titulo) {
    Cerrar();
    ventana_ = ventana->GetAsWeakPtr();
    web_ = web->GetWeakPtr();
    widget_ = std::make_unique<views::Widget>();
    views::Widget::InitParams params(
        views::Widget::InitParams::CLIENT_OWNS_WIDGET,
        views::Widget::InitParams::TYPE_CONTROL);
    params.name = "RumbaPestanaRecibida";
    params.parent = ventana->GetWidget()->GetNativeView();
    params.opacity = views::Widget::InitParams::WindowOpacity::kTranslucent;
    params.activatable = views::Widget::InitParams::Activatable::kNo;
    widget_->Init(std::move(params));
    aviso_ = widget_->SetContentsView(std::make_unique<Aviso>(
        de, titulo,
        base::BindRepeating(&Avisador::Ver, base::Unretained(this)),
        base::BindRepeating(&Avisador::Cerrar, base::Unretained(this))));
    observacion_.Observe(ventana->multi_contents_view());
    Colocar();
    widget_->ShowInactive();
    temporizador_.Start(
        FROM_HERE, kDura,
        base::BindOnce(&Avisador::Cerrar, base::Unretained(this)));
  }

  void Cerrar() {
    temporizador_.Stop();
    observacion_.Reset();
    aviso_ = nullptr;
    if (widget_) {
      base::SingleThreadTaskRunner::GetCurrentDefault()->DeleteSoon(
          FROM_HERE, std::move(widget_));
    }
  }

  // views::ViewObserver:
  void OnViewBoundsChanged(views::View* vista) override { Colocar(); }
  void OnViewIsDeleting(views::View* vista) override { Cerrar(); }

 private:
  void Colocar() {
    if (!widget_ || !ventana_) {
      return;
    }
    views::View* web = ventana_->multi_contents_view();
    const gfx::Rect zona = web->ConvertRectToWidget(web->GetLocalBounds());
    const gfx::Size tamano = aviso_->GetPreferredSize();
    widget_->SetBounds(gfx::Rect(zona.right() - kMargen - tamano.width(),
                                 zona.y() + kMargen, tamano.width(),
                                 tamano.height()));
  }

  void Ver() {
    if (ventana_ && web_) {
      TabStripModel* modelo = ventana_->browser()->GetTabStripModel();
      const int indice = modelo->GetIndexOfWebContents(web_.get());
      if (indice != TabStripModel::kNoTab) {
        modelo->ActivateTabAt(indice);
      }
    }
    Cerrar();
  }

  base::WeakPtr<BrowserView> ventana_;
  base::WeakPtr<content::WebContents> web_;
  std::unique_ptr<views::Widget> widget_;
  raw_ptr<Aviso> aviso_ = nullptr;
  base::OneShotTimer temporizador_;
  base::ScopedObservation<views::View, views::ViewObserver> observacion_{this};
};

}  // namespace

bool Recibir(Profile* perfil,
             const GURL& url,
             const std::string& titulo,
             const std::string& de) {
  // La ventana que se usó la última (se mira una sola vez, para abrir ahí).
  BrowserWindowInterface* ultima = nullptr;
  ForEachCurrentBrowserWindowInterfaceOrderedByActivation(
      [&](BrowserWindowInterface* navegador) {
        if (navegador->GetProfile() == perfil &&
            navegador->GetType() == BrowserWindowInterface::TYPE_NORMAL) {
          ultima = navegador;
          return false;
        }
        return true;
      });
  BrowserView* ventana =
      ultima ? BrowserView::GetBrowserViewForBrowser(ultima) : nullptr;
  if (!ventana || !ventana->GetWidget()) {
    return false;
  }
  NavigateParams params(ultima, url, ui::PAGE_TRANSITION_AUTO_TOPLEVEL);
  params.disposition = WindowOpenDisposition::kNewBackgroundTab;
  Navigate(&params);
  if (params.navigated_or_inserted_contents) {
    Avisador::Get().Mostrar(
        ventana, params.navigated_or_inserted_contents,
        base::UTF8ToUTF16(de),
        base::UTF8ToUTF16(titulo.empty() ? url.host() : titulo));
  }
  return true;
}

}  // namespace rumba::sincro::pestanas
