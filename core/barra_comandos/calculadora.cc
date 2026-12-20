#include "rumba/barra_comandos/calculadora.h"

#include <cmath>
#include <map>
#include <cstring>
#include <string_view>

#include "base/i18n/case_conversion.h"
#include "base/no_destructor.h"
#include "base/strings/string_number_conversions.h"
#include "base/strings/string_util.h"
#include "base/strings/stringprintf.h"
#include "base/strings/utf_string_conversions.h"

namespace rumba::barra_comandos {
namespace {

// --- Cuentas: un analizador recursivo pequeño ---

class Cuenta {
 public:
  explicit Cuenta(std::string_view s) : s_(s) {}

  std::optional<double> Todo() {
    std::optional<double> v = Suma();
    Saltar();
    if (!v || i_ != s_.size() || !std::isfinite(*v)) {
      return std::nullopt;
    }
    return v;
  }

  int operadores() const { return operadores_; }

 private:
  void Saltar() {
    while (i_ < s_.size() && s_[i_] == ' ') {
      ++i_;
    }
  }
  bool Toma(char c) {
    Saltar();
    if (i_ < s_.size() && s_[i_] == c) {
      ++i_;
      return true;
    }
    return false;
  }
  std::optional<double> Suma() {
    std::optional<double> v = Producto();
    while (v) {
      if (Toma('+')) {
        auto d = Producto();
        if (!d) return std::nullopt;
        ++operadores_;
        // «80 + 15%»: el 15 % de 80.
        *v += porcentaje_ ? *v * *d : *d;
      } else if (Toma('-')) {
        auto d = Producto();
        if (!d) return std::nullopt;
        ++operadores_;
        *v -= porcentaje_ ? *v * *d : *d;
      } else {
        break;
      }
    }
    return v;
  }
  std::optional<double> Producto() {
    std::optional<double> v = Unario();
    while (v) {
      if (Toma('*')) {
        auto d = Unario();
        if (!d) return std::nullopt;
        ++operadores_;
        *v *= *d;
      } else if (Toma('/')) {
        auto d = Unario();
        if (!d || *d == 0) return std::nullopt;
        ++operadores_;
        *v /= *d;
      } else {
        break;
      }
    }
    return v;
  }
  // «-2^2» es -(2^2), como en las calculadoras.
  std::optional<double> Potencia() {
    std::optional<double> base = Atomo();
    if (base && Toma('^')) {
      auto e = Unario();
      if (!e) return std::nullopt;
      ++operadores_;
      return std::pow(*base, *e);
    }
    return base;
  }
  std::optional<double> Unario() {
    if (Toma('-')) {
      auto v = Unario();
      return v ? std::optional<double>(-*v) : std::nullopt;
    }
    if (Toma('+')) {
      return Unario();
    }
    return Potencia();
  }
  std::optional<double> Atomo() {
    porcentaje_ = false;
    std::optional<double> v;
    if (Toma('(')) {
      v = Suma();
      if (!v || !Toma(')')) return std::nullopt;
    } else {
      Saltar();
      const size_t inicio = i_;
      while (i_ < s_.size() && (base::IsAsciiDigit(s_[i_]) || s_[i_] == '.')) {
        ++i_;
      }
      double numero;
      if (inicio == i_ ||
          !base::StringToDouble(s_.substr(inicio, i_ - inicio), &numero)) {
        return std::nullopt;
      }
      v = numero;
    }
    if (Toma('%')) {
      ++operadores_;
      porcentaje_ = true;
      *v /= 100;
    }
    return v;
  }

