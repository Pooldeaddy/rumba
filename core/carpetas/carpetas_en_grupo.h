// La zona fijada de un espacio dentro de su vista en el lateral
// (TabGroupView): su nombre, las cabeceras de sus carpetas y la línea que la
// separa de las pestañas del día. Dice al reparto dónde va cada cosa y decide
// dónde cae lo que se arrastra.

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
#include "chrome/browser/ui/views/frame/browser_root_view.h"
#include "components/tab_groups/tab_group_id.h"
#include "components/tabs/public/tab_interface.h"
#include "rumba/carpetas/arbol.h"
#include "rumba/carpetas/cabecera_carpeta.h"
#include "rumba/carpetas/carpetas.h"
#include "ui/gfx/animation/animation_delegate.h"
#include "ui/gfx/animation/slide_animation.h"
#include "ui/gfx/geometry/point.h"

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

class CabeceraEspacio;
class FondoCarpeta;
class LineaEspacio;

class CarpetasEnGrupo : public TabStripModelObserver,
                        public CabeceraCarpeta::Delegado,
                        public gfx::AnimationDelegate {
 public:
  // `reparto` devuelve dónde va cada vista, sin animaciones.
  CarpetasEnGrupo(
      views::View* vista,
      const TabCollectionNode* nodo,
      const tab_groups::TabGroupId& espacio,
      TabStripModel* modelo,
      BrowserWindowInterface* ventana,
      base::RepeatingCallback<const views::ProposedLayout&()> reparto);
  CarpetasEnGrupo(const CarpetasEnGrupo&) = delete;
  CarpetasEnGrupo& operator=(const CarpetasEnGrupo&) = delete;
  ~CarpetasEnGrupo() override;

  // Una fila del espacio, de arriba abajo.
  struct FilaVista {
    FilaVista();
    FilaVista(const FilaVista&);
    FilaVista& operator=(const FilaVista&);
    ~FilaVista();

    raw_ptr<views::View> vista = nullptr;
    // Lo que se mete hacia dentro.
    int sangria = 0;
    bool visible = true;
    // Alto, si no es una pestaña: esas dicen el suyo.
    std::optional<int> alto;
    // Parte del alto que ocupa mientras su carpeta se abre o se cierra.
    float escala = 1.0f;
    // Vacío en el nombre del espacio.
    std::optional<carpetas::Fila> fila;
    // Con el lateral en iconos: los fondos de las carpetas en las que está.
    std::vector<raw_ptr<views::View>> fondos;
  };
  // Con el lateral en iconos (`desplegado` falso) no hay nombre del espacio ni
  // sangrías: lo de una carpeta abierta se distingue por el fondo de color que
  // comparte con ella.
  // `con_nombre`: el espacio es el que se está viendo.
  std::vector<FilaVista> Filas(bool desplegado, bool con_nombre) const;

  // Las vistas que pone esta clase.
  std::vector<views::View*> Propias() const;
  // Los fondos, que van detrás de lo demás y se colocan aparte.
  std::vector<views::View*> Fondos() const;

  // Las pestañas arrastradas ocupan `bloque`. Las coloca en su carpeta, o
  // entre las del día, y devuelve el nodo que les queda detrás (o nulo).
  const TabCollectionNode* AlArrastrar(
      const gfx::Rect& bloque,
      base::FunctionRef<bool(const views::View&)> arrastrada);
  void AlTerminarArrastre();
  // Lo que hay que hacer al soltarlas donde están, cuando acabe el arrastre:
  // si es encima de una carpeta cerrada, meterlas en ella. Vacío si no.
  base::OnceClosure AlSoltarDentro(std::vector<tabs::TabHandle> pestanas);

  // Se arrastra un enlace o una página por `punto`, en coordenadas de la vista.
  // Si es por la zona fijada, dónde quedaría; vacío en las del día, que son
  // cosa de Chromium.
  std::optional<BrowserRootView::DropIndex> AlPasarEnlace(
      const gfx::Point& punto);
  // Ya no se arrastra ningún enlace por la zona fijada de ningún espacio.
  static void PararEnlace();
  // Lo que se arrastra no tapa el nombre del espacio.
  std::optional<int> Tope() const;

  // Se arrastran pestañas con el ratón en `punto` de la pantalla: si ya está al
  // otro lado (del espacio a los favoritos o al revés), el nombre del espacio
  // avisa de lo que pasa al soltar. Sin punto, se quita el aviso.
  bool AlCruzar(const std::optional<gfx::Point>& punto, bool favoritas);
  // Lo que hay que hacer al soltar ahí, cuando acabe el arrastre.
  base::OnceClosure AlSoltarCruzando(const gfx::Point& punto,
                                     bool favoritas,
                                     std::vector<tabs::TabHandle> pestanas);

  // TabStripModelObserver:
  void OnTabStripModelChanged(
      TabStripModel* modelo,
      const TabStripModelChange& cambio,
      const TabStripSelectionChange& seleccion) override;
  void OnTabGroupChanged(const TabGroupChange& cambio) override;
  void TabGroupedStateChanged(
      TabStripModel* modelo,
      std::optional<tab_groups::TabGroupId> anterior,
      std::optional<tab_groups::TabGroupId> nuevo,
      tabs::TabHandle pestana) override;
  void OnTabPinnedStateChanged(tabs::TabHandle pestana) override;
  void OnTabStripModelDestroyed(TabStripModel* modelo) override;

  // CabeceraCarpeta::Delegado:
  void AlternarCarpeta(const std::string& id) override;
  void RenombrarCarpeta(const std::string& id,
                        const std::u16string& nombre) override;
  void NuevaPestanaEnCarpeta(const std::string& id) override;
  void NuevaCarpetaEnCarpeta(const std::string& id) override;
  void DeshacerCarpeta(const std::string& id) override;
  void CerrarCarpeta(const std::string& id) override;
  void ColorearCarpeta(const std::string& id, int color) override;
  void ArrastrarCarpeta(const std::string& id, int y) override;

  // gfx::AnimationDelegate:
  void AnimationProgressed(const gfx::Animation* animacion) override;
  void AnimationEnded(const gfx::Animation* animacion) override;
  void AnimationCanceled(const gfx::Animation* animacion) override;

 private:
  // Crea y quita cabeceras para que haya una por carpeta.
  void Sincronizar();
  void ProgramarSincronizar();
  // Con la lista desplazada, la carpeta cerrada en la que está la pestaña de
  // delante se ve también, no solo la pestaña.
  void EnsenarActiva();
  void Ordenar();
  void AbrirPlegada();
  void EditarNombre(const std::string& id);
  void Limpiar();
  void OrdenarConIA();
  // Dónde caería lo que se suelte con el ratón a esa altura de la vista.
  carpetas::Destino DestinoEn(int y) const;
  // La carpeta en la que se quedaría lo que se arrastra se enciende. Si está
  // cerrada y se espera sobre ella, se abre.
  void PonerSobre(const std::string& id);
  bool EstaEnLaTira() const;
  void MeterEn(std::vector<tabs::TabHandle> pestanas, const std::string& id);
  void Cruzar(std::vector<tabs::TabHandle> pestanas,
              std::vector<carpetas::Origen> origenes,
              std::optional<carpetas::Destino> destino);

  // Las filas que se ven, sin lo que se arrastra y como si no estuviera.
  std::vector<carpetas::Fila> FilasSin(
      base::FunctionRef<bool(const FilaVista&)> arrastrada) const;
  // Al parar un momento sobre una carpeta plegada, se abre.
  void MirarPlegadas(const std::vector<carpetas::Fila>& filas,
                     int arriba,
                     int alto);

  const raw_ptr<views::View> vista_;
  const raw_ptr<const TabCollectionNode> nodo_;
  const tab_groups::TabGroupId espacio_;
  raw_ptr<TabStripModel> modelo_;
  const raw_ptr<BrowserWindowInterface> ventana_;
  base::RepeatingCallback<const views::ProposedLayout&()> reparto_;
  raw_ptr<CabeceraEspacio> nombre_ = nullptr;
  raw_ptr<LineaEspacio> linea_ = nullptr;
  std::map<std::string, raw_ptr<CabeceraCarpeta>> cabeceras_;
  std::map<std::string, raw_ptr<FondoCarpeta>> fondos_;
  bool programado_ = false;

  // Mientras se arrastran pestañas sobre este espacio.
  bool arrastrando_ = false;
  std::optional<carpetas::Destino> destino_;
  // Dónde estaba fijado lo que se arrastra.
  std::vector<carpetas::Origen> origenes_;

  // La carpeta encendida, y la que se ha abierto por esperar sobre ella.
  std::string sobre_;
  std::string abierta_;

  std::string por_abrir_;
  base::OneShotTimer abrir_;

  // La carpeta que se está abriendo o cerrando: su contenido crece o mengua.
  std::string animada_;
  bool cerrando_ = false;
  gfx::SlideAnimation despliegue_{this};

  base::CallbackListSubscription aviso_;
  base::WeakPtrFactory<CarpetasEnGrupo> weak_factory_{this};
};

}  // namespace rumba

#endif  // RUMBA_CARPETAS_CARPETAS_EN_GRUPO_H_
