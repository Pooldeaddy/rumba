// La parte de Ollama que toca el disco y el sistema. Todo lo de aquí bloquea:
// se llama desde un hilo de segundo plano.

#ifndef RUMBA_ASISTENTE_OLLAMA_DISCO_H_
#define RUMBA_ASISTENTE_OLLAMA_DISCO_H_

#include <stdint.h>

#include <optional>
#include <string>
#include <string_view>

#include "base/containers/span.h"
#include "base/files/file.h"
#include "base/files/file_path.h"
#include "base/memory/ref_counted.h"
#include "base/memory/ref_counted_memory.h"
#include "base/process/process.h"
#include "base/synchronization/atomic_flag.h"
#include "build/build_config.h"
#include "crypto/hash.h"

#if BUILDFLAG(IS_WIN)
#include "base/win/scoped_handle.h"
#elif BUILDFLAG(IS_MAC)
#include "base/files/scoped_file.h"
#endif

namespace rumba::asistente {

// Un modelo de los que propone Rumba. Todos admiten herramientas, hablan
// español y tienen licencia libre (Apache 2.0).
struct Modelo {
  // El nombre en Ollama.
  const char* id;
  const char* nombre;
  // Lo que se descarga.
  int64_t bytes;
};

// Del más pequeño al más grande.
base::span<const Modelo> Modelos();
// El que le va bien a un equipo con esa memoria (en bytes). `grafica` es la de
// la tarjeta gráfica, o 0.
const Modelo& ModeloPara(int64_t grafica, int64_t memoria);
// Cuánto texto se le deja tener presente, en «tokens».
int ContextoPara(int64_t grafica);

struct Equipo {
  int64_t grafica = 0;
  int64_t memoria = 0;
  // Espacio libre donde va Ollama.
  int64_t libre = 0;
  // El programa que ha preparado Rumba, o vacío.
  base::FilePath nuestro;
  // Si es la versión de ahora.
  bool al_dia = false;
  // El que ha instalado el usuario por su cuenta, o vacío.
  base::FilePath suyo;
  // Lo que ocupa todo lo que ha preparado Rumba.
  int64_t ocupa = 0;
  // Bytes ya descargados de una descarga a medias.
  int64_t a_medias = 0;
};

// `carpeta` es la de Ollama dentro de los datos de Rumba.
Equipo MirarEquipo(const base::FilePath& carpeta);

// Dónde va la descarga mientras no está entera.
base::FilePath RutaDescarga(const base::FilePath& carpeta);
// Dónde guarda los modelos el Ollama que prepara Rumba.
base::FilePath RutaModelos(const base::FilePath& carpeta);

// Escribe la descarga según llega y calcula su huella a la vez. Si ya había
// una parte, sigue desde ahí.
class Descarga {
 public:
  explicit Descarga(const base::FilePath& ruta);
  Descarga(const Descarga&) = delete;
  Descarga& operator=(const Descarga&) = delete;
  ~Descarga();

  // Bytes que ya había, o nada si no se puede escribir.
  std::optional<int64_t> Abrir();
  bool Escribir(const std::string& datos);
  // Tira lo que hubiera y empieza de cero.
  bool Reiniciar();
  // Si está entera y es la que tiene que ser. Si no, la borra.
  bool Comprobar(int64_t bytes, const std::string& sha256);

 private:
  const base::FilePath ruta_;
  base::File archivo_;
  int64_t escritos_ = 0;
  crypto::hash::Hasher huella_{crypto::hash::kSha256};
};

using Parada = base::RefCountedData<base::AtomicFlag>;

// Saca el programa de la descarga, borra la descarga y las versiones de antes.
bool Extraer(const base::FilePath& carpeta, scoped_refptr<Parada> parada);

// El servidor de Ollama en marcha. Al destruirse (o si Rumba se cierra, aunque
// sea de golpe) se cierra con todo lo que haya abierto.
struct Servidor {
  Servidor();
  Servidor(Servidor&&);
  Servidor& operator=(Servidor&&);
  ~Servidor();

  bool Vivo() const;

  base::Process proceso;
#if BUILDFLAG(IS_WIN)
  base::win::ScopedHandle grupo;
#elif BUILDFLAG(IS_MAC)
  // Mientras está abierta, el servidor sigue en marcha. El sistema la cierra
  // también si Rumba se cierra de golpe.
  base::ScopedFD vida;
#endif
};

// Arranca `programa` sin ventana, escuchando solo en este equipo. `modelos`
// vacía: donde los tenga el usuario.
Servidor Lanzar(const base::FilePath& programa,
                const std::string& direccion,
                const base::FilePath& modelos,
                int contexto);

// Borra todo lo que ha preparado Rumba. Reintenta: Windows tarda un momento en
// soltar los archivos de un programa recién cerrado.
bool Borrar(const base::FilePath& carpeta);

}  // namespace rumba::asistente

#endif  // RUMBA_ASISTENTE_OLLAMA_DISCO_H_
