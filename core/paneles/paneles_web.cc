#include "rumba/paneles/paneles_web.h"

#include <utility>
#include <vector>

#include "base/functional/bind.h"
#include "base/no_destructor.h"
#include "base/strings/string_util.h"
#include "base/strings/utf_string_conversions.h"
#include "base/task/sequenced_task_runner.h"
#include "build/build_config.h"
#include "chrome/app/vector_icons/vector_icons.h"
#include "chrome/browser/browser_process.h"
#include "chrome/browser/content_settings/host_content_settings_map_factory.h"
#include "chrome/browser/content_settings/page_specific_content_settings_delegate.h"
#include "chrome/browser/favicon/favicon_service_factory.h"
#include "chrome/browser/favicon/favicon_utils.h"
#include "chrome/browser/file_select_helper.h"
#include "chrome/browser/media/webrtc/media_capture_devices_dispatcher.h"
#include "chrome/browser/profiles/profile.h"
#include "chrome/browser/ui/browser_window/public/browser_window_interface.h"
#include "chrome/browser/ui/navigator/browser_navigator.h"
#include "chrome/browser/ui/navigator/browser_navigator_params.h"
#include "chrome/browser/ui/tabs/tab_strip_model.h"
#include "chrome/browser/ui/views/frame/browser_view.h"
#include "chrome/browser/ui/chrome_pages.h"
#include "chrome/browser/ui/views/frame/multi_contents_view.h"
#include "chrome/browser/ui/webui/webui_embedding_context.h"
#include "components/content_settings/browser/page_specific_content_settings.h"
#include "components/content_settings/core/browser/host_content_settings_map.h"
#include "components/favicon/content/content_favicon_driver.h"
#include "components/favicon/core/favicon_service.h"
#include "components/favicon_base/favicon_types.h"
#include "components/keyed_service/core/service_access_type.h"
#include "components/permissions/permission_recovery_success_rate_tracker.h"
#include "components/permissions/permission_request_manager.h"
#include "components/prefs/pref_service.h"
#include "cc/paint/paint_flags.h"
#include "components/input/native_web_keyboard_event.h"
#include "components/vector_icons/vector_icons.h"
#include "content/public/browser/file_select_listener.h"
#include "content/public/browser/web_contents.h"
#include "rumba/barra_lateral/iconos.h"
#include "rumba/barra_lateral/no_leidos.h"
#include "rumba/paneles/menus_whatsapp.h"
#include "rumba/paneles/paneles.h"
#include "ui/base/metadata/metadata_impl_macros.h"
#include "ui/base/models/image_model.h"
#include "ui/base/mojom/menu_source_type.mojom.h"
#include "ui/base/mojom/window_open_disposition.mojom.h"
#include "ui/color/color_id.h"
#include "ui/color/color_provider.h"
#include "ui/gfx/canvas.h"
#include "ui/gfx/geometry/insets.h"
#include "ui/gfx/geometry/rect_f.h"
#include "ui/menus/simple_menu_model.h"
#include "ui/views/accessibility/view_accessibility.h"
#include "ui/views/background.h"
#include "ui/views/border.h"
#include "ui/views/context_menu_controller.h"
#include "ui/views/controls/button/image_button.h"
#include "ui/views/controls/button/image_button_factory.h"
#include "ui/views/controls/label.h"
#include "ui/views/controls/resize_area.h"
#include "ui/views/controls/menu/menu_runner.h"
#include "ui/views/controls/webview/webview.h"
#include "ui/views/layout/box_layout.h"
#include "ui/views/layout/flex_layout.h"
#include "ui/views/style/typography.h"
#include "ui/views/view_class_properties.h"
#include "ui/views/widget/widget.h"
#include "rumba/idioma/idioma.h"

