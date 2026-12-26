// Aviso entre quien pide importar desde Arc (la bienvenida, la barra de
// comandos) y quien lo hace (la ventana del navegador, que tiene las
// pestañas). La petición se guarda hasta que una ventana de ese perfil la
// recoge: en el primer arranque, la ventana aún no existe al pedirla.

#ifndef RUMBA_IMPORTAR_ARC_AVISO_H_
#define RUMBA_IMPORTAR_ARC_AVISO_H_

#include "base/callback_list.h"
#include "base/functional/callback_forward.h"

#include <cstdint>

class BrowserWindowInterface;
class Profile;

namespace base {
class FilePath;
}

namespace rumba::importar_arc {

// `perfil` solo se usa para comparar (es el Profile o BrowserContext).
void Pedir(const void* perfil);

// Verdadero si había una petición para `perfil`; la retira.
bool Tomar(const void* perfil);

// Avisa a las ventanas abiertas de que hay una petición nueva.
base::CallbackListSubscription AlPedir(base::RepeatingClosure aviso);

// Exportar e importar el archivo de espacios de una ventana. Lo hace
// archivo.cc, que se compila con el selector de espacios; este lo registra al
// crearse, y así la barra de comandos puede pedirlo sin depender de él.
using AccionVentana = void (*)(BrowserWindowInterface*);
void RegistrarArchivo(AccionVentana exportar,
                      AccionVentana importar,
                      AccionVentana recuperar,
                      AccionVentana exportar_html,
                      AccionVentana traer_marcadores);
void ExportarArchivo(BrowserWindowInterface* ventana);
void ImportarArchivo(BrowserWindowInterface* ventana);
// Como importar, pero el diálogo se abre en las copias automáticas del perfil.
void RecuperarArchivo(BrowserWindowInterface* ventana);
// Los pines y favoritos, en el HTML que importan todos los navegadores.
void ExportarHtml(BrowserWindowInterface* ventana);
// Copia al espacio los marcadores de Chromium que ya hubiera, en carpetas. Los
// marcadores se quedan como están.
void TraerMarcadores(BrowserWindowInterface* ventana);

// Los marcadores importados de otro navegador pasan también al lateral, como
// en Arc: la carpeta de marcadores `carpeta` (su id) se copia como carpeta
// fijada, plegada, en el espacio que se está usando en la última ventana del
// perfil. Lo hace importar_arc.cc, registrado igual que el archivo.
using AccionMarcadores = void (*)(Profile* perfil, int64_t carpeta);
void RegistrarMarcadores(AccionMarcadores accion);
void MarcadoresACarpetas(Profile* perfil, int64_t carpeta);

// Los espacios de Zen, con sus esenciales, fijadas y carpetas, a la última
// ventana del perfil. `carpeta` es la del perfil de Zen. Registrado igual.
using AccionZen = void (*)(Profile* perfil, const base::FilePath& carpeta);
void RegistrarZen(AccionZen accion);
void ImportarZen(Profile* perfil, const base::FilePath& carpeta);

}  // namespace rumba::importar_arc

#endif  // RUMBA_IMPORTAR_ARC_AVISO_H_
