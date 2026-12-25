#ifndef RUMBA_BARRA_LATERAL_BARRA_SUPERIOR_H_
#define RUMBA_BARRA_LATERAL_BARRA_SUPERIOR_H_

#include <array>
#include <map>
#include <utility>
#include <memory>
#include <optional>
#include <string>
#include <vector>

#include "base/functional/callback.h"
#include "base/memory/weak_ptr.h"
#include "base/time/time.h"
#include "components/prefs/pref_change_registrar.h"
#include "base/memory/raw_ptr.h"
#include "base/scoped_observation.h"
#include "rumba/barra_lateral/barra_lateral.h"
#include "ui/base/class_property.h"
#include "ui/events/event_handler.h"
#include "ui/gfx/geometry/point.h"
#include "ui/views/view_class_properties.h"  // std::string*
#include "ui/views/view_observer.h"
#include "ui/views/view_tracker.h"

class PrefService;

namespace views {
class Background;
class Button;
class LayoutManagerBase;
class View;
}  // namespace views

// Barra superior de Rumba: una fila fina arriba de la ventana, a todo lo
// ancho. Los botones van en cinco zonas, cada una con su fila de huecos:
// sobre el lateral (el menú principal y los demás: recargar, extensiones…),
// al empezar la web (las flechas de atrás y adelante), pegados a la izquierda
// y a la derecha de la barra de direcciones, y al borde derecho. En cada zona
// van seguidos y a la misma distancia, nunca encima unos de otros. El usuario
// los ordena y los pasa de una zona a otra arrastrándolos; mientras arrastra
// se ven las zonas. Los que no caben van al panel de «»», y de ahí se sacan
// igual, arrastrándolos. La barra de
// direcciones va centrada respecto a la web. A la derecha, los botones de la
// ventana (los pone el marco). Ver docs/barra-lateral.md.
namespace rumba {

// Ancho de la zona de los botones, en la barra de herramientas: el del lateral
// desplegado. Lo pone la colocación de la ventana.
extern const ui::ClassProperty<int>* const kAnchoZonaBotones;
// Dónde empieza y acaba la web, en la barra de herramientas.
extern const ui::ClassProperty<int>* const kInicioWeb;
extern const ui::ClassProperty<int>* const kFinWeb;
// En la barra de herramientas: si ahora mismo la barra de direcciones cabe en
// el lateral (desplegado, sin moverse y sin pantalla completa). Lo pone la
// colocación de la ventana.
extern const ui::ClassProperty<bool>* const kCabeDireccionEnLateral;
// En la barra de direcciones y en su indicador de carga: están en el lateral.
extern const ui::ClassProperty<bool>* const kDireccionEnLateral;

// En un botón de la barra que no se distingue de otros por su clase ni por su
// número (los de las extensiones, descargas, historial…): el nombre con el que
// se guarda su sitio.
extern const ui::ClassProperty<std::string*>* const kClaveBoton;
// Y el nombre de otro: mientras el usuario no lo haya puesto en ningún sitio, va
// justo delante de ese, se vea o no.
extern const ui::ClassProperty<std::string*>* const kClaveVecino;

// Con la barra de direcciones en el lateral: su sitio en él, de ancho `ancho`
// con `margen` a los lados, y todo el alto que ocupa antes de los favoritos.
// Encima lleva aire, para que no quede pegada a la barra superior.
gfx::Rect SitioDireccionEnLateral(int ancho, int margen);
inline constexpr int kAireSobreDireccion = 12;
inline constexpr int kAltoDireccionEnLateral =
    kAireSobreDireccion + kAltoControlesBarraSuperior + 8;

// En Mac, con el lateral desplegado, los botones de encima del lateral van en
// una segunda fila, debajo de los botones de la ventana. kBajadaBotones: lo que
// baja esa fila (de 0, en la misma fila que lo demás, a kAltoBarraSuperior;
// a medias mientras el lateral se pliega o se despliega). kHuecoVentana: lo que
// ocupan los botones de la ventana al principio de la barra. Los pone la
// colocación de la ventana.
extern const ui::ClassProperty<int>* const kBajadaBotones;
extern const ui::ClassProperty<int>* const kHuecoVentana;
// Si el usuario quiere esa segunda fila (kPrefIconosBajoSemaforo). Lo pone
// BarraSuperior y lo lee la colocación de la ventana.
extern const ui::ClassProperty<bool>* const kQuiereSegundaFila;

// Con la segunda fila, la barra (`vista`, y la vista que la contiene) es más
// alta, pero esa fila solo llega hasta `ancho_fila`: lo de su derecha es la
// web, y ahí ni pinta ni recibe el ratón.
void DarForma(views::View* vista, int bajada, int ancho_fila);

class BarraSuperior : public ui::EventHandler, public views::ViewObserver {
 public:
  // `barra`: la barra de herramientas. `direcciones`: la barra de
  // direcciones, centrada. `menu`: el menú principal, siempre a la izquierda
  // del todo. `desborde`: el botón «»», hijo de `barra`, que debe llamar a
  // MostrarDesborde(). `carga`: el indicador de carga (indicador_carga.h).
  // `encima_de_la_web`: los que van en esa zona mientras el usuario no mueva
  // ninguno. `fuera`: hijos que no son botones (separadores...). `gestor`: el
  // reparto de Chromium de la barra, que dice qué botones están ocultos a
  // propósito.
  BarraSuperior(views::View* barra,
                views::View* direcciones,
                views::View* menu,
                views::View* desborde,
                views::View* carga,
                std::vector<views::View*> encima_de_la_web,
                std::vector<views::View*> fuera,
                const views::LayoutManagerBase* gestor,
                PrefService* preferencias);
  BarraSuperior(const BarraSuperior&) = delete;
  BarraSuperior& operator=(const BarraSuperior&) = delete;
  ~BarraSuperior() override;

