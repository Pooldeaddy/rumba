#include "rumba/asistente/preguntar.h"

#include <memory>
#include <utility>
#include <vector>

#include "base/functional/bind.h"
#include "base/json/json_reader.h"
#include "base/json/json_writer.h"
#include "base/memory/ref_counted.h"
#include "base/task/sequenced_task_runner.h"
#include "base/values.h"
#include "chrome/browser/profiles/profile.h"
#include "components/prefs/pref_service.h"
#include "content/public/browser/storage_partition.h"
#include "net/base/url_util.h"
#include "rumba/asistente/ajustes.h"
#include "rumba/asistente/conexion.h"
#include "rumba/asistente/ollama/ollama.h"
#include "services/network/public/cpp/shared_url_loader_factory.h"
#include "url/gurl.h"

namespace rumba::asistente {
namespace {

// El elegido si es de este equipo; si no, el primero que lo sea.
std::optional<Motor> MotorLocal(Profile* perfil) {
  if (!perfil || perfil->IsOffTheRecord()) {
    return std::nullopt;
  }
  PrefService* p = perfil->GetPrefs();
  auto vale = [](const Motor& m) {
    return !m.modelo.empty() && !Conexion::EsClaude(m.url) &&
           net::IsLocalhost(GURL(m.url));
  };
  if (auto elegido = MotorPorId(p, MotorElegido(p)); elegido && vale(*elegido)) {
    return elegido;
  }
  for (const Motor& m : Motores(p)) {
    if (vale(m)) {
      return m;
    }
  }
  return std::nullopt;
}

// Vive hasta que contesta.
class Pregunta : public base::RefCounted<Pregunta> {
 public:
  Pregunta(base::OnceCallback<void(Respuesta)> al_contestar)
      : al_contestar_(std::move(al_contestar)) {}

  void Empezar(scoped_refptr<network::SharedURLLoaderFactory> red,
               const Motor& motor,
               std::string cuerpo) {
    conexion_ = std::make_unique<Conexion>(
        std::move(red), motor.url, "/chat/completions", std::string(),
        std::move(cuerpo),
        base::BindRepeating(&Pregunta::Llega, base::WrapRefCounted(this)),
        base::BindOnce(&Pregunta::Acaba, base::WrapRefCounted(this)));
  }

 private:
  friend class base::RefCounted<Pregunta>;
  ~Pregunta() = default;

  void Llega(const std::string& lineas) { recibido_ += lineas; }

  void Acaba(int estado) {
    Respuesta respuesta;
    respuesta.fallo = Fallo::kSinRespuesta;
    if (estado == 200) {
      std::optional<base::Value> json = base::JSONReader::Read(
          recibido_, base::JSON_PARSE_CHROMIUM_EXTENSIONS);
      const base::DictValue* raiz = json ? json->GetIfDict() : nullptr;
      const base::ListValue* opciones =
          raiz ? raiz->FindList("choices") : nullptr;
      if (opciones && !opciones->empty() && (*opciones)[0].is_dict()) {
        if (const std::string* texto =
                (*opciones)[0].GetDict().FindStringByDottedPath(
                    "message.content")) {
          respuesta.fallo = Fallo::kNinguno;
          respuesta.texto = *texto;
        }
      }
    }
    // La conexión se borra después de avisar, no desde dentro de ella.
    base::SequencedTaskRunner::GetCurrentDefault()->DeleteSoon(
        FROM_HERE, std::move(conexion_));
    if (al_contestar_) {
      std::move(al_contestar_).Run(std::move(respuesta));
    }
  }

  base::OnceCallback<void(Respuesta)> al_contestar_;
  std::unique_ptr<Conexion> conexion_;
  std::string recibido_;
};

}  // namespace

bool HayModeloLocal(Profile* perfil) {
  return MotorLocal(perfil).has_value();
}

void Preguntar(Profile* perfil,
               const std::string& instrucciones,
               const std::string& pregunta,
               bool json,
               base::OnceCallback<void(Respuesta)> al_contestar) {
  const std::optional<Motor> motor = MotorLocal(perfil);
  if (!motor) {
    std::move(al_contestar).Run({Fallo::kSinModeloLocal, std::string()});
    return;
  }
  base::DictValue cuerpo;
  cuerpo.Set("model", motor->modelo);
  cuerpo.Set("stream", false);
  cuerpo.Set("temperature", 0.2);
  cuerpo.Set("messages",
             base::ListValue()
                 .Append(base::DictValue()
                             .Set("role", "system")
                             .Set("content", instrucciones))
                 .Append(base::DictValue()
                             .Set("role", "user")
                             .Set("content", pregunta)));
  if (json) {
    cuerpo.Set("response_format", base::DictValue().Set("type", "json_object"));
  }
  auto red = perfil->GetDefaultStoragePartition()
                 ->GetURLLoaderFactoryForBrowserProcess();
  auto pendiente = base::MakeRefCounted<Pregunta>(std::move(al_contestar));
  // Ollama solo está en marcha cuando hace falta.
  Ollama::Unico().Arrancar(
      motor->url,
      base::BindOnce(&Pregunta::Empezar, pendiente, std::move(red), *motor,
                     base::WriteJson(cuerpo).value_or(std::string())));
}

}  // namespace rumba::asistente
