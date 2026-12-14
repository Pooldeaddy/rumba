#include "rumba/importar_arc/aviso.h"

#include "base/containers/flat_set.h"
#include "base/no_destructor.h"

namespace rumba::importar_arc {
namespace {

base::flat_set<const void*>& Peticiones() {
  static base::NoDestructor<base::flat_set<const void*>> peticiones;
  return *peticiones;
}

base::RepeatingClosureList& Avisos() {
  static base::NoDestructor<base::RepeatingClosureList> avisos;
  return *avisos;
}

}  // namespace

void Pedir(const void* perfil) {
  Peticiones().insert(perfil);
  Avisos().Notify();
}

bool Tomar(const void* perfil) {
  return Peticiones().erase(perfil) > 0;
}

base::CallbackListSubscription AlPedir(base::RepeatingClosure aviso) {
  return Avisos().Add(std::move(aviso));
}

}  // namespace rumba::importar_arc
