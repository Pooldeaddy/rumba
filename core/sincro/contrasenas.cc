#include "rumba/sincro/contrasenas.h"

#include <string>
#include <utility>

#include "base/json/json_reader.h"
#include "base/json/json_writer.h"
#include "base/location.h"
#include "base/strings/string_number_conversions.h"
#include "base/strings/string_util.h"
#include "base/strings/utf_string_conversions.h"
#include "base/values.h"
#include "chrome/browser/password_manager/factories/profile_password_store_factory.h"
#include "chrome/browser/profiles/profile.h"
#include "components/keyed_service/core/service_access_type.h"
#include "components/password_manager/core/browser/password_form.h"
#include "components/password_manager/core/browser/password_store/stored_credential.h"
#include "components/password_manager/core/browser/password_string.h"
#include "crypto/hash.h"
#include "url/gurl.h"

namespace rumba::sincro {
namespace {

using password_manager::PasswordForm;
using password_manager::StoredCredential;

std::string IdDe(const StoredCredential& c) {
  // La clave única de Chromium (StoredCredentialUniqueKey).
  const std::string clave = base::JoinString(
      {c.signon_realm, c.url.spec(), base::UTF16ToUTF8(c.username_element),
       base::UTF16ToUTF8(c.username_value),
       base::UTF16ToUTF8(c.password_element)},
      "\n");
  return base::HexEncodeLower(crypto::hash::Sha256(base::as_byte_span(clave)));
}

std::string ValorDe(const StoredCredential& c) {
  base::DictValue valor;
  valor.Set("r", c.signon_realm);
  valor.Set("o", c.url.spec());
  valor.Set("a", c.action.spec());
  valor.Set("ue", base::UTF16ToUTF8(c.username_element));
  valor.Set("u", base::UTF16ToUTF8(c.username_value));
  valor.Set("pe", base::UTF16ToUTF8(c.password_element));
  valor.Set("p", base::UTF16ToUTF8(c.password_value.value()));
  valor.Set("s", static_cast<int>(c.scheme));
  valor.Set("n", base::UTF16ToUTF8(c.GetPasswordNote()));
  std::string texto;
  base::JSONWriter::Write(valor, &texto);
  return texto;
}

std::optional<StoredCredential> DeValor(const std::string& texto) {
  std::optional<base::DictValue> valor =
      base::JSONReader::ReadDict(texto, base::JSON_PARSE_RFC);
  if (!valor) {
    return std::nullopt;
  }
  auto cadena = [&](const char* clave) {
    const std::string* s = valor->FindString(clave);
    return s ? *s : std::string();
  };
  StoredCredential c;
  c.signon_realm = cadena("r");
  c.url = GURL(cadena("o"));
  c.action = GURL(cadena("a"));
  c.username_element = base::UTF8ToUTF16(cadena("ue"));
  c.username_value = base::UTF8ToUTF16(cadena("u"));
  c.password_element = base::UTF8ToUTF16(cadena("pe"));
  c.password_value =
      password_manager::PasswordString(base::UTF8ToUTF16(cadena("p")));
  const int esquema = valor->FindInt("s").value_or(0);
  if (esquema < 0 || esquema > static_cast<int>(PasswordForm::Scheme::kMaxValue)) {
    return std::nullopt;
  }
  c.scheme = static_cast<PasswordForm::Scheme>(esquema);
  if (!c.url.is_valid() || c.signon_realm.empty() ||
      !(c.url.SchemeIsHTTPOrHTTPS() || c.url.SchemeIs("android"))) {
    return std::nullopt;
  }
  if (const std::string nota = cadena("n"); !nota.empty()) {
    c.SetPasswordNote(base::UTF8ToUTF16(nota));
  }
  c.date_created = base::Time::Now();
  c.in_store = PasswordForm::Store::kProfileStore;
  return c;
}

}  // namespace

Contrasenas::Contrasenas(Profile* perfil)
    : almacen_(ProfilePasswordStoreFactory::GetForProfile(
          perfil,
          ServiceAccessType::EXPLICIT_ACCESS)) {
  if (!almacen_) {
    return;
  }
  almacen_->AddObserver(this);
  Leer();
}

Contrasenas::~Contrasenas() {
  if (almacen_) {
    almacen_->RemoveObserver(this);
  }
}

void Contrasenas::Leer() {
  almacen_->GetAutofillableLogins(weak_factory_.GetWeakPtr());
}

void Contrasenas::OnGetPasswordStoreResultsOrErrorFrom(
    password_manager::PasswordStoreInterface* store,
    base::expected<std::vector<StoredCredential>,
                   password_manager::PasswordStoreBackendError> resultados) {
  if (!resultados.has_value()) {
    return;  // Sin leer, no se manda nada: no se borra nada en los demás.
  }
  conocidas_.clear();
  for (const StoredCredential& c : *resultados) {
    // Ni las de «nunca guardar» ni las de inicio con otra cuenta.
    if (c.blocked_by_user || c.federation_origin.IsValid()) {
      continue;
    }
    conocidas_[IdDe(c)] = ValorDe(c);
  }
  listas_ = true;
}

void Contrasenas::OnLoginsChanged(
    password_manager::PasswordStoreInterface* store,
    const password_manager::PasswordStoreChangeList& cambios) {
  Leer();
}

void Contrasenas::OnLoginsRetained(
    password_manager::PasswordStoreInterface* store,
    const std::vector<StoredCredential>& retenidas) {
  Leer();
}

void Contrasenas::Hacer(lateral::Foto& foto) const {
  for (const auto& [id, valor] : conocidas_) {
    foto[{kTipo, id}] = valor;
  }
}

void Contrasenas::Aplicar(const std::vector<Registro>& registros) {
  if (!almacen_ || !listas_) {
    return;
  }
  for (const Registro& registro : registros) {
    if (registro.tipo != kTipo) {
      continue;
    }
    const auto conocida = conocidas_.find(registro.id);
    if (registro.borrado()) {
      if (conocida == conocidas_.end()) {
        continue;
      }
      if (std::optional<StoredCredential> c = DeValor(conocida->second)) {
        almacen_->RemoveLogin(FROM_HERE, *c);
      }
      continue;
    }
    if (conocida != conocidas_.end() && conocida->second == *registro.valor) {
      continue;
    }
    std::optional<StoredCredential> c = DeValor(*registro.valor);
    // El identificador tiene que ser el de su clave: así no se cuela otra.
    if (!c || IdDe(*c) != registro.id) {
      continue;
    }
    if (conocida != conocidas_.end()) {
      almacen_->UpdateLogin(std::move(*c));
    } else {
      almacen_->AddLogin(std::move(*c));
    }
  }
}

}  // namespace rumba::sincro
