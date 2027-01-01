#include "rumba/espacios/selector_espacios.h"

#include <algorithm>
#include <string>
#include <vector>

#include "base/feature_list.h"
#include "base/functional/bind.h"
#include "base/strings/string_number_conversions.h"
#include "base/strings/string_util.h"
#include "base/task/single_thread_task_runner.h"
#include "base/time/time.h"
#include "chrome/browser/browser_process.h"
#include "chrome/browser/profiles/profile.h"
#include "chrome/browser/sessions/session_restore.h"
#include "chrome/browser/tab_group_sync/tab_group_sync_service_factory.h"
#include "components/saved_tab_groups/public/tab_group_sync_service.h"
#include "chrome/common/webui_url_constants.h"
#include "components/prefs/pref_service.h"
#include "content/public/browser/web_contents.h"
#include "chrome/browser/ui/browser_commands.h"
#include "chrome/browser/ui/browser_tabstrip.h"
#include "chrome/browser/ui/browser_window/public/browser_window_interface.h"
#include "chrome/browser/ui/tabs/tab_group_model.h"
#include "chrome/browser/ui/tabs/tab_enums.h"
#include "chrome/browser/ui/tabs/tab_group_theme.h"
#include "chrome/browser/ui/tabs/tab_strip_model.h"
#include "chrome/browser/ui/ui_features.h"
#include "chrome/browser/ui/views/frame/browser_view.h"
#include "chrome/browser/ui/views/tabs/dragging/tab_drag_controller.h"
#include "chrome/browser/ui/views/tabs/groups/tab_group_editor_bubble_view.h"
#include "components/tab_groups/tab_group_color.h"
#include "components/tab_groups/tab_group_visual_data.h"
#include "components/tabs/public/tab_group.h"
#include "components/vector_icons/vector_icons.h"
#include "rumba/archivo/archivador.h"
#include "rumba/barra_lateral/barra_lateral.h"
#include "rumba/barra_lateral/iconos.h"
#include "rumba/biblioteca/abrir.h"
#include "rumba/carpetas/carpetas.h"
#include "rumba/espacios/modelo_espacios.h"
#include "rumba/importar_arc/aviso.h"
#include "rumba/importar_arc/importar_arc.h"
#include "rumba/sesiones/al_abrir.h"
#include "rumba/sesiones/sesiones_ventana.h"
#include "rumba/sincro/extensiones.h"
#include "rumba/sincro/lateral.h"
#include "rumba/sincro/pestanas.h"
#include "rumba/sincro/servicio.h"
#include "rumba/sincro/ventanas.h"
#include "ui/accessibility/ax_enums.mojom.h"
#include "ui/events/event.h"
#include "ui/base/metadata/metadata_impl_macros.h"
#include "ui/base/mojom/menu_source_type.mojom.h"
#include "ui/color/color_id.h"
#include "ui/color/color_provider.h"
#include "ui/gfx/canvas.h"
#include "ui/gfx/color_utils.h"
#include "ui/views/accessibility/view_accessibility.h"
#include "ui/views/controls/button/button.h"
#include "ui/views/controls/button/image_button.h"
#include "ui/views/controls/button/image_button_factory.h"
#include "ui/views/controls/menu/menu_runner.h"
#include "ui/views/layout/box_layout.h"
#include "rumba/idioma/idioma.h"

namespace rumba {

namespace {

constexpr int kTamanoPunto = 28;

// Menú del botón de la Biblioteca.
constexpr int kMenuLimpiar = 1;
constexpr int kMenuArchivo = 2;
constexpr int kMenuNotas = 3;
constexpr int kMenuDescargas = 9;
constexpr int kMenuEspacios = 4;
constexpr int kMenuCalendario = 5;

// Nombres y colores de los espacios nuevos, por orden.
std::u16string NombrePorDefecto(size_t n) {
  switch (n) {
    case 0:
      return u"Personal";
    case 1:
      return idioma::Texto(u"Trabajo", u"Work");
    case 2:
      return idioma::Texto(u"Estudio", u"Study");
    default:
      return (idioma::Texto(u"Espacio ", u"Space ")) + base::NumberToString16(n + 1);
  }
}

constexpr size_t kCuantosColores = 9;

tab_groups::TabGroupColorId ColorPorDefecto(size_t n) {
  constexpr tab_groups::TabGroupColorId kColores[kCuantosColores] = {
      tab_groups::TabGroupColorId::kOrange, tab_groups::TabGroupColorId::kBlue,
      tab_groups::TabGroupColorId::kGreen,  tab_groups::TabGroupColorId::kPurple,
      tab_groups::TabGroupColorId::kPink,   tab_groups::TabGroupColorId::kCyan,
      tab_groups::TabGroupColorId::kYellow, tab_groups::TabGroupColorId::kRed,
      tab_groups::TabGroupColorId::kGrey};
  return kColores[n % std::size(kColores)];
}

// Un punto del color del espacio; el del espacio activo, más grande y con
// aro.
class PuntoEspacio : public views::Button {
  METADATA_HEADER(PuntoEspacio, views::Button)

