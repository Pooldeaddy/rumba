// Operaciones con las webs fijadas y las carpetas de una ventana. El árbol de
// cada espacio (arbol.h) dice el orden; aquí se lleva a las pestañas, que en
// la tira van siempre así: las fijadas del espacio, en el orden del árbol, y
// detrás las del día. Todo se guarda con la sesión.

#ifndef RUMBA_CARPETAS_CARPETAS_H_
#define RUMBA_CARPETAS_CARPETAS_H_

#include <optional>
#include <string>
#include <vector>

#include "base/callback_list.h"
#include "base/functional/callback.h"
#include "components/tab_groups/tab_group_id.h"
#include "components/tabs/public/tab_interface.h"
#include "rumba/carpetas/arbol.h"
#include "rumba/carpetas/datos_carpeta.h"

class TabStripModel;

namespace rumba::carpetas {

bool EnEspanol();

std::string IdEn(const TabStripModel* modelo, int indice);
// Está en la zona fijada de su espacio. Los favoritos no cuentan.
bool FijadaEn(const TabStripModel* modelo, int indice);

// Las carpetas de un espacio, con las de dentro detrás de la suya.
struct EnLista {
  std::string id;
  int nivel = 0;
};
std::vector<EnLista> Lista(const tab_groups::TabGroupId& espacio);

// Las pestañas de la carpeta y de las que tiene dentro.
std::vector<tabs::TabHandle> PestanasDe(const std::string& id);

// Una carpeta nueva con esas pestañas, donde esté la primera si ya está
// fijada; si no, al final de la zona fijada. Sin nombre, «Carpeta nueva».
std::string Crear(TabStripModel* modelo,
                  const std::vector<tabs::TabHandle>& pestanas,
                  const std::u16string& nombre = std::u16string());
// Una vacía, al final de `padre` o de la zona fijada.
std::string CrearVacia(TabStripModel* modelo,
                       const tab_groups::TabGroupId& espacio,
                       const std::string& padre = std::string());

// Lleva las pestañas al final de la carpeta.
void Meter(TabStripModel* modelo,
           const std::vector<tabs::TabHandle>& pestanas,
           const std::string& id);
// Saca las pestañas de su carpeta y las deja justo debajo, fijadas.
void Sacar(TabStripModel* modelo, const std::vector<tabs::TabHandle>& pestanas);

// Las fija al final de la zona fijada del espacio, o las devuelve a las del
// día.
void Fijar(TabStripModel* modelo,
           const std::vector<tabs::TabHandle>& pestanas,
           bool fijar);

// Las lleva a ese sitio del espacio, estén donde estén.
void Llevar(TabStripModel* modelo,
            const std::vector<tabs::TabHandle>& pestanas,
            const tab_groups::TabGroupId& espacio,
            const Destino& destino);
// Dónde estaba fijada una pestaña del espacio antes de arrastrarla.
struct Origen {
  tabs::TabHandle pestana;
  Destino sitio;
};
// Solo las que están fijadas.
std::vector<Origen> OrigenesDe(const tab_groups::TabGroupId& espacio,
                               const std::vector<tabs::TabHandle>& pestanas);

// Las hace favoritas. Las que estaban fijadas o en una carpeta siguen también
// ahí: en su sitio queda otra igual, sin cargar. El espacio no se queda sin
// pestañas: desaparecería. Al arrastrarlas ya se han movido: `origenes` dice
// dónde estaban.
void HacerFavoritas(
    TabStripModel* modelo,
    const std::vector<tabs::TabHandle>& pestanas,
    const std::optional<std::vector<Origen>>& origenes = std::nullopt);

// Mientras se arrastran: las pone en su sitio del árbol, sin mover la tira.
// Devuelve la pestaña que les queda detrás, si hay.
std::optional<tabs::TabHandle> Soltar(
    TabStripModel* modelo,
    const tab_groups::TabGroupId& espacio,
    const std::vector<tabs::TabHandle>& pestanas,
    const Destino& destino);

void Renombrar(TabStripModel* modelo,
               const std::string& id,
               const std::u16string& nombre);
void Plegar(TabStripModel* modelo, const std::string& id, bool plegada);
// El color de la carpeta (-1: el que le toca).
void Colorear(TabStripModel* modelo, const std::string& id, int color);

// Quita la carpeta y deja lo que tenía en su sitio.
void Deshacer(TabStripModel* modelo, const std::string& id);
// Cierra la carpeta con todo lo que tiene dentro. Las pestañas se recuperan
// con Ctrl+Mayús+T.
void Cerrar(TabStripModel* modelo, const std::string& id);

// Lleva la carpeta, con todo, a otro sitio de la zona fijada.
void MoverCarpeta(TabStripModel* modelo,
                  const std::string& id,
                  const Destino& destino);

// Lo que se añade de golpe al importar: una pestaña o una carpeta.
struct Rama {
  Rama();
  Rama(const Rama&);
  Rama(Rama&&);
  Rama& operator=(const Rama&);
  Rama& operator=(Rama&&);
  ~Rama();

