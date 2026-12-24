// Las descargas de la biblioteca (#descargas): la lista, sus avances y lo que
// se puede hacer con cada una. Ver docs/biblioteca.md.

#ifndef RUMBA_BIBLIOTECA_DESCARGAS_H_
#define RUMBA_BIBLIOTECA_DESCARGAS_H_

#include <string>
#include <vector>

#include "base/functional/callback.h"
#include "base/memory/raw_ptr.h"
#include "base/timer/timer.h"
#include "components/download/content/public/all_download_item_notifier.h"
#include "rumba/biblioteca/biblioteca.mojom.h"

class Profile;

namespace content {
class WebContents;
}

namespace rumba::biblioteca {

class Descargas : public download::AllDownloadItemNotifier::Observer {
 public:
  // `al_cambiar` se llama, como mucho, cuatro veces por segundo.
  Descargas(content::WebContents* pagina, base::RepeatingClosure al_cambiar);
  Descargas(const Descargas&) = delete;
  Descargas& operator=(const Descargas&) = delete;
  ~Descargas() override;

  // De la más nueva a la más antigua.
  std::vector<mojom::DescargaPtr> Lista();
  void Hacer(const std::string& id, mojom::AccionDescarga accion);
  // Quita de la lista las que ya han acabado. Los archivos no se tocan.
  void Vaciar();

  // download::AllDownloadItemNotifier::Observer:
  void OnDownloadCreated(content::DownloadManager* gestor,
                         download::DownloadItem* descarga) override;
  void OnDownloadUpdated(content::DownloadManager* gestor,
                         download::DownloadItem* descarga) override;
  void OnDownloadRemoved(content::DownloadManager* gestor,
                         download::DownloadItem* descarga) override;

 private:
  bool SeEnsena(download::DownloadItem* descarga);
  bool PuedeOlvidar();
  void Reintentar(download::DownloadItem* descarga);
  void Avisar();

  const raw_ptr<content::WebContents> pagina_;
  const raw_ptr<Profile> perfil_;
  const base::RepeatingClosure al_cambiar_;
  base::OneShotTimer espera_;
  download::AllDownloadItemNotifier avisos_;
};

}  // namespace rumba::biblioteca

#endif  // RUMBA_BIBLIOTECA_DESCARGAS_H_
