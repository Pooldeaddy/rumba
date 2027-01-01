// Webs fijadas y carpetas del lateral: lo que sabe cada pestaña y lo que se
// guarda con la sesión.
//
// Cada pestaña lleva su marca: si está fijada en su espacio, con qué página y
// en qué carpeta. Las carpetas de un espacio, con su orden, sus subcarpetas y
// las que están vacías, se guardan aparte, en la primera pestaña del espacio:
// así vuelven al abrir Rumba y al recuperar una ventana cerrada. Ver
// docs/carpetas.md.

#ifndef RUMBA_CARPETAS_DATOS_CARPETA_H_
#define RUMBA_CARPETAS_DATOS_CARPETA_H_

#include <map>
#include <optional>
#include <string>
#include <vector>

#include "base/callback_list.h"
#include "base/functional/callback_forward.h"
#include "components/tab_groups/tab_group_id.h"
#include "rumba/carpetas/arbol.h"
#include "url/gurl.h"

class PrefRegistrySimple;
class PrefService;

namespace content {
class WebContents;
}

namespace rumba::carpetas {

struct Carpeta {
  std::u16string nombre;
  bool plegada = false;
  // La carpeta que la contiene, o vacío.
  std::string padre;
  // El espacio en el que está. Sin valor hasta que se sabe.
  std::optional<tab_groups::TabGroupId> espacio;
  // Ver CarpetaDelArbol::antes.
  int antes = -1;
  // Su color, de los de CabeceraCarpeta. -1: uno según la carpeta.
  int color = -1;
};

// Claves de los datos de una pestaña en la sesión.
inline constexpr char kClaveSesion[] = "rumba_carpeta";
inline constexpr char kClaveArbol[] = "rumba_arbol";
inline constexpr char kClaveNombre[] = "rumba_nombre";

// Identificador de la carpeta de una pestaña, o vacío si no está en ninguna.
std::string IdDe(const content::WebContents* contenido);

// Mete la pestaña en la carpeta `id`, o la saca de la suya si va vacío. No la
// cambia de sitio: ver carpetas.h.
void Asignar(content::WebContents* contenido, const std::string& id);

// Fijada en su espacio (las de las carpetas siempre lo están) o, si es un
// favorito, con su página recordada.
bool EsFijada(const content::WebContents* contenido);
void PonerFijada(content::WebContents* contenido, bool fijada);

// La página a la que vuelve una web fijada al cerrarla. Vacía si aún no tiene.
struct Pagina {
  GURL url;
  std::u16string titulo;
  // Solo en las copias para sincronizar: ver NombrePropio().
  std::u16string nombre;
};
Pagina PaginaFijada(const content::WebContents* contenido);
// Un favorito (o un pin) sin cargar.
bool FavoritoApagado(content::WebContents* contenido);
void PonerPaginaFijada(content::WebContents* contenido, const Pagina& pagina);

// El nombre que se le ha puesto a la pestaña, esté fijada o no. Vacío: el que
// le pone la web. Para cambiarlo, RenombrarPestana() (carpetas.h).
std::u16string NombrePropio(const content::WebContents* contenido);
void PonerNombrePropio(content::WebContents* contenido,
                       const std::u16string& nombre);
// El nombre propio o, si no tiene, el de la web.
std::u16string TituloDe(content::WebContents* contenido);

// El de la web, para verlo al lado del propio mientras el favorito está
// abierto. Vacío si no hace falta.
std::u16string NombreAlLado(content::WebContents* contenido);

// Toda la marca, a la pestaña que sustituye a otra.
void Copiar(const content::WebContents* de, content::WebContents* a);

// Nombre y estado de una carpeta. Sin nombre si no se conoce.
Carpeta Buscar(const std::string& id);
bool Existe(const std::string& id);
// Una carpeta tiene en cada ventana su identificador, para poder estar abierta
// en una y cerrada en otra: el suyo y, en las demás, con un «~» y algo más.
// Esto da el suyo, el que se compara y el que viaja a otros dispositivos.
std::string IdComun(const std::string& id);
std::string OtroId(const std::string& id);
void Guardar(const std::string& id, const Carpeta& carpeta);
// Una carpeta nueva, sin pestañas. Devuelve su identificador.
std::string Nueva(const Carpeta& carpeta);
// Solo la carpeta: lo que tenga dentro se queda sin ella.
void Borrar(const std::string& id);
// Las de un espacio, en el orden en que se crearon.
std::vector<CarpetaDelArbol> DeEspacio(const tab_groups::TabGroupId& espacio);

// El orden de la zona fijada de cada espacio.
Arbol& ArbolDe(const tab_groups::TabGroupId& espacio);

// Lo que se guarda con la sesión: texto JSON, o vacío si no hay nada.
std::string ParaSesion(const content::WebContents* contenido);
// Las carpetas del espacio, si esta pestaña es la que las lleva.
std::string ArbolParaSesion(const content::WebContents* contenido);
// Pone o quita ese encargo. Dice si ha cambiado algo.
bool EncargarArbol(content::WebContents* contenido, const std::string& texto);
// `espacio_id`: el que lo identifica al sincronizar (ver IdSincroDe), o vacío.
std::string EscribirArbol(const Arbol& arbol, const std::string& espacio_id);

void RestaurarDeSesion(content::WebContents* contenido,
                       const std::map<std::string, std::string>& datos);

// Hasta la 1919, al abrir Rumba un favorito podía quedarse en la web de otro.
// La primera vez que se abre esta versión, cada uno vuelve a su página. Da la
// suya si `contenido`, recién recuperado, tiene que cambiar `url` por ella.
void RegistrarPreferencias(PrefRegistrySimple* registro);
void NoHaceFaltaReparar(PrefService* preferencias);  // Un perfil nuevo.
std::optional<Pagina> ReparaAlRecuperar(content::WebContents* contenido,
                                        const GURL& url);

// Las carpetas que traía la pestaña de la sesión guardada. Solo la primera
// vez; las que se han borrado desde entonces no vuelven.
struct Leida {
  std::string id;
  Carpeta carpeta;
};
// En `espacio_id`, el identificador de sincronización que traía, si lo hay.
std::vector<Leida> TomarArbolLeido(content::WebContents* contenido,
                                   std::string* espacio_id);

// El identificador de un espacio para la sincronización entre dispositivos:
// el mismo en todos y entre sesiones (se guarda con sus carpetas). Vacío si
// aún no tiene.
std::string IdSincroDe(const tab_groups::TabGroupId& espacio);
void PonerIdSincro(const tab_groups::TabGroupId& espacio,
                   const std::string& id);
// El espacio con ese identificador, si está abierto.
std::optional<tab_groups::TabGroupId> EspacioDeIdSincro(const std::string& id);

// Avisa al lateral de todas las ventanas de que ha cambiado alguna carpeta.
base::CallbackListSubscription AlCambiar(base::RepeatingClosure aviso);
void Avisar();

// Lo que el lateral le pide al selector de espacios de su ventana
// (rumba/espacios/selector_espacios.h).
enum class Peticion {
  kNuevaPestana,
  kNuevaVentana,
  kEditarEspacio,
  kLimpiar,
  kNuevoEspacio,
  kIr,
  // Se va a cerrar a propósito: también en las demás ventanas.
  kQuitar,
};
using AvisoPeticion =
    base::RepeatingCallback<void(const tab_groups::TabGroupId&, Peticion)>;
base::CallbackListSubscription AlPedir(AvisoPeticion aviso);
void Pedir(const tab_groups::TabGroupId& espacio, Peticion peticion);

}  // namespace rumba::carpetas

#endif  // RUMBA_CARPETAS_DATOS_CARPETA_H_
