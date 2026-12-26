#include "rumba/sincro/tubo.h"

#include <limits>
#include <utility>

#include "base/functional/bind.h"
#include "base/functional/callback_helpers.h"
#include "net/base/isolation_info.h"
#include "net/storage_access_api/status.h"
#include "net/traffic_annotation/network_traffic_annotation.h"
#include "services/network/public/cpp/constants.h"
#include "services/network/public/cpp/originating_process_id.h"
#include "services/network/public/mojom/network_context.mojom.h"
#include "url/origin.h"

namespace rumba::sincro {
namespace {

constexpr size_t kMaximoMensaje = 1 << 20;

constexpr net::NetworkTrafficAnnotationTag kAnotacion =
    net::DefineNetworkTrafficAnnotation("rumba_sincro", R"(
      semantics {
        sender: "Sincronización de Rumba"
        description:
          "Conecta con el relevo de Rumba para pasar cambios cifrados de "
          "extremo a extremo entre los dispositivos de la misma persona. El "
          "relevo no puede leerlos ni los guarda."
        trigger: "La persona ha activado la sincronización."
        data: "Mensajes cifrados con una clave que solo tienen sus "
              "dispositivos, y una huella de la cadena para encontrarse."
        destination: OTHER
        destination_other: "El relevo de Rumba (sincro.rumbabrowser.com)."
      }
      policy {
        cookies_allowed: NO
        setting: "Configuración → Sincronización → Salir de la cadena."
        policy_exception_justification: "Función propia de Rumba."
      })");

}  // namespace

Tubo::Tubo(AlAbrir al_abrir, AlRecibir al_recibir, AlCerrar al_cerrar)
    : al_abrir_(std::move(al_abrir)),
      al_recibir_(std::move(al_recibir)),
      al_cerrar_(std::move(al_cerrar)),
      vigia_lectura_(FROM_HERE, mojo::SimpleWatcher::ArmingPolicy::MANUAL),
      vigia_escritura_(FROM_HERE, mojo::SimpleWatcher::ArmingPolicy::MANUAL) {}

Tubo::~Tubo() = default;

void Tubo::Abrir(network::mojom::NetworkContext* red, const GURL& direccion) {
  DCHECK_CALLED_ON_VALID_SEQUENCE(sequence_checker_);
  mojo::PendingRemote<network::mojom::WebSocketHandshakeClient> saludo =
      receptor_saludo_.BindNewPipeAndPassRemote();
  receptor_saludo_.set_disconnect_handler(
      base::BindOnce(&Tubo::AlDesconectarse, base::Unretained(this)));
  red->CreateWebSocket(
      direccion, /*requested_protocols=*/{}, net::StorageAccessApiStatus::kNone,
      net::IsolationInfo::CreateTransient(/*nonce=*/std::nullopt),
      /*additional_headers=*/{}, network::OriginatingProcessId::browser(),
      url::Origin::Create(direccion), network::mojom::ClientSecurityState::New(),
      network::mojom::kWebSocketOptionBlockAllCookies,
      net::MutableNetworkTrafficAnnotationTag(kAnotacion), std::move(saludo),
      /*url_loader_network_observer=*/mojo::NullRemote(),
      /*auth_handler=*/mojo::NullRemote(),
      /*header_client=*/mojo::NullRemote(),
      /*throttling_profile_id=*/std::nullopt,
      /*network_restrictions_id=*/network::GetNoOpNetworkRestrictionsId(),
      /*target_address_space=*/network::mojom::IPAddressSpace::kUnknown,
      /*target_network=*/std::nullopt);
}

bool Tubo::Mandar(base::span<const uint8_t> datos) {
  DCHECK_CALLED_ON_VALID_SEQUENCE(sequence_checker_);
  if (!abierto_ || cerrado_ || datos.size() > kMaximoMensaje) {
    return false;
  }
  // La tubería admite unos 64 KB. Hasta la 1915, si un mensaje no cabía se
  // perdía, y como ya se había anunciado su tamaño, también todos los
  // siguientes: la conexión parecía viva, pero no llegaba nada.
  por_mandar_.emplace_back(datos.begin(), datos.end());
  if (por_mandar_.size() == 1) {
    Escribir();
  }
  return true;
}

void Tubo::Escribir() {
  while (!por_mandar_.empty()) {
    const base::span<const uint8_t> mensaje(por_mandar_.front());
    if (escritos_ == 0) {
      socket_->SendMessage(network::mojom::WebSocketMessageType::BINARY,
                           mensaje.size());
    }
    size_t ahora = 0;
    const MojoResult resultado = escritura_->WriteData(
        mensaje.subspan(escritos_), MOJO_WRITE_DATA_FLAG_NONE, ahora);
    if (resultado == MOJO_RESULT_SHOULD_WAIT) {
      vigia_escritura_.ArmOrNotify();
      return;
    }
    if (resultado != MOJO_RESULT_OK) {
      // Se ha cortado: AlDesconectarse() avisa y se vuelve a conectar.
      por_mandar_.clear();
      return;
    }
    escritos_ += ahora;
    if (escritos_ == mensaje.size()) {
      escritos_ = 0;
      por_mandar_.pop_front();
    }
  }
}

void Tubo::OnOpeningHandshakeStarted(
    network::mojom::WebSocketHandshakeRequestPtr request) {}

void Tubo::OnFailure(const std::string& message,
                     int net_error,
                     int response_code) {
  // El receptor se desconecta después y AlDesconectarse avisa.
}

void Tubo::OnConnectionEstablished(
    mojo::PendingRemote<network::mojom::WebSocket> socket,
    mojo::PendingReceiver<network::mojom::WebSocketClient> client_receiver,
    network::mojom::WebSocketHandshakeResponsePtr response,
    mojo::ScopedDataPipeConsumerHandle readable,
    mojo::ScopedDataPipeProducerHandle writable) {
  DCHECK_CALLED_ON_VALID_SEQUENCE(sequence_checker_);
  socket_.Bind(std::move(socket));
  lectura_ = std::move(readable);
  vigia_lectura_.Watch(
      lectura_.get(), MOJO_HANDLE_SIGNAL_READABLE,
      MOJO_TRIGGER_CONDITION_SIGNALS_SATISFIED,
      base::BindRepeating(&Tubo::AlPoderLeer, base::Unretained(this)));
  escritura_ = std::move(writable);
  vigia_escritura_.Watch(
      escritura_.get(), MOJO_HANDLE_SIGNAL_WRITABLE,
      MOJO_TRIGGER_CONDITION_SIGNALS_SATISFIED,
      base::BindRepeating(
          [](Tubo* tubo, MojoResult, const mojo::HandleSignalsState&) {
            tubo->Escribir();
          },
          base::Unretained(this)));
  receptor_.Bind(std::move(client_receiver));
  receptor_saludo_.set_disconnect_handler(base::DoNothing());
  receptor_.set_disconnect_handler(
      base::BindOnce(&Tubo::AlDesconectarse, base::Unretained(this)));
  socket_->StartReceiving();
  abierto_ = true;
  std::move(al_abrir_).Run(true);
  // `this` puede no existir ya.
}

void Tubo::OnDataFrame(bool finish,
                       network::mojom::WebSocketMessageType type,
                       uint64_t data_len) {
  DCHECK_CALLED_ON_VALID_SEQUENCE(sequence_checker_);
  if (type == network::mojom::WebSocketMessageType::TEXT) {
    pendiente_texto_ = true;
  } else if (type == network::mojom::WebSocketMessageType::BINARY) {
    pendiente_texto_ = false;
  }
  if (data_len == 0) {
    if (finish) {
      Entregar();
    }
    return;
  }
  const size_t antes = pendiente_.size();
  const size_t despues = antes + data_len;
  if (data_len > std::numeric_limits<uint32_t>::max() || despues < antes ||
      despues > kMaximoMensaje) {
    Cerrar();
    return;
  }
  pendiente_.resize(despues);
  pendiente_completo_ = finish;
  // El proceso de red avisa antes de escribir los datos: se espera a que
  // estén en la tubería.
  receptor_.Pause();
  AlPoderLeer(MOJO_RESULT_OK, mojo::HandleSignalsState());
}

void Tubo::OnDropChannel(bool was_clean,
                         uint16_t code,
                         const std::string& reason) {
  Cerrar();
}

void Tubo::OnClosingHandshake() {}

void Tubo::AlPoderLeer(MojoResult, const mojo::HandleSignalsState&) {
  size_t leidos = 0;
  const MojoResult resultado = lectura_->ReadData(
      MOJO_READ_DATA_FLAG_NONE, base::span(pendiente_).subspan(leidos_),
      leidos);
  if (resultado == MOJO_RESULT_OK) {
    leidos_ += leidos;
    if (leidos_ < pendiente_.size()) {
      vigia_lectura_.ArmOrNotify();
    } else {
      receptor_.Resume();
      if (pendiente_completo_) {
        Entregar();
      }
    }
  } else if (resultado == MOJO_RESULT_SHOULD_WAIT) {
    vigia_lectura_.ArmOrNotify();
  } else {
    Cerrar();
  }
}

void Tubo::AlDesconectarse() {
  if (al_abrir_) {
    std::move(al_abrir_).Run(false);
    // `this` puede no existir ya.
    return;
  }
  if (!cerrado_) {
    Cerrar();
  }
}

void Tubo::Cerrar() {
  if (cerrado_) {
    return;
  }
  cerrado_ = true;
  receptor_.reset();
  if (al_cerrar_) {
    std::move(al_cerrar_).Run();
    // `this` puede no existir ya.
  }
}

void Tubo::Entregar() {
  std::vector<uint8_t> mensaje;
  mensaje.swap(pendiente_);
  leidos_ = 0;
  pendiente_completo_ = false;
  al_recibir_.Run(pendiente_texto_, std::move(mensaje));
  // `this` puede no existir ya.
}

}  // namespace rumba::sincro
