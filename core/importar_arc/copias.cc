// Copias automáticas de los espacios de un perfil, por si se pierden: archivos
// de espacios de Rumba en la carpeta «Copias de espacios» del perfil. Se
// recuperan desde la barra de comandos. Ver docs/exportar-importar.md.

#include <algorithm>
#include <cstdint>
#include <iterator>
#include <optional>
#include <string>
#include <utility>
#include <vector>

#include "base/files/file.h"
#include "base/files/file_enumerator.h"
#include "base/files/file_path.h"
#include "base/files/file_util.h"
#include "base/files/important_file_writer.h"
#include "base/functional/bind.h"
#include "base/memory/scoped_refptr.h"
#include "base/no_destructor.h"
#include "base/strings/stringprintf.h"
#include "base/task/sequenced_task_runner.h"
#include "base/task/thread_pool.h"
#include "base/time/time.h"
#include "chrome/browser/profiles/profile.h"
#include "chrome/browser/sessions/session_restore.h"
#include "chrome/browser/ui/browser_window/public/browser_window_interface.h"
#include "chrome/browser/ui/browser_window/public/browser_window_interface_iterator.h"
#include "chrome/browser/ui/tabs/tab_strip_model.h"
#include "rumba/importar_arc/importar_arc.h"
#include "rumba/importar_arc/lector_arc.h"

namespace rumba::importar_arc {
namespace {

// Entre dos copias, si no hay prisa y si la hay.
constexpr base::TimeDelta kEntreCopias = base::Hours(6);
constexpr base::TimeDelta kEntreUrgentes = base::Minutes(2);

const scoped_refptr<base::SequencedTaskRunner>& Archivo() {
  static const base::NoDestructor<scoped_refptr<base::SequencedTaskRunner>>
      archivo(base::ThreadPool::CreateSequencedTaskRunner(
          {base::MayBlock(), base::TaskPriority::USER_VISIBLE,
           base::TaskShutdownBehavior::BLOCK_SHUTDOWN}));
  return *archivo;
}

void Guardar(const base::FilePath& carpeta, std::string contenido, bool ya) {
  std::vector<arc::CopiaGuardada> copias;
  base::FilePath ultima;
  base::Time cuando;
  base::FileEnumerator archivos(carpeta, /*recursive=*/false,
                                base::FileEnumerator::FILES,
                                FILE_PATH_LITERAL("*.json"));
  for (base::FilePath ruta = archivos.Next(); !ruta.empty();
       ruta = archivos.Next()) {
    const base::FileEnumerator::FileInfo info = archivos.GetInfo();
    copias.push_back({ruta.BaseName().AsUTF8Unsafe(), info.GetSize()});
    if (ultima.empty() || ruta.BaseName() > ultima.BaseName()) {
      ultima = ruta;
      cuando = info.GetLastModifiedTime();
    }
  }
  const base::Time ahora = base::Time::Now();
  if (!ultima.empty()) {
    const base::TimeDelta hace = ahora - cuando;
    if (hace >= base::TimeDelta() &&
        hace < (ya ? kEntreUrgentes : kEntreCopias)) {
      return;
    }
    std::string anterior;
    if (base::ReadFileToString(ultima, &anterior) && anterior == contenido) {
      return;
    }
  }
  base::Time::Exploded hoy;
  ahora.LocalExplode(&hoy);
  const std::string nombre = base::StringPrintf(
      "%04d-%02d-%02d %02d%02d%02d.json", hoy.year, hoy.month,
      hoy.day_of_month, hoy.hour, hoy.minute, hoy.second);
  if (!base::CreateDirectory(carpeta) ||
      !base::ImportantFileWriter::WriteFileAtomically(
          carpeta.AppendASCII(nombre), contenido)) {
    return;
  }
  copias.push_back({nombre, static_cast<int64_t>(contenido.size())});
  for (const std::string& vieja : arc::CopiasQueSobran(std::move(copias))) {
    base::DeleteFile(carpeta.Append(base::FilePath::FromUTF8Unsafe(vieja)));
  }
}

}  // namespace

base::FilePath CarpetaDeCopias(Profile* perfil) {
  return perfil->GetPath().Append(FILE_PATH_LITERAL("Copias de espacios"));
}

void CopiarEspacios(Profile* perfil, bool ya) {
  if (SessionRestore::IsRestoring(perfil)) {
    return;
  }
  std::optional<arc::Datos> datos;
  bool cerrando = false;
  ForEachCurrentBrowserWindowInterfaceOrderedByActivation(
      [&](BrowserWindowInterface* ventana) {
        if (ventana->GetProfile() != perfil ||
            ventana->GetType() != BrowserWindowInterface::Type::TYPE_NORMAL ||
            !ventana->GetTabStripModel()->group_model()) {
          return true;
        }
        cerrando |= ventana->GetTabStripModel()->closing_all();
        arc::Datos suyos = DatosDeVentana(ventana);
        if (!datos) {
          datos = std::move(suyos);
          return true;
        }
        std::ranges::move(suyos.espacios, std::back_inserter(datos->espacios));
        if (datos->favoritos.empty()) {
          datos->favoritos = std::move(suyos.favoritos);
        }
        return true;
      });
  if (!datos || cerrando) {
    return;
  }
  // Sin nada fijado no hay nada que recuperar.
  bool algo = !datos->favoritos.empty();
  for (const arc::Espacio& espacio : datos->espacios) {
    algo |= !espacio.fijadas.empty();
  }
  if (algo) {
    Archivo()->PostTask(FROM_HERE,
                        base::BindOnce(&Guardar, CarpetaDeCopias(perfil),
                                       arc::EscribirArchivoRumba(*datos), ya));
  }
}

}  // namespace rumba::importar_arc
