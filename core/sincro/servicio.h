// La sincronización de un perfil: guarda la cadena (cifrada con la cuenta del
// sistema), mantiene la conexión con el relevo, intercambia registros con los
// otros dispositivos y aplica lo que llega. Ver docs/sincronizacion.md.

#ifndef RUMBA_SINCRO_SERVICIO_H_
#define RUMBA_SINCRO_SERVICIO_H_

#include <memory>
#include <optional>
#include <set>
#include <string>
#include <vector>

#include "base/memory/raw_ptr.h"
#include "base/memory/scoped_refptr.h"
#include "base/callback_list.h"
#include "base/memory/weak_ptr.h"
#include "base/observer_list.h"
#include "base/observer_list_types.h"
#include "base/task/sequenced_task_runner.h"
#include "base/timer/timer.h"
#include "base/values.h"
#include "components/keyed_service/core/keyed_service.h"
#include "components/prefs/pref_change_registrar.h"
#include "rumba/sincro/almacen.h"
#include "rumba/sincro/diario.h"
#include "rumba/sincro/cadena.h"
#include "rumba/sincro/lateral.h"

class PrefRegistrySimple;
class GURL;
class Profile;

namespace os_crypt_async {
class Encryptor;
}

namespace rumba::sincro {

class Contrasenas;
class Tubo;

// Preferencias del perfil.
inline constexpr char kPrefCadena[] = "rumba.sincro.cadena";  // cifrada
inline constexpr char kPrefDispositivo[] = "rumba.sincro.dispositivo";
inline constexpr char kPrefNombre[] = "rumba.sincro.nombre";
// Recién unido a una cadena: no publica lo suyo hasta recibir lo de los demás
// (si no, su espacio «Personal» de serie llegaría como uno más).
inline constexpr char kPrefRecienUnido[] = "rumba.sincro.recien_unido";
// Pestañas enviadas desde otros dispositivos que ya se han abierto aquí.
inline constexpr char kPrefEnviosVistos[] = "rumba.sincro.envios_vistos";

// Una pestaña enviada a los demás dispositivos de la cadena.
inline constexpr char kTipoEnvio[] = "envio";
// Cada dispositivo de la cadena se describe a sí mismo (nombre, sistema y
// cuándo se conectó por última vez); su id es el del dispositivo.
inline constexpr char kTipoDispositivo[] = "dispositivo";
// Un dispositivo quitado desde otro: al enterarse, sale de la cadena. Es un
// registro aparte para que no lo pise lo que publique el propio dispositivo.
inline constexpr char kTipoQuitado[] = "quitado";

// La dirección del relevo (sin la sala).
inline constexpr char kRelevo[] = "wss://sincro.rumbabrowser.com/sala/";

void RegistrarPreferenciasSincro(PrefRegistrySimple* registry);

// La parte del lateral (lateral.h) se compila con la interfaz, que no puede
// ser dependencia de este servicio: la registra el selector de espacios.
struct FuncionesLateral {
  std::optional<lateral::Vista> (*hacer)(Profile*,
                                         const lateral::Conocidos*) = nullptr;
  // Si las ventanas han salido sin nada fijado (lateral.h).
  bool (*en_blanco)(Profile*) = nullptr;
  bool (*aplicar)(Profile*, const std::vector<Registro>&, bool juntar) =
      nullptr;
  bool (*instalada)(Profile*, const std::string&) = nullptr;
  // Abre una pestaña llegada de otro dispositivo. False si no hay ventana.
  bool (*recibir)(Profile*, const GURL&, const std::string& titulo,
                  const std::string& de) = nullptr;
  // Guarda una copia de los espacios (importar_arc/copias.cc).
  void (*copiar)(Profile*, bool ya) = nullptr;
  // Avisa al cambiar una carpeta o una web fijada.
  base::CallbackListSubscription (*al_cambiar)(base::RepeatingClosure) =
      nullptr;
};
void RegistrarLateral(const FuncionesLateral& funciones);

// Crea la fábrica del servicio. Se llama al arrancar, antes de crear los
// perfiles (chrome_browser_main_extra_parts_profiles.cc).
void AsegurarFabricaSincro();

class Servicio : public KeyedService {
 public:
  enum class Estado {
    kApagada,      // Sin cadena.
    kConectando,
    kEsperando,    // Conectada, sin otros dispositivos encendidos.
    kSincronizada, // Con al menos otro dispositivo.
    kSinConexion,  // Sin relevo; se reintenta sola.
  };

