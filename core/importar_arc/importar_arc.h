// Importa en una ventana de Rumba lo que Arc guarda en el equipo: favoritos,
// espacios con sus pestañas, carpetas (como marcadores) e historial. Ver
// docs/importar-arc.md.
//
// Se compila dentro de chrome/browser/ui/views/tabs/vertical (parche 0012),
// junto al selector de espacios, que es quien lo llama.

#ifndef RUMBA_IMPORTAR_ARC_IMPORTAR_ARC_H_
#define RUMBA_IMPORTAR_ARC_IMPORTAR_ARC_H_

#include "rumba/importar_arc/lector_arc.h"

#include <cstdint>

class BrowserWindowInterface;
class Profile;

namespace base {
class FilePath;
}

namespace rumba::importar_arc {

// Lee Arc en segundo plano y, si hay datos, los añade a `ventana`. Las
// pestañas se crean sin cargar: solo se cargan al abrirlas.
void Importar(BrowserWindowInterface* ventana);

// Añade a `ventana` unos datos ya leídos (de un archivo de espacios de
// Rumba), igual que los de Arc pero sin historial.
void ImportarDatos(BrowserWindowInterface* ventana, arc::Datos datos);

// Favoritos y espacios de `ventana`, con la forma de los datos de Arc, para
// guardarlos en un archivo.
arc::Datos DatosDeVentana(BrowserWindowInterface* ventana);

// Piden un archivo con un diálogo y exportan o importan los espacios de
// `ventana` (archivo.cc). Ver docs/exportar-importar.md.
void ExportarEspacios(BrowserWindowInterface* ventana);
// Los pines y los favoritos, en el HTML de marcadores de todos los navegadores.
void ExportarFavoritos(BrowserWindowInterface* ventana);
void ImportarEspacios(BrowserWindowInterface* ventana);

// Las copias automáticas (copias.cc). Guarda en el perfil los espacios de sus
// ventanas si han cambiado desde la última copia; sin `ya`, solo si esta tiene
// unas horas. Con «Recuperar» se elige una y se importa.
void CopiarEspacios(Profile* perfil, bool ya);
base::FilePath CarpetaDeCopias(Profile* perfil);
void RecuperarEspacios(BrowserWindowInterface* ventana);

// Ver aviso.h: MarcadoresACarpetas.
void MarcadoresEnCarpetas(Profile* perfil, int64_t carpeta);
// Lo mismo con todos los que hay (barra, otros y móvil). No se borra ninguno.
void MisMarcadoresAlPanel(BrowserWindowInterface* ventana);

// Ver aviso.h: ImportarZen.
void EspaciosDeZen(Profile* perfil, const base::FilePath& carpeta);

}  // namespace rumba::importar_arc

#endif  // RUMBA_IMPORTAR_ARC_IMPORTAR_ARC_H_
