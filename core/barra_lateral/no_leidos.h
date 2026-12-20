// Avisos de no leídos en los favoritos (pestañas fijadas): Gmail, WhatsApp,
// Outlook, Slack, Telegram… ponen la cuenta en el título de la página
// («(3) WhatsApp», «Recibidos (12) - …»). Ver docs/barra-lateral.md.

#ifndef RUMBA_BARRA_LATERAL_NO_LEIDOS_H_
#define RUMBA_BARRA_LATERAL_NO_LEIDOS_H_

#include <string>
#include <string_view>

namespace gfx {
class Canvas;
class Rect;
}  // namespace gfx

namespace rumba {

// «3», «99+», «•» (hay algo, sin número) o vacío.
std::u16string NoLeidos(std::u16string_view titulo);

// Pinta el aviso en la esquina de arriba a la derecha de `icono`.
void PintarNoLeidos(gfx::Canvas* lienzo,
                    const gfx::Rect& icono,
                    const std::u16string& aviso);

}  // namespace rumba

#endif  // RUMBA_BARRA_LATERAL_NO_LEIDOS_H_
