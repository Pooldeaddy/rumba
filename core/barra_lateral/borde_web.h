#ifndef RUMBA_BARRA_LATERAL_BORDE_WEB_H_
#define RUMBA_BARRA_LATERAL_BORDE_WEB_H_

#include "ui/base/metadata/metadata_header_macros.h"
#include "ui/views/view.h"

namespace rumba {

// Línea fina alrededor de la web, del color de la ventana un poco más oscuro y
// con las esquinas redondeadas. Va detrás de la web y sobresale kBordeWeb por
// cada lado: así no hay nada encima de la web (los vídeos no gastan más) y la
// curva de fuera y la de dentro son paralelas.
class BordeWeb : public views::View {
  METADATA_HEADER(BordeWeb, views::View)

 public:
  BordeWeb();
  BordeWeb(const BordeWeb&) = delete;
  BordeWeb& operator=(const BordeWeb&) = delete;
  ~BordeWeb() override;

  // Lo pone (o lo quita, sin `web`) en el fondo de la ventana. `web`: la vista
  // de la web, o de las dos webs si está dividida.
  static void Colocar(views::View* fondo, const views::View* web);

  // views::View:
  void OnPaint(gfx::Canvas* lienzo) override;
  void OnThemeChanged() override;
};

}  // namespace rumba

#endif  // RUMBA_BARRA_LATERAL_BORDE_WEB_H_
