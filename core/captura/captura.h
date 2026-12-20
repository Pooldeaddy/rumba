#ifndef RUMBA_CAPTURA_CAPTURA_H_
#define RUMBA_CAPTURA_CAPTURA_H_

#include <cstdint>
#include <string>
#include <vector>

#include "base/files/file_path.h"
#include "base/functional/callback_forward.h"

namespace content {
class WebContents;
}

// Captura con notas: la web visible, a una imagen que se marca en la
// Biblioteca (#captura) y se copia, se guarda o va a las notas. Ver
// docs/captura.md.
//
// Las imágenes viven en la carpeta del perfil, «Rumba Capturas»: la última
// captura sin guardar es pendiente.png (con su título y dirección en
// pendiente.json) y las de las notas, <id de la nota>.png.
namespace rumba::captura {

// Captura `web` y la deja como pendiente. `listo(true)` si ha ido bien.
void Capturar(content::WebContents* web, base::OnceCallback<void(bool)> listo);

struct Pendiente {
  std::vector<uint8_t> png;
  std::string titulo;
  std::string url;
};
void LeerPendiente(const base::FilePath& perfil,
                   base::OnceCallback<void(Pendiente)> listo);

// La de una nota (`id` sin extensión). Guardar quita la pendiente.
void GuardarImagen(const base::FilePath& perfil,
                   const std::string& id,
                   std::vector<uint8_t> png);
void LeerImagen(const base::FilePath& perfil,
                const std::string& id,
                base::OnceCallback<void(std::vector<uint8_t>)> listo);
void BorrarImagen(const base::FilePath& perfil, const std::string& id);

}  // namespace rumba::captura

#endif  // RUMBA_CAPTURA_CAPTURA_H_
