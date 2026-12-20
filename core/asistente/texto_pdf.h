// El texto de un PDF abierto en una pestaña, con el visor de PDF de Chromium.

#ifndef RUMBA_ASISTENTE_TEXTO_PDF_H_
#define RUMBA_ASISTENTE_TEXTO_PDF_H_

#include <string>

#include "base/functional/callback.h"

namespace content {
class WebContents;
}

namespace rumba::asistente {

bool EsPdf(content::WebContents* contenido);

// Página a página, hasta 150 páginas o `maximo` letras; tres páginas seguidas
// sin texto (o el final) cortan. Con `marcas`, cada página empieza con
// «[Página N]». Si no es un PDF o no se puede, texto vacío y 0 páginas.
using AlLeerPdf = base::OnceCallback<void(std::u16string texto, int paginas)>;
void LeerTextoPdf(content::WebContents* contenido,
                  size_t maximo,
                  bool marcas,
                  AlLeerPdf listo);

}  // namespace rumba::asistente

#endif  // RUMBA_ASISTENTE_TEXTO_PDF_H_
