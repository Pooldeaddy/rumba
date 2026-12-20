#include "rumba/paneles/paneles.h"

#include "base/values.h"
#include "components/prefs/pref_registry_simple.h"
#include "components/prefs/pref_service.h"
#include "components/prefs/scoped_user_pref_update.h"

namespace rumba::paneles {

void Registrar(PrefRegistrySimple* registro) {
  registro->RegisterListPref(kPref);
}

std::vector<Panel> Lista(const PrefService* prefs) {
  std::vector<Panel> lista;
  for (const base::Value& valor : prefs->GetList(kPref)) {
    const base::DictValue* datos = valor.GetIfDict();
    const std::string* url = datos ? datos->FindString("url") : nullptr;
    const std::string* nombre = datos ? datos->FindString("nombre") : nullptr;
    if (url && GURL(*url).SchemeIsHTTPOrHTTPS()) {
      lista.push_back({GURL(*url), nombre ? *nombre : std::string()});
    }
  }
  return lista;
}

bool Anadir(PrefService* prefs, const GURL& url, const std::string& nombre) {
  if (!url.SchemeIsHTTPOrHTTPS()) {
    return false;
  }
  const std::vector<Panel> lista = Lista(prefs);
  if (lista.size() >= kMaximo) {
    return false;
  }
  for (const Panel& panel : lista) {
    if (panel.url.host() == url.host()) {
      return false;
    }
  }
  ScopedListPrefUpdate cambio(prefs, kPref);
  cambio->Append(base::DictValue().Set("url", url.spec()).Set("nombre", nombre));
  return true;
}

void Quitar(PrefService* prefs, const GURL& url) {
  ScopedListPrefUpdate cambio(prefs, kPref);
  cambio->EraseIf([&](const base::Value& valor) {
    const base::DictValue* datos = valor.GetIfDict();
    const std::string* suya = datos ? datos->FindString("url") : nullptr;
    return suya && GURL(*suya) == url;
  });
}

}  // namespace rumba::paneles
