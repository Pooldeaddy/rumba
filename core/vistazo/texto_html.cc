#include "rumba/vistazo/texto_html.h"

#include "base/strings/string_util.h"
#include "third_party/re2/src/re2/re2.h"

namespace rumba::vistazo {
namespace {

std::string Entidades(std::string s) {
  static const struct {
    const char* de;
    const char* a;
  } kEntidades[] = {{"&nbsp;", " "},  {"&amp;", "&"},   {"&lt;", "<"},
                    {"&gt;", ">"},    {"&quot;", "\""}, {"&#39;", "'"},
                    {"&apos;", "'"},  {"&aacute;", "á"}, {"&eacute;", "é"},
                    {"&iacute;", "í"}, {"&oacute;", "ó"}, {"&uacute;", "ú"},
                    {"&ntilde;", "ñ"}, {"&Ntilde;", "Ñ"}, {"&uuml;", "ü"},
                    {"&iquest;", "¿"}, {"&iexcl;", "¡"},  {"&mdash;", "—"},
                    {"&ndash;", "–"},  {"&hellip;", "…"}, {"&laquo;", "«"},
                    {"&raquo;", "»"},  {"&#8217;", "’"},  {"&#8220;", "“"},
                    {"&#8221;", "”"},  {"&#x27;", "'"}};
  for (const auto& e : kEntidades) {
    base::ReplaceSubstringsAfterOffset(&s, 0, e.de, e.a);
  }
  return s;
}

std::string Limpio(std::string s) {
  s = Entidades(std::move(s));
  RE2::GlobalReplace(&s, R"([ \t\r\f\v]+)", " ");
  RE2::GlobalReplace(&s, R"( ?\n[ \n]*)", "\n");
  return std::string(base::TrimWhitespaceASCII(s, base::TRIM_ALL));
}

std::string Meta(const std::string& html, const char* nombre) {
  std::string valor;
  // <meta property="og:description" content="..."> en cualquier orden.
  const std::string a = std::string(R"((?is)<meta[^>]+(?:name|property)=["'])") +
                        nombre + R"(["'][^>]*content=["']([^"']*)["'])";
  const std::string b = std::string(R"((?is)<meta[^>]+content=["']([^"']*)["'][^>]*(?:name|property)=["'])") +
                        nombre + R"(["'])";
  if (RE2::PartialMatch(html, a, &valor) || RE2::PartialMatch(html, b, &valor)) {
    return Limpio(valor);
  }
  return std::string();
}

}  // namespace

Legible LeerHtml(const std::string& entrada, size_t maximo) {
  Legible legible;
  std::string html = entrada;
  std::string titulo;
  if (RE2::PartialMatch(html, R"((?is)<title[^>]*>(.*?)</title>)", &titulo)) {
    legible.titulo = Limpio(titulo);
  }
  if (std::string og = Meta(html, "og:title"); !og.empty()) {
    legible.titulo = og;
  }
  legible.descripcion = Meta(html, "og:description");
  if (legible.descripcion.empty()) {
    legible.descripcion = Meta(html, "description");
  }
  // Lo principal, si está marcado.
  std::string principal;
  if (RE2::PartialMatch(html, R"((?is)<article[^>]*>(.*)</article>)",
                        &principal) ||
      RE2::PartialMatch(html, R"((?is)<main[^>]*>(.*)</main>)", &principal)) {
    if (principal.size() > 1500) {
      html = principal;
    }
  }
  RE2::GlobalReplace(
      &html,
      R"((?is)<(script|style|noscript|svg|nav|header|footer|aside|form|template|iframe)\b.*?</(script|style|noscript|svg|nav|header|footer|aside|form|template|iframe)>)",
      " ");
  RE2::GlobalReplace(&html, R"((?s)<!--.*?-->)", " ");
  RE2::GlobalReplace(&html, R"((?i)</?(p|div|br|li|h[1-6]|tr|section|blockquote)\b[^>]*>)",
                     "\n");
  RE2::GlobalReplace(&html, R"((?s)<[^>]*>)", " ");
  legible.texto = Limpio(html);
  if (legible.texto.size() > maximo) {
    legible.texto.resize(maximo);
    // Sin cortar una letra por la mitad.
    while (!legible.texto.empty() &&
           (static_cast<unsigned char>(legible.texto.back()) & 0xC0) == 0x80) {
      legible.texto.pop_back();
    }
    if (!legible.texto.empty() &&
        static_cast<unsigned char>(legible.texto.back()) >= 0xC0) {
      legible.texto.pop_back();
    }
  }
  return legible;
}

}  // namespace rumba::vistazo
