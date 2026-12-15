# Importar desde Arc

Estado: **hecho en Windows**; Mac por comprobar. Quien venga de Arc abre Rumba y encuentra sus espacios, favoritos, pestañas e historial donde los tenía, sin exportar nada a mano.

## Cómo se usa

- **Bienvenida.** Si Rumba encuentra Arc en el equipo, después del saludo aparece «¿Vienes de Arc?» con un resumen: cuántos espacios, favoritos y pestañas hay. «Traer mis espacios» los importa en cuanto se abre la ventana; «Ahora no» sigue sin importar.
- **Barra de comandos** (Ctrl+T): «Importar desde Arc», para hacerlo más tarde o repetirlo. Repetirlo no duplica nada: los espacios con el mismo nombre se completan, y no se repiten pestañas ni marcadores que ya estén.

Rumba arranca de serie con «Continuar donde lo dejaste», como Arc. Si no, los espacios, importados o no, se perderían al cerrar.

Arc deja de funcionar el 22 de diciembre de 2026, pero sus archivos se quedan en el equipo: Rumba los lee directamente, también después de esa fecha.

## Dónde guarda Arc sus datos

| | Windows (Microsoft Store) | Mac |
| --- | --- | --- |
| Carpeta | `%LOCALAPPDATA%\Packages\TheBrowserCompany.Arc_ttt1ap7aakyb4\LocalCache\Local\Arc` | `~/Library/Application Support/Arc` |
| Barra lateral: espacios, favoritos, fijadas, carpetas | `StorableSidebar.json` | `StorableSidebar.json` |
| Ventanas y espacio activo | `StorableWindows.json` | `StorableWindows.json` |
| Perfil de Chromium: historial, contraseñas, extensiones | `User Data\Default\` (y `User Data\Profile N\`) | `User Data/Default/` |

Arc guarda una copia con fecha de cada archivo (`StorableSidebar.2026-12-13-….json`); se usa el que no lleva fecha. Si Arc está abierto, el JSON puede estar a medio escribir: se avisa de que hay que cerrar Arc, o se lee la copia con fecha más reciente.

Comprobado en Windows con Arc 1.136, con espacios de prueba: nombre, color, emoji y carpetas anidadas. Lo de Mac sale de la estructura conocida de Arc y está **por comprobar en un Mac**.

## Formato de `StorableSidebar.json`

Lo escribe Swift, así que los diccionarios son **listas que alternan clave y valor**: `["clave1", valor1, "clave2", valor2]`. Las claves pueden ser objetos; por ejemplo, el perfil es `{"default": true}`.

- `sidebar.containers[1]` tiene todo:
  - `spaces`: lista clave/valor de espacios. Cada uno lleva:
    - `id` y `title` (el espacio por defecto no trae título: se le llama «Personal»);
    - `profile`: `{"default": true}` o el perfil de Chromium al que pertenece;
    - `customInfo.iconType`: el icono del espacio, `{"icon": "planet"}`, o su emoji, `{"emoji": 128513, "emoji_v2": "😁"}`;
    - `customInfo.windowTheme`: los colores del espacio, cuando tiene un tema propio. El color representativo es `primaryColorPalette.midTone` (`red`, `green`, `blue` y `alpha` entre 0 y 1). El fondo va en `background` (un color con grano o un degradado) y `semanticColorPalette` es la paleta de la interfaz en claro y oscuro;
    - `containerIDs`: lista clave/valor con el contenedor `pinned` (pestañas fijadas del espacio) y el `unpinned` (pestañas de «hoy», que Arc archiva a las 12 horas).
  - `items`: lista clave/valor de elementos. Cada uno lleva `id`, `title`, `parentID`, `childrenIds` (en orden) y `data` con uno de estos tipos:
    - `tab`: `savedURL`, `savedTitle` y `timeLastActiveAt`. Las fechas son segundos desde el 1-1-2001 (época de Apple).
    - `list`: una carpeta.
    - `splitView`: una vista dividida, con sus pestañas como hijos.
    - `itemContainer`: la raíz de un contenedor (de un espacio o de favoritos).
  - `topAppsContainerIDs`: lista clave/valor con el contenedor de **favoritos** de cada perfil.
- `firebaseSyncState`: estado de la sincronización de Arc. No se usa.

## Cómo se pasa a Rumba

| Arc | Rumba |
| --- | --- |
| Favoritos (arriba, en cuadrícula) | Pestañas fijadas de Rumba, en el mismo orden. Ya se ven en cuadrícula. |
| Espacio | Espacio de Rumba (grupo de pestañas), con su nombre y su emoji delante («😁 Espacio 3»). Al color de Arc (`midTone`) se le asigna el más parecido de los 9 colores de grupo de Chromium; sin tema propio, el siguiente libre. |
| Pestañas fijadas del espacio | Pestañas del espacio, al principio y en orden. |
| Carpetas | Se crean en el lateral con su nombre, cerradas (ver [carpetas.md](carpetas.md)). Rumba no anida carpetas: lo que haya en una de dentro pasa a la de fuera, y en ese caso la estructura completa se guarda además en Marcadores → «Otros marcadores» → «Arc» → espacio → carpeta. Las carpetas vacías se descartan. Si se importa otra vez, las carpetas que ya están con el mismo nombre se completan. |
| Vista dividida | Vista dividida de Rumba con sus dos primeras pestañas. Chromium solo junta dos; si Arc tenía tres o cuatro, las demás quedan detrás, sueltas. |
| Pestañas de «hoy» | Pestañas del espacio, después de las fijadas. |
| Espacio activo (`StorableWindows.json`) | Espacio activo al terminar. |
| Historial (`User Data/<perfil>/History`, SQLite de Chromium) | Historial de Rumba, hasta 50 000 páginas http y https entre todos los perfiles, las más recientes, con `HistoryService::AddPagesWithDetails`. Chromium no tiene un origen «importado» genérico; se usa el de Safari. |
| Contraseñas | No se leen. La bienvenida explica cómo exportarlas desde Arc a CSV e importarlas en Configuración → Contraseñas. Así Rumba nunca toca el cifrado de otro programa. |
| Extensiones (`User Data/<perfil>/Extensions/<id>/<versión>/manifest.json`) | Solo las de la Chrome Web Store (su `update_url`). Van a Marcadores → «Arc» → «Extensiones», cada una con el enlace a su página de la tienda para reinstalarla con un clic. La bienvenida dice cuántas hay. Rumba no copia los archivos de las extensiones ni sus datos. |
| Perfiles de Arc con espacios propios | Sus espacios vienen a la misma ventana, con su nombre. Sus favoritos, al principio de su primer espacio (los favoritos de Rumba son los del perfil por defecto). Su historial y sus extensiones, junto a los del perfil por defecto. La carpeta del perfil sale de `directoryBasename` dentro de la descripción del perfil. |

Solo se traen direcciones http, https y file; las internas de Arc (`arc://`, notas y dibujos) no tienen equivalente.

