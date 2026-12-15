// Preferencias del asistente: qué motores hay configurados y cuál se usa. Sin
// ninguno configurado, el asistente no habla con nadie.

#ifndef RUMBA_ASISTENTE_AJUSTES_H_
#define RUMBA_ASISTENTE_AJUSTES_H_

#include <optional>
#include <string>
#include <vector>

class GURL;
class PrefRegistrySimple;
class PrefService;

namespace rumba::asistente {

// Si se ve el botón en la barra superior.
inline constexpr char kPrefBoton[] = "rumba.asistente.boton";

void RegistrarPreferencias(PrefRegistrySimple* registro);

struct Motor {
  // «ollama», «lmstudio», «claude», «gemini», «openai», «mistral», «otro».
  std::string id;
  // Dirección base del servicio, sin «/» al final.
  std::string url;
  std::string modelo;
  // Cifrada por el sistema operativo y en base64. Vacía si no hace falta.
  std::string clave;
};

std::vector<Motor> Motores(const PrefService* preferencias);
std::optional<Motor> MotorPorId(const PrefService* preferencias,
                                const std::string& id);
void GuardarMotor(PrefService* preferencias, const Motor& motor);
void BorrarMotor(PrefService* preferencias, const std::string& id);

// El motor en uso, o vacío.
std::string MotorElegido(const PrefService* preferencias);
void ElegirMotor(PrefService* preferencias, const std::string& id);

// Solo https, o http si es este mismo equipo.
bool DireccionSegura(const GURL& url);

}  // namespace rumba::asistente

#endif  // RUMBA_ASISTENTE_AJUSTES_H_
