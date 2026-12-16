# Barra de comandos

Como en Arc, **Ctrl+T** y el botón **«+»** del lateral abren un cuadro centrado sobre la web en lugar de una pestaña vacía.

- Escribe una dirección o una búsqueda y pulsa Intro: se abre en una pestaña nueva del espacio actual, con el buscador elegido.
- Mientras escribes salen sugerencias, como en la barra de direcciones: páginas del historial, marcadores, búsquedas y pestañas abiertas. Las pestañas que ya están abiertas dicen «Ir a la pestaña» y van a ella en lugar de abrirla otra vez. Intro abre la primera sugerencia.
- Debajo salen acciones de Rumba (modo oscuro, ocultar el lateral, vista dividida, resumir la página, asistente, pestañas archivadas, notas, sesión separada para el espacio, historial, descargas, configuración, importar desde Arc, exportar los espacios, canal Beta o Estable de las actualizaciones…). Al escribir se filtran por nombre; si lo escrito son dos palabras o más y es el principio de una acción («nueva carpeta», «exportar mis»), esa acción va la primera e Intro la ejecuta. Flechas arriba y abajo para moverte por la lista, Intro o clic para elegir.
- En incógnito no salen las acciones del asistente, el archivo, las notas y las sesiones.
- Escape o clic fuera para cerrarla.

Con `--rumba-barra-clasica`, los dos vuelven a abrir una pestaña nueva.

| Qué | Dónde |
| --- | --- |
| Cuadro, sugerencias, acciones y abrir lo escrito | `core/barra_comandos/barra_comandos.cc` |
| Ctrl+T y «+» | `RumbaAbrirBarraComandos()` en `chrome/browser/ui/views/frame/browser_view.cc` (parche 0008); el botón, en `tabs/shared/new_tab_button.cc` |

Las sugerencias salen de los mismos sitios que en la barra de direcciones (historial, marcadores, accesos directos, buscador) y de las pestañas abiertas. Las del buscador siguen el ajuste «Autocompletar búsquedas y URLs» de Configuración.
