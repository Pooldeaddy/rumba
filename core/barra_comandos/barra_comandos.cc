#include "rumba/barra_comandos/barra_comandos.h"

#include <algorithm>
#include <map>
#include <memory>
#include <optional>
#include <string>
#include <vector>

#include "base/functional/bind.h"
#include "base/functional/callback.h"
#include "base/i18n/case_conversion.h"
#include "base/memory/raw_ptr.h"
#include "base/memory/raw_ptr_exclusion.h"
#include "base/memory/weak_ptr.h"
#include "base/strings/utf_string_conversions.h"
#include "base/scoped_observation.h"
#include "base/strings/string_util.h"
#include "build/build_config.h"
#include "chrome/app/chrome_command_ids.h"
#include "chrome/browser/autocomplete/autocomplete_classifier_factory.h"
#include "chrome/browser/autocomplete/chrome_autocomplete_provider_client.h"
#include "chrome/browser/autocomplete/chrome_autocomplete_scheme_classifier.h"
#include "chrome/browser/browser_process.h"
#include "chrome/browser/profiles/profile.h"
#include "chrome/browser/ui/tabs/vertical_tab_strip_state_controller.h"
#include "chrome/browser/ui/views/frame/browser_view.h"
#include "chrome/browser/ui/views/frame/vertical_tab_strip_region_view.h"
#include "components/prefs/pref_service.h"
#include "chrome/browser/ui/browser_commands.h"
#include "chrome/browser/ui/browser_window/public/browser_window_interface.h"
#include "chrome/browser/ui/chrome_pages.h"
#include "chrome/browser/ui/navigator/browser_navigator.h"
#include "chrome/browser/ui/navigator/browser_navigator_params.h"
#include "chrome/browser/ui/tabs/split_tab_metrics.h"
#include "chrome/browser/ui/tabs/tab_strip_model.h"
#include "components/split_tabs/split_tab_id.h"
#include "components/split_tabs/split_tab_visual_data.h"
#include "components/tabs/public/split_tab_data.h"
#include "components/omnibox/browser/autocomplete_classifier.h"
#include "components/omnibox/browser/autocomplete_controller.h"
#include "components/omnibox/browser/autocomplete_controller_config.h"
#include "components/omnibox/browser/autocomplete_input.h"
#include "components/omnibox/browser/autocomplete_provider.h"
#include "components/omnibox/browser/autocomplete_result.h"
#include "components/omnibox/browser/autocomplete_match.h"
#include "chrome/app/vector_icons/vector_icons.h"
#include "base/task/cancelable_task_tracker.h"
#include "chrome/browser/favicon/favicon_service_factory.h"
#include "chrome/browser/history/top_sites_factory.h"
#include "components/favicon/core/favicon_service.h"
#include "components/favicon_base/favicon_types.h"
#include "components/keyed_service/core/service_access_type.h"
#include "ui/views/controls/label.h"
#include "components/history/core/browser/top_sites.h"
#include "components/vector_icons/vector_icons.h"
#include "rumba/asistente/abrir.h"
#include "rumba/aspecto/aspecto.h"
#include "rumba/barra_lateral/iconos.h"
#include "rumba/barra_comandos/acciones.h"
#include "rumba/barra_comandos/calculadora.h"
#include "base/strings/escape.h"
#include "base/strings/strcat.h"
#include "base/strings/string_number_conversions.h"
#include "components/omnibox/browser/vector_icons.h"
#include "rumba/biblioteca/abrir.h"
#include "rumba/captura/captura.h"
#include "rumba/carpetas/carpetas.h"
#include "rumba/carpetas/ir_a_fijada.h"
#include "rumba/paneles/paneles.h"
#include "rumba/atajos/atajos.h"
#include "rumba/sincro/servicio.h"
#include "rumba/voz/voz.h"
#include "rumba/concentracion/concentracion.h"
#include "rumba/concentracion/pildora.h"
#include "rumba/carpetas/datos_carpeta.h"
#include "rumba/escudos/excepciones.h"
#include "rumba/importar_arc/aviso.h"
#include "rumba/notas/notas.h"
#include "rumba/novedades/abrir.h"
#include "rumba/espacios/candado.h"
#include "rumba/recordatorios/avisos.h"
#include "rumba/recordatorios/interpretar.h"
#include "rumba/recordatorios/recordatorios.h"
#include "ui/base/clipboard/scoped_clipboard_writer.h"
#include "rumba/sesiones/sesiones_ventana.h"

#if BUILDFLAG(IS_WIN)
#include "base/task/thread_pool.h"
#include "base/win/registry.h"
#include "chrome/install_static/install_util.h"
#include "chrome/installer/util/install_util.h"
#include "rumba/actualizador/registro.h"
#elif BUILDFLAG(IS_MAC)
#include "rumba/actualizador/canal_mac.h"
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
#include "ui/views/border.h"
#include "ui/views/bubble/bubble_border.h"
#include "ui/views/style/typography.h"
#include "ui/views/accessibility/view_accessibility.h"
#include "ui/views/bubble/bubble_dialog_delegate_view.h"
#include "ui/views/controls/button/label_button.h"
#include "ui/views/controls/textfield/textfield.h"
#include "ui/views/controls/textfield/textfield_controller.h"
#include "ui/views/view.h"
#include "ui/views/layout/box_layout.h"
#include "ui/views/widget/widget.h"
#include "ui/views/widget/widget_delegate.h"
#include "rumba/idioma/idioma.h"