namespace rumba {
namespace {

constexpr int kAnchoMinimo = 320;
// Franja del borde derecho que se arrastra para cambiar el ancho.
constexpr int kAgarre = 5;
constexpr int kMargen = 8;
#if BUILDFLAG(IS_MAC)
// Con su propio gestor de foco, como los globos de Chromium. Una TYPE_CONTROL
// usa el de la ventana del navegador, que en Mac le quita el teclado al panel
// en cuanto lo gana: se podía pulsar en la web, pero no escribir.
constexpr auto kTipo = views::Widget::InitParams::TYPE_WINDOW_FRAMELESS;
#else
constexpr auto kTipo = views::Widget::InitParams::TYPE_CONTROL;
#endif
constexpr int kIcono = 18;
// Lo que se espera al abrir la ventana antes de cargar las webs que avisan,
// para no estorbar al arranque.
constexpr base::TimeDelta kEspera = base::Seconds(8);

// Las filas de paneles de todas las ventanas.
std::vector<PanelesWeb*>& Todas() {
  static base::NoDestructor<std::vector<PanelesWeb*>> todas;
  return *todas;
}

std::u16string Texto(const char* es, const char* en) {
  return base::UTF8ToUTF16(idioma::Texto8(es, en));
}

std::u16string Nombre(const paneles::Panel& panel) {
  return base::UTF8ToUTF16(panel.nombre.empty() ? panel.url.host()
                                                : panel.nombre);
}

// El botón de un panel: el icono de la web con sus no leídos; clic derecho,
// el menú.
class Boton : public views::ImageButton, public views::ContextMenuController {
  METADATA_HEADER(Boton, views::ImageButton)

 public:
  enum Opcion { kRecargar, kPermisos, kCerrar, kQuitar };

  Boton(const std::u16string& nombre,
        PressedCallback pulsar,
        base::RepeatingCallback<void(int)> elegir)
      : views::ImageButton(std::move(pulsar)),
        nombre_(nombre),
        elegir_(std::move(elegir)) {
    PonerAviso(std::u16string());
    SetPreferredSize(gfx::Size(30, 30));
    SetImageHorizontalAlignment(views::ImageButton::ALIGN_CENTER);
    SetImageVerticalAlignment(views::ImageButton::ALIGN_MIDDLE);
    set_context_menu_controller(this);
  }

  void PonerAviso(const std::u16string& aviso) {
    aviso_ = aviso;
    const std::u16string texto =
        aviso.empty() ? nombre_ : nombre_ + u" (" + aviso + u")";
    SetTooltipText(texto);
    GetViewAccessibility().SetName(texto);
    SchedulePaint();
  }

  // Con la web cargada, un punto bajo el icono; con su panel a la vista, una
  // raya.
  void PonerEstado(bool viva, bool abierta) {
    viva_ = viva;
    abierta_ = abierta;
    SchedulePaint();
  }

  // views::ImageButton:
  void PaintButtonContents(gfx::Canvas* canvas) override {
    views::ImageButton::PaintButtonContents(canvas);
    if (viva_ || abierta_) {
      const float ancho = abierta_ ? 10 : 3;
      cc::PaintFlags pintura;
      pintura.setAntiAlias(true);
      pintura.setColor(GetColorProvider()->GetColor(ui::kColorIcon));
      canvas->DrawRoundRect(
          gfx::RectF((width() - ancho) / 2, height() - 3, ancho, 3), 1.5f,
          pintura);
    }
    gfx::Rect icono = GetLocalBounds();
    icono.ClampToCenteredSize(gfx::Size(kIcono, kIcono));
    PintarNoLeidos(canvas, icono, aviso_);
  }

 private:
  // views::ContextMenuController:
  void ShowContextMenuForViewImpl(
      views::View* fuente,
      const gfx::Point& punto,
      ui::mojom::MenuSourceType tipo) override {
    class Delegado : public ui::SimpleMenuModel::Delegate {
     public:
      explicit Delegado(base::RepeatingCallback<void(int)> elegir)
          : elegir_(std::move(elegir)) {}
      void ExecuteCommand(int id, int flags) override { elegir_.Run(id); }

     private:
      base::RepeatingCallback<void(int)> elegir_;
    };
    delegado_ = std::make_unique<Delegado>(elegir_);
    menu_ = std::make_unique<ui::SimpleMenuModel>(delegado_.get());
    auto icono = [](const gfx::VectorIcon& dibujo) {
      return ui::ImageModel::FromVectorIcon(dibujo, ui::kColorMenuIcon, 16);
    };
    menu_->AddItemWithIcon(kRecargar, Texto("Volver a cargar", "Reload"),
                           icono(vector_icons::kRefreshIcon));
    menu_->AddItemWithIcon(
        kPermisos,
        Texto("Avisos, micrófono y otros permisos",
              "Notifications, microphone and other permissions"),
        icono(vector_icons::kSettingsIcon));
    menu_->AddSeparator(ui::NORMAL_SEPARATOR);
    if (viva_) {
      menu_->AddItemWithIcon(
          kCerrar, Texto("Cerrar y liberar memoria", "Close and free memory"),
          icono(kIconoCerrar));
    }
    menu_->AddItemWithIcon(kQuitar, Texto("Quitar el panel", "Remove panel"),
                           icono(kDeleteIcon));
    runner_ = std::make_unique<views::MenuRunner>(
        menu_.get(), views::MenuRunner::CONTEXT_MENU);
    runner_->RunMenuAt(GetWidget(), nullptr, gfx::Rect(punto, gfx::Size()),
                       views::MenuAnchorPosition::kTopLeft, tipo);
  }