  class Observador : public base::CheckedObserver {
   public:
    virtual void AlCambiarEstado() = 0;
  };

  // Un dispositivo de la cadena, para la lista de Biblioteca.
  struct Dispositivo {
    std::string id;
    std::string nombre;
    std::string sistema;  // «Windows», «macOS» o «Linux».
    base::Time visto;     // La última vez que se conectó.
    bool este = false;
    bool conectado = false;  // Encendido y conectado ahora mismo.
  };

  explicit Servicio(Profile* perfil);
  Servicio(const Servicio&) = delete;
  Servicio& operator=(const Servicio&) = delete;
  ~Servicio() override;

  static Servicio* De(Profile* perfil);

  Estado estado() const { return estado_; }
  // Otros dispositivos conectados ahora mismo.
  int otros() const { return otros_; }
  // El código para añadir otro dispositivo; vacío si está apagada.
  std::string Codigo() const;

  // Crea una cadena nueva con este dispositivo.
  void Crear();
  // Se une a la cadena de un código. False si el código no vale.
  bool Unirse(std::string_view codigo);
  // Dónde está el registro de lo que se sincroniza (diario.h).
  base::FilePath RutaDelRegistro() const;
  // Sale de la cadena y olvida lo sincronizado (los datos del navegador se
  // quedan como estén).
  void Salir();

  // Manda la pestaña a los demás dispositivos de la cadena: se abre en cada
  // uno (ahora o cuando se conecte, durante 7 días). False si está apagada.
  bool EnviarPestana(const GURL& url, const std::string& titulo);

  // Los dispositivos de la cadena, este primero.
  std::vector<Dispositivo> Dispositivos() const;
  // El nombre de este dispositivo: el que se le haya puesto o el del equipo.
  std::string NombreDispositivo() const;
  // Le pone nombre a este dispositivo (vacío: el del equipo).
  void Renombrar(const std::string& nombre);
  // Quita otro dispositivo de la cadena: sale de ella en cuanto se entera.
  void Quitar(const std::string& id);

  // Extensiones de otros dispositivos que no están en este: id y nombre.
  std::vector<std::pair<std::string, std::string>> ExtensionesQueFaltan()
      const;

  void AnadirObservador(Observador* observador);
  void QuitarObservador(Observador* observador);

  // KeyedService:
  void Shutdown() override;

 private:
  void AlTenerCifrador(scoped_refptr<os_crypt_async::Encryptor> cifrador);
  void Empezar(Cadena cadena, bool guardar);
  // Corta la conexión y olvida lo de memoria (no lo guardado).
  void Detener();
  void Conectar();
  void AlAbrir(bool bien);
  void AlRecibir(bool texto, std::vector<uint8_t> datos);
  void AlCerrar();
  void Reintentar();
  void PonerEstado(Estado estado);

  void Saludar();
  // Comprueba con los demás que todos tienen lo mismo.
  void MandarResumen();
  void MandarInventario(bool respuesta);
  void RecibirInventario(const base::DictValue& mensaje);
  void MandarRegistros(const std::vector<Registro>& registros,
                       bool aunque_vacio = false);
  void Mandar(const base::DictValue& mensaje);
  void Aplicar(const Registro& registro);
  // Publica cómo es este dispositivo; sin `forzar`, solo si ha cambiado algo
  // o hace más de unas horas.
  void PublicarDispositivo(bool forzar);
  // Avisa a los demás de que este dispositivo está conectado.
  void Presentarse();
  // Si algún otro lo ha quitado de la cadena, sale de ella.
  void MirarSiQuitado();

  // Una pestaña de otro dispositivo: se abre si no se ha abierto ya.
  void RecibirEnvio(const Registro& registro);
  void RecibirEnviosPendientes();
  // Borra los envíos propios de hace más de 7 días.
  void OlvidarEnviosViejos();

  // Listas propias de Rumba (notas, recordatorios): viajan elemento a
  // elemento. Las capturas de las notas se quedan en cada equipo.
  void VigilarListas();
  void AlCambiarLista(size_t cual);
  void AplicarLista(const Registro& registro);

