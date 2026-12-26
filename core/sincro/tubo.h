// La conexión con el relevo de la sincronización: un WebSocket abierto desde
// el navegador (no desde una página), sin cookies, que entrega mensajes
// enteros. Adaptado de device/fido/cable/websocket_adapter.cc. Ver
// docs/sincronizacion.md.

#ifndef RUMBA_SINCRO_TUBO_H_
#define RUMBA_SINCRO_TUBO_H_

#include <optional>
#include <string>
#include <vector>

#include "base/containers/circular_deque.h"
#include "base/containers/span.h"
#include "base/functional/callback.h"
#include "base/sequence_checker.h"
#include "mojo/public/cpp/bindings/receiver.h"
#include "mojo/public/cpp/bindings/remote.h"
#include "mojo/public/cpp/system/simple_watcher.h"
#include "services/network/public/mojom/websocket.mojom.h"
#include "url/gurl.h"

namespace network::mojom {
class NetworkContext;
}

namespace rumba::sincro {

class Tubo : public network::mojom::WebSocketHandshakeClient,
             public network::mojom::WebSocketClient {
 public:
  // Se llama al abrirse (true) o si no se pudo abrir (false).
  using AlAbrir = base::OnceCallback<void(bool)>;
  // Cada mensaje que llega: `texto` dice si era de texto (avisos del relevo)
  // o binario (lo que mandan los otros dispositivos).
  using AlRecibir =
      base::RepeatingCallback<void(bool texto, std::vector<uint8_t> datos)>;
  // La conexión se ha cerrado (después de abrirse).
  using AlCerrar = base::OnceClosure;

  Tubo(AlAbrir al_abrir, AlRecibir al_recibir, AlCerrar al_cerrar);
  Tubo(const Tubo&) = delete;
  Tubo& operator=(const Tubo&) = delete;
  ~Tubo() override;

  void Abrir(network::mojom::NetworkContext* red, const GURL& direccion);

  // Manda un mensaje binario, detrás de los que aún no hayan salido. False si
  // no está abierto o es demasiado grande.
  bool Mandar(base::span<const uint8_t> datos);

  // network::mojom::WebSocketHandshakeClient:
  void OnOpeningHandshakeStarted(
      network::mojom::WebSocketHandshakeRequestPtr request) override;
  void OnFailure(const std::string& message,
                 int net_error,
                 int response_code) override;
  void OnConnectionEstablished(
      mojo::PendingRemote<network::mojom::WebSocket> socket,
      mojo::PendingReceiver<network::mojom::WebSocketClient> client_receiver,
      network::mojom::WebSocketHandshakeResponsePtr response,
      mojo::ScopedDataPipeConsumerHandle readable,
      mojo::ScopedDataPipeProducerHandle writable) override;

  // network::mojom::WebSocketClient:
  void OnDataFrame(bool finish,
                   network::mojom::WebSocketMessageType type,
                   uint64_t data_len) override;
  void OnDropChannel(bool was_clean,
                     uint16_t code,
                     const std::string& reason) override;
  void OnClosingHandshake() override;

 private:
  void AlDesconectarse();
  void AlPoderLeer(MojoResult result, const mojo::HandleSignalsState& state);
  // Escribe lo que quepa de `por_mandar_`; el resto, cuando haya sitio.
  void Escribir();
  void Cerrar();
  void Entregar();

  bool abierto_ = false;
  bool cerrado_ = false;
  std::vector<uint8_t> pendiente_;
  size_t leidos_ = 0;
  bool pendiente_completo_ = false;
  bool pendiente_texto_ = false;

  AlAbrir al_abrir_;
  AlRecibir al_recibir_;
  AlCerrar al_cerrar_;
  mojo::Receiver<network::mojom::WebSocketHandshakeClient> receptor_saludo_{
      this};
  mojo::Receiver<network::mojom::WebSocketClient> receptor_{this};
  mojo::Remote<network::mojom::WebSocket> socket_;
  mojo::ScopedDataPipeConsumerHandle lectura_;
  mojo::SimpleWatcher vigia_lectura_;
  mojo::ScopedDataPipeProducerHandle escritura_;
  mojo::SimpleWatcher vigia_escritura_;
  base::circular_deque<std::vector<uint8_t>> por_mandar_;
  size_t escritos_ = 0;  // Del primero.
  SEQUENCE_CHECKER(sequence_checker_);
};

}  // namespace rumba::sincro

#endif  // RUMBA_SINCRO_TUBO_H_
