// Atajos de teclado propios: cualquier acción de la barra de comandos con la
// combinación que se quiera. Se guardan en el perfil. Sin estado propio (solo
// preferencias), para poder usarse desde la ventana y desde la Biblioteca.
// Ver docs/atajos.md.

#ifndef RUMBA_ATAJOS_ATAJOS_H_
#define RUMBA_ATAJOS_ATAJOS_H_

#include <optional>
#include <vector>

class PrefRegistrySimple;
class PrefService;

namespace rumba::atajos {

// [{"c": comando, "k": tecla (código virtual), "m": modificadores}]
inline constexpr char kPref[] = "rumba.atajos.lista";
// Las acciones que se pueden elegir, con su nombre: las escribe la ventana
// (la barra de comandos) para que las vea la Biblioteca. [{"c","es","en"}]
inline constexpr char kPrefAcciones[] = "rumba.atajos.acciones";

// Modificadores.
inline constexpr int kCtrl = 1;
inline constexpr int kMayus = 2;
inline constexpr int kAlt = 4;

struct Atajo {
  int comando = 0;
  int tecla = 0;
  int mods = 0;
};

void Registrar(PrefRegistrySimple* registro);
std::vector<Atajo> Leer(const PrefService* prefs);
// El comando de esa combinación, si hay.
std::optional<int> Buscar(const PrefService* prefs, int tecla, int mods);
// Pone la combinación a ese comando (y se la quita a otro que la tuviera).
// False si la combinación no vale: hace falta Ctrl o Alt, o una tecla F.
bool Poner(PrefService* prefs, int comando, int tecla, int mods);
void Quitar(PrefService* prefs, int comando);
bool Valida(int tecla, int mods);

}  // namespace rumba::atajos

#endif  // RUMBA_ATAJOS_ATAJOS_H_
