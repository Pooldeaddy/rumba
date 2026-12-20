#ifndef RUMBA_ASISTENTE_PREGUNTAR_H_
#define RUMBA_ASISTENTE_PREGUNTAR_H_

#include <optional>
#include <string>

#include "base/functional/callback.h"

class Profile;

// Una pregunta suelta al modelo de este equipo (Ollama, LM Studio...), para
// las funciones de IA del navegador: ordenar pestañas, renombrar descargas,
// resumir un enlace, buscar en el historial. Nunca va a un servicio de la nube:
// lo que se manda (títulos, direcciones, textos de páginas) no sale del equipo.
// Ver docs/asistente.md, «IA en el navegador».
namespace rumba::asistente {

enum class Fallo {
  kNinguno,
  kSinModeloLocal,  // no hay un motor local configurado
  kSinRespuesta,    // no contesta o contesta algo que no vale
};

struct Respuesta {
  Fallo fallo = Fallo::kNinguno;
  std::string texto;
};

// Hay un motor local con modelo elegido.
bool HayModeloLocal(Profile* perfil);

// `json`: pide que conteste solo con un objeto JSON. Contesta una vez, en el
// hilo de la interfaz.
void Preguntar(Profile* perfil,
               const std::string& instrucciones,
               const std::string& pregunta,
               bool json,
               base::OnceCallback<void(Respuesta)> al_contestar);

}  // namespace rumba::asistente

#endif  // RUMBA_ASISTENTE_PREGUNTAR_H_
