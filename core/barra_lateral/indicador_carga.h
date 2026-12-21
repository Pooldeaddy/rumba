#ifndef RUMBA_BARRA_LATERAL_INDICADOR_CARGA_H_
#define RUMBA_BARRA_LATERAL_INDICADOR_CARGA_H_

#include "base/memory/raw_ptr.h"
#include "base/timer/timer.h"
#include "ui/base/metadata/metadata_header_macros.h"
#include "ui/views/view.h"

namespace rumba {

// Trazo corto que va y viene por el borde de abajo de la barra de direcciones
// mientras carga la web. Lo mueve el compositor: no se repinta nada.
class IndicadorCarga : public views::View {
  METADATA_HEADER(IndicadorCarga, views::View)

 public:
  static constexpr int kAlto = 2;

  IndicadorCarga();
  IndicadorCarga(const IndicadorCarga&) = delete;
  IndicadorCarga& operator=(const IndicadorCarga&) = delete;
  ~IndicadorCarga() override;

  // Dónde va, con la barra de direcciones en `direccion`: pegado por dentro a
  // su borde de abajo, sin llegar a las curvas.
  static gfx::Rect Sitio(const gfx::Rect& direccion);

  // `ya`: sin esperas ni fundidos (al cambiar de pestaña).
  void SetCargando(bool cargando, bool ya);

  // views::View:
  void OnBoundsChanged(const gfx::Rect& antes) override;
  void OnThemeChanged() override;

 private:
  void Mostrar();
  void Mover();
  void Parar();

  bool cargando_ = false;
  // Las cargas muy cortas no llegan a enseñarlo.
  base::OneShotTimer espera_;
  raw_ptr<views::View> trazo_ = nullptr;
};

}  // namespace rumba

#endif  // RUMBA_BARRA_LATERAL_INDICADOR_CARGA_H_
