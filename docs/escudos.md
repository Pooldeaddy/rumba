# Escudos

Rumba bloquea anuncios y rastreadores en todas las webs, sin extensiones, con EasyList y EasyPrivacy.

## Cómo se usa

- Vienen **activados de serie** en todas las webs.
- **Botón del escudo**, en la barra superior: quita los escudos en la web actual (por si algo no funciona) y la recarga. Otro clic los vuelve a poner. El escudo enseña cómo están en la web actual:
  - relleno y de color coral: activos;
  - en contorno y tachado: quitados en esta web;
  - solo en contorno: no actúan en esta página (páginas internas de Rumba, archivos locales…).
- **Contador**: con los escudos activos, el escudo lleva abajo a la derecha cuántas peticiones y marcos ha bloqueado en la página que se ve (hasta «99+»). El número exacto sale al pasar el ratón. Vuelve a cero al cambiar de página. Si el botón no cabe y va al panel de «»», el contador no se ve.
- **Huecos**: lo que deja un anuncio bloqueado (el recuadro vacío) se oculta con las reglas de ocultar elementos de EasyList. Con los escudos quitados en una web, tampoco se ocultan.
- **Clic derecho en el escudo**: dice cómo está la web actual y permite quitar los escudos en ella, quitarlos solo hasta cerrar Rumba, volver a ponerlos o abrir la lista de «Webs sin escudos».
- **Excepciones**: la lista «Webs sin escudos» está en Configuración → Privacidad y seguridad → Escudos (`rumba://settings/content/ads`), en el clic derecho del escudo y en Ctrl+T → «Webs sin escudos». Ahí se añaden, cambian y borran webs a mano. Una excepción vale para la web y sus subdominios.
- Los textos hablan de los escudos de Rumba, en español e inglés (los demás idiomas, en inglés de momento).
- Cuando una web tenía algo bloqueado, la barra de direcciones lo indica con el icono de anuncios bloqueados; su aviso permite quitar los escudos en esa web.
- **Webs peligrosas**: antes de abrir una web que aparece en una lista pública de estafa o suplantación (*phishing*), Rumba enseña un aviso con «Volver a un sitio seguro» y «Entrar de todos modos». Si se entra, esa web (y sus subdominios) ya no avisa hasta cerrar Rumba. No usa la Navegación segura de Google: no se manda nada a nadie, la lista va con Rumba. Esto funciona aunque se quiten los escudos en la web.

- **Avisos de cookies**: Rumba pulsa por ti «Rechazar», «Solo las necesarias» o «Continuar sin aceptar». Nunca pulsa «Aceptar». Se apaga en Biblioteca → Ajustes → Escudos. Con los escudos quitados en una web, tampoco lo hace en ella.
- **Estadísticas**: Biblioteca → Ajustes → Escudos enseña lo bloqueado, los avisos de cookies rechazados y las webs peligrosas paradas en los últimos 7 días (con una barra por día) y el total de 30 días. Solo se guarda un número por día y tipo, en el perfil: ni webs ni direcciones. En incógnito no se cuenta nada.

## Cómo está hecho

Usa el **filtro de subrecursos** de Chromium, el que Chrome usa para quitar anuncios abusivos. Lo hace el propio navegador: no gasta memoria de extensión ni procesos de más.

- **Listas: EasyList + EasyPrivacy + la de Rumba**, unas 138 000 reglas de bloqueo de peticiones, incluidas en Rumba (`core/escudos/listas/`; origen y licencia en su `LEEME.md`). Se convierten al formato del filtro con `ruleset_converter` y se copian junto al ejecutable como `rumba_escudos.dat` (4 MB).
- **La primera web espera a la lista** (`EsperarEscudos` en `core/escudos/escudos.cc`), sobre todo la primera vez, que hay que indexarla; como mucho 10 segundos. Para eso la lista se prepara sin esperar a que acabe el arranque (`ruleset_service.cc`) y Chromium no reserva una lista vacía antes de tiempo (`content_subresource_filter_throttle_manager.cc`). Antes, esa primera web se quedaba sin filtrar hasta recargarla.
- **Al arrancar**, el filtro la indexa una vez por versión (la versión es una huella del archivo) y guarda el índice en el perfil (unos 8 MB). Las páginas que abres tú no se filtran; solo lo que piden.
- **Sin Google**: sustituye al componente de Google, que descargaba su lista de gstatic.com. Las listas vienen con cada versión de Rumba y, entre versiones, se bajan del servidor de Rumba (ver «Listas al día»).
- **Respaldo**: si falta `rumba_escudos.dat`, se usa la lista corta de `core/escudos/escudos.cc` (la misma que `listas/rumba.txt`).
- **Activo en todas las webs**: configuración `ALL_SITES` con prioridad 600. Tiene que ganar a la prueba de Chromium en modo «solo medir» en todas las webs (500), que si no deja el filtro sin bloquear nada. Las de suplantación (1000) y anuncios abusivos (800) siguen mandando cuando coinciden.