 public:
  PuntoEspacio(PressedCallback pulsar,
               tab_groups::TabGroupColorId color,
               bool activo,
               const std::u16string& nombre)
      : views::Button(std::move(pulsar)), color_(color), activo_(activo) {
    // Clic derecho: cambiar el nombre y el color del espacio.
    SetTriggerableEventFlags(ui::EF_LEFT_MOUSE_BUTTON |
                             ui::EF_RIGHT_MOUSE_BUTTON);
    SetTooltipText(nombre);
    GetViewAccessibility().SetName(nombre);
    GetViewAccessibility().SetRole(ax::mojom::Role::kToggleButton);
    GetViewAccessibility().SetCheckedState(
        activo ? ax::mojom::CheckedState::kTrue
               : ax::mojom::CheckedState::kFalse);
  }

  gfx::Size CalculatePreferredSize(
      const views::SizeBounds& available_size) const override {
    return gfx::Size(kTamanoPunto, kTamanoPunto);
  }

  void StateChanged(ButtonState old_state) override {
    views::Button::StateChanged(old_state);
    SchedulePaint();
  }

  void PaintButtonContents(gfx::Canvas* lienzo) override {
    const ui::ColorProvider* colores = GetColorProvider();
    if (!colores) {
      return;
    }
    const SkColor color =
        colores->GetColor(GetTabGroupDialogColorId(color_));
    const gfx::PointF centro = gfx::RectF(GetLocalBounds()).CenterPoint();
    const bool encima = GetState() == STATE_HOVERED ||
                        GetState() == STATE_PRESSED;
    cc::PaintFlags pincel;
    pincel.setAntiAlias(true);
    if (activo_) {
      pincel.setColor(SkColorSetA(color, 0x55));
      lienzo->DrawCircle(centro, 9.0f, pincel);
    } else if (encima) {
      pincel.setColor(SkColorSetA(color, 0x33));
      lienzo->DrawCircle(centro, 8.0f, pincel);
    }
    pincel.setColor(color);
    lienzo->DrawCircle(centro, activo_ ? 6.0f : (encima ? 5.0f : 4.0f),
                       pincel);
  }

 private:
  const tab_groups::TabGroupColorId color_;
  const bool activo_;
};

BEGIN_METADATA(PuntoEspacio)
END_METADATA

// Los puntos, centrados. Si no caben se aprietan y, si aun así sobran, se ven
// los de alrededor del espacio activo: la caja y el «+» no se pierden nunca.
class FilaPuntos : public views::View {
  METADATA_HEADER(FilaPuntos, views::View)

 public:
  void PonerActivo(size_t activo) { activo_ = activo; }

  gfx::Size CalculatePreferredSize(
      const views::SizeBounds& available_size) const override {
    return gfx::Size(static_cast<int>(children().size()) * kPaso,
                     kTamanoPunto);
  }

  void Layout(PassKey) override {
    const int cuantos = static_cast<int>(children().size());
    if (cuantos == 0) {
      return;
    }
    const int paso = std::clamp(width() / cuantos, kPasoMinimo, kPaso);
    const int caben = std::clamp(width() / paso, 1, cuantos);
    const int primero =
        std::clamp(static_cast<int>(activo_) - caben / 2, 0, cuantos - caben);
    const int inicio = (width() - caben * paso) / 2;
    for (int i = 0; i < cuantos; ++i) {
      views::View* const punto = children()[i];
      const bool se_ve = i >= primero && i < primero + caben;
      if (!se_ve) {
        punto->SetBoundsRect(gfx::Rect());
        continue;
      }
      // El activo lleva un aro, que no debe salir cortado.
      const int ancho = std::clamp(
          paso, i == static_cast<int>(activo_) ? kAnchoActivo : kPasoMinimo,
          kTamanoPunto);
      punto->SetBounds(inicio + (i - primero) * paso + (paso - ancho) / 2, 0,
                       ancho, height());
    }
  }

 private:
  static constexpr int kPaso = kTamanoPunto + 2;
  static constexpr int kPasoMinimo = 14;
  static constexpr int kAnchoActivo = 20;

