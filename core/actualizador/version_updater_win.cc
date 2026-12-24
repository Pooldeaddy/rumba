// Página «Acerca de» de Rumba en Windows: busca versiones nuevas e instala la
// que haya con el actualizador de Rumba (chrome/updater), como hace Chromium en
// Mac (version_updater_mac.mm). Se compila en lugar de version_updater_win.cc
// (Google Update) o version_updater_basic.cc (sin actualizaciones). Ver
// docs/actualizaciones.md.

#include <algorithm>
#include <memory>
#include <string>

#include "base/functional/bind.h"
#include "base/functional/callback.h"
#include "base/strings/string_number_conversions.h"
#include "base/strings/utf_string_conversions.h"
#include "chrome/browser/ui/webui/help/version_updater.h"
#include "chrome/browser/updater/updater.h"
#include "chrome/browser/upgrade_detector/get_installed_version.h"
#include "chrome/browser/upgrade_detector/upgrade_detector.h"
#include "chrome/grit/generated_resources.h"
#include "chrome/updater/constants.h"
#include "chrome/updater/update_service.h"
#include "components/version_info/version_info.h"
#include "ui/base/l10n/l10n_util.h"

namespace {

using Estado = updater::UpdateService::UpdateState;

int Progreso(int64_t descargado, int64_t total) {
  if (descargado < 0 || total <= 0) {
    return -1;
  }
  return 100 * std::clamp(static_cast<double>(descargado) / total, 0.0, 1.0);
}

void SinNovedades(VersionUpdater::StatusCallback callback,
                  InstalledAndCriticalVersion instalada) {
  const bool falta_reiniciar =
      UpgradeDetector::GetInstance()->is_upgrade_available() ||
      (instalada.installed_version.IsValid() &&
       instalada.installed_version > version_info::GetVersion());
  callback.Run(falta_reiniciar ? VersionUpdater::Status::NEARLY_UPDATED
                               : VersionUpdater::Status::UPDATED,
               0, false, false, std::string(), 0, std::u16string());
}

void Informar(VersionUpdater::StatusCallback callback, const Estado& estado) {
  VersionUpdater::Status status = VersionUpdater::Status::CHECKING;
  int progreso = 0;
  std::u16string mensaje;

  switch (estado.state) {
    case Estado::State::kCheckingForUpdates:
    case Estado::State::kUpdateAvailable:
      status = VersionUpdater::Status::CHECKING;
      break;
    case Estado::State::kDownloading:
      progreso = Progreso(estado.downloaded_bytes, estado.total_bytes);
      [[fallthrough]];
    case Estado::State::kDecompressing:
    case Estado::State::kPatching:
    case Estado::State::kInstalling:
      status = VersionUpdater::Status::UPDATING;
      break;
    case Estado::State::kUpdated:
      status = VersionUpdater::Status::NEARLY_UPDATED;
      break;
    case Estado::State::kNoUpdate:
      // El actualizador compara con la versión instalada, que puede ser más
      // nueva que la que está abierta si se actualizó en segundo plano. El
      // UpgradeDetector tarda en enterarse: se mira ahora.
      GetInstalledVersion(base::BindOnce(&SinNovedades, std::move(callback)));
      return;
    case Estado::State::kUpdateError:
      switch (estado.error_code) {
        case updater::GOOPDATE_E_APP_UPDATE_DISABLED_BY_POLICY:
          status = VersionUpdater::Status::DISABLED_BY_ADMIN;
          mensaje = l10n_util::GetStringUTF16(IDS_UPGRADE_DISABLED_BY_POLICY);
          break;
        case updater::GOOPDATE_E_APP_UPDATE_DISABLED_BY_POLICY_MANUAL:
          status = VersionUpdater::Status::DISABLED_BY_ADMIN;
          mensaje =
              l10n_util::GetStringUTF16(IDS_UPGRADE_DISABLED_BY_POLICY_MANUAL);
          break;
        default:
          status = VersionUpdater::Status::FAILED;
          mensaje = l10n_util::GetStringFUTF16(
              IDS_ABOUT_BOX_ERROR_DURING_UPDATE_CHECK,
              l10n_util::GetStringFUTF16(
                  IDS_ABOUT_BOX_GOOGLE_UPDATE_ERROR,
                  base::NumberToString16(estado.error_code),
                  base::NumberToString16(estado.extra_code1)));
          break;
      }
      break;
    case Estado::State::kNotStarted:
    case Estado::State::kUnknown:
      return;
  }

  callback.Run(status, progreso, false, false, std::string(), 0, mensaje);
}

class VersionUpdaterRumba : public VersionUpdater {
 public:
  VersionUpdaterRumba() = default;
  VersionUpdaterRumba(const VersionUpdaterRumba&) = delete;
  VersionUpdaterRumba& operator=(const VersionUpdaterRumba&) = delete;
  ~VersionUpdaterRumba() override = default;

  void CheckForUpdate(StatusCallback status_callback,
                      PromoteCallback promote_callback) override {
    updater::CheckForUpdate(base::BindRepeating(&Informar, status_callback));
  }
};

}  // namespace

std::unique_ptr<VersionUpdater> VersionUpdater::Create(
    content::WebContents* /* web_contents */) {
  return std::make_unique<VersionUpdaterRumba>();
}