| Qué | Dónde |
| --- | --- |
| Listas y su conversión | `core/escudos/listas/` y `core/herramientas/actualizar_escudos.ps1` |
| Copiar la lista junto al ejecutable | `core/escudos/BUILD.gn` y `data_deps` en `chrome/browser/component_updater/BUILD.gn` (parche 0010) |
| Cargarla y publicarla | `core/escudos/escudos.cc` |
| Usarla en lugar del componente de Google | `chrome/browser/component_updater/registration.cc` (parche 0010) |
| Activar el filtro en todas las webs | `components/subresource_filter/core/browser/subresource_filter_features.cc` (parche 0010) |
| Botón y comando | `toolbar_view.cc` (`BotonEscudos`), `browser_commands.cc` (`RumbaAlternarEscudos`) y `browser_actions.cc` (parche 0008) |
| Excepciones: quitar, poner, hasta cerrar Rumba | `core/escudos/excepciones.cc`; menú del botón en `toolbar_view.cc` (`MenuEscudos`) |
| Iconos del escudo | `core/barra_lateral/iconos.cc` |
| Ocultar los huecos y contar lo bloqueado, en cada pestaña | `core/escudos/cosmetico.cc`, enganchado en `chrome/browser/ui/tabs/tab_features.cc` (parche 0018) |
| Reglas de ocultar, sacadas de EasyList | `core/herramientas/cosmetico.py` → `core/escudos/listas/cosmetico.json`, que va junto al ejecutable como `rumba_cosmetico.json` |
| Avisar de cada bloqueo (no solo del primero) | `components/subresource_filter/content/` (parche 0018) |
| Webs peligrosas: la lista y el aviso | `core/escudos/peligrosas.cc`, enganchado en `ChromeContentBrowserClient::CreateThrottlesForNavigation` (parche 0008); lista en `listas/peligrosas.txt`, junto al ejecutable como `rumba_peligrosas.txt` |
| Textos de los escudos en ajustes y avisos | `ESCUDOS` en `core/herramientas/marca.py`; mensajes de la consola en `subresource_filter_constants.h` y sin «Más información» de Google en `content_setting_bubble_model.cc` (parche 0018) |
| Listas al día por la red | `core/escudos/actualizar_listas.cc` (lo arranca `PublicarListaEscudos`); en el servidor, `scripts/windows/publicar-listas.ps1` y `/listas/` en el `Caddyfile` |
| Meter las listas en el instalador | `chrome/installer/mini_installer/` (parche 0012) |

### Avisos de cookies

`core/escudos/cookies.cc`, llamado desde `cosmetico.cc` al terminar cada navegación, en todos los marcos (muchos avisos van en un marco propio). Mete un script en un mundo aislado, que la web no ve:

1. Busca los botones de rechazar de los gestores más usados (OneTrust, Didomi, Cookiebot, Usercentrics, CookieYes, Complianz, iubenda, TrustArc, Sourcepoint, Google Funding Choices, Osano, consentmanager…), también dentro de sombras abiertas.
2. Si no hay ninguno, busca un botón o enlace cuyo texto entero sea de rechazar («Rechazar todo», «Solo las necesarias», «Reject all», «Tout refuser», «Alle ablehnen»… en 10 idiomas) y que esté dentro de un aviso: un antepasado cercano se llama como uno (`cookie`, `consent`, `cmp`…) o es fijo y habla de cookies.
3. Lo pulsa una vez y para. Mira la página cuando cambia, como mucho cada 400 ms, durante 20 s.

A los 21 s pregunta si pulsó, para las estadísticas. Preferencia: `rumba.escudos.rechazar_cookies` (encendida de serie).

Probado el 2026-12-20: Stack Overflow (OneTrust), La Vanguardia (Didomi) y cookiebot.com quedan con solo las cookies necesarias. No puede con los avisos que solo dejan «Aceptar» o pagar (Xataka) ni con los que piden entrar en «Gestionar» para rechazar (The Guardian): ahí el aviso se queda.

### Estadísticas

`core/escudos/estadisticas.cc`: preferencia `rumba.escudos.estadisticas`, un diccionario `{"AAAA-MM-DD": [bloqueos, cookies, peligrosas]}` con los últimos 60 días. Suman `cosmetico.cc` (cada bloqueo), `cookies.cc` y `peligrosas.cc` (cada aviso de web peligrosa). La página está en `core/paginas/biblioteca.*` (`ObtenerEscudos` en `biblioteca.mojom`).

### Ocultar los huecos

Al terminar cada navegación, la pestaña mete en la página una hoja de estilo con `display: none !important` para los selectores de esa web y los genéricos (`document.adoptedStyleSheets`, en un mundo aislado: la web no la ve ni la puede quitar). Se usan:

- las reglas por dominio (`ejemplo.com##.anuncio`), con sus excepciones (`#@#`);
- las genéricas (`##.anuncio`) que son solo una clase o un id: unas 13 000. Las complejas se saltan para no ralentizar las páginas;
- `$generichide` y `$elemhide` de las listas, que quitan las genéricas o todo en una web.

