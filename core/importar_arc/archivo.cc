// Exportar e importar los espacios de Rumba en un archivo, para llevarlos a
// otro equipo hasta que haya sincronización propia. Ver
// docs/exportar-importar.md.

#include <memory>
#include <optional>
#include <string>
#include <utility>

#include "base/files/file_path.h"
#include "base/files/file_util.h"
#include "base/functional/bind.h"
#include "base/memory/scoped_refptr.h"
#include "base/memory/weak_ptr.h"
#include "base/strings/stringprintf.h"
#include "base/strings/utf_string_conversions.h"
#include "base/task/thread_pool.h"
#include "base/time/time.h"
#include "chrome/browser/download/download_prefs.h"
#include "chrome/browser/profiles/profile.h"
#include "chrome/browser/ui/browser_window/public/browser_window_interface.h"
#include "chrome/browser/ui/select_file_policy/chrome_select_file_policy.h"
#include "components/tabs/public/tab_interface.h"
#include "rumba/idioma/idioma.h"
#include "rumba/importar_arc/importar_arc.h"
#include "rumba/importar_arc/lector_arc.h"
#include "ui/base/base_window.h"
#include "ui/shell_dialogs/select_file_dialog.h"
#include "ui/shell_dialogs/select_file_dialog_listener.h"
#include "ui/shell_dialogs/selected_file_info.h"

namespace rumba::importar_arc {

namespace {

// Pide un archivo y se borra al terminar.
class Dialogo : public ui::SelectFileDialogListener {
 public:
  enum class Modo { kExportar, kHtml, kImportar, kRecuperar };

  static void Abrir(BrowserWindowInterface* ventana, Modo modo) {
    // Se borra a sí mismo cuando el diálogo termina.
    (new Dialogo(ventana, modo))->Mostrar();
  }

  void FileSelected(const ui::SelectedFileInfo& archivo, int) override {
    const base::FilePath ruta = archivo.path();
    if (Guarda() && ventana_) {
      const arc::Datos datos = DatosDeVentana(ventana_.get());
      std::string contenido =
          modo_ == Modo::kHtml
              ? arc::EscribirMarcadoresHtml(
                    datos,
                    base::UTF16ToUTF8(idioma::Texto(u"Pines", u"Pins")))
              : arc::EscribirArchivoRumba(datos);
      base::ThreadPool::PostTask(
          FROM_HERE, {base::MayBlock(), base::TaskPriority::USER_VISIBLE},
          base::BindOnce(
              [](base::FilePath ruta, std::string contenido) {
                base::WriteFile(ruta, contenido);
              },
              ruta, std::move(contenido)));
    } else if (!Guarda()) {
      base::ThreadPool::PostTaskAndReplyWithResult(
          FROM_HERE, {base::MayBlock(), base::TaskPriority::USER_VISIBLE},
          base::BindOnce(
              [](base::FilePath ruta) -> std::optional<arc::Datos> {
                std::string contenido;
                // Un archivo de espacios ocupa poco; 20 MB es de sobra.
                if (!base::ReadFileToStringWithMaxSize(ruta, &contenido,
                                                       20 * 1024 * 1024)) {
                  return std::nullopt;
                }
                return arc::LeerArchivoRumba(contenido);
              },
              ruta),
          base::BindOnce(
              [](base::WeakPtr<BrowserWindowInterface> ventana,
                 std::optional<arc::Datos> datos) {
                if (ventana && datos) {
                  ImportarDatos(ventana.get(), std::move(*datos));
                }
              },
              ventana_));
    }
    delete this;
  }

  void FileSelectionCanceled() override { delete this; }

 private:
  Dialogo(BrowserWindowInterface* ventana, Modo modo)
      : ventana_(ventana->GetWeakPtr()), modo_(modo) {}
  ~Dialogo() override = default;

  bool Guarda() const {
    return modo_ == Modo::kExportar || modo_ == Modo::kHtml;
  }

  void Mostrar() {
    tabs::TabInterface* pestana = ventana_->GetActiveTabInterface();
    dialogo_ = ui::SelectFileDialog::Create(
        this, std::make_unique<ChromeSelectFilePolicy>(
                  pestana ? pestana->GetContents() : nullptr));
    ui::SelectFileDialog::FileTypeInfo tipos;
    if (modo_ == Modo::kHtml) {
      tipos.extensions = {{FILE_PATH_LITERAL("html")}};
    } else {
      tipos.extensions = {{FILE_PATH_LITERAL("json")}};
    }
    tipos.include_all_files = !Guarda();

    base::FilePath inicio =
        DownloadPrefs::FromBrowserContext(ventana_->GetProfile())
            ->DownloadPath();
    if (Guarda()) {
      base::Time::Exploded hoy;
      base::Time::Now().LocalExplode(&hoy);
      inicio = inicio.AppendASCII(base::StringPrintf(
          "Rumba - %s - %04d-%02d-%02d.%s",
          modo_ == Modo::kHtml ? "favoritos" : "espacios", hoy.year, hoy.month,
          hoy.day_of_month, modo_ == Modo::kHtml ? "html" : "json"));
    }
    if (modo_ == Modo::kRecuperar) {
      inicio = CarpetaDeCopias(ventana_->GetProfile());
    }
    dialogo_->SelectFile(Guarda()
                             ? ui::SelectFileDialog::SELECT_SAVEAS_FILE
                             : ui::SelectFileDialog::SELECT_OPEN_FILE,
                         std::u16string(), inicio, &tipos, 1,
                         modo_ == Modo::kHtml ? FILE_PATH_LITERAL("html")
                                              : FILE_PATH_LITERAL("json"),
                         ventana_->GetWindow()->GetNativeWindow());
  }

  base::WeakPtr<BrowserWindowInterface> ventana_;
  const Modo modo_;
  scoped_refptr<ui::SelectFileDialog> dialogo_;
};

}  // namespace

void ExportarEspacios(BrowserWindowInterface* ventana) {
  Dialogo::Abrir(ventana, Dialogo::Modo::kExportar);
}

void ExportarFavoritos(BrowserWindowInterface* ventana) {
  Dialogo::Abrir(ventana, Dialogo::Modo::kHtml);
}

void ImportarEspacios(BrowserWindowInterface* ventana) {
  Dialogo::Abrir(ventana, Dialogo::Modo::kImportar);
}

void RecuperarEspacios(BrowserWindowInterface* ventana) {
  Dialogo::Abrir(ventana, Dialogo::Modo::kRecuperar);
}

}  // namespace rumba::importar_arc
