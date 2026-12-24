// Para cambiar el nombre de una pestaña: la casilla que se pone en su fila del
// lateral y, donde no cabe (los favoritos o el lateral en iconos sin
// desplegar), un cuadro al lado. Ver docs/carpetas.md.

#ifndef RUMBA_CARPETAS_CASILLA_NOMBRE_H_
#define RUMBA_CARPETAS_CASILLA_NOMBRE_H_

#include <optional>
#include <string>

#include "base/functional/callback.h"
#include "components/tabs/public/tab_interface.h"
#include "ui/base/metadata/metadata_header_macros.h"
#include "ui/views/controls/textfield/textfield.h"
#include "ui/views/controls/textfield/textfield_controller.h"

namespace rumba {

// Intro, o pulsar fuera: vale lo escrito. Esc: se queda como estaba.
class CasillaNombre : public views::Textfield,
                      public views::TextfieldController {
  METADATA_HEADER(CasillaNombre, views::Textfield)

 public:
  // Sin valor si se ha dejado con Esc. Se avisa una vez, cuando la casilla ya
  // se puede borrar.
  using AlTerminar = base::OnceCallback<void(std::optional<std::u16string>)>;

  // Empieza con el nombre de la pestaña y, vacía, enseña el de la web.
  CasillaNombre(tabs::TabHandle pestana, AlTerminar al_terminar);
  CasillaNombre(const CasillaNombre&) = delete;
  CasillaNombre& operator=(const CasillaNombre&) = delete;
  ~CasillaNombre() override;

  // views::Textfield:
  void OnBlur() override;

  // views::TextfieldController:
  bool HandleKeyEvent(views::Textfield* casilla,
                      const ui::KeyEvent& evento) override;

 private:
  void Terminar(bool guardar);

  AlTerminar al_terminar_;
};

// El cuadro, junto a `ancla`.
void PreguntarNombre(views::View* ancla, tabs::TabHandle pestana);

}  // namespace rumba

#endif  // RUMBA_CARPETAS_CASILLA_NOMBRE_H_
