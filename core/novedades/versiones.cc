#include "rumba/novedades/versiones.h"

#include <algorithm>
#include <cstddef>

#include "base/version.h"
#include "build/build_config.h"

namespace rumba::novedades {
namespace {

constexpr size_t kMaximo = 3;
// El último número es «parche de Chromium × 100 + revisión de Rumba».
constexpr uint32_t kPrimeraRevision = 100;

// Una versión puede traer cambios solo para el otro sistema.
bool TraeAlgoAqui(const Version& version) {
  return std::ranges::any_of(version.nuevo, &EsDeAqui) ||
         std::ranges::any_of(version.corregido, &EsDeAqui);
}

}  // namespace

std::string VersionActual(base::span<const Version> todas,
                          std::string_view este) {
  const base::Version version(este);
  if (!todas.empty() && version.IsValid() &&
      version.components().back() < kPrimeraRevision) {
    return todas.front().version;
  }
  return std::string(este);
}

std::vector<const Version*> Pendientes(base::span<const Version> todas,
                                       std::string_view ultima,
                                       std::string_view creado,
                                       std::string_view actual) {
  const base::Version hasta(actual);
  base::Version desde(ultima);
  const bool primera_vez = !desde.IsValid();
  if (primera_vez) {
    desde = base::Version(creado);
  }
  std::vector<const Version*> lista;
  if (!hasta.IsValid() || !desde.IsValid()) {
    return lista;
  }
  for (const Version& v : todas) {
    const base::Version version(v.version);
    if (version > desde && version <= hasta && TraeAlgoAqui(v)) {
      lista.push_back(&v);
      if (primera_vez) {
        break;
      }
    }
  }
  return lista;
}

bool EsDeAqui(const Punto& punto) {
  switch (punto.solo) {
    case Solo::kTodos:
      return true;
    case Solo::kWindows:
      return BUILDFLAG(IS_WIN);
    case Solo::kMac:
      return BUILDFLAG(IS_MAC);
  }
}

Resumen Resumir(const std::vector<const Version*>& versiones) {
  std::vector<const Punto*> nuevo;
  std::vector<const Punto*> corregido;
  for (const Version* v : versiones) {
    for (const Punto& p : v->nuevo) {
      if (EsDeAqui(p)) {
        nuevo.push_back(&p);
      }
    }
    for (const Punto& p : v->corregido) {
      if (EsDeAqui(p)) {
        corregido.push_back(&p);
      }
    }
  }
  Resumen resumen;
  resumen.puntos = nuevo.empty() ? corregido : nuevo;
  const int sobran = resumen.puntos.size() > kMaximo
                         ? static_cast<int>(resumen.puntos.size() - kMaximo)
                         : 0;
  if (sobran) {
    resumen.puntos.resize(kMaximo);
  }
  resumen.mas_nuevo = nuevo.empty() ? 0 : sobran;
  resumen.mas_corregido =
      nuevo.empty() ? sobran : static_cast<int>(corregido.size());
  return resumen;
}

std::string NombreCorto(std::string_view version) {
  return std::string(version.substr(version.rfind('.') + 1));
}

}  // namespace rumba::novedades
