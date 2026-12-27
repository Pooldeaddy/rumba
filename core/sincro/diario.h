// El registro de la sincronización: un texto en la carpeta del perfil que dice
// qué cambia en el lateral, qué se manda, qué llega y si se ha podido poner.
// Sirve para saber por qué algo no llega a otro equipo, así que se puede pasar a
// otra persona: de las direcciones y los nombres solo va una huella corta, que
// es la misma en todos los equipos de la cadena y no se puede deshacer sin su
// secreto. Ver docs/sincronizacion.md, «El registro».

#ifndef RUMBA_SINCRO_DIARIO_H_
#define RUMBA_SINCRO_DIARIO_H_

#include <map>
#include <string>
#include <string_view>
#include <utility>
#include <vector>

#include "base/files/file_path.h"
#include "base/memory/scoped_refptr.h"
#include "base/task/sequenced_task_runner.h"
#include "rumba/sincro/almacen.h"

namespace rumba::sincro {

inline constexpr base::FilePath::CharType kArchivoDiario[] =
    FILE_PATH_LITERAL("Rumba sincro registro.txt");

class Diario {
 public:
  // `sal` es el secreto de la cadena.
  Diario(base::FilePath ruta,
         std::string sal,
         scoped_refptr<base::SequencedTaskRunner> archivo);
  Diario(const Diario&) = delete;
  Diario& operator=(const Diario&) = delete;
  ~Diario();

  void Apuntar(std::string_view linea);
  // Solo si es distinta de la última con esa clave: lo que se comprueba cada
  // pocos segundos no llena el registro.
  void Estado(const std::string& clave, const std::string& linea);

  // Un espacio o los favoritos: lo que cambia desde la última vez.
  void Cambio(std::string_view que, const Registro& registro);
  // Lo guardado, al abrir: desde aquí se cuentan los cambios.
  void Partir(const Registro& registro);
  // Lo que ha quedado en la ventana, comparado con lo que había que poner.
  void Puesto(const std::string& tipo,
              const std::string& id,
              const std::string& pedido,
              const std::string& visto);

  // Seis cifras que valen por `texto`. Vacío, «-».
  std::string Huella(std::string_view texto) const;
  // Qué cambia entre dos valores de un espacio (o de los favoritos), sin mirar
  // el orden de los espacios.
  std::vector<std::string> Diferencias(const std::string& antes,
                                       const std::string& ahora) const;

 private:
  std::string Cual(const std::string& tipo, const std::string& id) const;

  const base::FilePath ruta_;
  const std::string sal_;
  const scoped_refptr<base::SequencedTaskRunner> archivo_;
  std::map<std::pair<std::string, std::string>, std::string> ultimos_;
  std::map<std::string, std::string> estados_;
};

}  // namespace rumba::sincro

#endif  // RUMBA_SINCRO_DIARIO_H_