No se usan las reglas extendidas (`#?#`, `#$#`, `#%#`, scriptlets).

### Webs peligrosas

`peligrosas.cc` añade a cada navegación del marco principal un *throttle* que mira el dominio (y sus dominios padre) en la lista, antes de pedir nada a la red. Si está, corta la navegación con una página de aviso propia (`ERR_BLOCKED_BY_CLIENT` con su HTML). El enlace «Entrar de todos modos» es la misma dirección con una marca `#rumba-continuar-…` que cambia en cada sesión, para que una web no pueda saltarse el aviso enlazando a sí misma.

La lista se carga del disco en segundo plano en la primera navegación; si una navegación llega antes, espera a que esté. Ocupa poco: los dominios van en una sola cadena ordenada y se buscan por bisección.

La lista la hace `core/herramientas/peligrosas.py`, que deja fuera sufijos públicos (`vercel.app`), webs muy visitadas y, de Phishing.Database, las webs buenas que alguien pirateó. Son unos 270 000 dominios (7,6 MB). De dónde salen los datos y qué cubren: `core/escudos/listas/LEEME.md`.

Para probarlo: `http://peligrosa.rumba.invalid/` (dominio de prueba que va en la lista).

### Listas al día

Las listas van con Rumba, pero las de webs peligrosas cambian cada día. A los 2 minutos de arrancar y luego cada 6 horas, Rumba pide `<servidor>/listas/indice.json` (el mismo servidor de las actualizaciones, `rumba_servidor_actualizaciones`). Es una petición GET sin cookies ni identificadores. El índice dice la huella SHA-256 de cada lista:

```json
{"formato": "rumba-listas", "version": "202612142300",
 "archivos": {"rumba_peligrosas.txt": {"sha256": "…", "tamano": 123}, …}}
```

Rumba baja solo las que no coinciden con las que usa, comprueba la huella y las deja en `<perfil>/Rumba Escudos/descargadas/`. Se usan al momento, sin reiniciar: el filtro vuelve a indexar, y las reglas de ocultar y la lista de webs peligrosas se releen (si la nueva no se puede leer, sigue la anterior). Solo se aceptan los tres nombres conocidos, de 64 MB como mucho.

Las descargadas valen solo para la versión de Rumba que las bajó (`version.txt`). Al actualizar Rumba se borran y se usan las que trae la versión nueva hasta la siguiente comprobación.

En el servidor, `publicar-listas.ps1 -Servidor usuario@servidor` rehace las listas y las sube; conviene hacerlo a diario. Con el servidor de prueba (`*.invalid`) no se pide nada. Para probar con uno local: `--rumba-servidor-listas=http://127.0.0.1:8766`.

### El contador

Chromium solo avisa al navegador del primer bloqueo de cada página (para su icono). El parche 0018 añade `DidDisallowSubresources` al canal del filtro: la página cuenta cada petición bloqueada y la manda agrupada cada 250 ms; los marcos bloqueados se cuentan en el navegador. `cosmetico.cc` suma por pestaña, solo para la página que se ve. Con `--enable-logging --v=1` cada suma sale en `chrome_debug.log` («Escudos: N bloqueos en …»).

## Actualizar las listas

```powershell
.\scripts\windows\compilar-chromium.ps1 -Objetivo components/subresource_filter/tools:ruleset_converter
.\core\herramientas\actualizar_escudos.ps1
.\scripts\windows\compilar-chromium.ps1
```

El segundo paso descarga unos 4 MB de easylist.to (con `-SinDescargar` usa las que ya hay). Salta unas 600 reglas que el filtro no admite, sobre todo `$document`, que bloquea páginas enteras.

Cosas que conviene saber:

- Al filtro solo van las reglas de peticiones. Las de estilo hacen fallar su indexador (experimental en Chromium 160), por eso van aparte, en `cosmetico.json`.
- Las reglas necesitan `anchor_right` explícito: si se queda sin especificar, el indexador las descarta todas sin avisar (se ve en `chrome://histograms/SubresourceFilter.IndexRuleset.NumUnsupportedRules`).
- Si cambias la lista corta de `escudos.cc`, sube `kVersionLista`.

## Pendiente

- **Ampliar la lista de webs peligrosas**: desde el 16 de diciembre de 2026 son CERT Polska y una parte de Phishing.Database, que se pueden repartir con Rumba. Falta una de webs de malware. Detalles en `listas/LEEME.md`.
- Programar `publicar-listas.ps1` a diario cuando el servidor esté en marcha.
- Traducir los textos de los escudos a más idiomas.

## Cómo probarlo

Abre `https://example.com` y, en la consola de DevTools, carga un script de un dominio de las listas (por ejemplo `https://www.google-analytics.com/analytics.js`): la pestaña Red lo muestra bloqueado por `subresource-filter`. Con el escudo quitado, carga. En una web real como elpais.com se ven bloqueadas las peticiones a Adobe, Google Ads o Demdex, y la web funciona.
