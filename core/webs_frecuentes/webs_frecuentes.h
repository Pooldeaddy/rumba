// La web que más se usa de las que empiezan por lo que se escribe: con «you»,
// youtube.com. La barra de direcciones la propone la primera, con su dirección
// base (components/omnibox/browser/builtin_provider.cc).

#ifndef RUMBA_WEBS_FRECUENTES_WEBS_FRECUENTES_H_
#define RUMBA_WEBS_FRECUENTES_WEBS_FRECUENTES_H_

#include <map>
#include <optional>
#include <string>
#include <string_view>

#include "base/memory/weak_ptr.h"
#include "base/task/cancelable_task_tracker.h"
#include "base/time/time.h"
#include "components/history/core/browser/history_types.h"
#include "url/gurl.h"

namespace history {
class HistoryService;
}

namespace rumba {

class WebsFrecuentes {
 public:
  struct Web {
    std::string host;  // Sin «www.»: lo que se enseña.
    GURL direccion;    // La portada.
  };

  WebsFrecuentes();
  WebsFrecuentes(const WebsFrecuentes&) = delete;
  WebsFrecuentes& operator=(const WebsFrecuentes&) = delete;
  ~WebsFrecuentes();

  // Vuelve a leer el historial si hace un rato de la última vez. Tarda: lo de
  // ahora se contesta con lo que ya hubiera.
  void Refrescar(history::HistoryService* historial);

  // `texto`, tal como se escribe. Nada si no es el principio de ninguna.
  std::optional<Web> Mejor(std::u16string_view texto) const;

  void Poner(const history::MostVisitedURLList& visitadas);

 private:
  struct Uso {
    GURL direccion;
    double mejor = 0;  // De la dirección más usada, que decide el esquema.
    double total = 0;
  };

  std::map<std::string, Uso, std::less<>> webs_;
  base::TimeTicks leidas_;
  base::CancelableTaskTracker tareas_;
  base::WeakPtrFactory<WebsFrecuentes> weak_factory_{this};
};

}  // namespace rumba

#endif  // RUMBA_WEBS_FRECUENTES_WEBS_FRECUENTES_H_
