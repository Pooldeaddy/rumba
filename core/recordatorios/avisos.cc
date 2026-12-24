#include "rumba/recordatorios/avisos.h"

#include <map>
#include <memory>
#include <optional>
#include <utility>
#include <vector>

#include "base/functional/bind.h"
#include "base/memory/raw_ptr.h"
#include "base/memory/weak_ptr.h"
#include "base/no_destructor.h"
#include "base/scoped_observation.h"
#include "base/strings/strcat.h"
#include "base/strings/utf_string_conversions.h"
#include "base/task/single_thread_task_runner.h"
#include "base/timer/timer.h"
#include "base/timer/wall_clock_timer.h"
#include "chrome/browser/notifications/notification_display_service.h"
#include "chrome/browser/notifications/notification_display_service_factory.h"
#include "chrome/browser/notifications/rumba_notification_handler.h"
#include "chrome/browser/profiles/profile.h"
#include "chrome/browser/profiles/profile_observer.h"
#include "chrome/browser/ui/browser_tabstrip.h"
#include "chrome/browser/ui/browser_window/public/browser_window_interface.h"
#include "chrome/browser/ui/browser_window/public/browser_window_interface_iterator.h"
#include "chrome/browser/ui/tabs/tab_enums.h"
#include "chrome/browser/ui/tabs/tab_strip_model.h"
#include "chrome/browser/ui/tabs/tab_strip_model_delegate.h"
#include "chrome/browser/ui/views/frame/browser_view.h"
#include "chrome/browser/ui/views/frame/multi_contents_view.h"
#include "content/public/browser/web_contents.h"
#include "rumba/biblioteca/abrir.h"
#include "rumba/espacios/modelo_espacios.h"
#include "rumba/carpetas/datos_carpeta.h"
#include "rumba/idioma/idioma.h"
#include "rumba/recordatorios/menu.h"
#include "rumba/recordatorios/recordatorios.h"
#include "ui/color/color_id.h"
#include "ui/message_center/public/cpp/notification.h"
#include "ui/views/background.h"
#include "ui/views/controls/button/md_text_button.h"
#include "ui/views/controls/label.h"
#include "ui/views/layout/box_layout.h"
#include "ui/views/view_observer.h"
#include "ui/views/widget/widget.h"
#include "url/gurl.h"

