// Leer la web que tiene delante el usuario y actuar en ella, en un mundo de
// JavaScript aparte que la propia web no puede ver ni tocar. Solo el marco
// principal. Nunca lee ni escribe contraseñas ni datos de tarjetas.

#ifndef RUMBA_ASISTENTE_PAGINA_H_
#define RUMBA_ASISTENTE_PAGINA_H_

#include <string>

#include "base/functional/callback.h"
#include "base/values.h"
#include "content/public/browser/weak_document_ptr.h"

namespace content {
class RenderFrameHost;
class WebContents;
}  // namespace content

namespace rumba::asistente {

class Pagina {
 public:
  Pagina();
  Pagina(const Pagina&) = delete;
  Pagina& operator=(const Pagina&) = delete;
  ~Pagina();

  static bool SePuedeLeer(content::WebContents* contenido);
  // Un PDF abierto en la pestaña: se lee su texto, pero no se actúa en él.
  static bool EsPdf(content::WebContents* contenido);

  // {titulo, url, seleccion, texto, elementos: [{id, tipo, texto}]}, o un
  // diccionario vacío si no se ha podido. En un PDF, además {pdf: páginas}
  // y sin elementos.
  void Leer(content::WebContents* contenido,
            base::OnceCallback<void(base::DictValue)> listo);

  // Sobre la última página leída, si sigue siendo la que hay en `contenido`.
  // {resultado: texto} y, si el enlace pulsado abre otra pestaña, {abrir: url}.
  using AlActuar = base::OnceCallback<void(base::DictValue)>;
  void Pulsar(content::WebContents* contenido, int elemento, AlActuar listo);
  void Escribir(content::WebContents* contenido,
                int elemento,
                const std::string& texto,
                bool enviar,
                AlActuar listo);
  void Desplazar(content::WebContents* contenido, bool abajo, AlActuar listo);

 private:
  void Actuar(content::WebContents* contenido,
              const std::string& codigo,
              AlActuar listo);
  void Ejecutar(content::RenderFrameHost* marco,
                const std::string& codigo,
                AlActuar listo);

  // El documento leído la última vez.
  content::WeakDocumentPtr leido_;
};

}  // namespace rumba::asistente

#endif  // RUMBA_ASISTENTE_PAGINA_H_