  const std::u16string nombre_;
  std::u16string aviso_;
  bool viva_ = false;
  bool abierta_ = false;
  base::RepeatingCallback<void(int)> elegir_;
  std::unique_ptr<ui::SimpleMenuModel::Delegate> delegado_;
  std::unique_ptr<ui::SimpleMenuModel> menu_;
  std::unique_ptr<views::MenuRunner> runner_;
};

BEGIN_METADATA(Boton)
END_METADATA

// El panel abierto: cabecera (nombre, abrir en pestaña, minimizar, cerrar) y la
// web.
class Contenido : public views::View {
  METADATA_HEADER(Contenido, views::View)

 public:
  Contenido(const std::u16string& nombre,
            content::WebContents* web,
            views::ResizeAreaDelegate* borde,
            base::RepeatingClosure en_pestana,
            base::RepeatingClosure minimizar,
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
    auto* raya = cabecera->AddChildView(
        views::CreateVectorImageButtonWithNativeTheme(std::move(minimizar),
                                                      kIconoMinimizar, 16));
    raya->SetTooltipText(Texto("Minimizar: sigue como la dejas",
                               "Minimize: it stays as you leave it"));
    auto* x = cabecera->AddChildView(
        views::CreateVectorImageButtonWithNativeTheme(std::move(cerrar),
                                                      kIconoCerrar, 16));
    x->SetTooltipText(Texto("Cerrar: la próxima vez carga de nuevo",
                            "Close: it will load again next time"));

    web_view_ = AddChildView(std::make_unique<views::WebView>(
        web->GetBrowserContext()));
    web_view_->SetProperty(
        views::kFlexBehaviorKey,
        views::FlexSpecification(views::MinimumFlexSizeRule::kScaleToZero,
                                 views::MaximumFlexSizeRule::kUnbounded));
    web_view_->SetProperty(views::kMarginsKey, gfx::Insets::TLBR(0, 1, 1, kAgarre));
    web_view_->SetWebContents(web);

    borde_ = AddChildView(std::make_unique<views::ResizeArea>(borde));
    borde_->SetProperty(views::kViewIgnoredByLayoutKey, true);
    borde_->SetTooltipText(
        Texto("Arrastra para cambiar el ancho", "Drag to change the width"));
  }

  ~Contenido() override {
    // La web sigue viva en PanelesWeb.
    web_view_->SetWebContents(nullptr);
  }

  void Enfocar() { web_view_->RequestFocus(); }

  // views::View:
  void OnBoundsChanged(const gfx::Rect& antes) override {
    borde_->SetBounds(width() - kAgarre, 0, kAgarre, height());
    // La web llega casi al borde: abajo sigue la curva del panel. No
    // vale antes de estar en la ventana.
    web_view_->holder()->SetNativeViewCornerRadii(
        gfx::RoundedCornersF(0, 0, 11, 11));
  }

