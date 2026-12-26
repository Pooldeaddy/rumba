# Biblioteca

Una página de Rumba (`rumba://rumba-biblioteca`) con lo que se guarda en este equipo. Ocupa toda la ventana y usa los colores de la paleta elegida en Aspecto.

## Cómo se abre

- **El botón de los libros**, abajo a la izquierda del lateral. Si ya estaba abierta, va a esa pestaña. Con clic derecho: Pestañas archivadas, Descargas, Notas, Calendario, Espacios, y «Archivar las demás pestañas del espacio».
- Ctrl+T → «Biblioteca», o el menú principal → Biblioteca.

En incógnito no existe, y con el lateral en iconos el botón no sale.

## Qué hay

| Sección | Dirección | Qué enseña |
| --- | --- | --- |
| Inicio | `#inicio` | Lo de hoy y lo próximo, el mes, «Recuérdame…» (entiende «llamar a Ana mañana a las 5»; sin fecha, mañana a las 9), las tres últimas notas, los escudos, las archivadas hace poco y tus dispositivos |
| Archivo | `#archivo` | [Pestañas archivadas](archivo.md), por día y por espacio |
| Descargas | `#descargas` | Las que van y todo el histórico, por días, con filtro por tipo: pausar, seguir, cancelar, repetir, abrir, ver en su carpeta y quitar de la lista. Van saliendo al bajar |
| Notas | `#notas`, `#notas/<id>`, `#notas/web/<dirección>` | [Notas](notas.md) |
| Calendario | `#calendario` | [Calendario](calendario.md) y [recordatorios](recordatorios.md) |
| Recordar | `#recordar`, `#recordar/<texto>` | [El historial con IA](recordar.md) |
| Ajustes | `#ajustes` | [Escudos](escudos.md) (`#escudos`), [espacios](sesiones-por-espacio.md) y [enlaces](enlaces.md) (`#espacios`), [sincronización](sincronizacion.md) (`#sincro`), [exportar, importar y recuperar los favoritos](exportar-importar.md) (`#copias`), [atajos](atajos.md) (`#atajos`) y el botón del asistente |
| Captura | `#captura/<hora>` | [Captura con notas](captura.md); no sale en el menú |

**«Buscar en todo»**, arriba a la derecha, mira a la vez en las notas y en las pestañas archivadas, y ofrece buscar lo mismo en el historial con la IA. Esc lo borra.

## Cómo está hecho

| Qué | Dónde |
| --- | --- |
| La página | `core/paginas/biblioteca.{html,css,ts}`, sobre `comun.{css,ts}` |
| Lo que le pide al navegador | `core/biblioteca/biblioteca.mojom`, `biblioteca_ui.{h,cc}` |
| Las descargas | `core/biblioteca/descargas.{h,cc}` |
| Abrirla en una sección | `core/biblioteca/abrir.{h,cc}` |
| El botón y su menú | `core/espacios/selector_espacios.cc` |

- **Colores**: `biblioteca_ui.cc` los pone en el propio HTML (`$i18n{rumbaAcento}`…), para que no se vea el cambio al abrir, y avisa con `CambioColores` si se cambia la paleta con la página abierta. Son los colores de relleno; el de los textos se aclara u oscurece en `biblioteca.css`.
- **Descargas**: Ctrl+J y «Mostrar todas» llevan a su sección. La página de Chromium, `rumba://downloads`, sigue estando: es la que enseña los archivos bloqueados por peligrosos («Revisar») y la de las ventanas de incógnito, que no tienen Biblioteca.
- **Iconos de las webs**: `chrome://favicon2`, del historial de este equipo. No se pide nada a la red (`allowGoogleServerFallback=0`).
- Los iconos del menú son `<symbol>` dentro de `biblioteca.html`.

Probado el 2026-12-22, en claro y oscuro, a 620, 960, 1500 y 2311 px: las seis secciones, las direcciones antiguas, crear una nota y encontrarla con el buscador, recordatorios escritos desde Inicio, cambiar la paleta con la página abierta, el menú del botón y poner un atajo que ya era de otra acción.
