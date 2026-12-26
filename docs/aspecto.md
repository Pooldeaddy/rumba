# Aspecto

Rumba no usa los temas de Chromium para su ventana. La ventana es de cristal: deja ver, desenfocado, lo que tiene detrás, igual que los menús. Encima va una paleta de color que elige la persona, en Configuración → Aspecto (o Ctrl+T → «Aspecto»).

## Qué se puede cambiar

| Ajuste | Opciones |
| --- | --- |
| **Paleta de color** | Rumba, Océano, Bosque, Atardecer, Lavanda, Cereza, Arena, Grafito, «Del sistema» (el color de énfasis de Windows o macOS) y «Tu color» |
| **Intensidad del color** | De neutro (solo el cristal) a vivo |
| **Degradado** | Con los dos colores de la paleta, o un color liso |
| **Color de cada espacio** | El espacio activo tiñe la parte baja de la ventana |
| **Barra de direcciones centrada en la web** | Si se quita, se centra en toda la ventana |
| **Barra de direcciones en el lateral** | Encima de los pines, como en Arc. Viene quitada. Con el lateral en iconos u oculto, vuelve arriba |
| **Iconos debajo del semáforo** (solo Mac) | De serie, activado. Con el lateral desplegado, los iconos van en una segunda fila, bajo los botones de la ventana. Si se quita, van a su lado, en la misma fila; caben menos, y el resto pasa a «»» |
| **Botones con fondo y sombra** | Los botones de arriba, en relieve; más al pasar el ratón |
| **Icono de Rumba en el Dock** (Mac) | Automático (blanco, u oscuro con el sistema en oscuro), blanco, oscuro u original. La esfera ocupa el 80 % del cuadro y las esquinas son las del sistema, medidas sobre el icono de Safari. Es el mismo en todos los perfiles, y se ve mientras Rumba está abierta: cerrada, el del paquete. Si está Dock+, se le deja también en `~/Library/Application Support/DockPlus/Iconos/`, porque no puede leer lo que recibe el Dock de Apple. Código: `core/icono_mac/`, llamado desde `app_controller_mac.mm` |
| **Botón de espacios y grupos guardados**, **Botón de buscar pestañas**, **Botón de extensiones** | Se pueden quitar de la barra superior, también con clic derecho en ellos → «Ocultar este botón». Ctrl+Mayús+A sigue buscando pestañas, y las extensiones fijadas siguen en la barra |

Todo cambia al momento, en todas las ventanas del perfil. Las ventanas de incógnito llevan el cristal, sin color.

Los temas de la Chrome Web Store siguen funcionando: si se instala uno, manda él, y en Configuración aparece cómo quitarlo.

## Cómo está hecho

- **Un solo cristal.** Toda la transparencia de Rumba es la de los menús: lo de detrás desenfocado y, encima, un velo del color de los menús con opacidad `kOpacidadCristal`. Antes se podía elegir entre Mica, acrílico y sólido, con su nivel de transparencia: se quitó. En Windows 11 22H2 o posterior el cristal de la ventana es `core/cristal` (`PonerCristalRumba`); si no se puede crear, el acrílico de Windows. En macOS es una vista `NSVisualEffectView` con el material de las barras laterales del sistema (`NSVisualEffectMaterialSidebar`), como Finder o Notas. En Windows 10, con «Efectos de transparencia» apagado en el sistema o en contraste alto, la ventana lleva color sólido. La ventana del instalador lleva el acrílico de Windows, porque el cristal taparía lo que dibuja.
- **En macOS, la ventana va sin velo.** El material del sistema ya trae su tinte: con el velo encima, casi no se veía lo de detrás. Manda el color de lo que hay detrás; la paleta (`PintarPaleta`) lo tiñe muy poco con la intensidad de serie y, subiéndola al máximo, igual que en Windows. El velo se queda en el lateral que flota sobre la web.
- **Lateral encima de la web.** Oculto y asomado, o en iconos y desplegado con el ratón, es el mismo cristal: su capa desenfoca la web (`browser_view_tabbed_layout_impl.cc`) y `PintarPaleta` (`themed_background.cc`) pone el velo.
- **Menús.** En Windows 11 22H2 o posterior, todos los menús que dibuja Rumba son de cristal y con esquinas de 14 px. Windows solo sabe redondear a 8 px, así que el cristal, el borde y la sombra los pone Rumba: `core/cristal` crea el fondo desenfocado con Windows.UI.Composition y lo recorta, y `ui/views/controls/menu/` (`menu_config.h`, `menu_config_win.cc`, `menu_host.cc`, `menu_scroll_view_container.cc`) lo coloca y pinta el velo encima. En Windows 10, en contraste alto o con las transparencias de Windows apagadas, los menús son opacos, con las mismas esquinas. El menú de la ventana (clic derecho en la barra superior o Alt+Espacio) ya no es el nativo: lo hace `SystemMenuModelBuilder::RumbaBuild`.
- **Un solo tinte.** Con el cristal, el color lo pinta solo el marco de la ventana. Si lo pintaran también la barra y el lateral, se sumarían las transparencias y saldrían franjas.
- **Neutros.** Textos, botones, pestañas y barra de direcciones usan los grises de WinUI en Windows y los de AppKit en macOS, con transparencia, así que toman el tono de la ventana.
- **Barra de direcciones sin pastillas dentro.** El icono de la web, o el de Rumba con su nombre en las páginas propias, va directamente sobre la barra, sin fondo; se marca al pasar el ratón. Si lleva texto, una raya lo separa de la dirección. El aviso de web peligrosa y los permisos conservan su fondo para que se vean (`LocationIconView` y `IconLabelBubbleView::SeparatorView`).
- **Páginas de Rumba.** Configuración, Historial y demás llevan los colores de la paleta (`PaletaCss`), también al cambiarla con la página abierta. Ver [configuracion.md](configuracion.md).

| Qué | Dónde |
| --- | --- |
| Preferencias (`rumba.aspecto.*`) y paletas | `core/aspecto/aspecto.cc` |
| Neutros de WinUI y macOS | `core/aspecto/mezclador.cc` |
| Textos de Configuración | `core/aspecto/textos.cc` |
| Degradado de la ventana | `PintarDegradado` en `core/barra_lateral/barra_lateral.cc` |
| Cristal en Windows | `browser_desktop_window_tree_host_win.cc` (parche 0021) |
| Cristal en macOS | `browser_native_widget_mac.mm` (parche 0021) |
| Página de [Configuración](configuracion.md) | `appearance_page/appearance_page.html.ts` y `rumba/rumba_{paletas,muestra}.*`, en `chrome/browser/resources/settings/` |

Los colores de las paletas están dos veces: en `aspecto.cc` y en `rumba/paletas.ts`. Al cambiar uno, cambia el otro.

## Pendiente

- La parte de macOS está escrita y sin compilar (ver [compilar-chromium-mac.md](compilar-chromium-mac.md)).
