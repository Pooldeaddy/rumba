#include "rumba/descargas/nombres.h"

#include <string_view>

#include "base/i18n/case_conversion.h"
#include "base/strings/string_util.h"
#include "third_party/re2/src/re2/re2.h"
#include "base/strings/utf_string_conversions.h"

namespace rumba::descargas {

bool NombreGenerico(const std::u16string& nombre) {
  std::string n = base::UTF16ToUTF8(base::i18n::ToLower(nombre));
  // «documento (3)», «file_2», «descarga-1»: fuera el número del final.
  RE2::GlobalReplace(&n, R"(\s*[\(\[]?\d{1,3}[\)\]]?$)", "");
  RE2::GlobalReplace(&n, R"([\s_\-\.]+$)", "");
  if (n.size() <= 2) {
    return true;
  }
  static const char* const kGenericos[] = {
      "document", "documento", "doc", "download", "descarga", "descargar",
      "file", "archivo", "fichero", "untitled", "sin título", "sin titulo",
      "image", "imagen", "img", "photo", "foto", "picture", "scan", "escaneo",
      "export", "exportar", "attachment", "adjunto", "blob", "print",
      "imprimir", "output", "data", "datos", "pdf", "report", "informe",
      "invoice", "factura", "unnamed", "noname", "temp", "tmp", "default",
      "video", "vídeo", "audio", "new", "nuevo", "copy", "copia", "getfile",
      "viewfile", "showfile", "file-download", "dl", "content", "index"};
  for (const char* g : kGenericos) {
    if (n == g) {
      return true;
    }
  }
  // Fotos de cámara y capturas: IMG_20261220_123456, DSC0001, Screenshot_...
  if (RE2::FullMatch(n, R"((img|dsc|dscn|pxl|vid|mvimg|scan|screenshot|captura)[\s_\-]*[\d_\-\s]+)")) {
    return true;
  }
  // Solo números, fechas o un código: 1734567890123, 2026-12-20, 8f3a2c1e-....
  if (RE2::FullMatch(n, R"([\d\s_\-\.]+)")) {
    return true;
  }
  if (n.size() >= 16 && RE2::FullMatch(n, R"([0-9a-f\-_]+)")) {
    return true;
  }
  // Un código largo sin espacios ni vocales seguidas: «a8sd7f6g5h4j3k2».
  if (n.size() >= 20 && n.find_first_of(" _-") == std::string::npos &&
      RE2::PartialMatch(n, R"(\d.*\d.*\d)")) {
    return true;
  }
  return false;
}

std::u16string NombreLimpio(const std::u16string& propuesto) {
  std::u16string n;
  for (char16_t c : propuesto) {
    if (c < 0x20 || std::u16string_view(u"\\/:*?\"<>|").find(c) !=
                        std::u16string_view::npos) {
      n += u' ';
    } else {
      n += c;
    }
  }
  n = base::CollapseWhitespace(n, true);
  // Sin extensión (ya la pone Rumba) ni puntos al final (Windows los quita).
  const size_t punto = n.rfind(u'.');
  if (punto != std::u16string::npos && n.size() - punto <= 5 &&
      n.size() - punto >= 2) {
    n = n.substr(0, punto);
  }
  base::TrimString(n, u" .", &n);
  if (n.size() > 80) {
    n = n.substr(0, 80);
    base::TrimString(n, u" .", &n);
  }
  if (n.size() < 3 || NombreGenerico(n)) {
    return std::u16string();
  }
  return n;
}

}  // namespace rumba::descargas
