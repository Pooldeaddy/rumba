#include "rumba/enlaces/boton_mini.h"

#include <memory>
#include <optional>
#include <string>
#include <utility>
#include <vector>

#include "base/functional/bind.h"
#include "base/memory/raw_ptr.h"
#include "base/memory/weak_ptr.h"
#include "base/strings/string_util.h"
#include "base/task/single_thread_task_runner.h"
#include "chrome/browser/browser_process.h"
#include "chrome/browser/ui/browser_commands.h"
#include "chrome/browser/ui/browser_window/public/browser_window_interface.h"
#include "chrome/browser/ui/tabs/split_tab_metrics.h"
#include "chrome/browser/ui/tabs/tab_enums.h"
#include "chrome/browser/ui/tabs/tab_strip_model.h"
#include "chrome/browser/ui/views/frame/browser_view.h"
#include "chrome/browser/ui/views/toolbar/toolbar_view.h"
#include "components/split_tabs/split_tab_visual_data.h"
#include "components/vector_icons/vector_icons.h"
#include "content/public/browser/web_contents.h"
#include "rumba/espacios/modelo_espacios.h"
#include "ui/base/base_window.h"
#include "ui/base/metadata/metadata_header_macros.h"
#include "ui/base/metadata/metadata_impl_macros.h"
#include "ui/base/mojom/menu_source_type.mojom.h"
#include "ui/base/page_transition_types.h"
#include "ui/menus/simple_menu_model.h"
#include "ui/views/accessibility/view_accessibility.h"
#include "ui/views/controls/button/image_button.h"
#include "ui/views/controls/button/image_button_factory.h"
#include "ui/views/controls/button/md_text_button.h"
#include "ui/views/controls/menu/menu_runner.h"
#include "ui/views/layout/box_layout.h"
#include "ui/views/view.h"
#include "ui/views/view_class_properties.h"

namespace rumba::enlaces {
namespace {

bool EnEspanol() {
  return base::StartsWith(g_browser_process->GetApplicationLocale(), "es");
}

constexpr int kMenuDividir = 1;
constexpr int kMenuPrimerEspacio = 100;

// Pasa la página de la ventana pequeña a la ventana normal: al espacio
// `espacio`, o al activo si va vacío. La ventana pequeña se cierra sola al
// quedarse sin página.
void Pasar(base::WeakPtr<BrowserWindowInterface> pequena,
           std::optional<tab_groups::TabGroupId> espacio,
           bool dividir) {
  if (!pequena || pequena->GetTabStripModel()->empty()) {
    return;
  }
  BrowserWindowInterface* const normal =
      espacios::UltimaVentana(pequena->GetProfile());
  if (!normal) {
    chrome::ConvertPopupToTabbedBrowser(pequena.get());
    return;
  }
  TabStripModel* const modelo = normal->GetTabStripModel();
  if (espacio && modelo->GetFocusedGroup() != espacio) {
    modelo->EnterFocusMode(*espacio);
  }
  espacio = modelo->GetFocusedGroup();

  TabStripModel* const origen = pequena->GetTabStripModel();
  std::unique_ptr<content::WebContents> pagina =
      origen->DetachWebContentsAtForInsertion(origen->active_index());
  content::WebContents* const contenido = pagina.get();

  const int activa = modelo->active_index();
  const bool se_puede = dividir && activa != TabStripModel::kNoTab &&
                        !modelo->IsTabPinned(activa) &&
                        !modelo->GetSplitForTab(activa);
  modelo->InsertWebContentsAt(
      se_puede ? activa + 1 : modelo->count(), std::move(pagina),
      se_puede ? AddTabTypes::ADD_NONE : AddTabTypes::ADD_ACTIVE, espacio);
  if (se_puede) {
    modelo->AddToNewSplit(
        {modelo->GetIndexOfWebContents(contenido)},
        split_tabs::SplitTabVisualData(split_tabs::SplitTabLayout::kSideBySide),
        split_tabs::SplitTabCreatedSource::kTabContextMenu);
    modelo->ActivateTabAt(modelo->GetIndexOfWebContents(contenido));
  }
  normal->GetWindow()->Show();
  normal->GetWindow()->Activate();
}

class AbrirEn : public views::View, public ui::SimpleMenuModel::Delegate {
  METADATA_HEADER(AbrirEn, views::View)

