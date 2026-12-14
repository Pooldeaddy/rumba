# Espacios

Como en Arc, las pestañas se reparten en espacios: Personal, Trabajo, Estudio… Cada espacio tiene su color, y al cambiar de espacio el lateral solo enseña sus pestañas y el fondo toma su color. Las pestañas fijadas (favoritos) son comunes a todos.

## Cómo se usa

- **Puntos abajo del lateral.** Un punto por espacio, con su color; el del espacio actual es más grande y lleva un aro. Clic para cambiar de espacio. Al volver a un espacio se abre la última pestaña que usaste en él.
- **«+» a la derecha** crea un espacio nuevo (Personal, Trabajo, Estudio y después «Espacio N», cada uno de un color) con una pestaña nueva, y abre el editor para cambiarle el nombre o el color.
- **Icono de archivar a la izquierda («Limpiar»)** cierra todas las pestañas del espacio menos la actual. Se pueden recuperar con Ctrl+Mayús+T o desde el historial.
- **Cambiar el nombre o el color**: clic en la cabecera del espacio, arriba de sus pestañas.

Al abrir Rumba por primera vez, las pestañas sueltas se meten en un espacio «Personal» naranja. Las pestañas nuevas siempre van al espacio actual.

Rumba arranca de serie con «Continuar donde lo dejaste» (preferencia `session.restore_on_startup` en `core/preferencias/`): los espacios vuelven al abrirlo, como en Arc. Si alguien lo cambia en Configuración → Al iniciar, los espacios se pierden al cerrar Rumba.

Quien venga de Arc puede traer sus espacios: ver [importar-arc.md](importar-arc.md).

## Cómo está hecho

Cada espacio es un grupo de pestañas de Chromium, y el espacio actual es el grupo «enfocado» (función `TabGroupsFocusing` de Chromium 160, que Rumba activa de serie). Eso da gratis:

- solo se ven en el lateral las pestañas del grupo enfocado;
- las pestañas nuevas entran en el grupo enfocado;
- las pestañas de los otros espacios se congelan, así que **no gastan CPU** y Chromium puede descartarlas antes si falta memoria;
- el espacio actual se guarda con la sesión.

Rumba añade el selector de abajo (`core/espacios/selector_espacios.cc`), que además:

- mete en el espacio actual cualquier pestaña suelta que no esté fijada;
- crea «Personal» si no hay ningún espacio;
- vuelve a poner el nombre y el color de un espacio recién creado durante 5 s, porque el servicio de grupos guardados de Chromium los pisa justo después de crearlo;
- oculta el botón «Quitar enfoque» de la cabecera, porque en Rumba siempre hay un espacio activo.

Chromium tiñe además toda la ventana con el color del grupo enfocado, por encima del color elegido en Personalizar > Aspecto. Rumba lo quita (`UpdateFocusModeTheme` en `browser_tab_strip_controller.cc` y `tab_strip_collection_controller.cc`, parche 0008): el color del espacio solo tiñe el degradado del lateral, y el resto de la ventana sigue el color que elijas.

| Qué | Dónde |
| --- | --- |
| Selector, «Limpiar», crear espacios | `core/espacios/selector_espacios.cc` |
| Activar los grupos enfocados de serie | `chrome/browser/ui/ui_features.cc` (parche 0008) |
| Poner el selector bajo las pestañas | `chrome/browser/ui/views/tabs/vertical/vertical_tab_strip_bottom_container.cc` (parche 0008) |
| Ocultar «Quitar enfoque» | `chrome/browser/ui/views/tabs/common/tab_group_view.cc` (parche 0008) |
| Degradado con el color del espacio | `core/barra_lateral/barra_lateral.cc` (`PonerColorEspacio`) y `themed_background.cc` |

El selector solo aparece con el lateral desplegado. Con `--rumba-barra-clasica` no hay espacios automáticos: los grupos funcionan como en Chromium.

## Cómo probarlo

Arranca un perfil nuevo, abre unas pestañas y pulsa «+» abajo del lateral. Para una prueba con datos, carga una extensión desempaquetada que cree un grupo con `chrome.tabs.group()` y `chrome.tabGroups.update()`.