namespace rumba::recordatorios {
namespace {

constexpr char kPrefijoAviso[] = "rumba-recordatorio-";
constexpr char kNotificador[] = "rumba_recordatorios";
constexpr int kBotonPosponer = 0;
constexpr int kBotonHecho = 1;
constexpr base::TimeDelta kPosponer = base::Minutes(10);
constexpr base::TimeDelta kDuraConfirmacion = base::Seconds(6);
constexpr int kMargen = 10;

// La pestaña abierta con esa dirección en alguna ventana del perfil.
bool IrAPestana(Profile* perfil, const GURL& url) {
  bool encontrada = false;
  ForEachCurrentBrowserWindowInterfaceOrderedByActivation(
      [&](BrowserWindowInterface* ventana) {
        if (ventana->GetProfile() != perfil) {
          return true;
        }
        TabStripModel* modelo = ventana->GetTabStripModel();
        for (int i = 0; i < modelo->count(); ++i) {
          if (modelo->GetWebContentsAt(i)->GetLastCommittedURL() == url) {
            modelo->ActivateTabAt(i);
            if (BrowserView* vista =
                    BrowserView::GetBrowserViewForBrowser(ventana)) {
              vista->Activate();
            }
            encontrada = true;
            return false;
          }
        }
        return true;
      });
  return encontrada;
}

// Abre `url` en su espacio (por nombre), detrás, en la última ventana.
void AbrirEnEspacio(Profile* perfil,
                    const GURL& url,
                    const std::string& espacio,
                    bool delante) {
  BrowserWindowInterface* ventana = espacios::UltimaVentana(perfil);
  if (!ventana) {
    return;
  }
  TabStripModel* modelo = ventana->GetTabStripModel();
  std::optional<tab_groups::TabGroupId> grupo =
      espacios::Buscar(modelo, base::UTF8ToUTF16(espacio));
  if (!grupo) {
    grupo = modelo->GetFocusedGroup();
  }
  if (delante && grupo && grupo != modelo->GetFocusedGroup()) {
    modelo->EnterFocusMode(*grupo);
  }
  chrome::AddTabAt(ventana, url, -1, delante, grupo);
}

// --- Confirmación en la ventana: «Te lo recuerdo mañana a las 9:00». ---

class Confirmacion : public views::View {
 public:
  Confirmacion(const std::u16string& texto, base::RepeatingClosure deshacer) {
    auto* caja = SetLayoutManager(std::make_unique<views::BoxLayout>(
        views::BoxLayout::Orientation::kHorizontal, gfx::Insets::VH(10, 14),
        12));
    caja->set_cross_axis_alignment(
        views::BoxLayout::CrossAxisAlignment::kCenter);
    SetBackground(
        views::CreateRoundedRectBackground(ui::kColorSysTonalContainer, 14));
    auto* etiqueta = AddChildView(std::make_unique<views::Label>(
        texto, views::style::CONTEXT_LABEL, views::style::STYLE_BODY_3_EMPHASIS));
    etiqueta->SetMaximumWidthSingleLine(380);
    etiqueta->SetElideBehavior(gfx::ELIDE_TAIL);
    if (deshacer) {
      AddChildView(std::make_unique<views::MdTextButton>(
          std::move(deshacer), idioma::Texto(u"Deshacer", u"Undo")));
    }
  }
};

class Confirmador : public views::ViewObserver {
 public:
  static Confirmador& Get() {
    static base::NoDestructor<Confirmador> confirmador;
    return *confirmador;
  }

  void Mostrar(BrowserWindowInterface* ventana,
               const std::u16string& texto,
               base::OnceClosure deshacer) {
    Cerrar();
    BrowserView* vista = BrowserView::GetBrowserViewForBrowser(ventana);
    if (!vista || !vista->GetWidget()) {
      return;
    }
    vista_ = vista->GetAsWeakPtr();
    deshacer_ = std::move(deshacer);
    widget_ = std::make_unique<views::Widget>();
    views::Widget::InitParams params(
        views::Widget::InitParams::CLIENT_OWNS_WIDGET,
        views::Widget::InitParams::TYPE_CONTROL);
    params.name = "RumbaRecordatorioGuardado";
    params.parent = vista->GetWidget()->GetNativeView();
    params.opacity = views::Widget::InitParams::WindowOpacity::kTranslucent;
    params.activatable = views::Widget::InitParams::Activatable::kNo;
    widget_->Init(std::move(params));
    contenido_ = widget_->SetContentsView(std::make_unique<Confirmacion>(
        texto, deshacer_ ? base::BindRepeating(&Confirmador::Deshacer,
                                               base::Unretained(this))
                         : base::RepeatingClosure()));
    observacion_.Observe(vista->multi_contents_view());
    Colocar();
    widget_->ShowInactive();
    temporizador_.Start(FROM_HERE, kDuraConfirmacion,
                        base::BindOnce(&Confirmador::Cerrar,
                                       base::Unretained(this)));
  }

  void Cerrar() {
    temporizador_.Stop();
    observacion_.Reset();
    contenido_ = nullptr;
    deshacer_.Reset();
    if (widget_) {
      base::SingleThreadTaskRunner::GetCurrentDefault()->DeleteSoon(
          FROM_HERE, std::move(widget_));
    }
  }

  // views::ViewObserver:
  void OnViewBoundsChanged(views::View* vista) override { Colocar(); }
  void OnViewIsDeleting(views::View* vista) override { Cerrar(); }

