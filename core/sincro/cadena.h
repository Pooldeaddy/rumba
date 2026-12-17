// La cadena de sincronización: el secreto que comparten los dispositivos de
// una persona, lo que se deriva de él y el cifrado de los mensajes. Ver
// docs/sincronizacion.md.

#ifndef RUMBA_SINCRO_CADENA_H_
#define RUMBA_SINCRO_CADENA_H_

#include <array>
#include <cstdint>
#include <optional>
#include <string>
#include <string_view>
#include <vector>

#include "base/containers/span.h"

namespace rumba::sincro {

inline constexpr size_t kTamanoSecreto = 32;

class Cadena {
 public:
  using Secreto = std::array<uint8_t, kTamanoSecreto>;

  // Una cadena nueva, con un secreto aleatorio.
  static Cadena Nueva();

  // La cadena de un código como el que da Codigo(). Admite minúsculas,
  // espacios y guiones, y confunde a propósito O con 0 e I/L con 1. Vacío si
  // el código no es válido (tiene una suma de control).
  static std::optional<Cadena> DeCodigo(std::string_view codigo);

  explicit Cadena(const Secreto& secreto);
  Cadena(const Cadena&);
  Cadena& operator=(const Cadena&);
  ~Cadena();

  // El secreto en texto, en grupos de cinco: lo que se enseña para añadir un
  // dispositivo (también va en el QR).
  std::string Codigo() const;

  // La sala del relevo: 64 caracteres hexadecimales. Identifica la cadena ante
  // el servidor sin permitir descifrar nada.
  const std::string& Sala() const { return sala_; }

  // Cifra un mensaje con AES-256-GCM: nonce aleatorio (12 bytes) + cifrado.
  std::vector<uint8_t> Cifrar(base::span<const uint8_t> mensaje) const;

  // Lo contrario. Vacío si el mensaje no es de esta cadena o está alterado.
  std::optional<std::vector<uint8_t>> Descifrar(
      base::span<const uint8_t> cifrado) const;

  const Secreto& secreto() const { return secreto_; }

 private:
  Secreto secreto_;
  std::array<uint8_t, 32> clave_;
  std::string sala_;
};

}  // namespace rumba::sincro

#endif  // RUMBA_SINCRO_CADENA_H_
