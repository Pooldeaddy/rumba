// Las carpetas de un espacio dentro de su vista en el lateral (TabGroupView):
// crea sus cabeceras, dice al reparto dónde van y decide qué pasa al
// arrastrar pestañas sobre ellas.

#ifndef RUMBA_CARPETAS_CARPETAS_EN_GRUPO_H_
#define RUMBA_CARPETAS_CARPETAS_EN_GRUPO_H_

#include <map>
#include <optional>
#include <string>
#include <vector>

#include "base/callback_list.h"
#include "base/functional/callback.h"
#include "base/functional/function_ref.h"
#include "base/memory/raw_ptr.h"
#include "base/memory/weak_ptr.h"
#include "base/timer/timer.h"
#include "chrome/browser/ui/tabs/tab_strip_model_observer.h"
#include "components/tabs/public/tab_interface.h"
#include "rumba/carpetas/cabecera_carpeta.h"

class BrowserWindowInterface;
class TabCollectionNode;
class TabStripModel;

namespace gfx {
class Rect;
}

namespace views {
struct ProposedLayout;
class View;
}  // namespace views

namespace rumba {

// Lo que se mete hacia dentro una pestaña de una carpeta.
inline constexpr int kSangriaCarpeta = 14;

class CarpetasEnGrupo : public TabStripModelObserver,
                        public CabeceraCarpeta::Delegado {
 public:
  // `reparto` devuelve dónde va cada vista, sin animaciones.
  CarpetasEnGrupo(
      views::View* vista,
      const TabCollectionNode* nodo,
      TabStripModel* modelo,
      BrowserWindowInterface* ventana,
      base::RepeatingCallback<const views::ProposedLayout&()> reparto);
  CarpetasEnGrupo(const CarpetasEnGrupo&) = delete;
  CarpetasEnGrupo& operator=(const CarpetasEnGrupo&) = delete;
  ~CarpetasEnGrupo() override;

  // Para el reparto: dónde está una pestaña (o vista dividida) del espacio.
  struct Sitio {
    // Cabecera de su carpeta, si está en una.
    raw_ptr<views::View> cabecera = nullptr;
    // No se ve: su carpeta está plegada y no es la pestaña activa.
    bool oculta = false;
  };
  Sitio SitioDe(const TabCollectionNode& hijo) const;
  std::vector<views::View*> Cabeceras() const;

  // Para el arrastre de pestañas: soltar encima de una cabecera es soltar
  // encima de la primera pestaña de la carpeta.
  const TabCollectionNode* NodoDeCabecera(
      const views::View& vista,
      base::FunctionRef<bool(const views::View&)> arrastrada) const;
  // Las pestañas arrastradas ocupan `bloque`: entran en una carpeta o salen
  // de la suya según dónde estén.
  void AlArrastrar(const gfx::Rect& bloque,
                   base::FunctionRef<bool(const views::View&)> arrastrada);
  void AlTerminarArrastre();

  // TabStripModelObserver:
  void OnTabStripModelChanged(
      TabStripModel* modelo,
      const TabStripModelChange& cambio,
      const TabStripSelectionChange& seleccion) override;
  void TabGroupedStateChanged(
      TabStripModel* modelo,
      std::optional<tab_groups::TabGroupId> anterior,
      std::optional<tab_groups::TabGroupId> nuevo,
      tabs::TabHandle pestana) override;
  void OnTabStripModelDestroyed(TabStripModel* modelo) override;

  // CabeceraCarpeta::Delegado:
  void AlternarCarpeta(const std::string& id) override;
  void RenombrarCarpeta(const std::string& id,
                        const std::u16string& nombre) override;
  void NuevaPestanaEnCarpeta(const std::string& id) override;
  void DeshacerCarpeta(const std::string& id) override;
  void CerrarCarpeta(const std::string& id) override;
  void ArrastrarCarpeta(const std::string& id, int y) override;

 private:
  // Crea y quita cabeceras para que haya una por carpeta.
  void Sincronizar();
  void ProgramarSincronizar();
  void Ordenar();
  void AbrirPlegada();
  void EditarNombre(const std::string& id);

  const raw_ptr<views::View> vista_;
  const raw_ptr<const TabCollectionNode> nodo_;
  raw_ptr<TabStripModel> modelo_;
  const raw_ptr<BrowserWindowInterface> ventana_;
  base::RepeatingCallback<const views::ProposedLayout&()> reparto_;
  std::map<std::string, raw_ptr<CabeceraCarpeta>> cabeceras_;
  bool programado_ = false;

  // Al parar un momento sobre una carpeta plegada, se abre.
  std::string por_abrir_;
  base::OneShotTimer abrir_;

  base::CallbackListSubscription aviso_;
  base::WeakPtrFactory<CarpetasEnGrupo> weak_factory_{this};
};

}  // namespace rumba

#endif  // RUMBA_CARPETAS_CARPETAS_EN_GRUPO_H_
