// La versión de Ollama que prepara Rumba. La huella va aquí, no se pregunta a
// ningún servidor: si lo descargado no coincide, no se ejecuta.
//
// Para subirla: los tres datos salen de la página de la versión en
// https://github.com/ollama/ollama/releases (nombre, bytes y sha256).

#ifndef RUMBA_ASISTENTE_OLLAMA_VERSION_H_
#define RUMBA_ASISTENTE_OLLAMA_VERSION_H_

#include <stdint.h>

namespace rumba::asistente {

inline constexpr char kVersionOllama[] = "0.40.22";

struct Paquete {
  const char* url;
  int64_t bytes;
  const char* sha256;
};

inline constexpr Paquete kPaqueteX64 = {
    "https://github.com/ollama/ollama/releases/download/v0.40.22/"
    "ollama-windows-amd64.zip",
    1770695005,
    "8c07d3b7cdc20d8d5a5e129b44f2001e1bd55a06623c448ddcfa91673103f0a8"};

inline constexpr Paquete kPaqueteArm64 = {
    "https://github.com/ollama/ollama/releases/download/v0.40.22/"
    "ollama-windows-arm64.zip",
    463763163,
    "5365065ba4c90299453726ad209fbe018afca1f135e120ba0b2a3461e11797b7"};

// Vale para Apple Silicon y para Intel.
inline constexpr Paquete kPaqueteMac = {
    "https://github.com/ollama/ollama/releases/download/v0.40.22/"
    "ollama-darwin.tgz",
    193525367,
    "52d17a0e4611b998c30aab437361a93503e0a9d0c9dc89e8f7eec21794aaa042"};

}  // namespace rumba::asistente

#endif  // RUMBA_ASISTENTE_OLLAMA_VERSION_H_
