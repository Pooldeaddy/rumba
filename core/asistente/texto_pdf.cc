#include "rumba/asistente/texto_pdf.h"

#include <memory>
#include <utility>

#include "base/functional/bind.h"
#include "base/memory/weak_ptr.h"
#include "base/strings/string_number_conversions.h"
#include "base/strings/string_util.h"
#include "components/pdf/browser/pdf_document_helper.h"
#include "content/public/browser/web_contents.h"

namespace rumba::asistente {
namespace {

constexpr int kMaxPaginas = 150;

struct Lectura {
  base::WeakPtr<content::WebContents> contenido;
  size_t maximo = 0;
  bool marcas = false;
  std::u16string texto;
  int pagina = 0;
  int vacias = 0;
  AlLeerPdf listo;
};

void Siguiente(std::unique_ptr<Lectura> lectura) {
  pdf::PDFDocumentHelper* ayudante =
      lectura->contenido ? pdf::PDFDocumentHelper::MaybeGetForFullPagePdf(
                               *lectura->contenido)
                         : nullptr;
  if (!ayudante || lectura->pagina >= kMaxPaginas || lectura->vacias >= 3 ||
      lectura->texto.size() >= lectura->maximo) {
    if (lectura->texto.size() > lectura->maximo) {
      lectura->texto.resize(lectura->maximo);
    }
    std::move(lectura->listo)
        .Run(std::move(lectura->texto), lectura->pagina - lectura->vacias);
    return;
  }
  const int pagina = lectura->pagina;
  ayudante->GetPageText(
      pagina, base::BindOnce(
                  [](std::unique_ptr<Lectura> lectura,
                     const std::u16string& texto) {
                    ++lectura->pagina;
                    if (base::TrimWhitespace(texto, base::TRIM_ALL).empty()) {
                      ++lectura->vacias;
                    } else {
                      lectura->vacias = 0;
                      if (lectura->marcas) {
                        lectura->texto +=
                            u"\n\n[Página " +
                            base::NumberToString16(lectura->pagina) + u"]\n";
                      } else if (!lectura->texto.empty()) {
                        lectura->texto += u"\n\n";
                      }
                      lectura->texto += texto;
                    }
                    Siguiente(std::move(lectura));
                  },
                  std::move(lectura)));
}

}  // namespace

bool EsPdf(content::WebContents* contenido) {
  return contenido && contenido->GetContentsMimeType() == "application/pdf";
}

void LeerTextoPdf(content::WebContents* contenido,
                  size_t maximo,
                  bool marcas,
                  AlLeerPdf listo) {
  pdf::PDFDocumentHelper* ayudante =
      EsPdf(contenido)
          ? pdf::PDFDocumentHelper::MaybeGetForFullPagePdf(*contenido)
          : nullptr;
  if (!ayudante) {
    std::move(listo).Run(std::u16string(), 0);
    return;
  }
  auto lectura = std::make_unique<Lectura>();
  lectura->contenido = contenido->GetWeakPtr();
  lectura->maximo = maximo;
  lectura->marcas = marcas;
  lectura->listo = std::move(listo);
  // Espera a que el PDF termine de cargar (si ya está, sigue al momento).
  ayudante->RegisterForDocumentLoadComplete(
      base::BindOnce(&Siguiente, std::move(lectura)));
}

}  // namespace rumba::asistente
