#include "rumba/recordatorios/interpretar.h"

#include <algorithm>
#include <array>
#include <string>
#include <utility>
#include <vector>

#include "base/strings/string_number_conversions.h"
#include "base/strings/string_util.h"
#include "base/strings/utf_string_conversions.h"
#include "third_party/re2/src/re2/re2.h"

namespace rumba::recordatorios {
namespace {

// Hora por defecto cuando se dice el día y no la hora.
constexpr int kHoraPorDefecto = 9;

// El texto en minúsculas y sin tildes, letra a letra: cada carácter UTF-16 del
// original es un carácter ASCII aquí, así que las posiciones coinciden. Lo que
// no es una letra conocida queda como «_».
std::string Plegar(std::u16string_view texto) {
  std::string plegado;
  plegado.reserve(texto.size());
  for (char16_t c : texto) {
    if (c < 128) {
      plegado.push_back(base::ToLowerASCII(static_cast<char>(c)));
      continue;
    }
    char letra = '_';
    switch (c) {
      case u'á': case u'à': case u'â': case u'ä': case u'ã':
      case u'Á': case u'À': case u'Â': case u'Ä': case u'Ã':
        letra = 'a';
        break;
      case u'é': case u'è': case u'ê': case u'ë':
      case u'É': case u'È': case u'Ê': case u'Ë':
        letra = 'e';
        break;
      case u'í': case u'ì': case u'î': case u'ï':
      case u'Í': case u'Ì': case u'Î': case u'Ï':
        letra = 'i';
        break;
      case u'ó': case u'ò': case u'ô': case u'ö': case u'õ':
      case u'Ó': case u'Ò': case u'Ô': case u'Ö': case u'Õ':
        letra = 'o';
        break;
      case u'ú': case u'ù': case u'û': case u'ü':
      case u'Ú': case u'Ù': case u'Û': case u'Ü':
        letra = 'u';
        break;
      case u'ñ': case u'Ñ':
        letra = 'n';
        break;
      case u'ç': case u'Ç':
        letra = 'c';
        break;
      case u'’': case u'‘':
        letra = '\'';
        break;
      case u'\u00a0': case u'\u202f':
        letra = ' ';
        break;
    }
    plegado.push_back(letra);
  }
  return plegado;
}

// Las partes de una fecha que se han encontrado en el texto.
struct Partes {
  std::optional<base::TimeDelta> dentro_de;
  std::optional<int> dias;        // Desde hoy: 0 hoy, 1 mañana…
  std::optional<int> dia_semana;  // 0 domingo … 6 sábado.
  std::optional<std::array<int, 3>> fecha;  // día, mes, año (0: sin año).
  std::optional<int> hora;
  int minuto = 0;
  // Para la hora: true por la mañana, false por la tarde, nada si no se dijo.
  std::optional<bool> manana;
  // Parte del día sin hora: la hora que le toca.
  std::optional<int> parte_del_dia;
  bool semana_que_viene = false;
};

class Buscador {
 public:
  explicit Buscador(std::string plegado)
      : plegado_(std::move(plegado)), usado_(plegado_.size(), false) {}

  // Busca `patron` en lo que aún no se ha usado; marca lo encontrado como
  // usado y devuelve los grupos. `grupos` incluye el 0 (todo).
  bool Buscar(const re2::RE2& patron, std::vector<std::string>* grupos) {
    const int n = patron.NumberOfCapturingGroups() + 1;
    std::vector<std::string_view> trozos(n);
    size_t desde = 0;
    while (desde <= plegado_.size() &&
           patron.Match(plegado_, desde, plegado_.size(),
                        re2::RE2::UNANCHORED, trozos.data(), n)) {
      const size_t inicio = trozos[0].data() - plegado_.data();
      const size_t fin = inicio + trozos[0].size();
      if (fin == inicio) {
        ++desde;
        continue;
      }
      if (std::any_of(usado_.begin() + inicio, usado_.begin() + fin,
                      [](bool u) { return u; })) {
        desde = inicio + 1;
        continue;
      }
      std::fill(usado_.begin() + inicio, usado_.begin() + fin, true);
      grupos->clear();
      for (const std::string_view& t : trozos) {
        grupos->emplace_back(t);
      }
      ultimo_fin_ = fin;
      return true;
    }
    return false;
  }

