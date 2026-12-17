# Importar desde otros navegadores

Configuración → «Importar marcadores y configuración» (o «Importar desde otro navegador» en la barra de comandos, Ctrl+T) muestra todos los navegadores del equipo, cada perfil por separado. Arc sale el primero.

| Navegador | Qué se trae | Quién lo hace |
| --- | --- | --- |
| Arc | Espacios, favoritos, pestañas, carpetas, vistas divididas, historial y extensiones | Rumba ([importar-arc.md](importar-arc.md)) |
| Google Chrome, Microsoft Edge, Brave, Vivaldi, Opera, Chromium | Marcadores, historial y extensiones | Rumba |
| Firefox | Marcadores, historial, contraseñas y buscadores | Chromium |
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
