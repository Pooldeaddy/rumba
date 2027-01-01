#include "rumba/carpetas/quedarse.h"

#include <string_view>

namespace rumba::carpetas {
namespace {

bool MismaPagina(const GURL& una, const GURL& otra) {
  return una.GetWithoutRef() == otra.GetWithoutRef();
}

std::string_view SinWww(const GURL& url) {
  const std::string_view web = url.host();
  return web.starts_with("www.") ? web.substr(4) : web;
}

bool MismaWeb(const GURL& una, const GURL& otra) {
  return SinWww(una) == SinWww(otra);
}

}  // namespace

bool SeQueda(const Viaje& viaje) {
  const GURL& destino = viaje.destino;
  // Correo, teléfono y demás no cambian la página: abren otra aplicación.
  if (!destino.SchemeIsHTTPOrHTTPS() && !destino.SchemeIsFile() &&
      !destino.SchemeIs("chrome") && !destino.SchemeIs("chrome-extension")) {
    return true;
  }
  if (!viaje.casa.is_valid() || !viaje.ahora.is_valid() || viaje.recarga ||
      MismaPagina(destino, viaje.casa) || MismaPagina(destino, viaje.ahora)) {
    return true;
  }
  if (viaje.historial) {
    // Desde su página no se va; si está en otra, puede volver.
    return !MismaPagina(viaje.ahora, viaje.casa);
  }
  if (viaje.envio || viaje.sola) {
    return true;
  }
  // La han mandado a otra web a entrar en la cuenta, y vuelve a la suya.
  return MismaWeb(destino, viaje.casa) && !MismaWeb(viaje.ahora, viaje.casa);
}

bool EsSuPagina(const GURL& url, const GURL& casa) {
  if (!url.SchemeIsHTTPOrHTTPS() || !casa.SchemeIsHTTPOrHTTPS()) {
    return url.is_valid() && MismaPagina(url, casa);
  }
  const auto sin_barra = [](std::string_view ruta) {
    return ruta.ends_with("/") ? ruta.substr(0, ruta.size() - 1) : ruta;
  };
  // El puerto de serie de cada uno es distinto: se compara el que lleven.
  return MismaWeb(url, casa) && url.port() == casa.port() &&
         sin_barra(url.path()) == sin_barra(casa.path()) &&
         url.query() == casa.query();
}

}  // namespace rumba::carpetas
