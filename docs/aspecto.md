# Aspecto

Rumba no usa los temas de Chromium para su ventana. Usa el material de cada sistema y, encima, una paleta de color que elige la persona. Está en Configuración → Aspecto (o Ctrl+T → «Aspecto»).

## Qué se puede cambiar

| Ajuste | Opciones |
| --- | --- |
| **Paleta de color** | Rumba, Océano, Bosque, Atardecer, Lavanda, Cereza, Arena, Grafito, «Del sistema» (el color de énfasis de Windows o macOS) y «Tu color» |
| **Intensidad del color** | De neutro (solo el material del sistema) a vivo |
| **Material de la ventana** | Windows 11: Mica, acrílico o color sólido. macOS: los materiales equivalentes del sistema |
| **Transparencia** | De nada a máxima, aparte para Mica y para el acrílico (el sólido no tiene). La máxima, que es la de serie, es todo lo que deja ver el sistema |
| **Degradado** | Con los dos colores de la paleta, o un color liso |
| **Color de cada espacio** | El espacio activo tiñe la parte baja de la ventana |
| **Barra de direcciones centrada en la web** | Si se quita, se centra en toda la ventana |
| **Barra de direcciones en el lateral** | Encima de los favoritos, como en Arc. Viene quitada. Con el lateral en iconos u oculto, vuelve arriba |
| **Botones con fondo y sombra** | Los botones de arriba, en relieve; más al pasar el ratón |
| **Botón de espacios y grupos guardados**, **Botón de buscar pestañas** | Se pueden quitar de la barra superior, también con clic derecho en ellos → «Ocultar este botón». Ctrl+Mayús+A sigue buscando pestañas |

Todo cambia al momento, en todas las ventanas del perfil. Las ventanas de incógnito llevan el material, sin color.

Los temas de la Chrome Web Store siguen funcionando: si se instala uno, manda él, y en Configuración aparece cómo quitarlo.

## Cómo está hecho

- **Material.** En Windows 11 lo dibuja el propio sistema (`DWMWA_SYSTEMBACKDROP_TYPE`); Rumba hace transparente la ventana y pinta encima el color con algo de transparencia. En macOS es una vista `NSVisualEffectView` detrás del contenido. En Windows 10, con «Efectos de transparencia» apagado en el sistema o en contraste alto, la ventana lleva color sólido.
- **Transparencia.** El sistema no deja regular sus materiales: Rumba pinta encima el color de la ventana, más o menos opaco (`PintarPaleta`, en `themed_background.cc`). Vale también para el lateral flotante. Por eso no se puede pasar de lo que da Windows.
- **Menús.** En Windows 11 22H2 o posterior, todos los menús que dibuja Rumba llevan acrílico detrás, con las esquinas y la sombra de Windows (`rumba_cristal` en `ui/views/controls/menu/menu_config.h`, `menu_host.cc` y `menu_scroll_view_container.cc`). Al ser ventanas inactivas, Windows los dejaría lisos: se les dice que están activos. En Windows 10 y en contraste alto siguen opacos. El menú de la ventana (clic derecho en la barra superior o Alt+Espacio) ya no es el nativo: lo hace `SystemMenuModelBuilder::RumbaBuild`.
- **Un solo tinte.** Con material, el color lo pinta solo el marco de la ventana. Si lo pintaran también la barra y el lateral, se sumarían las transparencias y saldrían franjas.
- **Neutros.** Textos, botones, pestañas y barra de direcciones usan los grises de WinUI en Windows y los de AppKit en macOS, con transparencia, así que toman el tono de la ventana.
- **Páginas de Rumba.** Configuración, Historial y demás se generan a partir del color principal de la paleta.

| Qué | Dónde |
| --- | --- |
| Preferencias (`rumba.aspecto.*`) y paletas | `core/aspecto/aspecto.cc` |
| Neutros de WinUI y macOS | `core/aspecto/mezclador.cc` |
| Textos de Configuración | `core/aspecto/textos.cc` |
| Degradado de la ventana | `PintarDegradado` en `core/barra_lateral/barra_lateral.cc` |
| Material en Windows | `browser_desktop_window_tree_host_win.cc` (parche 0021) |
| Material en macOS | `browser_native_widget_mac.mm` (parche 0021) |
| Página de Configuración | `chrome/browser/resources/settings/appearance_page/rumba_aspecto.*` (parche 0021) |

Los colores de las paletas están dos veces: en `aspecto.cc` y en `rumba_aspecto.ts`. Al cambiar uno, cambia el otro.

## Pendiente

- La parte de macOS está escrita y sin compilar (ver [compilar-chromium-mac.md](compilar-chromium-mac.md)).
