#ifndef RUMBA_CONCENTRACION_CONCENTRACION_H_
#define RUMBA_CONCENTRACION_CONCENTRACION_H_

#include <string>

#include "base/time/time.h"

class PrefRegistrySimple;
class PrefService;

// Modo concentración: un rato sin lateral y con las webs que distraen
// (redes, noticias, vídeo…) frenadas con un aviso. Ver docs/concentracion.md.
//
// El estado vive en las preferencias del perfil, para que lo vean igual la
// ventana (pildora.cc) y el freno de las webs (freno.cc), que en la versión de
// pruebas van en bibliotecas distintas.
namespace rumba::concentracion {

// Hasta cuándo dura; nulo si no hay.
inline constexpr char kPrefFin[] = "rumba.concentracion.fin";
// Dominios que distraen (también sus subdominios).
inline constexpr char kPrefWebs[] = "rumba.concentracion.webs";
// Si el lateral lo ha ocultado la concentración, para devolverlo.
inline constexpr char kPrefOculto[] = "rumba.concentracion.oculto";

void Registrar(PrefRegistrySimple* registro);

void Empezar(PrefService* prefs, base::TimeDelta duracion);
void Terminar(PrefService* prefs);
bool Activa(const PrefService* prefs);
base::TimeDelta Quedan(const PrefService* prefs);
// «24:13».
std::u16string TextoQuedan(const PrefService* prefs);

// Al abrir una ventana. Con la primera de esta vez, una concentración que se
// quedó a medias al cerrar el navegador se termina, y devuelve true si había
// ocultado el lateral: entonces la ventana debe abrirlo.
bool AlAbrirVentana(PrefService* prefs);

}  // namespace rumba::concentracion

#endif  // RUMBA_CONCENTRACION_CONCENTRACION_H_
