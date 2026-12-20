// Una lista propia de Rumba guardada en el perfil, en su propio archivo JSON:
// las pestañas archivadas, las notas...
//
// Va aparte de las preferencias de Chromium para no hacer crecer ese archivo,
// que se reescribe entero con cada cambio. Solo se usa en el hilo principal;
// leer y escribir va en segundo plano. En incógnito no hay almacén.

#ifndef RUMBA_DATOS_ALMACEN_H_
#define RUMBA_DATOS_ALMACEN_H_

#include <optional>
#include <string>
#include <vector>

#include "base/callback_list.h"
#include "base/files/important_file_writer.h"
#include "base/functional/callback.h"
#include "base/memory/weak_ptr.h"
#include "base/values.h"

namespace content {
class BrowserContext;
}

namespace rumba {

class Almacen : public base::ImportantFileWriter::DataSerializer {
 public:
  // El almacén `nombre` de ese perfil (crea el archivo «Rumba <nombre>.json»
  // al guardar por primera vez). Nulo en incógnito.
  static Almacen* Para(content::BrowserContext* contexto,
                       const std::string& nombre);

  explicit Almacen(const base::FilePath& ruta);
  Almacen(const Almacen&) = delete;
  Almacen& operator=(const Almacen&) = delete;
  ~Almacen() override;

  // Llama a `listo` cuando la lista ya está leída (enseguida, si lo está).
  void AlCargar(base::OnceClosure listo);

  bool cargado() const { return cargado_; }

  // Solo después de AlCargar(). Cada elemento es un diccionario.
  const base::ListValue& lista() const { return lista_; }

  // Cambia la lista y la guarda. Si aún no está leída, espera.
  void Cambiar(base::OnceCallback<void(base::ListValue&)> cambio);

  base::CallbackListSubscription AlCambiar(base::RepeatingClosure aviso);

  // base::ImportantFileWriter::DataSerializer:
  std::optional<std::string> SerializeData() override;

 private:
  void Leido(std::optional<std::string> texto);

  bool cargado_ = false;
  base::ListValue lista_;
  std::vector<base::OnceClosure> esperando_;
  base::RepeatingClosureList avisos_;
  base::ImportantFileWriter escritor_;
  base::WeakPtrFactory<Almacen> weak_factory_{this};
};

}  // namespace rumba

#endif  // RUMBA_DATOS_ALMACEN_H_
