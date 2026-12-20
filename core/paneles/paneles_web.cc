#include "rumba/paneles/paneles_web.h"

#include <utility>
#include <vector>

#include "base/functional/bind.h"
#include "base/strings/string_util.h"
#include "base/strings/utf_string_conversions.h"
#include "chrome/browser/browser_process.h"
#include "chrome/browser/favicon/favicon_service_factory.h"
#include "chrome/browser/profiles/profile.h"
#include "chrome/browser/ui/browser_window/public/browser_window_interface.h"
#include "chrome/browser/ui/navigator/browser_navigator.h"
#include "chrome/browser/ui/navigator/browser_navigator_params.h"
#include "chrome/browser/ui/tabs/tab_strip_model.h"
#include "chrome/browser/ui/views/frame/browser_view.h"
#include "chrome/browser/ui/views/frame/multi_contents_view.h"
#include "components/favicon/core/favicon_service.h"
#include "components/favicon_base/favicon_types.h"
#include "components/keyed_service/core/service_access_type.h"
#include "components/prefs/pref_service.h"
#include "components/vector_icons/vector_icons.h"
#include "content/public/browser/web_contents.h"
#include "rumba/barra_lateral/iconos.h"
#include "rumba/paneles/paneles.h"
#include "ui/base/metadata/metadata_impl_macros.h"
#include "ui/base/models/image_model.h"
#include "ui/base/mojom/menu_source_type.mojom.h"
#include "ui/base/mojom/window_open_disposition.mojom.h"
#include "ui/color/color_id.h"
#include "ui/gfx/geometry/insets.h"
#include "ui/menus/simple_menu_model.h"
#include "ui/views/accessibility/view_accessibility.h"
#include "ui/views/background.h"
#include "ui/views/border.h"
#include "ui/views/context_menu_controller.h"
#include "ui/views/controls/button/image_button.h"
#include "ui/views/controls/button/image_button_factory.h"
#include "ui/views/controls/label.h"
#include "ui/views/controls/menu/menu_runner.h"
#include "ui/views/controls/webview/webview.h"
#include "ui/views/layout/box_layout.h"
#include "ui/views/layout/flex_layout.h"
#include "ui/views/style/typography.h"
#include "ui/views/view_class_properties.h"
#include "ui/views/widget/widget.h"

namespace rumba {
namespace {

constexpr int kAncho = 420;
constexpr int kMargen = 8;
constexpr int kIcono = 18;

bool EnEspanol() {
  return base::StartsWith(g_browser_process->GetApplicationLocale(), "es");
}

std::u16string Texto(const char* es, const char* en) {
  return base::UTF8ToUTF16(EnEspanol() ? es : en);
}

std::u16string Nombre(const paneles::Panel& panel) {
  return base::UTF8ToUTF16(panel.nombre.empty() ? panel.url.host()
                                                : panel.nombre);
}

// El botón de un panel: el icono de la web; clic derecho, «Quitar el panel».
class Boton : public views::ImageButton, public views::ContextMenuController {
  METADATA_HEADER(Boton, views::ImageButton)

 public:
  Boton(PressedCallback pulsar, base::RepeatingClosure quitar)
      : views::ImageButton(std::move(pulsar)), quitar_(std::move(quitar)) {
    SetPreferredSize(gfx::Size(30, 30));
    SetImageHorizontalAlignment(views::ImageButton::ALIGN_CENTER);
    SetImageVerticalAlignment(views::ImageButton::ALIGN_MIDDLE);
    set_context_menu_controller(this);
  }

 private:
  // views::ContextMenuController:
  void ShowContextMenuForViewImpl(
      views::View* fuente,
      const gfx::Point& punto,
      ui::mojom::MenuSourceType tipo) override {
    class Delegado : public ui::SimpleMenuModel::Delegate {
     public:
      explicit Delegado(base::RepeatingClosure quitar)
          : quitar_(std::move(quitar)) {}
      void ExecuteCommand(int id, int flags) override { quitar_.Run(); }

     private:
      base::RepeatingClosure quitar_;
    };
    delegado_ = std::make_unique<Delegado>(quitar_);
    menu_ = std::make_unique<ui::SimpleMenuModel>(delegado_.get());
    menu_->AddItem(0, Texto("Quitar el panel", "Remove panel"));
    runner_ = std::make_unique<views::MenuRunner>(
        menu_.get(), views::MenuRunner::CONTEXT_MENU);
    runner_->RunMenuAt(GetWidget(), nullptr, gfx::Rect(punto, gfx::Size()),
                       views::MenuAnchorPosition::kTopLeft, tipo);
  }

