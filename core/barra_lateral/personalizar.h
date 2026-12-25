#ifndef RUMBA_BARRA_LATERAL_PERSONALIZAR_H_
#define RUMBA_BARRA_LATERAL_PERSONALIZAR_H_

#include <string>
#include <vector>

#include "base/functional/callback.h"
#include "ui/base/models/image_model.h"

namespace views {
class View;
}

// «Personalizar la barra»: un panel junto a la barra superior con un
// interruptor por botón. Lo que se cambia se ve al momento. Qué botones hay y
// cómo se ponen lo dice la barra (ToolbarView::RumbaPersonalizar). Ver
// docs/barra-lateral.md.
namespace rumba {

struct BotonPersonalizable {
  std::u16string nombre;
  ui::ImageModel icono;
  bool puesto = false;
  base::RepeatingCallback<void(bool)> poner;
};

struct ColumnaPersonalizable {
  std::u16string titulo;
  std::vector<BotonPersonalizable> botones;
};

// Debajo de `barra`, donde esté el ratón si está sobre ella. `aspecto` abre el
// resto de opciones, en Configuración.
void AbrirPersonalizar(views::View* barra,
                       std::vector<ColumnaPersonalizable> columnas,
                       base::OnceClosure aspecto);

}  // namespace rumba

#endif  // RUMBA_BARRA_LATERAL_PERSONALIZAR_H_