  // Coloca todos los hijos de la barra.
  void Colocar();

  // Si la barra está en modo Rumba (si no, no se reordena nada).
  void SetActiva(bool activa);

  // Panel con los botones que no caben. Se pueden pulsar, ordenar y arrastrar
  // hasta la barra.
  void MostrarDesborde();

  // Lo que hay que hacer con un botón al empezar a arrastrarlo: cancelar el
  // menú que abren algunos (atrás, adelante...) si se mantienen pulsados. Si
  // no, al arrastrar despacio salía el menú en mitad del arrastre y el botón
  // se quedaba encima de otro.
  void SetAlEmpezarArrastre(
      base::RepeatingCallback<void(views::View*)> al_empezar) {
    al_empezar_ = std::move(al_empezar);
  }

  // Dice si el usuario tiene puesto un botón (segundo) de un grupo (primero),
  // aunque ahora esté oculto por falta de sitio. Para el panel de «»».
  void SetPuestoEnGrupo(
      base::RepeatingCallback<bool(views::View*, views::View*)> puesto) {
    puesto_en_grupo_ = std::move(puesto);
  }

  // El nombre con el que se guarda el sitio de un botón.
  static std::string Clave(const views::View* vista);

  // ui::EventHandler: arrastrar un botón para cambiarlo de sitio.
  void OnMouseEvent(ui::MouseEvent* evento) override;

  // views::ViewObserver: el de una extensión se va con ella, aunque se esté
  // arrastrando o esté en el panel.
  void OnChildViewRemoved(views::View* barra, views::View* hijo) override;

 private:
  // Las zonas, de izquierda a derecha.
  enum Zona { kLateral, kWeb, kAntesDireccion, kTrasDireccion, kDerecha };
  static constexpr int kZonas = 5;
  // Los botones de cada zona, de izquierda a derecha.
  using Zonas = std::array<std::vector<raw_ptr<views::View>>, kZonas>;
  // Dónde está cada zona en la barra (inicio y fin), para el arrastre y para
  // enseñarlas. Quietas durante el arrastre.
  using Limites = std::array<std::pair<int, int>, kZonas>;
  class Guia;
  class Panel;

  Panel* panel() const;
  // Pone en el panel los que ahora no caben; si caben todos, lo cierra.
  void RellenarPanel();
  void CerrarPanel();
  // Como un clic en el botón `id` de los del panel.
  void Accionar(int id);
  // El menú del clic derecho de ese botón, en un punto de la pantalla.
  void AbrirMenu(int id, gfx::Point punto);
  // El orden si el que se arrastra se suelta en el hueco `hueco` del panel.
  std::optional<Zonas> OrdenEnPanel(size_t hueco) const;