  // Si justo después de lo último encontrado viene `patron`, lo usa también.
  bool Siguiente(const re2::RE2& patron, std::vector<std::string>* grupos) {
    const int n = patron.NumberOfCapturingGroups() + 1;
    std::vector<std::string_view> trozos(n);
    if (!patron.Match(plegado_, ultimo_fin_, plegado_.size(),
                      re2::RE2::ANCHOR_START, trozos.data(), n)) {
      return false;
    }
    const size_t fin = ultimo_fin_ + trozos[0].size();
    std::fill(usado_.begin() + ultimo_fin_, usado_.begin() + fin, true);
    grupos->clear();
    for (const std::string_view& t : trozos) {
      grupos->emplace_back(t);
    }
    ultimo_fin_ = fin;
    return true;
  }

  const std::vector<bool>& usado() const { return usado_; }
  bool algo() const {
    return std::any_of(usado_.begin(), usado_.end(), [](bool u) { return u; });
  }

 private:
  const std::string plegado_;
  std::vector<bool> usado_;
  size_t ultimo_fin_ = 0;
};

int Numero(const std::string& palabra) {
  int n = 0;
  if (base::StringToInt(palabra, &n)) {
    return n;
  }
  static constexpr std::pair<const char*, int> kPalabras[] = {
      {"un", 1},       {"una", 1},       {"uno", 1},     {"a", 1},
      {"an", 1},       {"one", 1},       {"um", 1},      {"uma", 1},
      {"une", 1},      {"dos", 2},       {"two", 2},     {"dois", 2},
      {"duas", 2},     {"deux", 2},      {"tres", 3},    {"three", 3},
      {"trois", 3},    {"cuatro", 4},    {"four", 4},    {"quatro", 4},
      {"quatre", 4},   {"cinco", 5},     {"five", 5},    {"cinq", 5},
      {"diez", 10},    {"ten", 10},      {"dez", 10},    {"dix", 10},
      {"quince", 15},  {"fifteen", 15},  {"quinze", 15}, {"veinte", 20},
      {"twenty", 20},  {"vinte", 20},    {"vingt", 20},  {"treinta", 30},
      {"thirty", 30},  {"trinta", 30},   {"trente", 30},
  };
  for (const auto& [texto, valor] : kPalabras) {
    if (palabra == texto) {
      return valor;
    }
  }
  return 0;
}

int Mes(const std::string& nombre) {
  static constexpr std::array<const char*, 12> kEs = {
      "enero", "febrero", "marzo",      "abril",   "mayo",      "junio",
      "julio", "agosto",  "septiembre", "octubre", "noviembre", "diciembre"};
  static constexpr std::array<const char*, 12> kEn = {
      "january", "february", "march",     "april",   "may",      "june",
      "july",    "august",   "september", "october", "november", "december"};
  static constexpr std::array<const char*, 12> kPt = {
      "janeiro", "fevereiro", "marco",    "abril",   "maio",     "junho",
      "julho",   "agosto",    "setembro", "outubro", "novembro", "dezembro"};
  static constexpr std::array<const char*, 12> kFr = {
      "janvier", "fevrier", "mars",      "avril",   "mai",      "juin",
      "juillet", "aout",    "septembre", "octobre", "novembre", "decembre"};
  for (int i = 0; i < 12; ++i) {
    if (nombre == kEs[i] || nombre == kEn[i] || nombre == kPt[i] ||
        nombre == kFr[i]) {
      return i + 1;
    }
  }
  return nombre == "setiembre" ? 9 : 0;
}

int DiaSemana(const std::string& nombre) {
  static constexpr std::pair<const char*, int> kDias[] = {
      {"domingo", 0},   {"sunday", 0},    {"dimanche", 0}, {"lunes", 1},
      {"monday", 1},    {"segunda", 1},   {"lundi", 1},    {"martes", 2},
      {"tuesday", 2},   {"terca", 2},     {"mardi", 2},    {"miercoles", 3},
      {"wednesday", 3}, {"quarta", 3},    {"mercredi", 3}, {"jueves", 4},
      {"thursday", 4},  {"quinta", 4},    {"jeudi", 4},    {"viernes", 5},
      {"friday", 5},    {"sexta", 5},     {"vendredi", 5}, {"sabado", 6},
      {"saturday", 6},  {"samedi", 6},
  };
  const std::string sin_feira =
      nombre.substr(0, nombre.find("-feira"));
  for (const auto& [texto, valor] : kDias) {
    if (sin_feira == texto) {
      return valor;
    }
  }
  return -1;
}

// Si una palabra de calificación de la hora dice mañana o tarde.
std::optional<bool> EsManana(const std::string& calificativo) {
  if (calificativo.empty() || calificativo == "en punto" ||
      calificativo == "h") {
    return std::nullopt;
  }
  static constexpr const char* kManana[] = {
      "de la manana", "de la madrugada", "am",       "a.m.",
      "da manha",     "du matin",        "in the morning", "da madrugada"};
  for (const char* m : kManana) {
    if (calificativo == m) {
      return true;
    }
  }
  return false;
}

#define DIAS_SEMANA                                                        \
  "lunes|martes|miercoles|jueves|viernes|sabado|domingo|monday|tuesday|"   \
  "wednesday|thursday|friday|saturday|sunday|segunda(?:-feira)?|"          \
  "terca(?:-feira)?|quarta(?:-feira)?|quinta(?:-feira)?|sexta(?:-feira)?|" \
  "lundi|mardi|mercredi|jeudi|vendredi|samedi|dimanche"
#define MESES                                                               \
  "enero|febrero|marzo|abril|mayo|junio|julio|agosto|septiembre|setiembre|" \
  "octubre|noviembre|diciembre|january|february|march|april|may|june|"      \
  "july|august|september|october|november|december|janeiro|fevereiro|"     \
  "marco|maio|junho|julho|setembro|outubro|novembro|dezembro|janvier|"     \
  "fevrier|mars|avril|mai|juin|juillet|aout|septembre|octobre|decembre"
#define CALIFICATIVO                                                       \
  "de la manana|de la tarde|de la noche|de la madrugada|en punto|"         \
  "in the morning|in the afternoon|in the evening|at night|a\\.m\\.|"      \
  "p\\.m\\.|am|pm|da manha|da tarde|da noite|da madrugada|du matin|"       \
  "de l'apres-midi|du soir"

// Las partes de fecha y hora de `plegado`, marcando su sitio en `buscador`.
Partes BuscarPartes(Buscador& buscador) {
  Partes partes;
  std::vector<std::string> g;

  // «en 20 minutos», «dentro de una hora y media», «in 2 days».
  static const re2::RE2& kDentroDe = *new re2::RE2(
      "\\b(?:en|dentro de|in|em|daqui a|dans)\\s+"
      "(\\d+|un|una|uno|a|an|one|um|uma|une|dos|two|dois|duas|deux|tres|three|"
      "trois|cuatro|four|quatro|quatre|cinco|five|cinq|diez|ten|dez|dix|"
      "quince|fifteen|quinze|veinte|twenty|vinte|vingt|treinta|thirty|trinta|"
      "trente|media|half an?|meia|une demi-?)\\s*"
      "(minutos?|mins?|minutes?|horas?|hours?|hrs?|heures?|h|dias?|days?|"
      "jours?|semanas?|weeks?|semaines?)"
      "(\\s+(?:y media|and a half|e meia|et demie))?\\b");
  if (buscador.Buscar(kDentroDe, &g)) {
    const std::string& cuanto = g[1];
    const std::string& unidad = g[2];
    const bool media = cuanto == "media" || cuanto.starts_with("half") ||
                       cuanto == "meia" || cuanto.starts_with("une demi");
    const int n = media ? 0 : Numero(cuanto);
    base::TimeDelta delta;
    if (unidad.starts_with("min")) {
      delta = base::Minutes(n);
    } else if (unidad.starts_with("h")) {
      delta = media ? base::Minutes(30) : base::Hours(n);
      if (!g[3].empty()) {
        delta += base::Minutes(30);
      }
    } else if (unidad.starts_with("d") || unidad.starts_with("j")) {
      delta = base::Days(n);
    } else {
      delta = base::Days(7 * n);
    }
    if (delta.is_positive()) {
      partes.dentro_de = delta;
    }
  }

  // La hora: «a las 17:30», «a las 5 y media de la tarde», «at 5pm», «17h».
  static const re2::RE2& kHoraConMinutos = *new re2::RE2(
      "\\b(?:a las|a la|sobre las|hacia las|at|around|as|a|vers|para las)?"
      "\\s*(\\d{1,2})[:.h](\\d{2})\\b");
  static const re2::RE2& kHoraDicha = *new re2::RE2(
      "\\b(?:a las|a la|sobre las|hacia las|para las|at|around)\\s+"
      "(\\d{1,2})\\b(?:\\s*(y media|y cuarto|menos cuarto|e meia|et demie|"
      "et quart|moins le quart))?");
  static const re2::RE2& kHoraConMarca = *new re2::RE2(
      "\\b(?:at\\s+|a\\s+|as\\s+|vers\\s+)?(\\d{1,2})\\s*(am|pm|a\\.m\\.|"
      "p\\.m\\.|h)(?:\\b|$)");
  static const re2::RE2& kCalificativo = *new re2::RE2("\\s*(" CALIFICATIVO ")\\b");
  if (buscador.Buscar(kHoraConMinutos, &g)) {
    partes.hora = Numero(g[1]);
    partes.minuto = Numero(g[2]);
  } else if (buscador.Buscar(kHoraDicha, &g)) {
    partes.hora = Numero(g[1]);
    if (g[2] == "y media" || g[2] == "e meia" || g[2] == "et demie") {
      partes.minuto = 30;
    } else if (g[2] == "y cuarto" || g[2] == "et quart") {
      partes.minuto = 15;
    } else if (!g[2].empty()) {
      partes.minuto = 45;
      partes.hora = *partes.hora - 1;
    }
  } else if (buscador.Buscar(kHoraConMarca, &g)) {
    partes.hora = Numero(g[1]);
    if (g[2] != "h") {
      partes.manana = g[2].starts_with("a");
    }
  }
  if (partes.hora && !partes.manana) {
    std::vector<std::string> c;
    if (buscador.Siguiente(kCalificativo, &c)) {
      partes.manana = EsManana(c[1]);
    }
  }
  if (partes.hora && (*partes.hora > 23 || partes.minuto > 59)) {
    partes.hora.reset();
  }

  static const re2::RE2& kMediodia = *new re2::RE2(
      "\\b(?:a mediodia|al mediodia|at noon|ao meio-dia|a midi)\\b");
  static const re2::RE2& kMedianoche = *new re2::RE2(
      "\\b(?:a medianoche|at midnight|a meia-noite|a minuit)\\b");
  if (!partes.hora && buscador.Buscar(kMediodia, &g)) {
    partes.hora = 12;
    partes.manana = false;
  } else if (!partes.hora && buscador.Buscar(kMedianoche, &g)) {
    partes.hora = 0;
    partes.manana = true;
    partes.dias = 1;
  }

  // Partes del día: «esta tarde», «tonight», «por la mañana».
  static const re2::RE2& kEsta = *new re2::RE2(
      "\\b(esta manana|esta tarde|esta noche|this morning|this afternoon|"
      "this evening|tonight|esta noite|ce matin|cet apres-midi|ce soir)\\b");
  static const re2::RE2& kPor = *new re2::RE2(
      "\\b(por la manana|por la tarde|por la noche|in the morning|"
      "in the afternoon|in the evening|de manha|a tarde|a noite|le matin|"
      "l'apres-midi|le soir)\\b");
  const auto parte = [](const std::string& texto) {
    if (texto.find("man") != std::string::npos ||
        texto.find("morning") != std::string::npos ||
        texto.find("matin") != std::string::npos) {
      return 9;
    }
    if (texto.find("noche") != std::string::npos ||
        texto.find("night") != std::string::npos ||
        texto.find("noite") != std::string::npos ||
        texto.find("soir") != std::string::npos ||
        texto.find("evening") != std::string::npos) {
      return 21;
    }
    return 17;
  };
  if (buscador.Buscar(kEsta, &g)) {
    partes.dias = 0;
    partes.parte_del_dia = parte(g[1]);
  }
  if (buscador.Buscar(kPor, &g)) {
    partes.parte_del_dia = parte(g[1]);
  }

  // El día.
  static const re2::RE2& kPasadoManana = *new re2::RE2(
      "\\b(?:pasado manana|depois de amanha|apres-demain|"
      "the day after tomorrow)\\b");
  static const re2::RE2& kManana = *new re2::RE2("\\b(?:manana|tomorrow|amanha|demain)\\b");
  static const re2::RE2& kHoy = *new re2::RE2("\\b(?:hoy|today|hoje|aujourd'hui)\\b");
  static const re2::RE2& kSemanaQueViene = *new re2::RE2(
      "\\b(?:la semana que viene|la proxima semana|next week|"
      "na semana que vem|na proxima semana|semana que vem|"
      "la semaine prochaine)\\b");
  static const re2::RE2& kDiaSemana = *new re2::RE2(
      "\\b(?:el\\s+|on\\s+|la\\s+|na\\s+|no\\s+|le\\s+)?"
      "(?:proximo\\s+|este\\s+|next\\s+|this\\s+|proxima\\s+|esta\\s+)?"
      "(" DIAS_SEMANA ")(?:\\s+(?:que viene|prochain))?\\b");
  static const re2::RE2& kFechaDiaMes = *new re2::RE2(
      "\\b(?:el\\s+(?:dia\\s+)?|on\\s+(?:the\\s+)?|le\\s+|dia\\s+|no dia\\s+)?"
      "(\\d{1,2})(?:st|nd|rd|th|er)?\\s+(?:de\\s+|of\\s+)?(" MESES
      ")(?:\\s+(?:de\\s+)?(\\d{4}))?\\b");
  static const re2::RE2& kFechaMesDia = *new re2::RE2(
      "\\b(?:on\\s+)?(" MESES
      ")\\s+(\\d{1,2})(?:st|nd|rd|th)?(?:,?\\s+(\\d{4}))?\\b");
  static const re2::RE2& kFechaNumeros = *new re2::RE2(
      "\\b(?:el\\s+(?:dia\\s+)?|on\\s+|le\\s+|dia\\s+)?(\\d{1,2})/(\\d{1,2})"
      "(?:/(\\d{2,4}))?\\b");
  if (buscador.Buscar(kPasadoManana, &g)) {
    partes.dias = 2;
  } else if (buscador.Buscar(kManana, &g)) {
    partes.dias = 1;
  } else if (buscador.Buscar(kHoy, &g)) {
    partes.dias = 0;
  }
  if (buscador.Buscar(kSemanaQueViene, &g)) {
    partes.semana_que_viene = true;
  } else if (buscador.Buscar(kDiaSemana, &g)) {
    const int dia = DiaSemana(g[1]);
    if (dia >= 0) {
      partes.dia_semana = dia;
    }
  }
  if (buscador.Buscar(kFechaDiaMes, &g)) {
    partes.fecha = {{Numero(g[1]), Mes(g[2]), Numero(g[3])}};
  } else if (buscador.Buscar(kFechaMesDia, &g)) {
    partes.fecha = {{Numero(g[2]), Mes(g[1]), Numero(g[3])}};
  } else if (buscador.Buscar(kFechaNumeros, &g)) {
    int ano = Numero(g[3]);
    if (ano > 0 && ano < 100) {
      ano += 2000;
    }
    partes.fecha = {{Numero(g[1]), Numero(g[2]), ano}};
  }
  if (partes.fecha) {
    const auto& [d, m, a] = *partes.fecha;
    if (d < 1 || d > 31 || m < 1 || m > 12) {
      partes.fecha.reset();
    }
  }
  return partes;
}

}  // namespace

std::optional<base::Time> Dia(base::Time t, int dias, int hora, int minuto) {
  base::Time::Exploded e;
  (t + base::Days(dias)).LocalExplode(&e);
  e.hour = hora;
  e.minute = minuto;
  e.second = 0;
  e.millisecond = 0;
  base::Time resultado;
  if (!base::Time::FromLocalExploded(e, &resultado)) {
    return std::nullopt;
  }
  return resultado;
}

namespace {

// Hora de 24 a partir de lo dicho. Sin decir mañana o tarde, de 1 a 7 es por
// la tarde: nadie se pone un recordatorio a las 5 de la madrugada.
int Hora24(int hora, std::optional<bool> manana) {
  if (manana.has_value()) {
    if (*manana) {
      return hora == 12 ? 0 : hora;
    }
    return hora < 12 ? hora + 12 : hora;
  }
  return (hora >= 1 && hora <= 7) ? hora + 12 : hora;
}

std::optional<base::Time> Calcular(const Partes& partes, base::Time ahora) {
  if (partes.dentro_de) {
    return ahora + *partes.dentro_de;
  }
  base::Time::Exploded hoy;
  ahora.LocalExplode(&hoy);

  std::optional<int> dias = partes.dias;
  if (partes.fecha) {
    auto [d, m, a] = *partes.fecha;
    base::Time::Exploded e = hoy;
    e.year = a > 0 ? a : hoy.year;
    e.month = m;
    e.day_of_month = d;
    e.hour = 12;
    e.minute = 0;
    e.second = 0;
    e.millisecond = 0;
    base::Time dia;
    if (!base::Time::FromLocalExploded(e, &dia)) {
      return std::nullopt;
    }
    if (a == 0 && (dia - ahora) < base::Hours(-12)) {
      ++e.year;
      if (!base::Time::FromLocalExploded(e, &dia)) {
        return std::nullopt;
      }
    }
    dias = static_cast<int>(
        ((dia - base::Hours(12)) - *Dia(ahora, 0, 0, 0)).InDaysFloored());
  } else if (partes.semana_que_viene) {
    // El lunes que viene.
    dias = (8 - hoy.day_of_week) % 7;
    if (*dias == 0) {
      dias = 7;
    }
  } else if (partes.dia_semana) {
    int faltan = (*partes.dia_semana - hoy.day_of_week + 7) % 7;
    if (faltan == 0) {
      faltan = 7;
    }
    dias = faltan;
  }

  if (partes.hora) {
    if (dias) {
      return Dia(ahora, *dias, Hora24(*partes.hora, partes.manana),
                 partes.minuto);
    }
    // Solo la hora: la próxima vez que llegue.
    std::vector<int> horas;
    if (partes.manana.has_value()) {
      horas.push_back(Hora24(*partes.hora, partes.manana));
    } else if (*partes.hora >= 1 && *partes.hora <= 7) {
      horas.push_back(*partes.hora + 12);
    } else {
      horas.push_back(*partes.hora);
      if (*partes.hora >= 8 && *partes.hora <= 11) {
        horas.push_back(*partes.hora + 12);
      }
    }
    for (int h : horas) {
      std::optional<base::Time> t = Dia(ahora, 0, h, partes.minuto);
      if (t && *t > ahora) {
        return t;
      }
    }
    return Dia(ahora, 1, horas.front(), partes.minuto);
  }
  if (partes.parte_del_dia) {
    return Dia(ahora, dias.value_or(0), *partes.parte_del_dia, 0);
  }
  if (dias) {
    return Dia(ahora, *dias, kHoraPorDefecto, 0);
  }
  return std::nullopt;
}

// Quita del principio y del final las palabras que unían el recordatorio con
// la fecha: «que», «de», «to», «a las»…
std::u16string Limpiar(std::u16string texto) {
  static const re2::RE2& kInicio = *new re2::RE2(
      "^(?:\\s|[:,.;\\-]|que\\b|de\\b|to\\b|para\\b|that\\b|about\\b|sobre\\b|"
      "pour\\b|de que\\b|me\\b)+");
  static const re2::RE2& kFinal = *new re2::RE2(
      "(?:\\s|[:,.;\\-]|\\ba las\\b|\\ba la\\b|\\bel\\b|\\bon\\b|\\bat\\b|"
      "\\by\\b|\\band\\b|\\be\\b|\\bet\\b|\\bpara\\b|\\bpor\\b|\\bel dia\\b)+$");
  for (int vuelta = 0; vuelta < 3; ++vuelta) {
    const std::string plegado = Plegar(texto);
    std::string_view resto(plegado);
    size_t quitar_delante = 0;
    if (re2::RE2::Consume(&resto, kInicio)) {
      quitar_delante = plegado.size() - resto.size();
    }
    std::string_view todo(plegado);
    std::vector<std::string_view> grupos(1);
    size_t quitar_detras = 0;
    if (kFinal.Match(todo, quitar_delante, todo.size(), re2::RE2::UNANCHORED,
                     grupos.data(), 1)) {
      quitar_detras = grupos[0].size();
    }
    if (quitar_delante == 0 && quitar_detras == 0) {
      break;
    }
    if (quitar_delante + quitar_detras >= texto.size()) {
      return std::u16string();
    }
    texto = texto.substr(quitar_delante,
                         texto.size() - quitar_delante - quitar_detras);
  }
  return std::u16string(base::TrimWhitespace(texto, base::TRIM_ALL));
}

}  // namespace

std::optional<Interpretado> Interpretar(std::u16string_view texto,
                                        base::Time ahora) {
  const std::string plegado = Plegar(texto);
  static const re2::RE2& kPedir = *new re2::RE2(
      "^\\s*(?:recuerdame|recordarme|recuerda|recordatorio|recordar|"
      "remind me|reminder|lembra-me|lembre-me|me lembre|lembrete|"
      "rappelle-moi|rappel)\\b[:,]?");
  std::string_view resto(plegado);
  if (!re2::RE2::Consume(&resto, kPedir)) {
    return std::nullopt;
  }
  const size_t inicio = plegado.size() - resto.size();
  // Se busca en lo que va detrás de la palabra de pedir.
  Buscador buscador(std::string(inicio, ' ') + std::string(resto));
  Interpretado resultado;
  static const re2::RE2& kPestana = *new re2::RE2(
      "\\b(?:esta pestana|this tab|esta aba|esta guia|cet onglet)\\b");
  std::vector<std::string> g;
  resultado.pestana = buscador.Buscar(kPestana, &g);
  const Partes partes = BuscarPartes(buscador);
  resultado.cuando = Calcular(partes, ahora);

  std::u16string que;
  const std::vector<bool>& usado = buscador.usado();
  for (size_t i = inicio; i < texto.size(); ++i) {
    que.push_back(usado[i] ? u' ' : texto[i]);
  }
  resultado.que = Limpiar(base::CollapseWhitespace(que, true));
  return resultado;
}

std::optional<base::Time> Cuando(std::u16string_view texto, base::Time ahora) {
  Buscador buscador(Plegar(texto));
  return Calcular(BuscarPartes(buscador), ahora);
}

}  // namespace rumba::recordatorios