  // Ajustes: lista cerrada de preferencias que viajan.
  void VigilarAjustes();
  void PublicarAjustes();
  // Tras unirse: lo que nadie ha cambiado, como viene de serie.
  void IgualarAjustes();
  void AlCambiarAjuste(const std::string& nombre);

  // Mira si el lateral ha cambiado y lo manda; aplica lo que haya llegado.
  void RevisarLateral();
  // Si ya se puede mirar el lateral: pasado un rato desde que se abrió Rumba o,
  // si la ventana ha salido en blanco habiendo algo guardado, enseguida.
  bool LateralListo();
  void MirarAlAbrir();
  void AplicarLateral();
  // Al cambiar algo en el lateral: lo mira enseguida, sin esperar su turno.
  void RevisarPronto(base::TimeDelta espera);
  // Apunta y manda lo que ha cambiado en las ventanas, y repone lo que falte.
  // False si ahora no se pueden mirar.
  bool ApuntarLateral();
  // En el registro: si las ventanas tienen lo que se les ha puesto.
  void ApuntarPuesto(const std::vector<Registro>& registros,
                     const lateral::Retrato& retrato);
  void GuardarPronto();
  // Lo pone en las ventanas, con una copia antes. False si ahora no se puede.
  bool PonerEnLateral(const std::vector<Registro>& registros, bool juntar);
  void Copiar();

  void CargarAlmacen();
  void AlCargarAlmacen(std::optional<std::string> contenido);
  void GuardarAlmacen();

  raw_ptr<Profile> perfil_;
  // Lectura y escritura del archivo, en orden.
  scoped_refptr<base::SequencedTaskRunner> archivo_;
  scoped_refptr<os_crypt_async::Encryptor> cifrador_;
  std::optional<Cadena> cadena_;
  std::unique_ptr<Almacen> almacen_;
  std::unique_ptr<Diario> diario_;
  std::unique_ptr<Tubo> tubo_;
  std::unique_ptr<Contrasenas> contrasenas_;
  Estado estado_ = Estado::kApagada;
  int otros_ = 0;
  // Los otros dispositivos conectados ahora, por su id.
  std::set<std::string> conectados_;
  int intentos_ = 0;
  bool aplicando_ = false;
  bool cargado_ = false;
  base::OneShotTimer reintento_;
  base::OneShotTimer guardado_;
  base::RepeatingTimer lateral_;
  base::OneShotTimer pronto_;
  base::OneShotTimer igualar_ajustes_;
  base::RepeatingTimer resumen_;
  base::TimeTicks ultimo_inventario_;
  base::CallbackListSubscription al_cambiar_;
  base::OneShotTimer aplicar_lateral_;
  base::OneShotTimer primera_copia_;
  base::RepeatingTimer copias_;
  const base::TimeTicks inicio_ = base::TimeTicks::Now();
  // Al abrir, hasta que se puede mirar el lateral (LateralListo).
  base::RepeatingTimer al_abrir_;
  bool lateral_listo_ = false;
  base::TimeTicks en_blanco_desde_;
  // Los espacios y los favoritos: qué se manda y qué se repone.
  lateral::Vigia vigia_;
  // Lo demás (marcadores, extensiones y contraseñas), como se vio la última
  // vez.
  std::optional<lateral::Foto> ultima_foto_;
  // Hasta entonces, recién unido a una cadena, lo que llega se suma a lo de
  // aquí en vez de sustituirlo.
  base::TimeTicks juntar_hasta_;
  // Lo que ha llegado y aún no se ha podido poner: tipo e id. El valor es el
  // que tenga el almacén cuando se ponga.
  std::set<std::pair<std::string, std::string>> pendientes_;
  // Pestañas llegadas sin ventana donde abrirlas.
  std::vector<Registro> envios_pendientes_;
  PrefChangeRegistrar ajustes_;
  std::vector<base::CallbackListSubscription> listas_;
  base::ObserverList<Observador> observadores_;
  base::WeakPtrFactory<Servicio> weak_factory_{this};
};

}  // namespace rumba::sincro

#endif  // RUMBA_SINCRO_SERVICIO_H_
