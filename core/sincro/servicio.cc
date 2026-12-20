#include "rumba/sincro/servicio.h"

#include <algorithm>
#include <array>
#include <set>
#include <utility>

#include "base/base64.h"
#include "base/command_line.h"
#include "base/files/file_util.h"
#include "base/files/important_file_writer.h"
#include "base/functional/bind.h"
#include "base/json/json_reader.h"
#include "base/json/json_writer.h"
#include "base/no_destructor.h"
#include "base/rand_util.h"
#include "base/strings/string_number_conversions.h"
#include "base/strings/utf_string_conversions.h"
#include "base/task/thread_pool.h"
#include "chrome/browser/browser_process.h"
#include "chrome/browser/profiles/profile.h"
#include "chrome/browser/profiles/profile_keyed_service_factory.h"
#include "components/os_crypt/async/browser/os_crypt_async.h"
#include "components/os_crypt/async/common/encryptor.h"
#include "components/pref_registry/pref_registry_syncable.h"
#include "components/prefs/pref_registry_simple.h"
#include "components/prefs/pref_service.h"
#include "chrome/browser/lifetime/browser_shutdown.h"
#include "content/public/browser/storage_partition.h"
#include "net/base/network_interfaces.h"
#include "net/base/url_util.h"
#include "rumba/aspecto/aspecto.h"
#include "rumba/datos/almacen.h"
#include "rumba/sincro/contrasenas.h"
#include "rumba/sincro/extensiones.h"
#include "rumba/sincro/marcadores.h"
#include "rumba/sincro/tubo.h"

namespace rumba::sincro {
namespace {

constexpr char kArchivo[] = "Rumba sincro.json";
constexpr char kTipoAjuste[] = "ajuste";

// Listas propias de Rumba que viajan (rumba/datos/almacen.h).
struct Lista {
  std::string_view tipo;
  const char* almacen;
};
constexpr std::array<Lista, 2> kListas = {{
    {"nota", "Notas"},
    {"recordatorio", "Recordatorios"},
}};
// Registros por mensaje: muy por debajo del máximo del relevo (1 MB).
constexpr size_t kPorMensaje = 200;
constexpr base::TimeDelta kOlvidarLapidas = base::Days(90);
// Una pestaña enviada se abre en los demás durante este tiempo.
constexpr base::TimeDelta kDuraEnvio = base::Days(7);

// Espera tras abrir Rumba antes de mirar el lateral: a que se recupere la
// sesión con los identificadores de los espacios.
constexpr base::TimeDelta kEsperaLateral = base::Seconds(15);
constexpr base::TimeDelta kCadaLateral = base::Seconds(4);

FuncionesLateral& Lateral() {
  static FuncionesLateral funciones;
  return funciones;
}

// Los ajustes que viajan entre dispositivos.
std::vector<std::string> Ajustes() {
  std::vector<std::string> ajustes = PreferenciasAspecto();
  ajustes.push_back(kPrefDireccionEnLaWeb);
  ajustes.push_back(kPrefSombraIconos);
  // Alto del lateral flotante (rumba/preferencias/preferencias.h).
  ajustes.push_back("rumba.aspecto.alto_flotante");
  return ajustes;
}

class Fabrica : public ProfileKeyedServiceFactory {
 public:
  Servicio* Obtener(Profile* perfil) {
    return static_cast<Servicio*>(GetServiceForBrowserContext(perfil, true));
  }

  static Fabrica* GetInstance() {
    static base::NoDestructor<Fabrica> fabrica;
    return fabrica.get();
  }

  Fabrica()
      : ProfileKeyedServiceFactory(
            "RumbaSincro",
            ProfileSelections::Builder()
                .WithRegular(ProfileSelection::kOriginalOnly)
                .WithGuest(ProfileSelection::kNone)
                .WithSystem(ProfileSelection::kNone)
                .Build()) {}

 private:
  std::unique_ptr<KeyedService> BuildServiceInstanceForBrowserContext(
      content::BrowserContext* contexto) const override {
    return std::make_unique<Servicio>(Profile::FromBrowserContext(contexto));
  }

  bool ServiceIsCreatedWithBrowserContext() const override { return true; }

