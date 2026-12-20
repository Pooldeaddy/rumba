#include "rumba/espacios/candado.h"

#include <map>
#include <memory>
#include <set>
#include <utility>

#include "base/callback_list.h"
#include "base/functional/bind.h"
#include "base/memory/raw_ptr.h"
#include "base/memory/weak_ptr.h"
#include "base/no_destructor.h"
#include "base/power_monitor/power_monitor.h"
#include "base/power_monitor/power_observer.h"
#include "base/scoped_multi_source_observation.h"
#include "base/scoped_observation.h"
#include "base/strings/strcat.h"
#include "base/strings/utf_string_conversions.h"
#include "base/task/single_thread_task_runner.h"
#include "base/timer/timer.h"
#include "build/build_config.h"
#include "chrome/browser/device_reauth/chrome_device_authenticator_factory.h"
#include "chrome/browser/profiles/profile.h"
#include "chrome/browser/profiles/profile_observer.h"
#include "chrome/browser/ui/browser_window/public/browser_window_interface.h"
#include "chrome/browser/ui/tabs/tab_strip_model.h"
#include "chrome/browser/ui/tabs/tab_strip_model_observer.h"
#include "chrome/browser/ui/views/frame/browser_view.h"
#include "chrome/browser/ui/views/frame/multi_contents_view.h"
#include "chrome/browser/ui/views/frame/vertical_tab_strip_region_view.h"
#include "components/device_reauth/device_authenticator.h"
#include "components/device_reauth/device_reauth_metrics_util.h"
#include "components/prefs/pref_change_registrar.h"
#include "components/prefs/pref_service.h"
#include "components/prefs/scoped_user_pref_update.h"
#include "components/vector_icons/vector_icons.h"
#include "rumba/espacios/modelo_espacios.h"
#include "rumba/idioma/idioma.h"
#include "rumba/preferencias/preferencias.h"
#include "rumba/recordatorios/avisos.h"
#include "ui/base/idle/idle.h"
#include "ui/base/models/image_model.h"
#include "ui/color/color_id.h"
#include "ui/views/background.h"
#include "ui/views/controls/button/md_text_button.h"
#include "ui/views/controls/image_view.h"
#include "ui/views/controls/label.h"
#include "ui/views/layout/box_layout.h"
#include "ui/views/style/typography.h"
#include "ui/views/view.h"
#include "ui/views/view_observer.h"
#include "ui/views/widget/widget.h"
#include "ui/views/widget/widget_observer.h"

namespace rumba::candado {
namespace {

constexpr base::TimeDelta kSinUsar = base::Minutes(5);
constexpr base::TimeDelta kMirarCada = base::Seconds(20);

// --- Qué espacios están abiertos ahora (por perfil, solo en memoria). ---

class Estado : public ProfileObserver {
 public:
  explicit Estado(Profile* perfil) { observacion_.Observe(perfil); }

  std::set<std::u16string> abiertos;
  base::RepeatingClosureList avisos;

  void OnProfileWillBeDestroyed(Profile* perfil) override;

 private:
  base::ScopedObservation<Profile, ProfileObserver> observacion_{this};
};

std::map<Profile*, std::unique_ptr<Estado>>& Estados() {
  static base::NoDestructor<std::map<Profile*, std::unique_ptr<Estado>>> mapa;
  return *mapa;
}

Estado& EstadoDe(Profile* perfil) {
  auto& mapa = Estados();
  auto it = mapa.find(perfil);
  if (it == mapa.end()) {
    it = mapa.emplace(perfil, std::make_unique<Estado>(perfil)).first;
  }
  return *it->second;
}

void Estado::OnProfileWillBeDestroyed(Profile* perfil) {
  observacion_.Reset();
  auto it = Estados().find(perfil);
  if (it != Estados().end()) {
    base::SingleThreadTaskRunner::GetCurrentDefault()->DeleteSoon(
        FROM_HERE, std::move(it->second));
    Estados().erase(it);
  }
}

void CerrarTodos() {
  for (auto& [perfil, estado] : Estados()) {
    if (!estado->abiertos.empty()) {
      estado->abiertos.clear();
      estado->avisos.Notify();
    }
  }
}

// Vuelve a cerrar al suspender, al bloquear la sesión o tras un rato sin usar
// el equipo.
class Guardia : public base::PowerSuspendObserver {
 public:
  Guardia() {
    base::PowerMonitor::GetInstance()->AddPowerSuspendObserver(this);
    reloj_.Start(FROM_HERE, kMirarCada,
                 base::BindRepeating(&Guardia::Mirar, base::Unretained(this)));
  }

