// Abrir el panel del asistente sin depender de las vistas del panel lateral:
// el coordinador de cada ventana (asistente_panel.cc) se apunta aquí.

#ifndef RUMBA_ASISTENTE_ABRIR_H_
#define RUMBA_ASISTENTE_ABRIR_H_

#include <string>

#include "base/functional/callback.h"

class BrowserWindowInterface;

namespace rumba::asistente {

// Lo que se puede pedir al abrirlo.
inline constexpr char kOrdenResumir[] = "resumir";

using Abridor =
    base::RepeatingCallback<void(const std::string& orden, bool alternar)>;

void RegistrarVentana(BrowserWindowInterface* ventana, Abridor abridor);
void OlvidarVentana(BrowserWindowInterface* ventana);

// Abre el panel y, si se pide, lanza una orden.
void Abrir(BrowserWindowInterface* ventana, const std::string& orden = "");
// Lo abre o lo cierra.
void Alternar(BrowserWindowInterface* ventana);

}  // namespace rumba::asistente

#endif  // RUMBA_ASISTENTE_ABRIR_H_
