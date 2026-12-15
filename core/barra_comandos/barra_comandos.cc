#include "rumba/barra_comandos/barra_comandos.h"

#include <algorithm>
#include <memory>
#include <optional>
#include <string>
#include <vector>

#include "base/functional/bind.h"
#include "base/functional/callback.h"
#include "base/i18n/case_conversion.h"
#include "base/memory/raw_ptr.h"
#include "base/scoped_observation.h"
#include "base/strings/string_util.h"
#include "build/build_config.h"
#include "chrome/app/chrome_command_ids.h"
#include "chrome/browser/autocomplete/autocomplete_classifier_factory.h"
#include "chrome/browser/autocomplete/chrome_autocomplete_provider_client.h"
#include "chrome/browser/autocomplete/chrome_autocomplete_scheme_classifier.h"
#include "chrome/browser/browser_process.h"
#include "chrome/browser/profiles/profile.h"
#include "chrome/browser/ui/browser_commands.h"
#include "chrome/browser/ui/browser_window/public/browser_window_interface.h"
#include "chrome/browser/ui/chrome_pages.h"
#include "chrome/browser/ui/navigator/browser_navigator.h"
#include "chrome/browser/ui/navigator/browser_navigator_params.h"
#include "chrome/browser/ui/tabs/split_tab_metrics.h"
#include "chrome/browser/ui/tabs/tab_strip_model.h"
#include "components/split_tabs/split_tab_id.h"
#include "components/split_tabs/split_tab_visual_data.h"
#include "components/omnibox/browser/autocomplete_classifier.h"
#include "components/omnibox/browser/autocomplete_controller.h"
#include "components/omnibox/browser/autocomplete_controller_config.h"
#include "components/omnibox/browser/autocomplete_input.h"
#include "components/omnibox/browser/autocomplete_provider.h"
#include "components/omnibox/browser/autocomplete_result.h"
#include "components/omnibox/browser/autocomplete_match.h"
#include "rumba/asistente/abrir.h"
#include "rumba/biblioteca/abrir.h"
#include "rumba/carpetas/carpetas.h"
#include "rumba/escudos/excepciones.h"
#include "rumba/importar_arc/aviso.h"
#include "rumba/sesiones/sesiones_ventana.h"

#if BUILDFLAG(IS_WIN)
#include "base/task/thread_pool.h"
#include "base/win/registry.h"
#include "chrome/install_static/install_util.h"
#include "chrome/installer/util/install_util.h"
#include "rumba/actualizador/registro.h"
#endif
#include "third_party/metrics_proto/omnibox_event.pb.h"
#include "ui/base/metadata/metadata_header_macros.h"
#include "ui/base/metadata/metadata_impl_macros.h"
#include "ui/color/color_id.h"
#include "ui/base/mojom/window_open_disposition.mojom.h"
#include "ui/base/models/image_model.h"
#include "ui/base/page_transition_types.h"
#include "ui/events/event.h"
#include "ui/events/keycodes/keyboard_codes.h"
#include "ui/views/focus/focus_manager.h"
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
  int comando;  // Una de las acciones de Rumba de abajo, o un IDC_.
};

// Acciones de Rumba que no son comandos de Chromium.
constexpr int kOcultarBarra = 0;
constexpr int kImportarArc = -1;
constexpr int kDividirConSiguiente = -2;
constexpr int kSepararVista = -3;
constexpr int kIntercambiarVista = -4;
constexpr int kExportarEspacios = -5;
constexpr int kImportarEspacios = -6;
constexpr int kCanalBeta = -7;
constexpr int kCanalEstable = -8;
constexpr int kWebsSinEscudos = -9;
constexpr int kAspecto = -10;
constexpr int kNuevaCarpeta = -11;
constexpr int kArchivo = -12;
constexpr int kNotas = -13;
constexpr int kEspaciosYEnlaces = -14;
constexpr int kSesionPropia = -15;
constexpr int kAsistente = -16;
constexpr int kResumir = -17;
constexpr int kCarpetaVacia = -18;
constexpr int kFijar = -19;

