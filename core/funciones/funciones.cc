#include "rumba/funciones/funciones.h"

#include <string>
#include <string_view>
#include <vector>

#include "base/command_line.h"
#include "base/strings/string_split.h"
#include "base/strings/string_util.h"

namespace rumba {
namespace {

constexpr char kActivar[] = "enable-features";
constexpr char kDesactivar[] = "disable-features";

// Funciones que Rumba desactiva.
constexpr std::string_view kFuncionesDesactivadas[] = {
    // Autocompletar envía a Google las huellas de los formularios de cada
    // página para recibir pistas. Sin claves de Google tampoco sirve.
    "AutofillServerCommunication",
    // Gemini en Chrome («Glic»): viene activado en Windows y Mac. Solo
    // funciona con Google y, en Mac, deja su panel precargado en memoria.
    // ApiGlicPrivate carga además su extensión interna en cada perfil.
    "Glic",
    "ApiGlicPrivate",
};

// Funciones que Rumba activa.
constexpr std::string_view kFuncionesActivadas[] = {
    // No preguntar a accounts.google.com por las cuentas de Google si no hay
    // ninguna cookie de Google.
    "SkipListAccountsWithoutGaiaCookies",
    "AvoidAutoTriggerListAccountsOnStale",
    // Cerrar el servicio de cámara al minuto de no usarlo. Sin esto, basta
    // con que una web liste los dispositivos (muchos rastreadores lo hacen)
    // para que se quede abierto para siempre, unos 90 MB.
    "ReleaseVideoSourceProviderIfNotInUse",
};

std::vector<std::string> Lista(const base::CommandLine& linea,
                               const char* opcion) {
  return base::SplitString(linea.GetSwitchValueASCII(opcion), ",",
                           base::TRIM_WHITESPACE, base::SPLIT_WANT_NONEMPTY);
}

bool Mencionada(const std::vector<std::string>& lista, std::string_view f) {
  for (const std::string& elemento : lista) {
    // Admite también la forma "Funcion<Ensayo" de Chromium.
    if (std::string_view(elemento).substr(0, elemento.find('<')) == f) {
      return true;
    }
  }
  return false;
}

}  // namespace

void AjustarFunciones(base::CommandLine& linea) {
  std::vector<std::string> activar = Lista(linea, kActivar);
  std::vector<std::string> desactivar = Lista(linea, kDesactivar);
  const size_t activar_antes = activar.size();
  const size_t desactivar_antes = desactivar.size();

  for (std::string_view f : kFuncionesDesactivadas) {
    if (!Mencionada(activar, f) && !Mencionada(desactivar, f)) {
      desactivar.emplace_back(f);
    }
  }
  for (std::string_view f : kFuncionesActivadas) {
    if (!Mencionada(activar, f) && !Mencionada(desactivar, f)) {
      activar.emplace_back(f);
    }
  }

  // AppendSwitch añade otra copia; CommandLine se queda con la última.
  if (activar.size() != activar_antes) {
    linea.AppendSwitchASCII(kActivar, base::JoinString(activar, ","));
  }
  if (desactivar.size() != desactivar_antes) {
    linea.AppendSwitchASCII(kDesactivar, base::JoinString(desactivar, ","));
  }
}

}  // namespace rumba
