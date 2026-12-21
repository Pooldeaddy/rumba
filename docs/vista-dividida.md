# Vista dividida

De dos a cuatro pestañas a la vez, como en Arc. Es la vista dividida de Chromium 160 (que solo admite dos), ampliada en Rumba a tres y cuatro paneles.

## Cómo se reparten

- **Dos**: una al lado de la otra, o una encima de otra (como en Chromium).
- **Tres**: tres columnas iguales; si la vista es «abajo» (apilada), tres filas.
- **Cuatro**: una rejilla de 2×2. El orden es arriba a la izquierda, arriba a la derecha, abajo a la izquierda y abajo a la derecha.

Los separadores se arrastran: con tres hay dos, cada uno entre dos paneles; con cuatro, uno vertical y otro horizontal, que mueven las dos columnas o las dos filas a la vez. Al añadir o quitar un panel, el espacio se vuelve a repartir por igual. Con tres o cuatro, el reparto no se guarda al cerrar.

## Cómo se usa

- **Arrastrando**: lleva una pestaña del lateral sobre la web. Se ve enseguida dónde quedará (izquierda, derecha o abajo) y al soltar se divide. Si vuelves al lateral o pulsas Esc, no cambia nada. Fuera de la ventana, la pestaña se va a una suya, como siempre.
  - Se junta con la web que estabas viendo. Si arrastras justo esa, se junta con la última que usaste antes.
  - Si la web que ves está fijada o en una carpeta, la nueva entra con ella. Si es un favorito, las dos quedan como favorito.
  - Si ya estás viendo una vista dividida de dos o tres, la pestaña entra como una más: soltándola a la izquierda (o arriba) va la primera; si no, la última. Con cuatro ya no caben más y la pestaña sale a una ventana nueva.
- **Desde la barra lateral**: clic derecho en otra pestaña → la opción de vista dividida, que la junta con la pestaña activa. Si la activa ya está dividida, «Añadir a la vista dividida» la mete como una más (hasta cuatro), y la opción de Chromium sirve para cambiar una de las que hay.
- **Ctrl+Alt+N**: vista dividida con una pestaña nueva al lado.
- **Barra de comandos** (Ctrl+T), escribiendo «dividida»:
  - «Vista dividida con una pestaña nueva»;
  - «Vista dividida con la pestaña siguiente» (la de debajo en el lateral, si es del mismo espacio; si ya estás en una vista dividida, la de debajo entra como una más, hasta cuatro);
  - «Separar la vista dividida»;
  - «Intercambiar los lados de la vista dividida» (con tres o cuatro, les da la vuelta: la última pasa a ser la primera).

Al cerrar una de las pestañas de una vista de tres o cuatro, las demás siguen divididas. Si sacas una pestaña de la vista arrastrándola en el lateral, la vista se deshace entera, como en Chromium.

Al importar desde Arc, sus vistas divididas pasan a ser vistas divididas de Rumba, con hasta cuatro pestañas ([importar-arc.md](importar-arc.md)).

## Dónde está

| Qué | Dónde |
| --- | --- |
| Acciones de la barra de comandos | `core/barra_comandos/barra_comandos.cc` (`VistaDividida`) |
| Arrastrar una pestaña sobre la web | `RumbaActualizarDivision()` en `chrome/browser/ui/views/tabs/dragging/tab_drag_controller.cc` y `RumbaArrastrar()` en `chrome/browser/ui/views/frame/multi_contents_view_drop_target_controller.cc` |
| La pestaña junto al puntero | `core/barra_lateral/etiqueta_arrastre.cc` |
| Importar las de Arc | `core/importar_arc/importar_arc.cc` (`AplanarConVistas`) |
| Vista dividida, menú y atajos | Chromium (`TabStripModel::AddToNewSplit`, `chrome/browser/ui/tabs/tab_menu_model.cc`) |
| Tres y cuatro: el modelo | `TabStripModel::RumbaAnadirADivision()` y `RumbaRehacerDivisiones()` en `chrome/browser/ui/tabs/tab_strip_model.cc`; el máximo, `split_tabs::kRumbaMaxPaneles` en `components/split_tabs/split_tab_visual_data.h` |
| Tres y cuatro: los paneles | `RumbaCalcular()`, `RumbaMostrar()`, `RumbaReordenar()` y `RumbaAlRedimensionar()` en `chrome/browser/ui/views/frame/multi_contents_view.cc`; el segundo separador, `MultiContentsResizeArea` con índice 1 |
| Tres y cuatro: en el lateral | `SplitTabView::CalculateVerticalLayout()` (filas de dos) en `chrome/browser/ui/views/tabs/common/split_tab_view.cc` |

## Cómo funciona el arrastre

Chromium saca la pestaña a otra ventana y solo divide si se para un segundo en el borde. Con la barra lateral, mientras el puntero está sobre la web:

1. La pestaña no sale de la ventana y se enseña la web con la que se juntará (`RumbaBuscarPareja()`).
2. La zona de soltar sale sin esperas: abajo en la franja de abajo del centro y, si no, la mitad en la que esté el puntero.
3. Al volver al lateral se quita la zona antes de cambiar de web. Al revés, la web que entra se quedaba estrecha hasta soltar.

## Tres y cuatro paneles por dentro

- Chromium da por hecho en muchos sitios que una vista dividida tiene dos pestañas. Las comprobaciones de «exactamente dos» pasan a «al menos dos» y usan la primera y la última (métricas, menús de intercambiar, cerrar y silenciar).
- Para añadir una, se deshace la vista y se vuelve a hacer con la nueva, con el mismo id y el mismo aspecto, así el resto de Chromium la ve como una actualización.
- Al cerrar una de tres o cuatro, Chromium deshace la vista entera; Rumba apunta las que quedan y, en cuanto termina de quitar la pestaña, la rehace con ellas.
- Al cerrar Rumba y volver a abrirlo, las vistas de 3 y 4 vuelven enteras. Al reabrir con Ctrl+Mayús+T una vista, una ventana o un espacio cerrados, las de 3 y 4 vuelven como pestañas sueltas (la papelera de Chromium solo guarda vistas de dos).
- La ventana tiene cuatro paneles siempre creados; solo se ven los que hacen falta. Al cambiar el orden en el modelo, se mueven los paneles en vez de las webs, para no recargar nada.

## Comprobado

El 16 de diciembre de 2026, con ratón simulado: soltar a la izquierda, a la derecha y abajo; arrastrar la pestaña activa; volver al lateral; Esc; con una web fijada, con un favorito y arrastrando un favorito; con la página ya dividida; y las cuatro acciones de la barra de comandos.

El 21 de diciembre de 2026, con tres y cuatro paneles: añadir con la barra de comandos y con «Añadir a la vista dividida» del menú del lateral; tres columnas y rejilla de 2×2; «Intercambiar los lados»; salir a otra pestaña y volver; cerrar un panel (por CDP y con Ctrl+W, que cierra solo el activo) y que las demás sigan divididas; cerrar Rumba y volver a abrirlo con la vista de cuatro entera; el lateral en filas de dos.

## Pendiente

- Probar con el ratón de verdad: mover los separadores con tres y con cuatro, y soltar una pestaña del lateral sobre una vista de dos o tres. El ratón simulado de las pruebas no llega a mover ni el separador de Chromium ni a arrastrar pestañas.

- Probar la importación de las vistas divididas de Arc.
