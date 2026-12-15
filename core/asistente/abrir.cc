#include "rumba/asistente/abrir.h"

#include <map>
#include <utility>

#include "base/no_destructor.h"

namespace rumba::asistente {
namespace {

std::map<BrowserWindowInterface*, Abridor>& Ventanas() {
  static base::NoDestructor<std::map<BrowserWindowInterface*, Abridor>>
      ventanas;
  return *ventanas;
}

void Pedir(BrowserWindowInterface* ventana,
           const std::string& orden,
           bool alternar) {
  const auto it = Ventanas().find(ventana);
  if (it != Ventanas().end()) {
    // Una copia: abrir el panel podría cambiar la lista.
    const Abridor abridor = it->second;
    abridor.Run(orden, alternar);
  }
}

}  // namespace

void RegistrarVentana(BrowserWindowInterface* ventana, Abridor abridor) {
  Ventanas()[ventana] = std::move(abridor);
}

void OlvidarVentana(BrowserWindowInterface* ventana) {
  Ventanas().erase(ventana);
}

void Abrir(BrowserWindowInterface* ventana, const std::string& orden) {
  Pedir(ventana, orden, /*alternar=*/false);
}

void Alternar(BrowserWindowInterface* ventana) {
  Pedir(ventana, std::string(), /*alternar=*/true);
}

}  // namespace rumba::asistente