  base::RepeatingClosure quitar_;
  std::unique_ptr<ui::SimpleMenuModel::Delegate> delegado_;
  std::unique_ptr<ui::SimpleMenuModel> menu_;
  std::unique_ptr<views::MenuRunner> runner_;
};

BEGIN_METADATA(Boton)
END_METADATA

// El panel abierto: cabecera (nombre, abrir en pestaña, cerrar) y la web.
class Contenido : public views::View {
  METADATA_HEADER(Contenido, views::View)

 public:
  Contenido(const std::u16string& nombre,
            content::WebContents* web,
            base::RepeatingClosure en_pestana,
            base::RepeatingClosure cerrar) {
    SetLayoutManager(std::make_unique<views::FlexLayout>())
        ->SetOrientation(views::LayoutOrientation::kVertical);
    SetBackground(views::CreateRoundedRectBackground(ui::kColorSysSurface, 12));
    SetBorder(views::CreateRoundedRectBorder(1, 12, ui::kColorSysDivider));

    auto* cabecera = AddChildView(std::make_unique<views::View>());
    auto* fila = cabecera->SetLayoutManager(std::make_unique<views::BoxLayout>(
        views::BoxLayout::Orientation::kHorizontal,
        gfx::Insets::TLBR(6, 14, 6, 6), 2));
    fila->set_cross_axis_alignment(
        views::BoxLayout::CrossAxisAlignment::kCenter);
    auto* titulo = cabecera->AddChildView(std::make_unique<views::Label>(
        nombre, views::style::CONTEXT_LABEL,
        views::style::STYLE_BODY_3_EMPHASIS));
    titulo->SetHorizontalAlignment(gfx::ALIGN_LEFT);
    titulo->SetElideBehavior(gfx::ELIDE_TAIL);
    fila->SetFlexForView(titulo, 1);
    auto* pestana = cabecera->AddChildView(
        views::CreateVectorImageButtonWithNativeTheme(
            std::move(en_pestana), vector_icons::kOpenInNewFlippableIcon, 16));
    pestana->SetTooltipText(Texto("Abrir en una pestaña", "Open in a tab"));
    auto* x = cabecera->AddChildView(
        views::CreateVectorImageButtonWithNativeTheme(std::move(cerrar),
                                                      kIconoCerrar, 16));
    x->SetTooltipText(Texto("Cerrar el panel", "Close panel"));

    web_view_ = AddChildView(std::make_unique<views::WebView>(
        web->GetBrowserContext()));
    web_view_->SetProperty(
        views::kFlexBehaviorKey,
        views::FlexSpecification(views::MinimumFlexSizeRule::kScaleToZero,
                                 views::MaximumFlexSizeRule::kUnbounded));
    web_view_->SetProperty(views::kMarginsKey, gfx::Insets::TLBR(0, 1, 1, 1));
    web_view_->SetWebContents(web);
  }

  ~Contenido() override {
    // La web sigue viva en PanelesWeb.
    web_view_->SetWebContents(nullptr);
  }

  void Enfocar() { web_view_->RequestFocus(); }

