#include "rumba/descargas/preferencias.h"

#include "components/prefs/pref_registry_simple.h"

namespace rumba::descargas {

void Registrar(PrefRegistrySimple* registro) {
  registro->RegisterBooleanPref(kPrefRenombrar, true);
}

}  // namespace rumba::descargas
