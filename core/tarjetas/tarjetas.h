// Tarjetas del pie del lateral, sobre el mini reproductor: la próxima reunión
// del calendario («Revisión · en 3 min», con «Unirse») y la nota de la web que
// se está viendo. Ver docs/calendario.md y docs/notas.md.
//
// Va en VerticalTabStripBottomContainer.

#ifndef RUMBA_TARJETAS_TARJETAS_H_
#define RUMBA_TARJETAS_TARJETAS_H_

#include <optional>
#include <set>
#include <string>
#include <vector>

#include "base/callback_list.h"
#include "base/memory/raw_ptr.h"
#include "base/memory/weak_ptr.h"
#include "base/timer/timer.h"
#include "chrome/browser/ui/tabs/tab_strip_model_observer.h"
#include "ui/base/metadata/metadata_header_macros.h"
#include "ui/views/view.h"
#include "url/gurl.h"

class BrowserWindowInterface;
class TabStripModel;

namespace views {
class Button;
class Label;
class MdTextButton;
}  // namespace views

namespace rumba {

namespace notas {
struct Nota;
}

class TarjetasLateral : public views::View, public TabStripModelObserver {
  METADATA_HEADER(TarjetasLateral, views::View)

 public:
  explicit TarjetasLateral(BrowserWindowInterface* browser);
  TarjetasLateral(const TarjetasLateral&) = delete;
  TarjetasLateral& operator=(const TarjetasLateral&) = delete;
  ~TarjetasLateral() override;

  void PonerPlegado(bool plegado);

  // TabStripModelObserver:
  void OnTabStripModelChanged(TabStripModel* modelo,
                              const TabStripModelChange& cambio,
                              const TabStripSelectionChange& seleccion) override;
  void OnTabChangedAt(tabs::TabInterface* tab,
                      TabChangeType change_type) override;

 private:
  class Tarjeta;

  void PintarReunion();
  void RevisarNota();
  void AlTenerNotas(std::vector<notas::Nota> todas);
  void Unirse();
  void QuitarReunion();
  void AbrirCalendario();
  void AbrirNota();
  void Pintar();

  raw_ptr<BrowserWindowInterface> browser_;
  raw_ptr<TabStripModel> modelo_;
  bool plegado_ = false;

  raw_ptr<Tarjeta> reunion_ = nullptr;
  raw_ptr<views::MdTextButton> unirse_ = nullptr;
  GURL enlace_;
  std::string reunion_actual_;
  std::set<std::string> quitadas_;

  raw_ptr<Tarjeta> nota_ = nullptr;
  std::string id_nota_;
  std::string host_;

  base::RepeatingTimer reloj_;
  base::CallbackListSubscription aviso_calendario_;
  base::CallbackListSubscription aviso_notas_;
  base::WeakPtrFactory<TarjetasLateral> weak_factory_{this};
};

}  // namespace rumba

#endif  // RUMBA_TARJETAS_TARJETAS_H_