  size_t activo_ = 0;
};

BEGIN_METADATA(FilaPuntos)
END_METADATA

}  // namespace

// Avisa una vez cuando el servicio de grupos guardados ha cargado (y, con
// ello, ha unido los espacios restaurados con sus copias).
class SelectorEspacios::EsperaGrupos
    : public tab_groups::TabGroupSyncService::Observer {
 public:
  EsperaGrupos(tab_groups::TabGroupSyncService* servicio,
               base::OnceClosure listo)
      : servicio_(servicio), listo_(std::move(listo)) {
    // Si ya había cargado, avisa dentro de AddObserver.
    servicio_->AddObserver(this);
  }
  ~EsperaGrupos() override { Soltar(); }

  void OnInitialized() override {
    Soltar();
    if (listo_) {
      base::SingleThreadTaskRunner::GetCurrentDefault()->PostTask(
          FROM_HERE, std::move(listo_));
    }
  }
  void OnWillBeDestroyed() override { Soltar(); }

 private:
  void Soltar() {
    if (servicio_) {
      servicio_->RemoveObserver(this);
      servicio_ = nullptr;
    }
  }

  raw_ptr<tab_groups::TabGroupSyncService> servicio_;
  base::OnceClosure listo_;
};

SelectorEspacios::SelectorEspacios(BrowserWindowInterface* browser)
    : browser_(browser), modelo_(browser->GetTabStripModel()) {
  auto* caja = SetLayoutManager(std::make_unique<views::BoxLayout>(
      views::BoxLayout::Orientation::kHorizontal, gfx::Insets::VH(2, 4), 2));
  caja->set_main_axis_alignment(views::BoxLayout::MainAxisAlignment::kCenter);
  caja->set_cross_axis_alignment(
      views::BoxLayout::CrossAxisAlignment::kCenter);

  // La barra de comandos exporta e importa los espacios a través de aviso.h.
  importar_arc::RegistrarArchivo(&importar_arc::ExportarEspacios,
                                 &importar_arc::ImportarEspacios,
                                 &importar_arc::RecuperarEspacios,
                                 &importar_arc::ExportarFavoritos,
                                 &importar_arc::MisMarcadoresAlPanel);
  importar_arc::RegistrarMarcadores(&importar_arc::MarcadoresEnCarpetas);
  importar_arc::RegistrarZen(&importar_arc::EspaciosDeZen);
  sincro::RegistrarLateral({.hacer = &sincro::lateral::Hacer,
                            .en_blanco = &sincro::lateral::EnBlanco,
                            .aplicar = &sincro::lateral::Aplicar,
                            .instalada = &sincro::extensiones::Instalada,
                            .recibir = &sincro::pestanas::Recibir,
                            .copiar = &importar_arc::CopiarEspacios,
                            .al_cambiar = &carpetas::AlCambiar});

  if (!Disponibles() || !modelo_ || !modelo_->SupportsTabGroups()) {
    SetVisible(false);
    return;
  }
  if (browser_->GetProfile()->IsNewProfile()) {
    carpetas::NoHaceFaltaReparar(browser_->GetProfile()->GetPrefs());
  }
  modelo_->AddObserver(this);
  aviso_arc_ = importar_arc::AlPedir(base::BindRepeating(
      &SelectorEspacios::Programar, weak_factory_.GetWeakPtr()));
  aviso_lateral_ = carpetas::AlPedir(base::BindRepeating(
      &SelectorEspacios::Atender, base::Unretained(this)));
  reloj_archivo_.Start(FROM_HERE, base::Minutes(10), this,
                       &SelectorEspacios::RevisarArchivo);
  // Al arrancar con «Pestaña nueva» o «Páginas concretas» (al_abrir.h).
  if (sesiones::VerPendiente(browser_->GetProfile()->GetPrefs()) !=
      sesiones::AlAbrir::kLoUltimo) {
    aviso_restaurado_ = SessionRestore::RegisterOnSessionRestoredCallback(
        base::BindRepeating(
            [](base::WeakPtr<SelectorEspacios> selector, Profile* perfil,
               int) {
              if (selector && perfil == selector->browser_->GetProfile()) {
                base::SingleThreadTaskRunner::GetCurrentDefault()->PostTask(
                    FROM_HERE,
                    base::BindOnce(&SelectorEspacios::DespuesDeRestaurar,
                                   selector));
              }
            },
            weak_factory_.GetWeakPtr()));
  }
  Programar();
}

void SelectorEspacios::DespuesDeRestaurar() {
  aviso_restaurado_ = {};
  base::OnceClosure abrir = base::BindOnce(&SelectorEspacios::AbrirLoElegido,
                                           weak_factory_.GetWeakPtr());
  tab_groups::TabGroupSyncService* const servicio =
      tab_groups::TabGroupSyncServiceFactory::GetForProfile(
          browser_->GetProfile());
  if (!servicio) {
    std::move(abrir).Run();
    return;
  }
  espera_grupos_ = std::make_unique<EsperaGrupos>(servicio, std::move(abrir));
}

void SelectorEspacios::AbrirLoElegido() {
  espera_grupos_.reset();
  PrefService* const preferencias = browser_->GetProfile()->GetPrefs();
  if (!modelo_ || sesiones::VerPendiente(preferencias) ==
                      sesiones::AlAbrir::kLoUltimo) {
    return;
  }
  // Las pestañas sueltas de todos los espacios, al archivo (se recuperan desde
  // «Pestañas archivadas»). Se quedan los favoritos, las webs fijadas y las de
  // carpetas, las vistas divididas y, como en «Limpiar», una por espacio.
  bool con_enlace = false;
  for (int i = modelo_->count() - 1; i >= 0; --i) {
    const std::optional<tab_groups::TabGroupId> grupo =
        modelo_->GetTabGroupForTab(i);
    if (sesiones::EsEnlace(modelo_->GetWebContentsAt(i))) {
      con_enlace = true;
      continue;
    }
    if (modelo_->IsTabPinned(i) || carpetas::FijadaEn(modelo_, i) ||
        modelo_->GetTabAtIndex(i)->IsSplit() ||
        (grupo &&
         modelo_->group_model()->GetTabGroup(*grupo)->tab_count() <= 1)) {
      continue;
    }
    archivo::Archivar(modelo_, i, /*recuperable=*/true);
  }
  // Solo la primera ventana abre lo elegido.
  const sesiones::AlAbrir eleccion = sesiones::TomarPendiente(preferencias);
  if (con_enlace) {
    return;  // Se abrió para verlo: manda sobre lo elegido.
  }
  const std::optional<tab_groups::TabGroupId> espacio =
      modelo_->GetFocusedGroup();
  std::vector<GURL> paginas;
  if (eleccion == sesiones::AlAbrir::kPaginas) {
    paginas = sesiones::PaginasAlAbrir(preferencias);
  }
  if (paginas.empty()) {
    // Si en el espacio ya queda una pestaña nueva, basta con ir a ella.
    for (int i = 0; i < modelo_->count(); ++i) {
      if (modelo_->GetTabGroupForTab(i) == espacio &&
          modelo_->GetWebContentsAt(i)->GetVisibleURL() ==
              GURL(chrome::kChromeUINewTabURL)) {
        modelo_->ActivateTabAt(i);
        return;
      }
    }
    paginas.emplace_back(chrome::kChromeUINewTabURL);
  }
  for (size_t i = 0; i < paginas.size(); ++i) {
    chrome::AddTabAt(browser_, paginas[i], -1, /*foreground=*/i == 0, espacio);
  }
}

SelectorEspacios::~SelectorEspacios() = default;

void SelectorEspacios::Atender(const tab_groups::TabGroupId& grupo,
                               carpetas::Peticion peticion) {
  // Llega a todas las ventanas: solo responde la del espacio.
  if (!modelo_ || !modelo_->group_model()->ContainsTabGroup(grupo)) {
    return;
  }
  switch (peticion) {
    case carpetas::Peticion::kNuevaPestana:
      if (BrowserView* vista =
              BrowserView::GetBrowserViewForBrowser(browser_)) {
        vista->RumbaAbrirBarraComandos();
      }
      break;
    case carpetas::Peticion::kNuevaVentana:
      chrome::NewEmptyWindow(browser_->GetProfile());
      break;
    case carpetas::Peticion::kEditarEspacio:
      Editar(grupo);
      break;
    case carpetas::Peticion::kLimpiar:
      Limpiar();
      break;
    case carpetas::Peticion::kNuevoEspacio:
      NuevoEspacio();
      break;
    case carpetas::Peticion::kIr:
      IrA(grupo);
      break;
    case carpetas::Peticion::kQuitar:
      ventanas::Quitar(browser_->GetProfile(), grupo);
      break;
  }
}

// static
bool SelectorEspacios::Disponibles() {
  return BarraLateralActiva() &&
         base::FeatureList::IsEnabled(features::kTabGroupsFocusing);
}

void SelectorEspacios::OnTabStripModelChanged(
    TabStripModel* modelo,
    const TabStripModelChange& cambio,
    const TabStripSelectionChange& seleccion) {
  if (seleccion.active_tab_changed() && seleccion.new_tab) {
    if (auto grupo = seleccion.new_tab->GetGroup()) {
      ultima_[*grupo] = seleccion.new_tab->GetHandle();
    }
  }
  if (cambio.type() != TabStripModelChange::kSelectionOnly) {
    Programar();
  }
}

void SelectorEspacios::OnTabGroupChanged(const TabGroupChange& cambio) {
  if (cambio.type == TabGroupChange::kClosed) {
    sesiones::OlvidarEspacio(cambio.group);
    ultima_.erase(cambio.group);
    pendientes_.erase(cambio.group);
  }
  Programar();
}

void SelectorEspacios::OnTabGroupFocusChanged(
    std::optional<tab_groups::TabGroupId> nuevo,
    std::optional<tab_groups::TabGroupId> anterior) {
  Programar();
}

void SelectorEspacios::OnThemeChanged() {
  views::View::OnThemeChanged();
  if (modelo_) {
    Reconstruir();
  }
}

void SelectorEspacios::Programar() {
  if (programado_) {
    return;
  }
  programado_ = true;
  base::SingleThreadTaskRunner::GetCurrentDefault()->PostTask(
      FROM_HERE, base::BindOnce(&SelectorEspacios::Asegurar,
                                weak_factory_.GetWeakPtr()));
}

void SelectorEspacios::Asegurar() {
  programado_ = false;
  if (!modelo_ || modelo_->empty() || !modelo_->SupportsTabGroups()) {
    return;
  }
  // Las pestañas que se están arrastrando aún no son de ningún espacio, ni
  // siquiera si ya van en su propia ventana.
  if (TabDragController::IsActive()) {
    programado_ = true;
    base::SingleThreadTaskRunner::GetCurrentDefault()->PostDelayedTask(
        FROM_HERE,
        base::BindOnce(&SelectorEspacios::Asegurar, weak_factory_.GetWeakPtr()),
        base::Milliseconds(100));
    return;
  }
  // Un enlace de otra aplicación sin ninguna ventana abierta sale antes que la
  // sesión, que viene detrás a esta misma ventana: si se le hiciera un espacio
  // ya, quedaría repetido.
  if (SessionRestore::IsRestoring(browser_->GetProfile())) {
    programado_ = true;
    base::SingleThreadTaskRunner::GetCurrentDefault()->PostDelayedTask(
        FROM_HERE,
        base::BindOnce(&SelectorEspacios::Asegurar, weak_factory_.GetWeakPtr()),
        base::Milliseconds(30));
    return;
  }
  TabGroupModel* const grupos = modelo_->group_model();

  // Importar desde Arc, si lo han pedido para este perfil (la bienvenida o
  // la barra de comandos). Lo hace la primera ventana que se entera.
  if (importar_arc::Tomar(browser_->GetProfile())) {
    importar_arc::Importar(browser_);
  }

  // Espacios recién creados a los que les han quitado el nombre.
  for (const auto& [grupo, datos] : pendientes_) {
    if (grupos->ContainsTabGroup(grupo)) {
      if (grupos->GetTabGroup(grupo)->visual_data()->title().empty()) {
        modelo_->ChangeTabGroupVisuals(grupo, datos, /*is_customized=*/true);
      }
    }
  }

  // Un «enfoque» de pestañas sueltas que no es un espacio: se respeta.
  std::optional<tab_groups::TabGroupId> foco = modelo_->GetFocusedGroup();
  if (foco && modelo_->IsEphemeralTabGroup(*foco)) {
    Reconstruir();
    return;
  }

  // Una ventana nueva sale con los mismos espacios que las demás, o con los de
  // la última que se cerró.
  std::optional<tab_groups::TabGroupId> al_abrir;
  if (!foco) {
    if (!ventanas::PonerAlDia(browser_->GetProfile())) {
      programado_ = true;
      base::SingleThreadTaskRunner::GetCurrentDefault()->PostDelayedTask(
          FROM_HERE,
          base::BindOnce(&SelectorEspacios::Asegurar,
                         weak_factory_.GetWeakPtr()),
          base::Milliseconds(100));
      return;
    }
    al_abrir = ventanas::EspacioAlAbrir(browser_->GetProfile(), modelo_);
  }

  // Las pestañas que no son favoritos y no están en ningún espacio.
  std::vector<int> sueltas;
  for (int i = 0; i < modelo_->count(); ++i) {
    if (!modelo_->IsTabPinned(i) && !modelo_->GetTabGroupForTab(i)) {
      sueltas.push_back(i);
    }
  }

  if (!foco) {
    std::optional<tab_groups::TabGroupId> destino;
    if (tabs::TabInterface* activa = modelo_->GetActiveTab()) {
      auto grupo = activa->GetGroup();
      if (grupo && !modelo_->IsEphemeralTabGroup(*grupo)) {
        destino = grupo;
      }
    }
    if (!destino) {
      destino = al_abrir;
    }
    if (!destino) {
      for (const tab_groups::TabGroupId& grupo : grupos->ListTabGroups()) {
        if (!modelo_->IsEphemeralTabGroup(grupo)) {
          destino = grupo;
          break;
        }
      }
    }
    if (!destino) {
      if (sueltas.empty()) {
        Reconstruir();
        return;
      }
      // Primera vez: «Personal» con todo lo abierto.
      destino = modelo_->AddToNewGroup(sueltas);
      Nombrar(*destino, tab_groups::TabGroupVisualData(NombrePorDefecto(0),
                                                       ColorPorDefecto(0)));
      sueltas.clear();
    }
    if (!sueltas.empty()) {
      modelo_->AddToExistingGroup(sueltas, *destino);
    }
    modelo_->EnterFocusMode(*destino);
  } else if (!sueltas.empty()) {
    modelo_->AddToExistingGroup(sueltas, *foco);
  }
  sesiones::Sincronizar(modelo_);
  Reconstruir();
  // Y lo que cambie aquí, en las demás.
  ventanas::Programar(browser_->GetProfile());
}

void SelectorEspacios::Reconstruir() {
  if (!modelo_ || !modelo_->SupportsTabGroups()) {
    return;
  }
  puntos_.clear();
  boton_biblioteca_ = nullptr;
  RemoveAllChildViews();

  // Espacios en el orden en que están en la tira.
  std::vector<tab_groups::TabGroupId> orden;
  for (int i = 0; i < modelo_->count(); ++i) {
    auto grupo = modelo_->GetTabGroupForTab(i);
    if (grupo && !modelo_->IsEphemeralTabGroup(*grupo) &&
        !std::ranges::contains(orden, *grupo)) {
      orden.push_back(*grupo);
    }
  }

  const std::optional<tab_groups::TabGroupId> foco =
      modelo_->GetFocusedGroup();
  SkColor color_espacio = SK_ColorTRANSPARENT;

  // A la izquierda, la Biblioteca; del mismo ancho que «+», para centrar los
  // puntos. En incógnito no se guarda nada: solo queda el hueco.
  if (browser_->GetProfile()->IsOffTheRecord()) {
    AddChildView(std::make_unique<views::View>())
        ->SetPreferredSize(gfx::Size(kTamanoPunto, kTamanoPunto));
  } else {
    auto libros = views::CreateVectorImageButtonWithNativeTheme(
        base::BindRepeating(&SelectorEspacios::PulsarBiblioteca,
                            base::Unretained(this)),
        kIconoBiblioteca, 18);
    // Clic derecho: menú con sus secciones.
    libros->SetTriggerableEventFlags(ui::EF_LEFT_MOUSE_BUTTON |
                                     ui::EF_RIGHT_MOUSE_BUTTON);
    const std::u16string texto = idioma::Texto(u"Biblioteca", u"Library");
    libros->SetTooltipText(texto);
    libros->GetViewAccessibility().SetName(texto);
    libros->SetPreferredSize(gfx::Size(kTamanoPunto, kTamanoPunto));
    boton_biblioteca_ = AddChildView(std::move(libros));
  }
  auto* fila = AddChildView(std::make_unique<FilaPuntos>());

  for (const tab_groups::TabGroupId& grupo : orden) {
    const TabGroup* tab_group = modelo_->group_model()->GetTabGroup(grupo);
    const tab_groups::TabGroupVisualData* datos = tab_group->visual_data();
    const bool activo = foco == grupo;
    std::u16string nombre = datos->title();
    if (nombre.empty()) {
      nombre = idioma::Texto(u"Espacio sin nombre", u"Unnamed space");
    }
    if (activo) {
      fila->PonerActivo(fila->children().size());
    }
    puntos_[grupo] = fila->AddChildView(std::make_unique<PuntoEspacio>(
        base::BindRepeating(&SelectorEspacios::PulsarPunto,
                            base::Unretained(this), grupo),
        datos->color(), activo, nombre));
    if (activo && GetColorProvider()) {
      color_espacio = GetColorProvider()->GetColor(
          GetTabGroupDialogColorId(datos->color()));
    }
  }

  auto nuevo = views::CreateVectorImageButtonWithNativeTheme(
      base::BindRepeating(&SelectorEspacios::NuevoEspacio,
                          base::Unretained(this)),
      vector_icons::kAdd2Icon, 16);
  const std::u16string texto_nuevo =
      idioma::Texto(u"Nuevo espacio", u"New space");
  nuevo->SetTooltipText(texto_nuevo);
  nuevo->GetViewAccessibility().SetName(texto_nuevo);
  nuevo->SetPreferredSize(gfx::Size(kTamanoPunto, kTamanoPunto));
  AddChildView(std::move(nuevo));

  static_cast<views::BoxLayout*>(GetLayoutManager())->SetFlexForView(fila, 1);

  // El degradado del marco toma el color del espacio activo.
  if (BrowserView* browser_view =
          BrowserView::GetBrowserViewForBrowser(browser_)) {
    if (PonerColorEspacio(browser_view, color_espacio)) {
      if (views::Widget* widget = browser_view->GetWidget()) {
        widget->GetRootView()->SchedulePaint();
        if (auto* marco = widget->non_client_view()) {
          marco->SchedulePaint();
        }
      }
      browser_view->SchedulePaint();
    }
  }

  InvalidateLayout();
  SchedulePaint();

  // El editor de un espacio recién creado, junto a su punto.
  if (editar_al_reconstruir_ && puntos_.contains(*editar_al_reconstruir_)) {
    base::SingleThreadTaskRunner::GetCurrentDefault()->PostTask(
        FROM_HERE, base::BindOnce(&SelectorEspacios::Editar,
                                  weak_factory_.GetWeakPtr(),
                                  *editar_al_reconstruir_));
    editar_al_reconstruir_.reset();
  }
}

void SelectorEspacios::PulsarPunto(tab_groups::TabGroupId grupo,
                                   const ui::Event& evento) {
  // Clic derecho, o clic en el espacio en el que ya estás: editarlo. Como en
  // el lateral no hay cabecera del espacio, se hace desde aquí.
  const bool derecho = evento.IsMouseEvent() &&
                       evento.AsMouseEvent()->IsRightMouseButton();
  if (derecho || (modelo_ && modelo_->GetFocusedGroup() == grupo)) {
    Editar(grupo);
    return;
  }
  IrA(grupo);
}

void SelectorEspacios::Editar(tab_groups::TabGroupId grupo) {
  if (!modelo_ || !modelo_->group_model()->ContainsTabGroup(grupo) ||
      !GetWidget()) {
    return;
  }
  auto punto = puntos_.find(grupo);
  if (punto == puntos_.end()) {
    return;
  }
  GetWidget()->LayoutRootViewIfNecessary();
  // Anclado al selector, que no se rehace, y colocado sobre el punto, que sí
  // (cambiar el nombre o el color vuelve a dibujar los puntos).
  editor_ = TabGroupEditorBubbleView::Show(
      browser_, grupo, this, punto->second->GetBoundsInScreen(),
      /*stop_context_menu_propagation=*/false);
}

void SelectorEspacios::IrA(tab_groups::TabGroupId grupo) {
  if (!modelo_ || !modelo_->group_model()->ContainsTabGroup(grupo)) {
    return;
  }
  modelo_->EnterFocusMode(grupo);
  // Volver a la última pestaña que se usó en ese espacio.
  auto it = ultima_.find(grupo);
  if (it != ultima_.end()) {
    const int indice = modelo_->GetIndexOfTab(it->second);
    if (indice != TabStripModel::kNoTab &&
        modelo_->GetTabGroupForTab(indice) == grupo &&
        indice != modelo_->active_index()) {
      modelo_->ActivateTabAt(indice);
    }
  }
}

void SelectorEspacios::Nombrar(tab_groups::TabGroupId grupo,
                               const tab_groups::TabGroupVisualData& datos) {
  modelo_->ChangeTabGroupVisuals(grupo, datos, /*is_customized=*/true);
  pendientes_[grupo] = datos;
  base::SingleThreadTaskRunner::GetCurrentDefault()->PostDelayedTask(
      FROM_HERE,
      base::BindOnce(
          [](base::WeakPtr<SelectorEspacios> selector,
             tab_groups::TabGroupId grupo) {
            if (selector) {
              selector->pendientes_.erase(grupo);
            }
          },
          weak_factory_.GetWeakPtr(), grupo),
      base::Seconds(5));
}

bool SelectorEspacios::Limpiar() {
  if (!modelo_) {
    return false;
  }
  const std::optional<tab_groups::TabGroupId> foco =
      modelo_->GetFocusedGroup();
  const int activa = modelo_->active_index();
  if (!foco || activa == TabStripModel::kNoTab) {
    return false;
  }
  const int antes = modelo_->count();
  // De atrás adelante, para que no cambien los índices que faltan. Quedan en
  // el archivo y se pueden recuperar también con Ctrl+Mayús+T. Las webs
  // fijadas no se tocan.
  for (int i = modelo_->count() - 1; i >= 0; --i) {
    if (i != activa && modelo_->GetTabGroupForTab(i) == foco &&
        !carpetas::FijadaEn(modelo_, i) &&
        // Un espacio sin pestañas desaparece: siempre se queda una.
        modelo_->group_model()->GetTabGroup(*foco)->tab_count() > 1) {
      archivo::Archivar(modelo_, i, /*recuperable=*/true);
    }
  }
  return modelo_->count() != antes;
}

void SelectorEspacios::PulsarBiblioteca(const ui::Event& evento) {
  if (!evento.IsMouseEvent() || !evento.AsMouseEvent()->IsRightMouseButton()) {
    biblioteca::Abrir(browser_);
    return;
  }
  menu_ = std::make_unique<ui::SimpleMenuModel>(this);
  menu_->AddItem(kMenuArchivo, idioma::Texto(u"Pestañas archivadas", u"Archived tabs"));
  menu_->AddItem(kMenuDescargas, idioma::Texto(u"Descargas", u"Downloads"));
  menu_->AddItem(kMenuNotas, idioma::Texto(u"Notas", u"Notes"));
  menu_->AddItem(kMenuCalendario, idioma::Texto(u"Calendario y recordatorios", u"Calendar and reminders"));
  menu_->AddItem(kMenuEspacios,
                 idioma::Texto(u"Espacios, sesiones y enlaces…", u"Spaces, sessions and links…"));
  menu_->AddSeparator(ui::NORMAL_SEPARATOR);
  menu_->AddItem(kMenuLimpiar, idioma::Texto(u"Archivar las demás pestañas del espacio", u"Archive the other tabs in this space"));
  menu_runner_ = std::make_unique<views::MenuRunner>(
      menu_.get(), views::MenuRunner::CONTEXT_MENU);
  menu_runner_->RunMenuAt(GetWidget(), nullptr, boton_biblioteca_->GetBoundsInScreen(),
                          views::MenuAnchorPosition::kBubbleTopRight,
                          ui::mojom::MenuSourceType::kMouse);
}

void SelectorEspacios::ExecuteCommand(int id, int event_flags) {
  switch (id) {
    case kMenuLimpiar:
      Limpiar();
      break;
    case kMenuArchivo:
      biblioteca::Abrir(browser_, biblioteca::kSeccionArchivo);
      break;
    case kMenuDescargas:
      biblioteca::Abrir(browser_, biblioteca::kSeccionDescargas);
      break;
    case kMenuNotas:
      biblioteca::Abrir(browser_, biblioteca::kSeccionNotas);
      break;
    case kMenuCalendario:
      biblioteca::Abrir(browser_, biblioteca::kSeccionCalendario);
      break;
    case kMenuEspacios:
      biblioteca::Abrir(browser_, biblioteca::kSeccionEspacios);
      break;
  }
}

void SelectorEspacios::RevisarArchivo() {
  Profile* const perfil = browser_->GetProfile();
  if (!perfil->IsOffTheRecord()) {
    for (const auto& espacio : espacios::Lista(modelo_)) {
      std::string sesion;
      if (sesiones::DeEspacio(espacio.id, &sesion)) {
        sesiones::MarcarUso(perfil->GetPrefs(), sesion);
      }
    }
    // En la segunda vuelta, cuando ya han pasado por aquí todas las ventanas.
    if (++vueltas_archivo_ == 2) {
      sesiones::BorrarAbandonadas(perfil, perfil->GetPrefs());
    }
  }
  archivo::Revisar(modelo_, ultima_);
}

void SelectorEspacios::NuevoEspacio() {
  if (!modelo_) {
    return;
  }
  std::vector<std::u16string> nombres;
  std::vector<tab_groups::TabGroupColorId> colores;
  for (const tab_groups::TabGroupId& grupo :
       modelo_->group_model()->ListTabGroups()) {
    if (!modelo_->IsEphemeralTabGroup(grupo)) {
      const tab_groups::TabGroupVisualData* datos =
          modelo_->group_model()->GetTabGroup(grupo)->visual_data();
      nombres.push_back(datos->title());
      colores.push_back(datos->color());
    }
  }
  // El primer nombre y el primer color que no tenga ya otro espacio. Los
  // nombres no se acaban; los colores sí, y entonces se repiten.
  size_t nombre = 0;
  while (std::ranges::contains(nombres, NombrePorDefecto(nombre))) {
    ++nombre;
  }
  size_t color = 0;
  while (color < kCuantosColores &&
         std::ranges::contains(colores, ColorPorDefecto(color))) {
    ++color;
  }
  if (color == kCuantosColores) {
    color = colores.size();
  }
  // Una pestaña nueva, sacada a un grupo propio, que pasa a ser el espacio
  // activo. Se abre el editor del grupo para ponerle nombre y color.
  chrome::AddTabAt(browser_, GURL(), -1, /*foreground=*/true);
  const int indice = modelo_->active_index();
  if (indice == TabStripModel::kNoTab) {
    return;
  }
  const tab_groups::TabGroupId grupo = modelo_->AddToNewGroup({indice});
  Nombrar(grupo, tab_groups::TabGroupVisualData(NombrePorDefecto(nombre),
                                                ColorPorDefecto(color)));
  modelo_->EnterFocusMode(grupo);
  // El espacio nuevo queda el último.
  modelo_->MoveGroupTo(grupo, modelo_->count() - 1);
  editar_al_reconstruir_ = grupo;
  Programar();
}

BEGIN_METADATA(SelectorEspacios)
END_METADATA

}  // namespace rumba
