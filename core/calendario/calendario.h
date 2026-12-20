// Los calendarios del perfil: Rumba descarga cada poco el enlace privado
// (.ics) que la persona pega en la Biblioteca, sin cookies ni cuentas, y lo
// guarda solo en memoria. Lo usan la tarjeta de la próxima reunión del
// lateral y el calendario de la Biblioteca. Ver docs/calendario.md.

#ifndef RUMBA_CALENDARIO_CALENDARIO_H_
#define RUMBA_CALENDARIO_CALENDARIO_H_

#include <map>
#include <memory>
#include <optional>
#include <string>
#include <vector>

#include "base/callback_list.h"
#include "base/memory/raw_ptr.h"
#include "base/memory/weak_ptr.h"
#include "base/scoped_observation.h"
#include "base/time/time.h"
#include "base/timer/timer.h"
#include "chrome/browser/profiles/profile_observer.h"
#include "components/prefs/pref_change_registrar.h"
#include "rumba/calendario/ics.h"
#include "url/gurl.h"

class Profile;

namespace network {
class SimpleURLLoader;
}

namespace rumba::calendario {

class Calendarios : public ProfileObserver {
 public:
  // Nulo en incógnito.
  static Calendarios* De(Profile* perfil);

  explicit Calendarios(Profile* perfil);
  Calendarios(const Calendarios&) = delete;
  Calendarios& operator=(const Calendarios&) = delete;
  ~Calendarios() override;

  std::vector<Evento> Eventos(base::Time desde, base::Time hasta) const;

  // La reunión que toca ahora o la siguiente de las próximas `margen` (sin
  // las de todo el día), o nada.
  std::optional<Evento> Proxima(base::Time ahora,
                                base::TimeDelta margen) const;

  // Por qué no se pudo leer alguno, o vacío.
  const std::string& error() const { return error_; }
  bool hay_enlaces() const { return !textos_.empty() || !cargas_.empty(); }

  void Actualizar();
  base::CallbackListSubscription AlCambiar(base::RepeatingClosure aviso);

  // «webcal://…» pasa a https. Vacío si no vale.
  static GURL Normalizar(const std::string& enlace);

  // ProfileObserver:
  void OnProfileWillBeDestroyed(Profile* perfil) override;

 private:
  void AlDescargar(GURL url, std::optional<std::string> texto);

  raw_ptr<Profile> perfil_;
  PrefChangeRegistrar preferencias_;
  // Lo último descargado de cada enlace.
  std::map<GURL, std::string> textos_;
  std::map<GURL, std::unique_ptr<network::SimpleURLLoader>> cargas_;
  std::string error_;
  base::RepeatingTimer cada_;
  base::RepeatingClosureList avisos_;
  base::ScopedObservation<Profile, ProfileObserver> observacion_{this};
  base::WeakPtrFactory<Calendarios> weak_factory_{this};
};

}  // namespace rumba::calendario

#endif  // RUMBA_CALENDARIO_CALENDARIO_H_
