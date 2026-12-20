#include "rumba/calendario/ics.h"

#include <algorithm>
#include <array>
#include <map>
#include <memory>
#include <optional>
#include <set>
#include <utility>

#include "base/strings/string_number_conversions.h"
#include "base/strings/string_split.h"
#include "base/strings/string_util.h"
#include "third_party/icu/source/common/unicode/unistr.h"
#include "third_party/icu/source/i18n/unicode/gregocal.h"
#include "third_party/icu/source/i18n/unicode/timezone.h"
#include "third_party/re2/src/re2/re2.h"

namespace rumba::calendario {
namespace {

// Para no colgarse con una regla rara: como mucho tantas vueltas por evento.
constexpr int kMaxVueltas = 4000;

// --- Líneas y propiedades. ---

struct Propiedad {
  std::string nombre;
  std::map<std::string, std::string> parametros;
  std::string valor;
};

// Las líneas, ya desplegadas (una línea que empieza por espacio sigue la
// anterior).
std::vector<std::string> Lineas(std::string_view texto) {
  std::vector<std::string> lineas;
  size_t inicio = 0;
  while (inicio < texto.size()) {
    size_t fin = texto.find('\n', inicio);
    if (fin == std::string_view::npos) {
      fin = texto.size();
    }
    std::string_view linea = texto.substr(inicio, fin - inicio);
    if (!linea.empty() && linea.back() == '\r') {
      linea.remove_suffix(1);
    }
    if (!linea.empty() && (linea[0] == ' ' || linea[0] == '\t') &&
        !lineas.empty()) {
      lineas.back().append(linea.substr(1));
    } else if (!linea.empty()) {
      lineas.emplace_back(linea);
    }
    inicio = fin + 1;
  }
  return lineas;
}

std::optional<Propiedad> Leer(const std::string& linea) {
  // El nombre y los parámetros acaban en el primer «:» fuera de comillas.
  bool comillas = false;
  size_t dos_puntos = std::string::npos;
  for (size_t i = 0; i < linea.size(); ++i) {
    if (linea[i] == '"') {
      comillas = !comillas;
    } else if (linea[i] == ':' && !comillas) {
      dos_puntos = i;
      break;
    }
  }
  if (dos_puntos == std::string::npos) {
    return std::nullopt;
  }
  Propiedad propiedad;
  propiedad.valor = linea.substr(dos_puntos + 1);
  std::vector<std::string> partes;
  std::string trozo;
  comillas = false;
  for (size_t i = 0; i < dos_puntos; ++i) {
    const char c = linea[i];
    if (c == '"') {
      comillas = !comillas;
    } else if (c == ';' && !comillas) {
      partes.push_back(std::move(trozo));
      trozo.clear();
    } else {
      trozo += c;
    }
  }
  partes.push_back(std::move(trozo));
  propiedad.nombre = base::ToUpperASCII(partes[0]);
  for (size_t i = 1; i < partes.size(); ++i) {
    const size_t igual = partes[i].find('=');
    if (igual != std::string::npos) {
      propiedad.parametros[base::ToUpperASCII(partes[i].substr(0, igual))] =
          partes[i].substr(igual + 1);
    }
  }
  return propiedad;
}

std::string Desescapar(std::string_view valor) {
  std::string texto;
  texto.reserve(valor.size());
  for (size_t i = 0; i < valor.size(); ++i) {
    if (valor[i] == '\\' && i + 1 < valor.size()) {
      const char c = valor[++i];
      texto += (c == 'n' || c == 'N') ? '\n' : c;
    } else {
      texto += valor[i];
    }
  }
  return texto;
}

// --- Fechas de calendario (sin zona). ---

struct Civil {
  int ano = 1970;
  int mes = 1;  // 1-12
  int dia = 1;
  int hora = 0;
  int minuto = 0;
  int segundo = 0;
};

// Días desde 1970-01-01 (H. Hinnant, days_from_civil).
int64_t DiasDesdeCivil(int y, int m, int d) {
  y -= m <= 2;
  const int64_t era = (y >= 0 ? y : y - 399) / 400;
  const int64_t yoe = y - era * 400;
  const int64_t doy = (153 * (m + (m > 2 ? -3 : 9)) + 2) / 5 + d - 1;
  const int64_t doe = yoe * 365 + yoe / 4 - yoe / 100 + doy;
  return era * 146097 + doe - 719468;
}

void CivilDesdeDias(int64_t z, int& y, int& m, int& d) {
  z += 719468;
  const int64_t era = (z >= 0 ? z : z - 146096) / 146097;
  const int64_t doe = z - era * 146097;
  const int64_t yoe = (doe - doe / 1460 + doe / 36524 - doe / 146096) / 365;
  const int64_t doy = doe - (365 * yoe + yoe / 4 - yoe / 100);
  const int64_t mp = (5 * doy + 2) / 153;
  d = static_cast<int>(doy - (153 * mp + 2) / 5 + 1);
  m = static_cast<int>(mp < 10 ? mp + 3 : mp - 9);
  y = static_cast<int>(yoe + era * 400 + (m <= 2));
}

int64_t Dias(const Civil& c) {
  return DiasDesdeCivil(c.ano, c.mes, c.dia);
}

void PonerDias(Civil& c, int64_t dias) {
  CivilDesdeDias(dias, c.ano, c.mes, c.dia);
}

// 0 lunes … 6 domingo.
int DiaSemana(const Civil& c) {
  // 1970-01-01 fue jueves (3).
  return static_cast<int>(((Dias(c) % 7) + 7 + 3) % 7);
}

int DiasDelMes(int ano, int mes) {
  return static_cast<int>(DiasDesdeCivil(mes == 12 ? ano + 1 : ano,
                                         mes == 12 ? 1 : mes + 1, 1) -
                          DiasDesdeCivil(ano, mes, 1));
}

// --- Zonas horarias. ---

// Una zona de ICU por su nombre de IANA («Europe/Madrid») o de Windows
// («Romance Standard Time», lo que manda Outlook). Nula si no se conoce:
// entonces se usa la hora del equipo.
std::unique_ptr<icu::TimeZone> Zona(const std::string& nombre) {
  if (nombre.empty()) {
    return nullptr;
  }
  std::string limpio(base::TrimString(nombre, "\" ", base::TRIM_ALL));
  // Algunos (Lotus, Exchange viejos) ponen «/mozilla.org/…/Europe/Madrid».
  if (const size_t barra = limpio.find("/Europe/");
      barra != std::string::npos) {
    limpio = limpio.substr(barra + 1);
  }
  const icu::UnicodeString id = icu::UnicodeString::fromUTF8(limpio);
  std::unique_ptr<icu::TimeZone> zona(icu::TimeZone::createTimeZone(id));
  if (zona && *zona != icu::TimeZone::getUnknown()) {
    return zona;
  }
  UErrorCode estado = U_ZERO_ERROR;
  icu::UnicodeString iana;
  icu::TimeZone::getIDForWindowsID(id, nullptr, iana, estado);
  if (U_SUCCESS(estado) && !iana.isEmpty()) {
    zona.reset(icu::TimeZone::createTimeZone(iana));
    if (zona && *zona != icu::TimeZone::getUnknown()) {
      return zona;
    }
  }
  return nullptr;
}

struct Momento {
  Civil civil;
  bool fecha = false;  // Solo día (VALUE=DATE): todo el día.
  bool utc = false;    // Acaba en Z.
  std::shared_ptr<icu::TimeZone> zona;  // Con TZID.
};

std::optional<Momento> LeerMomento(const Propiedad& p) {
  std::string valor(base::TrimWhitespaceASCII(p.valor, base::TRIM_ALL));
  // EXDATE puede llevar varias separadas por comas: aquí solo la primera.
  if (const size_t coma = valor.find(','); coma != std::string::npos) {
    valor = valor.substr(0, coma);
  }
  Momento m;
  auto numero = [&](size_t desde, size_t largo, int& salida) {
    return desde + largo <= valor.size() &&
           base::StringToInt(std::string_view(valor).substr(desde, largo),
                             &salida);
  };
  if (!numero(0, 4, m.civil.ano) || !numero(4, 2, m.civil.mes) ||
      !numero(6, 2, m.civil.dia)) {
    return std::nullopt;
  }
  if (valor.size() == 8) {
    m.fecha = true;
    return m;
  }
  if (valor.size() < 15 || valor[8] != 'T' || !numero(9, 2, m.civil.hora) ||
      !numero(11, 2, m.civil.minuto) || !numero(13, 2, m.civil.segundo)) {
    return std::nullopt;
  }
  m.utc = valor.size() > 15 && (valor[15] == 'Z' || valor[15] == 'z');
  if (!m.utc) {
    if (auto tzid = p.parametros.find("TZID"); tzid != p.parametros.end()) {
      m.zona = Zona(tzid->second);
    }
  }
  return m;
}

// Ese momento del calendario, en la zona de `como`.
std::optional<base::Time> Instante(const Civil& c, const Momento& como) {
  if (como.utc) {
    base::Time::Exploded e = {};
    e.year = c.ano;
    e.month = c.mes;
    e.day_of_month = c.dia;
    e.hour = c.hora;
    e.minute = c.minuto;
    e.second = c.segundo;
    base::Time t;
    return base::Time::FromUTCExploded(e, &t) ? std::optional(t)
                                              : std::nullopt;
  }
  if (como.zona && !como.fecha) {
    UErrorCode estado = U_ZERO_ERROR;
    icu::GregorianCalendar calendario(*como.zona, estado);
    if (U_FAILURE(estado)) {
      return std::nullopt;
    }
    calendario.clear();
    calendario.set(c.ano, c.mes - 1, c.dia, c.hora, c.minuto, c.segundo);
    const UDate ms = calendario.getTime(estado);
    if (U_FAILURE(estado)) {
      return std::nullopt;
    }
    return base::Time::FromMillisecondsSinceUnixEpoch(ms);
  }
  // Sin zona (o todo el día): la hora del equipo.
  base::Time::Exploded e = {};
  e.year = c.ano;
  e.month = c.mes;
  e.day_of_month = c.dia;
  e.hour = como.fecha ? 0 : c.hora;
  e.minute = como.fecha ? 0 : c.minuto;
  e.second = como.fecha ? 0 : c.segundo;
  base::Time t;
  return base::Time::FromLocalExploded(e, &t) ? std::optional(t)
                                              : std::nullopt;
}

// «PT1H30M», «P1D», «P2W», «-PT15M».
std::optional<base::TimeDelta> Duracion(std::string_view texto) {
  bool menos = false;
  if (!texto.empty() && (texto[0] == '+' || texto[0] == '-')) {
    menos = texto[0] == '-';
    texto.remove_prefix(1);
  }
  if (texto.empty() || texto[0] != 'P') {
    return std::nullopt;
  }
  base::TimeDelta total;
  int numero = 0;
  bool hay = false;
  for (char c : texto.substr(1)) {
    if (base::IsAsciiDigit(c)) {
      numero = numero * 10 + (c - '0');
      hay = true;
      continue;
    }
    switch (c) {
      case 'W':
        total += base::Days(7 * numero);
        break;
      case 'D':
        total += base::Days(numero);
        break;
      case 'H':
        total += base::Hours(numero);
        break;
      case 'M':
        total += base::Minutes(numero);
        break;
      case 'S':
        total += base::Seconds(numero);
        break;
      case 'T':
        break;
      default:
        return std::nullopt;
    }
    numero = 0;
  }
  if (!hay) {
    return std::nullopt;
  }
  return menos ? -total : total;
}

// --- Repeticiones (RRULE). ---

struct Regla {
  enum class Frecuencia { kDiaria, kSemanal, kMensual, kAnual };
  Frecuencia frecuencia = Frecuencia::kDiaria;
  int intervalo = 1;
  std::optional<int> veces;
  std::optional<base::Time> hasta;
  // Días de la semana (0 lunes) con su ordinal en el mes (0: todos).
  std::vector<std::pair<int, int>> dias_semana;
  std::vector<int> dias_mes;
};

std::optional<int> DiaDeSemana(std::string_view dia) {
  static constexpr std::array<std::string_view, 7> kDias = {
      "MO", "TU", "WE", "TH", "FR", "SA", "SU"};
  for (size_t i = 0; i < kDias.size(); ++i) {
    if (dia == kDias[i]) {
      return static_cast<int>(i);
    }
  }
  return std::nullopt;
}

std::optional<Regla> LeerRegla(const std::string& texto,
                               const Momento& inicio) {
  Regla regla;
  bool con_frecuencia = false;
  for (const std::string& parte : base::SplitString(
           texto, ";", base::TRIM_WHITESPACE, base::SPLIT_WANT_NONEMPTY)) {
    const size_t igual = parte.find('=');
    if (igual == std::string::npos) {
      continue;
    }
    const std::string clave = base::ToUpperASCII(parte.substr(0, igual));
    const std::string valor = base::ToUpperASCII(parte.substr(igual + 1));
    if (clave == "FREQ") {
      con_frecuencia = true;
      if (valor == "DAILY") {
        regla.frecuencia = Regla::Frecuencia::kDiaria;
      } else if (valor == "WEEKLY") {
        regla.frecuencia = Regla::Frecuencia::kSemanal;
      } else if (valor == "MONTHLY") {
        regla.frecuencia = Regla::Frecuencia::kMensual;
      } else if (valor == "YEARLY") {
        regla.frecuencia = Regla::Frecuencia::kAnual;
      } else {
        return std::nullopt;  // Cada hora o minuto: no son citas.
      }
    } else if (clave == "INTERVAL") {
      int n = 1;
      if (base::StringToInt(valor, &n) && n > 0) {
        regla.intervalo = n;
      }
    } else if (clave == "COUNT") {
      int n = 0;
      if (base::StringToInt(valor, &n) && n > 0) {
        regla.veces = n;
      }
    } else if (clave == "UNTIL") {
      Propiedad p;
      p.valor = valor;
      if (auto m = LeerMomento(p)) {
        // Sin Z, en la zona del inicio.
        Momento como = *m;
        if (!m->utc) {
          como.zona = inicio.zona;
        }
        if (m->fecha) {
          m->civil.hora = 23;
          m->civil.minuto = 59;
          m->civil.segundo = 59;
          como.fecha = false;
        }
        regla.hasta = Instante(m->civil, como);
      }
    } else if (clave == "BYDAY") {
      for (const std::string& dia : base::SplitString(
               valor, ",", base::TRIM_WHITESPACE, base::SPLIT_WANT_NONEMPTY)) {
        if (dia.size() < 2) {
          continue;
        }
        const auto semana =
            DiaDeSemana(std::string_view(dia).substr(dia.size() - 2));
        int ordinal = 0;
        if (dia.size() > 2 &&
            !base::StringToInt(std::string_view(dia).substr(0, dia.size() - 2),
                               &ordinal)) {
          ordinal = 0;
        }
        if (semana) {
          regla.dias_semana.emplace_back(*semana, ordinal);
        }
      }
    } else if (clave == "BYMONTHDAY") {
      for (const std::string& dia : base::SplitString(
               valor, ",", base::TRIM_WHITESPACE, base::SPLIT_WANT_NONEMPTY)) {
        int n = 0;
        if (base::StringToInt(dia, &n) && n != 0 && n >= -31 && n <= 31) {
          regla.dias_mes.push_back(n);
        }
      }
    }
  }
  if (!con_frecuencia) {
    return std::nullopt;
  }
  return regla;
}

// Los días (como días desde 1970) que tocan en el mes de `c` según la regla.
std::vector<int64_t> DiasDelMesSegun(const Regla& regla, int ano, int mes,
                                     int dia_inicio) {
  std::vector<int64_t> dias;
  const int largo = DiasDelMes(ano, mes);
  if (!regla.dias_mes.empty()) {
    for (int d : regla.dias_mes) {
      const int real = d > 0 ? d : largo + d + 1;
      if (real >= 1 && real <= largo) {
        dias.push_back(DiasDesdeCivil(ano, mes, real));
      }
    }
  } else if (!regla.dias_semana.empty()) {
    const int64_t primero = DiasDesdeCivil(ano, mes, 1);
    Civil c{ano, mes, 1};
    const int semana_primero = DiaSemana(c);
    for (auto [semana, ordinal] : regla.dias_semana) {
      std::vector<int64_t> todos;
      for (int64_t d = primero + ((semana - semana_primero + 7) % 7);
           d < primero + largo; d += 7) {
        todos.push_back(d);
      }
      if (ordinal == 0) {
        dias.insert(dias.end(), todos.begin(), todos.end());
      } else {
        const int i = ordinal > 0 ? ordinal - 1
                                  : static_cast<int>(todos.size()) + ordinal;
        if (i >= 0 && i < static_cast<int>(todos.size())) {
          dias.push_back(todos[i]);
        }
      }
    }
  } else if (dia_inicio <= largo) {
    dias.push_back(DiasDesdeCivil(ano, mes, dia_inicio));
  }
  std::ranges::sort(dias);
  dias.erase(std::unique(dias.begin(), dias.end()), dias.end());
  return dias;
}

// Las fechas de calendario de cada repetición, desde el inicio, hasta pasar
// `hasta` o acabar la regla. Llama a `cada` con cada una; si devuelve false,
// para.
template <typename Cada>
void Repeticiones(const Civil& inicio,
                  const Regla& regla,
                  const Momento& como,
                  base::Time hasta,
                  Cada cada) {
  int dadas = 0;
  int vueltas = 0;
  const int64_t dia_inicio = Dias(inicio);
  auto probar = [&](int64_t dia) -> bool {
    if (dia < dia_inicio) {
      return true;
    }
    Civil c = inicio;
    PonerDias(c, dia);
    const std::optional<base::Time> t = Instante(c, como);
    if (!t) {
      return true;
    }
    if (*t > hasta || (regla.hasta && *t > *regla.hasta)) {
      return false;
    }
    if (regla.veces && dadas >= *regla.veces) {
      return false;
    }
    ++dadas;
    return cada(*t);
  };
  switch (regla.frecuencia) {
    case Regla::Frecuencia::kDiaria:
      for (int64_t dia = dia_inicio; vueltas++ < kMaxVueltas;
           dia += regla.intervalo) {
        if (!probar(dia)) {
          return;
        }
      }
      return;
    case Regla::Frecuencia::kSemanal: {
      std::vector<int> semana;
      for (const auto& dia : regla.dias_semana) {
        semana.push_back(dia.first);
      }
      if (semana.empty()) {
        semana.push_back(DiaSemana(inicio));
      }
      std::ranges::sort(semana);
      const int64_t lunes = dia_inicio - DiaSemana(inicio);
      for (int64_t base = lunes; vueltas++ < kMaxVueltas;
           base += 7 * regla.intervalo) {
        for (int dia : semana) {
          if (!probar(base + dia)) {
            return;
          }
        }
      }
      return;
    }
    case Regla::Frecuencia::kMensual: {
      int ano = inicio.ano;
      int mes = inicio.mes;
      while (vueltas++ < kMaxVueltas) {
        for (int64_t dia : DiasDelMesSegun(regla, ano, mes, inicio.dia)) {
          if (!probar(dia)) {
            return;
          }
        }
        mes += regla.intervalo;
        while (mes > 12) {
          mes -= 12;
          ++ano;
        }
      }
      return;
    }
    case Regla::Frecuencia::kAnual:
      for (int ano = inicio.ano; vueltas++ < kMaxVueltas;
           ano += regla.intervalo) {
        // Un 29 de febrero solo los años bisiestos.
        if (inicio.dia > DiasDelMes(ano, inicio.mes)) {
          continue;
        }
        if (!probar(DiasDesdeCivil(ano, inicio.mes, inicio.dia))) {
          return;
        }
      }
      return;
  }
}

// --- Eventos. ---

struct EventoLeido {
  Evento evento;
  std::optional<Momento> inicio;
  std::optional<Momento> fin;
  std::optional<base::TimeDelta> duracion;
  std::string regla;
  std::vector<Propiedad> excepciones;
  std::optional<Propiedad> recurrencia;  // RECURRENCE-ID
  bool cancelado = false;
  std::string texto_enlaces;
};

}  // namespace

std::string EnlaceDeReunion(std::string_view texto) {
  static const re2::LazyRE2 kEnlace = {
      R"((https://(?:meet\.google\.com/[a-z]+(?:-[a-z]+)+|)"
      R"(teams\.(?:microsoft|live)\.com/[^\s<>"'\\]+|)"
      R"((?:[\w-]+\.)?zoom\.us/(?:j|my|w)/[^\s<>"'\\]+|)"
      R"([\w-]+\.webex\.com/[^\s<>"'\\]+|)"
      R"(whereby\.com/[^\s<>"'\\]+|meet\.jit\.si/[^\s<>"'\\]+)))"};
  std::string enlace;
  if (!re2::RE2::PartialMatch(texto, *kEnlace, &enlace)) {
    return std::string();
  }
  while (!enlace.empty() &&
         std::string_view(").,;>]").find(enlace.back()) !=
             std::string_view::npos) {
    enlace.pop_back();
  }
  return enlace;
}

