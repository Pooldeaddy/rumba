#ifndef RUMBA_BARRA_LATERAL_ETIQUETA_ARRASTRE_H_
#define RUMBA_BARRA_LATERAL_ETIQUETA_ARRASTRE_H_

#include <string>

#include "ui/base/metadata/metadata_header_macros.h"
#include "ui/views/view.h"

namespace gfx {
class Point;
}

namespace ui {
class ImageModel;
}

namespace rumba {

// La pestaña que se lleva sobre la web para dividir la vista: su icono y su
// nombre junto al puntero. Ver docs/vista-dividida.md.
class EtiquetaArrastre : public views::View {
  METADATA_HEADER(EtiquetaArrastre, views::View)

 public:
  EtiquetaArrastre(const ui::ImageModel& icono, const std::u16string& nombre);
  EtiquetaArrastre(const EtiquetaArrastre&) = delete;
  EtiquetaArrastre& operator=(const EtiquetaArrastre&) = delete;
  ~EtiquetaArrastre() override;

  // `punto`, en coordenadas de la vista que la contiene, de la que no se sale.
  void Seguir(const gfx::Point& punto);
};

}  // namespace rumba

#endif  // RUMBA_BARRA_LATERAL_ETIQUETA_ARRASTRE_H_
