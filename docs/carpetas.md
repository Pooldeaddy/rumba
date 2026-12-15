# Carpetas de pestañas

Dentro de cada espacio, las pestañas se pueden guardar en carpetas, como en Arc.

## Cómo se usa

- **Crear una**: clic derecho en una pestaña (o en varias elegidas con Ctrl o Mayús) → «Mover a una carpeta» → «Nueva carpeta». El nombre se escribe en el propio lateral. También con Ctrl+T → «Nueva carpeta con esta pestaña».
- **Abrir y cerrar**: clic en la cabecera. Cerrada, enseña cuántas pestañas guarda; si la pestaña que estás viendo está dentro, esa sigue a la vista.
- **Meter y sacar pestañas**: arrastrándolas, o con el mismo menú («Sacar de la carpeta»). Al parar un momento con la pestaña sobre una carpeta cerrada, se abre.
- **Cambiar el nombre**: doble clic en la cabecera, F2 o clic derecho.
- **Cambiarla de sitio**: arrastrando la cabecera.
- **Clic derecho en la cabecera**: nueva pestaña en la carpeta, cambiar el nombre, deshacer la carpeta (las pestañas se quedan) o cerrarla con sus pestañas (se recuperan con Ctrl+Mayús+T).
- **«Limpiar»** no cierra las pestañas que están en carpetas.

Una carpeta sin pestañas desaparece. No hay carpetas dentro de carpetas, y los favoritos (pestañas fijadas) no van en carpetas. Con el lateral encogido a iconos, las pestañas se ven seguidas, sin cabeceras.

Las carpetas vuelven al abrir Rumba y también al recuperar una pestaña cerrada. Se traen de Arc (ver [importar-arc.md](importar-arc.md)) y van en el archivo de espacios (ver [exportar-importar.md](exportar-importar.md)).

## Cómo está hecho

Los espacios ya usan los grupos de pestañas de Chromium, y un grupo no puede llevar otro dentro. Por eso una carpeta no es un objeto de Chromium: son **las pestañas seguidas de un espacio que llevan el mismo identificador**.

- **Datos**: cada pestaña guarda el identificador de su carpeta, y con la sesión va además el nombre y si está cerrada (clave `rumba_carpeta` de los datos extra de la pestaña, en JSON). Los nombres que se han cambiado con Rumba abierto mandan sobre los guardados.
- **Orden**: `Normalizar()` corrige lo que no pasa por nuestras funciones. Una pestaña abierta en medio de una carpeta entra en ella; una que se ha quedado lejos, se ha fijado o está en otro espacio, sale.
- **Dibujo**: la vista del grupo (`TabGroupView`) lleva una cabecera por carpeta. El reparto vertical la pone delante de su primera pestaña, mete las demás 14 px hacia dentro y esconde las de las carpetas cerradas.
- **Arrastrar pestañas**: Chromium decide el hueco; después, Rumba mira dónde está la pestaña respecto a las cabeceras y a sus vecinas, y la mete o la saca en el momento, con un margen para que no parpadee.

| Qué | Dónde |
| --- | --- |
| Qué carpeta tiene cada pestaña y cómo se guarda | `core/carpetas/datos_carpeta.cc` |
| Crear, mover, deshacer, normalizar | `core/carpetas/carpetas.cc` |
| Submenú de la pestaña | `core/carpetas/menu_carpetas.cc` |
| Cabecera | `core/carpetas/cabecera_carpeta.cc` |
| Cabeceras de un espacio y arrastre | `core/carpetas/carpetas_en_grupo.cc` |
| Enganches: reparto, arrastre, menú, sesión y pestañas cerradas | parche 0022 |
