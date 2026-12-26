# Novedades al actualizar

La primera vez que se abre Rumba tras actualizarse:

- **La ventanita**, abajo a la derecha: la versión, hasta tres cosas nuevas y cuántas correcciones hay además. «Ver todo» lleva a la página; la × la cierra. No quita el teclado a lo que se esté haciendo, sigue a la ventana al moverla y se cierra al poner algo a pantalla completa.
- **La página**, `rumba://rumba-novedades`, en una pestaña detrás: lo nuevo, lo corregido y las versiones anteriores plegadas. Si se han saltado versiones, esas salen desplegadas.

Se enseña una vez por perfil. No sale en perfiles recién creados, en incógnito ni en ventanas de aplicaciones. La página se puede abrir siempre con «Novedades de Rumba» en la barra de comandos (Ctrl+T).

En la web, la misma lista está en `/<idioma>/novedades/`, con enlace en el pie. Solo lleva las versiones ya publicadas.

## Escribir las de una versión

Todos los textos están en `core/novedades/novedades.json`, en español, inglés, portugués, francés y alemán (el alemán, solo para la web). La versión nueva va la primera:

- `nuevo`: título y una frase. Las tres primeras son las de la ventanita.
- `corregido`: una frase con lo que pasaba, que es lo que reconoce quien lo sufría.
- `solo`: `"windows"` o `"mac"`, si es de un solo sistema. Sin él, sale en los dos.
- `fecha`: vacía. La pone el guion de publicar.

Si una versión solo trae cambios de un sistema, en el otro no sale la ventanita, y la página lo dice y despliega la anterior.

Después, `python scripts/novedades.py` rehace `core/novedades/datos.cc` y `core/paginas/novedades_datos.ts` y avisa si falta un idioma.

**Hazlo antes de publicar**: `publicar.ps1` y `publicar.py` se paran si la versión no tiene novedades. Al terminar, guarda en git los tres archivos (llevan la fecha) y vuelve a construir la web.

## Cómo está hecho

| Qué | Dónde |
| --- | --- |
| Los textos | `core/novedades/novedades.json` |
| Qué versiones tocan y qué cabe en la ventanita | `core/novedades/versiones.{h,cc}` |
| La ventanita y cuándo sale | `core/novedades/ventana.{h,cc}`; la llama `BrowserView::AddedToWidget` |
| La página | `core/paginas/novedades.{html,css,ts}`, `core/novedades/novedades_ui.{h,cc}` |
| Abrirla | `core/novedades/abrir.{h,cc}` |
| En la web | `novedades()` en `web/construir.py` |

- La última versión enseñada queda en `rumba.novedades.vistas`, en cada perfil; no viaja con la sincronización. Quien viene de la 1914 o anterior no la tiene: se le enseña solo la más nueva. Si el perfil lo creó esta misma versión, nada.
- Una compilación de desarrollo (`160.0.8195.19`, sin revisión) cuenta como la versión más nueva de la lista. Para verla otra vez, cierra Rumba y pon en `rumba.novedades.vistas` una versión anterior.
- Pruebas: `rumba_novedades_unittests`.
