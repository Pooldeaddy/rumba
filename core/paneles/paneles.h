#ifndef RUMBA_PANELES_PANELES_H_
#define RUMBA_PANELES_PANELES_H_

#include <string>
#include <vector>

#include "url/gurl.h"

class PrefRegistrySimple;
class BrowserWindowInterface;
class PrefService;

// Paneles web del lateral: webs que se abren encima de la página sin ser
// pestañas (WhatsApp, música, calendario…). Ver docs/paneles.md.
namespace rumba::paneles {

inline constexpr char kPref[] = "rumba.paneles.webs";
// Ancho de cada panel, en píxeles, por web: se cambia arrastrando su borde
// derecho.
inline constexpr char kPrefAncho[] = "rumba.paneles.ancho";
inline constexpr int kAncho = 420;
inline constexpr size_t kMaximo = 8;

struct Panel {
  GURL url;
  std::string nombre;
};

void Registrar(PrefRegistrySimple* registro);
std::vector<Panel> Lista(const PrefService* prefs);
// Si ya hay uno de esa web, no añade otro. Hasta kMaximo.
bool Anadir(PrefService* prefs, const GURL& url, const std::string& nombre);
void Quitar(PrefService* prefs, const GURL& url);

// Webs que se añaden con un clic, sin tener que abrirlas antes.
struct Conocida {
  const char16_t* nombre;
  const char* url;
  int ancho;
};
inline constexpr Conocida kWhatsApp = {u"WhatsApp",
                                       "https://web.whatsapp.com/",
                                       // Pone la lista y el chat a la vez, y
                                       // no se adapta a menos.
                                       760};
inline constexpr Conocida kTelegram = {u"Telegram",
                                       "https://web.telegram.org/a/", kAncho};
int Ancho(const PrefService* prefs, const GURL& url);
void PonerAncho(PrefService* prefs, const GURL& url, int ancho);
// La añade si no está y abre su panel en `ventana`.
void AbrirConocida(BrowserWindowInterface* ventana,
                   PrefService* prefs,
                   const Conocida& web);

// Lo registra PanelesWeb, que es quien tiene los paneles; así el menú del
// lateral y la barra de comandos pueden pedirlo sin depender de él.
using AccionAbrir = void (*)(BrowserWindowInterface*, const GURL&);
void RegistrarAbrir(AccionAbrir accion);

}  // namespace rumba::paneles

#endif  // RUMBA_PANELES_PANELES_H_