 public:
  explicit AbrirEn(BrowserWindowInterface* ventana) : ventana_(ventana) {
    const bool es = EnEspanol();
    auto* caja = SetLayoutManager(std::make_unique<views::BoxLayout>(
        views::BoxLayout::Orientation::kHorizontal, gfx::Insets::VH(2, 6), 2));
    caja->set_cross_axis_alignment(
        views::BoxLayout::CrossAxisAlignment::kCenter);

    std::u16string nombre;
    if (BrowserWindowInterface* normal =
            espacios::UltimaVentana(ventana->GetProfile())) {
      TabStripModel* const modelo = normal->GetTabStripModel();
      if (const auto foco = modelo->GetFocusedGroup()) {
        nombre = espacios::NombreDe(modelo, *foco);
      }
    }
    const std::u16string texto =
        nombre.empty() ? (es ? u"Abrir en Rumba" : u"Open in Rumba")
                       : (es ? u"Abrir en " : u"Open in ") + nombre;
    auto* boton = AddChildView(std::make_unique<views::MdTextButton>(
        base::BindRepeating(&AbrirEn::Elegir, base::Unretained(this),
                            std::nullopt, /*dividir=*/false),
        texto));
    boton->SetStyle(ui::ButtonStyle::kTonal);
    boton->SetCustomPadding(gfx::Insets::VH(3, 12));
    boton->SetMinSize(gfx::Size(0, 24));
    boton->SetMaxSize(gfx::Size(260, 0));

    auto mas = views::CreateVectorImageButtonWithNativeTheme(
        base::BindRepeating(&AbrirEn::MostrarMenu, base::Unretained(this)),
        vector_icons::kKeyboardArrowDownIcon, 16);
    const std::u16string texto_mas =
        es ? u"Elegir otro espacio" : u"Choose another space";
    mas->SetTooltipText(texto_mas);
    mas->GetViewAccessibility().SetName(texto_mas);
    mas->SetPreferredSize(gfx::Size(24, 24));
    mas_ = AddChildView(std::move(mas));
  }

  // ui::SimpleMenuModel::Delegate:
  void ExecuteCommand(int id, int event_flags) override {
    if (id == kMenuDividir) {
      Elegir(std::nullopt, /*dividir=*/true);
      return;
    }
    const size_t i = id - kMenuPrimerEspacio;
    if (i < lista_.size()) {
      Elegir(lista_[i].id, /*dividir=*/false);
    }
  }

 private:
  void MostrarMenu() {
    BrowserWindowInterface* const normal =
        espacios::UltimaVentana(ventana_->GetProfile());
    menu_ = std::make_unique<ui::SimpleMenuModel>(this);
    lista_.clear();
    if (normal) {
      lista_ = espacios::Lista(normal->GetTabStripModel());
    }
    const bool es = EnEspanol();
    for (size_t i = 0; i < lista_.size(); ++i) {
      menu_->AddItem(kMenuPrimerEspacio + static_cast<int>(i),
                     lista_[i].nombre.empty()
                         ? (es ? u"Espacio sin nombre" : u"Unnamed space")
                         : lista_[i].nombre);
    }
    if (!lista_.empty()) {
      menu_->AddSeparator(ui::NORMAL_SEPARATOR);
    }
    menu_->AddItem(kMenuDividir,
                   es ? u"En vista dividida, con la pestaña actual"
                      : u"In split view, with the current tab");
    menu_runner_ = std::make_unique<views::MenuRunner>(
        menu_.get(), views::MenuRunner::HAS_MNEMONICS);
    menu_runner_->RunMenuAt(GetWidget(), nullptr, mas_->GetBoundsInScreen(),
                            views::MenuAnchorPosition::kTopRight,
                            ui::mojom::MenuSourceType::kNone);
  }

  // Después de que termine el clic: pasar la página cierra esta ventana.
  void Elegir(std::optional<tab_groups::TabGroupId> espacio, bool dividir) {
    base::SingleThreadTaskRunner::GetCurrentDefault()->PostTask(
        FROM_HERE, base::BindOnce(&Pasar, ventana_->GetWeakPtr(), espacio,
                                  dividir));
  }

  raw_ptr<BrowserWindowInterface> ventana_;
  raw_ptr<views::View> mas_ = nullptr;
  std::vector<espacios::Espacio> lista_;
  std::unique_ptr<ui::SimpleMenuModel> menu_;
  std::unique_ptr<views::MenuRunner> menu_runner_;
};

BEGIN_METADATA(AbrirEn)
END_METADATA

}  // namespace

void PonerBotonMini(BrowserWindowInterface* ventana) {
  BrowserView* const vista = BrowserView::GetBrowserViewForBrowser(ventana);
  if (!vista || !vista->toolbar() ||
      ventana->GetType() != BrowserWindowInterface::Type::TYPE_POPUP) {
    return;
  }
  vista->toolbar()->AddChildView(std::make_unique<AbrirEn>(ventana));
}

}  // namespace rumba::enlaces
