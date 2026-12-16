# Vista dividida

Dos pestañas a la vez, una al lado de la otra, como en Arc. Es la vista dividida de Chromium 160, que funciona igual con la barra lateral.

## Cómo se usa

- **Arrastrando**: lleva una pestaña del lateral sobre la web. Se ve enseguida dónde quedará (izquierda, derecha o abajo) y al soltar se divide. Si vuelves al lateral o pulsas Esc, no cambia nada. Fuera de la ventana, la pestaña se va a una suya, como siempre.
  - Se junta con la web que estabas viendo. Si arrastras justo esa, se junta con la última que usaste antes.
  - Si la web que ves está fijada o en una carpeta, la nueva entra con ella. Si es un favorito, las dos quedan como favorito.
  - Si ya estás viendo una vista dividida, no se puede añadir una tercera: la pestaña sale a una ventana nueva.
- **Desde la barra lateral**: clic derecho en otra pestaña → la opción de vista dividida, que la junta con la pestaña activa. Si la activa ya está dividida, la opción sirve para cambiar una de las dos.
- **Ctrl+Alt+N**: vista dividida con una pestaña nueva al lado.
- **Barra de comandos** (Ctrl+T), escribiendo «dividida»:
  - «Vista dividida con una pestaña nueva»;
  - «Vista dividida con la pestaña siguiente» (la de debajo en el lateral, si es del mismo espacio);
  - «Separar la vista dividida»;
  - «Intercambiar los lados de la vista dividida».

Al importar desde Arc, sus vistas divididas pasan a ser vistas divididas de Rumba ([importar-arc.md](importar-arc.md)).

## Dónde está

| Qué | Dónde |
| --- | --- |
| Acciones de la barra de comandos | `core/barra_comandos/barra_comandos.cc` (`VistaDividida`) |
| Arrastrar una pestaña sobre la web | `RumbaActualizarDivision()` en `chrome/browser/ui/views/tabs/dragging/tab_drag_controller.cc` y `RumbaArrastrar()` en `chrome/browser/ui/views/frame/multi_contents_view_drop_target_controller.cc` |
| La pestaña junto al puntero | `core/barra_lateral/etiqueta_arrastre.cc` |
| Importar las de Arc | `core/importar_arc/importar_arc.cc` (`AplanarConVistas`) |
| Vista dividida, menú y atajos | Chromium (`TabStripModel::AddToNewSplit`, `chrome/browser/ui/tabs/tab_menu_model.cc`) |

## Cómo funciona el arrastre

Chromium saca la pestaña a otra ventana y solo divide si se para un segundo en el borde. Con la barra lateral, mientras el puntero está sobre la web:

1. La pestaña no sale de la ventana y se enseña la web con la que se juntará (`RumbaBuscarPareja()`).
2. La zona de soltar sale sin esperas: abajo en la franja de abajo del centro y, si no, la mitad en la que esté el puntero.
3. Al volver al lateral se quita la zona antes de cambiar de web. Al revés, la web que entra se quedaba estrecha hasta soltar.

## Comprobado

El 16 de diciembre de 2026, con ratón simulado: soltar a la izquierda, a la derecha y abajo; arrastrar la pestaña activa; volver al lateral; Esc; con una web fijada, con un favorito y arrastrando un favorito; con la página ya dividida; y las cuatro acciones de la barra de comandos.

## Pendiente

- Probar la importación de las vistas divididas de Arc.