constexpr Accion kAcciones[] = {
    {u"Modo oscuro para esta web", u"Dark mode for this website",
     IDC_RUMBA_MODO_OSCURO},
    {u"Modo oscuro para todas las webs", u"Dark mode for all websites",
     IDC_RUMBA_MODO_OSCURO_TODAS},
    {u"Ocultar o mostrar la barra lateral", u"Hide or show the sidebar",
     kOcultarBarra},
    {u"Reabrir la pestaña cerrada", u"Reopen closed tab", IDC_RESTORE_TAB},
    {u"Vista dividida con una pestaña nueva", u"Split view with a new tab",
     IDC_NEW_SPLIT_TAB},
    {u"Vista dividida con la pestaña siguiente",
     u"Split view with the next tab", kDividirConSiguiente},
    {u"Separar la vista dividida", u"Separate split view", kSepararVista},
    {u"Intercambiar los lados de la vista dividida", u"Swap split view sides",
     kIntercambiarVista},
    {u"Fijar esta pestaña en el espacio (o dejar de fijarla)",
     u"Pin this tab to the space (or unpin it)", kFijar},
    {u"Nueva carpeta", u"New folder", kCarpetaVacia},
    {u"Nueva carpeta con esta pestaña", u"New folder with this tab",
     kNuevaCarpeta},
    {u"Resumir esta página", u"Summarize this page", kResumir},
    {u"Asistente", u"Assistant", kAsistente},
    {u"Pestañas archivadas", u"Archived tabs", kArchivo},
    {u"Notas", u"Notes", kNotas},
    {u"Sesión separada para este espacio (ponerla o quitarla)",
     u"Separate session for this space (turn it on or off)", kSesionPropia},
    {u"Espacios, sesiones y reglas de enlaces",
     u"Spaces, sessions and link rules", kEspaciosYEnlaces},
    {u"Nueva ventana", u"New window", IDC_NEW_WINDOW},
    {u"Nueva ventana de incógnito", u"New incognito window",
     IDC_NEW_INCOGNITO_WINDOW},
    {u"Webs sin escudos", u"Websites without shields", kWebsSinEscudos},
    {u"Aspecto: paleta de color y material",
     u"Appearance: color palette and material", kAspecto},
    {u"Historial", u"History", IDC_SHOW_HISTORY},
    {u"Descargas", u"Downloads", IDC_SHOW_DOWNLOADS},
    {u"Marcadores", u"Bookmarks", IDC_SHOW_BOOKMARK_MANAGER},
    {u"Extensiones", u"Extensions", IDC_MANAGE_EXTENSIONS},
    {u"Configuración", u"Settings", IDC_OPTIONS},
    {u"Borrar datos de navegación", u"Clear browsing data",
     IDC_CLEAR_BROWSING_DATA},
    {u"Importar desde Arc", u"Import from Arc", kImportarArc},
    {u"Importar desde otro navegador (Chrome, Edge, Firefox…)",
     u"Import from another browser (Chrome, Edge, Firefox…)",
     IDC_IMPORT_SETTINGS},
    {u"Exportar mis espacios a un archivo", u"Export my spaces to a file",
     kExportarEspacios},
    {u"Importar espacios de un archivo", u"Import spaces from a file",
     kImportarEspacios},
#if BUILDFLAG(IS_WIN)
    {u"Recibir las versiones beta de Rumba", u"Get Rumba beta versions",
     kCanalBeta},
    {u"Volver a las versiones estables de Rumba",
     u"Go back to Rumba stable versions", kCanalEstable},
#endif
    {u"Exportar marcadores (desde el administrador de marcadores)",
     u"Export bookmarks (from the bookmark manager)",
     IDC_SHOW_BOOKMARK_MANAGER},
    {u"Exportar contraseñas (desde el gestor de contraseñas)",
     u"Export passwords (from the password manager)",
     IDC_SHOW_PASSWORD_MANAGER},
};

