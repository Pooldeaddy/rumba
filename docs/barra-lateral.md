# Barra lateral de Rumba

La ventana de Rumba sigue el prototipo de `diseno/prototipo/project/Main.dc.html`, inspirado en Arc: las pestañas van en una barra lateral a la izquierda, arriba hay una barra fina con los botones y la dirección, y la web ocupa el resto de la ventana, en un recuadro con las esquinas redondeadas.

Se construye sobre la barra lateral de pestañas nativa de Chromium 160. Es nativa, no una página web, así que no gasta un proceso más de memoria.

## Qué hay ya (parche 0008)

- **Pestañas en el lateral de serie.** Preferencia `vertical_tabs.enabled` en `core/preferencias/`. Se puede volver a las pestañas de arriba en Configuración > Aspecto > Posición de las pestañas.
- **Barra superior fina (34 px).** Va de lado a lado de la ventana, a la altura de los botones de minimizar, maximizar y cerrar, que quedan centrados en ella.
  - A la izquierda del todo, el menú principal. Detrás, sobre el lateral, los botones (recargar, página principal, vista dividida, extensiones…). Caben tantos como permita el ancho del lateral desplegado; los que no caben van al panel de «»».
  - **El panel de «»»**, con el mismo cristal que los menús en Windows: un clic en una fila es un clic en su botón. Las filas se arrastran: dentro del panel se ordenan (una línea marca el sitio) y fuera se llevan a cualquier zona de la barra. Sobre el lateral ya no cabe ninguno más, así que al meter uno, el último que se veía pasa a «»»; en las otras zonas hay sitio. El panel sigue abierto para sacar varios, y se cierra si ya caben todos. Al revés, soltar un botón de la barra sobre «»» lo guarda dentro. Los de «Personalizar la barra de herramientas» se mueven todos juntos.
  - **En Mac, con el lateral desplegado, esos botones van en una segunda fila**, debajo del semáforo, y las pestañas empiezan bajo ella. Se quita en Configuración › Aspecto (`kPrefIconosBajoSemaforo`): entonces van siempre al lado del semáforo. Las flechas, la dirección y la web no se mueven. En iconos u oculto no caben ahí y siguen al lado del semáforo; al plegar y desplegar se deslizan de un sitio al otro. La barra es entonces más alta, con forma de L: a la derecha de la segunda fila ni pinta ni recibe el ratón (`rumba::DarForma()` y `kBajadaBotones` en `barra_superior.{h,cc}`).
  - Encima de la esquina de la web hay otra zona de botones, con las flechas de atrás y adelante de serie.
  - Tres zonas más: pegada a la izquierda de la barra de direcciones, pegada a su derecha y al borde derecho de la ventana. En total cinco, cada una con su fila de huecos: dentro de una zona los botones van seguidos a la misma distancia, nunca uno encima de otro. Mientras se arrastra un botón se ven las zonas como recuadros suaves, y la de debajo del ratón se marca más. Si los de la derecha no dejan sitio para la dirección (160 px como mínimo), los últimos van al menú «»». Ahí, el clic derecho en una fila abre el menú de su botón.
  - Los botones del lateral (cambiar el modo del lateral, espacios y grupos guardados, buscar pestañas) también están aquí, ordenables como los demás: el lateral ya no tiene su fila de botones arriba y gana ese sitio para las pestañas.
  - Los botones se ordenan arrastrándolos, también de una zona a la otra. El botón cogido crece un poco y los demás se deslizan para hacerle sitio; al soltarlo vuelve a su hueco con un pequeño rebote. En cuanto se mueve el ratón se cancela el menú que algunos botones abren si se mantienen pulsados (antes, arrastrando despacio, salía ese menú y el botón se quedaba encima de otro). El orden se guarda por zonas en las preferencias `rumba.barra_superior.orden`, `orden_web`, `orden_antes_direccion`, `orden_tras_direccion` y `orden_derecha` del perfil.
  - **Cada extensión fijada es un botón más.** Se arrastra sola a cualquier zona, y dentro o fuera de «»», sin llevarse a las otras ni al botón de las extensiones. Mientras no se haya movido, va delante de ese botón, también si está oculto. El botón de las extensiones se oculta como los otros; las que no estén fijadas siguen en el menú principal → Extensiones, y si una abre su ventana sin estar fijada, su icono sale mientras tanto. Por dentro: `ExtensionsToolbarDesktop::RumbaSoltarIconos()` saca los iconos de su contenedor y los deja como hijos directos de la barra; se guardan con el nombre `Extension:<id>` (`kClaveBoton`) y, sin sitio propio, siguen a su vecino (`kClaveVecino`). Se borran en el destructor de `ToolbarView`, antes que el contenedor. En las ventanas de aplicaciones web siguen como en Chromium.
  - **Personalizar la barra**: clic derecho en un hueco de la barra (o en uno de los botones que se pueden ocultar) → «Personalizar la barra…». Sale un panel ahí mismo con un interruptor por botón, y cada cambio se ve al momento: a la izquierda los principales (lateral, recargar, adelante, inicio, dividir, grupos, buscar, modo oscuro, escudos, asistente, extensiones, descargas, historial y marcadores); a la derecha, los demás que Chromium deja añadir (contraseñas, imprimir, traducir…). Quitar un botón no apaga su función: los escudos siguen protegiendo y Ctrl+R sigue recargando. Los de Rumba se sincronizan; los de Chromium, no. Código: `core/barra_lateral/personalizar.cc` (el panel) y `ToolbarView::RumbaPersonalizar()` (qué botones hay); lo abre la orden de Chromium `IDC_SHOW_CUSTOMIZE_CHROME_TOOLBAR`, también desde Configuración → Aspecto
  - **Descargas, historial, incógnito y los demás que se añaden** también son un botón cada uno: se arrastran sueltos a cualquier zona. Chromium los lleva en una sola caja (`PinnedToolbarActionsContainer`) y antes se movían todos a la vez; `RumbaSoltarBotones()` los saca de ella, igual que los de las extensiones, y se guardan con el nombre `Accion:<acción>`. Mientras no se mueva, cada uno va donde estaba la caja, así que se conserva el orden de antes. En las ventanas de aplicaciones web siguen como en Chromium.
  - Lo que se añade en «Personalizar la barra» (Lista de lectura, Imprimir, Página principal…) sale en la zona de encima de la web, junto a las flechas, hasta que se arrastra a otra. Los botones de grupos, de buscar pestañas y de las extensiones se pueden ocultar.
  - La barra de direcciones va centrada respecto a la web, con 480 px como mucho. Si no cabe centrada, primero encoge hasta 320 px y luego se aparta. En Configuración > Aspecto, «Barra de direcciones centrada en la web» se puede quitar para centrarla en toda la ventana, como al principio.
  - **También puede ir en el lateral**, encima de los pines: Configuración > Aspecto > «Barra de direcciones en el lateral», o Ctrl+T y «Barra de direcciones en el lateral» / «Barra de direcciones arriba». Viene quitada. Lleva 12 px de aire por encima (`kAireSobreDireccion`). Solo está ahí con el lateral desplegado: en iconos, oculto o a pantalla completa vuelve arriba, para que la dirección siempre se vea. Las sugerencias salen más anchas que el lateral, por encima de la web (460 px, o lo que quepa en la ventana).
  - Opción «Botones con fondo y sombra» (Configuración > Aspecto, apagada de serie): los botones de la barra llevan un fondo redondo con una sombra suave, como si tuvieran el ratón encima, y al pasar el ratón se marca más.
  - Mientras carga una web, un trazo corto va y viene por el borde de abajo de la dirección. Lo mueve el compositor, sin repintar la ventana. Las cargas de menos de 120 ms no lo enseñan.
  - Debajo ya no hay fila de herramientas: la web empieza justo bajo la barra, sin línea de separación.
