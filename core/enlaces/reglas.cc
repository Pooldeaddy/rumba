#include "rumba/enlaces/reglas.h"

#include <utility>

#include "base/strings/string_util.h"
#include "base/strings/utf_string_conversions.h"
#include "base/values.h"
#include "components/prefs/pref_registry_simple.h"
#include "components/prefs/pref_service.h"
#include "url/gurl.h"

namespace rumba::enlaces {
namespace {

constexpr char kPrefReglas[] = "rumba.enlaces.reglas";

}  // namespace

void RegistrarPreferencias(PrefRegistrySimple* registro) {
  registro->RegisterBooleanPref(kPrefVentanaPequena, true);
  registro->RegisterListPref(kPrefReglas);
}

std::vector<Regla> Reglas(const PrefService* preferencias) {
  std::vector<Regla> reglas;
  for (const base::Value& valor : preferencias->GetList(kPrefReglas)) {
    const base::DictValue* datos = valor.GetIfDict();
    const std::string* patron = datos ? datos->FindString("patron") : nullptr;
    const std::string* espacio = datos ? datos->FindString("espacio") : nullptr;
    if (patron && espacio && !patron->empty()) {
      reglas.push_back({*patron, base::UTF8ToUTF16(*espacio)});
    }
  }
  return reglas;
}

void GuardarReglas(PrefService* preferencias,
                   const std::vector<Regla>& reglas) {
  base::ListValue lista;
  for (const Regla& regla : reglas) {
    std::string patron = Limpiar(regla.patron);
    if (patron.empty() || regla.espacio.empty()) {
      continue;
    }
    lista.Append(base::DictValue()
                     .Set("patron", std::move(patron))
                     .Set("espacio", base::UTF16ToUTF8(regla.espacio)));
  }
  preferencias->SetList(kPrefReglas, std::move(lista));
}

std::string Limpiar(std::string_view patron) {
  std::string texto(base::TrimWhitespaceASCII(patron, base::TRIM_ALL));
  if (texto.empty() ||
      texto.find_first_of(base::kWhitespaceASCII) != std::string::npos) {
    return std::string();
  }
  if (texto.find("://") == std::string::npos) {
    texto = "https://" + texto;
  }
  const GURL url(texto);
  if (!url.is_valid() || !url.SchemeIsHTTPOrHTTPS() || !url.has_host()) {
    return std::string();
  }
  std::string limpio(url.host());
  if (base::StartsWith(limpio, "www.")) {
    limpio = limpio.substr(4);
  }
  if (url.path().size() > 1) {
    limpio += url.path();
  }
  return limpio;
}

bool Coincide(std::string_view patron, const GURL& url) {
  if (!url.SchemeIsHTTPOrHTTPS()) {
    return false;
  }
  const size_t barra = patron.find('/');
  const std::string_view dominio = patron.substr(0, barra);
  if (dominio.empty() || !url.DomainIs(dominio)) {
    return false;
  }
  if (barra == std::string_view::npos) {
    return true;
  }
  // «/maps» vale para «/maps» y «/maps/…», no para «/mapsta».
  std::string_view ruta = patron.substr(barra);
  if (ruta.ends_with('/')) {
    ruta.remove_suffix(1);
  }
  const std::string_view suya = url.path();
  return suya.starts_with(ruta) &&
         (suya.size() == ruta.size() || suya[ruta.size()] == '/');
}

}  // namespace rumba::enlaces
