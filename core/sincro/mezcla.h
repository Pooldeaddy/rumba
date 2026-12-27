// Mezcla dos versiones de un espacio (o de los pines) elemento a elemento, para
// que un equipo no pise lo que ha hecho otro: cada carpeta y cada web lleva la
// marca de su último cambio, y lo que se quita deja la suya. Sin navegador, para
// poder probarlo. Ver docs/sincronizacion.md, «El lateral».
//
// Un espacio es {"n","c","o","f":[webs y carpetas]} y los pines, solo la lista.
// A eso se le añaden las marcas («m» en cada cosa; «meta» o, en los pines, un
// último elemento {"meta"}), y a las webs con la misma dirección, su clave
// («k»). Las versiones que no las conocen las pasan por alto.

#ifndef RUMBA_SINCRO_MEZCLA_H_
#define RUMBA_SINCRO_MEZCLA_H_

#include <optional>
#include <string>

#include "base/time/time.h"
#include "rumba/sincro/almacen.h"

namespace rumba::sincro::mezcla {

// El valor sin las marcas: lo que se ve.
std::string Limpiar(const std::string& valor);

struct Cambios {
  // Lo que se veía antes y lo que se ve ahora, sin marcas. Sin `antes`, no se
  // sabe qué ha cambiado: lo de ahora solo se suma.
  std::optional<std::string> antes;
  std::string ahora;
  // Lo que estaba antes y ya no está se ha quitado. Si no, no se sabe por qué
  // falta, y se conserva.
  bool quitar = false;
  // Lo que se ve y en lo guardado consta como quitado, se conserva (al unirse
  // a una cadena).
  bool revivir = false;
};

// Lo guardado, con los cambios hechos aquí. `marca` es la que tendrá el
// registro. Si no cambia nada, devuelve lo guardado tal cual.
std::string Anotar(const Registro* guardado,
                   const Cambios& cambios,
                   const Marca& marca,
                   base::Time ahora);

// Las dos versiones en una. Da lo mismo en qué orden se pasen.
std::string Juntar(const Registro& una, const Registro& otra);

// Un registro del lateral que llega de otro dispositivo.
struct Resultado {
  // Lo guardado ha cambiado: hay que llevarlo a las ventanas.
  bool cambio = false;
  // Lo de aquí y lo de allí se han juntado: hay que mandarlo.
  std::optional<Registro> mandar;
};
Resultado Recibir(Almacen& almacen, const Registro& llegado);

}  // namespace rumba::sincro::mezcla

#endif  // RUMBA_SINCRO_MEZCLA_H_