- **Menú principal como el de Arc.** Lo abre el logo de Rumba, a la izquierda del todo. Es corto, con iconos y por grupos: el navegador (predeterminado, actualizaciones, importar), abrir (pestaña, ventana, incógnito), submenús (Espacios, Pestañas, Biblioteca; Página, Extensiones, Desarrollador), Aspecto, Configuración e Imprimir, y al final el perfil, cerrar y salir. «Usar Rumba como navegador predeterminado» solo sale si no lo es. Configuración se abre también con Ctrl+coma.
- **La web en un recuadro.** Separada 8 px de los bordes, con las esquinas redondeadas (10 px) y una línea fina alrededor, del color de la ventana algo más oscuro. Es igual con la vista dividida y con un panel abierto a un lado (asistente, marcadores…). El fondo alrededor es del mismo color que el lateral.
- **Material y color.** La ventana es de cristal, como los menús, con un degradado de la paleta elegida. Con la ventana inactiva, el tinte baja a la mitad. Ver [aspecto.md](aspecto.md).
- **Carpetas de pestañas** dentro de cada espacio. Ver [carpetas.md](carpetas.md).
- **Pines en cuadrícula.** Las pestañas fijadas van en casillas de 44 px de alto con 8 px de separación, 4 por fila como mucho. Cada fila ocupa todo el ancho: con 3 pines, 3 casillas más anchas. Si hay más de una fila se reparten (5 son 3 y 2). Al anclar o desanclar se recolocan con un rebote suave. Con el lateral en iconos van una por fila.
- **Espacios.** Puntos de color abajo del lateral, el botón de la [Biblioteca](biblioteca.md) a su izquierda y el degradado con el color del espacio. Ver [espacios.md](espacios.md).
- **Avisos sin leer en los pines.** Si una web anclada pone el número en su título, como hacen Gmail, Outlook, WhatsApp o Slack («(3) Bandeja de entrada»), su casilla lleva una píldora con el número (hasta «99+»); un punto si el título empieza por «•» o «*». Código: `core/barra_lateral/no_leidos.cc` y `chrome/browser/ui/views/tabs/common/tab_view.cc`.
- **Tarjetas abajo del lateral**: la próxima reunión con «Unirse» ([calendario.md](calendario.md)) y la nota de la web que estás viendo ([notas.md](notas.md)).
- **Tres modos del lateral**, con el botón de arriba del lateral o Ctrl+Mayús+L: desplegado, solo iconos y oculto del todo. Oculto, la web ocupa todo el ancho; al llevar el ratón al borde izquierdo sale el lateral entero flotando por encima de la web, y se va al quitarlo. Flotando ocupa todo el alto, separado de los bordes de la ventana; siempre es del mismo tamaño (no crece ni encoge al salir) y tiene las cuatro esquinas bien redondeadas (16 px) y sombra, como una tarjeta. Con Mica, Mica Alt o Acrílico sigue siendo translúcido: deja ver la web de detrás desenfocada, como el lateral fijo deja ver el escritorio. No tiene opciones: siempre es así. Ctrl+Mayús+S lo oculta o lo deja como estaba. La barra superior se queda siempre. Las ventanas nuevas se abren como la última.
- **Modo oscuro para webs.** Botón de la luna junto al menú. Ver [modo-oscuro.md](modo-oscuro.md).
- **Pantalla completa.** En Mac se ve igual que en ventana: la misma barra, el mismo lateral, los mismos colores y la web redondeada. Solo cambia que los botones van en una fila, porque no hay semáforo que esquivar. macOS pone la barra en otra ventana, encima (`rumba_separada` en `browser_view_tabbed_layout_impl.cc`): no se puede medir una contra otra, el degradado se continúa a mano (`ThemedBackground::PintarPaleta`) y la barra tiene capa propia, así que al perder la forma de «L» hay que quitarle la máscara (`DarForma()`). Se puede recoger con Visualización > «Mostrar siempre la barra de herramientas en el modo de pantalla completa». Con un vídeo no se ve nada de esto. En Windows, a pantalla completa no hay barra ni lateral.
- **Menús que se despliegan.** Los menús (clic derecho en el lateral, en una pestaña, en una carpeta…) bajan desde arriba en vez del fundido de Windows, como en Arc.
- **Menú de una pestaña, corto y con iconos**, como el principal: lo de la web (volver a su página, copiar el enlace, recargar, duplicar, silenciar), organizar (pines, favoritos, carpeta, espacio, vista dividida) y cerrar.

