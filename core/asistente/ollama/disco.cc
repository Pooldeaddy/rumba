#include "rumba/asistente/ollama/disco.h"

#include <algorithm>
#include <array>
#include <utility>
#include <vector>

#include "base/base_paths.h"
#include "base/files/file_enumerator.h"
#include "base/files/file_util.h"
#include "base/functional/bind.h"
#include "base/path_service.h"
#include "base/process/launch.h"
#include "base/strings/string_number_conversions.h"
#include "base/strings/string_util.h"
#include "base/system/sys_info.h"
#include "base/threading/platform_thread.h"
#include "base/time/time.h"
#include "rumba/asistente/ollama/version.h"
#include "third_party/zlib/google/zip.h"

#if BUILDFLAG(IS_WIN)
#include <windows.h>

#include <dxgi.h>
#include <wrl/client.h>

#include "base/strings/utf_string_conversions.h"
#elif BUILDFLAG(IS_MAC)
#include <unistd.h>

#include "base/posix/eintr_wrapper.h"
#include "base/process/kill.h"
#endif

namespace rumba::asistente {
namespace {

constexpr int64_t kGB = 1000 * 1000 * 1000;

constexpr auto kModelos = std::to_array<Modelo>({
    {"granite4:3b", "Granite 4 (3B)", 2099520968},
    {"ministral-3:3b", "Ministral 3 (3B)", 2953840294},
    {"ministral-3:8b", "Ministral 3 (8B)", 6022236102},
});

// Se crea al acabar de sacar el programa: sin él, la carpeta está a medias.
constexpr base::FilePath::CharType kMarca[] = FILE_PATH_LITERAL("completo");
#if BUILDFLAG(IS_WIN)
constexpr base::FilePath::CharType kPrograma[] =
    FILE_PATH_LITERAL("ollama.exe");
constexpr char kExtension[] = ".zip";
#else
constexpr base::FilePath::CharType kPrograma[] = FILE_PATH_LITERAL("ollama");
constexpr char kExtension[] = ".tgz";
#endif

base::FilePath CarpetaVersion(const base::FilePath& carpeta) {
  return carpeta.AppendASCII("programa").AppendASCII(kVersionOllama);
}

// El programa dentro de la carpeta de una versión, si está entero.
base::FilePath ProgramaEn(const base::FilePath& version) {
  const base::FilePath programa = version.Append(kPrograma);
  return base::PathExists(version.Append(kMarca)) && base::PathExists(programa)
             ? programa
             : base::FilePath();
}

int64_t MemoriaGrafica() {
  int64_t mayor = 0;
#if BUILDFLAG(IS_WIN)
  Microsoft::WRL::ComPtr<IDXGIFactory1> fabrica;
  if (FAILED(::CreateDXGIFactory1(IID_PPV_ARGS(&fabrica)))) {
    return 0;
  }
  Microsoft::WRL::ComPtr<IDXGIAdapter1> tarjeta;
  for (UINT i = 0; SUCCEEDED(fabrica->EnumAdapters1(i, &tarjeta)); ++i) {
    DXGI_ADAPTER_DESC1 datos = {};
    if (SUCCEEDED(tarjeta->GetDesc1(&datos)) &&
        !(datos.Flags & DXGI_ADAPTER_FLAG_SOFTWARE)) {
      mayor = std::max(mayor, static_cast<int64_t>(datos.DedicatedVideoMemory));
    }
    tarjeta.Reset();
  }
#elif BUILDFLAG(IS_MAC) && defined(ARCH_CPU_ARM64)
  // La memoria es la misma para todo. Se cuenta la mitad: el resto hace falta
  // para el sistema y las pestañas.
  mayor = base::SysInfo::AmountOfTotalPhysicalMemory().InBytes() / 2;
#endif
  return mayor;
}

// Saca el paquete en `destino`. Se para si se pide.
bool Desempaquetar(const base::FilePath& paquete,
                   const base::FilePath& destino,
                   scoped_refptr<Parada> parada) {
#if BUILDFLAG(IS_MAC)
  // El de Mac es un .tgz: lo abre el tar del sistema.
  base::CommandLine orden(base::FilePath("/usr/bin/tar"));
  orden.AppendArg("-xzf");
  orden.AppendArgPath(paquete);
  orden.AppendArg("-C");
  orden.AppendArgPath(destino);
  base::Process tar = base::LaunchProcess(orden, base::LaunchOptions());
  if (!tar.IsValid()) {
    return false;
  }
  int salida = -1;
  while (!tar.WaitForExitWithTimeout(base::Milliseconds(200), &salida)) {
    if (parada->data.IsSet()) {
      tar.Terminate(1, /*wait=*/true);
      return false;
    }
  }
  return salida == 0;
#else
  return zip::Unzip(
      paquete, destino,
      {.filter = base::BindRepeating(
           [](scoped_refptr<Parada> parada, const base::FilePath&) {
             return !parada->data.IsSet();
           },
           parada)});
#endif
}

// Borra con reintentos: el antivirus o un programa recién cerrado pueden tener
// los archivos cogidos un momento.
bool BorrarCarpeta(const base::FilePath& carpeta) {
  for (int i = 0; i < 20; ++i) {
    if (base::DeletePathRecursively(carpeta)) {
      return true;
    }
    base::PlatformThread::Sleep(base::Milliseconds(250));
  }
  return false;
}

}  // namespace

base::span<const Modelo> Modelos() {
  return kModelos;
}

const Modelo& ModeloPara(int64_t grafica, int64_t memoria) {
  // Lo primero es que conteste rápido: en el navegador se pregunta mucho y
  // poco cada vez. El de 14B era bastante más lento y no compensaba. Windows
  // cuenta algo menos de lo que anuncia la tarjeta.
  if (grafica >= 9.5 * kGB) {
    return kModelos[2];
  }
  return memoria >= 7.5 * kGB || grafica >= 3.5 * kGB ? kModelos[1]
                                                      : kModelos[0];
}

int ContextoPara(int64_t grafica) {
  return grafica >= 10 * kGB ? 16384 : 8192;
}

base::FilePath RutaDescarga(const base::FilePath& carpeta) {
  // Con la versión: si cambia, lo que hubiera a medias no sirve.
  return carpeta.AppendASCII(std::string("descarga-") + kVersionOllama +
                             kExtension);
}

base::FilePath RutaModelos(const base::FilePath& carpeta) {
  return carpeta.AppendASCII("modelos");
}

Equipo MirarEquipo(const base::FilePath& carpeta) {
  Equipo equipo;
  equipo.grafica = MemoriaGrafica();
  equipo.memoria = base::SysInfo::AmountOfTotalPhysicalMemory().InBytes();
  // La carpeta puede no existir aún; la de arriba, sí.
  equipo.libre =
      base::SysInfo::AmountOfFreeDiskSpace(carpeta.DirName()).value_or(0);
  equipo.nuestro = ProgramaEn(CarpetaVersion(carpeta));
  equipo.al_dia = !equipo.nuestro.empty();
  if (equipo.nuestro.empty()) {
    base::FileEnumerator otras(carpeta.AppendASCII("programa"), false,
                               base::FileEnumerator::DIRECTORIES);
    for (base::FilePath r = otras.Next(); !r.empty() && equipo.nuestro.empty();
         r = otras.Next()) {
      equipo.nuestro = ProgramaEn(r);
    }
  }
  if (base::PathExists(carpeta)) {
    equipo.ocupa = base::ComputeDirectorySize(carpeta);
  }
  equipo.a_medias = base::GetFileSize(RutaDescarga(carpeta)).value_or(0);
#if BUILDFLAG(IS_WIN)
  base::FilePath local;
  if (base::PathService::Get(base::DIR_LOCAL_APP_DATA, &local)) {
    const base::FilePath suyo = local.AppendASCII("Programs")
                                    .AppendASCII("Ollama")
                                    .Append(kPrograma);
    if (base::PathExists(suyo)) {
      equipo.suyo = suyo;
    }
  }
#elif BUILDFLAG(IS_MAC)
  for (const char* sitio :
       {"/Applications/Ollama.app/Contents/Resources/ollama",
        "/opt/homebrew/bin/ollama", "/usr/local/bin/ollama"}) {
    if (base::PathExists(base::FilePath(sitio))) {
      equipo.suyo = base::FilePath(sitio);
      break;
    }
  }
#endif
  return equipo;
}

Descarga::Descarga(const base::FilePath& ruta) : ruta_(ruta) {}
Descarga::~Descarga() = default;

std::optional<int64_t> Descarga::Abrir() {
  if (!base::CreateDirectory(ruta_.DirName())) {
    return std::nullopt;
  }
  archivo_.Initialize(ruta_, base::File::FLAG_OPEN_ALWAYS |
                                 base::File::FLAG_READ |
                                 base::File::FLAG_WRITE);
  if (!archivo_.IsValid()) {
    return std::nullopt;
  }
  // La huella es de todo el archivo: hay que repasar lo que ya estaba.
  std::vector<uint8_t> trozo(1024 * 1024);
  while (true) {
    const std::optional<size_t> leidos = archivo_.ReadAtCurrentPos(trozo);
    if (!leidos) {
      return std::nullopt;
    }
    if (*leidos == 0) {
      return escritos_;
    }
    huella_.Update(base::span(trozo).first(*leidos));
    escritos_ += *leidos;
  }
}

bool Descarga::Escribir(const std::string& datos) {
  if (!archivo_.WriteAtCurrentPosAndCheck(base::as_byte_span(datos))) {
    return false;
  }
  huella_.Update(datos);
  escritos_ += datos.size();
  return true;
}

bool Descarga::Reiniciar() {
  huella_ = crypto::hash::Hasher(crypto::hash::kSha256);
  escritos_ = 0;
  return archivo_.SetLength(0) &&
         archivo_.Seek(base::File::FROM_BEGIN, 0) == 0;
}

bool Descarga::Comprobar(int64_t bytes, const std::string& sha256) {
  std::array<uint8_t, crypto::hash::kSha256Size> huella;
  huella_.Finish(huella);
  archivo_.Close();
  if (escritos_ == bytes && base::EqualsCaseInsensitiveASCII(
                                base::HexEncode(huella), sha256)) {
    return true;
  }
  base::DeleteFile(ruta_);
  return false;
}

bool Extraer(const base::FilePath& carpeta, scoped_refptr<Parada> parada) {
  const base::FilePath version = CarpetaVersion(carpeta);
  const base::FilePath zip = RutaDescarga(carpeta);
  // También quita las versiones de antes.
  if (!BorrarCarpeta(version.DirName()) || !base::CreateDirectory(version)) {
    return false;
  }
  const bool bien = Desempaquetar(zip, version, parada);
  if (!bien || parada->data.IsSet() ||
      !base::PathExists(version.Append(kPrograma)) ||
      !base::WriteFile(version.Append(kMarca), kVersionOllama)) {
    BorrarCarpeta(version);
    return false;
  }
  base::DeleteFile(zip);
  return true;
}

Servidor::Servidor() = default;
Servidor::Servidor(Servidor&&) = default;
#if BUILDFLAG(IS_MAC)
Servidor& Servidor::operator=(Servidor&& otro) {
  if (this != &otro) {
    Servidor viejo(std::move(*this));  // se cierra al salir
    proceso = std::move(otro.proceso);
    vida = std::move(otro.vida);
  }
  return *this;
}
Servidor::~Servidor() {
  vida.reset();
  if (proceso.IsValid()) {
    // Ya se está cerrando; esto recoge el proceso y, si no acaba, lo fuerza.
    base::EnsureProcessTerminated(std::move(proceso));
  }
}
#else
Servidor& Servidor::operator=(Servidor&&) = default;
Servidor::~Servidor() = default;
#endif

bool Servidor::Vivo() const {
  return proceso.IsValid() &&
         !proceso.WaitForExitWithTimeout(base::TimeDelta(), nullptr);
}

Servidor Lanzar(const base::FilePath& programa,
                const std::string& direccion,
                const base::FilePath& modelos,
                int contexto) {
  Servidor servidor;
#if BUILDFLAG(IS_WIN)
  servidor.grupo.Set(::CreateJobObjectW(nullptr, nullptr));
  JOBOBJECT_EXTENDED_LIMIT_INFORMATION limites = {};
  limites.BasicLimitInformation.LimitFlags = JOB_OBJECT_LIMIT_KILL_ON_JOB_CLOSE;
  if (!servidor.grupo.is_valid() ||
      !::SetInformationJobObject(servidor.grupo.get(),
                                 JobObjectExtendedLimitInformation, &limites,
                                 sizeof(limites))) {
    return Servidor();
  }
  base::LaunchOptions opciones;
  opciones.start_hidden = true;
  opciones.feedback_cursor_off = true;
  opciones.job_handle = servidor.grupo.get();
  opciones.current_directory = programa.DirName();
  opciones.environment[L"OLLAMA_HOST"] = base::ASCIIToWide(direccion);
  opciones.environment[L"OLLAMA_CONTEXT_LENGTH"] =
      base::NumberToWString(contexto);
  // Para que conteste deprisa: el modelo se queda cargado un buen rato (si
  // no, a los 5 minutos se descarga y la siguiente pregunta espera a que
  // vuelva), una sola conversación a la vez (con varias, Ollama reserva
  // memoria para todas y parte del modelo acaba en el procesador) y la
  // atención rápida, que además gasta la mitad de memoria por cada letra.
  opciones.environment[L"OLLAMA_KEEP_ALIVE"] = L"30m";
  opciones.environment[L"OLLAMA_NUM_PARALLEL"] = L"1";
  opciones.environment[L"OLLAMA_MAX_LOADED_MODELS"] = L"1";
  opciones.environment[L"OLLAMA_FLASH_ATTENTION"] = L"1";
  opciones.environment[L"OLLAMA_KV_CACHE_TYPE"] = L"q8_0";
  // Nada de modelos en la nube: lo que se pregunta no sale del equipo.
  opciones.environment[L"OLLAMA_NO_CLOUD"] = L"1";
  if (!modelos.empty()) {
    base::CreateDirectory(modelos);
    opciones.environment[L"OLLAMA_MODELS"] = modelos.value();
  }
  base::CommandLine orden(programa);
  orden.AppendArg("serve");
  servidor.proceso = base::LaunchProcess(orden, opciones);
#elif BUILDFLAG(IS_MAC)
  int tubo[2];
  if (HANDLE_EINTR(pipe(tubo)) != 0) {
    return Servidor();
  }
  base::ScopedFD lectura(tubo[0]);
  servidor.vida.reset(tubo[1]);
  base::LaunchOptions opciones;
  opciones.current_directory = programa.DirName();
  opciones.fds_to_remap.emplace_back(lectura.get(), STDIN_FILENO);
  // Lo mismo que en Windows; los motivos están arriba.
  opciones.environment["OLLAMA_HOST"] = direccion;
  opciones.environment["OLLAMA_CONTEXT_LENGTH"] =
      base::NumberToString(contexto);
  opciones.environment["OLLAMA_KEEP_ALIVE"] = "30m";
  opciones.environment["OLLAMA_NUM_PARALLEL"] = "1";
  opciones.environment["OLLAMA_MAX_LOADED_MODELS"] = "1";
  opciones.environment["OLLAMA_FLASH_ATTENTION"] = "1";
  opciones.environment["OLLAMA_KV_CACHE_TYPE"] = "q8_0";
  opciones.environment["OLLAMA_NO_CLOUD"] = "1";
  if (!modelos.empty()) {
    base::CreateDirectory(modelos);
    opciones.environment["OLLAMA_MODELS"] = modelos.value();
  }
  // En Mac no hay grupos que se cierren solos. Un vigilante espera a que se
  // cierre la tubería (al soltar Servidor, o si Rumba desaparece) y entonces
  // cierra Ollama, que toma el sitio de este mismo proceso.
  base::CommandLine orden(base::FilePath("/bin/sh"));
  orden.AppendArg("-c");
  orden.AppendArg(
      "exec 3<&0 </dev/null >/dev/null 2>&1; "
      "( cat <&3; case \"$(ps -o comm= -p $$)\" in *ollama) kill $$;; esac ) & "
      "exec 3<&-; exec \"$0\" serve");
  orden.AppendArgPath(programa);
  servidor.proceso = base::LaunchProcess(orden, opciones);
#endif
  return servidor;
}

bool Borrar(const base::FilePath& carpeta) {
  return BorrarCarpeta(carpeta);
}

}  // namespace rumba::asistente
