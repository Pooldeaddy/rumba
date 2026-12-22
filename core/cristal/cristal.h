// Lo que hay detrás de una ventana, desenfocado, con esquinas redondeadas a
// medida. El material que da Windows (DWMWA_SYSTEMBACKDROP_TYPE) solo admite
// esquinas de 8 px; este se pinta con Windows.UI.Composition, por debajo del
// contenido, y se recorta con el radio que se le pida.
//
// Es la única transparencia de Rumba: la llevan los menús (//ui/views) y la
// ventana (browser_desktop_window_tree_host_win.cc). Encima va siempre el mismo
// velo: el color de los menús con opacidad kOpacidadCristal (barra_lateral.h).

#ifndef RUMBA_CRISTAL_CRISTAL_H_
#define RUMBA_CRISTAL_CRISTAL_H_

#include <windows.h>

#include <windows.ui.composition.h>
#include <wrl/client.h>

#include <memory>

#include "base/time/time.h"
#include "ui/gfx/geometry/rect_f.h"

namespace rumba {

class Cristal {
 public:
  // Null si Windows no lo permite: quien lo pide pinta entonces un fondo liso.
  // La ventana tiene que dejar ver lo que hay debajo de su contenido.
  static std::unique_ptr<Cristal> Crear(HWND ventana);

  Cristal(const Cristal&) = delete;
  Cristal& operator=(const Cristal&) = delete;
  ~Cristal();

  // Ocupa toda la ventana y crece con ella. Las esquinas las recorta Windows.
  bool Llenar();

  // En píxeles de la ventana.
  void Colocar(const gfx::RectF& sitio, float radio);

  // Aparece poco a poco, bajando desde `subida` píxeles más arriba.
  void Aparecer(base::TimeDelta duracion, float subida);

 private:
  Cristal();

  gfx::RectF sitio_;
  Microsoft::WRL::ComPtr<ABI::Windows::UI::Composition::ICompositionTarget>
      destino_;
  Microsoft::WRL::ComPtr<ABI::Windows::UI::Composition::IVisual> visual_;
  Microsoft::WRL::ComPtr<ABI::Windows::UI::Composition::IRectangleClip>
      recorte_;
};

}  // namespace rumba

#endif  // RUMBA_CRISTAL_CRISTAL_H_
