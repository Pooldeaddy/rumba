#include "rumba/captura/captura.h"

#include <optional>
#include <utility>

#include "base/files/file_util.h"
#include "base/functional/bind.h"
#include "base/json/json_reader.h"
#include "base/json/json_writer.h"
#include "base/strings/string_util.h"
#include "base/strings/utf_string_conversions.h"
#include "base/task/thread_pool.h"
#include "base/values.h"
#include "components/viz/common/frame_sinks/copy_output_result.h"
#include "content/public/browser/browser_context.h"
#include "content/public/browser/render_widget_host_view.h"
#include "content/public/browser/web_contents.h"
#include "third_party/skia/include/core/SkBitmap.h"
#include "ui/gfx/codec/png_codec.h"

namespace rumba::captura {
namespace {

constexpr base::FilePath::CharType kCarpeta[] =
    FILE_PATH_LITERAL("Rumba Capturas");
constexpr char kPendiente[] = "pendiente";

constexpr base::TaskTraits kDisco = {base::MayBlock(),
                                     base::TaskPriority::USER_VISIBLE,
                                     base::TaskShutdownBehavior::BLOCK_SHUTDOWN};

base::FilePath Carpeta(const base::FilePath& perfil) {
  return perfil.Append(kCarpeta);
}

// Solo letras, cifras y guiones: un id no puede salirse de la carpeta.
bool IdValido(const std::string& id) {
  if (id.empty() || id.size() > 64) {
    return false;
  }
  for (char c : id) {
    if (!base::IsAsciiAlphaNumeric(c) && c != '-') {
      return false;
    }
  }
  return true;
}

base::FilePath Imagen(const base::FilePath& perfil, const std::string& id) {
  return Carpeta(perfil).AppendASCII(id + ".png");
}

bool Escribir(base::FilePath perfil,
              SkBitmap mapa,
              std::string titulo,
              std::string url) {
  std::optional<std::vector<uint8_t>> png =
      gfx::PNGCodec::EncodeBGRASkBitmap(mapa, /*discard_transparency=*/true);
  if (!png || !base::CreateDirectory(Carpeta(perfil))) {
    return false;
  }
  base::DictValue datos;
  datos.Set("titulo", std::move(titulo));
  datos.Set("url", std::move(url));
  return base::WriteFile(Imagen(perfil, kPendiente), *png) &&
         base::WriteFile(Carpeta(perfil).AppendASCII("pendiente.json"),
                         base::WriteJson(datos).value_or("{}"));
}

}  // namespace

void Capturar(content::WebContents* web,
              base::OnceCallback<void(bool)> listo) {
  content::RenderWidgetHostView* vista =
      web ? web->GetRenderWidgetHostView() : nullptr;
  if (!vista) {
    std::move(listo).Run(false);
    return;
  }
  const base::FilePath perfil = web->GetBrowserContext()->GetPath();
  std::string titulo = base::UTF16ToUTF8(web->GetTitle());
  std::string url = web->GetLastCommittedURL().spec();
  vista->CopyFromSurface(
      gfx::Rect(), gfx::Size(), base::Seconds(5),
      base::BindOnce(
          [](base::FilePath perfil, std::string titulo, std::string url,
             base::OnceCallback<void(bool)> listo,
             const content::CopyFromSurfaceResult& resultado) {
            if (!resultado.has_value() || resultado->bitmap.drawsNothing()) {
              std::move(listo).Run(false);
              return;
            }
            base::ThreadPool::PostTaskAndReplyWithResult(
                FROM_HERE, kDisco,
                base::BindOnce(&Escribir, std::move(perfil),
                               resultado->bitmap, std::move(titulo),
                               std::move(url)),
                std::move(listo));
          },
          perfil, std::move(titulo), std::move(url), std::move(listo)));
}

void LeerPendiente(const base::FilePath& perfil,
                   base::OnceCallback<void(Pendiente)> listo) {
  base::ThreadPool::PostTaskAndReplyWithResult(
      FROM_HERE, kDisco,
      base::BindOnce(
          [](base::FilePath perfil) {
            Pendiente pendiente;
            pendiente.png = base::ReadFileToBytes(Imagen(perfil, kPendiente))
                                .value_or(std::vector<uint8_t>());
            std::string json;
            if (base::ReadFileToString(
                    Carpeta(perfil).AppendASCII("pendiente.json"), &json)) {
              if (std::optional<base::DictValue> datos =
                      base::JSONReader::ReadDict(json, base::JSON_PARSE_RFC)) {
                if (const std::string* t = datos->FindString("titulo")) {
                  pendiente.titulo = *t;
                }
                if (const std::string* u = datos->FindString("url")) {
                  pendiente.url = *u;
                }
              }
            }
            return pendiente;
          },
          perfil),
      std::move(listo));
}

void GuardarImagen(const base::FilePath& perfil,
                   const std::string& id,
                   std::vector<uint8_t> png) {
  if (!IdValido(id)) {
    return;
  }
  base::ThreadPool::PostTask(
      FROM_HERE, kDisco,
      base::BindOnce(
          [](base::FilePath perfil, std::string id, std::vector<uint8_t> png) {
            if (base::CreateDirectory(Carpeta(perfil)) &&
                base::WriteFile(Imagen(perfil, id), png)) {
              base::DeleteFile(Imagen(perfil, kPendiente));
              base::DeleteFile(Carpeta(perfil).AppendASCII("pendiente.json"));
            }
          },
          perfil, id, std::move(png)));
}

void LeerImagen(const base::FilePath& perfil,
                const std::string& id,
                base::OnceCallback<void(std::vector<uint8_t>)> listo) {
  if (!IdValido(id)) {
    std::move(listo).Run({});
    return;
  }
  base::ThreadPool::PostTaskAndReplyWithResult(
      FROM_HERE, kDisco,
      base::BindOnce(
          [](base::FilePath ruta) {
            return base::ReadFileToBytes(ruta).value_or(
                std::vector<uint8_t>());
          },
          Imagen(perfil, id)),
      std::move(listo));
}

void BorrarImagen(const base::FilePath& perfil, const std::string& id) {
  if (!IdValido(id)) {
    return;
  }
  base::ThreadPool::PostTask(
      FROM_HERE, kDisco,
      base::BindOnce(base::IgnoreResult(&base::DeleteFile),
                     Imagen(perfil, id)));
}

}  // namespace rumba::captura