constexpr size_t kMaxAcciones = 5;
// Con texto escrito: sugerencias primero y menos acciones.
constexpr size_t kMaxSugerencias = 6;
constexpr size_t kMaxAccionesConTexto = 3;
constexpr int kTamanoIcono = 16;

// De dónde salen las sugerencias: las mismas fuentes que la barra de
// direcciones, más las pestañas abiertas.
constexpr int kProveedores =
    static_cast<int>(AutocompleteProvider::Type::kSearch) |
    static_cast<int>(AutocompleteProvider::Type::kHistoryQuick) |
    static_cast<int>(AutocompleteProvider::Type::kHistoryUrl) |
    static_cast<int>(AutocompleteProvider::Type::kBookmark) |
    static_cast<int>(AutocompleteProvider::Type::kShortcuts) |
    static_cast<int>(AutocompleteProvider::Type::kBuiltin) |
    static_cast<int>(AutocompleteProvider::Type::kOpenTab);

// Una fila de la lista. Con las flechas se pasa a la de arriba o la de abajo.
class Fila : public views::LabelButton {
  METADATA_HEADER(Fila, views::LabelButton)

 public:
  Fila(PressedCallback pulsar, const std::u16string& texto)
      : views::LabelButton(std::move(pulsar), texto) {
    SetHorizontalAlignment(gfx::ALIGN_LEFT);
    SetBorder(nullptr);
    SetMinSize(gfx::Size(0, 32));
    SetFocusBehavior(FocusBehavior::ALWAYS);
    SetImageLabelSpacing(10);
  }

  bool OnKeyPressed(const ui::KeyEvent& tecla) override {
    if (tecla.key_code() == ui::VKEY_DOWN || tecla.key_code() == ui::VKEY_UP) {
      if (views::FocusManager* foco = GetFocusManager()) {
        foco->AdvanceFocus(/*reverse=*/tecla.key_code() == ui::VKEY_UP);
      }
      return true;
    }
    return views::LabelButton::OnKeyPressed(tecla);
  }
};

BEGIN_METADATA(Fila)
END_METADATA

