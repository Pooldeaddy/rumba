# Importar desde Arc (diseño)

Estado: **diseño**, nada programado todavía. Objetivo: quien venga de Arc abre Rumba y encuentra sus espacios, favoritos, pestañas fijadas e historial donde los tenía, sin exportar nada a mano.

Arc deja de funcionar el 22 de diciembre de 2026, pero sus archivos se quedan en el equipo: Rumba los lee directamente, también después de esa fecha.

## Dónde guarda Arc sus datos

| | Windows (Microsoft Store) | Mac |
| --- | --- | --- |
| Carpeta | `%LOCALAPPDATA%\Packages\TheBrowserCompany.Arc_ttt1ap7aakyb4\LocalCache\Local\Arc` | `~/Library/Application Support/Arc` |
| Barra lateral: espacios, favoritos, fijadas, carpetas | `StorableSidebar.json` | `StorableSidebar.json` |
| Ventanas y espacio activo | `StorableWindows.json` | `StorableWindows.json` |
| Perfil de Chromium: historial, contraseñas, extensiones | `User Data\Default\` (y `User Data\Profile N\`) | `User Data/Default/` |

Arc guarda una copia con fecha de cada archivo (`StorableSidebar.2026-12-13-….json`); se usa el que no lleva fecha. Si Arc está abierto, el JSON puede estar a medio escribir: se avisa de que hay que cerrar Arc, o se lee la copia con fecha más reciente.

Comprobado en Windows con Arc 1.136. Lo de Mac sale de la estructura conocida de Arc y está **por comprobar en un Mac**.

## Formato de `StorableSidebar.json`

Lo escribe Swift, así que los diccionarios son **listas que alternan clave y valor**: `["clave1", valor1, "clave2", valor2]`. Las claves pueden ser objetos; por ejemplo, el perfil es `{"default": true}`.

- `sidebar.containers[1]` tiene todo:
  - `spaces`: lista clave/valor de espacios. Cada uno lleva:
    - `id` y `title` (el espacio por defecto no trae título: se le llama «Personal»);
    - `profile`: `{"default": true}` o el perfil de Chromium al que pertenece;
    - `customInfo.iconType`: el icono o emoji del espacio (por ejemplo `{"icon": "planet"}`);
    - `customInfo.windowTheme`: los colores del espacio, cuando tiene un tema propio (**formato por comprobar**: esta instalación no tiene ninguno);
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
| Espacio | Espacio de Rumba (grupo de pestañas), con su nombre. Al color de Arc se le asigna el más parecido de los 9 colores de grupo de Chromium. |
| Pestañas fijadas del espacio | Pestañas del espacio, al principio y en orden. |
| Carpetas | Rumba no tiene carpetas en el lateral. Su contenido se abre como pestañas del espacio, en orden, y además se guarda en Marcadores → «Arc» → espacio → carpeta, para no perder la estructura. |
| Vista dividida | Vista dividida de Chromium (`AddToNewSplit`, ya en Chromium 160). |
| Pestañas de «hoy» | Se ofrecen aparte («traer también las pestañas abiertas»), desmarcado por defecto: Arc las iba a archivar igualmente. |
| Espacio activo (`StorableWindows.json`) | Espacio activo al terminar. |
| Historial (`User Data/<perfil>/History`, SQLite de Chromium) | Historial de Rumba, con `HistoryService::AddPagesWithDetails` y origen «importado». |
| Contraseñas | No se leen directamente. Se guía a exportarlas desde Arc a CSV y se importan con el gestor de contraseñas de Rumba, que ya lo admite. Así Rumba nunca toca el cifrado de otro programa. |
| Extensiones | Se lista lo que había en Arc y se ofrece instalarlo desde la Chrome Web Store, una a una. |
| Perfiles de Arc con espacios propios | Primera versión: solo el perfil por defecto, y se avisa si había más. Después, un perfil de Rumba por cada uno. |

Las pestañas importadas se crean **sin cargar**: solo se cargan al abrirlas. Importar 200 pestañas no gasta memoria; los espacios no activos además se congelan (ver [espacios.md](espacios.md)).

## Dónde va

- `core/importar_arc/`:
  - **Lector**: encuentra la carpeta de Arc y convierte `StorableSidebar.json` en una estructura propia (espacios → elementos). Sin dependencias de interfaz, así que se puede probar con archivos de ejemplo.
  - **Importador**: crea grupos, pestañas, vistas divididas, marcadores e historial en la ventana actual.
- **Bienvenida**: si encuentra datos de Arc, ofrece «¿Vienes de Arc? Trae tus espacios», con un resumen (cuántos espacios, favoritos y pestañas) antes de importar.
- **Configuración y barra de comandos**: «Importar desde Arc», para hacerlo más tarde o repetirlo.
- **Pruebas**: archivos de ejemplo anonimizados en `core/importar_arc/pruebas/`, nunca los datos reales de nadie.

## Pendiente de comprobar

- [ ] Formato de los colores (`windowTheme`) y del título de un espacio creado por el usuario.
- [ ] Espacios de otros perfiles de Arc.
- [ ] Carpetas dentro de carpetas, y favoritos con carpeta.
- [ ] Las mismas rutas y el mismo formato en Mac.
