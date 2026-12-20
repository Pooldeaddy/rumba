#include "rumba/escudos/estadisticas.h"

#include <string>
#include <vector>

#include "base/strings/stringprintf.h"
#include "base/time/time.h"
#include "components/prefs/pref_registry_simple.h"
#include "components/prefs/pref_service.h"
#include "components/prefs/scoped_user_pref_update.h"

namespace rumba::escudos {
namespace {

constexpr int kDiasGuardados = 60;

std::string Dia(base::Time t) {
  base::Time::Exploded e;
  t.LocalExplode(&e);
  return base::StringPrintf("%04d-%02d-%02d", e.year, e.month, e.day_of_month);
}

}  // namespace

void RegistrarEstadisticas(PrefRegistrySimple* registry) {
  registry->RegisterDictionaryPref(kPrefEstadisticas);
}

void Sumar(PrefService* prefs, Dato dato, int cuantos) {
  if (!prefs || cuantos <= 0) {
    return;
  }
  ScopedDictPrefUpdate update(prefs, kPrefEstadisticas);
  base::DictValue& dias = update.Get();
  const std::string hoy = Dia(base::Time::Now());
  base::ListValue* fila = dias.FindList(hoy);
  if (!fila || fila->size() != 3) {
    base::ListValue nueva;
    nueva.Append(0);
    nueva.Append(0);
    nueva.Append(0);
    dias.Set(hoy, std::move(nueva));
    fila = dias.FindList(hoy);
    // Fuera lo de hace más de 60 días (las claves se ordenan como fechas).
    const std::string limite =
        Dia(base::Time::Now() - base::Days(kDiasGuardados));
    std::vector<std::string> viejos;
    for (const auto [clave, valor] : dias) {
      if (clave < limite) {
        viejos.push_back(clave);
      }
    }
    for (const std::string& clave : viejos) {
      dias.Remove(clave);
    }
  }
  base::Value& celda = (*fila)[static_cast<size_t>(dato)];
  celda = base::Value(celda.GetIfInt().value_or(0) + cuantos);
}

base::ListValue Ultimos(const PrefService* prefs, int dias) {
  base::ListValue lista;
  const base::DictValue& guardados = prefs->GetDict(kPrefEstadisticas);
  const base::Time ahora = base::Time::Now();
  for (int i = dias - 1; i >= 0; --i) {
    const std::string dia = Dia(ahora - base::Days(i));
    const base::ListValue* fila = guardados.FindList(dia);
    auto valor = [&](Dato d) {
      if (!fila || fila->size() != 3) {
        return 0;
      }
      return (*fila)[static_cast<size_t>(d)].GetIfInt().value_or(0);
    };
    lista.Append(base::DictValue()
                     .Set("dia", dia)
                     .Set("bloqueos", valor(Dato::kBloqueos))
                     .Set("cookies", valor(Dato::kCookies))
                     .Set("peligrosas", valor(Dato::kPeligrosas)));
  }
  return lista;
}

}  // namespace rumba::escudos
