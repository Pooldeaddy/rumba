// Las novedades de cada versión y cuáles toca enseñar. Los textos se escriben
// en novedades.json y scripts/novedades.py genera datos.cc. Ver
// docs/novedades.md.

#ifndef RUMBA_NOVEDADES_VERSIONES_H_
#define RUMBA_NOVEDADES_VERSIONES_H_

#include <string>
#include <string_view>
#include <vector>

#include "base/containers/span.h"
#include "base/memory/raw_ptr_exclusion.h"

namespace rumba::novedades {

enum class Solo { kTodos, kWindows, kMac };

struct Textos {
  const char16_t* es;
  const char16_t* en;
  const char16_t* pt;
  const char16_t* fr;
};

struct Punto {
  Solo solo;
  Textos titulo;  // Vacío en lo corregido.
  Textos texto;
};

// Los textos son constantes del programa: no hay nada que se pueda liberar.
struct Version {
  const char* version;
  RAW_PTR_EXCLUSION base::span<const Punto> nuevo;
  RAW_PTR_EXCLUSION base::span<const Punto> corregido;
};

// De la más nueva a la más vieja.
base::span<const Version> Todas();

// La de este Rumba. Una compilación de desarrollo (su último número es el de
// Chromium, sin revisión) cuenta como la más nueva de la lista.
std::string VersionActual(base::span<const Version> todas,
                          std::string_view este);

// Las que no ha visto quien pasa a `actual`, de la más nueva a la más vieja, sin
// las que no traen nada para este sistema.
// `ultima`: la última que vio, o vacía si nunca ha visto ninguna. Entonces
// solo se le enseña la más nueva, y nada si estrena el perfil (`creado`, la
// versión que lo creó, es la actual).
std::vector<const Version*> Pendientes(base::span<const Version> todas,
                                       std::string_view ultima,
                                       std::string_view creado,
                                       std::string_view actual);

// Si es para este sistema.
bool EsDeAqui(const Punto& punto);

// Lo que cabe en la ventanita: lo nuevo o, si solo hay correcciones, ellas.
struct Resumen {
  RAW_PTR_EXCLUSION std::vector<const Punto*> puntos;
  // Lo que no ha cabido.
  int mas_nuevo = 0;
  int mas_corregido = 0;
};
Resumen Resumir(const std::vector<const Version*>& versiones);

// «1915», de «160.0.8195.1915».
std::string NombreCorto(std::string_view version);

}  // namespace rumba::novedades

#endif  // RUMBA_NOVEDADES_VERSIONES_H_