 private:
  raw_ptr<views::ResizeArea> borde_ = nullptr;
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
  Todas().push_back(this);
  Rehacer();
  paneles::RegistrarAbrir(&PanelesWeb::AbrirEn);
  base::SequencedTaskRunner::GetCurrentDefault()->PostDelayedTask(
      FROM_HERE,
      base::BindOnce(&PanelesWeb::PrepararLasQueAvisan,
                     weak_factory_.GetWeakPtr()),
      kEspera);
}

PanelesWeb::~PanelesWeb() {
  std::erase(Todas(), this);
  Minimizar();
  // Si queda otra ventana del perfil, sigue ella: así no se pierde la conexión.
  const auto otra = std::ranges::find_if(Todas(), [&](PanelesWeb* p) {
    return p->browser_->GetProfile() == browser_->GetProfile();
  });
  while (!webs_.empty()) {
    const GURL url = webs_.begin()->first;
    std::unique_ptr<content::WebContents> web = Soltar(url);
    if (otra != Todas().end() && !(*otra)->webs_.contains(url)) {
      (*otra)->Adoptar(url, std::move(web));
    }
  }
}

// static
void PanelesWeb::AbrirEn(BrowserWindowInterface* browser, const GURL& url) {
  for (PanelesWeb* p : Todas()) {
    if (p->browser_ == browser) {
      if (p->abierto_ != url) {
        p->Abrir(url);
      }
      return;
    }
  }
}

void PanelesWeb::PonerPlegado(bool plegado) {
  if (plegado_ == plegado) {
    return;
  }
  plegado_ = plegado;
  auto* fila = static_cast<views::BoxLayout*>(GetLayoutManager());
  fila->SetOrientation(plegado ? views::BoxLayout::Orientation::kVertical
                               : views::BoxLayout::Orientation::kHorizontal);
  fila->set_inside_border_insets(plegado ? gfx::Insets()
                                         : gfx::Insets::VH(0, 10));
  fila->set_cross_axis_alignment(
      plegado ? views::BoxLayout::CrossAxisAlignment::kCenter
              : views::BoxLayout::CrossAxisAlignment::kStretch);
  InvalidateLayout();
}

void PanelesWeb::Rehacer() {
  RemoveAllChildViews();
  const std::vector<paneles::Panel> lista =
      paneles::Lista(browser_->GetProfile()->GetPrefs());
  favicon::FaviconService* iconos = FaviconServiceFactory::GetForProfile(
      browser_->GetProfile(), ServiceAccessType::EXPLICIT_ACCESS);
  for (const paneles::Panel& panel : lista) {
    auto* boton = AddChildView(std::make_unique<Boton>(
        Nombre(panel),
        base::BindRepeating(&PanelesWeb::Alternar, base::Unretained(this),
                            panel.url),
        base::BindRepeating(
            [](base::WeakPtr<PanelesWeb> yo, GURL url, int opcion) {
              if (!yo) {
                return;
              }
              if (opcion == Boton::kRecargar) {
                yo->Preparar(url)->GetController().Reload(
                    content::ReloadType::NORMAL, /*check_for_repost=*/false);
              } else if (opcion == Boton::kPermisos) {
                chrome::ShowSiteSettings(yo->browser_, url);
              } else if (opcion == Boton::kCerrar) {
                yo->Cerrar(url);
              } else {
                paneles::Quitar(yo->browser_->GetProfile()->GetPrefs(), url);
              }
            },
            weak_factory_.GetWeakPtr(), panel.url)));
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
  auto quitado = [&](const GURL& url) {
    return std::ranges::none_of(
        lista, [&](const paneles::Panel& p) { return p.url == url; });
  };
  if (quitado(abierto_)) {
    Minimizar();
  }
  std::erase_if(webs_,
                [&](const auto& par) { return quitado(par.first); });
  for (const paneles::Panel& panel : lista) {
    Pintar(panel.url);
  }
  SetVisible(!lista.empty());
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
    Minimizar();
  } else {
    Abrir(url);
  }
}

void PanelesWeb::Abrir(const GURL& url) {
  Minimizar();
  content::WebContents* const web = Preparar(url);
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
      views::Widget::InitParams::CLIENT_OWNS_WIDGET, kTipo);
  params.name = "RumbaPanelWeb";
  params.shadow_type = views::Widget::InitParams::ShadowType::kNone;
  params.parent = ventana->GetWidget()->GetNativeView();
  params.opacity = views::Widget::InitParams::WindowOpacity::kTranslucent;
  // Una ventana hija no admite el foco si no se pide, y sin él a la web no le
  // llegan las teclas.
  params.activatable = views::Widget::InitParams::Activatable::kYes;
  panel_->Init(std::move(params));
  auto* contenido = panel_->SetContentsView(std::make_unique<Contenido>(
      nombre, web, this,
      base::BindRepeating(&PanelesWeb::AbrirEnPestana, base::Unretained(this)),
      base::BindRepeating(&PanelesWeb::Minimizar, base::Unretained(this)),
      base::BindRepeating(&PanelesWeb::Cerrar, base::Unretained(this), url)));
  abierto_ = url;
  observacion_.Observe(ventana->multi_contents_view());
  Colocar();
  panel_->Show();
  contenido->Enfocar();
  Pintar(url);
}

void PanelesWeb::Minimizar() {
  observacion_.Reset();
  panel_.reset();
  const GURL url = std::exchange(abierto_, GURL());
  if (!url.is_empty()) {
    Pintar(url);
  }
}

void PanelesWeb::Cerrar(const GURL& url) {
  // `url` puede ser de la llamada del botón, que desaparece con el panel.
  const GURL suya = url;
  // La web puede estar en otra ventana del perfil.
  for (PanelesWeb* p : Todas()) {
    if (p->browser_->GetProfile() != browser_->GetProfile() ||
        !p->webs_.contains(suya)) {
      continue;
    }
    if (p->abierto_ == suya) {
      p->Minimizar();
    }
    p->Soltar(suya);
  }
  Pintar(suya);
}

// La web del panel pasa a ser una pestaña, y el panel vuelve a empezar.
void PanelesWeb::AbrirEnPestana() {
  const GURL url = abierto_;
  if (!webs_.contains(url)) {
    return;
  }
  Minimizar();
  std::unique_ptr<content::WebContents> web = Soltar(url);
  Pintar(url);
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
#if BUILDFLAG(IS_MAC)
  // Las que no son TYPE_CONTROL se colocan en coordenadas de la pantalla.
  const gfx::Rect zona = web->GetBoundsInScreen();
#else
  const gfx::Rect zona = web->ConvertRectToWidget(web->GetLocalBounds());
#endif
  const int ancho = std::max(
      kAnchoMinimo,
      paneles::Ancho(browser_->GetProfile()->GetPrefs(), abierto_));
  panel_->SetBounds(gfx::Rect(zona.x() + kMargen, zona.y() + kMargen,
                              std::min(ancho, zona.width() - 2 * kMargen),
                              zona.height() - 2 * kMargen));
}

void PanelesWeb::OnViewBoundsChanged(views::View* vista) {
  Colocar();
}

void PanelesWeb::OnViewIsDeleting(views::View* vista) {
  observacion_.Reset();
  panel_.reset();
}

void PanelesWeb::OnResize(int cuanto, bool terminado) {
  if (!panel_) {
    return;
  }
  if (!ancho_inicial_) {
    ancho_inicial_ = panel_->GetRootView()->width();
  }
  BrowserView* ventana = BrowserView::GetBrowserViewForBrowser(browser_);
  const int hueco = ventana->multi_contents_view()->width() - 2 * kMargen;
  paneles::PonerAncho(
      browser_->GetProfile()->GetPrefs(), abierto_,
      std::max(kAnchoMinimo, std::min(*ancho_inicial_ + cuanto, hueco)));
  if (terminado) {
    ancho_inicial_.reset();
  }
  Colocar();
}

content::WebContents* PanelesWeb::Preparar(const GURL& url) {
  if (const auto it = webs_.find(url); it != webs_.end()) {
    return it->second.get();
  }
  for (PanelesWeb* otra : Todas()) {
    if (otra != this && otra->browser_->GetProfile() == browser_->GetProfile() &&
        otra->webs_.contains(url)) {
      if (otra->abierto_ == url) {
        otra->Minimizar();
      }
      std::unique_ptr<content::WebContents> suya = otra->Soltar(url);
      otra->Pintar(url);
      Adoptar(url, std::move(suya));
      return webs_[url].get();
    }
  }
  content::WebContents::CreateParams params(browser_->GetProfile());
  // Hasta que se ve en el panel, no puede pedir permisos.
  params.initially_hidden = true;
  std::unique_ptr<content::WebContents> web =
      content::WebContents::Create(params);
  // Para que pueda pedir permisos (con el aviso normal de Chromium, bajo la
  // barra de direcciones) y se sepa su icono. No es una pestaña, así que no
  // lleva lo demás.
  permissions::PermissionRequestManager::CreateForWebContents(web.get());
  permissions::PermissionRecoverySuccessRateTracker::CreateForWebContents(
      web.get());
  content_settings::PageSpecificContentSettings::CreateForWebContents(
      web.get(),
      std::make_unique<PageSpecificContentSettingsDelegate>(web.get()));
  favicon::CreateContentFaviconDriverForWebContents(web.get());
  MenusWhatsApp::CreateForWebContents(web.get());
  web->GetController().LoadURL(url, content::Referrer(),
                               ui::PAGE_TRANSITION_AUTO_TOPLEVEL,
                               std::string());
  Adoptar(url, std::move(web));
  return webs_[url].get();
}

void PanelesWeb::Adoptar(const GURL& url,
                         std::unique_ptr<content::WebContents> web) {
  web->SetDelegate(this);
  webui::SetBrowserWindowInterface(web.get(), browser_);
  webs_[url] = std::move(web);
  Pintar(url);
}

std::unique_ptr<content::WebContents> PanelesWeb::Soltar(const GURL& url) {
  auto nodo = webs_.extract(url);
  std::unique_ptr<content::WebContents> web = std::move(nodo.mapped());
  web->SetDelegate(nullptr);
  webui::SetBrowserWindowInterface(web.get(), nullptr);
  return web;
}

void PanelesWeb::PrepararLasQueAvisan() {
  Profile* const perfil = browser_->GetProfile();
  const HostContentSettingsMap* const permisos =
      HostContentSettingsMapFactory::GetForProfile(perfil);
  for (const paneles::Panel& panel : paneles::Lista(perfil->GetPrefs())) {
    const bool en_otra = std::ranges::any_of(Todas(), [&](PanelesWeb* p) {
      return p->browser_->GetProfile() == perfil &&
             p->webs_.contains(panel.url);
    });
    if (!en_otra &&
        permisos->GetContentSetting(panel.url, panel.url,
                                    ContentSettingsType::NOTIFICATIONS) ==
            CONTENT_SETTING_ALLOW) {
      Preparar(panel.url);
    }
  }
}

void PanelesWeb::Pintar(const GURL& url) {
  Profile* const perfil = browser_->GetProfile();
  std::vector<PanelesWeb*> ventanas;
  content::WebContents* web = nullptr;
  for (PanelesWeb* p : Todas()) {
    if (p->browser_->GetProfile() != perfil) {
      continue;
    }
    ventanas.push_back(p);
    if (const auto it = p->webs_.find(url); it != p->webs_.end()) {
      web = it->second.get();
    }
  }
  const auto* const icono =
      web ? favicon::ContentFaviconDriver::FromWebContents(web) : nullptr;
  const std::vector<paneles::Panel> lista = paneles::Lista(perfil->GetPrefs());
  for (size_t i = 0; i < lista.size(); ++i) {
    if (lista[i].url != url) {
      continue;
    }
    for (PanelesWeb* p : ventanas) {
      if (i >= p->children().size()) {
        continue;
      }
      auto* const boton = static_cast<Boton*>(p->children()[i]);
      boton->PonerAviso(web ? NoLeidos(web->GetTitle()) : std::u16string());
      boton->PonerEstado(web != nullptr, p->abierto_ == url);
      if (icono && icono->FaviconIsValid()) {
        boton->SetImageModel(views::Button::STATE_NORMAL,
                             ui::ImageModel::FromImage(icono->GetFavicon()));
      }
    }
  }
}

void PanelesWeb::NavigationStateChanged(
    content::WebContents* source,
    content::InvalidateTypes changed_flags) {
  if (!(changed_flags &
        (content::INVALIDATE_TYPE_TITLE | content::INVALIDATE_TYPE_TAB))) {
    return;
  }
  for (const auto& [url, web] : webs_) {
    if (web.get() == source) {
      Pintar(url);
      return;
    }
  }
}

bool PanelesWeb::HandleKeyboardEvent(
    content::WebContents* source,
    const input::NativeWebKeyboardEvent& event) {
  return GetFocusManager() &&
         teclas_.HandleKeyboardEvent(event, GetFocusManager());
}

void PanelesWeb::ActivateContents(content::WebContents* contents) {
  GURL suya;
  for (const auto& [url, web] : webs_) {
    if (web.get() == contents) {
      suya = url;
    }
  }
  if (suya.is_empty()) {
    return;
  }
  if (views::Widget* ventana = GetWidget()) {
    ventana->Show();
    ventana->Activate();
  }
  if (abierto_ != suya) {
    Abrir(suya);
  }
}

void PanelesWeb::RunFileChooser(
    content::RenderFrameHost* render_frame_host,
    scoped_refptr<content::FileSelectListener> listener,
    const blink::mojom::FileChooserParams& params) {
  FileSelectHelper::RunFileChooser(render_frame_host, std::move(listener),
                                   params);
}

void PanelesWeb::RequestMediaAccessPermission(
    content::WebContents* web_contents,
    const content::MediaStreamRequest& request,
    content::MediaResponseCallback callback) {
  MediaCaptureDevicesDispatcher::GetInstance()->ProcessMediaAccessRequest(
      web_contents, request, std::move(callback), /*extension=*/nullptr);
}

bool PanelesWeb::CheckMediaAccessPermission(
    content::RenderFrameHost* render_frame_host,
    const url::Origin& security_origin,
    blink::mojom::MediaStreamType type) {
  return MediaCaptureDevicesDispatcher::GetInstance()
      ->CheckMediaAccessPermission(render_frame_host, security_origin, type);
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
