#include "rumba/webs_frecuentes/webs_frecuentes.h"

#include <algorithm>

#include "base/functional/bind.h"
#include "base/strings/string_util.h"
#include "base/strings/utf_string_conversions.h"
#include "components/history/core/browser/history_service.h"

namespace rumba {
namespace {

constexpr int kCuantas = 300;
constexpr base::TimeDelta kCada = base::Minutes(3);
// Con una letra se acierta poco.
constexpr size_t kMinimo = 2;
constexpr std::string_view kWww = "www.";

std::string SinWww(std::string_view host) {
  if (host.starts_with(kWww)) {
    host.remove_prefix(kWww.size());
  }
  return std::string(host);
}

}  // namespace

WebsFrecuentes::WebsFrecuentes() = default;
WebsFrecuentes::~WebsFrecuentes() = default;

void WebsFrecuentes::Refrescar(history::HistoryService* historial) {
  const base::TimeTicks ahora = base::TimeTicks::Now();
  if (!historial || (!leidas_.is_null() && ahora - leidas_ < kCada)) {
    return;
  }
  leidas_ = ahora;
  historial->QueryMostVisitedURLs(
      kCuantas,
      base::BindOnce(
          [](base::WeakPtr<WebsFrecuentes> esta,
             history::MostVisitedURLList visitadas) {
            if (esta) {
              esta->Poner(visitadas);
            }
          },
          weak_factory_.GetWeakPtr()),
      &tareas_);
}

void WebsFrecuentes::Poner(const history::MostVisitedURLList& visitadas) {
  webs_.clear();
  for (const history::MostVisitedURL& visitada : visitadas) {
    if (!visitada.url.SchemeIsHTTPOrHTTPS() || visitada.url.HostIsIPAddress() ||
        visitada.url.has_port()) {
      continue;
    }
    Uso& uso = webs_[SinWww(visitada.url.host())];
    uso.total += visitada.score;
    if (!uso.direccion.is_valid() || visitada.score > uso.mejor) {
      uso.direccion = visitada.url.DeprecatedGetOriginAsURL();
      uso.mejor = visitada.score;
    }
  }
}

std::optional<WebsFrecuentes::Web> WebsFrecuentes::Mejor(
    std::u16string_view texto) const {
  if (!base::IsStringASCII(texto)) {
    return std::nullopt;
  }
  const std::string principio =
      SinWww(base::ToLowerASCII(base::UTF16ToASCII(texto)));
  if (principio.size() < kMinimo || kWww.starts_with(principio) ||
      !std::ranges::all_of(principio, [](char letra) {
        return base::IsAsciiAlphaNumeric(letra) || letra == '.' || letra == '-';
      })) {
    return std::nullopt;
  }
  const std::pair<const std::string, Uso>* mejor = nullptr;
  for (auto web = webs_.lower_bound(principio);
       web != webs_.end() && web->first.starts_with(principio); ++web) {
    if (!mejor || web->second.total > mejor->second.total) {
      mejor = &*web;
    }
  }
  if (!mejor) {
    return std::nullopt;
  }
  return Web{mejor->first, mejor->second.direccion};
}

}  // namespace rumba
