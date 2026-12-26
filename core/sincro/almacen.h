// El almacén de registros de la sincronización: cada cosa sincronizada (un
// ajuste, un espacio, una carpeta, una contraseña…) es un registro con su
// valor y su marca de tiempo lógica. Decide qué cambio gana cuando dos
// dispositivos tocan lo mismo y qué le falta a cada uno. No sabe nada de red
// ni de pestañas. Ver docs/sincronizacion.md, «Cómo casan los cambios».

#ifndef RUMBA_SINCRO_ALMACEN_H_
#define RUMBA_SINCRO_ALMACEN_H_

#include <cstdint>
#include <map>
#include <optional>
#include <set>
#include <string>
#include <utility>
#include <vector>

#include "base/time/time.h"
#include "base/values.h"

namespace rumba::sincro {

// Marca de tiempo lógica (Lamport): primero el contador, y a igualdad, el
// identificador del dispositivo. Así todos los dispositivos ordenan igual dos
// cambios, aunque sus relojes digan otra cosa.
struct Marca {
  uint64_t contador = 0;
  std::string dispositivo;

  friend auto operator<=>(const Marca&, const Marca&) = default;
};

struct Registro {
  std::string tipo;  // "espacio", "carpeta", "ajuste", "contrasena"…
  std::string id;
  Marca marca;
  // Vacío si es una lápida (borrado).
  std::optional<std::string> valor;
  // Cuándo se borró, para olvidar las lápidas viejas.
  base::Time borrado_en;

  bool borrado() const { return !valor.has_value(); }
};

// Lo último que ha visto un dispositivo de cada uno de los demás.
using Vector = std::map<std::string, uint64_t>;

class Almacen {
 public:
  explicit Almacen(std::string dispositivo);
  Almacen(const Almacen&) = delete;
  Almacen& operator=(const Almacen&) = delete;
  ~Almacen();

  const std::string& dispositivo() const { return dispositivo_; }

  // Un cambio hecho en este dispositivo. Devuelve el registro que hay que
  // mandar a los demás. Si el valor es el mismo que ya había, no hace nada.
  std::optional<Registro> Cambiar(const std::string& tipo,
                                  const std::string& id,
                                  std::string valor);
  std::optional<Registro> Borrar(const std::string& tipo,
                                 const std::string& id,
                                 base::Time ahora = base::Time::Now());

  // La marca que tendrá el próximo cambio de aquí.
  Marca Proxima() const { return {reloj_ + 1, dispositivo_}; }

  // Un registro que llega de otro dispositivo. Devuelve true si gana al que
  // había (y entonces hay que aplicarlo en el navegador).
  bool Mezclar(const Registro& registro);

  const Registro* Buscar(const std::string& tipo, const std::string& id) const;
  std::vector<const Registro*> DeTipo(const std::string& tipo) const;

  // Lo último que este dispositivo ha visto de cada uno.
  const Vector& vector() const { return visto_; }

  // Los registros que no ha visto quien tiene ese vector.
  std::vector<Registro> QueLeFalta(const Vector& suyo) const;

  // Para comprobar que dos dispositivos tienen lo mismo aunque se haya perdido
  // algún mensaje: una huella por registro (con su marca), y una de todas.
  std::vector<std::string> Huellas() const;
  std::string Resumen() const;
  // Los registros cuya huella no está en `suyas`.
  std::vector<Registro> QueNoEsta(const std::set<std::string>& suyas) const;

  // Olvida las lápidas de antes de `limite`.
  void OlvidarLapidas(base::Time limite);

  // Para guardarlo en el perfil y leerlo al arrancar.
  base::DictValue AValor() const;
  static std::optional<Registro> RegistroDeValor(const base::DictValue& valor);
  static base::DictValue ValorDeRegistro(const Registro& registro);
  void CargarDeValor(const base::DictValue& valor);

  size_t size() const { return registros_.size(); }

 private:
  using Clave = std::pair<std::string, std::string>;

  Marca Siguiente();
  void Ver(const Marca& marca);

  const std::string dispositivo_;
  uint64_t reloj_ = 0;
  std::map<Clave, Registro> registros_;
  Vector visto_;
};

}  // namespace rumba::sincro

#endif  // RUMBA_SINCRO_ALMACEN_H_
