# Pestañas archivadas

Las pestañas que llevan un tiempo sin usarse se cierran solas y quedan guardadas en una lista, como en Arc. Así el lateral no crece sin fin.

## Cómo se usa

- **De serie, al día sin usarlas.** Se cambia en la biblioteca → «Pestañas archivadas»: 12 horas, un día, una semana, un mes o nunca.
- **Nunca se archivan** los favoritos, las [webs fijadas y las de las carpetas](carpetas.md), las que están en vista dividida, la que tienes delante, la última que usaste en cada espacio, la única de un espacio, las que suenan, reproducen vídeo o comparten pantalla, ni las que avisarían al cerrarse por tener algo sin guardar.
- **Recuperar una**: clic en ella en la lista. Vuelve a su espacio, si sigue existiendo.
- **«Limpiar»**, el botón de abajo a la izquierda, archiva de golpe las demás pestañas del espacio, menos las fijadas. Si no hay nada que archivar, abre la lista. Con clic derecho en él salen «Pestañas archivadas», «Notas» y «Espacios y enlaces».
- La lista también se abre desde Ctrl+T → «Pestañas archivadas». Guarda las 1000 últimas. Las páginas internas (`rumba://`) se cierran igual, pero no se apuntan.

«Borrar datos de navegación» con el historial marcado borra también las archivadas de ese periodo. En incógnito no se archiva nada y el botón no sale.

## Cómo está hecho

El selector de espacios revisa las pestañas cada 10 minutos. El plazo cuenta desde la última vez que la pestaña estuvo delante y nunca desde antes de que el archivo empezara a funcionar (`rumba.archivo.desde`): quien actualiza Rumba con cien pestañas viejas no las ve desaparecer de golpe.

| Qué | Dónde |
| --- | --- |
| Lista guardada y preferencias | `core/archivo/archivo.cc` |
| Qué se archiva y cuándo | `core/archivo/archivador.cc`, `SelectorEspacios::RevisarArchivo` |
| Página | `core/biblioteca/biblioteca_ui.cc`, `core/paginas/biblioteca.*` |
| Borrar con los datos de navegación | parche 0024 |

La lista está en `Rumba archivo.json`, dentro del perfil, sin cifrar, como el historial.
