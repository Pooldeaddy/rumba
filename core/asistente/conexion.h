// Conexión con el motor del asistente. Solo habla con la dirección que el
// usuario ha configurado, y solo cuando él pregunta algo.

#ifndef RUMBA_ASISTENTE_CONEXION_H_
#define RUMBA_ASISTENTE_CONEXION_H_

#include <memory>
#include <string>
#include <string_view>

#include "base/functional/callback.h"
#include "base/memory/raw_ptr.h"
#include "base/memory/scoped_refptr.h"
#include "base/memory/weak_ptr.h"
#include "services/network/public/cpp/simple_url_loader_stream_consumer.h"

namespace network {
class SharedURLLoaderFactory;
class SimpleURLLoader;
}  // namespace network

namespace rumba::asistente {

class Conexion : public network::SimpleURLLoaderStreamConsumer {
 public:
  // Líneas completas, para no partir ninguna letra por la mitad.
  using AlLlegar = base::RepeatingCallback<void(const std::string& lineas)>;
  // Código HTTP, o 0 si no se ha podido conectar.
  using AlAcabar = base::OnceCallback<void(int estado)>;

  // `base` y `clave` son los del motor; `ruta`, «/models» o la de conversar.
  // `cuerpo` vacío: GET. `larga`: puede durar horas y contestar sin límite
  // (descargar un modelo).
  Conexion(scoped_refptr<network::SharedURLLoaderFactory> red,
           const std::string& base,
           const std::string& ruta,
           const std::string& clave,
           std::string cuerpo,
           AlLlegar al_llegar,
           AlAcabar al_acabar,
           bool larga = false);
  Conexion(const Conexion&) = delete;
  Conexion& operator=(const Conexion&) = delete;
  ~Conexion() override;

  // Si es la API de Claude, que tiene su propio formato.
  static bool EsClaude(const std::string& base);

 private:
  // network::SimpleURLLoaderStreamConsumer:
  void OnDataReceived(std::string_view datos, base::OnceClosure seguir) override;
  void OnComplete(bool bien) override;
  void OnRetry(base::OnceClosure empezar) override;

  scoped_refptr<network::SharedURLLoaderFactory> red_;
  std::unique_ptr<network::SimpleURLLoader> cargador_;
  std::string pendiente_;
  const bool larga_;
  size_t recibido_ = 0;
  AlLlegar al_llegar_;
  AlAcabar al_acabar_;
};

}  // namespace rumba::asistente

#endif  // RUMBA_ASISTENTE_CONEXION_H_