Las pestañas importadas se crean **sin cargar**: solo se cargan al abrirlas. Los espacios no activos además se congelan (ver [espacios.md](espacios.md)).

## Dónde está

| Qué | Dónde |
| --- | --- |
| Lector: busca la carpeta de Arc y convierte sus archivos en espacios → elementos; lee el historial de una copia | `core/importar_arc/lector_arc.{h,cc}` |
| Pruebas del lector, con un ejemplo inventado (nunca datos reales) | `core/importar_arc/lector_arc_unittest.cc` (`rumba_importar_arc_unittests`) |
| Importador: favoritos, espacios, pestañas, marcadores e historial en una ventana | `core/importar_arc/importar_arc.{h,cc}` |
| Aviso entre quien pide importar (bienvenida, barra de comandos) y la ventana que lo hace | `core/importar_arc/aviso.{h,cc}` |
| Pantalla «¿Vienes de Arc?» | `core/bienvenida/` (`ImportarArc()` y `ResumenArc` en `bienvenida.mojom`) |
| Acción «Importar desde Arc» | `core/barra_comandos/barra_comandos.cc` |
| «Continuar donde lo dejaste» de serie | `core/preferencias/preferencias.cc` |
| Compilación del importador junto al selector de espacios | `parches/0008-barra-lateral-tipo-arc.patch` |

La bienvenida no tiene ventana de navegador, así que no importa ella: deja la petición en `aviso` y el selector de espacios de la primera ventana que se abre la recoge e importa. La barra de comandos usa el mismo camino.

Para probar las pruebas del lector:

```powershell
& .\scripts\windows\compilar-chromium.ps1 -Objetivo rumba_importar_arc_unittests
```

```powershell
& .\chromium\src\out\Default\rumba_importar_arc_unittests.exe
```

## Pendiente

- [ ] Favoritos con carpeta (no comprobado).
- [ ] Las mismas rutas y el mismo formato en Mac.
- [ ] Otros perfiles de Arc: el formato de su descripción no se ha visto en un Arc real (en este equipo solo hay el perfil por defecto). Si Arc no guarda `directoryBasename`, sus espacios se importan igual, pero sin su historial ni sus extensiones.
- [ ] Más adelante, quizá: un perfil de Rumba por cada perfil de Arc.

«Importar desde Arc» también está en Configuración → «Importar marcadores y configuración» y en la barra de comandos (ver [importar-navegadores.md](importar-navegadores.md)).
