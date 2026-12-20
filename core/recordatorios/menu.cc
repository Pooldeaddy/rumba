#include "rumba/recordatorios/menu.h"

#include <utility>

#include "base/memory/raw_ptr.h"
#include "rumba/idioma/idioma.h"
#include "rumba/recordatorios/interpretar.h"
#include "ui/menus/simple_menu_model.h"

namespace rumba::recordatorios {
namespace {

Posponer& ElPosponer() {
  static Posponer posponer = nullptr;
  return posponer;
}

class Menu : public ui::SimpleMenuModel, public ui::SimpleMenuModel::Delegate {
 public:
  Menu(TabStripModel* modelo, std::vector<tabs::TabHandle> pestanas)
      : ui::SimpleMenuModel(this),
        modelo_(modelo),
        pestanas_(std::move(pestanas)),
        opciones_(Opciones(base::Time::Now())) {
    for (size_t i = 0; i < opciones_.size(); ++i) {
      AddItem(static_cast<int>(i), opciones_[i].nombre);
    }
  }

  void ExecuteCommand(int comando, int event_flags) override {
    if (comando >= 0 && static_cast<size_t>(comando) < opciones_.size() &&
        ElPosponer()) {
      ElPosponer()(modelo_, pestanas_, opciones_[comando].cuando);
    }
  }

 private:
  raw_ptr<TabStripModel> modelo_;
  const std::vector<tabs::TabHandle> pestanas_;
  const std::vector<Opcion> opciones_;
};

}  // namespace

void RegistrarPosponer(Posponer posponer) {
  ElPosponer() = posponer;
}

std::unique_ptr<ui::SimpleMenuModel> CrearMenu(
    TabStripModel* modelo,
    std::vector<tabs::TabHandle> pestanas) {
  if (!ElPosponer() || pestanas.empty()) {
    return nullptr;
  }
  return std::make_unique<Menu>(modelo, std::move(pestanas));
}

std::u16string TituloMenu() {
  return idioma::Texto(u"Recuérdamela…", u"Remind me later");
}

std::vector<Opcion> Opciones(base::Time ahora) {
  std::vector<Opcion> opciones;
  opciones.push_back(
      {idioma::Texto(u"Dentro de una hora", u"In an hour"),
       ahora + base::Hours(1)});
  base::Time::Exploded e;
  ahora.LocalExplode(&e);
  if (e.hour < 16) {
    if (auto t = Dia(ahora, 0, 17, 0)) {
      opciones.push_back({idioma::Texto(u"Esta tarde (17:00)",
                                        u"This afternoon (17:00)"),
                          *t});
    }
  } else if (e.hour < 20) {
    if (auto t = Dia(ahora, 0, 21, 0)) {
      opciones.push_back(
          {idioma::Texto(u"Esta noche (21:00)", u"Tonight (21:00)"), *t});
    }
  }
  if (auto t = Dia(ahora, 1, 9, 0)) {
    opciones.push_back(
        {idioma::Texto(u"Mañana (9:00)", u"Tomorrow (9:00)"), *t});
  }
  // El lunes que viene; si mañana es lunes, el siguiente.
  int faltan = (8 - e.day_of_week) % 7;
  if (faltan <= 1) {
    faltan += 7;
  }
  if (auto t = Dia(ahora, faltan, 9, 0)) {
    opciones.push_back({idioma::Texto(u"La semana que viene (lunes, 9:00)",
                                      u"Next week (Monday, 9:00)"),
                        *t});
  }
  return opciones;
}

}  // namespace rumba::recordatorios
