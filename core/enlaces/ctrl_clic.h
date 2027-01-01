// Ctrl+clic (Cmd+clic en Mac) en un enlace lo abre en una pestaña nueva también
// en las webs que se quedan el clic. Ver docs/enlaces.md.

#ifndef RUMBA_ENLACES_CTRL_CLIC_H_
#define RUMBA_ENLACES_CTRL_CLIC_H_

namespace content {
class WebContents;
}

namespace rumba::enlaces {

void AdjuntarCtrlClic(content::WebContents* contenido);

}  // namespace rumba::enlaces

#endif  // RUMBA_ENLACES_CTRL_CLIC_H_
