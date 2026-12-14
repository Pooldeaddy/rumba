#include "rumba/barra_comandos/barra_comandos.h"

#include <algorithm>
#include <memory>
#include <string>
#include <vector>

#include "base/functional/bind.h"
#include "base/functional/callback.h"
#include "base/i18n/case_conversion.h"
#include "base/memory/raw_ptr.h"
#include "base/strings/string_util.h"
#include "chrome/app/chrome_command_ids.h"
#include "chrome/browser/autocomplete/autocomplete_classifier_factory.h"
#include "chrome/browser/browser_process.h"
#include "chrome/browser/profiles/profile.h"
#include "chrome/browser/ui/browser_commands.h"
#include "chrome/browser/ui/browser_window/public/browser_window_interface.h"
#include "chrome/browser/ui/navigator/browser_navigator.h"
#include "chrome/browser/ui/navigator/browser_navigator_params.h"
#include "components/omnibox/browser/autocomplete_classifier.h"
#include "components/omnibox/browser/autocomplete_match.h"
#include "rumba/importar_arc/aviso.h"
#include "third_party/metrics_proto/omnibox_event.pb.h"
#include "ui/base/metadata/metadata_header_macros.h"
#include "ui/base/metadata/metadata_impl_macros.h"
#include "ui/base/mojom/window_open_disposition.mojom.h"
#include "ui/base/page_transition_types.h"
#include "ui/events/keycodes/keyboard_codes.h"
#include "ui/gfx/geometry/insets.h"
#include "ui/views/bubble/bubble_border.h"
#include "ui/views/accessibility/view_accessibility.h"
#include "ui/views/bubble/bubble_dialog_delegate_view.h"
#include "ui/views/controls/button/label_button.h"
#include "ui/views/controls/textfield/textfield.h"
#include "ui/views/controls/textfield/textfield_controller.h"
#include "ui/views/view.h"
#include "ui/views/layout/box_layout.h"
#include "ui/views/widget/widget.h"
#include "ui/views/widget/widget_delegate.h"

namespace rumba {

namespace {

bool EnEspanol() {
  return base::StartsWith(g_browser_process->GetApplicationLocale(), "es");
}

// Acciones que se pueden elegir escribiendo parte de su nombre.
struct Accion {
  const char16_t* es;
  const char16_t* en;
  int comando;  // Uno de kOcultarBarra o kImportarArc, o un IDC_.
};

// Acciones de Rumba que no son comandos de Chromium.
constexpr int kOcultarBarra = 0;
constexpr int kImportarArc = -1;

constexpr Accion kAcciones[] = {
    {u"Modo oscuro para esta web", u"Dark mode for this website",
     IDC_RUMBA_MODO_OSCURO},
    {u"Modo oscuro para todas las webs", u"Dark mode for all websites",
     IDC_RUMBA_MODO_OSCURO_TODAS},
    {u"Ocultar o mostrar la barra lateral", u"Hide or show the sidebar",
     kOcultarBarra},
    {u"Reabrir la pestaña cerrada", u"Reopen closed tab", IDC_RESTORE_TAB},
    {u"Nueva ventana", u"New window", IDC_NEW_WINDOW},
    {u"Nueva ventana de incógnito", u"New incognito window",
     IDC_NEW_INCOGNITO_WINDOW},
    {u"Historial", u"History", IDC_SHOW_HISTORY},
    {u"Descargas", u"Downloads", IDC_SHOW_DOWNLOADS},
    {u"Marcadores", u"Bookmarks", IDC_SHOW_BOOKMARK_MANAGER},
    {u"Extensiones", u"Extensions", IDC_MANAGE_EXTENSIONS},
    {u"Configuración", u"Settings", IDC_OPTIONS},
    {u"Borrar datos de navegación", u"Clear browsing data",
     IDC_CLEAR_BROWSING_DATA},
    {u"Importar desde Arc", u"Import from Arc", kImportarArc},
};

constexpr size_t kMaxAcciones = 5;

// Contenido de la barra: el cuadro de texto y la lista de acciones.
class BarraComandos : public views::View, public views::TextfieldController {
  METADATA_HEADER(BarraComandos, views::View)

 public:
  BarraComandos(BrowserWindowInterface* browser,
                base::RepeatingClosure ocultar_barra)
      : browser_(browser), ocultar_barra_(std::move(ocultar_barra)) {
    SetLayoutManager(std::make_unique<views::BoxLayout>(
        views::BoxLayout::Orientation::kVertical, gfx::Insets(), 4));

    texto_ = AddChildView(std::make_unique<views::Textfield>());
    texto_->set_controller(this);
    texto_->SetPlaceholderText(EnEspanol()
                                   ? u"Busca o escribe una dirección"
                                   : u"Search or enter address");
    texto_->GetViewAccessibility().SetName(
        EnEspanol() ? u"Barra de comandos" : u"Command bar");
    texto_->SetBorder(nullptr);
    texto_->SetFontList(texto_->GetFontList().DeriveWithSizeDelta(5));
    texto_->SetBackgroundEnabled(false);

    lista_ = AddChildView(std::make_unique<views::View>());
    lista_->SetLayoutManager(std::make_unique<views::BoxLayout>(
        views::BoxLayout::Orientation::kVertical));
    Filtrar(std::u16string());
  }