  void OnSuspend() override { CerrarTodos(); }

 private:
  void Mirar() {
    if (ui::CalculateIdleTime() >= kSinUsar.InSeconds() ||
        ui::CheckIdleStateIsLocked()) {
      CerrarTodos();
    }
  }

  base::RepeatingTimer reloj_;
};

void EmpezarGuardia() {
  static base::NoDestructor<Guardia> guardia;
}

// El espacio de delante: su nombre, o vacío.
std::u16string EspacioActivo(TabStripModel* modelo) {
  std::optional<tab_groups::TabGroupId> grupo = modelo->GetFocusedGroup();
  if (!grupo && modelo->active_index() != TabStripModel::kNoTab) {
    grupo = modelo->GetTabGroupForTab(modelo->active_index());
  }
  return grupo ? espacios::NombreDe(modelo, *grupo) : std::u16string();
}

std::u16string ConQue() {
#if BUILDFLAG(IS_MAC)
  return idioma::Texto(u"Desbloquear con Touch ID",
                       u"Unlock with Touch ID");
#else
  return idioma::Texto(u"Desbloquear con Windows Hello",
                       u"Unlock with Windows Hello");
#endif
}

// --- Lo que tapa la web y la lista. ---

class Tapa : public views::View {
 public:
  Tapa(bool web, base::RepeatingClosure desbloquear) {
    auto* caja = SetLayoutManager(std::make_unique<views::BoxLayout>(
        views::BoxLayout::Orientation::kVertical, gfx::Insets(24), 10));
    caja->set_main_axis_alignment(views::BoxLayout::MainAxisAlignment::kCenter);
    caja->set_cross_axis_alignment(
        views::BoxLayout::CrossAxisAlignment::kCenter);
    SetBackground(views::CreateSolidBackground(ui::kColorWindowBackground));
    AddChildView(std::make_unique<views::ImageView>(
        ui::ImageModel::FromVectorIcon(vector_icons::kLockIcon, ui::kColorIcon,
                                       web ? 40 : 20)));
    if (!web) {
      return;
    }
    titulo_ = AddChildView(std::make_unique<views::Label>(
        std::u16string(), views::style::CONTEXT_DIALOG_TITLE,
        views::style::STYLE_PRIMARY));
    AddChildView(std::make_unique<views::Label>(
        idioma::Texto(u"Este espacio tiene candado. Sus pestañas siguen "
                      u"abiertas, pero no se ven.",
                      u"This space is locked. Its tabs are still open, "
                      u"but hidden."),
        views::style::CONTEXT_LABEL, views::style::STYLE_SECONDARY))
        ->SetMultiLine(true);
    boton_ = AddChildView(std::make_unique<views::MdTextButton>(
        std::move(desbloquear), ConQue()));
    boton_->SetStyle(ui::ButtonStyle::kProminent);
  }

  void PonerEspacio(const std::u16string& nombre) {
    if (titulo_) {
      titulo_->SetText(base::StrCat({u"«", nombre, u"»"}));
    }
  }

  void Enfocar() {
    if (boton_) {
      boton_->RequestFocus();
    }
  }

