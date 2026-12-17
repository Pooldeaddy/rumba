// Sincronización de las contraseñas guardadas del perfil: un registro (tipo
// "contrasena") por cada una, con su clave única de Chromium (web, campo y
// usuario) resumida como identificador. Viajan cifradas como todo lo demás
// y en disco van cifradas con el cifrado del sistema (servicio.cc).

#ifndef RUMBA_SINCRO_CONTRASENAS_H_
#define RUMBA_SINCRO_CONTRASENAS_H_

#include <map>
#include <string>
#include <vector>

#include "base/functional/callback.h"
#include "base/memory/raw_ptr.h"
#include "base/memory/scoped_refptr.h"
#include "base/memory/weak_ptr.h"
#include "components/password_manager/core/browser/password_store/password_store_consumer.h"
#include "components/password_manager/core/browser/password_store/password_store_interface.h"
#include "rumba/sincro/almacen.h"
#include "rumba/sincro/lateral.h"

class Profile;

namespace rumba::sincro {

class Contrasenas : public password_manager::PasswordStoreConsumer,
                    public password_manager::PasswordStoreInterface::Observer {
 public:
  static constexpr char kTipo[] = "contrasena";

  explicit Contrasenas(Profile* perfil);
  Contrasenas(const Contrasenas&) = delete;
  Contrasenas& operator=(const Contrasenas&) = delete;
  ~Contrasenas() override;

  // Si ya se han leído las del perfil. Mientras no, no se mira nada.
  bool Listas() const { return listas_; }

  // Añade a `foto` un registro por contraseña.
  void Hacer(lateral::Foto& foto) const;

  // Añade, cambia o quita las que llegan de otros dispositivos.
  void Aplicar(const std::vector<Registro>& registros);

  // password_manager::PasswordStoreConsumer:
  void OnGetPasswordStoreResultsOrErrorFrom(
      password_manager::PasswordStoreInterface* store,
      base::expected<std::vector<password_manager::StoredCredential>,
                     password_manager::PasswordStoreBackendError>
          resultados) override;

  // password_manager::PasswordStoreInterface::Observer:
  void OnLoginsChanged(
      password_manager::PasswordStoreInterface* store,
      const password_manager::PasswordStoreChangeList& cambios) override;
  void OnLoginsRetained(
      password_manager::PasswordStoreInterface* store,
      const std::vector<password_manager::StoredCredential>& retenidas)
      override;

 private:
  void Leer();

  scoped_refptr<password_manager::PasswordStoreInterface> almacen_;
  bool listas_ = false;
  // Identificador → valor (texto JSON), de las que hay en el perfil.
  std::map<std::string, std::string> conocidas_;
  base::WeakPtrFactory<Contrasenas> weak_factory_{this};
};

}  // namespace rumba::sincro

#endif  // RUMBA_SINCRO_CONTRASENAS_H_
