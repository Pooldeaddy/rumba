#include "rumba/bienvenida/logos.h"

#include <string>

#include "base/containers/span.h"
#include "base/strings/strcat.h"
#include "base/strings/string_util.h"
#include "base/strings/utf_string_conversions.h"
#include "components/search_engines/template_url.h"
#include "rumba/grit/rumba_bienvenida_resources_map.h"
#include "ui/base/resource/resource_bundle.h"
#include "ui/base/webui/web_ui_util.h"

namespace rumba {

// Logotipo de cada buscador de Chromium (prepopulate_id), con los nombres de
// third_party/search_engines_data/resources/definitions/prepopulated_engines.json.
std::string LogoDe(const TemplateURL& buscador) {
  if (base::EndsWith(base::UTF16ToUTF8(buscador.keyword()), "yahoo.co.jp")) {
    return "yahoo_jp";
  }
  switch (buscador.prepopulate_id()) {
    case 1: return "google";
    case 2: return "yahoo";
    case 3: return "bing";
    case 15: return "yandex";
    case 25: return "seznam";
    case 83: return "mailru";
    case 91: return "coccoc";
    case 92: return "duckduckgo";
    case 94: return "qwant";
    case 97: return "info";
    case 99: return "oceanhero";
    case 100: return "privacywall";
    case 101: return "ecosia";
    case 103: return "mojeek";
    case 104: return "panda";
    case 106: return "yep";
    case 107: return "nona";
    case 108: return "quendu";
    case 109: return "brave";
    case 110: return "karma";
    case 111: return "lilo";
    case 112: return "you";
    case 113: return "startpage";
    case 114: return "freespoke";
    case 115: return "kagi";
    case 116: return "yahoo_jp";
    case 117: return "perplexity";
    default: return std::string();
  }
}

std::string DireccionLogoDe(const TemplateURL& buscador) {
  const std::string nombre = LogoDe(buscador);
  if (nombre.empty()) {
    return std::string();
  }
  const std::string ruta = base::StrCat({"logos/", nombre, ".png"});
  for (const auto& recurso : kRumbaBienvenidaResources) {
    if (ruta == recurso.path) {
      return webui::GetPngDataUrl(base::as_byte_span(
          ui::ResourceBundle::GetSharedInstance().LoadDataResourceString(
              recurso.id)));
    }
  }
  return std::string();
}

}  // namespace rumba