  views::Textfield* texto() { return texto_; }

  // views::TextfieldController:
  void ContentsChanged(views::Textfield* sender,
                       const std::u16string& nuevo) override {
    Filtrar(nuevo);
  }

  bool HandleKeyEvent(views::Textfield* sender,
                      const ui::KeyEvent& tecla) override {
    if (tecla.type() != ui::EventType::kKeyPressed) {
      return false;
    }
    if (tecla.key_code() == ui::VKEY_RETURN) {
      Abrir(std::u16string(texto_->GetText()));
      return true;
    }
    if (tecla.key_code() == ui::VKEY_DOWN && !lista_->children().empty()) {
      lista_->children().front()->RequestFocus();
      return true;
    }
    return false;
  }

 private:
  void Filtrar(const std::u16string& texto) {
    lista_->RemoveAllChildViews();
    const std::u16string buscado =
        base::i18n::ToLower(base::TrimWhitespace(texto, base::TRIM_ALL));
    size_t puestas = 0;
    for (const Accion& accion : kAcciones) {
      const std::u16string nombre = EnEspanol() ? accion.es : accion.en;
      // Sin texto solo se enseñan las primeras; con texto, las que lo
      // contengan.
      if (!buscado.empty() &&
          base::i18n::ToLower(nombre).find(buscado) == std::u16string::npos) {
        continue;
      }
      auto boton = std::make_unique<views::LabelButton>(
          base::BindRepeating(&BarraComandos::Ejecutar, base::Unretained(this),
                              accion.comando),
          nombre);
      boton->SetHorizontalAlignment(gfx::ALIGN_LEFT);
      boton->SetBorder(nullptr);
      boton->SetMinSize(gfx::Size(0, 32));
      boton->SetFocusBehavior(FocusBehavior::ALWAYS);
      lista_->AddChildView(std::move(boton));
      if (++puestas == kMaxAcciones) {
        break;
      }
    }
    lista_->SetVisible(puestas > 0);
    if (GetWidget() && GetWidget()->widget_delegate()->AsBubbleDialogDelegate()) {
      GetWidget()->widget_delegate()->AsBubbleDialogDelegate()->SizeToContents();
    }
  }

  void Ejecutar(int comando) {
    BrowserWindowInterface* browser = browser_;
    base::RepeatingClosure ocultar = ocultar_barra_;
    GetWidget()->Close();
    if (comando == kOcultarBarra) {
      ocultar.Run();
    } else if (comando == kImportarArc) {
      // Lo atiende el selector de espacios de la ventana.
      importar_arc::Pedir(browser->GetProfile());
    } else {
      chrome::ExecuteCommand(browser, comando);
    }
  }

  // Abre lo escrito en una pestaña nueva del espacio actual: una dirección o
  // una búsqueda con el buscador elegido.
  void Abrir(const std::u16string& texto) {
    if (base::TrimWhitespace(texto, base::TRIM_ALL).empty()) {
      return;
    }
    AutocompleteMatch coincidencia;
    AutocompleteClassifierFactory::GetForProfile(browser_->GetProfile())
        ->Classify(texto, false, false,
                   metrics::OmniboxEventProto::INVALID_SPEC, &coincidencia,
                   nullptr);
    if (!coincidencia.destination_url.is_valid()) {
      return;
    }
    NavigateParams params(browser_, coincidencia.destination_url,
                          ui::PAGE_TRANSITION_TYPED);
    params.disposition = ui::mojom::WindowOpenDisposition::kNewForegroundTab;
    GetWidget()->Close();
    Navigate(&params);
  }

  raw_ptr<BrowserWindowInterface> browser_;
  base::RepeatingClosure ocultar_barra_;
  raw_ptr<views::Textfield> texto_ = nullptr;
  raw_ptr<views::View> lista_ = nullptr;
};

BEGIN_METADATA(BarraComandos)
END_METADATA

}  // namespace

void AbrirBarraComandos(views::View* ancla,
                        BrowserWindowInterface* browser,
                        base::RepeatingClosure ocultar_barra) {
  if (!ancla || !browser) {
    return;
  }
  auto delegado = std::make_unique<views::BubbleDialogDelegate>(
      ancla, views::BubbleBorder::FLOAT);
  delegado->SetButtons(static_cast<int>(ui::mojom::DialogButton::kNone));
  delegado->SetShowCloseButton(false);
  delegado->set_margins(gfx::Insets(12));
  delegado->set_fixed_width(std::max(ancla->width() * 55 / 100, 420));
  BarraComandos* contenido = delegado->SetContentsView(
      std::make_unique<BarraComandos>(browser, std::move(ocultar_barra)));
  delegado->SetInitiallyFocusedView(contenido->texto());
  views::BubbleDialogDelegate::CreateBubbleDeprecated(
      std::move(delegado), views::Widget::InitParams::NATIVE_WIDGET_OWNS_WIDGET)
      ->Show();
}

}  // namespace rumba