  std::optional<tabs::TabHandle> pestana;
  // Solo en las carpetas.
  std::u16string nombre;
  bool plegada = false;
  std::vector<Rama> hijos;
};
// Al final de la zona fijada. Las carpetas que ya estén, con el mismo nombre y
// en el mismo sitio, se completan.
void Anadir(TabStripModel* modelo,
            const tab_groups::TabGroupId& espacio,
            const std::vector<Rama>& nuevas);

// Para la sincronización entre dispositivos (rumba/sincro/lateral.h): la zona
// fijada de un espacio, con sus carpetas y sus webs.
struct Copia {
  Copia();
  Copia(const Copia&);
  Copia(Copia&&);
  Copia& operator=(const Copia&);
  Copia& operator=(Copia&&);
  ~Copia();
  bool operator==(const Copia&) const;

  // Una carpeta: su identificador, el mismo en todos los dispositivos. Vacío
  // en una web.
  std::string carpeta;
  std::u16string nombre;
  int color = -1;
  // Solo en las webs.
  Pagina pagina;
  std::vector<Copia> hijos;
};
std::vector<Copia> Retratar(const TabStripModel* modelo,
                            const tab_groups::TabGroupId& espacio);
// Las páginas de los favoritos, en orden.
std::vector<Pagina> RetratarFavoritos(const TabStripModel* modelo);

// Abre, sin cargarla, una pestaña con esa página: en el espacio o, sin él,
// entre los favoritos. Devuelve la pestaña, si ha podido.
using CrearPestana = base::RepeatingCallback<std::optional<tabs::TabHandle>(
    const Pagina& pagina,
    const std::optional<tab_groups::TabGroupId>& espacio)>;
// Deja la zona fijada del espacio como `copia`: las webs que ya estén se
// reaprovechan (por su dirección), las que falten se abren sin cargar y las
// que sobren se cierran.
void Igualar(TabStripModel* modelo,
             const tab_groups::TabGroupId& espacio,
             const std::vector<Copia>& copia,
             const CrearPestana& crear);
void IgualarFavoritos(TabStripModel* modelo,
                      const std::vector<Pagina>& paginas,
                      const CrearPestana& crear);
// En otra ventana, que tiene los suyos: solo los nombres de los que coinciden.
void IgualarNombresDeFavoritos(TabStripModel* modelo,
                               const std::vector<Pagina>& paginas);

// Pone las pestañas y las carpetas de acuerdo después de cambios que no pasan
// por aquí, y lo guarda con la sesión.
void Normalizar(TabStripModel* modelo);

// Cambia la página de una web fijada, y lo guarda.
void GuardarPagina(content::WebContents* contenido, const Pagina& pagina);

// Le pone ese nombre a la pestaña, y lo guarda. Vacío, o el mismo que le pone
// la web: vuelve a llamarse como diga la web.
void RenombrarPestana(content::WebContents* contenido, std::u16string nombre);

// Mientras se arrastran pestañas, Normalizar() no hace nada.
void PonerArrastre(bool en_curso);
bool Arrastrando();

// La siguiente vez que el lateral dibuje esa carpeta, se abre para escribir
// su nombre.
void PedirNombre(const std::string& id);
bool TomarPeticionDeNombre(const std::string& id);

// Lo mismo con una pestaña: la suya del lateral deja escribir su nombre.
void PedirNombreDe(tabs::TabHandle pestana);
base::CallbackListSubscription AlPedirNombreDe(
    base::RepeatingCallback<void(tabs::TabHandle)> aviso);

}  // namespace rumba::carpetas

#endif  // RUMBA_CARPETAS_CARPETAS_H_
