#include "rumba/concentracion/concentracion.h"

#include "base/strings/stringprintf.h"
#include "base/strings/utf_string_conversions.h"
#include "base/values.h"
#include "components/prefs/pref_registry_simple.h"
#include "components/prefs/pref_service.h"

namespace rumba::concentracion {
namespace {

// Las que más distraen: redes, vídeo, foros y periódicos.
constexpr const char* kPorDefecto[] = {
    "x.com",          "twitter.com",      "facebook.com",
    "instagram.com",  "tiktok.com",       "reddit.com",
    "youtube.com",    "twitch.tv",        "linkedin.com",
    "pinterest.com",  "threads.net",      "bsky.app",
    "netflix.com",    "primevideo.com",   "disneyplus.com",
    "max.com",        "forocoches.com",   "meneame.net",
    "elpais.com",     "elmundo.es",       "abc.es",
    "lavanguardia.com", "20minutos.es",   "eldiario.es",
    "elconfidencial.com", "marca.com",    "as.com",
    "mundodeportivo.com", "sport.es",     "rtve.es",
    "xataka.com",     "cnn.com",          "bbc.com",
    "bbc.co.uk",      "theguardian.com",  "nytimes.com",
    "news.ycombinator.com",
};

}  // namespace

void Registrar(PrefRegistrySimple* registro) {
  base::ListValue webs;
  for (const char* web : kPorDefecto) {
    webs.Append(web);
  }
  registro->RegisterListPref(kPrefWebs, std::move(webs));
  registro->RegisterTimePref(kPrefFin, base::Time());
  registro->RegisterBooleanPref(kPrefOculto, false);
}

bool AlAbrirVentana(PrefService* prefs) {
  static bool primera = true;
  if (!primera || !prefs->FindPreference(kPrefFin)) {
    return false;
  }
  primera = false;
  const bool oculto = prefs->GetBoolean(kPrefOculto);
  prefs->ClearPref(kPrefFin);
  prefs->ClearPref(kPrefOculto);
  return oculto;
}

void Empezar(PrefService* prefs, base::TimeDelta duracion) {
  prefs->SetTime(kPrefFin, base::Time::Now() + duracion);
}

void Terminar(PrefService* prefs) {
  prefs->ClearPref(kPrefFin);
}

bool Activa(const PrefService* prefs) {
  return base::Time::Now() < prefs->GetTime(kPrefFin);
}

base::TimeDelta Quedan(const PrefService* prefs) {
  return Activa(prefs) ? prefs->GetTime(kPrefFin) - base::Time::Now()
                       : base::TimeDelta();
}

std::u16string TextoQuedan(const PrefService* prefs) {
  const int64_t segundos =
      (Quedan(prefs) + base::Milliseconds(999)).InSeconds();
  return base::UTF8ToUTF16(base::StringPrintf(
      "%d:%02d", static_cast<int>(segundos / 60),
      static_cast<int>(segundos % 60)));
}

}  // namespace rumba::concentracion