 private:
  // Abajo, en el centro de la web.
  void Colocar() {
    if (!widget_ || !vista_) {
      return;
    }
    views::View* web = vista_->multi_contents_view();
    const gfx::Rect zona = web->ConvertRectToWidget(web->GetLocalBounds());
    const gfx::Size tamano = contenido_->GetPreferredSize();
    widget_->SetBounds(gfx::Rect(zona.CenterPoint().x() - tamano.width() / 2,
                                 zona.bottom() - kMargen * 2 - tamano.height(),
                                 tamano.width(), tamano.height()));
  }

  void Deshacer() {
    base::OnceClosure deshacer = std::move(deshacer_);
    Cerrar();
    if (deshacer) {
      std::move(deshacer).Run();
    }
  }

  base::WeakPtr<BrowserView> vista_;
  base::OnceClosure deshacer_;
  std::unique_ptr<views::Widget> widget_;
  raw_ptr<Confirmacion> contenido_ = nullptr;
  base::OneShotTimer temporizador_;
  base::ScopedObservation<views::View, views::ViewObserver> observacion_{this};
};

// --- El vigilante de cada perfil. ---

class Vigilante;
std::map<Profile*, std::unique_ptr<Vigilante>>& Vigilantes() {
  static base::NoDestructor<std::map<Profile*, std::unique_ptr<Vigilante>>>
      mapa;
  return *mapa;
}

class Vigilante : public ProfileObserver {
 public:
  explicit Vigilante(Profile* perfil) : perfil_(perfil) {
    observacion_.Observe(perfil);
    suscripcion_ = AlCambiar(
        perfil, base::BindRepeating(&Vigilante::Revisar,
                                    weak_factory_.GetWeakPtr()));
    Revisar();
  }

  // Un clic en un aviso de este perfil.
  void Clic(const std::string& id, std::optional<int> boton) {
    Obtener(perfil_, base::BindOnce(&Vigilante::AtenderClic,
                                    weak_factory_.GetWeakPtr(), id, boton));
  }

  // ProfileObserver:
  void OnProfileWillBeDestroyed(Profile* perfil) override {
    observacion_.Reset();
    temporizador_.Stop();
    // Se borra a sí mismo: no tocar nada después.
    base::SingleThreadTaskRunner::GetCurrentDefault()->DeleteSoon(
        FROM_HERE, std::move(Vigilantes()[perfil]));
    Vigilantes().erase(perfil);
  }

 private:
  void Revisar() {
    Obtener(perfil_, base::BindOnce(&Vigilante::AlObtener,
                                    weak_factory_.GetWeakPtr()));
  }

  void AlObtener(std::vector<Recordatorio> todos) {
    const base::Time ahora = base::Time::Now();
    std::optional<base::Time> proximo;
    for (Recordatorio& r : todos) {
      if (r.hecho || r.avisado) {
        continue;
      }
      if (r.cuando <= ahora + base::Seconds(1)) {
        Avisar(std::move(r));
      } else if (!proximo || r.cuando < *proximo) {
        proximo = r.cuando;
      }
    }
    if (proximo) {
      temporizador_.Start(FROM_HERE, *proximo,
                          base::BindOnce(&Vigilante::Revisar,
                                         weak_factory_.GetWeakPtr()));
    } else {
      temporizador_.Stop();
    }
  }

  void Avisar(Recordatorio r) {
    r.avisado = true;
    Guardar(perfil_, r);
    const GURL url(r.url);
    const bool pestana = url.is_valid();
    if (pestana && !IrAPestanaSinActivar(url)) {
      AbrirEnEspacio(perfil_, url, r.espacio, /*delante=*/false);
    }
    message_center::RichNotificationData datos;
    datos.buttons.emplace_back(
        idioma::Texto(u"Posponer 10 min", u"Snooze 10 min"));
    datos.buttons.emplace_back(idioma::Texto(u"Hecho", u"Done"));
    datos.timestamp = r.cuando;
    const std::u16string texto = base::UTF8ToUTF16(r.texto);
    message_center::Notification aviso(
        message_center::NOTIFICATION_TYPE_SIMPLE, kPrefijoAviso + r.id,
        pestana ? idioma::Texto(u"Vuelve una pestaña", u"A tab is back")
                : idioma::Texto(u"Recordatorio", u"Reminder"),
        texto.empty() ? base::UTF8ToUTF16(url.host()) : texto,
        ui::ImageModel(), /*display_source=*/u"Rumba", /*origin_url=*/GURL(),
        message_center::NotifierId(message_center::NotifierType::APPLICATION,
                                   kNotificador),
        datos, /*delegate=*/nullptr);
    if (NotificationDisplayService* servicio =
            NotificationDisplayServiceFactory::GetForProfile(perfil_)) {
      servicio->Display(NotificationHandler::Type::RUMBA, aviso,
                        /*metadata=*/nullptr);
    }
  }

