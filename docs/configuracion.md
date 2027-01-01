# Configuración

Las páginas de Configuración (`rumba://settings`) y la de Extensiones (`rumba://extensions`) tienen un diseño propio. Debajo siguen siendo las de Chromium: los ajustes, las direcciones y las subpáginas son los mismos. La maqueta aprobada está en `maquetas/configuracion.html`.

## Cómo es

- **Una barra arriba**, en vez del menú de la izquierda: Inicio, Aspecto, Privacidad, Tus datos, Navegación, Búsqueda, Sistema y Extensiones, con el buscador a la derecha. Se queda a la vista al bajar.
- **Sin tarjetas ni rayas**: el nombre de cada bloque a la izquierda y sus ajustes a la derecha. En ventanas estrechas, en una columna.
- **Los colores de la paleta** elegida en Aspecto, en claro y en oscuro. Si se cambia, estas páginas cambian al momento.

| Apartado | Qué junta de Chromium |
| --- | --- |
| Inicio | Nuevo: la paleta con una ventana de muestra, cómo está Rumba (contraseñas filtradas, predeterminado, escudos y lo que han parado en siete días, sincronización, versión) y cuatro interruptores rápidos |
| Aspecto | Apariencia y Accesibilidad, con una **ventana de muestra** que cambia a la vez que los ajustes |
| Privacidad | Escudos, cookies, seguridad, los seis permisos más usados y borrar datos |
| Tus datos | Perfil, sincronización propia, importar, contraseñas y autocompletar |
| Navegación | Al abrir, predeterminado, descargas y rendimiento |
| Búsqueda | Buscador e idiomas |
| Sistema | Versión y actualizaciones, sistema y restablecer |

La ventana de invitado no tiene Inicio.

**El buscador** mira en todos los apartados y enseña solo los bloques con resultados. Chromium escondía páginas enteras; aquí también los bloques sueltos (`rumba/buscar.ts`).

## Dónde está

En `chrome/browser/resources/settings/`, salvo que se diga otra cosa:

| Qué | Dónde |
| --- | --- |
| La barra y los iconos de trazo | `ui/webui/resources/cr_elements/rumba_barra/`, que comparten Configuración y Extensiones |
| Qué secciones lleva cada apartado | `rumba/grupos.ts` |
| Portada, ventana de muestra, paletas y opciones con dibujo | `rumba/rumba_{portada,muestra,paletas,opciones}.*` |
| Colores (`--rumba-*`) y controles comunes | `ui/webui/resources/cr_elements/cr_shared_vars.css` y el `.css` de cada control, al final |
| Medidas de estas páginas | `settings_vars.css`; en Extensiones, `shared_vars.css` |
| Bloques y subpáginas | `settings_page/settings_{section,subpage}.*` |
| La paleta para las páginas | `PaletaCss` en `core/aspecto/aspecto.cc`, que `theme_source.cc` añade a `chrome://theme/colors.css` |
| Lo que cuenta la portada | `core/ajustes/estado.{h,cc}` (mensaje `rumbaEstado`) |
| Textos | `core/aspecto/textos.cc`. Los de `rumbaDesc-<elemento>` son la línea que va debajo del nombre de un bloque de Chromium |

## Para tener en cuenta

- Varias secciones de Chromium se ven a la vez. `settings_main.ts` las enciende juntas y pide a las que tienen subpáginas que enseñen la suya de entrada (`alInicio_`).
- Las variables `--rumba-*` cambian los controles en **todas** las páginas internas: Historial, Descargas, Contraseñas… salen también con la paleta.
- Se han quitado las promociones de Google (monedero, cuenta), el anuncio de la guía de privacidad y el «color de tema» del perfil, que aquí no hacía nada.
- **Con otro gestor de contraseñas**: al apagar «Preguntar si quiero guardar contraseñas» (o si lo apaga la extensión de tu gestor), Rumba no enseña nada al entrar en una cuenta: ni las contraseñas guardadas (`ChromePasswordManagerClient::IsFillingEnabled()`), ni los correos y usuarios escritos otras veces (`autocomplete_suggestion_generator.cc`). Lo guardado no se borra: vuelve al encenderlo. En las demás casillas las sugerencias siguen; se quitan en «Direcciones».
- Con alto contraste no se aplica nada de esto: manda el sistema.
- Al actualizar Chromium, si aparece una sección nueva hay que ponerla en `grupos.ts`; si no, solo se llega a ella con el buscador o con su dirección.
