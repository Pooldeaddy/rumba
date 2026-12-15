#include "rumba/carpetas/datos_carpeta.h"

#include <optional>
#include <utility>

#include "base/json/json_reader.h"
#include "base/json/json_writer.h"
#include "base/no_destructor.h"
#include "base/strings/utf_string_conversions.h"
#include "base/uuid.h"
#include "base/values.h"
#include "content/public/browser/web_contents.h"
#include "content/public/browser/web_contents_user_data.h"

namespace rumba::carpetas {
namespace {

// El identificador de la carpeta, pegado a la pestaña.
class CarpetaDePestana
    : public content::WebContentsUserData<CarpetaDePestana> {
 public:
  ~CarpetaDePestana() override = default;

  std::string id;

 private:
  explicit CarpetaDePestana(content::WebContents* contenido)
      : content::WebContentsUserData<CarpetaDePestana>(*contenido) {}

  friend content::WebContentsUserData<CarpetaDePestana>;
  WEB_CONTENTS_USER_DATA_KEY_DECL();
};

WEB_CONTENTS_USER_DATA_KEY_IMPL(CarpetaDePestana);

// Nombre y estado de las carpetas que se han visto desde que se abrió Rumba.
// Manda sobre lo guardado en cada pestaña: al recuperar una pestaña cerrada
// antes de cambiar el nombre, vale el nuevo.
std::map<std::string, Carpeta>& Conocidas() {
  static base::NoDestructor<std::map<std::string, Carpeta>> conocidas;
  return *conocidas;
}

base::RepeatingClosureList& Avisos() {
  static base::NoDestructor<base::RepeatingClosureList> avisos;
  return *avisos;
}

}  // namespace

std::string IdDe(const content::WebContents* contenido) {
  if (!contenido) {
    return std::string();
  }
  const CarpetaDePestana* datos = CarpetaDePestana::FromWebContents(contenido);
  return datos ? datos->id : std::string();
}

void Asignar(content::WebContents* contenido, const std::string& id) {
  if (!contenido || IdDe(contenido) == id) {
    return;
  }
  if (id.empty()) {
    contenido->RemoveUserData(CarpetaDePestana::UserDataKey());
    return;
  }
  CarpetaDePestana::GetOrCreateForWebContents(contenido)->id = id;
}

Carpeta Buscar(const std::string& id) {
  const auto it = Conocidas().find(id);
  return it != Conocidas().end() ? it->second : Carpeta();
}

void Guardar(const std::string& id, const Carpeta& carpeta) {
  Conocidas()[id] = carpeta;
}

std::string Nueva(const Carpeta& carpeta) {
  const std::string id = base::Uuid::GenerateRandomV4().AsLowercaseString();
  Guardar(id, carpeta);
  return id;
}

std::string ParaSesion(const content::WebContents* contenido) {
  const std::string id = IdDe(contenido);
  if (id.empty()) {
    return std::string();
  }
  const Carpeta carpeta = Buscar(id);
  base::DictValue datos;
  datos.Set("id", id);
  datos.Set("nombre", base::UTF16ToUTF8(carpeta.nombre));
  datos.Set("plegada", carpeta.plegada);
  return base::WriteJson(datos).value_or(std::string());
}

void RestaurarDeSesion(content::WebContents* contenido,
                       const std::map<std::string, std::string>& datos) {
  const auto it = datos.find(kClaveSesion);
  if (it == datos.end() || it->second.empty()) {
    return;
  }
  const std::optional<base::DictValue> leido =
      base::JSONReader::ReadDict(it->second, base::JSON_PARSE_RFC);
  if (!leido) {
    return;
  }
  const std::string* id = leido->FindString("id");
  if (!id || id->empty()) {
    return;
  }
  const std::string* nombre = leido->FindString("nombre");
  Conocidas().try_emplace(
      *id, Carpeta{.nombre = nombre ? base::UTF8ToUTF16(*nombre)
                                    : std::u16string(),
                   .plegada = leido->FindBool("plegada").value_or(false)});
  Asignar(contenido, *id);
}

base::CallbackListSubscription AlCambiar(base::RepeatingClosure aviso) {
  return Avisos().Add(std::move(aviso));
}

void Avisar() {
  Avisos().Notify();
}

}  // namespace rumba::carpetas
