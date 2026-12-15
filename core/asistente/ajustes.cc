#include "rumba/asistente/ajustes.h"

#include <utility>

#include "base/values.h"
#include "components/prefs/pref_registry_simple.h"
#include "components/prefs/pref_service.h"
#include "components/prefs/scoped_user_pref_update.h"
#include "net/base/url_util.h"
#include "url/gurl.h"

namespace rumba::asistente {
namespace {

// Identificador → {url, modelo, clave}.
constexpr char kPrefMotores[] = "rumba.asistente.motores";
constexpr char kPrefElegido[] = "rumba.asistente.motor";

std::string Texto(const base::DictValue& datos, const char* clave) {
  const std::string* texto = datos.FindString(clave);
  return texto ? *texto : std::string();
}

}  // namespace

void RegistrarPreferencias(PrefRegistrySimple* registro) {
  registro->RegisterBooleanPref(kPrefBoton, true);
  registro->RegisterDictionaryPref(kPrefMotores);
  registro->RegisterStringPref(kPrefElegido, std::string());
}

std::vector<Motor> Motores(const PrefService* preferencias) {
  std::vector<Motor> todos;
  for (const auto [id, valor] : preferencias->GetDict(kPrefMotores)) {
    if (const base::DictValue* datos = valor.GetIfDict()) {
      todos.push_back({id, Texto(*datos, "url"), Texto(*datos, "modelo"),
                       Texto(*datos, "clave")});
    }
  }
  return todos;
}

std::optional<Motor> MotorPorId(const PrefService* preferencias,
                                const std::string& id) {
  for (Motor& motor : Motores(preferencias)) {
    if (motor.id == id) {
      return std::move(motor);
    }
  }
  return std::nullopt;
}

void GuardarMotor(PrefService* preferencias, const Motor& motor) {
  ScopedDictPrefUpdate cambio(preferencias, kPrefMotores);
  base::DictValue datos;
  datos.Set("url", motor.url);
  datos.Set("modelo", motor.modelo);
  datos.Set("clave", motor.clave);
  cambio->Set(motor.id, std::move(datos));
}

void BorrarMotor(PrefService* preferencias, const std::string& id) {
  ScopedDictPrefUpdate cambio(preferencias, kPrefMotores);
  cambio->Remove(id);
  if (MotorElegido(preferencias) == id) {
    preferencias->ClearPref(kPrefElegido);
  }
}

std::string MotorElegido(const PrefService* preferencias) {
  return preferencias->GetString(kPrefElegido);
}

void ElegirMotor(PrefService* preferencias, const std::string& id) {
  preferencias->SetString(kPrefElegido, id);
}

bool DireccionSegura(const GURL& url) {
  return url.is_valid() && url.has_host() && !url.has_username() &&
         !url.has_password() &&
         (url.SchemeIs("https") ||
          (url.SchemeIs("http") && net::IsLocalhost(url)));
}

}  // namespace rumba::asistente
