#include "rumba/carpetas/menu_carpetas.h"

#include <algorithm>
#include <utility>

#include "chrome/browser/ui/tabs/tab_group_model.h"
#include "chrome/browser/ui/tabs/tab_strip_model.h"

namespace rumba {
namespace {
// El menú busca qué submenú atiende cada número: no pueden repetirse con los
// de TabStripModel ni con los de los demás submenús (existing_base_sub_menu_
// model.h, contextual_tasks_tab_sub_menu_model.h).
constexpr int kNueva = 2501;
constexpr int kSacar = 2502;
constexpr int kPrimera = 2510;
}  // namespace

// static
std::unique_ptr<MenuCarpetas> MenuCarpetas::Crear(
    TabStripModel* modelo,
    const std::vector<tabs::TabHandle>& pestanas) {
  if (!modelo->GetFocusedGroup() || pestanas.empty()) {
    return nullptr;
  }
  for (const tabs::TabHandle& pestana : pestanas) {
    const int indice = modelo->GetIndexOfTab(pestana);
    if (indice == TabStripModel::kNoTab || modelo->IsTabPinned(indice) ||
        modelo->GetTabGroupForTab(indice) != modelo->GetFocusedGroup()) {
      return nullptr;
    }
  }
  return std::make_unique<MenuCarpetas>(modelo, pestanas);
}

MenuCarpetas::MenuCarpetas(TabStripModel* modelo,
                           std::vector<tabs::TabHandle> pestanas)
    : ui::SimpleMenuModel(this),
      modelo_(modelo),
      pestanas_(std::move(pestanas)),
      carpetas_(carpetas::Lista(*modelo->GetFocusedGroup())) {
  auto id_de = [&](const tabs::TabHandle& pestana) {
    return carpetas::IdEn(modelo_, modelo_->GetIndexOfTab(pestana));
  };
  comun_ = id_de(pestanas_.front());
  const bool alguna = std::ranges::any_of(
      pestanas_, [&](const auto& p) { return !id_de(p).empty(); });
  if (!std::ranges::all_of(pestanas_,
                           [&](const auto& p) { return id_de(p) == comun_; })) {
    comun_.clear();
  }

  const bool es = carpetas::EnEspanol();
  AddItem(kNueva, es ? u"Nueva carpeta" : u"New folder");
  if (!carpetas_.empty()) {
    AddSeparator(ui::NORMAL_SEPARATOR);
    for (size_t i = 0; i < carpetas_.size(); ++i) {
      AddCheckItem(kPrimera + static_cast<int>(i),
                   // Las de dentro, más a la derecha.
                   std::u16string(carpetas_[i].nivel * 4, u' ') +
                       carpetas::Buscar(carpetas_[i].id).nombre);
    }
  }
  if (alguna) {
    AddSeparator(ui::NORMAL_SEPARATOR);
    AddItem(kSacar, es ? u"Sacar de la carpeta" : u"Remove from folder");
  }
}

MenuCarpetas::~MenuCarpetas() = default;

// static
std::u16string MenuCarpetas::Titulo() {
  return carpetas::EnEspanol() ? u"Mover a una carpeta" : u"Move to folder";
}

bool MenuCarpetas::IsCommandIdChecked(int comando) const {
  return comando >= kPrimera && !comun_.empty() &&
         carpetas_[comando - kPrimera].id == comun_;
}

void MenuCarpetas::ExecuteCommand(int comando, int event_flags) {
  if (comando == kNueva) {
    const std::string id = carpetas::Crear(modelo_, pestanas_);
    // Al crearla, se escribe el nombre en el propio lateral.
    carpetas::PedirNombre(id);
    carpetas::Avisar();
  } else if (comando == kSacar) {
    carpetas::Sacar(modelo_, pestanas_);
  } else {
    carpetas::Meter(modelo_, pestanas_, carpetas_[comando - kPrimera].id);
  }
}

}  // namespace rumba