  std::string_view s_;
  size_t i_ = 0;
  int operadores_ = 0;
  bool porcentaje_ = false;
};

// Con hasta 10 cifras significativas, sin ceros de más, y con la coma o el
// punto del idioma.
std::u16string Formato(double v, bool es) {
  if (std::fabs(v) < 1e-12) {
    v = 0;
  }
  std::string s = base::StringPrintf("%.10g", v);
  if (s.find('e') == std::string::npos && s.find('.') != std::string::npos) {
    while (s.back() == '0') s.pop_back();
    if (s.back() == '.') s.pop_back();
  }
  if (es) {
    base::ReplaceChars(s, ".", ",", &s);
  }
  return base::UTF8ToUTF16(s);
}

// Pasa lo escrito a algo que la cuenta entiende: coma decimal, × y ÷,
// «x» entre números, «de» y «of» tras un porcentaje.
std::optional<std::string> Normalizar(const std::u16string& escrito) {
  std::u16string t = base::i18n::ToLower(escrito);
  base::ReplaceSubstringsAfterOffset(&t, 0, u"×", u"*");
  base::ReplaceSubstringsAfterOffset(&t, 0, u"÷", u"/");
  base::ReplaceSubstringsAfterOffset(&t, 0, u"% de ", u"%*");
  base::ReplaceSubstringsAfterOffset(&t, 0, u"% of ", u"%*");
  std::string s;
  for (size_t i = 0; i < t.size(); ++i) {
    const char16_t c = t[i];
    if (c == u',') {
      s += '.';
    } else if (c == u'x' && i > 0 && i + 1 < t.size()) {
      s += '*';
    } else if (c < 128 && (base::IsAsciiDigit(c) || std::u16string_view(u"+-*/^()%. ").find(c) != std::u16string_view::npos)) {
      s += static_cast<char>(c);
    } else {
      return std::nullopt;
    }
  }
  return s;
}

// --- Unidades ---

enum class Tipo { kLongitud, kMasa, kVolumen, kVelocidad, kDatos, kTemperatura };

struct Unidad {
  Tipo tipo;
  double factor;  // a la unidad base del tipo (m, kg, l, m/s, byte)
  const char* simbolo;
};

const std::map<std::string, Unidad>& Unidades() {
  static const base::NoDestructor<std::map<std::string, Unidad>> u({
      {"mm", {Tipo::kLongitud, 0.001, "mm"}},
      {"cm", {Tipo::kLongitud, 0.01, "cm"}},
      {"m", {Tipo::kLongitud, 1, "m"}},
      {"metro", {Tipo::kLongitud, 1, "m"}},
      {"metros", {Tipo::kLongitud, 1, "m"}},
      {"km", {Tipo::kLongitud, 1000, "km"}},
      {"kilometros", {Tipo::kLongitud, 1000, "km"}},
      {"kilómetros", {Tipo::kLongitud, 1000, "km"}},
      {"in", {Tipo::kLongitud, 0.0254, "in"}},
      {"pulgada", {Tipo::kLongitud, 0.0254, "in"}},
      {"pulgadas", {Tipo::kLongitud, 0.0254, "in"}},
      {"inch", {Tipo::kLongitud, 0.0254, "in"}},
      {"inches", {Tipo::kLongitud, 0.0254, "in"}},
      {"ft", {Tipo::kLongitud, 0.3048, "ft"}},
      {"pie", {Tipo::kLongitud, 0.3048, "ft"}},
      {"pies", {Tipo::kLongitud, 0.3048, "ft"}},
      {"feet", {Tipo::kLongitud, 0.3048, "ft"}},
      {"yd", {Tipo::kLongitud, 0.9144, "yd"}},
      {"mi", {Tipo::kLongitud, 1609.344, "mi"}},
      {"milla", {Tipo::kLongitud, 1609.344, "mi"}},
      {"millas", {Tipo::kLongitud, 1609.344, "mi"}},
      {"mile", {Tipo::kLongitud, 1609.344, "mi"}},
      {"miles", {Tipo::kLongitud, 1609.344, "mi"}},
      {"g", {Tipo::kMasa, 0.001, "g"}},
      {"gramos", {Tipo::kMasa, 0.001, "g"}},
      {"kg", {Tipo::kMasa, 1, "kg"}},
      {"kilos", {Tipo::kMasa, 1, "kg"}},
      {"lb", {Tipo::kMasa, 0.45359237, "lb"}},
      {"libras", {Tipo::kMasa, 0.45359237, "lb"}},
      {"pounds", {Tipo::kMasa, 0.45359237, "lb"}},
      {"oz", {Tipo::kMasa, 0.028349523125, "oz"}},
      {"onzas", {Tipo::kMasa, 0.028349523125, "oz"}},
      {"ml", {Tipo::kVolumen, 0.001, "ml"}},
      {"l", {Tipo::kVolumen, 1, "l"}},
      {"litros", {Tipo::kVolumen, 1, "l"}},
      {"gal", {Tipo::kVolumen, 3.785411784, "gal"}},
      {"galones", {Tipo::kVolumen, 3.785411784, "gal"}},
      {"km/h", {Tipo::kVelocidad, 1 / 3.6, "km/h"}},
      {"kmh", {Tipo::kVelocidad, 1 / 3.6, "km/h"}},
      {"mph", {Tipo::kVelocidad, 0.44704, "mph"}},
      {"m/s", {Tipo::kVelocidad, 1, "m/s"}},
      {"kb", {Tipo::kDatos, 1e3, "KB"}},
      {"mb", {Tipo::kDatos, 1e6, "MB"}},
      {"gb", {Tipo::kDatos, 1e9, "GB"}},
      {"tb", {Tipo::kDatos, 1e12, "TB"}},
      {"c", {Tipo::kTemperatura, 0, "°C"}},
      {"°c", {Tipo::kTemperatura, 0, "°C"}},
      {"celsius", {Tipo::kTemperatura, 0, "°C"}},
      {"f", {Tipo::kTemperatura, 1, "°F"}},
      {"°f", {Tipo::kTemperatura, 1, "°F"}},
      {"fahrenheit", {Tipo::kTemperatura, 1, "°F"}},
      {"k", {Tipo::kTemperatura, 2, "K"}},
      {"kelvin", {Tipo::kTemperatura, 2, "K"}},
  });
  return *u;
}

double ACelsius(double v, double escala) {
  if (escala == 1) return (v - 32) * 5 / 9;
  if (escala == 2) return v - 273.15;
  return v;
}

double DeCelsius(double v, double escala) {
  if (escala == 1) return v * 9 / 5 + 32;
  if (escala == 2) return v + 273.15;
  return v;
}

// «10 km en millas», «70 °f a c», «5 gb to mb».
std::optional<Resultado> Convertir(const std::u16string& escrito, bool es) {
  std::string t = base::UTF16ToUTF8(base::i18n::ToLower(
      base::TrimWhitespace(escrito, base::TRIM_ALL)));
  base::ReplaceChars(t, ",", ".", &t);
  size_t corte = std::string::npos;
  size_t largo = 0;
  for (const char* palabra : {" en ", " a ", " to ", " in "}) {
    const size_t p = t.rfind(palabra);
    if (p != std::string::npos) {
      corte = p;
      largo = strlen(palabra);
      break;
    }
  }
  if (corte == std::string::npos) {
    return std::nullopt;
  }
  std::string origen(base::TrimWhitespaceASCII(t.substr(0, corte), base::TRIM_ALL));
  const std::string destino(
      base::TrimWhitespaceASCII(t.substr(corte + largo), base::TRIM_ALL));
  // El número y la unidad, con o sin espacio: «10km», «10 km», «-4 °c».
  size_t fin = 0;
  while (fin < origen.size() &&
         (base::IsAsciiDigit(origen[fin]) || origen[fin] == '.' ||
          (fin == 0 && origen[fin] == '-'))) {
    ++fin;
  }
  double numero;
  if (fin == 0 || !base::StringToDouble(origen.substr(0, fin), &numero)) {
    return std::nullopt;
  }
  std::string nombre(base::TrimWhitespaceASCII(origen.substr(fin), base::TRIM_ALL));
  base::ReplaceSubstringsAfterOffset(&nombre, 0, "° ", "°");
  std::string otro = destino;
  base::ReplaceSubstringsAfterOffset(&otro, 0, "° ", "°");
  const auto a = Unidades().find(nombre);
  const auto b = Unidades().find(otro);
  if (a == Unidades().end() || b == Unidades().end() ||
      a->second.tipo != b->second.tipo) {
    return std::nullopt;
  }
  double valor;
  if (a->second.tipo == Tipo::kTemperatura) {
    valor = DeCelsius(ACelsius(numero, a->second.factor), b->second.factor);
  } else {
    valor = numero * a->second.factor / b->second.factor;
  }
  // Cuatro decimales como mucho.
  valor = std::round(valor * 10000) / 10000;
  const std::u16string v = Formato(valor, es);
  return Resultado{Formato(numero, es) + u" " +
                       base::UTF8ToUTF16(a->second.simbolo) + u" = " + v +
                       u" " + base::UTF8ToUTF16(b->second.simbolo),
                   v};
}

}  // namespace

std::optional<Resultado> Calcular(const std::u16string& escrito, bool es) {
  const std::u16string limpio(base::TrimWhitespace(escrito, base::TRIM_ALL));
  if (limpio.empty() || limpio.size() > 200) {
    return std::nullopt;
  }
  if (auto conversion = Convertir(limpio, es)) {
    return conversion;
  }
  std::u16string sin_igual = limpio;
  if (sin_igual.back() == u'=') {
    sin_igual.pop_back();
  }
  const std::optional<std::string> cuenta = Normalizar(sin_igual);
  if (!cuenta) {
    return std::nullopt;
  }
  Cuenta analizador(*cuenta);
  const std::optional<double> v = analizador.Todo();
  // Un número solo no es una cuenta.
  if (!v || analizador.operadores() == 0) {
    return std::nullopt;
  }
  const std::u16string valor = Formato(*v, es);
  return Resultado{u"= " + valor, valor};
}

}  // namespace rumba::barra_comandos