  void RegisterProfilePrefs(
      user_prefs::PrefRegistrySyncable* registro) override {
    RegistrarPreferenciasSincro(registro);
  }
};

}  // namespace

void RegistrarPreferenciasSincro(PrefRegistrySimple* registro) {
  registro->RegisterStringPref(kPrefCadena, std::string());
  registro->RegisterStringPref(kPrefDispositivo, std::string());
  registro->RegisterStringPref(kPrefNombre, std::string());
  registro->RegisterBooleanPref(kPrefRecienUnido, false);
  registro->RegisterListPref(kPrefEnviosVistos);
}

void RegistrarLateral(const FuncionesLateral& funciones) {
  Lateral() = funciones;
}

void AsegurarFabricaSincro() {
  Fabrica::GetInstance();
}

// static
Servicio* Servicio::De(Profile* perfil) {
  return Fabrica::GetInstance()->Obtener(perfil);
}

Servicio::Servicio(Profile* perfil)
    : perfil_(perfil),
      archivo_(base::ThreadPool::CreateSequencedTaskRunner(
          {base::MayBlock(), base::TaskPriority::USER_VISIBLE,
           base::TaskShutdownBehavior::BLOCK_SHUTDOWN})) {
  g_browser_process->os_crypt_async()->GetInstance(base::BindOnce(
      &Servicio::AlTenerCifrador, weak_factory_.GetWeakPtr()));
}

Servicio::~Servicio() = default;

void Servicio::Shutdown() {
  tubo_.reset();
  ajustes_.RemoveAll();
  if (almacen_ && cargado_) {
    GuardarAlmacen();
  }
}

std::string Servicio::Codigo() const {
  return cadena_ ? cadena_->Codigo() : std::string();
}

void Servicio::AlTenerCifrador(
    scoped_refptr<os_crypt_async::Encryptor> cifrador) {
  cifrador_ = std::move(cifrador);
  const std::string& guardada = perfil_->GetPrefs()->GetString(kPrefCadena);
  if (guardada.empty()) {
    return;
  }
  std::string cifrada;
  std::string codigo;
  if (!base::Base64Decode(guardada, &cifrada) ||
      !cifrador_->DecryptString(cifrada, &codigo)) {
    return;
  }
  if (std::optional<Cadena> cadena = Cadena::DeCodigo(codigo)) {
    Empezar(std::move(*cadena), /*guardar=*/false);
  }
}

void Servicio::Crear() {
  perfil_->GetPrefs()->ClearPref(kPrefRecienUnido);
  Empezar(Cadena::Nueva(), /*guardar=*/true);
}

bool Servicio::Unirse(std::string_view codigo) {
  std::optional<Cadena> cadena = Cadena::DeCodigo(codigo);
  if (!cadena) {
    return false;
  }
  perfil_->GetPrefs()->SetBoolean(kPrefRecienUnido, true);
  Empezar(std::move(*cadena), /*guardar=*/true);
  return true;
}

void Servicio::Detener() {
  tubo_.reset();
  contrasenas_.reset();
  reintento_.Stop();
  guardado_.Stop();
  lateral_.Stop();
  aplicar_lateral_.Stop();
  ultima_foto_.reset();
  ventanas_ = 0;
  pendientes_.clear();
  ajustes_.RemoveAll();
  cadena_.reset();
  almacen_.reset();
  cargado_ = false;
  otros_ = 0;
  weak_factory_.InvalidateWeakPtrs();
}

void Servicio::Salir() {
  Detener();
  perfil_->GetPrefs()->ClearPref(kPrefCadena);
  perfil_->GetPrefs()->ClearPref(kPrefRecienUnido);
  archivo_->PostTask(FROM_HERE, base::GetDeleteFileCallback(
                                    perfil_->GetPath().AppendASCII(kArchivo)));
  PonerEstado(Estado::kApagada);
}

void Servicio::Empezar(Cadena cadena, bool guardar) {
  if (!cifrador_) {
    return;
  }
  Detener();
  PrefService* const prefs = perfil_->GetPrefs();
  if (guardar) {
    std::string cifrada;
    if (!cifrador_->EncryptString(cadena.Codigo(), &cifrada)) {
      return;
    }
    prefs->SetString(kPrefCadena, base::Base64Encode(cifrada));
  }
  std::string dispositivo = prefs->GetString(kPrefDispositivo);
  if (dispositivo.empty()) {
    dispositivo = base::HexEncodeLower(base::RandBytesAsVector(8));
    prefs->SetString(kPrefDispositivo, dispositivo);
  }
  cadena_ = std::move(cadena);
  almacen_ = std::make_unique<Almacen>(dispositivo);
  PonerEstado(Estado::kConectando);
  if (guardar) {
    // Cadena nueva: lo sincronizado con otra se olvida.
    archivo_->PostTask(FROM_HERE,
                       base::GetDeleteFileCallback(
                           perfil_->GetPath().AppendASCII(kArchivo)));
    AlCargarAlmacen(std::nullopt);
  } else {
    CargarAlmacen();
  }
}

void Servicio::CargarAlmacen() {
  archivo_->PostTaskAndReplyWithResult(
      FROM_HERE,
      base::BindOnce(
          [](const base::FilePath& ruta) -> std::optional<std::string> {
            std::string contenido;
            if (!base::ReadFileToString(ruta, &contenido)) {
              return std::nullopt;
            }
            return contenido;
          },
          perfil_->GetPath().AppendASCII(kArchivo)),
      base::BindOnce(&Servicio::AlCargarAlmacen, weak_factory_.GetWeakPtr()));
}

void Servicio::AlCargarAlmacen(std::optional<std::string> contenido) {
  if (!almacen_) {
    return;
  }
  // Se guarda cifrado con el cifrado del sistema: lleva contraseñas.
  std::string claro;
  if (contenido && cifrador_ && cifrador_->DecryptString(*contenido, &claro)) {
    contenido = std::move(claro);
  } else {
    contenido.reset();
  }
  if (contenido) {
    if (std::optional<base::Value> valor = base::JSONReader::Read(
            *contenido, base::JSON_PARSE_CHROMIUM_EXTENSIONS);
        valor && valor->is_dict()) {
      almacen_->CargarDeValor(valor->GetDict());
    }
  }
  almacen_->OlvidarLapidas(base::Time::Now() - kOlvidarLapidas);
  cargado_ = true;
  OlvidarEnviosViejos();
  contrasenas_ = std::make_unique<Contrasenas>(perfil_);
  VigilarAjustes();
  VigilarListas();
  lateral_.Start(FROM_HERE, kCadaLateral,
                 base::BindRepeating(&Servicio::RevisarLateral,
                                     base::Unretained(this)));
  Conectar();
}

void Servicio::GuardarAlmacen() {
  if (!almacen_) {
    return;
  }
  std::string claro;
  base::JSONWriter::Write(almacen_->AValor(), &claro);
  std::string texto;
  if (!cifrador_ || !cifrador_->EncryptString(claro, &texto)) {
    return;
  }
  archivo_->PostTask(
      FROM_HERE,
      base::BindOnce(
          [](const base::FilePath& ruta, std::string texto) {
            base::ImportantFileWriter::WriteFileAtomically(ruta, texto);
          },
          perfil_->GetPath().AppendASCII(kArchivo), std::move(texto)));
}

void Servicio::Conectar() {
  if (!cadena_) {
    return;
  }
  tubo_ = std::make_unique<Tubo>(
      base::BindOnce(&Servicio::AlAbrir, weak_factory_.GetWeakPtr()),
      base::BindRepeating(&Servicio::AlRecibir, weak_factory_.GetWeakPtr()),
      base::BindOnce(&Servicio::AlCerrar, weak_factory_.GetWeakPtr()));
  // Para probar con un relevo en este equipo: --rumba-relevo=ws://127.0.0.1:8090/sala/
  GURL relevo(kRelevo);
  const GURL local(base::CommandLine::ForCurrentProcess()->GetSwitchValueASCII(
      "rumba-relevo"));
  if (local.is_valid() && local.SchemeIsWSOrWSS() && local.HostIsIPAddress() &&
      net::IsLocalhost(local)) {
    relevo = local;
  }
  tubo_->Abrir(perfil_->GetDefaultStoragePartition()->GetNetworkContext(),
               GURL(relevo.spec() + cadena_->Sala()));
}

void Servicio::AlAbrir(bool bien) {
  if (!bien) {
    AlCerrar();
    return;
  }
  intentos_ = 0;
  PonerEstado(Estado::kEsperando);
}

void Servicio::AlCerrar() {
  tubo_.reset();
  otros_ = 0;
  if (!cadena_) {
    return;
  }
  PonerEstado(Estado::kSinConexion);
  Reintentar();
}

void Servicio::Reintentar() {
  // 2, 4, 8… segundos, hasta 5 minutos, con algo de azar para que no se
  // reconecten todos a la vez si el relevo se reinicia.
  const int segundos =
      std::min(300, 2 << std::min(intentos_++, 8)) + base::RandIntInclusive(0, 3);
  reintento_.Start(FROM_HERE, base::Seconds(segundos),
                   base::BindOnce(&Servicio::Conectar,
                                  weak_factory_.GetWeakPtr()));
}

void Servicio::PonerEstado(Estado estado) {
  estado_ = estado;
  for (Observador& observador : observadores_) {
    observador.AlCambiarEstado();
  }
}

void Servicio::AlRecibir(bool texto, std::vector<uint8_t> datos) {
  if (!almacen_) {
    return;
  }
  if (texto) {
    // Aviso del relevo: cuántos dispositivos hay en la sala.
    std::optional<base::Value> aviso = base::JSONReader::Read(
        std::string(datos.begin(), datos.end()), base::JSON_PARSE_RFC);
    if (!aviso || !aviso->is_dict()) {
      return;
    }
    const int antes = otros_;
    otros_ = std::max(0, aviso->GetDict().FindInt("dispositivos").value_or(1) - 1);
    PonerEstado(otros_ > 0 ? Estado::kSincronizada : Estado::kEsperando);
    // Ha llegado alguien: os ponéis al día.
    if (otros_ > antes) {
      Saludar();
    }
    return;
  }

  std::optional<std::vector<uint8_t>> claro = cadena_->Descifrar(datos);
  if (!claro) {
    return;
  }
  std::optional<base::Value> mensaje = base::JSONReader::Read(
      std::string(claro->begin(), claro->end()), base::JSON_PARSE_RFC);
  if (!mensaje || !mensaje->is_dict()) {
    return;
  }
  const base::DictValue& dict = mensaje->GetDict();
  const std::string* tipo = dict.FindString("t");
  if (!tipo) {
    return;
  }
  if (*tipo == "hola") {
    Vector suyo;
    if (const base::DictValue* vector = dict.FindDict("vector")) {
      for (const auto [dispositivo, contador] : *vector) {
        uint64_t numero = 0;
        if (contador.is_string() &&
            base::StringToUint64(contador.GetString(), &numero)) {
          suyo[dispositivo] = numero;
        }
      }
    }
    MandarRegistros(almacen_->QueLeFalta(suyo), /*aunque_vacio=*/true);
    return;
  }
  if (*tipo == "registros") {
    const base::ListValue* lista = dict.FindList("r");
    if (!lista) {
      return;
    }
    bool cambio = false;
    // Primera ronda recibida: ya puede publicar lo suyo (lo que se parezca a
    // lo recibido, como un espacio con el mismo nombre, se junta con ello).
    perfil_->GetPrefs()->ClearPref(kPrefRecienUnido);
    for (const base::Value& elemento : *lista) {
      if (!elemento.is_dict()) {
        continue;
      }
      std::optional<Registro> registro =
          Almacen::RegistroDeValor(elemento.GetDict());
      if (registro && almacen_->Mezclar(*registro)) {
        if (registro->tipo == lateral::kTipoEspacio ||
            registro->tipo == lateral::kTipoFavoritos ||
            registro->tipo == marcadores::kTipo) {
          pendientes_.push_back(std::move(*registro));
          // Lo que llega en varios mensajes seguidos, de una vez.
          aplicar_lateral_.Start(FROM_HERE, base::Milliseconds(500),
                                 base::BindOnce(&Servicio::AplicarLateral,
                                                weak_factory_.GetWeakPtr()));
        } else if (registro->tipo == kTipoEnvio) {
          RecibirEnvio(*registro);
        } else if (registro->tipo == Contrasenas::kTipo) {
          if (contrasenas_) {
            contrasenas_->Aplicar({*registro});
          }
        } else if (std::ranges::any_of(kListas, [&](const Lista& l) {
                     return registro->tipo == l.tipo;
                   })) {
          AplicarLista(*registro);
        } else {
          Aplicar(*registro);
        }
        cambio = true;
      }
    }
    if (cambio) {
      // Por si han llegado extensiones que instalar.
      for (Observador& observador : observadores_) {
        observador.AlCambiarEstado();
      }
      guardado_.Start(FROM_HERE, base::Seconds(2),
                      base::BindOnce(&Servicio::GuardarAlmacen,
                                     weak_factory_.GetWeakPtr()));
    }
  }
}

void Servicio::Saludar() {
  base::DictValue vector;
  for (const auto& [dispositivo, contador] : almacen_->vector()) {
    vector.Set(dispositivo, base::NumberToString(contador));
  }
  base::DictValue mensaje;
  mensaje.Set("t", "hola");
  mensaje.Set("vector", std::move(vector));
  Mandar(mensaje);
}

void Servicio::MandarRegistros(const std::vector<Registro>& registros,
                               bool aunque_vacio) {
  if (registros.empty() && aunque_vacio) {
    base::DictValue mensaje;
    mensaje.Set("t", "registros");
    mensaje.Set("r", base::ListValue());
    Mandar(mensaje);
    return;
  }
  for (size_t i = 0; i < registros.size(); i += kPorMensaje) {
    base::ListValue lista;
    for (size_t j = i; j < std::min(registros.size(), i + kPorMensaje); ++j) {
      lista.Append(Almacen::ValorDeRegistro(registros[j]));
    }
    base::DictValue mensaje;
    mensaje.Set("t", "registros");
    mensaje.Set("r", std::move(lista));
    Mandar(mensaje);
  }
}

void Servicio::Mandar(const base::DictValue& mensaje) {
  if (!tubo_ || !cadena_ || otros_ == 0) {
    return;
  }
  std::string texto;
  base::JSONWriter::Write(mensaje, &texto);
  tubo_->Mandar(cadena_->Cifrar(base::as_byte_span(texto)));
}

void Servicio::Aplicar(const Registro& registro) {
  if (registro.tipo != kTipoAjuste || registro.borrado()) {
    return;
  }
  const std::vector<std::string> ajustes = Ajustes();
  if (!std::ranges::contains(ajustes, registro.id)) {
    return;
  }
  std::optional<base::Value> valor =
      base::JSONReader::Read(*registro.valor, base::JSON_PARSE_RFC);
  PrefService* const prefs = perfil_->GetPrefs();
  const PrefService::Preference* preferencia =
      prefs->FindPreference(registro.id);
  if (!valor || !preferencia || valor->type() != preferencia->GetType()) {
    return;
  }
  aplicando_ = true;
  prefs->Set(registro.id, *valor);
  aplicando_ = false;
}

bool Servicio::EnviarPestana(const GURL& url, const std::string& titulo) {
  if (!almacen_ || !cargado_ || !url.SchemeIsHTTPOrHTTPS()) {
    return false;
  }
  std::string de = net::GetHostName();
  if (de.empty()) {
    de = "otro dispositivo";
  }
  base::DictValue datos;
  datos.Set("url", url.spec());
  datos.Set("titulo", titulo.substr(0, 300));
  datos.Set("de", de);
  datos.Set("cuando", base::Time::Now().InMillisecondsFSinceUnixEpoch());
  std::string texto;
  base::JSONWriter::Write(datos, &texto);
  std::optional<Registro> registro = almacen_->Cambiar(
      kTipoEnvio, base::HexEncodeLower(base::RandBytesAsVector(8)),
      std::move(texto));
  if (!registro) {
    return false;
  }
  MandarRegistros({*registro});
  guardado_.Start(FROM_HERE, base::Seconds(2),
                  base::BindOnce(&Servicio::GuardarAlmacen,
                                 weak_factory_.GetWeakPtr()));
  return true;
}

void Servicio::RecibirEnvio(const Registro& registro) {
  if (registro.borrado() || !almacen_ ||
      registro.marca.dispositivo == almacen_->dispositivo()) {
    return;
  }
  const base::ListValue& vistos =
      perfil_->GetPrefs()->GetList(kPrefEnviosVistos);
  if (std::ranges::contains(vistos, base::Value(registro.id))) {
    return;
  }
  std::optional<base::DictValue> datos =
      base::JSONReader::ReadDict(*registro.valor, base::JSON_PARSE_RFC);
  const std::string* url = datos ? datos->FindString("url") : nullptr;
  const std::optional<double> cuando =
      datos ? datos->FindDouble("cuando") : std::nullopt;
  if (!url || !GURL(*url).SchemeIsHTTPOrHTTPS() || !cuando ||
      base::Time::Now() -
              base::Time::FromMillisecondsSinceUnixEpoch(*cuando) >
          kDuraEnvio) {
    return;
  }
  const std::string* titulo = datos->FindString("titulo");
  const std::string* de = datos->FindString("de");
  if (!Lateral().recibir ||
      !Lateral().recibir(perfil_, GURL(*url), titulo ? *titulo : "",
                         de ? *de : "")) {
    // Sin ventana: se abrirá en la próxima revisión.
    envios_pendientes_.push_back(registro);
    return;
  }
  base::ListValue nuevos = vistos.Clone();
  nuevos.Append(registro.id);
  while (nuevos.size() > 300) {
    nuevos.erase(nuevos.begin());
  }
  perfil_->GetPrefs()->SetList(kPrefEnviosVistos, std::move(nuevos));
}

void Servicio::RecibirEnviosPendientes() {
  std::vector<Registro> pendientes = std::move(envios_pendientes_);
  envios_pendientes_.clear();
  for (const Registro& registro : pendientes) {
    RecibirEnvio(registro);
  }
}

void Servicio::OlvidarEnviosViejos() {
  std::vector<Registro> mandar;
  std::vector<std::string> viejos;
  for (const Registro* registro : almacen_->DeTipo(kTipoEnvio)) {
    if (registro->borrado() ||
        registro->marca.dispositivo != almacen_->dispositivo()) {
      continue;
    }
    std::optional<base::DictValue> datos =
        base::JSONReader::ReadDict(*registro->valor, base::JSON_PARSE_RFC);
    const std::optional<double> cuando =
        datos ? datos->FindDouble("cuando") : std::nullopt;
    if (!cuando || base::Time::Now() -
                           base::Time::FromMillisecondsSinceUnixEpoch(
                               *cuando) >
                       kDuraEnvio) {
      viejos.push_back(registro->id);
    }
  }
  for (const std::string& id : viejos) {
    if (std::optional<Registro> lapida = almacen_->Borrar(kTipoEnvio, id)) {
      mandar.push_back(std::move(*lapida));
    }
  }
  if (!mandar.empty()) {
    MandarRegistros(mandar);
  }
}

void Servicio::VigilarListas() {
  listas_.clear();
  for (size_t i = 0; i < kListas.size(); ++i) {
    ::rumba::Almacen* lista = ::rumba::Almacen::Para(perfil_, kListas[i].almacen);
    if (!lista) {
      continue;
    }
    listas_.push_back(lista->AlCambiar(base::BindRepeating(
        &Servicio::AlCambiarLista, weak_factory_.GetWeakPtr(), i)));
    lista->AlCargar(base::BindOnce(&Servicio::AlCambiarLista,
                                   weak_factory_.GetWeakPtr(), i));
  }
}

void Servicio::AlCambiarLista(size_t cual) {
  if (aplicando_ || !almacen_ || !cargado_ ||
      perfil_->GetPrefs()->GetBoolean(kPrefRecienUnido)) {
    return;
  }
  ::rumba::Almacen* lista = ::rumba::Almacen::Para(perfil_, kListas[cual].almacen);
  // Sin leer aún, la lista parece vacía: se borraría todo en los demás.
  if (!lista || !lista->cargado()) {
    return;
  }
  const std::string tipo(kListas[cual].tipo);
  std::vector<Registro> mandar;
  std::set<std::string> aqui;
  for (const base::Value& elemento : lista->lista()) {
    if (!elemento.is_dict()) {
      continue;
    }
    const std::string* id = elemento.GetDict().FindString("id");
    if (!id || id->empty()) {
      continue;
    }
    aqui.insert(*id);
    base::DictValue copia = elemento.GetDict().Clone();
    copia.Remove("imagen");
    std::string texto;
    base::JSONWriter::Write(copia, &texto);
    if (std::optional<Registro> registro =
            almacen_->Cambiar(tipo, *id, std::move(texto))) {
      mandar.push_back(std::move(*registro));
    }
  }
  std::vector<std::string> borrados;
  for (const Registro* registro : almacen_->DeTipo(tipo)) {
    if (!registro->borrado() && !aqui.contains(registro->id)) {
      borrados.push_back(registro->id);
    }
  }
  for (const std::string& id : borrados) {
    if (std::optional<Registro> lapida = almacen_->Borrar(tipo, id)) {
      mandar.push_back(std::move(*lapida));
    }
  }
  if (mandar.empty()) {
    return;
  }
  MandarRegistros(mandar);
  guardado_.Start(FROM_HERE, base::Seconds(2),
                  base::BindOnce(&Servicio::GuardarAlmacen,
                                 weak_factory_.GetWeakPtr()));
}

void Servicio::AplicarLista(const Registro& registro) {
  const auto lista_de = std::ranges::find(kListas, registro.tipo, &Lista::tipo);
  if (lista_de == kListas.end()) {
    return;
  }
  ::rumba::Almacen* lista = ::rumba::Almacen::Para(perfil_, lista_de->almacen);
  if (!lista) {
    return;
  }
  std::optional<base::DictValue> valor;
  if (!registro.borrado()) {
    valor = base::JSONReader::ReadDict(*registro.valor, base::JSON_PARSE_RFC);
    if (!valor) {
      return;
    }
  }
  aplicando_ = true;
  lista->Cambiar(base::BindOnce(
      [](std::string id, std::optional<base::DictValue> valor,
         base::ListValue& elementos) {
        auto mismo = [&](const base::Value& v) {
          const std::string* suyo =
              v.is_dict() ? v.GetDict().FindString("id") : nullptr;
          return suyo && *suyo == id;
        };
        if (!valor) {
          elementos.EraseIf(mismo);
          return;
        }
        for (base::Value& v : elementos) {
          if (mismo(v)) {
            // La captura de una nota se queda en este equipo.
            if (const std::string* imagen = v.GetDict().FindString("imagen")) {
              valor->Set("imagen", *imagen);
            }
            v = base::Value(std::move(*valor));
            return;
          }
        }
        elementos.Append(std::move(*valor));
      },
      registro.id, std::move(valor)));
  aplicando_ = false;
}

void Servicio::VigilarAjustes() {
  ajustes_.Init(perfil_->GetPrefs());
  for (const std::string& nombre : Ajustes()) {
    ajustes_.Add(nombre, base::BindRepeating(&Servicio::AlCambiarAjuste,
                                             base::Unretained(this), nombre));
    // Lo que ya se había cambiado antes de unirse también viaja.
    if (!almacen_->Buscar(kTipoAjuste, nombre) &&
        !perfil_->GetPrefs()->FindPreference(nombre)->IsDefaultValue()) {
      AlCambiarAjuste(nombre);
    }
  }
}

void Servicio::AlCambiarAjuste(const std::string& nombre) {
  if (aplicando_ || !almacen_) {
    return;
  }
  std::string texto;
  base::JSONWriter::Write(perfil_->GetPrefs()->GetValue(nombre), &texto);
  if (std::optional<Registro> registro =
          almacen_->Cambiar(kTipoAjuste, nombre, std::move(texto))) {
    MandarRegistros({*registro});
    guardado_.Start(FROM_HERE, base::Seconds(2),
                    base::BindOnce(&Servicio::GuardarAlmacen,
                                   weak_factory_.GetWeakPtr()));
  }
}

void Servicio::AplicarLateral() {
  if (pendientes_.empty() || !Lateral().aplicar || !almacen_ ||
      base::TimeTicks::Now() - inicio_ < kEsperaLateral) {
    return;
  }
  if (!Lateral().aplicar(perfil_, pendientes_)) {
    return;  // Sin ventana: se vuelve a intentar en la próxima revisión.
  }
  std::set<std::pair<std::string, std::string>> llegados;
  for (const Registro& registro : pendientes_) {
    llegados.emplace(registro.tipo, registro.id);
  }
  pendientes_.clear();
  // Lo que ha llegado no se manda de vuelta, aunque al aplicarlo no quede
  // idéntico; lo demás de aquí, sí, en la próxima revisión.
  lateral::Conocidos conocidos;
  if (std::optional<lateral::Foto> foto = Lateral().hacer(perfil_, conocidos)) {
    lateral::Foto vista = ultima_foto_.value_or(lateral::Foto());
    for (auto& [clave, valor] : *foto) {
      if (llegados.contains(clave)) {
        vista[clave] = std::move(valor);
      }
    }
    ultima_foto_ = std::move(vista);
    ventanas_ = Lateral().ventanas(perfil_);
  }
}

void Servicio::RevisarLateral() {
  if (!almacen_ || !Lateral().hacer ||
      base::TimeTicks::Now() - inicio_ < kEsperaLateral ||
      perfil_->GetPrefs()->GetBoolean(kPrefRecienUnido) ||
      browser_shutdown::HasShutdownStarted()) {
    return;
  }
  if (!envios_pendientes_.empty()) {
    RecibirEnviosPendientes();
  }
  // Por si algo cambió mientras no se podía publicar (recién unido).
  for (size_t i = 0; i < kListas.size(); ++i) {
    AlCambiarLista(i);
  }
  if (!pendientes_.empty()) {
    AplicarLateral();
    return;
  }
  lateral::Conocidos conocidos;
  for (const Registro* registro : almacen_->DeTipo(lateral::kTipoEspacio)) {
    if (registro->borrado()) {
      continue;
    }
    if (std::optional<base::DictValue> valor = base::JSONReader::ReadDict(
            *registro->valor, base::JSON_PARSE_RFC)) {
      if (const std::string* nombre = valor->FindString("n")) {
        conocidos.emplace_back(registro->id, base::UTF8ToUTF16(*nombre));
      }
    }
  }
  std::optional<lateral::Foto> foto = Lateral().hacer(perfil_, conocidos);
  if (!foto || !contrasenas_ || !contrasenas_->Listas()) {
    return;
  }
  contrasenas_->Hacer(*foto);
  const int ventanas = Lateral().ventanas(perfil_);
  std::vector<Registro> mandar;
  for (const auto& [clave, valor] : *foto) {
    if (ultima_foto_) {
      const auto antes = ultima_foto_->find(clave);
      if (antes != ultima_foto_->end() && antes->second == valor) {
        continue;
      }
    }
    if (std::optional<Registro> registro =
            almacen_->Cambiar(clave.first, clave.second, valor)) {
      mandar.push_back(std::move(*registro));
    }
  }
  // Un espacio que ya no está se ha borrado, salvo que se haya cerrado su
  // ventana (o Rumba entero): entonces sigue existiendo. Un marcador que ya no
  // está se ha borrado siempre.
  if (ultima_foto_) {
    for (const auto& [clave, valor] : *ultima_foto_) {
      const bool borrable =
          clave.first == marcadores::kTipo ||
          clave.first == extensiones::kTipo ||
          clave.first == Contrasenas::kTipo ||
          (clave.first == lateral::kTipoEspacio && ventanas >= ventanas_);
      if (borrable && !foto->contains(clave)) {
        if (std::optional<Registro> registro =
                almacen_->Borrar(clave.first, clave.second)) {
          mandar.push_back(std::move(*registro));
        }
      }
    }
  }
  ultima_foto_ = std::move(foto);
  ventanas_ = ventanas;
  if (!mandar.empty()) {
    MandarRegistros(mandar);
    guardado_.Start(FROM_HERE, base::Seconds(2),
                    base::BindOnce(&Servicio::GuardarAlmacen,
                                   weak_factory_.GetWeakPtr()));
  }
}

std::vector<std::pair<std::string, std::string>>
Servicio::ExtensionesQueFaltan() const {
  std::vector<std::pair<std::string, std::string>> faltan;
  if (!almacen_ || !Lateral().instalada) {
    return faltan;
  }
  for (const Registro* registro : almacen_->DeTipo(extensiones::kTipo)) {
    if (registro->borrado() || Lateral().instalada(perfil_, registro->id)) {
      continue;
    }
    std::optional<base::DictValue> valor =
        base::JSONReader::ReadDict(*registro->valor, base::JSON_PARSE_RFC);
    const std::string* nombre = valor ? valor->FindString("n") : nullptr;
    faltan.emplace_back(registro->id, nombre ? *nombre : registro->id);
  }
  return faltan;
}

void Servicio::AnadirObservador(Observador* observador) {
  observadores_.AddObserver(observador);
}

void Servicio::QuitarObservador(Observador* observador) {
  observadores_.RemoveObserver(observador);
}

}  // namespace rumba::sincro