namespace rumba {

namespace {

using barra_comandos::Calcular;
using barra_comandos::Resultado;

bool EnEspanol() {
  return base::StartsWith(g_browser_process->GetApplicationLocale(), "es");
}

// Acciones que se pueden elegir escribiendo parte de su nombre.
struct Accion {
  const char16_t* es;
  const char16_t* en;
  int comando;  // Una de las acciones de Rumba de abajo, o un IDC_.
  // Solo en una tabla constante; los iconos viven siempre.
  RAW_PTR_EXCLUSION const gfx::VectorIcon* icono;
};

constexpr Accion kAcciones[] = {
    // Las primeras salen con la barra vacía.
    {u"Copiar la dirección de esta página", u"Copy this page's address",
     IDC_COPY_URL, &vector_icons::kLinkIcon},
    {u"Resumir esta página", u"Summarize this page", kResumir, &kIconoChispa},
    {u"Reabrir la pestaña cerrada", u"Reopen closed tab", IDC_RESTORE_TAB,
     &kHistoryIcon},
    {u"Vista dividida con una pestaña nueva", u"Split view with a new tab",
     IDC_NEW_SPLIT_TAB, &kSplitSceneIcon},
    {u"Añadir esta pestaña a favoritos (o quitarla)",
     u"Add this tab to favorites (or remove it)", kFijar, &kKeepIcon},
    {u"Buscar en esta página", u"Find in this page", IDC_FIND,
     &kFindInPageIcon},
    {u"Buscar entre las pestañas abiertas", u"Search open tabs",
     IDC_TAB_SEARCH, &kManageSearchIcon},
    {u"Modo oscuro para esta web", u"Dark mode for this website",
     IDC_RUMBA_MODO_OSCURO, &kIconoLuna},
    {u"Modo oscuro para todas las webs", u"Dark mode for all websites",
     IDC_RUMBA_MODO_OSCURO_TODAS, &kIconoLuna},
    {u"Ocultar o mostrar la barra lateral", u"Hide or show the sidebar",
     kOcultarBarra, &kDockToRightIcon},
    {u"Ir al lateral con el teclado (luego Tab, flechas e Intro)",
     u"Move keyboard focus to the sidebar (then Tab, arrows and Enter)",
     kIrAlLateral, &vector_icons::kKeyboardIcon},
    {u"Vista dividida con la pestaña siguiente",
     u"Split view with the next tab", kDividirConSiguiente, &kSplitSceneIcon},
    {u"Separar la vista dividida", u"Separate split view", kSepararVista,
     &kSplitSceneIcon},
    {u"Intercambiar los lados de la vista dividida", u"Swap split view sides",
     kIntercambiarVista, &kSplitSceneIcon},
    {u"Duplicar esta pestaña", u"Duplicate this tab", IDC_DUPLICATE_TAB,
     &vector_icons::kContentCopyIcon},
    {u"Cerrar esta pestaña", u"Close this tab", IDC_CLOSE_TAB, &kCloseIcon},
    {u"Nueva carpeta", u"New folder", kCarpetaVacia,
     &vector_icons::kFolderOpenIcon},
    {u"Nueva carpeta con esta pestaña", u"New folder with this tab",
     kNuevaCarpeta, &vector_icons::kFolderOpenIcon},
    {u"Asistente", u"Assistant", kAsistente, &kIconoChispa},
    {u"Traducir esta página", u"Translate this page", IDC_SHOW_TRANSLATE,
     &vector_icons::kGTranslateIcon},
    {u"Imprimir", u"Print", IDC_PRINT, &kPrintIcon},
    {u"Guardar la página como…", u"Save page as…", IDC_SAVE_PAGE,
     &kFileSaveIcon},
    {u"Ampliar (zoom +)", u"Zoom in", IDC_ZOOM_PLUS, &kZoomInIcon},
    {u"Reducir (zoom −)", u"Zoom out", IDC_ZOOM_MINUS, &kZoomOutIcon},
    {u"Tamaño normal (zoom 100 %)", u"Reset zoom (100%)", IDC_ZOOM_NORMAL,
     &kZoomInIcon},
    {u"Pantalla completa", u"Full screen", IDC_FULLSCREEN, &kFullscreenIcon},
    {u"Biblioteca", u"Library", kBiblioteca, &kIconoBiblioteca},
    {u"Pestañas archivadas", u"Archived tabs", kArchivo, &kTabIcon},
    {u"Notas", u"Notes", kNotas, &kNotesIcon},
    {u"Calendario y recordatorios", u"Calendar and reminders", kCalendario,
     &vector_icons::kCalendarTodayIcon},
    {u"Nota de esta web (con casillas)", u"Note for this site (with checkboxes)",
     kNotaDeEstaWeb, &kNotesIcon},
    {u"Candado en este espacio (ponerlo o quitarlo)",
     u"Lock this space (turn it on or off)", kBloquearEspacio,
     &vector_icons::kLockIcon},
    {u"Bloquear ahora los espacios con candado", u"Lock locked spaces now",
     kBloquearAhora, &vector_icons::kLockIcon},
    {u"Recuérdame esta pestaña dentro de una hora",
     u"Remind me of this tab in an hour", kRecordarPestanaHora,
     &vector_icons::kNotificationsIcon},
    {u"Recuérdame esta pestaña mañana", u"Remind me of this tab tomorrow",
     kRecordarPestanaManana, &vector_icons::kNotificationsIcon},
    {u"Recuérdame esta pestaña la semana que viene",
     u"Remind me of this tab next week", kRecordarPestanaSemana,
     &vector_icons::kNotificationsIcon},
    {u"Sesión separada para este espacio (ponerla o quitarla)",
     u"Separate session for this space (turn it on or off)", kSesionPropia,
     &kWebAssetIcon},
    {u"Espacios, sesiones y reglas de enlaces",
     u"Spaces, sessions and link rules", kEspaciosYEnlaces,
     &vector_icons::kLinkIcon},
    {u"Nueva ventana", u"New window", IDC_NEW_WINDOW, &kNewWindowIcon},
    {u"Nueva ventana de incógnito", u"New incognito window",
     IDC_NEW_INCOGNITO_WINDOW, &kIncognitoIcon},
    {u"Webs sin escudos", u"Websites without shields", kWebsSinEscudos,
     &kIconoEscudoContorno},
    {u"Aspecto: paleta de color",
     u"Appearance: color palette", kAspecto, &kBrushFilledIcon},
    {u"Historial", u"History", IDC_SHOW_HISTORY, &kHistoryIcon},
    {u"Descargas", u"Downloads", IDC_SHOW_DOWNLOADS, &kDownloadIcon},
    {u"Marcadores antiguos", u"Old bookmarks", IDC_SHOW_BOOKMARK_MANAGER, &kStarIcon},
    {u"Contraseñas", u"Passwords", IDC_SHOW_PASSWORD_MANAGER,
     &vector_icons::kPasswordManagerIcon},
    {u"Extensiones", u"Extensions", IDC_MANAGE_EXTENSIONS,
     &vector_icons::kChromeExtensionIcon},
    {u"Configuración", u"Settings", IDC_OPTIONS, &kSettingsIcon},
    {u"Borrar datos de navegación", u"Clear browsing data",
     IDC_CLEAR_BROWSING_DATA, &kDeleteIcon},
    {u"Administrador de tareas", u"Task manager",
     IDC_TASK_MANAGER_MAIN_MENU, &kSpeedIcon},
    {u"Herramientas para desarrolladores", u"Developer tools", IDC_DEV_TOOLS,
     &kCodeIcon},
    {u"Ver el código fuente", u"View page source", IDC_VIEW_SOURCE,
     &kCodeIcon},
    {u"Captura con notas (marcar, recortar, copiar)",
     u"Capture with notes (mark up, crop, copy)", kCaptura,
     &kScreenshotRegionIcon},
    {u"Leer en voz alta (la página o lo seleccionado)",
     u"Read aloud (the page or the selection)", kLeerEnVozAlta,
     &vector_icons::kVolumeUpIcon},
    {u"Dejar de leer en voz alta", u"Stop reading aloud", kDejarDeLeer,
     &vector_icons::kVolumeUpIcon},
    {u"Enviar esta pestaña a mis otros dispositivos",
     u"Send this tab to my other devices", kEnviarPestana,
     &vector_icons::kDevicesIcon},
    {u"Añadir esta web como panel del lateral",
     u"Add this site as a sidebar panel", kPanelWeb, &kIconoFlotante},
    {u"WhatsApp en un panel del lateral", u"WhatsApp in a sidebar panel",
     kPanelWhatsApp, &kIconoFlotante},
    {u"Telegram en un panel del lateral", u"Telegram in a sidebar panel",
     kPanelTelegram, &kIconoFlotante},
    {u"Barra de direcciones en el lateral", u"Address bar in the sidebar",
     kDireccionAlLateral, &vector_icons::kSearchIcon},
    {u"Barra de direcciones arriba", u"Address bar at the top",
     kDireccionArriba, &vector_icons::kSearchIcon},
    {u"Concentrarme 25 minutos (modo concentración)",
     u"Focus for 25 minutes (focus mode)", kConcentrarme25,
     &kTimerIcon},
    {u"Concentrarme 50 minutos (modo concentración)",
     u"Focus for 50 minutes (focus mode)", kConcentrarme50,
     &kTimerIcon},
    {u"Dejar de concentrarme", u"Stop focusing", kDejarDeConcentrarme,
     &kTimerIcon},
    {u"Importar desde Arc", u"Import from Arc", kImportarArc,
     &kIconoImportar},
    {u"Importar desde otro navegador (Chrome, Edge, Firefox…)",
     u"Import from another browser (Chrome, Edge, Firefox…)",
     IDC_IMPORT_SETTINGS, &kIconoImportar},
    {u"Exportar mis espacios a un archivo", u"Export my spaces to a file",
     kExportarEspacios, &kFileSaveIcon},
    {u"Importar espacios de un archivo", u"Import spaces from a file",
     kImportarEspacios, &kIconoImportar},
    {u"Recuperar espacios de una copia", u"Restore spaces from a backup",
     kRecuperarEspacios, &kIconoImportar},
    {u"Novedades de Rumba", u"What’s new in Rumba", kNovedades, &kIconoChispa},
#if BUILDFLAG(IS_WIN) || BUILDFLAG(IS_MAC)
    {u"Recibir las versiones beta de Rumba", u"Get Rumba beta versions",
     kCanalBeta, &kSpeedIcon},
    {u"Volver a las versiones estables de Rumba",
     u"Go back to Rumba stable versions", kCanalEstable, &kSpeedIcon},
#endif
    {u"Exportar mis favoritos para otro navegador (HTML)",
     u"Export my favorites for another browser (HTML)", kExportarFavoritos,
     &kFileSaveIcon},
    {u"Pasar mis marcadores antiguos al lateral",
     u"Copy my old bookmarks to the sidebar", kTraerMarcadores,
     &vector_icons::kFolderOpenIcon},
    {u"Exportar contraseñas (desde el gestor de contraseñas)",
     u"Export passwords (from the password manager)",
     IDC_SHOW_PASSWORD_MANAGER, &vector_icons::kPasswordManagerIcon},
};

// Con la barra vacía: las webs que más usas y unas pocas acciones.
constexpr size_t kMaxMasVisitadas = 4;
constexpr size_t kMaxAcciones = 4;
// Con texto escrito: sugerencias primero y menos acciones.
constexpr size_t kMaxSugerencias = 6;
constexpr size_t kMaxNotas = 3;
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

#if BUILDFLAG(IS_WIN)
// Canal de actualizaciones: «ap» en ClientState de Rumba (rumba/actualizador
// /registro.h). Solo en instalaciones para el usuario; las de todo el equipo
// las gestiona el administrador.
void CambiarCanal(bool beta) {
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
void VistaDividida(TabStripModel* modelo, int comando) {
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
  // Si la activa ya está dividida, la de después de la vista entra como una
  // más (hasta cuatro).
  if (vista) {
    const std::vector<tabs::TabInterface*> juntas =
        modelo->GetSplitData(*vista)->ListTabs();
    const int tras = modelo->GetIndexOfTab(juntas.back()) + 1;
    if (static_cast<int>(juntas.size()) >= split_tabs::kRumbaMaxPaneles ||
        tras >= modelo->count() || modelo->GetSplitForTab(tras) ||
        modelo->GetTabGroupForTab(tras) != modelo->GetTabGroupForTab(activa) ||
        modelo->IsTabPinned(tras) != modelo->IsTabPinned(activa)) {
      return;
    }
    modelo->RumbaAnadirADivision(*vista, modelo->GetTabAtIndex(tras),
                                 /*al_principio=*/false);
    return;
  }
  const int siguiente = activa + 1;
  if (siguiente >= modelo->count() ||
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

// Una fila de la lista. Con las flechas se pasa a la de arriba o la de abajo.
class Fila : public views::LabelButton {
  METADATA_HEADER(Fila, views::LabelButton)

 public:
  Fila(PressedCallback pulsar, const std::u16string& texto)
      : views::LabelButton(std::move(pulsar), texto) {
    SetHorizontalAlignment(gfx::ALIGN_LEFT);
    SetBorder(views::CreateEmptyBorder(gfx::Insets::VH(0, 6)));
    SetMinSize(gfx::Size(0, 30));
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
    // En Mac, Intro no pulsa el botón que tiene el foco: solo el espacio.
    if (tecla.key_code() == ui::VKEY_RETURN) {
      NotifyClick(tecla);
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
    texto_->SetPlaceholderText(idioma::Texto(u"Busca o escribe una dirección", u"Search or enter address"));
    texto_->GetViewAccessibility().SetName(
        idioma::Texto(u"Barra de comandos", u"Command bar"));
    texto_->SetBorder(nullptr);
    texto_->SetFontList(texto_->GetFontList().DeriveWithSizeDelta(3));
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

    // Las webs que más usas, para abrirlas sin escribir.
    if (!browser_->GetProfile()->IsOffTheRecord()) {
      if (scoped_refptr<history::TopSites> mas =
              TopSitesFactory::GetForProfile(browser_->GetProfile())) {
        mas->GetMostVisitedURLs(base::BindOnce(&BarraComandos::AlTenerMasVisitadas,
                                               weak_factory_.GetWeakPtr()));
      }
      // Las notas, para buscarlas también.
      notas::Obtener(browser_->GetProfile(),
                     base::BindOnce(&BarraComandos::AlTenerNotas,
                                    weak_factory_.GetWeakPtr()));
    }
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
    Construir(escrito_);
    Completar();
  }

  views::Textfield* texto() { return texto_; }

  // views::TextfieldController:
  void ContentsChanged(views::Textfield* sender,
                       const std::u16string& nuevo) override {
    escrito_ = nuevo;
    Filtrar(nuevo);
  }

  bool HandleKeyEvent(views::Textfield* sender,
                      const ui::KeyEvent& tecla) override {
    if (tecla.type() != ui::EventType::kKeyPressed) {
      return false;
    }
    // Al borrar no se vuelve a completar lo que se acaba de quitar.
    borrando_ = tecla.key_code() == ui::VKEY_BACK ||
                tecla.key_code() == ui::VKEY_DELETE;
    if (tecla.key_code() == ui::VKEY_RETURN) {
      // Como en la barra de direcciones: la primera sugerencia, si la hay. Antes
      // va la cuenta (se copia el resultado) y la acción que se está
      // escribiendo por su nombre.
      const AutocompleteResult& resultado = autocompletado_->result();
      if (const auto cuenta = Calcular(escrito_, EnEspanol())) {
        Copiar(cuenta->valor);
      } else if (const auto recordatorio = Recordatorio(escrito_)) {
        if (recordatorio->cuando) {
          CrearRecordatorio(*recordatorio);
        }
      } else if (const Accion* accion = AccionEscrita(Buscado(escrito_))) {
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
        AutocompleteInput entrada(
            texto, metrics::OmniboxEventProto::OTHER,
            ChromeAutocompleteSchemeClassifier(browser_->GetProfile()));
        entrada.set_prevent_inline_autocomplete(borrando_);
        autocompletado_->Start(entrada);
      }
    }
    Construir(texto);
  }

  static std::u16string Buscado(std::u16string_view texto) {
    return base::i18n::ToLower(base::TrimWhitespace(texto, base::TRIM_ALL));
  }

  // En incógnito no hay asistente ni se guarda nada: esas acciones no salen.
  bool Sirve(const Accion& accion) const {
    switch (accion.comando) {
      case kConcentrarme25:
      case kConcentrarme50:
        return !concentracion::Activa(browser_->GetProfile()->GetPrefs());
      case kDejarDeConcentrarme:
        return concentracion::Activa(browser_->GetProfile()->GetPrefs());
      case kDejarDeLeer:
        return voz::Leyendo();
      case kDireccionAlLateral:
      case kDireccionArriba:
        return browser_->GetProfile()->GetPrefs()->GetBoolean(
                   kPrefDireccionEnLateral) ==
               (accion.comando == kDireccionArriba);
      case kEnviarPestana: {
        sincro::Servicio* servicio =
            browser_->GetProfile()->IsOffTheRecord()
                ? nullptr
                : sincro::Servicio::De(browser_->GetProfile());
        return servicio &&
               servicio->estado() != sincro::Servicio::Estado::kApagada;
      }
    }
    if (!browser_->GetProfile()->IsOffTheRecord()) {
      return true;
    }
    switch (accion.comando) {
      case kBiblioteca:
      case kArchivo:
      case kNotas:
      case kEspaciosYEnlaces:
      case kSesionPropia:
      case kAsistente:
      case kResumir:
      case kCaptura:
      case kPanelWeb:
      case kPanelWhatsApp:
      case kPanelTelegram:
      case kCalendario:
      case kRecordarPestanaHora:
      case kRecordarPestanaManana:
      case kRecordarPestanaSemana:
      case kNotaDeEstaWeb:
      case kBloquearEspacio:
      case kBloquearAhora:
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
          base::i18n::ToLower(std::u16string_view(idioma::Texto(accion.es,
                                                              accion.en)))
              .starts_with(buscado)) {
        return &accion;
      }
    }
    return nullptr;
  }

  void PonerAccion(const Accion& accion) {
    Fila* fila = lista_->AddChildView(std::make_unique<Fila>(
        base::BindRepeating(&BarraComandos::Ejecutar, base::Unretained(this),
                            accion.comando),
        idioma::Texto(accion.es, accion.en)));
    if (accion.icono) {
      fila->SetImageModel(views::Button::STATE_NORMAL,
                          ui::ImageModel::FromVectorIcon(
                              *accion.icono, ui::kColorIcon, kTamanoIcono));
    }
  }

  // Un título pequeño en gris sobre un grupo de la lista.
  void PonerTitulo(const std::u16string& titulo) {
    auto* etiqueta = lista_->AddChildView(std::make_unique<views::Label>(
        titulo, views::style::CONTEXT_LABEL, views::style::STYLE_SECONDARY));
    etiqueta->SetHorizontalAlignment(gfx::ALIGN_LEFT);
    etiqueta->SetFontList(etiqueta->font_list().DeriveWithSizeDelta(-1));
    etiqueta->SetBorder(views::CreateEmptyBorder(gfx::Insets::TLBR(6, 6, 2, 6)));
  }

  // El icono de la web (o, mientras llega, el genérico).
  ui::ImageModel IconoDe(const GURL& url, const gfx::VectorIcon& generico) {
    const GURL clave = url.GetWithEmptyPath();
    if (const auto it = iconos_.find(clave);
        it != iconos_.end() && !it->second.IsEmpty()) {
      return ui::ImageModel::FromImage(it->second);
    }
    if (!iconos_.contains(clave)) {
      iconos_[clave] = gfx::Image();
      if (favicon::FaviconService* servicio =
              FaviconServiceFactory::GetForProfile(
                  browser_->GetProfile(), ServiceAccessType::EXPLICIT_ACCESS)) {
        servicio->GetFaviconImageForPageURL(
            url,
            base::BindOnce(&BarraComandos::AlTenerIcono,
                           weak_factory_.GetWeakPtr(), clave),
            &tareas_iconos_);
      }
    }
    return ui::ImageModel::FromVectorIcon(generico, ui::kColorIcon,
                                          kTamanoIcono);
  }

  void AlTenerIcono(const GURL& clave,
                    const favicon_base::FaviconImageResult& resultado) {
    if (resultado.image.IsEmpty()) {
      return;
    }
    iconos_[clave] = resultado.image;
    Reconstruir();
  }

  void AlTenerMasVisitadas(const history::MostVisitedURLList& lista) {
    mas_visitadas_.clear();
    for (const history::MostVisitedURL& una : lista) {
      if (una.url.SchemeIsHTTPOrHTTPS()) {
        mas_visitadas_.push_back(una);
      }
      if (mas_visitadas_.size() == kMaxMasVisitadas) {
        break;
      }
    }
    Reconstruir();
  }

  // Si no se está eligiendo en la lista (no se le cambia debajo).
  void Reconstruir() {
    if (GetFocusManager() &&
        lista_->Contains(GetFocusManager()->GetFocusedView())) {
      return;
    }
    Construir(escrito_);
  }

  // Completa en el cuadro, en gris seleccionado, la web que se está
  // escribiendo, como la barra de direcciones: «you» → «youtube.com».
  // Intro la abre; seguir escribiendo la sustituye.
  void Completar() {
    // Una cuenta no se completa: «2+3» no es el principio de una web.
    if (Calcular(escrito_, EnEspanol())) {
      return;
    }
    const std::u16string mostrado(texto_->GetText());
    const gfx::Range seleccion = texto_->GetSelectedRange();
    const bool con_completado =
        mostrado != escrito_ && mostrado.starts_with(escrito_) &&
        seleccion.GetMin() == escrito_.size() &&
        seleccion.GetMax() == mostrado.size();
    if (mostrado != escrito_ && !con_completado) {
      return;
    }
    const AutocompleteMatch* primera =
        autocompletado_->result().default_match();
    std::u16string completado;
    if (!borrando_ && !escrito_.empty() && primera &&
        primera->allowed_to_be_default_match &&
        !primera->inline_autocompletion.empty()) {
      completado = primera->inline_autocompletion;
    }
    const std::u16string nuevo = escrito_ + completado;
    if (nuevo == mostrado) {
      return;
    }
    texto_->SetText(nuevo);
    texto_->SetSelectedRange(gfx::Range(nuevo.size(), escrito_.size()));
  }

  // Rehace la lista: la acción escrita por su nombre, si la hay; sugerencias, y
  // después las demás acciones.
  void Construir(const std::u16string& texto) {
    lista_->RemoveAllChildViews();
    const std::u16string buscado = Buscado(texto);
    const bool es = EnEspanol();
    const Accion* escrita = AccionEscrita(buscado);
    size_t calculos = 0;
    if (const auto cuenta = Calcular(texto, es)) {
      PonerCuenta(*cuenta);
      ++calculos;
    }
    if (escrita) {
      PonerAccion(*escrita);
    }

    size_t visitadas = 0;
    if (buscado.empty() && !mas_visitadas_.empty()) {
      PonerTitulo(idioma::Texto(u"Las que más usas", u"Most visited"));
      for (const history::MostVisitedURL& una : mas_visitadas_) {
        AutocompleteMatch coincidencia;
        coincidencia.destination_url = una.url;
        coincidencia.transition = ui::PAGE_TRANSITION_AUTO_BOOKMARK;
        coincidencia.description =
            una.title.empty() ? base::UTF8ToUTF16(una.url.host()) : una.title;
        coincidencia.contents = base::UTF8ToUTF16(una.url.host());
        PonerSugerencia(coincidencia);
        ++visitadas;
      }
      PonerTitulo(idioma::Texto(u"Acciones", u"Actions"));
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

    // Las notas que lo contienen, en el título o en el texto.
    size_t con_notas = 0;
    if (buscado.size() >= 2) {
      for (const notas::Nota& nota : notas_) {
        const std::u16string titulo = base::UTF8ToUTF16(nota.titulo);
        if (base::i18n::ToLower(titulo).find(buscado) == std::u16string::npos &&
            base::i18n::ToLower(base::UTF8ToUTF16(nota.texto)).find(buscado) ==
                std::u16string::npos) {
          continue;
        }
        PonerNota(nota);
        if (++con_notas == kMaxNotas) {
          break;
        }
      }
    }

    // «Recuérdame…»: un recordatorio.
    size_t recordatorios = 0;
    const auto recordatorio = Recordatorio(texto);
    if (recordatorio) {
      PonerRecordatorio(*recordatorio);
      recordatorios = 1;
    }

    // Tres palabras o más: buscarlo en el historial por recuerdo, con la IA.
    size_t recordar = 0;
    if (!escrita && !recordatorio && !browser_->GetProfile()->IsOffTheRecord() &&
        std::ranges::count(base::CollapseWhitespace(buscado, true), u' ') >= 2) {
      PonerRecordar(base::CollapseWhitespace(texto, true));
      recordar = 1;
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
      const std::u16string_view nombre = idioma::Texto(accion.es, accion.en);
      // Sin texto solo se enseñan las primeras; con texto, las que lo
      // contengan.
      if (!buscado.empty() &&
          base::i18n::ToLower(nombre).find(buscado) == std::u16string::npos) {
        continue;
      }
      PonerAccion(accion);
      ++puestas;
    }
    lista_->SetVisible(calculos + visitadas + sugerencias + con_notas +
                           recordatorios + recordar + puestas >
                       0);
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
      texto += idioma::Texto(u"  ·  Ir a la pestaña", u"  ·  Switch to tab");
    }
    auto fila = std::make_unique<Fila>(
        base::BindRepeating(&BarraComandos::AbrirSugerencia,
                            base::Unretained(this), coincidencia),
        texto);
    // Las webs, con su icono; las búsquedas y demás, con el suyo.
    const bool es_web = coincidencia.destination_url.SchemeIsHTTPOrHTTPS() &&
                        !AutocompleteMatch::IsSearchType(coincidencia.type);
    const gfx::VectorIcon& generico =
        coincidencia.GetVectorIcon(/*is_bookmark=*/false);
    fila->SetImageModel(
        views::Button::STATE_NORMAL,
        es_web ? IconoDe(coincidencia.destination_url, generico)
               : ui::ImageModel::FromVectorIcon(generico, ui::kColorIcon,
                                                kTamanoIcono));
    fila->SetElideBehavior(gfx::ELIDE_TAIL);
    lista_->AddChildView(std::move(fila));
  }

  // El resultado de una cuenta o una conversión: Intro o un clic lo copian.
  void PonerCuenta(const Resultado& cuenta) {
    auto fila = std::make_unique<Fila>(
        base::BindRepeating(&BarraComandos::Copiar, base::Unretained(this),
                            cuenta.valor),
        cuenta.texto + (idioma::Texto(u"  ·  Intro para copiar", u"  ·  Enter to copy")));
    fila->SetImageModel(views::Button::STATE_NORMAL,
                        ui::ImageModel::FromVectorIcon(
                            omnibox::kCalculatorChromeRefreshOldIcon, ui::kColorIcon,
                            kTamanoIcono));
    lista_->AddChildView(std::move(fila));
  }

  void Copiar(const std::u16string& valor) {
    ui::ScopedClipboardWriter(ui::ClipboardBuffer::kCopyPaste).WriteText(valor);
    GetWidget()->Close();
  }

  void AlTenerNotas(std::vector<notas::Nota> todas) {
    notas_ = std::move(todas);
    Reconstruir();
  }

  // Una nota: su título (o el principio del texto) y «Nota».
  void PonerNota(const notas::Nota& nota) {
    std::u16string titulo = base::UTF8ToUTF16(nota.titulo);
    if (titulo.empty()) {
      titulo = base::UTF8ToUTF16(nota.texto.substr(0, 60));
    }
    auto fila = std::make_unique<Fila>(
        base::BindRepeating(&BarraComandos::AbrirNota, base::Unretained(this),
                            nota.id),
        titulo + (idioma::Texto(u"  ·  Nota", u"  ·  Note")));
    fila->SetImageModel(views::Button::STATE_NORMAL,
                        ui::ImageModel::FromVectorIcon(
                            kNotesIcon, ui::kColorIcon,
                            kTamanoIcono));
    fila->SetElideBehavior(gfx::ELIDE_TAIL);
    lista_->AddChildView(std::move(fila));
  }

  // Lo escrito, si pide un recordatorio («recuérdame…»).
  std::optional<recordatorios::Interpretado> Recordatorio(
      const std::u16string& texto) const {
    if (browser_->GetProfile()->IsOffTheRecord()) {
      return std::nullopt;
    }
    return recordatorios::Interpretar(texto, base::Time::Now());
  }

  // «Recordatorio: llamar a Ana · mañana a las 17:00».
  void PonerRecordatorio(const recordatorios::Interpretado& r) {
    std::u16string texto;
    if (r.pestana) {
      texto = idioma::Texto(u"Recordarme esta pestaña", u"Remind me of this tab");
    } else {
      texto = base::StrCat({idioma::Texto(u"Recordatorio: ", u"Reminder: "),
                            r.que.empty() ? u"…" : r.que});
    }
    texto += u"  ·  ";
    texto += r.cuando
                 ? recordatorios::Describir(*r.cuando, base::Time::Now())
                 : idioma::Texto(
                       u"di cuándo: mañana, a las 5, en 20 minutos…",
                       u"say when: tomorrow, at 5pm, in 20 minutes…");
    auto fila = std::make_unique<Fila>(
        base::BindRepeating(&BarraComandos::CrearRecordatorio,
                            base::Unretained(this), r),
        texto);
    fila->SetImageModel(views::Button::STATE_NORMAL,
                        ui::ImageModel::FromVectorIcon(
                            vector_icons::kNotificationsIcon, ui::kColorIcon,
                            kTamanoIcono));
    fila->SetElideBehavior(gfx::ELIDE_TAIL);
    lista_->AddChildView(std::move(fila));
  }

  void CrearRecordatorio(const recordatorios::Interpretado& r) {
    if (!r.cuando || (!r.pestana && r.que.empty())) {
      return;
    }
    BrowserWindowInterface* browser = browser_;
    GetWidget()->Close();
    if (r.pestana) {
      recordatorios::PosponerActiva(browser, *r.cuando);
    } else {
      recordatorios::Crear(browser, r.que, *r.cuando);
    }
  }

  // «Buscar en mi historial con IA: …»: abre Recordar en la Biblioteca.
  void PonerRecordar(const std::u16string& texto) {
    auto fila = std::make_unique<Fila>(
        base::BindRepeating(&BarraComandos::AbrirRecordar,
                            base::Unretained(this), texto),
        (idioma::Texto(u"Buscar en mi historial con IA: «", u"Search my history with AI: “")) +
            texto + (idioma::Texto(u"»", u"”")));
    fila->SetImageModel(views::Button::STATE_NORMAL,
                        ui::ImageModel::FromVectorIcon(
                            kIconoChispa, ui::kColorIcon, kTamanoIcono));
    fila->SetElideBehavior(gfx::ELIDE_TAIL);
    lista_->AddChildView(std::move(fila));
  }

  void AbrirRecordar(const std::u16string& texto) {
    BrowserWindowInterface* browser = browser_;
    GetWidget()->Close();
    biblioteca::Abrir(
        browser,
        base::StrCat({"recordar/", base::EscapeAllExceptUnreserved(
                                       base::UTF16ToUTF8(texto))})
            .c_str());
  }

  void AbrirNota(const std::string& id) {
    BrowserWindowInterface* browser = browser_;
    GetWidget()->Close();
    biblioteca::Abrir(browser,
                      base::StrCat({biblioteca::kSeccionNotas, "/", id}).c_str());
  }

  // Abre una sugerencia: si ya está abierta en una pestaña, va a ella; si no,
  // la abre en una pestaña nueva del espacio actual.
  void AbrirSugerencia(const AutocompleteMatch& coincidencia) {
    if (carpetas::IrAFijada(browser_, coincidencia.destination_url)) {
      GetWidget()->Close();
      return;
    }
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
    } else {
      EjecutarAccion(browser, comando);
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
    if (carpetas::IrAFijada(browser_, coincidencia.destination_url)) {
      GetWidget()->Close();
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
  // Lo que ha escrito la persona, sin lo completado.
  std::u16string escrito_;
  bool borrando_ = false;
  std::vector<history::MostVisitedURL> mas_visitadas_;
  std::vector<notas::Nota> notas_;
  std::map<GURL, gfx::Image> iconos_;
  base::CancelableTaskTracker tareas_iconos_;
  base::WeakPtrFactory<BarraComandos> weak_factory_{this};
};

BEGIN_METADATA(BarraComandos)
END_METADATA

}  // namespace

void PublicarAccionesParaAtajos(BrowserWindowInterface* browser) {
  Profile* const perfil = browser->GetProfile();
  if (perfil->IsOffTheRecord()) {
    return;
  }
  base::ListValue lista;
  for (const Accion& accion : kAcciones) {
    lista.Append(base::DictValue()
                     .Set("c", accion.comando)
                     .Set("es", base::UTF16ToUTF8(accion.es))
                     .Set("en", base::UTF16ToUTF8(accion.en)));
  }
  PrefService* const prefs = perfil->GetPrefs();
  if (prefs->GetList(atajos::kPrefAcciones) != lista) {
    prefs->SetList(atajos::kPrefAcciones, std::move(lista));
  }
}

bool AtajoPropio(BrowserWindowInterface* browser, int tecla, int mods) {
  // Mientras se elige un atajo en la Biblioteca, las teclas son para ella.
  if (content::WebContents* web =
          browser->GetTabStripModel()->GetActiveWebContents()) {
    const GURL& url = web->GetLastCommittedURL();
    if (url.host() == "rumba-biblioteca" && url.ref() == "atajos") {
      return false;
    }
  }
  const std::optional<int> comando =
      atajos::Buscar(browser->GetProfile()->GetPrefs(), tecla, mods);
  if (!comando) {
    return false;
  }
  EjecutarAccion(browser, *comando);
  return true;
}

void EjecutarAccion(BrowserWindowInterface* browser, int comando) {
  if (comando == kOcultarBarra || comando == kIrAlLateral) {
    auto* estado = tabs::VerticalTabStripStateController::From(browser);
    if (comando == kOcultarBarra) {
      if (estado) {
        estado->RumbaAlternarOculto();
      }
      return;
    }
    // El lateral, si estaba oculto, se enseña para poder recorrerlo.
    if (estado && estado->RumbaOculto()) {
      estado->RumbaAlternarOculto();
    }
    BrowserView* ventana = BrowserView::GetBrowserViewForBrowser(browser);
    if (ventana && ventana->RumbaLateral()) {
      ventana->RumbaLateral()->SetPaneFocusAndFocusDefault();
    }
    return;
  }
  if (comando == kImportarArc) {
    // Lo atiende el selector de espacios de la ventana.
    importar_arc::Pedir(browser->GetProfile());
  } else if (comando == kWebsSinEscudos) {
    chrome::ShowSettingsSubPage(browser, escudos::kPaginaExcepciones);
  } else if (comando == kAspecto) {
    chrome::ShowSettingsSubPage(browser, "appearance");
  } else if (comando == kBiblioteca) {
    biblioteca::Abrir(browser);
  } else if (comando == kArchivo) {
    biblioteca::Abrir(browser, biblioteca::kSeccionArchivo);
  } else if (comando == kNotas) {
    biblioteca::Abrir(browser, biblioteca::kSeccionNotas);
  } else if (comando == kCalendario) {
    biblioteca::Abrir(browser, "calendario");
  } else if (comando == kBloquearEspacio) {
    candado::AlternarEnActivo(browser);
  } else if (comando == kBloquearAhora) {
    candado::BloquearAhora(browser->GetProfile());
  } else if (comando == kNotaDeEstaWeb) {
    content::WebContents* web =
        browser->GetTabStripModel()->GetActiveWebContents();
    const GURL url = web ? web->GetLastCommittedURL() : GURL();
    if (url.SchemeIsHTTPOrHTTPS()) {
      biblioteca::Abrir(
          browser,
          ("notas/web/" + base::EscapeAllExceptUnreserved(url.spec())).c_str());
    } else {
      biblioteca::Abrir(browser, biblioteca::kSeccionNotas);
    }
  } else if (comando == kRecordarPestanaHora ||
             comando == kRecordarPestanaManana ||
             comando == kRecordarPestanaSemana) {
    const base::Time ahora = base::Time::Now();
    std::optional<base::Time> cuando = ahora + base::Hours(1);
    if (comando == kRecordarPestanaManana) {
      cuando = recordatorios::Dia(ahora, 1, 9, 0);
    } else if (comando == kRecordarPestanaSemana) {
      base::Time::Exploded hoy;
      ahora.LocalExplode(&hoy);
      int faltan = (8 - hoy.day_of_week) % 7;
      cuando = recordatorios::Dia(ahora, faltan == 0 ? 7 : faltan, 9, 0);
    }
    if (cuando) {
      recordatorios::PosponerActiva(browser, *cuando);
    }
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
  } else if (comando == kExportarFavoritos) {
    importar_arc::ExportarHtml(browser);
  } else if (comando == kTraerMarcadores) {
    importar_arc::TraerMarcadores(browser);
  } else if (comando == kImportarEspacios) {
    importar_arc::ImportarArchivo(browser);
  } else if (comando == kRecuperarEspacios) {
    importar_arc::RecuperarArchivo(browser);
  } else if (comando == kNovedades) {
    novedades::Abrir(browser);
#if BUILDFLAG(IS_WIN)
  } else if (comando == kCanalBeta || comando == kCanalEstable) {
    // El actualizador lee el canal del registro en cada comprobación. La
    // página «Acerca de» comprueba en cuanto se abre.
    base::ThreadPool::PostTask(
        FROM_HERE, {base::MayBlock()},
        base::BindOnce(&CambiarCanal, comando == kCanalBeta));
    chrome::ShowAboutChrome(browser);
#elif BUILDFLAG(IS_MAC)
  } else if (comando == kCanalBeta || comando == kCanalEstable) {
    // El navegador le dice el canal al actualizador cada vez que se registra.
    actualizador::PonerCanalBeta(comando == kCanalBeta);
    chrome::ShowAboutChrome(browser);
#endif
  } else if (comando == kDividirConSiguiente || comando == kSepararVista ||
             comando == kIntercambiarVista) {
    VistaDividida(browser->GetTabStripModel(), comando);
  } else if (comando == kNuevoEspacio) {
    if (const auto espacio = browser->GetTabStripModel()->GetFocusedGroup()) {
      carpetas::Pedir(*espacio, carpetas::Peticion::kNuevoEspacio);
    }
  } else if (comando == kEnviarPestana) {
    if (content::WebContents* web =
            browser->GetTabStripModel()->GetActiveWebContents()) {
      if (sincro::Servicio* servicio =
              sincro::Servicio::De(browser->GetProfile())) {
        servicio->EnviarPestana(web->GetLastCommittedURL(),
                                base::UTF16ToUTF8(web->GetTitle()));
      }
    }
  } else if (comando == kLeerEnVozAlta) {
    voz::LeerEnVozAlta(browser);
  } else if (comando == kDejarDeLeer) {
    voz::Parar();
  } else if (comando == kPanelWhatsApp || comando == kPanelTelegram) {
    paneles::AbrirConocida(browser, browser->GetProfile()->GetPrefs(),
                           comando == kPanelWhatsApp ? paneles::kWhatsApp
                                                     : paneles::kTelegram);
  } else if (comando == kPanelWeb) {
    if (content::WebContents* web =
            browser->GetTabStripModel()->GetActiveWebContents()) {
      paneles::Anadir(browser->GetProfile()->GetPrefs(),
                      web->GetLastCommittedURL(),
                      base::UTF16ToUTF8(web->GetTitle()));
    }
  } else if (comando == kCaptura) {
    // La web visible, a la Biblioteca para marcarla.
    captura::Capturar(
        browser->GetTabStripModel()->GetActiveWebContents(),
        base::BindOnce(
            [](base::WeakPtr<BrowserWindowInterface> ventana, bool hecha) {
              // Con la hora, para que una Biblioteca ya abierta en #captura
              // cambie de dirección y cargue la nueva.
              if (ventana && hecha) {
                biblioteca::Abrir(
                    ventana.get(),
                    base::StrCat({"captura/",
                                  base::NumberToString(
                                      base::Time::Now()
                                          .InMillisecondsSinceUnixEpoch())})
                        .c_str());
              }
            },
            browser->GetWeakPtr()));
  } else if (comando == kConcentrarme25 || comando == kConcentrarme50) {
    concentracion::EmpezarEnVentanas(
        browser, base::Minutes(comando == kConcentrarme25 ? 25 : 50));
  } else if (comando == kDireccionAlLateral || comando == kDireccionArriba) {
    browser->GetProfile()->GetPrefs()->SetBoolean(
        kPrefDireccionEnLateral, comando == kDireccionAlLateral);
  } else if (comando == kDejarDeConcentrarme) {
    concentracion::Terminar(browser->GetProfile()->GetPrefs());
  } else if (comando == kPredeterminado) {
    chrome::ShowSettingsSubPage(browser, "defaultBrowser");
  } else {
    chrome::ExecuteCommand(browser, comando);
  }
}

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
  delegado->set_margins(gfx::Insets::VH(8, 8));
  // Más estrecha que antes: un cuadro, no media pantalla.
  delegado->set_fixed_width(std::clamp(ancla->width() * 42 / 100, 380, 620));
  BarraComandos* contenido = delegado->SetContentsView(
      std::make_unique<BarraComandos>(browser, std::move(ocultar_barra)));
  delegado->SetInitiallyFocusedView(contenido->texto());
  views::BubbleDialogDelegate::CreateBubbleDeprecated(
      std::move(delegado), views::Widget::InitParams::NATIVE_WIDGET_OWNS_WIDGET)
      ->Show();
}

}  // namespace rumba
