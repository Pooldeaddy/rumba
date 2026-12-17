// Sincronización de las extensiones: un registro (tipo "extension") por cada
// extensión de la Chrome Web Store instalada a mano. En los demás
// dispositivos no se instalan solas: aparecen en Biblioteca → Sincronización
// con un enlace a la tienda. Se compila con lateral.cc.

#include "rumba/sincro/extensiones.h"

#include <string>
#include <utility>

#include "base/json/json_writer.h"
#include "base/values.h"
#include "chrome/browser/profiles/profile.h"
#include "extensions/browser/extension_registry.h"
#include "extensions/common/extension.h"
#include "extensions/common/extension_set.h"
#include "extensions/common/mojom/manifest.mojom-shared.h"

namespace rumba::sincro::extensiones {

void Hacer(Profile* perfil, lateral::Foto& foto) {
  const extensions::ExtensionRegistry* registro =
      extensions::ExtensionRegistry::Get(perfil);
  if (!registro) {
    return;
  }
  const extensions::ExtensionSet instaladas =
      registro->GenerateInstalledExtensionsSet();
  for (const auto& extension : instaladas) {
    // Solo las de la tienda que ha instalado la persona: ni las de Rumba, ni
    // las de la empresa, ni las que se cargan sin empaquetar.
    if (!extension->from_webstore() ||
        extension->location() !=
            extensions::mojom::ManifestLocation::kInternal ||
        !extension->is_extension()) {
      continue;
    }
    base::DictValue valor;
    valor.Set("n", extension->name());
    std::string texto;
    base::JSONWriter::Write(valor, &texto);
    foto[{kTipo, extension->id()}] = std::move(texto);
  }
}

bool Instalada(Profile* perfil, const std::string& id) {
  const extensions::ExtensionRegistry* registro =
      extensions::ExtensionRegistry::Get(perfil);
  return registro &&
         registro->GetExtensionById(
             id, extensions::ExtensionRegistry::EVERYTHING) != nullptr;
}

}  // namespace rumba::sincro::extensiones
