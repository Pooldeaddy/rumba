#include "rumba/biblioteca/descargas.h"

#include <algorithm>
#include <utility>

#include "base/functional/bind.h"
#include "base/strings/utf_string_conversions.h"
#include "base/time/time.h"
#include "chrome/browser/download/download_crx_util.h"
#include "chrome/browser/download/download_item_model.h"
#include "chrome/browser/profiles/profile.h"
#include "components/download/public/common/download_item.h"
#include "components/download/public/common/download_url_parameters.h"
#include "components/history/core/common/pref_names.h"
#include "components/prefs/pref_service.h"
#include "content/public/browser/download_manager.h"
#include "content/public/browser/render_frame_host.h"
#include "content/public/browser/web_contents.h"
#include "net/traffic_annotation/network_traffic_annotation.h"

namespace rumba::biblioteca {
namespace {

using download::DownloadItem;

mojom::EstadoDescarga Estado(const DownloadItem* d) {
  // Mientras no se decida qué hacer con ella, da igual lo demás.
  if (d->GetState() != DownloadItem::CANCELLED &&
      (d->IsDangerous() || d->IsInsecure())) {
    return mojom::EstadoDescarga::kRetenida;
  }
  switch (d->GetState()) {
    case DownloadItem::IN_PROGRESS:
      return d->IsPaused() ? mojom::EstadoDescarga::kPausada
                           : mojom::EstadoDescarga::kEnCurso;
    case DownloadItem::COMPLETE:
      return mojom::EstadoDescarga::kCompleta;
    case DownloadItem::CANCELLED:
      return mojom::EstadoDescarga::kCancelada;
    default:
      return mojom::EstadoDescarga::kCortada;
  }
}

}  // namespace

Descargas::Descargas(content::WebContents* pagina,
                     base::RepeatingClosure al_cambiar)
    : pagina_(pagina),
      perfil_(Profile::FromBrowserContext(pagina->GetBrowserContext())),
      al_cambiar_(std::move(al_cambiar)),
      avisos_(perfil_->GetDownloadManager(), this) {
  // Se vuelve a mirar si los archivos siguen en su sitio.
  perfil_->GetDownloadManager()->CheckForHistoryFilesRemoval();
}

Descargas::~Descargas() = default;

std::vector<mojom::DescargaPtr> Descargas::Lista() {
  content::DownloadManager::DownloadVector todas;
  if (content::DownloadManager* gestor = avisos_.GetManager()) {
    gestor->GetAllDownloads(&todas);
  }
  std::erase_if(todas, [this](DownloadItem* d) { return !SeEnsena(d); });
  std::ranges::sort(todas, [](const DownloadItem* a, const DownloadItem* b) {
    return a->GetStartTime() > b->GetStartTime();
  });
  std::vector<mojom::DescargaPtr> lista;
  lista.reserve(todas.size());
  for (DownloadItem* d : todas) {
    base::TimeDelta falta;
    const mojom::EstadoDescarga estado = Estado(d);
    // De dónde es: la página, si se sabe, o el propio archivo.
    const GURL& origen =
        d->GetTabUrl().SchemeIsHTTPOrHTTPS() ? d->GetTabUrl() : d->GetURL();
    lista.push_back(mojom::Descarga::New(
        d->GetGuid(), base::UTF16ToUTF8(d->GetFileNameToReportUser()
                                            .LossyDisplayName()),
        origen.SchemeIsHTTPOrHTTPS() ? origen.spec() : std::string(),
        d->GetStartTime().InMillisecondsFSinceUnixEpoch(),
        static_cast<double>(d->GetReceivedBytes()),
        static_cast<double>(d->GetTotalBytes()),
        estado == mojom::EstadoDescarga::kEnCurso && d->TimeRemaining(&falta)
            ? falta.InSecondsF()
            : 0.0,
        estado, d->GetFileExternallyRemoved(), d->CanResume()));
  }
  return lista;
}

void Descargas::Hacer(const std::string& id, mojom::AccionDescarga accion) {
  content::DownloadManager* const gestor = avisos_.GetManager();
  DownloadItem* const d = gestor ? gestor->GetDownloadByGuid(id) : nullptr;
  if (!d) {
    return;
  }
  switch (accion) {
    case mojom::AccionDescarga::kAbrir:
      // Una retenida solo se abre tras revisarla en la página de avisos.
      if (Estado(d) == mojom::EstadoDescarga::kCompleta) {
        d->OpenDownload();
      }
      return;
    case mojom::AccionDescarga::kMostrar:
      d->ShowDownloadInShell();
      return;
    case mojom::AccionDescarga::kPausar:
      d->Pause();
      return;
    case mojom::AccionDescarga::kSeguir:
      d->Resume(/*user_resume=*/true);
      return;
    case mojom::AccionDescarga::kCancelar:
      d->Cancel(/*user_cancel=*/true);
      return;
    case mojom::AccionDescarga::kReintentar:
      if (d->CanResume()) {
        d->Resume(/*user_resume=*/true);
      } else {
        Reintentar(d);
      }
      return;
    case mojom::AccionDescarga::kQuitar:
      if (PuedeOlvidar()) {
        d->Remove();
      }
      return;
  }
}

void Descargas::Vaciar() {
  content::DownloadManager* const gestor = avisos_.GetManager();
  if (!gestor || !PuedeOlvidar()) {
    return;
  }
  content::DownloadManager::DownloadVector todas;
  gestor->GetAllDownloads(&todas);
  for (DownloadItem* d : todas) {
    const mojom::EstadoDescarga estado = Estado(d);
    if (SeEnsena(d) && (estado == mojom::EstadoDescarga::kCompleta ||
                        estado == mojom::EstadoDescarga::kCancelada ||
                        estado == mojom::EstadoDescarga::kCortada)) {
      d->Remove();
    }
  }
}

void Descargas::OnDownloadCreated(content::DownloadManager* gestor,
                                  DownloadItem* descarga) {
  Avisar();
}

void Descargas::OnDownloadUpdated(content::DownloadManager* gestor,
                                  DownloadItem* descarga) {
  Avisar();
}

void Descargas::OnDownloadRemoved(content::DownloadManager* gestor,
                                  DownloadItem* descarga) {
  Avisar();
}

bool Descargas::SeEnsena(DownloadItem* d) {
  // Las mismas que la página de descargas de Chromium.
  return !download_crx_util::IsTrustedExtensionDownload(perfil_, *d) &&
         !d->IsTemporary() && !d->IsTransient() &&
         !d->GetFileNameToReportUser().empty() &&
         !d->GetTargetFilePath().empty() && !d->GetURL().is_empty() &&
         DownloadItemModel(d).ShouldShowInUi();
}

bool Descargas::PuedeOlvidar() {
  return perfil_->GetPrefs()->GetBoolean(prefs::kAllowDeletingBrowserHistory);
}

void Descargas::Reintentar(DownloadItem* d) {
  static constexpr net::NetworkTrafficAnnotationTag kAnotacion =
      net::DefineNetworkTrafficAnnotation("rumba_biblioteca_descargas", R"(
        semantics {
          sender: "Rumba's library, downloads section"
          description: "Downloads a file again."
          trigger: "The user clicks Try again on a failed or canceled download."
          data: "None."
          destination: WEBSITE
        }
        policy {
          cookies_allowed: YES
          cookies_store: "user"
          setting: "Only happens when the user asks for it."
          policy_exception_justification: "Not implemented."
        })");
  auto parametros =
      pagina_->GetPrimaryMainFrame()->CreateDownloadUrlParameters(d->GetURL(),
                                                                  kAnotacion);
  parametros->set_content_initiated(true);
  parametros->set_initiator(d->GetRequestInitiator());
  parametros->set_download_source(download::DownloadSource::RETRY);
  if (content::DownloadManager* gestor = avisos_.GetManager()) {
    gestor->DownloadUrl(std::move(parametros));
  }
}

void Descargas::Avisar() {
  // Una descarga en curso cambia muchas veces por segundo.
  if (!espera_.IsRunning()) {
    espera_.Start(FROM_HERE, base::Milliseconds(250), al_cambiar_);
  }
}

}  // namespace rumba::biblioteca