  // Si ya está abierta, no se abre otra (sin cambiar de pestaña).
  bool IrAPestanaSinActivar(const GURL& url) {
    bool hay = false;
    ForEachCurrentBrowserWindowInterfaceOrderedByActivation(
        [&](BrowserWindowInterface* ventana) {
          if (ventana->GetProfile() == perfil_) {
            TabStripModel* modelo = ventana->GetTabStripModel();
            for (int i = 0; i < modelo->count() && !hay; ++i) {
              hay = modelo->GetWebContentsAt(i)->GetLastCommittedURL() == url;
            }
          }
          return !hay;
        });
    return hay;
  }

  void AtenderClic(const std::string& aviso,
                   std::optional<int> boton,
                   std::vector<Recordatorio> todos) {
    const std::string id = aviso.substr(std::string(kPrefijoAviso).size());
    auto r = std::ranges::find(todos, id, &Recordatorio::id);
    if (r == todos.end()) {
      return;
    }
    if (NotificationDisplayService* servicio =
            NotificationDisplayServiceFactory::GetForProfile(perfil_)) {
      servicio->Close(NotificationHandler::Type::RUMBA, aviso);
    }
    if (boton == kBotonPosponer) {
      r->cuando = base::Time::Now() + kPosponer;
      r->avisado = false;
      Guardar(perfil_, *r);
      return;
    }
    if (boton == kBotonHecho) {
      r->hecho = true;
      Guardar(perfil_, *r);
      return;
    }
    // En el aviso: a la pestaña, o al calendario.
    const GURL url(r->url);
    if (url.is_valid()) {
      if (!IrAPestana(perfil_, url)) {
        AbrirEnEspacio(perfil_, url, r->espacio, /*delante=*/true);
      }
      r->hecho = true;
      Guardar(perfil_, *r);
    } else if (BrowserWindowInterface* ventana =
                   espacios::UltimaVentana(perfil_)) {
      biblioteca::Abrir(ventana, "calendario");
      if (BrowserView* vista = BrowserView::GetBrowserViewForBrowser(ventana)) {
        vista->Activate();
      }
    }
  }

