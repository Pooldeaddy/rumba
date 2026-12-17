#include "rumba/sincro/cadena.h"

#include <algorithm>

#include "base/containers/span.h"
#include "base/strings/string_number_conversions.h"
#include "crypto/aead.h"
#include "crypto/hash.h"
#include "crypto/kdf.h"
#include "crypto/random.h"

namespace rumba::sincro {
namespace {

// Base32 sin letras que se confundan (sin I, L, O, U).
constexpr std::string_view kAlfabeto = "0123456789ABCDEFGHJKMNPQRSTVWXYZ";
constexpr size_t kTamanoSuma = 2;
constexpr size_t kTamanoNonce = 12;

std::array<uint8_t, kTamanoSuma> Suma(base::span<const uint8_t> datos) {
  const auto huella = crypto::hash::Sha256(datos);
  return {huella[0], huella[1]};
}

int ValorDe(char c) {
  if (c >= 'a' && c <= 'z') {
    c = static_cast<char>(c - 'a' + 'A');
  }
  if (c == 'O') {
    c = '0';
  } else if (c == 'I' || c == 'L') {
    c = '1';
  }
  const size_t posicion = kAlfabeto.find(c);
  return posicion == std::string_view::npos ? -1 : static_cast<int>(posicion);
}

template <size_t N>
std::array<uint8_t, N> Derivar(const Cadena::Secreto& secreto,
                               std::string_view para) {
  return crypto::kdf::Hkdf<N>(crypto::hash::kSha256, secreto,
                              base::byte_span_from_cstring("rumba-sincro"),
                              base::as_byte_span(para));
}

}  // namespace

// static
Cadena Cadena::Nueva() {
  return Cadena(crypto::RandBytesAsArray<kTamanoSecreto>());
}

// static
std::optional<Cadena> Cadena::DeCodigo(std::string_view codigo) {
  std::vector<uint8_t> bytes;
  uint32_t acumulado = 0;
  int bits = 0;
  for (char c : codigo) {
    if (c == '-' || c == ' ') {
      continue;
    }
    const int valor = ValorDe(c);
    if (valor < 0) {
      return std::nullopt;
    }
    acumulado = (acumulado << 5) | static_cast<uint32_t>(valor);
    bits += 5;
    if (bits >= 8) {
      bits -= 8;
      bytes.push_back(static_cast<uint8_t>(acumulado >> bits));
      acumulado &= (1u << bits) - 1;
    }
  }
  if (bytes.size() != kTamanoSecreto + kTamanoSuma || acumulado != 0) {
    return std::nullopt;
  }
  const auto datos = base::span(bytes).first<kTamanoSecreto>();
  const auto suma = base::span(bytes).last<kTamanoSuma>();
  if (!std::ranges::equal(Suma(datos), suma)) {
    return std::nullopt;
  }
  Secreto secreto;
  std::ranges::copy(datos, secreto.begin());
  return Cadena(secreto);
}

Cadena::Cadena(const Secreto& secreto)
    : secreto_(secreto),
      clave_(Derivar<32>(secreto, "clave")),
      sala_(base::HexEncodeLower(Derivar<32>(secreto, "sala"))) {}

Cadena::Cadena(const Cadena&) = default;
Cadena& Cadena::operator=(const Cadena&) = default;
Cadena::~Cadena() = default;

std::string Cadena::Codigo() const {
  std::vector<uint8_t> bytes(secreto_.begin(), secreto_.end());
  const auto suma = Suma(secreto_);
  bytes.insert(bytes.end(), suma.begin(), suma.end());

  std::string texto;
  uint32_t acumulado = 0;
  int bits = 0;
  auto anadir = [&](int valor) {
    if (!texto.empty() && (texto.size() + 1) % 6 == 0) {
      texto.push_back('-');
    }
    texto.push_back(kAlfabeto.at(static_cast<size_t>(valor)));
  };
  for (uint8_t b : bytes) {
    acumulado = (acumulado << 8) | b;
    bits += 8;
    while (bits >= 5) {
      bits -= 5;
      anadir((acumulado >> bits) & 31);
    }
    acumulado &= (1u << bits) - 1;
  }
  if (bits > 0) {
    anadir((acumulado << (5 - bits)) & 31);
  }
  return texto;
}

std::vector<uint8_t> Cadena::Cifrar(base::span<const uint8_t> mensaje) const {
  const auto nonce = crypto::RandBytesAsArray<kTamanoNonce>();
  std::vector<uint8_t> salida(nonce.begin(), nonce.end());
  const std::vector<uint8_t> cifrado =
      crypto::aead::Seal(crypto::aead::AES_256_GCM, clave_, mensaje, nonce,
                         base::span<const uint8_t>());
  salida.insert(salida.end(), cifrado.begin(), cifrado.end());
  return salida;
}

std::optional<std::vector<uint8_t>> Cadena::Descifrar(
    base::span<const uint8_t> cifrado) const {
  if (cifrado.size() < kTamanoNonce) {
    return std::nullopt;
  }
  return crypto::aead::Open(crypto::aead::AES_256_GCM, clave_,
                            cifrado.subspan(kTamanoNonce),
                            cifrado.first(kTamanoNonce),
                            base::span<const uint8_t>());
}

}  // namespace rumba::sincro
