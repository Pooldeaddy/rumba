# Vista dividida

Dos pestañas a la vez, una al lado de la otra, como en Arc. Es la vista dividida de Chromium 160, que funciona igual con la barra lateral.

## Cómo se usa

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
| Importar las de Arc | `core/importar_arc/importar_arc.cc` (`AplanarConVistas`) |
| Vista dividida, menú y atajos | Chromium (`TabStripModel::AddToNewSplit`, `chrome/browser/ui/tabs/tab_menu_model.cc`) |

## Pendiente

- Probar en el conjunto final: las acciones de la barra de comandos y la importación de las vistas divididas de Arc están compiladas pero sin probar a mano.
