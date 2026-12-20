#ifndef RUMBA_CARPETAS_ORDENAR_H_
#define RUMBA_CARPETAS_ORDENAR_H_

#include <string>

#include "base/callback_list.h"
#include "base/functional/callback_forward.h"
#include "components/tab_groups/tab_group_id.h"

class TabStripModel;

// «Ordenar» del lateral: el modelo de IA de este equipo reparte las pestañas
// del día de un espacio en carpetas con nombre, y se puede deshacer durante
// 30 s. Ver docs/carpetas.md, «Ordenar con IA».
namespace rumba::carpetas {

enum class EstadoOrden {
  kNada,
  kPensando,
  kHecho,       // se puede deshacer
  kSinModelo,   // no hay modelo en este equipo
  kSinCambios,  // no ha propuesto nada que valga
};

// Si ya está hecho, lo deshace.
void OrdenarODeshacer(TabStripModel* modelo,
                      const tab_groups::TabGroupId& espacio);

EstadoOrden EstadoDe(const tab_groups::TabGroupId& espacio);

// Lo que pone el lateral junto a «Limpiar».
std::u16string TextoOrden(const tab_groups::TabGroupId& espacio);

base::CallbackListSubscription AlCambiarOrden(base::RepeatingClosure aviso);

}  // namespace rumba::carpetas

#endif  // RUMBA_CARPETAS_ORDENAR_H_
