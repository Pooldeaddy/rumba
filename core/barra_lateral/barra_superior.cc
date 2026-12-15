#include "rumba/barra_lateral/barra_superior.h"

#include <algorithm>
#include <limits>
#include <string>
#include <utility>
#include <vector>

#include "base/strings/string_number_conversions.h"
#include "base/values.h"
#include "components/prefs/pref_service.h"
#include "rumba/preferencias/preferencias.h"
#include "ui/base/class_property.h"
#include "ui/base/models/image_model.h"
#include "ui/base/mojom/menu_source_type.mojom.h"
#include "ui/compositor/layer.h"
#include "ui/events/base_event_utils.h"
#include "ui/events/event.h"
#include "ui/gfx/geometry/rect.h"
#include "ui/gfx/geometry/size.h"
#include "ui/views/accessibility/view_accessibility.h"
#include "ui/views/controls/button/button.h"
#include "ui/views/controls/button/image_button.h"
#include "ui/views/controls/button/label_button.h"
#include "ui/views/controls/menu/menu_runner.h"
#include "ui/views/controls/menu/menu_types.h"
#include "ui/views/layout/layout_manager_base.h"
#include "ui/views/view.h"
#include "ui/views/view_utils.h"
#include "ui/views/widget/widget.h"

namespace rumba {

DEFINE_UI_CLASS_PROPERTY_KEY(int, kAnchoZonaBotones, 0)

namespace {

// Opacidad de las capas propias de `vista` y de lo que lleva dentro.
void Opacidad(views::View* vista, float opacidad) {
  if (vista->layer()) {
    vista->layer()->SetOpacity(opacidad);
    return;
  }
  for (views::View* hijo : vista->children()) {
    Opacidad(hijo, opacidad);
  }
}

constexpr int kMargen = 6;       // a los lados de la zona de botones
constexpr int kEntreBotones = 2;

}  // namespace

BarraSuperior::BarraSuperior(views::View* barra,
                             views::View* direcciones,
                             views::View* menu,
                             views::View* desborde,
                             std::vector<views::View*> fuera,
                             const views::LayoutManagerBase* gestor,
                             PrefService* preferencias)
    : barra_(barra),
      direcciones_(direcciones),
      menu_(menu),
      desborde_(desborde),
      gestor_(gestor),
      preferencias_(preferencias) {
  for (views::View* vista : fuera) {
    if (vista) {
      fuera_.push_back(vista);
    }
  }
}

BarraSuperior::~BarraSuperior() = default;

void BarraSuperior::SetActiva(bool activa) {
  if (activa_ == activa) {
    return;
  }
  activa_ = activa;
  if (!activa_) {
    TerminarArrastre(/*guardar=*/false);
    if (desborde_) {
      desborde_->SetVisible(false);
    }
  }
}

std::string BarraSuperior::Clave(const views::View* vista) {
  std::string clase(vista->GetClassName());
  // El botón de los escudos era un ToolbarButton cualquiera: se guarda con
  // ese nombre para no perder el orden guardado antes.
  if (clase == "BotonEscudos") {
    clase = "ToolbarButton";
  }
  return clase + ":" + base::NumberToString(vista->GetID());
}

std::vector<views::View*> BarraSuperior::Unidades() const {
  std::vector<views::View*> unidades;
  for (views::View* hijo : barra_->children()) {
    if (hijo == direcciones_ || hijo == menu_ || hijo == desborde_ ||
        std::ranges::contains(fuera_, hijo)) {
      continue;
    }
    // Los ocultos a propósito (los que el usuario no tiene configurados) no
    // cuentan; los que el reparto de Chromium ocultó por falta de sitio, sí.
    const bool mostrable =
        gestor_ ? gestor_->CanBeVisible(hijo) : hijo->GetVisible();
    if (!mostrable || hijo->GetPreferredSize().width() <= 0) {
      continue;
    }
    unidades.push_back(hijo);
  }

  // En el orden guardado; los que no están en él, al final, en el orden de
  // Chromium.
  if (preferencias_) {
    const base::ListValue& orden =
        preferencias_->GetList(kOrdenBotonesBarraSuperior);
    auto posicion = [&orden](const views::View* vista) {
      const std::string clave = Clave(vista);
      for (size_t i = 0; i < orden.size(); ++i) {
        if (orden[i].is_string() && orden[i].GetString() == clave) {
          return i;
        }
      }
      return std::numeric_limits<size_t>::max();
    };
    std::ranges::stable_sort(unidades, {}, posicion);
  }
  return unidades;
}

views::View* BarraSuperior::UnidadDe(views::View* vista) const {
  while (vista && vista->parent() != barra_) {
    vista = vista->parent();
  }
  if (!vista || vista == direcciones_ || vista == menu_ ||
      vista == desborde_ || std::ranges::contains(fuera_, vista)) {
    return nullptr;
  }
  return vista;
}

void BarraSuperior::Colocar() {
  const int ancho = barra_->width();
  const int alto = barra_->height();
  const int zona = std::clamp(barra_->GetProperty(kAnchoZonaBotones), 0, ancho);

  auto tamano = [alto](views::View* vista) {
    gfx::Size tam = vista->GetPreferredSize();
    tam.set_height(std::min(tam.height(), alto));
    return tam;
  };
  auto poner = [this, alto](views::View* vista, int x, const gfx::Size& tam) {
    // Los que el reparto de Chromium ocultó por falta de sitio vuelven a
    // verse; como aquí no se hace ese reparto, no se repite.
    if (!vista->GetVisible()) {
      vista->SetVisible(true);
    }
    Opacidad(vista, 1.0f);
    vista->SetBoundsRect(barra_->GetMirroredRect(gfx::Rect(
        x, (alto - tam.height()) / 2, tam.width(), tam.height())));
  };

  // Durante un arrastre, el orden provisional (solo con los que siguen).
  std::vector<views::View*> unidades = Unidades();
  if (orden_provisional_) {
    std::vector<views::View*> provisional;
    for (views::View* vista : *orden_provisional_) {
      if (std::ranges::contains(unidades, vista)) {
        provisional.push_back(vista);
      }
    }
    for (views::View* vista : unidades) {
      if (!std::ranges::contains(provisional, vista)) {
        provisional.push_back(vista);
      }
    }
    unidades = std::move(provisional);
  }

  // El menú principal, al final de la zona.
  const int inicio = kMargen;
  int fin = std::max(inicio, zona - kMargen);
  if (menu_) {
    const gfx::Size tam = tamano(menu_);
    poner(menu_, std::max(inicio, fin - tam.width()), tam);
    fin = std::max(inicio, fin - tam.width() - kEntreBotones);
  }

  // Cuántos caben; si no caben todos, se guarda sitio para «»».
  std::vector<gfx::Size> tamanos;
  int total = 0;
  for (views::View* vista : unidades) {
    tamanos.push_back(tamano(vista));
    total += tamanos.back().width() + kEntreBotones;
  }
  size_t caben = unidades.size();
  if (inicio + total > fin + kEntreBotones) {
    const int fin_con_desborde =
        fin - (desborde_ ? tamano(desborde_).width() + kEntreBotones : 0);
    int x = inicio;
    caben = 0;
    while (caben < unidades.size() &&
           x + tamanos[caben].width() <= fin_con_desborde) {
      x += tamanos[caben].width() + kEntreBotones;
      ++caben;
    }
  }

  int x = inicio;
  for (size_t i = 0; i < caben; ++i) {
    poner(unidades[i], x, tamanos[i]);
    x += tamanos[i].width() + kEntreBotones;
  }

  // Los que no caben: en el menú «»». Se quedan visibles pero sin tamaño,
  // debajo de «»», para que lo que abran (menús, burbujas) salga ahí.
  desbordados_.clear();
  if (caben < unidades.size() && desborde_) {
    const gfx::Size tam = tamano(desborde_);
    poner(desborde_, x, tam);
    const gfx::Rect ancla = desborde_->bounds();
    for (size_t i = caben; i < unidades.size(); ++i) {
      if (!unidades[i]->GetVisible()) {
        unidades[i]->SetVisible(true);
      }
      unidades[i]->SetBoundsRect(
          gfx::Rect(ancla.x(), ancla.bottom(), 0, 0));
      // Los que pintan en su propia capa (el perfil) no se recortan al quedarse
      // sin tamaño.
      Opacidad(unidades[i], 0.0f);
      desbordados_.push_back(unidades[i]);
    }
  } else if (desborde_ && desborde_->GetVisible()) {
    desborde_->SetVisible(false);
  }

  // El que se arrastra sigue al ratón.
  if (arrastrando_ && pulsado_ &&
      std::ranges::contains(unidades.begin(), unidades.begin() + caben,
                            pulsado_.get())) {
    const gfx::Size tam = tamano(pulsado_);
    poner(pulsado_,
          std::clamp(x_raton_ - desplazamiento_, inicio,
                     std::max(inicio, fin - tam.width())),
          tam);
  }

  // La barra de direcciones, centrada en lo que queda a la derecha.
  if (direcciones_) {
    const int izquierda = zona + kMargen;
    const int disponible = std::max(0, ancho - kMargen - izquierda);
    const int ancho_direcciones = std::min(disponible, kAnchoMaximoDirecciones);
    gfx::Size tam(ancho_direcciones,
                  std::min(direcciones_->GetPreferredSize().height(),
                           kAltoControlesBarraSuperior));
    poner(direcciones_, izquierda + (disponible - ancho_direcciones) / 2, tam);
  }

  // El resto (separadores...), sin tamaño.
  for (views::View* hijo : barra_->children()) {
    if (hijo != direcciones_ && hijo != menu_ && hijo != desborde_ &&
        !std::ranges::contains(unidades, hijo)) {
      hijo->SetBoundsRect(gfx::Rect());
    }
  }
}

void BarraSuperior::MostrarDesborde() {
  if (desbordados_.empty() || !desborde_ || !barra_->GetWidget()) {
    return;
  }
  objetivos_.clear();
  modelo_menu_ = std::make_unique<ui::SimpleMenuModel>(this);

  auto anadir = [this](views::Button* boton) {
    if (!boton || !boton->GetVisible() || !boton->GetEnabled()) {
      return;
    }
    std::u16string nombre = boton->GetViewAccessibility().GetCachedName();
    if (nombre.empty()) {
      nombre = boton->GetTooltipText();
    }
    if (nombre.empty()) {
      return;
    }
    ui::ImageModel icono;
    if (auto* con_texto = views::AsViewClass<views::LabelButton>(boton)) {
      icono = ui::ImageModel::FromImageSkia(
          con_texto->GetImage(views::Button::STATE_NORMAL));
    } else if (auto* imagen = views::AsViewClass<views::ImageButton>(boton)) {
      icono = ui::ImageModel::FromImageSkia(
          imagen->GetImage(views::Button::STATE_NORMAL));
    }
    modelo_menu_->AddItemWithIcon(static_cast<int>(objetivos_.size()), nombre,
                                  icono);
    objetivos_.push_back(boton);
  };

  for (views::View* vista : desbordados_) {
    if (auto* boton = views::AsViewClass<views::Button>(vista)) {
      anadir(boton);
      continue;
    }
    // Un grupo de botones (extensiones, acciones fijadas): cada uno.
    for (views::View* hijo : vista->children()) {
      anadir(views::AsViewClass<views::Button>(hijo));
    }
  }
  if (objetivos_.empty()) {
    return;
  }

  menu_runner_ = std::make_unique<views::MenuRunner>(
      modelo_menu_.get(), views::MenuRunner::HAS_MNEMONICS);
  menu_runner_->RunMenuAt(barra_->GetWidget(), nullptr,
                          desborde_->GetBoundsInScreen(),
                          views::MenuAnchorPosition::kTopLeft,
                          ui::mojom::MenuSourceType::kMouse);
}

void BarraSuperior::ExecuteCommand(int id, int event_flags) {
  if (id < 0 || static_cast<size_t>(id) >= objetivos_.size()) {
    return;
  }
  views::Button* boton = objetivos_[id];
  if (!boton || !barra_->Contains(boton)) {
    return;
  }
  // Como un clic en el botón.
  const gfx::Point centro = boton->GetLocalBounds().CenterPoint();
  ui::MouseEvent clic(ui::EventType::kMouseReleased, centro, centro,
                      ui::EventTimeForNow(), ui::EF_LEFT_MOUSE_BUTTON,
                      ui::EF_LEFT_MOUSE_BUTTON);
  views::Button::DefaultButtonControllerDelegate(boton).NotifyClick(clic);
}

void BarraSuperior::OnMouseEvent(ui::MouseEvent* evento) {
  if (!activa_) {
    return;
  }
  auto* destino = static_cast<views::View*>(evento->target());
  if (!destino) {
    return;
  }
  gfx::Point punto = evento->location();
  views::View::ConvertPointToTarget(destino, barra_, &punto);

  switch (evento->type()) {
    case ui::EventType::kMousePressed:
      pulsado_ = nullptr;
      if (evento->IsOnlyLeftMouseButton()) {
        views::View* unidad = UnidadDe(destino);
        if (unidad && !std::ranges::contains(desbordados_, unidad)) {
          pulsado_ = unidad;
          punto_pulsado_ = punto;
        }
      }
      return;

    case ui::EventType::kMouseDragged: {
      if (!pulsado_) {
        return;
      }
      if (!arrastrando_) {
        if (!views::View::ExceededDragThreshold(punto - punto_pulsado_)) {
          return;
        }
        arrastrando_ = true;
        desplazamiento_ = punto_pulsado_.x() - pulsado_->x();
        // El botón no debe quedarse pulsado ni hacer clic al soltar.
        if (auto* boton = views::AsViewClass<views::Button>(destino)) {
          boton->SetState(views::Button::STATE_NORMAL);
        }
      }
      x_raton_ = punto.x();
      // Nuevo orden: el arrastrado, delante del primero cuyo centro quede a
      // la derecha del ratón.
      std::vector<raw_ptr<views::View>> orden;
      bool puesto = false;
      for (views::View* vista : Unidades()) {
        if (vista == pulsado_ || std::ranges::contains(desbordados_, vista)) {
          continue;
        }
        if (!puesto && x_raton_ < vista->bounds().CenterPoint().x()) {
          orden.push_back(pulsado_);
          puesto = true;
        }
        orden.push_back(vista);
      }
      if (!puesto) {
        orden.push_back(pulsado_);
      }
      for (views::View* vista : desbordados_) {
        orden.push_back(vista);
      }
      orden_provisional_ = std::move(orden);
      barra_->InvalidateLayout();
      evento->StopPropagation();
      return;
    }

    case ui::EventType::kMouseReleased:
      if (arrastrando_) {
        TerminarArrastre(/*guardar=*/true);
        evento->StopPropagation();
      }
      pulsado_ = nullptr;
      return;

    case ui::EventType::kMouseCaptureChanged:
      if (arrastrando_) {
        TerminarArrastre(/*guardar=*/false);
      }
      return;

    default:
      return;
  }
}

void BarraSuperior::TerminarArrastre(bool guardar) {
  if (guardar && orden_provisional_) {
    std::vector<views::View*> orden;
    for (views::View* vista : *orden_provisional_) {
      orden.push_back(vista);
    }
    GuardarOrden(orden);
  }
  arrastrando_ = false;
  orden_provisional_.reset();
  pulsado_ = nullptr;
  barra_->InvalidateLayout();
}

void BarraSuperior::GuardarOrden(const std::vector<views::View*>& unidades) {
  if (!preferencias_) {
    return;
  }
  base::ListValue orden;
  std::vector<std::string> puestas;
  for (const views::View* vista : unidades) {
    puestas.push_back(Clave(vista));
    orden.Append(puestas.back());
  }
  // Los que ahora no se ven (por ejemplo, la página principal desactivada)
  // conservan su sitio guardado, al final.
  for (const base::Value& clave :
       preferencias_->GetList(kOrdenBotonesBarraSuperior)) {
    if (clave.is_string() &&
        !std::ranges::contains(puestas, clave.GetString())) {
      orden.Append(clave.GetString());
    }
  }
  preferencias_->SetList(kOrdenBotonesBarraSuperior, std::move(orden));
}

}  // namespace rumba