// Contenido de la barra: el cuadro de texto y la lista de acciones.
class BarraComandos : public views::View,
                      public views::TextfieldController,
                      public AutocompleteController::Observer {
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

    autocompletado_ = std::make_unique<AutocompleteController>(
        std::make_unique<ChromeAutocompleteProviderClient>(
            browser_->GetProfile()),
        AutocompleteControllerConfig{.provider_types = kProveedores,
                                     .unscoped_open_tab_suggestions = true});
    observacion_.Observe(autocompletado_.get());
    Filtrar(std::u16string());
  }

  ~BarraComandos() override {
    observacion_.Reset();
    autocompletado_->Stop(AutocompleteStopReason::kInteraction);
  }

  // AutocompleteController::Observer:
  void OnResultChanged(AutocompleteController* controlador,
                       bool default_match_changed) override {
    // Si ya estás eligiendo en la lista, no se la cambia debajo.
    if (GetFocusManager() &&
        lista_->Contains(GetFocusManager()->GetFocusedView())) {
      return;
    }
    Construir(std::u16string(texto_->GetText()));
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
      // Como en la barra de direcciones: la primera sugerencia, si la hay. Antes
      // va la acción que se está escribiendo por su nombre.
      const AutocompleteResult& resultado = autocompletado_->result();
      if (const Accion* accion = AccionEscrita(Buscado(texto_->GetText()))) {
        Ejecutar(accion->comando);
      } else if (!base::TrimWhitespace(texto_->GetText(), base::TRIM_ALL).empty() &&
          resultado.default_match()) {
        AbrirSugerencia(*resultado.default_match());
      } else {
        Abrir(std::u16string(texto_->GetText()));
      }
      return true;
    }
    if (tecla.key_code() == ui::VKEY_DOWN && !lista_->children().empty()) {
      lista_->children().front()->RequestFocus();
      return true;
    }
    return false;
  }

 private:
  // Pide sugerencias para `texto` y rehace la lista. Las sugerencias van
  // llegando poco a poco por OnResultChanged(), que la vuelve a rehacer.
  void Filtrar(const std::u16string& texto, bool pedir = true) {
    if (pedir) {
      if (base::TrimWhitespace(texto, base::TRIM_ALL).empty()) {
        autocompletado_->Stop(AutocompleteStopReason::kClobbered);
      } else {
        autocompletado_->Start(AutocompleteInput(
            texto, metrics::OmniboxEventProto::OTHER,
            ChromeAutocompleteSchemeClassifier(browser_->GetProfile())));
      }
    }
    Construir(texto);
  }

  static std::u16string Buscado(std::u16string_view texto) {
    return base::i18n::ToLower(base::TrimWhitespace(texto, base::TRIM_ALL));
  }

  // En incógnito no hay asistente ni se guarda nada: esas acciones no salen.
  bool Sirve(const Accion& accion) const {
    if (!browser_->GetProfile()->IsOffTheRecord()) {
      return true;
    }
    switch (accion.comando) {
      case kArchivo:
      case kNotas:
      case kEspaciosYEnlaces:
      case kSesionPropia:
      case kAsistente:
      case kResumir:
        return false;
      default:
        return true;
    }
  }

  // La acción que se está escribiendo por su nombre («nueva carpeta»,
  // «exportar mis»...), o nulo. Hacen falta dos palabras: con una sola es más
  // probable que se quiera buscar.
  const Accion* AccionEscrita(const std::u16string& buscado) const {
    if (buscado.find(u' ') == std::u16string::npos) {
      return nullptr;
    }
    for (const Accion& accion : kAcciones) {
      if (Sirve(accion) &&
          base::i18n::ToLower(std::u16string_view(EnEspanol() ? accion.es
                                                              : accion.en))
              .starts_with(buscado)) {
        return &accion;
      }
    }
    return nullptr;
  }

  void PonerAccion(const Accion& accion) {
    lista_->AddChildView(std::make_unique<Fila>(
        base::BindRepeating(&BarraComandos::Ejecutar, base::Unretained(this),
                            accion.comando),
        EnEspanol() ? accion.es : accion.en));
  }

  // Rehace la lista: la acción escrita por su nombre, si la hay; sugerencias, y
  // después las demás acciones.
  void Construir(const std::u16string& texto) {
    lista_->RemoveAllChildViews();
    const std::u16string buscado = Buscado(texto);
    const Accion* escrita = AccionEscrita(buscado);
    if (escrita) {
      PonerAccion(*escrita);
    }

    size_t sugerencias = 0;
    if (!buscado.empty()) {
      for (const AutocompleteMatch& coincidencia : autocompletado_->result()) {
        if (!coincidencia.destination_url.is_valid()) {
          continue;
        }
        PonerSugerencia(coincidencia);
        if (++sugerencias == kMaxSugerencias) {
          break;
        }
      }
    }

    const size_t max_acciones =
        buscado.empty() ? kMaxAcciones : kMaxAccionesConTexto;
    size_t puestas = escrita ? 1 : 0;
    for (const Accion& accion : kAcciones) {
      if (puestas == max_acciones) {
        break;
      }
      if (&accion == escrita || !Sirve(accion)) {
        continue;
      }
      const std::u16string_view nombre = EnEspanol() ? accion.es : accion.en;
      // Sin texto solo se enseñan las primeras; con texto, las que lo
      // contengan.
      if (!buscado.empty() &&
          base::i18n::ToLower(nombre).find(buscado) == std::u16string::npos) {
        continue;
      }
      PonerAccion(accion);
      ++puestas;
    }
    lista_->SetVisible(sugerencias + puestas > 0);
    if (GetWidget() && GetWidget()->widget_delegate()->AsBubbleDialogDelegate()) {
      GetWidget()->widget_delegate()->AsBubbleDialogDelegate()->SizeToContents();
    }
  }

  // Una sugerencia: el título (o la dirección) y, si es otra cosa, la
  // dirección en gris. Las pestañas abiertas dicen «Ir a la pestaña».
  void PonerSugerencia(const AutocompleteMatch& coincidencia) {
    const bool pestana =
        coincidencia.type == omnibox::AutocompleteMatchType::kOpenTab ||
        coincidencia.has_tab_match.value_or(false);
    std::u16string texto = coincidencia.description.empty()
                               ? coincidencia.contents
                               : coincidencia.description;
    if (!coincidencia.description.empty() && !coincidencia.contents.empty() &&
        coincidencia.contents != coincidencia.description) {
      // Las páginas internas, con su nombre de aquí, como en la barra de
      // direcciones.
      const std::u16string_view direccion = coincidencia.contents;
      texto += u"  ·  ";
      if (direccion.starts_with(u"chrome://")) {
        texto += u"rumba";
        texto += direccion.substr(6);
      } else {
        texto += direccion;
      }
    }
    if (pestana) {
      texto += EnEspanol() ? u"  ·  Ir a la pestaña" : u"  ·  Switch to tab";
    }
    auto fila = std::make_unique<Fila>(
        base::BindRepeating(&BarraComandos::AbrirSugerencia,
                            base::Unretained(this), coincidencia),
        texto);
    fila->SetImageModel(
        views::Button::STATE_NORMAL,
        ui::ImageModel::FromVectorIcon(
            coincidencia.GetVectorIcon(/*is_bookmark=*/false),
            ui::kColorIcon, kTamanoIcono));
    fila->SetElideBehavior(gfx::ELIDE_TAIL);
    lista_->AddChildView(std::move(fila));
  }

  // Abre una sugerencia: si ya está abierta en una pestaña, va a ella; si no,
  // la abre en una pestaña nueva del espacio actual.
  void AbrirSugerencia(const AutocompleteMatch& coincidencia) {
    const bool pestana =
        coincidencia.type == omnibox::AutocompleteMatchType::kOpenTab ||
        coincidencia.has_tab_match.value_or(false);
    NavigateParams params(browser_, coincidencia.destination_url,
                          coincidencia.transition);
    params.disposition =
        pestana ? ui::mojom::WindowOpenDisposition::kSwitchToTab
                : ui::mojom::WindowOpenDisposition::kNewForegroundTab;
    GetWidget()->Close();
    Navigate(&params);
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
    } else if (comando == kWebsSinEscudos) {
      chrome::ShowSettingsSubPage(browser, escudos::kPaginaExcepciones);
    } else if (comando == kAspecto) {
      chrome::ShowSettingsSubPage(browser, "appearance");
    } else if (comando == kArchivo) {
      biblioteca::Abrir(browser, biblioteca::kSeccionArchivo);
    } else if (comando == kNotas) {
      biblioteca::Abrir(browser, biblioteca::kSeccionNotas);
    } else if (comando == kEspaciosYEnlaces) {
      biblioteca::Abrir(browser, biblioteca::kSeccionEspacios);
    } else if (comando == kAsistente) {
      asistente::Abrir(browser);
    } else if (comando == kResumir) {
      asistente::Abrir(browser, asistente::kOrdenResumir);
    } else if (comando == kSesionPropia) {
      TabStripModel* modelo = browser->GetTabStripModel();
      if (const auto espacio = modelo->GetFocusedGroup()) {
        sesiones::PonerSesionPropia(modelo, *espacio,
                                    !sesiones::TieneSesionPropia(*espacio));
      }
    } else if (comando == kNuevaCarpeta) {
      TabStripModel* modelo = browser->GetTabStripModel();
      tabs::TabInterface* activa = modelo->GetActiveTab();
      if (activa && !activa->IsPinned()) {
        const std::string id = carpetas::Crear(modelo, {activa->GetHandle()});
        carpetas::PedirNombre(id);
        carpetas::Avisar();
      }
    } else if (comando == kCarpetaVacia) {
      TabStripModel* modelo = browser->GetTabStripModel();
      if (const auto espacio = modelo->GetFocusedGroup()) {
        carpetas::PedirNombre(carpetas::CrearVacia(modelo, *espacio));
        carpetas::Avisar();
      }
    } else if (comando == kFijar) {
      TabStripModel* modelo = browser->GetTabStripModel();
      tabs::TabInterface* activa = modelo->GetActiveTab();
      if (activa && !activa->IsPinned()) {
        carpetas::Fijar(modelo, {activa->GetHandle()},
                        !carpetas::FijadaEn(modelo, modelo->active_index()));
      }
    } else if (comando == kExportarEspacios) {
      importar_arc::ExportarArchivo(browser);
    } else if (comando == kImportarEspacios) {
      importar_arc::ImportarArchivo(browser);
#if BUILDFLAG(IS_WIN)
    } else if (comando == kCanalBeta || comando == kCanalEstable) {
      // El actualizador lee el canal del registro en cada comprobación. La
      // página «Acerca de» comprueba en cuanto se abre.
      base::ThreadPool::PostTask(
          FROM_HERE, {base::MayBlock()},
          base::BindOnce(&CambiarCanal, comando == kCanalBeta));
      chrome::ShowAboutChrome(browser);
#endif
    } else if (comando == kDividirConSiguiente || comando == kSepararVista ||
               comando == kIntercambiarVista) {
      VistaDividida(browser->GetTabStripModel(), comando);
    } else {
      chrome::ExecuteCommand(browser, comando);
    }
  }

