#include "rumba/espacios/modelo_espacios.h"

#include <algorithm>

#include "base/i18n/case_conversion.h"
#include "base/strings/string_util.h"
#include "chrome/browser/ui/browser_window/public/browser_window_interface.h"
#include "chrome/browser/ui/browser_window/public/browser_window_interface_iterator.h"
#include "chrome/browser/ui/tabs/tab_group_model.h"
#include "chrome/browser/ui/tabs/tab_strip_model.h"
#include "components/tab_groups/tab_group_visual_data.h"
#include "components/tabs/public/tab_group.h"

namespace rumba::espacios {

std::vector<Espacio> Lista(const TabStripModel* modelo) {
  std::vector<Espacio> lista;
  if (!modelo || !modelo->SupportsTabGroups()) {
    return lista;
  }
  const std::optional<tab_groups::TabGroupId> foco = modelo->GetFocusedGroup();
  for (int i = 0; i < modelo->count(); ++i) {
    const std::optional<tab_groups::TabGroupId> grupo =
        modelo->GetTabGroupForTab(i);
    if (!grupo || modelo->IsEphemeralTabGroup(*grupo)) {
      continue;
    }
    const auto it = std::ranges::find(lista, *grupo, &Espacio::id);
    if (it != lista.end()) {
      ++it->pestanas;
      continue;
    }
    const tab_groups::TabGroupVisualData* datos =
        modelo->group_model()->GetTabGroup(*grupo)->visual_data();
    lista.push_back({.id = *grupo,
                     .nombre = datos->title(),
                     .color = datos->color(),
                     .activo = foco == grupo,
                     .pestanas = 1});
  }
  return lista;
}

std::optional<tab_groups::TabGroupId> Buscar(const TabStripModel* modelo,
                                             const std::u16string& nombre) {
  const std::u16string buscado = base::i18n::ToLower(
      base::TrimWhitespace(nombre, base::TRIM_ALL));
  if (buscado.empty()) {
    return std::nullopt;
  }
  for (const Espacio& espacio : Lista(modelo)) {
    if (base::i18n::ToLower(base::TrimWhitespace(
            espacio.nombre, base::TRIM_ALL)) == buscado) {
      return espacio.id;
    }
  }
  return std::nullopt;
}

std::u16string NombreDe(const TabStripModel* modelo,
                        const tab_groups::TabGroupId& id) {
  if (!modelo || !modelo->SupportsTabGroups() ||
      !modelo->group_model()->ContainsTabGroup(id)) {
    return std::u16string();
  }
  return modelo->group_model()->GetTabGroup(id)->visual_data()->title();
}

BrowserWindowInterface* UltimaVentana(Profile* perfil) {
  BrowserWindowInterface* ultima = nullptr;
  ForEachCurrentBrowserWindowInterfaceOrderedByActivation(
      [&](BrowserWindowInterface* ventana) {
        if (ventana->GetProfile() == perfil &&
            ventana->GetType() == BrowserWindowInterface::Type::TYPE_NORMAL) {
          ultima = ventana;
          return false;
        }
        return true;
      });
  return ultima;
}

}  // namespace rumba::espacios
