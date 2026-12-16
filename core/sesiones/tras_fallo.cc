#include "rumba/sesiones/tras_fallo.h"

#include "base/time/time.h"
#include "components/prefs/pref_registry_simple.h"
#include "components/prefs/pref_service.h"

namespace rumba::sesiones {

namespace {

// Cuándo se restauró por última vez sin preguntar.
constexpr char kUltima[] = "rumba.sesion.restaurada_tras_fallo";

// De Chromium: «Al abrir», y su valor «Continuar donde lo dejaste».
constexpr char kAlAbrir[] = "session.restore_on_startup";
constexpr int kContinuar = 1;

constexpr base::TimeDelta kMargen = base::Minutes(2);

}  // namespace

void RegistrarPreferenciasTrasFallo(PrefRegistrySimple* registro) {
  registro->RegisterTimePref(kUltima, base::Time());
}

bool RestaurarTrasFallo(PrefService* preferencias) {
  if (preferencias->GetInteger(kAlAbrir) != kContinuar) {
    return false;
  }
  const base::Time ahora = base::Time::Now();
  const base::Time ultima = preferencias->GetTime(kUltima);
  preferencias->SetTime(kUltima, ahora);
  // Ya: si el fallo se repite al restaurar, no daría tiempo después.
  preferencias->CommitPendingWrite();
  return ultima.is_null() || ahora < ultima || ahora - ultima > kMargen;
}

}  // namespace rumba::sesiones
