// Las webs que cambian lo que enseñan sin cargar otra página (YouTube, GitHub)
// se quedan el clic en sus enlaces, y el navegador no llega a ver que se va a
// otra. En una web fijada, ese clic se le quita y el enlace se abre en una
// pestaña del día. El resto lo hace proteger_fijada.cc.
// Ver docs/carpetas.md.

#ifndef RUMBA_CARPETAS_ENLACES_FIJADA_H_
#define RUMBA_CARPETAS_ENLACES_FIJADA_H_

namespace content {
class WebContents;
}

namespace rumba::carpetas {

// La pestaña se ha fijado, ha dejado de estarlo o ha cambiado de página.
void PonerEnlaces(content::WebContents* contenido);

}  // namespace rumba::carpetas

#endif  // RUMBA_CARPETAS_ENLACES_FIJADA_H_
