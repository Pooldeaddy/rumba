#ifndef RUMBA_ESPACIOS_SELECTOR_ESPACIOS_H_
#define RUMBA_ESPACIOS_SELECTOR_ESPACIOS_H_

#include <map>
#include <memory>
#include <optional>

#include "base/callback_list.h"
#include "base/memory/raw_ptr.h"
#include "base/memory/weak_ptr.h"
#include "base/timer/timer.h"
#include "chrome/browser/ui/tabs/tab_strip_model_observer.h"
#include "components/tab_groups/tab_group_id.h"
#include "components/tab_groups/tab_group_visual_data.h"
#include "components/tabs/public/tab_interface.h"
#include "rumba/carpetas/datos_carpeta.h"
#include "ui/base/metadata/metadata_header_macros.h"
#include "ui/menus/simple_menu_model.h"
#include "ui/views/view.h"

class BrowserWindowInterface;
namespace ui {
class Event;
}
namespace views {
class MenuRunner;
class Widget;
}
class TabStripModel;

// Espacios de Rumba, como los de Arc. Ver docs/espacios.md.
//
// Cada espacio es un grupo de pestañas de Chromium en «modo enfoque»: en el
// lateral solo se ven las pestañas del espacio activo, las pestañas nuevas
// entran en él y las de los demás espacios se congelan (no gastan CPU). Las
// pestañas fijadas son los favoritos y se comparten entre todos los espacios.
//
// Este selector va abajo del lateral: un punto por espacio, del color del
// grupo, y un botón para crear otro. Además se asegura de que siempre haya un
// espacio activo: la primera vez crea «Personal» con las pestañas abiertas.
namespace rumba {

class SelectorEspacios : public views::View,
                         public TabStripModelObserver,
                         public ui::SimpleMenuModel::Delegate {
  METADATA_HEADER(SelectorEspacios, views::View)

 public:
  explicit SelectorEspacios(BrowserWindowInterface* browser);
  SelectorEspacios(const SelectorEspacios&) = delete;
  SelectorEspacios& operator=(const SelectorEspacios&) = delete;
  ~SelectorEspacios() override;

  // Si los espacios están disponibles: barra lateral de Rumba y modo enfoque
  // de grupos activado.
  static bool Disponibles();

  // TabStripModelObserver:
  void OnTabStripModelChanged(TabStripModel* modelo,
                              const TabStripModelChange& cambio,
                              const TabStripSelectionChange& seleccion) override;
  void OnTabGroupChanged(const TabGroupChange& cambio) override;
  void OnTabGroupFocusChanged(
      std::optional<tab_groups::TabGroupId> nuevo,
      std::optional<tab_groups::TabGroupId> anterior) override;

  // ui::SimpleMenuModel::Delegate:
  void ExecuteCommand(int id, int event_flags) override;

  // views::View:
  void OnThemeChanged() override;

 private:
  // Revisa el estado después de que el modelo termine de cambiar (no se puede
  // tocar el modelo desde dentro de sus avisos).
  void Programar();
  void Asegurar();
  void Reconstruir();
  void IrA(tab_groups::TabGroupId grupo);
  // Clic en un punto: ir al espacio o, con el botón derecho o en el espacio
  // activo, editarlo.
  void PulsarPunto(tab_groups::TabGroupId grupo, const ui::Event& evento);
  // Editor de nombre y color del espacio, junto a su punto.
  void Editar(tab_groups::TabGroupId grupo);
  void NuevoEspacio();
  // Lo que se pide desde el nombre del espacio o el menú del lateral.
  void Atender(const tab_groups::TabGroupId& grupo,
               carpetas::Peticion peticion);
  // Archiva las demás pestañas del espacio activo.
  bool Limpiar();
  // La caja de archivo: con el botón izquierdo, limpiar; con el derecho, menú.
  void PulsarCaja(const ui::Event& evento);
  // Cada pocos minutos: archiva las pestañas que llevan tiempo sin usarse.
  void RevisarArchivo();
  // Tras restaurar la sesión, si se eligió abrir otra cosa al arrancar.
  // Espera al servicio de grupos guardados: al unir cada espacio con su copia
  // guardada repone las pestañas que falten, y deshacería el archivado.
  void DespuesDeRestaurar();
  void AbrirLoElegido();
  // Pone nombre y color a un espacio nuevo. El servicio de grupos guardados
  // puede devolverle enseguida su aspecto inicial (sin nombre); durante unos
  // segundos, si pasa, se vuelve a poner.
  void Nombrar(tab_groups::TabGroupId grupo,
               const tab_groups::TabGroupVisualData& datos);

  raw_ptr<BrowserWindowInterface> browser_;
  // Peticiones de importar desde Arc (rumba/importar_arc/aviso.h).
  base::CallbackListSubscription aviso_arc_;
  base::CallbackListSubscription aviso_lateral_;
  base::CallbackListSubscription aviso_restaurado_;
  class EsperaGrupos;
  std::unique_ptr<EsperaGrupos> espera_grupos_;
  raw_ptr<TabStripModel> modelo_;
  // Última pestaña activa de cada espacio, para volver a ella.
  std::map<tab_groups::TabGroupId, tabs::TabHandle> ultima_;
  std::map<tab_groups::TabGroupId, tab_groups::TabGroupVisualData>
      pendientes_;
  bool programado_ = false;
  // Punto de cada espacio, para colocar el editor.
  std::map<tab_groups::TabGroupId, raw_ptr<views::View>> puntos_;
  std::optional<tab_groups::TabGroupId> editar_al_reconstruir_;
  std::unique_ptr<views::Widget> editor_;
  raw_ptr<views::View> caja_ = nullptr;
  std::unique_ptr<ui::SimpleMenuModel> menu_;
  std::unique_ptr<views::MenuRunner> menu_runner_;
  base::RepeatingTimer reloj_archivo_;
  int vueltas_archivo_ = 0;
  base::WeakPtrFactory<SelectorEspacios> weak_factory_{this};
};

}  // namespace rumba

#endif  // RUMBA_ESPACIOS_SELECTOR_ESPACIOS_H_