  raw_ptr<Profile> perfil_;
  base::WallClockTimer temporizador_;
  base::CallbackListSubscription suscripcion_;
  base::ScopedObservation<Profile, ProfileObserver> observacion_{this};
  base::WeakPtrFactory<Vigilante> weak_factory_{this};
};

void PosponerPestanas(TabStripModel* modelo,
                      const std::vector<tabs::TabHandle>& pestanas,
                      base::Time cuando) {
  Profile* perfil = modelo->profile();
  BrowserWindowInterface* ventana =
      modelo->delegate()->GetBrowserWindowInterface();
  struct Pospuesta {
    std::string id;
    GURL url;
    std::string espacio;
  };
  std::vector<Pospuesta> pospuestas;
  for (const tabs::TabHandle& handle : pestanas) {
    tabs::TabInterface* pestana = handle.Get();
    if (!pestana) {
      continue;
    }
    content::WebContents* web = pestana->GetContents();
    const GURL url = web->GetLastCommittedURL();
    if (!url.is_valid() || url.is_empty()) {
      continue;
    }
    const int indice = modelo->GetIndexOfTab(pestana);
    std::string espacio;
    if (const auto grupo = modelo->GetTabGroupForTab(indice)) {
      espacio = base::UTF16ToUTF8(espacios::NombreDe(modelo, *grupo));
    }
    Recordatorio r;
    r.texto = base::UTF16ToUTF8(carpetas::TituloDe(web));
    r.url = url.spec();
    r.espacio = espacio;
    r.cuando = cuando;
    const std::string id = Guardar(perfil, std::move(r));
    if (id.empty()) {
      continue;
    }
    pospuestas.push_back({id, url, espacio});
  }
  if (pospuestas.empty()) {
    return;
  }
  // Se cierran después, de la última a la primera para no mover índices.
  std::vector<int> indices;
  for (const tabs::TabHandle& handle : pestanas) {
    if (handle.Get()) {
      indices.push_back(modelo->GetIndexOfTab(handle));
    }
  }
  std::ranges::sort(indices, std::ranges::greater());
  for (int indice : indices) {
    if (indice != TabStripModel::kNoTab && modelo->count() > 1) {
      modelo->CloseWebContentsAt(indice, TabCloseTypes::CLOSE_USER_GESTURE);
    }
  }
  const std::u16string cuando_texto = Describir(cuando, base::Time::Now());
  Confirmador::Get().Mostrar(
      ventana,
      base::StrCat({pospuestas.size() == 1
                        ? idioma::Texto(u"Te la recuerdo ", u"I'll remind you ")
                        : idioma::Texto(u"Te las recuerdo ",
                                        u"I'll remind you "),
                    cuando_texto}),
      base::BindOnce(
          [](Profile* perfil, std::vector<Pospuesta> pospuestas) {
            for (const Pospuesta& p : pospuestas) {
              Borrar(perfil, p.id);
              AbrirEnEspacio(perfil, p.url, p.espacio, /*delante=*/true);
            }
          },
          perfil, std::move(pospuestas)));
}

}  // namespace

void Vigilar(Profile* perfil) {
  if (!perfil || perfil->IsOffTheRecord()) {
    return;
  }
  static bool registrado = false;
  if (!registrado) {
    registrado = true;
    RegistrarPosponer(&PosponerPestanas);
    RumbaNotificationHandler::PonerClic(base::BindRepeating(
        [](Profile* perfil, const std::string& id, std::optional<int> boton) {
          if (!id.starts_with(kPrefijoAviso)) {
            return;
          }
          auto vigilante = Vigilantes().find(perfil);
          if (vigilante != Vigilantes().end()) {
            vigilante->second->Clic(id, boton);
          }
        }));
  }
  if (!Vigilantes().contains(perfil)) {
    Vigilantes()[perfil] = std::make_unique<Vigilante>(perfil);
  }
}

void Crear(BrowserWindowInterface* ventana,
           const std::u16string& que,
           base::Time cuando) {
  Profile* perfil = ventana->GetProfile();
  Recordatorio r;
  r.texto = base::UTF16ToUTF8(que);
  r.cuando = cuando;
  const std::string id = Guardar(perfil, std::move(r));
  if (id.empty()) {
    return;
  }
  Confirmador::Get().Mostrar(
      ventana,
      base::StrCat({idioma::Texto(u"Te lo recuerdo ", u"I'll remind you "),
                    Describir(cuando, base::Time::Now())}),
      base::BindOnce(&Borrar, perfil, id));
}

void PosponerActiva(BrowserWindowInterface* ventana, base::Time cuando) {
  TabStripModel* modelo = ventana->GetTabStripModel();
  if (tabs::TabInterface* activa = modelo->GetActiveTab()) {
    PosponerPestanas(modelo, {activa->GetHandle()}, cuando);
  }
}

}  // namespace rumba::recordatorios

namespace rumba {

void AvisoEnVentana(BrowserWindowInterface* ventana,
                    const std::u16string& texto,
                    base::OnceClosure deshacer) {
  recordatorios::Confirmador::Get().Mostrar(ventana, texto,
                                            std::move(deshacer));
}

}  // namespace rumba
