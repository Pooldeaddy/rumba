#include "rumba/paneles/paneles.h"

#include <optional>

#include "base/strings/utf_string_conversions.h"
#include "base/values.h"
#include "components/prefs/pref_registry_simple.h"
#include "components/prefs/pref_service.h"
#include "components/prefs/scoped_user_pref_update.h"

namespace rumba::paneles {

namespace {
AccionAbrir g_abrir = nullptr;
}  // namespace

void Registrar(PrefRegistrySimple* registro) {
  registro->RegisterListPref(kPref);
  registro->RegisterDictionaryPref(kPrefAncho);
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

int Ancho(const PrefService* prefs, const GURL& url) {
  if (const std::optional<int> suyo =
          prefs->GetDict(kPrefAncho).FindInt(url.host())) {
    return *suyo;
  }
  for (const Conocida& web : {kWhatsApp, kTelegram}) {
    if (GURL(web.url).host() == url.host()) {
      return web.ancho;
    }
  }
  return kAncho;
}

void PonerAncho(PrefService* prefs, const GURL& url, int ancho) {
  ScopedDictPrefUpdate(prefs, kPrefAncho)->Set(url.host(), ancho);
}

void AbrirConocida(BrowserWindowInterface* ventana,
                   PrefService* prefs,
                   const Conocida& web) {
  const GURL url(web.url);
  Anadir(prefs, url, base::UTF16ToUTF8(web.nombre));
  // Puede que ya estuviera, con otra dirección de la misma web.
  for (const Panel& panel : Lista(prefs)) {
    if (panel.url.host() == url.host() && g_abrir) {
      g_abrir(ventana, panel.url);
      return;
    }
  }
}

void RegistrarAbrir(AccionAbrir accion) {
  g_abrir = accion;
}

}  // namespace rumba::paneles
