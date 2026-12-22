# Importar desde otros navegadores

Configuración → «Importar marcadores y configuración» (o «Importar desde otro navegador» en la barra de comandos, Ctrl+T) muestra todos los navegadores del equipo, cada perfil por separado. Arc sale el primero.

| Navegador | Qué se trae | Quién lo hace |
| --- | --- | --- |
| Arc | Espacios, favoritos, pestañas, carpetas, vistas divididas, historial y extensiones | Rumba ([importar-arc.md](importar-arc.md)) |
| Google Chrome, Microsoft Edge, Brave, Vivaldi, Opera, Chromium | Marcadores, historial y extensiones | Rumba |
| Firefox | Marcadores, historial, contraseñas y buscadores | Chromium |
| Zen, LibreWolf, Waterfox, Floorp | Marcadores, historial y datos de formularios | Chromium, con lo que añade Rumba |
| Archivo HTML de marcadores | Marcadores | Chromium |

## Navegadores basados en Chromium

Chromium no sabe importar de otros navegadores basados en Chromium, así que lo hace Rumba (`core/importar_navegadores/`).

- **Marcadores**: como en Arc, van **al lateral**: una carpeta cerrada «Importado de Google Chrome (Perfil)», con sus subcarpetas, en las webs fijadas del espacio que estés usando (ver [carpetas.md](carpetas.md)). Cada web es una pestaña sin cargar hasta que la abres. Lo que ya estaba fijado en el espacio no se repite, y los enlaces de las extensiones no pasan. Como cada una es una pestaña, pasan las primeras 600; el resto sigue en Marcadores. Además, se guardan también en Otros marcadores → «Importado de Google Chrome (Perfil)», con la misma estructura (para buscarlos y para la barra de comandos). Los de su barra de marcadores, directamente; «Otros marcadores» y los del móvil, en carpetas propias. Si se importa otra vez, no se repiten.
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

Lo que importa Chromium (Firefox y archivos HTML de marcadores) llega igual al lateral: al terminar, cada carpeta de marcadores nueva pasa a una carpeta del espacio.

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
- **Los espacios, las pestañas fijadas y las carpetas de Zen no se traen**: no son marcadores, van en `zen-sessions.jsonlz4`.
- Solo se ha probado con Zen.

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
