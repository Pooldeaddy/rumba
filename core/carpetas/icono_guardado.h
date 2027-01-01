// El icono de una pestaña sin cargar. Chromium no lo guarda con la sesión: lo
// vuelve a pedir al cargar cada pestaña, y un favorito no se carga hasta que se
// pulsa. Aquí se toma del que se guardó la última vez que se abrió la web.
// Ver docs/carpetas.md.

#ifndef RUMBA_CARPETAS_ICONO_GUARDADO_H_
#define RUMBA_CARPETAS_ICONO_GUARDADO_H_

namespace content {
class WebContents;
}

namespace rumba::carpetas {

// Nada si ya tiene icono. No pide nada a la red.
void PonerIconoGuardado(content::WebContents* contenido);

}  // namespace rumba::carpetas

#endif  // RUMBA_CARPETAS_ICONO_GUARDADO_H_
