# Espacios

Como en Arc, las pestañas se reparten en espacios: Personal, Trabajo, Estudio… Cada espacio tiene su color, y al cambiar de espacio el lateral solo enseña sus pestañas y el fondo toma su color. Los pines (arriba, en cuadrícula) son comunes a todos; cada espacio tiene además sus [favoritos y carpetas](carpetas.md).

## Cómo se usa

- **Puntos abajo del lateral.** Un punto por espacio, con su color; el del espacio actual es más grande y lleva un aro. Clic para cambiar de espacio. Al volver a un espacio se abre la última pestaña que usaste en él. Si no caben todos, los puntos se aprietan.
- **«+» a la derecha** crea un espacio nuevo (Personal, Trabajo, Estudio y después «Espacio N»; toma el primer nombre y el primer color que no use ya otro) al final, con una pestaña nueva, y abre el editor junto a su punto para cambiarle el nombre o el color.
- **El botón de la izquierda** abre la [Biblioteca](biblioteca.md). Con clic derecho, sus secciones y «Archivar las demás pestañas del espacio»: archiva todas menos la actual y los [favoritos](carpetas.md), y las deja en la lista de [pestañas archivadas](archivo.md). También vuelven con Ctrl+Mayús+T.
- **Cambiar el nombre o el color**: clic derecho en el punto del espacio, o clic en el punto del espacio en el que ya estás. Se abre un menú junto al punto, con el nombre, el color y: abrir una pestaña en el espacio, moverlo a una ventana nueva, ir a su [sesión propia](sesiones-por-espacio.md) y sus [enlaces](enlaces.md), y eliminarlo (pregunta antes). No hay cabecera encima de las pestañas: el punto marcado ya dice en qué espacio estás.

Cerrar la última pestaña de un espacio no lo quita: se abre otra en su lugar. Para quitarlo, «Eliminar el espacio».

Al abrir Rumba por primera vez, las pestañas sueltas se meten en un espacio «Personal» naranja. Las pestañas nuevas siempre van al espacio actual.

Rumba arranca de serie con «Continuar donde lo dejaste» (preferencia `session.restore_on_startup` en `core/preferencias/`): los espacios vuelven al abrirlo, como en Arc. Si alguien lo cambia en Configuración → Al iniciar, los espacios se pierden al cerrar Rumba.

Tras un cierre brusco (un fallo, un corte de luz) también vuelven solos, sin la pregunta de Chromium. Si el fallo se repite antes de dos minutos, sí pregunta, para no entrar en bucle (`core/sesiones/tras_fallo.cc`, parche 0024).

Quien venga de Arc puede traer sus espacios: ver [importar-arc.md](importar-arc.md).

## Cómo está hecho

Cada espacio es un grupo de pestañas de Chromium, y el espacio actual es el grupo «enfocado» (función `TabGroupsFocusing` de Chromium 160, que Rumba activa de serie). Eso da gratis:

- solo se ven en el lateral las pestañas del grupo enfocado;
- las pestañas nuevas entran en el grupo enfocado;
- las pestañas de los otros espacios se congelan, así que **no gastan CPU** y Chromium puede descartarlas antes si falta memoria;
- el espacio actual se guarda con la sesión.

Rumba añade el selector de abajo (`core/espacios/selector_espacios.cc`), que además:

- mete en el espacio actual cualquier pestaña suelta que no sea un pin;
- crea «Personal» si no hay ningún espacio;
- vuelve a poner el nombre y el color de un espacio recién creado durante 5 s, porque el servicio de grupos guardados de Chromium los pisa justo después de crearlo;
- oculta la cabecera del espacio actual encima de sus pestañas (alto 0 en `tab_group_view_vertical_layout.cc`, parche 0008), y con ella el botón «Quitar enfoque», porque en Rumba siempre hay un espacio activo.

Chromium tiñe además toda la ventana con el color del grupo enfocado, por encima del color elegido en Personalizar > Aspecto. Rumba lo quita (`UpdateFocusModeTheme` en `browser_tab_strip_controller.cc` y `tab_strip_collection_controller.cc`, parche 0008): el color del espacio solo tiñe el degradado del lateral, y el resto de la ventana sigue el color que elijas.

| Qué | Dónde |
| --- | --- |
| Selector, botón de la Biblioteca, crear y editar espacios | `core/espacios/selector_espacios.cc` |
| Ocultar la cabecera del espacio actual | `chrome/browser/ui/views/tabs/common/tab_group_view_vertical_layout.cc` (parche 0008) |
| Textos del menú y de los avisos | `core/espacios/textos.cc`, `chrome/browser/ui/views/tabs/groups/` (parche 0025) |
| Activar los grupos enfocados de serie | `chrome/browser/ui/ui_features.cc` (parche 0008) |
| Poner el selector bajo las pestañas | `chrome/browser/ui/views/tabs/vertical/vertical_tab_strip_bottom_container.cc` (parche 0008) |
| Ocultar «Quitar enfoque» | `chrome/browser/ui/views/tabs/common/tab_group_view.cc` (parche 0008) |
| Degradado con el color del espacio | `core/barra_lateral/barra_lateral.cc` (`PonerColorEspacio`) y `themed_background.cc` |

El selector solo aparece con el lateral desplegado. Con `--rumba-barra-clasica` no hay espacios automáticos: los grupos funcionan como en Chromium.

## Cómo probarlo

Arranca un perfil nuevo, abre unas pestañas y pulsa «+» abajo del lateral. Para una prueba con datos, carga una extensión desempaquetada que cree un grupo con `chrome.tabs.group()` y `chrome.tabGroups.update()`.

## Varias ventanas

Desde la 1922, todas las ventanas del perfil enseñan **los mismos espacios, favoritos, carpetas y pines** (`core/sincro/ventanas.{h,cc}`). Una ventana nueva sale ya con todo y en el espacio que estabas viendo. Lo que se cambia en una pasa a las demás en un momento. Las de incógnito van aparte.

- **De cada ventana**: las pestañas del día, el espacio que se ve y qué carpetas están abiertas.
- **Un espacio se quita de todas** solo con «Eliminar el espacio» (o si se quita en otro equipo). Si se cierra su última pestaña en una ventana y sigue en las demás, vuelve a salir.
- **Si dos ventanas traían cosas distintas**, se suman: no se borra nada.
- **Cómo se reconocen**: por el identificador de sincronización y, si no, por nombre y color. Después se compara cada ventana con cómo estaba la última vez que se miró.
- **Carpetas**: la misma tiene otro identificador en cada ventana, con un «~» detrás (`IdComun`, `OtroId`), para poder estar abierta en una y cerrada en otra.
- **Hacia fuera habla una sola**, la que lleva más tiempo abierta (`ventanas::Principal`): la sincronización y las copias de espacios cuentan cada uno una vez. Chromium guarda una copia de cada grupo; de las demás ventanas se quitan (`UnsaveGroup`) para que no se acumulen.
- No se iguala nada mientras se arrastra, se recupera la sesión o se cierra una ventana.