std::vector<Evento> LeerIcs(std::string_view texto,
                            base::Time desde,
                            base::Time hasta) {
  std::vector<EventoLeido> leidos;
  std::string calendario;
  std::vector<std::string> pila;
  for (const std::string& linea : Lineas(texto)) {
    std::optional<Propiedad> p = Leer(linea);
    if (!p) {
      continue;
    }
    if (p->nombre == "BEGIN") {
      pila.push_back(base::ToUpperASCII(p->valor));
      if (pila.back() == "VEVENT") {
        leidos.emplace_back();
      }
      continue;
    }
    if (p->nombre == "END") {
      if (!pila.empty()) {
        pila.pop_back();
      }
      continue;
    }
    if (pila.size() == 1 && p->nombre == "X-WR-CALNAME") {
      calendario = Desescapar(p->valor);
      continue;
    }
    if (pila.empty() || pila.back() != "VEVENT" || leidos.empty()) {
      continue;
    }
    EventoLeido& e = leidos.back();
    const std::string& n = p->nombre;
    if (n == "UID") {
      e.evento.uid = p->valor;
    } else if (n == "SUMMARY") {
      e.evento.titulo = Desescapar(p->valor);
    } else if (n == "LOCATION") {
      e.evento.lugar = Desescapar(p->valor);
      e.texto_enlaces += e.evento.lugar + "\n";
    } else if (n == "DTSTART") {
      e.inicio = LeerMomento(*p);
    } else if (n == "DTEND") {
      e.fin = LeerMomento(*p);
    } else if (n == "DURATION") {
      e.duracion = Duracion(p->valor);
    } else if (n == "RRULE") {
      e.regla = p->valor;
    } else if (n == "EXDATE") {
      // Puede llevar varias: una propiedad por fecha.
      for (const std::string& valor :
           base::SplitString(p->valor, ",", base::TRIM_WHITESPACE,
                             base::SPLIT_WANT_NONEMPTY)) {
        Propiedad una = *p;
        una.valor = valor;
        e.excepciones.push_back(std::move(una));
      }
    } else if (n == "RECURRENCE-ID") {
      e.recurrencia = *p;
    } else if (n == "STATUS") {
      e.cancelado = base::EqualsCaseInsensitiveASCII(p->valor, "CANCELLED");
    } else if (n == "DESCRIPTION" || n == "URL" || n == "X-GOOGLE-CONFERENCE" ||
               n == "X-MICROSOFT-SKYPETEAMSMEETINGURL" ||
               n == "X-MICROSOFT-ONLINEMEETINGCONFLINK") {
      // Los enlaces de reunión, mejor los propios del servicio primero.
      if (n == "DESCRIPTION") {
        e.texto_enlaces += Desescapar(p->valor) + "\n";
      } else {
        e.texto_enlaces = p->valor + "\n" + e.texto_enlaces;
      }
    }
  }

  // Las repeticiones cambiadas a mano (RECURRENCE-ID) sustituyen a la suya.
  std::map<std::string, std::set<int64_t>> cambiadas;
  for (const EventoLeido& e : leidos) {
    if (!e.recurrencia || e.evento.uid.empty()) {
      continue;
    }
    if (auto m = LeerMomento(*e.recurrencia)) {
      if (auto t = Instante(m->civil, *m)) {
        cambiadas[e.evento.uid].insert(t->InMillisecondsSinceUnixEpoch());
      }
    }
  }

  std::vector<Evento> eventos;
  auto anadir = [&](const EventoLeido& e, base::Time inicio,
                    base::TimeDelta largo) {
    const base::Time fin = inicio + largo;
    const bool toca = largo.is_positive() ? (fin > desde && inicio < hasta)
                                          : (inicio >= desde && inicio < hasta);
    if (!toca) {
      return;
    }
    Evento evento = e.evento;
    evento.inicio = inicio;
    evento.fin = fin;
    eventos.push_back(std::move(evento));
  };

  for (EventoLeido& e : leidos) {
    if (e.cancelado || !e.inicio) {
      continue;
    }
    std::optional<base::Time> inicio = Instante(e.inicio->civil, *e.inicio);
    if (!inicio) {
      continue;
    }
    e.evento.todo_el_dia = e.inicio->fecha;
    e.evento.calendario = calendario;
    e.evento.enlace = EnlaceDeReunion(e.texto_enlaces);
    base::TimeDelta largo;
    if (e.fin) {
      if (std::optional<base::Time> fin = Instante(e.fin->civil, *e.fin)) {
        largo = *fin - *inicio;
      }
    } else if (e.duracion) {
      largo = *e.duracion;
    } else if (e.inicio->fecha) {
      largo = base::Days(1);
    }
    if (largo.is_negative()) {
      largo = base::TimeDelta();
    }

    std::optional<Regla> regla;
    if (!e.regla.empty() && !e.recurrencia) {
      regla = LeerRegla(e.regla, *e.inicio);
    }
    if (!regla) {
      anadir(e, *inicio, largo);
      continue;
    }
    std::set<int64_t> fuera;
    for (const Propiedad& excepcion : e.excepciones) {
      if (auto m = LeerMomento(excepcion)) {
        // Una excepción de solo día quita la repetición de ese día.
        Momento como = *m;
        if (m->fecha && !e.inicio->fecha) {
          m->civil.hora = e.inicio->civil.hora;
          m->civil.minuto = e.inicio->civil.minuto;
          m->civil.segundo = e.inicio->civil.segundo;
          como = *e.inicio;
        }
        if (auto t = Instante(m->civil, como)) {
          fuera.insert(t->InMillisecondsSinceUnixEpoch());
        }
      }
    }
    if (auto cambios = cambiadas.find(e.evento.uid);
        cambios != cambiadas.end()) {
      fuera.insert(cambios->second.begin(), cambios->second.end());
    }
    Repeticiones(e.inicio->civil, *regla, *e.inicio, hasta,
                 [&](base::Time t) {
                   if (!fuera.contains(t.InMillisecondsSinceUnixEpoch())) {
                     anadir(e, t, largo);
                   }
                   return true;
                 });
  }

  std::ranges::sort(eventos, [](const Evento& a, const Evento& b) {
    return a.inicio != b.inicio ? a.inicio < b.inicio : a.titulo < b.titulo;
  });
  return eventos;
}

}  // namespace rumba::calendario