 private:
  raw_ptr<views::WebView> web_view_ = nullptr;
};

BEGIN_METADATA(Contenido)
END_METADATA

}  // namespace

PanelesWeb::PanelesWeb(BrowserWindowInterface* browser) : browser_(browser) {
  auto* fila = SetLayoutManager(std::make_unique<views::BoxLayout>(
      views::BoxLayout::Orientation::kHorizontal, gfx::Insets::VH(0, 10), 4));
  fila->set_main_axis_alignment(views::BoxLayout::MainAxisAlignment::kCenter);
  SetProperty(views::kMarginsKey, gfx::Insets::TLBR(0, 0, 6, 0));
  GetViewAccessibility().SetRole(ax::mojom::Role::kToolbar);
  GetViewAccessibility().SetName(Texto("Paneles web", "Web panels"));
  cambios_.Init(browser_->GetProfile()->GetPrefs());
  cambios_.Add(paneles::kPref, base::BindRepeating(&PanelesWeb::Rehacer,
                                                    base::Unretained(this)));
  Rehacer();
}

PanelesWeb::~PanelesWeb() {
  panel_.reset();
  for (auto& [url, web] : webs_) {
    web->SetDelegate(nullptr);
  }
}

void PanelesWeb::PonerPlegado(bool plegado) {
  plegado_ = plegado;
  SetVisible(!plegado_ && !children().empty());
}

void PanelesWeb::Rehacer() {
  RemoveAllChildViews();
  const std::vector<paneles::Panel> lista =
      paneles::Lista(browser_->GetProfile()->GetPrefs());
  favicon::FaviconService* iconos = FaviconServiceFactory::GetForProfile(
      browser_->GetProfile(), ServiceAccessType::EXPLICIT_ACCESS);
  for (const paneles::Panel& panel : lista) {
    auto* boton = AddChildView(std::make_unique<Boton>(
        base::BindRepeating(&PanelesWeb::Alternar, base::Unretained(this),
                            panel.url),
        base::BindRepeating(
            [](base::WeakPtr<PanelesWeb> yo, GURL url) {
              if (yo) {
                if (yo->abierto_ == url) {
                  yo->Cerrar();
                }
                yo->webs_.erase(url);
                paneles::Quitar(yo->browser_->GetProfile()->GetPrefs(), url);
              }
            },
            weak_factory_.GetWeakPtr(), panel.url)));
    boton->SetTooltipText(Nombre(panel));
    boton->GetViewAccessibility().SetName(Nombre(panel));
    boton->SetImageModel(views::Button::STATE_NORMAL,
                         ui::ImageModel::FromVectorIcon(
                             vector_icons::kGlobeIcon, ui::kColorIcon, kIcono));
    if (iconos) {
      iconos->GetFaviconImageForPageURL(
          panel.url,
          base::BindOnce(&PanelesWeb::AlTenerIcono, weak_factory_.GetWeakPtr(),
                         panel.url),
          &tareas_iconos_);
    }
  }
  // Se olvidan las webs de los paneles quitados.
  std::erase_if(webs_, [&](const auto& par) {
    return std::ranges::none_of(
        lista, [&](const paneles::Panel& p) { return p.url == par.first; });
  });
  SetVisible(!plegado_ && !lista.empty());
  PreferredSizeChanged();
}

void PanelesWeb::AlTenerIcono(
    const GURL& url,
    const favicon_base::FaviconImageResult& resultado) {
  if (resultado.image.IsEmpty()) {
    return;
  }
  const std::vector<paneles::Panel> lista =
      paneles::Lista(browser_->GetProfile()->GetPrefs());
  for (size_t i = 0; i < lista.size() && i < children().size(); ++i) {
    if (lista[i].url == url) {
      static_cast<views::ImageButton*>(children()[i])
          ->SetImageModel(views::Button::STATE_NORMAL,
                          ui::ImageModel::FromImage(resultado.image));
    }
  }
}

void PanelesWeb::Alternar(const GURL& url) {
  if (panel_ && abierto_ == url) {
    Cerrar();
  } else {
    Abrir(url);
  }
}

void PanelesWeb::Abrir(const GURL& url) {
  Cerrar();
  std::unique_ptr<content::WebContents>& web = webs_[url];
  if (!web) {
    web = content::WebContents::Create(
        content::WebContents::CreateParams(browser_->GetProfile()));
    web->SetDelegate(this);
    web->GetController().LoadURL(url, content::Referrer(),
                                 ui::PAGE_TRANSITION_AUTO_TOPLEVEL,
                                 std::string());
  }
  std::u16string nombre = base::UTF8ToUTF16(url.host());
  for (const paneles::Panel& panel :
       paneles::Lista(browser_->GetProfile()->GetPrefs())) {
    if (panel.url == url) {
      nombre = Nombre(panel);
    }
  }
  BrowserView* ventana = BrowserView::GetBrowserViewForBrowser(browser_);
  if (!ventana || !ventana->GetWidget()) {
    return;
  }
  panel_ = std::make_unique<views::Widget>();
  views::Widget::InitParams params(
      views::Widget::InitParams::CLIENT_OWNS_WIDGET,
      views::Widget::InitParams::TYPE_CONTROL);
  params.name = "RumbaPanelWeb";
  params.parent = ventana->GetWidget()->GetNativeView();
  params.opacity = views::Widget::InitParams::WindowOpacity::kTranslucent;
  panel_->Init(std::move(params));
  auto* contenido = panel_->SetContentsView(std::make_unique<Contenido>(
      nombre, web.get(),
      base::BindRepeating(&PanelesWeb::AbrirEnPestana, base::Unretained(this)),
      base::BindRepeating(&PanelesWeb::Cerrar, base::Unretained(this))));
  abierto_ = url;
  observacion_.Observe(ventana->multi_contents_view());
  Colocar();
  panel_->Show();
  contenido->Enfocar();
}

void PanelesWeb::Cerrar() {
  observacion_.Reset();
  panel_.reset();
  abierto_ = GURL();
}

// La web del panel pasa a ser una pestaña, y el panel vuelve a empezar.
void PanelesWeb::AbrirEnPestana() {
  const GURL url = abierto_;
  auto it = webs_.find(url);
  if (it == webs_.end()) {
    return;
  }
  std::unique_ptr<content::WebContents> web = std::move(it->second);
  webs_.erase(it);
  Cerrar();
  web->SetDelegate(nullptr);
  NavigateParams params(browser_, std::move(web));
  params.disposition = WindowOpenDisposition::kNewForegroundTab;
  Navigate(&params);
}

void PanelesWeb::Colocar() {
  BrowserView* ventana = BrowserView::GetBrowserViewForBrowser(browser_);
  if (!panel_ || !ventana) {
    return;
  }
  views::View* web = ventana->multi_contents_view();
  const gfx::Rect zona = web->ConvertRectToWidget(web->GetLocalBounds());
  panel_->SetBounds(gfx::Rect(zona.x() + kMargen, zona.y() + kMargen,
                              std::min(kAncho, zona.width() - 2 * kMargen),
                              zona.height() - 2 * kMargen));
}

void PanelesWeb::OnViewBoundsChanged(views::View* vista) {
  Colocar();
}

void PanelesWeb::OnViewIsDeleting(views::View* vista) {
  observacion_.Reset();
  panel_.reset();
}

content::WebContents* PanelesWeb::OpenURLFromTab(
    content::WebContents* source,
    const content::OpenURLParams& params,
    base::OnceCallback<void(content::NavigationHandle&)>
        navigation_handle_callback) {
  if (params.disposition == WindowOpenDisposition::kCurrentTab) {
    source->GetController().LoadURLWithParams(
        content::NavigationController::LoadURLParams(params));
    return source;
  }
  // Los enlaces a otra pestaña se abren en la ventana.
  NavigateParams navegar(browser_, params.url, params.transition);
  navegar.disposition = WindowOpenDisposition::kNewForegroundTab;
  Navigate(&navegar);
  return navegar.navigated_or_inserted_contents;
}

content::WebContents* PanelesWeb::AddNewContents(
    content::WebContents* source,
    std::unique_ptr<content::WebContents> new_contents,
    const GURL& target_url,
    WindowOpenDisposition disposition,
    const blink::mojom::WindowFeatures& window_features,
    bool user_gesture,
    bool* was_blocked) {
  content::WebContents* nueva = new_contents.get();
  NavigateParams params(browser_, std::move(new_contents));
  params.disposition = WindowOpenDisposition::kNewForegroundTab;
  Navigate(&params);
  return nueva;
}

BEGIN_METADATA(PanelesWeb)
END_METADATA

}  // namespace rumba