Para ver la ventana de Chromium tal cual, arranca con `--rumba-barra-clasica`.

## Dónde está

| Qué | Dónde |
| --- | --- |
| Medidas y degradado | `core/barra_lateral/barra_lateral.cc` |
| Barra superior: zonas y orden de los botones, arrastrar, panel de «»» y dirección centrada | `core/barra_lateral/barra_superior.cc`, con pruebas en `barra_superior_unittest.cc` (`rumba_barra_superior_unittests`) |
| Línea alrededor de la web | `core/barra_lateral/borde_web.cc` |
| Trazo de carga de la dirección | `core/barra_lateral/indicador_carga.cc` |
| Menú principal | `AppMenuModel::RumbaBuild()` en `chrome/browser/ui/toolbar/app_menu_model.cc` (parche 0025) y acciones en `core/barra_comandos/acciones.h` |
| Modos del lateral | `chrome/browser/ui/tabs/vertical_tab_strip_state_controller*.cc` y `views/frame/vertical_tab_strip_region_view.cc` (parche 0025) |
| Preferencia del orden | `core/preferencias/` y `chrome/browser/profiles/pref_service_builder_utils.cc` (parche 0003) |
| Llevar la barra de direcciones al lateral y traerla | `ToolbarView::RumbaColocarDireccion()` en `toolbar_view.cc`; su sitio, en `vertical_tab_strip_region_view.cc` (parche 0008) |
| Ancho de las sugerencias | `RoundedOmniboxResultsFrame::RumbaAncho()` en `chrome/browser/ui/views/omnibox/` |
| Usar la barra superior en la barra de herramientas | `chrome/browser/ui/views/toolbar/toolbar_view.cc` (parche 0008) |
| Colocación de la barra superior, el lateral y la web | `chrome/browser/ui/views/frame/layout/browser_view_tabbed_layout_impl.cc` (parche 0008) |
| Altura de botones y dirección (28 px) | `chrome/browser/ui/layout_constants.cc` (parche 0008) |
| Botones de la ventana a la altura de la barra | `chrome/browser/ui/views/frame/browser_frame_view_win.cc` (parche 0008) |
| Pintar el degradado en el marco | `chrome/browser/ui/views/frame/themed_background.cc` (parche 0008) |
| Cuadrícula de pines | `core/carpetas/zona_favoritos.cc`, `chrome/browser/ui/views/tabs/common/pinned_tab_container_view_vertical_layout.cc` y alto de casilla en `chrome/browser/ui/layout_constants.cc` (parche 0008) |
| Rebote de los pines | `chrome/browser/ui/views/tabs/common/tab_collection_animating_layout_manager.cc` (parche 0025) |

También: [barra de comandos](barra-comandos.md) (Ctrl+T), [vista previa de enlaces](vista-previa.md) y [escudos](escudos.md).

## Pendiente, según el prototipo

1. ~~Vista dividida desde el lateral.~~ Hecha ([vista-dividida.md](vista-dividida.md)).
2. En Mac, dejar sitio a los botones de la ventana a la izquierda de la barra superior (hecho en parte, sin probar).

## Cómo probar los pines

Las pestañas fijadas al arrancar están protegidas contra cambios externos en el perfil. Para una prueba rápida, fija pestañas con el botón derecho > Fijar, o carga una extensión desempaquetada que llame a `chrome.tabs.create({url, pinned: true})`.