#if BUILDFLAG(IS_WIN)
  // Canal de actualizaciones: «ap» en ClientState de Rumba (rumba/actualizador
  // /registro.h). Solo en instalaciones para el usuario; las de todo el equipo
  // las gestiona el administrador.
  static void CambiarCanal(bool beta) {
    if (!InstallUtil::IsPerUserInstall()) {
      return;
    }
    base::win::RegKey clave;
    if (clave.Create(HKEY_CURRENT_USER,
                     (std::wstring(rumba::actualizador::kClaveClientState) +
                      install_static::GetAppGuid())
                         .c_str(),
                     KEY_SET_VALUE | KEY_WOW64_32KEY) == ERROR_SUCCESS) {
      clave.WriteValue(L"ap", beta ? rumba::actualizador::kCanalBeta
                                   : rumba::actualizador::kCanalEstable);
    }
  }
#endif

  // Acciones de vista dividida sobre la pestaña activa.
  static void VistaDividida(TabStripModel* modelo, int comando) {
    const int activa = modelo->active_index();
    if (activa == TabStripModel::kNoTab) {
      return;
    }
    const std::optional<split_tabs::SplitTabId> vista =
        modelo->GetSplitForTab(activa);
    if (comando == kSepararVista) {
      if (vista) {
        modelo->RemoveSplit(*vista);
      }
      return;
    }
    if (comando == kIntercambiarVista) {
      if (vista) {
        modelo->ReverseTabsInSplit(*vista);
      }
      return;
    }
    // Con la siguiente pestaña del mismo espacio, si no está ya en otra vista.
    const int siguiente = activa + 1;
    if (vista || siguiente >= modelo->count() ||
        modelo->GetSplitForTab(siguiente) ||
        modelo->GetTabGroupForTab(siguiente) !=
            modelo->GetTabGroupForTab(activa) ||
        modelo->IsTabPinned(siguiente) != modelo->IsTabPinned(activa)) {
      return;
    }
    modelo->AddToNewSplit(
        {siguiente},
        split_tabs::SplitTabVisualData(split_tabs::SplitTabLayout::kSideBySide),
        split_tabs::SplitTabCreatedSource::kTabContextMenu);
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
  std::unique_ptr<AutocompleteController> autocompletado_;
  base::ScopedObservation<AutocompleteController,
                          AutocompleteController::Observer>
      observacion_{this};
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
