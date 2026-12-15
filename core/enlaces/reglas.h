// Reglas de enlaces: las webs que se abren siempre en un espacio, y las
// preferencias de los enlaces. Ver docs/enlaces.md.

#ifndef RUMBA_ENLACES_REGLAS_H_
#define RUMBA_ENLACES_REGLAS_H_

#include <string>
#include <string_view>
#include <vector>

class GURL;
class PrefRegistrySimple;
class PrefService;

namespace rumba::enlaces {

// Si los enlaces que llegan de otras aplicaciones se abren en una ventana
// pequeña.
inline constexpr char kPrefVentanaPequena[] =
    "rumba.enlaces.ventana_pequena";

void RegistrarPreferencias(PrefRegistrySimple* registro);

// `patron`: un dominio, que vale también para sus subdominios, y si se quiere
// el principio de la ruta: «github.com», «google.com/maps».
// `espacio`: el nombre del espacio.
struct Regla {
  std::string patron;
  std::u16string espacio;
};

std::vector<Regla> Reglas(const PrefService* preferencias);
void GuardarReglas(PrefService* preferencias, const std::vector<Regla>& reglas);

// El patrón escrito a mano, limpio: sin «https://», sin «www.» y en
// minúsculas. Vacío si no vale.
std::string Limpiar(std::string_view patron);

bool Coincide(std::string_view patron, const GURL& url);

}  // namespace rumba::enlaces

#endif  // RUMBA_ENLACES_REGLAS_H_
