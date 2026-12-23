# Barra de comandos

Como en Arc, **Ctrl+T** y el botón **«+»** del lateral abren un cuadro centrado sobre la web en lugar de una pestaña vacía.

- Escribe una dirección o una búsqueda y pulsa Intro: se abre en una pestaña nueva del espacio actual, con el buscador elegido.
- Con el cuadro vacío salen **las webs que más usas** (con su icono) y unas pocas acciones: copiar la dirección, resumir la página, reabrir la pestaña cerrada…
- Mientras escribes salen sugerencias, como en la barra de direcciones: páginas del historial, marcadores, búsquedas y pestañas abiertas, con el icono de cada web. Las pestañas que ya están abiertas dicen «Ir a la pestaña» y van a ella en lugar de abrirla otra vez. Intro abre la primera sugerencia.
- **Elegir de la lista**: con las flechas arriba y abajo, e Intro abre la elegida. En Mac, Chromium no deja que Intro pulse un botón con el foco (solo el espacio): lo hace la propia fila (`Fila::OnKeyPressed()`).
- **Autocompletar**: como en la barra de direcciones, lo que escribes se completa en el propio cuadro con una web que ya has usado («you» → «youtube.com», lo añadido seleccionado). Intro la abre directamente; seguir escribiendo lo sustituye; borrar no lo vuelve a poner.
- Debajo salen acciones, cada una con su icono: de la página (copiar la dirección, buscar en la página, traducir, imprimir, guardar, zoom, pantalla completa, código fuente, herramientas para desarrolladores), de las pestañas (reabrir la cerrada, duplicar, cerrar, buscar entre las abiertas, vista dividida, fijar, carpetas) y de Rumba (modo oscuro, ocultar el lateral, resumir la página, asistente, pestañas archivadas, notas, sesión separada para el espacio, historial, descargas, contraseñas, administrador de tareas, configuración, importar desde Arc, exportar los espacios, canal Beta o Estable de las actualizaciones, leer en voz alta, captura con notas, añadir la web como panel, modo concentración…). Al escribir se filtran por nombre; si lo escrito son dos palabras o más y es el principio de una acción («nueva carpeta», «exportar mis»), esa acción va la primera e Intro la ejecuta. Flechas arriba y abajo para moverte por la lista, Intro o clic para elegir.
- En incógnito no salen las acciones del asistente, el archivo, las notas y las sesiones.
- Escape o clic fuera para cerrarla.
- Es un cuadro compacto: el 42 % del ancho de la web, entre 380 y 620 píxeles.
- **Calculadora**: una cuenta («2+3*4», «15% de 80», «80 + 10%», «(1,5+2)^2», «3 x 4») sale arriba con su resultado; Intro o un clic lo copian. También **unidades**: «10 km en millas», «70 °F a C», «1,5 kg en lb», «5 GB to MB» (longitud, peso, volumen, velocidad, datos y temperatura). Todo se calcula en el equipo, sin preguntar al buscador. Un número solo o una dirección («192.168.1.1») no son cuentas.
- **Notas**: lo escrito (desde 2 letras) también se busca en tus notas, en el título y en el texto; salen hasta 3, y al elegir una se abre en la Biblioteca (`#notas/<id>`). El historial ya sale en las sugerencias.

Con `--rumba-barra-clasica`, los dos vuelven a abrir una pestaña nueva.

| Qué | Dónde |
| --- | --- |
| Cuadro, sugerencias, acciones y abrir lo escrito | `core/barra_comandos/barra_comandos.cc` |
| Cuentas y unidades | `core/barra_comandos/calculadora.cc`, con pruebas en `calculadora_unittest.cc` (`rumba_calculadora_unittests`) |
| Ctrl+T y «+» | `RumbaAbrirBarraComandos()` en `chrome/browser/ui/views/frame/browser_view.cc` (parche 0008); el botón, en `tabs/shared/new_tab_button.cc` |

Las sugerencias salen de los mismos sitios que en la barra de direcciones (historial, marcadores, accesos directos, buscador) y de las pestañas abiertas. Las del buscador siguen el ajuste «Autocompletar búsquedas y URLs» de Configuración.
