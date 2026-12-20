#include "rumba/atajos/atajos.h"

#include "base/values.h"
#include "components/prefs/pref_registry_simple.h"
#include "components/prefs/pref_service.h"
#include "components/prefs/scoped_user_pref_update.h"

namespace rumba::atajos {

void Registrar(PrefRegistrySimple* registro) {
  registro->RegisterListPref(kPref);
  registro->RegisterListPref(kPrefAcciones);
}

std::vector<Atajo> Leer(const PrefService* prefs) {
  std::vector<Atajo> atajos;
  for (const base::Value& v : prefs->GetList(kPref)) {
    const base::DictValue* d = v.GetIfDict();
    if (!d) {
      continue;
    }
    const std::optional<int> c = d->FindInt("c");
    const std::optional<int> k = d->FindInt("k");
    const std::optional<int> m = d->FindInt("m");
    if (c && k && m && Valida(*k, *m)) {
      atajos.push_back({*c, *k, *m});
    }
  }
  return atajos;
}

std::optional<int> Buscar(const PrefService* prefs, int tecla, int mods) {
  for (const Atajo& a : Leer(prefs)) {
    if (a.tecla == tecla && a.mods == mods) {
      return a.comando;
    }
  }
  return std::nullopt;
}

bool Valida(int tecla, int mods) {
  const bool tecla_f = tecla >= 0x70 && tecla <= 0x87;  // F1–F24
  const bool modificador = tecla == 0x10 || tecla == 0x11 || tecla == 0x12;
  return tecla > 0 && tecla < 0x100 && !modificador &&
         (mods & ~(kCtrl | kMayus | kAlt)) == 0 &&
         (tecla_f || (mods & (kCtrl | kAlt)));
}

bool Poner(PrefService* prefs, int comando, int tecla, int mods) {
  if (!Valida(tecla, mods)) {
    return false;
  }
  ScopedListPrefUpdate lista(prefs, kPref);
  lista->EraseIf([&](const base::Value& v) {
    const base::DictValue* d = v.GetIfDict();
    return !d || d->FindInt("c") == comando ||
           (d->FindInt("k") == tecla && d->FindInt("m") == mods);
  });
  lista->Append(
      base::DictValue().Set("c", comando).Set("k", tecla).Set("m", mods));
  return true;
}

void Quitar(PrefService* prefs, int comando) {
  ScopedListPrefUpdate lista(prefs, kPref);
  lista->EraseIf([&](const base::Value& v) {
    const base::DictValue* d = v.GetIfDict();
    return !d || d->FindInt("c") == comando;
  });
}

}  // namespace rumba::atajos
