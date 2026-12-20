#ifndef RUMBA_PANELES_PANELES_H_
#define RUMBA_PANELES_PANELES_H_

#include <string>
#include <vector>

#include "url/gurl.h"

class PrefRegistrySimple;
class PrefService;

// Paneles web del lateral: webs que se abren encima de la página sin ser
// pestañas (WhatsApp, música, calendario…). Ver docs/paneles.md.
namespace rumba::paneles {

inline constexpr char kPref[] = "rumba.paneles.webs";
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

}  // namespace rumba::paneles

#endif  // RUMBA_PANELES_PANELES_H_
