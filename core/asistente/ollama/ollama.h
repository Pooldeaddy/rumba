// Ollama preparado por Rumba, con un botón y sin ventanas ni órdenes: lo
// descarga, comprueba su huella, lo saca en una carpeta de Rumba, lo arranca
// cuando hace falta y descarga un modelo. Si el usuario ya tenía Ollama, usa el
// suyo. Ver docs/asistente.md.
//
// Es uno para todo el navegador y se usa en el hilo principal: cerrar el panel
// no para la descarga.

#ifndef RUMBA_ASISTENTE_OLLAMA_OLLAMA_H_
#define RUMBA_ASISTENTE_OLLAMA_OLLAMA_H_

#include <stdint.h>

#include <map>
#include <memory>
#include <string>
#include <string_view>
#include <utility>
#include <vector>

#include "base/callback_list.h"
#include "base/functional/callback.h"
#include "base/memory/scoped_refptr.h"
#include "base/memory/weak_ptr.h"
#include "base/no_destructor.h"
#include "base/threading/sequence_bound.h"
#include "base/time/time.h"
#include "base/timer/timer.h"
#include "rumba/asistente/ollama/disco.h"
#include "services/network/public/cpp/simple_url_loader_stream_consumer.h"

namespace network {
class SimpleURLLoader;
}

namespace rumba::asistente {

class Conexion;

class Ollama : public network::SimpleURLLoaderStreamConsumer {
 public:
  enum class Fase {
    kNada,
    kDescargando,
    // Comprobando y sacando el programa.
    kPreparando,
    kArrancando,
    // Descargando el modelo.
    kModelo,
    kQuitando,
    kListo,
    kError,
  };

  struct Estado {
    Fase fase = Fase::kNada;
    // «espacio» (hecho: libre, total: necesario), «red», «verificacion»,
    // «extraer», «arranque», «modelo» o «borrar».
    std::string error;
    // Lo que ha dicho Ollama, si el error es suyo.
    std::string detalle;
    int64_t hecho = 0;
    int64_t total = 0;
    std::string modelo;
  };

  static Ollama& Unico();
  Ollama(const Ollama&) = delete;
  Ollama& operator=(const Ollama&) = delete;

  // Si Rumba sabe prepararlo en este sistema.
  static bool Disponible();
  // Si esa dirección es la del que prepara Rumba.
  static bool EsNuestro(const std::string& url);
  // Lo que hay que descargar para tener el programa.
  static int64_t BytesPrograma();

  const Estado& estado() const { return estado_; }
  base::CallbackListSubscription AlCambiar(base::RepeatingClosure aviso);

  void Mirar(base::OnceCallback<void(const Equipo&)> listo);

  // Deja Ollama en marcha con ese modelo. Si sale bien, llama a `listo` con la
  // dirección para el motor. Si ya está en ello, no hace nada.
  using AlPreparar = base::OnceCallback<void(const std::string& url)>;
  void Preparar(const std::string& modelo, AlPreparar listo);
  // Lo ya descargado se queda para seguir otro día.
  void Cancelar();
  // Lo cierra y borra el programa y los modelos. No toca el del usuario.
  void Quitar();

  // Si la dirección es de un Ollama de este equipo que está parado, lo arranca.
  // Llama siempre a `listo`, haya salido bien o no.
  void Arrancar(const std::string& url, base::OnceClosure listo);

 private:
  friend class base::NoDestructor<Ollama>;
  using AlComprobar = base::OnceCallback<void(bool)>;

  Ollama();
  ~Ollama() override;

  bool Ocupado() const;
  void Poner(Fase fase);
  void Fallar(const std::string& error, const std::string& detalle = "");
  void Avisar();

  // Pasos de Preparar().
  void AlMirar(const Equipo& equipo);
  void AlBuscarElSuyo(const Equipo& equipo, bool en_marcha);
  void EmpezarDescarga(const Equipo& equipo);
  void AlAbrirDescarga(std::optional<int64_t> bytes);
  void Pedir();
  void AlEscribir(base::OnceClosure seguir, bool bien);
  void Reintentar();
  void Comprobar();
  void AlComprobarHuella(bool bien);
  void AlExtraer(bool bien);
  void PonerEnMarcha(const std::string& base);
  void AlPonerEnMarcha(bool bien);
  void PedirModelo();
  void AlLlegarModelo(const std::string& lineas);
  void AlAcabarModelo(int estado);

  // network::SimpleURLLoaderStreamConsumer:
  void OnDataReceived(std::string_view datos,
                      base::OnceClosure seguir) override;
  void OnComplete(bool bien) override;
  void OnRetry(base::OnceClosure empezar) override;

  // Arranque del servidor de `base`, para quien lo pida.
  void Levantar(const std::string& base, AlComprobar listo);
  void AlVerSiEstaba(bool en_marcha);
  void AlBuscarPrograma(const Equipo& equipo);
  void AlLanzar(Servidor servidor);
  void Sondear();
  void AlSondear(bool en_marcha);
  void Levantado(bool bien);

  const base::FilePath carpeta_;
  Estado estado_;
  base::RepeatingClosureList avisos_;
  base::OneShotTimer aviso_pendiente_;

  // Lo que se está preparando.
  AlPreparar al_preparar_;
  std::string base_;
  scoped_refptr<Parada> parada_;
  base::SequenceBound<Descarga> descarga_;
  std::unique_ptr<network::SimpleURLLoader> cargador_;
  // La petición en curso pidió seguir desde donde iba.
  bool sigue_ = false;
  bool primer_trozo_ = false;
  int fallos_ = 0;
  // Si no llega nada en un rato, se vuelve a pedir.
  base::OneShotTimer sin_datos_;
  base::OneShotTimer espera_;
  std::unique_ptr<Conexion> peticion_modelo_;
  // Los modelos que se borran al preparar otro.
  std::vector<std::unique_ptr<Conexion>> borrados_;
  // Huella de cada parte del modelo → {descargado, total}.
  std::map<std::string, std::pair<int64_t, int64_t>> partes_;
  bool modelo_listo_ = false;
  std::string error_modelo_;

  // El servidor.
  Servidor servidor_;
  // La dirección que se está levantando, y quién espera.
  std::string levantando_;
  std::vector<AlComprobar> esperan_;
  base::TimeTicks limite_;
  base::OneShotTimer sondeo_;

  // Se invalidan al cancelar.
  base::WeakPtrFactory<Ollama> pasos_{this};
  base::WeakPtrFactory<Ollama> weak_factory_{this};
};

}  // namespace rumba::asistente

#endif  // RUMBA_ASISTENTE_OLLAMA_OLLAMA_H_