  // La zona que toca en `x`, según los límites.
  Zona ZonaEn(int x) const;

  // Botones que se pueden mostrar, en el orden del usuario.
  std::vector<views::View*> Unidades() const;
  // Los mismos, repartidos en las zonas. Durante un arrastre, como quedarían.
  Zonas Repartir() const;
  // Hijo directo de la barra que contiene `vista`, si es un botón.
  views::View* UnidadDe(views::View* vista) const;
  void GuardarOrden(const Zonas& zonas);
  void TerminarArrastre(bool guardar);
  // Lo coloca en `rect`. Si se está arrastrando o se acaba de soltar, los
  // botones se deslizan hasta su sitio en vez de saltar.
  void Poner(views::View* vista, const gfx::Rect& rect);
  // Le pone o le quita el fondo con sombra, según la opción de aspecto.
  void Sombrear(views::View* vista);
  // El que se arrastra, un poco más grande (o de vuelta a su tamaño).
  static void Levantar(views::View* vista, bool levantado);

  raw_ptr<views::View> barra_;
  raw_ptr<views::View> direcciones_;
  raw_ptr<views::View> menu_;
  raw_ptr<views::View> desborde_;
  raw_ptr<views::View> carga_;
  std::vector<raw_ptr<views::View>> encima_de_la_web_;
  std::vector<raw_ptr<views::View>> fuera_;
  raw_ptr<const views::LayoutManagerBase> gestor_;
  raw_ptr<PrefService> preferencias_;
  // Las opciones de aspecto que cambian la barra: dirección centrada y
  // botones con sombra.
  PrefChangeRegistrar aviso_aspecto_;
  // El fondo con sombra puesto a cada botón, para reconocerlo (solo se
  // compara: no se usa el puntero).
  std::map<const views::View*, const views::Background*> fondos_;
  bool activa_ = false;

  // Los que no caben, y lo que se puede pulsar de ellos en el panel.
  std::vector<raw_ptr<views::View>> desbordados_;
  // Con el panel abierto se puede quitar una extensión, y su botón con ella.
  std::vector<std::unique_ptr<views::ViewTracker>> objetivos_;
  // El contenido del panel, mientras está abierto, y cuándo se cerró: el clic en
  // «»» que lo cierra no debe volver a abrirlo.
  views::ViewTracker panel_;
  base::TimeTicks panel_cerrado_;
  // Lo que espera a que el panel desaparezca.
  base::OnceClosure tras_cerrar_panel_;

  // Arrastre: el botón que se mueve, dónde se pulsó y el orden provisional.
  raw_ptr<views::View> pulsado_;
  gfx::Point punto_pulsado_;
  bool arrastrando_ = false;
  // Ya se ha movido el ratón con el botón pulsado: lo que siga es arrastre.
  bool movido_ = false;
  // El que se acaba de soltar: en la siguiente colocación vuelve a su sitio
  // deslizándose.
  raw_ptr<views::View> soltado_;
  base::RepeatingCallback<void(views::View*)> al_empezar_;
  base::RepeatingCallback<bool(views::View*, views::View*)> puesto_en_grupo_;
  int desplazamiento_ = 0;
  int x_raton_ = 0;
  // Dónde empieza la zona de encima de la web. Quieta durante el arrastre, para
  // que el botón no salte de una a otra.
  int frontera_ = 0;
  Limites limites_ = {};
  // Las zonas, pintadas bajo los botones mientras se arrastra.
  raw_ptr<Guia> guia_ = nullptr;
  std::optional<Zona> zona_destino_;
  std::optional<Zonas> orden_provisional_;
  // El que se arrastra sale del panel, y ahora mismo no está sobre la barra.
  bool desde_panel_ = false;
  bool fuera_de_la_barra_ = false;
  // Cómo quedaría si se suelta en el panel.
  std::optional<Zonas> orden_en_panel_;

  base::ScopedObservation<views::View, views::ViewObserver> hijos_{this};

  base::WeakPtrFactory<BarraSuperior> weak_factory_{this};
};

}  // namespace rumba

#endif  // RUMBA_BARRA_LATERAL_BARRA_SUPERIOR_H_
