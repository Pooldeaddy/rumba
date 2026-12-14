# Barra de comandos

Como en Arc, **Ctrl+T** abre un cuadro centrado sobre la web en lugar de una pestaña vacía.

- Escribe una dirección o una búsqueda y pulsa Intro: se abre en una pestaña nueva del espacio actual, con el buscador elegido.
- Debajo salen acciones de Rumba (modo oscuro, ocultar el lateral, historial, descargas, configuración, importar desde Arc…). Al escribir se filtran por nombre. Flecha abajo para ir a ellas, Intro o clic para hacerlas.
- Escape o clic fuera para cerrarla.

El botón «+» del lateral sigue abriendo una pestaña nueva directamente. Con `--rumba-barra-clasica`, Ctrl+T vuelve a abrir una pestaña nueva.

| Qué | Dónde |
| --- | --- |
| Cuadro, acciones y abrir lo escrito | `core/barra_comandos/barra_comandos.cc` |
| Ctrl+T | `chrome/browser/ui/views/frame/browser_view.cc`, `AcceleratorPressed` (parche 0008) |

Pendiente: sugerencias del historial y de las pestañas abiertas mientras escribes.
