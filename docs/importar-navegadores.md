# Importar desde otros navegadores

Configuración → «Importar marcadores y configuración» (o «Importar desde otro navegador» en la barra de comandos, Ctrl+T) muestra todos los navegadores del equipo, cada perfil por separado. Arc sale el primero.

| Navegador | Qué se trae | Quién lo hace |
| --- | --- | --- |
| Arc | Espacios, pines, pestañas, carpetas, vistas divididas, historial y extensiones | Rumba ([importar-arc.md](importar-arc.md)) |
| Google Chrome, Microsoft Edge, Brave, Vivaldi, Opera, Chromium | Marcadores, historial y extensiones | Rumba |
| Firefox | Marcadores, historial, contraseñas y buscadores | Chromium |
| Zen | Espacios, esenciales, pestañas, carpetas, vistas divididas, marcadores, historial y datos de formularios | Rumba los espacios; Chromium lo demás |
| LibreWolf, Waterfox, Floorp | Marcadores, historial y datos de formularios | Chromium, con lo que añade Rumba |
| Archivo HTML de marcadores | Marcadores | Chromium |

## Navegadores basados en Chromium

Chromium no sabe importar de otros navegadores basados en Chromium, así que lo hace Rumba (`core/importar_navegadores/`).

- **Marcadores**: como en Arc, van **al lateral**: una carpeta «Importado de Google Chrome (Perfil)», abierta para que se vea (cerrada si tiene más de 30 cosas), con sus subcarpetas, en los favoritos del espacio que estés usando (ver [carpetas.md](carpetas.md)). Cada web es una pestaña sin cargar hasta que la abres. Lo que ya estaba fijado en el espacio no se repite, y los enlaces de las extensiones no pasan. Como cada una es una pestaña, pasan las primeras 600; el resto sigue en Marcadores. Además, se guardan también en Otros marcadores → «Importado de Google Chrome (Perfil)», con la misma estructura (para buscarlos y para la barra de comandos). Los de su barra de marcadores, directamente; «Otros marcadores» y los del móvil, en carpetas propias. Si se importa otra vez, no se repiten.
- **Historial**: hasta 50 000 páginas, las más recientes. Se lee una copia del archivo, porque el navegador puede estar abierto.
- **Extensiones**: las de la Chrome Web Store salen en la carpeta «Extensiones» de esos marcadores, con el enlace a la tienda para reinstalarlas con un clic.
- **Contraseñas, cookies y tarjetas: no.** Están cifradas por el otro navegador, y Rumba no descifra datos de otros programas. Para las contraseñas: exportarlas a CSV desde ese navegador e importarlas en Configuración → Contraseñas.

Dónde busca cada navegador:

| Navegador | Windows (`%LOCALAPPDATA%`) | Mac (`~/Library/Application Support`) |
| --- | --- | --- |
| Google Chrome | `Google\Chrome\User Data` | `Google/Chrome` |
| Microsoft Edge | `Microsoft\Edge\User Data` | `Microsoft Edge` |
| Brave | `BraveSoftware\Brave-Browser\User Data` | `BraveSoftware/Brave-Browser` |
| Vivaldi | `Vivaldi\User Data` | `Vivaldi` |
| Chromium | `Chromium\User Data` | `Chromium` |
| Opera | `%APPDATA%\Opera Software\Opera Stable` (un solo perfil) | `com.operasoftware.Opera` |

Los perfiles y sus nombres salen de `Local State` (`profile.info_cache`); solo se listan los que tienen marcadores o historial.

Lo que importa Chromium (Firefox y archivos HTML de marcadores) llega igual al lateral. `ProfileWriter::AddBookmarks()` lo deja siempre en una carpeta de «Otros marcadores», que al terminar pasa a una carpeta del espacio. Hasta la 1921, si la barra de marcadores de Chromium estaba vacía iba directo a ella, y se encendía.

## El diálogo

Mientras importa lo dice. Al terminar cuenta cuántos marcadores y páginas del historial han venido y en qué carpeta están; si no había nada nuevo, también. Si falla, sigue abierto, dice por qué y se puede repetir (`RumbaTerminar()`). Hasta la 1921 ofrecía encender la barra de marcadores y, si fallaba, se cerraba sin decir nada.

## Navegadores hechos sobre Firefox

Guardan los datos igual que Firefox, pero en su propia carpeta, y Chromium solo mira la de Firefox. Rumba busca además estas (`DetectRumbaFirefoxDerivados()` en `chrome/browser/importer/importer_list.cc`), y a partir de ahí importa el mismo código que para Firefox:

| Navegador | Windows (`%APPDATA%`) y Mac (`~/Library/Application Support`) |
| --- | --- |
| Zen | `zen` |
| LibreWolf | `librewolf` |
| Waterfox | `Waterfox` |
| Floorp | `Floorp` |

- Solo salen los perfiles que se han usado (los que tienen `places.sqlite`).
- El navegador tiene que estar cerrado; si no, Rumba pide cerrarlo por su nombre.
- **Contraseñas: no**, por lo mismo que en los de Chromium. Se exportan a CSV desde el navegador.
- Solo se ha probado con Zen.

### Espacios de Zen

Al importar los marcadores de Zen vienen también sus espacios (`core/importar_arc/lector_zen.{h,cc}`). El lector devuelve lo mismo que el de Arc, así que los pone el mismo código (ver [importar-arc.md](importar-arc.md)): un espacio con el mismo nombre se completa, y lo que ya está no se repite.

- Salen de `zen-sessions.jsonlz4` (JSON con la compresión de Mozilla) o, si no sirve, de sus copias en `zen-sessions-backup`. Lo tiene Zen desde que guarda ahí la sesión; con versiones más viejas solo vienen los marcadores.
- **Esenciales** → pines. **Fijadas** → favoritos del espacio, con la página que se fijó, no la última que se vio, y con el nombre que se les puso hasta que se cargan (después, el de la página). **Las demás** → pestañas del espacio, sin cargar.
- **Carpetas**, unas dentro de otras, abiertas o cerradas como estaban. **Vistas divididas**, hasta cuatro pestañas.
- **Nombre, emoji y color** del espacio. Los iconos que son dibujos de Zen no pasan.
- **Contenedores**: el espacio llega, pero sin su sesión aparte; para eso, ver [sesiones-por-espacio.md](sesiones-por-espacio.md). Sus esenciales van al principio de su espacio.

Pruebas: `rumba_importar_arc_unittests`.

## Dónde está

| Qué | Dónde |
| --- | --- |
| Buscar navegadores y perfiles, leer e importar | `core/importar_navegadores/importar_navegadores.{h,cc}` |
| Leer historial y extensiones de cualquier navegador basado en Chromium | `core/importar_arc/lector_arc.{h,cc}` (`LeerHistorialDeArchivo`, `LeerExtensionesDePerfiles`) |
| Lista del diálogo de Configuración (los de Rumba primero; el archivo HTML tiene que seguir el último) | `chrome/browser/ui/webui/settings/import_data_handler.{h,cc}` (parche 0016) |
| Compilación | `chrome/browser/ui/webui/settings/BUILD.gn` (parche 0007) |
| Marcadores al lateral | `MarcadoresEnCarpetas()` en `core/importar_arc/importar_arc.cc`, pedido con `MarcadoresACarpetas()` (`core/importar_arc/aviso.h`) desde `importar_navegadores.cc` y, para Firefox y archivos, desde `ImportDataHandler::ImportEnded()` |

## Pendiente

- Mac: comprobar las rutas.
- Exportar todo de Rumba en un solo archivo (espacios incluidos) para llevarlo a otro equipo, hasta que haya sincronización propia.