 private:
  raw_ptr<views::Label> titulo_ = nullptr;
  raw_ptr<views::MdTextButton> boton_ = nullptr;
};

// --- Una ventana: tapa y destapa según el espacio de delante. ---

class Cerrojo;
std::map<BrowserView*, std::unique_ptr<Cerrojo>>& Cerrojos() {
  static base::NoDestructor<std::map<BrowserView*, std::unique_ptr<Cerrojo>>>
      mapa;
  return *mapa;
}

class Cerrojo : public TabStripModelObserver,
                public views::ViewObserver,
                public views::WidgetObserver {
 public:
  explicit Cerrojo(BrowserView* vista)
      : vista_(vista),
        perfil_(vista->browser()->GetProfile()),
        modelo_(vista->browser()->GetTabStripModel()) {
    modelo_->AddObserver(this);
    ventana_.Observe(vista->GetWidget());
    suscripcion_ = EstadoDe(perfil_).avisos.Add(
        base::BindRepeating(&Cerrojo::Revisar, base::Unretained(this)));
    preferencias_.Init(perfil_->GetPrefs());
    preferencias_.Add(kEspaciosConCandado,
                      base::BindRepeating(&Cerrojo::Revisar,
                                          base::Unretained(this)));
    vistas_.AddObservation(vista->multi_contents_view());
    if (VerticalTabStripRegionView* lateral = vista->RumbaLateral()) {
      vistas_.AddObservation(lateral);
      if (views::View* lista = lateral->RumbaListaPestanas()) {
        vistas_.AddObservation(lista);
      }
    }
    Revisar();
  }

  ~Cerrojo() override { Quitar(); }

  void Revisar() {
    const std::u16string espacio = EspacioActivo(modelo_);
    const bool cerrado = !espacio.empty() && ConCandado(perfil_, espacio) &&
                         !EstadoDe(perfil_).abiertos.contains(espacio);
    if (!cerrado) {
      espacio_.clear();
      Quitar();
      return;
    }
    const bool nuevo = !web_;
    espacio_ = espacio;
    if (!web_) {
      web_ = Crear(/*web=*/true, "RumbaCandadoWeb");
      lista_ = Crear(/*web=*/false, "RumbaCandadoLista");
    }
    static_cast<Tapa*>(web_->GetContentsView())->PonerEspacio(espacio);
    Colocar();
    if (nuevo && vista_->GetWidget()->IsActive()) {
      // Que el teclado no siga en la web tapada.
      static_cast<Tapa*>(web_->GetContentsView())->Enfocar();
    }
  }

  // TabStripModelObserver:
  void OnTabStripModelChanged(TabStripModel* modelo,
                              const TabStripModelChange& cambio,
                              const TabStripSelectionChange& seleccion) override {
    Revisar();
  }
  void OnTabGroupFocusChanged(
      std::optional<tab_groups::TabGroupId> nuevo,
      std::optional<tab_groups::TabGroupId> antes) override {
    Revisar();
  }

  // views::ViewObserver:
  void OnViewBoundsChanged(views::View* vista) override { Colocar(); }
  void OnViewVisibilityChanged(views::View* vista,
                               views::View* inicio,
                               bool visible) override {
    Colocar();
  }
  void OnViewIsDeleting(views::View* vista) override {
    vistas_.RemoveObservation(vista);
  }

  // views::WidgetObserver:
  void OnWidgetDestroying(views::Widget* widget) override {
    ventana_.Reset();
    vistas_.RemoveAllObservations();
    modelo_->RemoveObserver(this);
    suscripcion_ = {};
    preferencias_.RemoveAll();
    Quitar();
    // Se borra a sí mismo, después.
    BrowserView* vista = vista_;
    vista_ = nullptr;
    modelo_ = nullptr;
    base::SingleThreadTaskRunner::GetCurrentDefault()->DeleteSoon(
        FROM_HERE, std::move(Cerrojos()[vista]));
    Cerrojos().erase(vista);
  }

 private:
  std::unique_ptr<views::Widget> Crear(bool web, const char* nombre) {
    auto widget = std::make_unique<views::Widget>();
    views::Widget::InitParams params(
        views::Widget::InitParams::CLIENT_OWNS_WIDGET,
        views::Widget::InitParams::TYPE_CONTROL);
    params.name = nombre;
    params.parent = vista_->GetWidget()->GetNativeView();
    widget->Init(std::move(params));
    widget->SetContentsView(std::make_unique<Tapa>(
        web, base::BindRepeating(&Cerrojo::Desbloquear,
                                 weak_factory_.GetWeakPtr())));
    return widget;
  }

  void Colocar() {
    if (!web_) {
      return;
    }
    views::View* web = vista_->multi_contents_view();
    web_->SetBounds(web->ConvertRectToWidget(web->GetLocalBounds()));
    web_->ShowInactive();
    VerticalTabStripRegionView* lateral = vista_->RumbaLateral();
    views::View* lista = lateral ? lateral->RumbaListaPestanas() : nullptr;
    if (lista && lista->IsDrawn() && !lista->GetLocalBounds().IsEmpty()) {
      lista_->SetBounds(lista->ConvertRectToWidget(lista->GetLocalBounds()));
      lista_->ShowInactive();
    } else {
      lista_->Hide();
    }
  }

  void Quitar() {
    autenticador_.reset();
    for (std::unique_ptr<views::Widget>* w : {&web_, &lista_}) {
      if (*w) {
        base::SingleThreadTaskRunner::GetCurrentDefault()->DeleteSoon(
            FROM_HERE, std::move(*w));
      }
    }
  }

  void Desbloquear() {
    if (autenticador_ || espacio_.empty()) {
      return;
    }
    autenticador_ = ChromeDeviceAuthenticatorFactory::GetForProfile(
        perfil_, vista_->GetWidget()->GetNativeWindow(),
        device_reauth::DeviceAuthParams(
            base::TimeDelta(), device_reauth::DeviceAuthSource::kIncognito));
    autenticador_->AuthenticateWithMessage(
        base::StrCat({idioma::Texto(u"Rumba quiere abrir el espacio «",
                                    u"Rumba wants to open the space “"),
                      espacio_, idioma::Texto(u"»", u"”")}),
        base::BindOnce(&Cerrojo::AlAutenticar, weak_factory_.GetWeakPtr(),
                       espacio_));
  }

  void AlAutenticar(std::u16string espacio, bool bien) {
    // No se borra dentro de su propia respuesta.
    base::SingleThreadTaskRunner::GetCurrentDefault()->DeleteSoon(
        FROM_HERE, std::move(autenticador_));
    if (bien) {
      Estado& estado = EstadoDe(perfil_);
      estado.abiertos.insert(espacio);
      estado.avisos.Notify();
    }
  }

  raw_ptr<BrowserView> vista_;
  raw_ptr<Profile> perfil_;
  raw_ptr<TabStripModel> modelo_;
  std::u16string espacio_;
  std::unique_ptr<views::Widget> web_;
  std::unique_ptr<views::Widget> lista_;
  std::unique_ptr<device_reauth::DeviceAuthenticator> autenticador_;
  base::CallbackListSubscription suscripcion_;
  PrefChangeRegistrar preferencias_;
  base::ScopedObservation<views::Widget, views::WidgetObserver> ventana_{this};
  base::ScopedMultiSourceObservation<views::View, views::ViewObserver> vistas_{
      this};
  base::WeakPtrFactory<Cerrojo> weak_factory_{this};
};

void PonerCandado(Profile* perfil, const std::u16string& espacio, bool poner) {
  ScopedListPrefUpdate lista(perfil->GetPrefs(), kEspaciosConCandado);
  const std::string nombre = base::UTF16ToUTF8(espacio);
  lista->EraseIf([&](const base::Value& v) {
    return v.is_string() && v.GetString() == nombre;
  });
  if (poner) {
    lista->Append(nombre);
  }
}

}  // namespace

void Vigilar(BrowserView* vista) {
  Profile* perfil = vista->browser()->GetProfile();
  if (perfil->IsOffTheRecord() || !vista->GetWidget() ||
      Cerrojos().contains(vista) ||
      !vista->browser()->GetTabStripModel()->SupportsTabGroups()) {
    return;
  }
  EmpezarGuardia();
  Cerrojos()[vista] = std::make_unique<Cerrojo>(vista);
}

bool ConCandado(Profile* perfil, const std::u16string& espacio) {
  const std::string nombre = base::UTF16ToUTF8(espacio);
  for (const base::Value& v : perfil->GetPrefs()->GetList(kEspaciosConCandado)) {
    if (v.is_string() && v.GetString() == nombre) {
      return true;
    }
  }
  return false;
}

void AlternarEnActivo(BrowserWindowInterface* ventana) {
  Profile* perfil = ventana->GetProfile();
  if (perfil->IsOffTheRecord()) {
    return;
  }
  const std::u16string espacio = EspacioActivo(ventana->GetTabStripModel());
  if (espacio.empty()) {
    AvisoEnVentana(ventana, idioma::Texto(u"Entra antes en un espacio.",
                                          u"Open a space first."));
    return;
  }
  if (ConCandado(perfil, espacio)) {
    PonerCandado(perfil, espacio, false);
    AvisoEnVentana(
        ventana,
        base::StrCat({idioma::Texto(u"Quitado el candado de «",
                                    u"Removed the lock from “"),
                      espacio, idioma::Texto(u"»", u"”")}),
        base::BindOnce(&PonerCandado, perfil, espacio, true));
    return;
  }
  // Se queda abierto hasta que toque cerrarse.
  EstadoDe(perfil).abiertos.insert(espacio);
  PonerCandado(perfil, espacio, true);
  AvisoEnVentana(
      ventana,
      base::StrCat(
          {idioma::Texto(u"Candado puesto en «", u"Locked “"), espacio,
           idioma::Texto(u"». Se cierra al suspender, tras 5 min sin usar el "
                         u"equipo o con «Bloquear ahora».",
                         u"”. It locks on sleep, after 5 idle minutes or "
                         u"with “Lock now”.")}),
      base::BindOnce(&PonerCandado, perfil, espacio, false));
}

void BloquearAhora(Profile* perfil) {
  Estado& estado = EstadoDe(perfil);
  estado.abiertos.clear();
  estado.avisos.Notify();
}

}  // namespace rumba::candado
