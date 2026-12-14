# Escudos

Rumba bloquea anuncios y rastreadores en todas las webs, sin extensiones, con EasyList y EasyPrivacy.

## Cómo se usa

- Vienen **activados de serie** en todas las webs.
- **Botón del escudo**, en la barra superior: quita los escudos en la web actual (por si algo no funciona) y la recarga. Otro clic los vuelve a poner. El escudo enseña cómo están en la web actual:
  - relleno y de color coral: activos;
  - en contorno y tachado: quitados en esta web;
  - solo en contorno: no actúan en esta página (páginas internas de Rumba, archivos locales…).
- Las webs sin escudos se ven y se cambian en `chrome://settings/content/ads` («Anuncios»: Permitir).
- Cuando una web tenía algo bloqueado, la barra de direcciones lo indica con el icono de anuncios bloqueados de Chromium.

## Cómo está hecho

Usa el **filtro de subrecursos** de Chromium, el que Chrome usa para quitar anuncios abusivos. Lo hace el propio navegador: no gasta memoria de extensión ni procesos de más.

- **Listas: EasyList + EasyPrivacy + la de Rumba**, unas 138 000 reglas de bloqueo de peticiones, incluidas en Rumba (`core/escudos/listas/`; origen y licencia en su `LEEME.md`). Se convierten al formato del filtro con `ruleset_converter` y se copian junto al ejecutable como `rumba_escudos.dat` (4 MB).
- **Al arrancar**, el filtro la indexa una vez por versión (la versión es una huella del archivo) y guarda el índice en el perfil (unos 8 MB). Las páginas que abres tú no se filtran; solo lo que piden.
- **Sin descargas al usar Rumba**: sustituye al componente de Google, que descargaba su lista de gstatic.com. Las listas se actualizan con cada versión de Rumba.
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
| Iconos del escudo | `core/barra_lateral/iconos.cc` |

## Actualizar las listas

```powershell
.\scripts\windows\compilar-chromium.ps1 -Objetivo components/subresource_filter/tools:ruleset_converter
.\core\herramientas\actualizar_escudos.ps1
.\scripts\windows\compilar-chromium.ps1
```

El segundo paso descarga unos 4 MB de easylist.to (con `-SinDescargar` usa las que ya hay). Salta unas 600 reglas que el filtro no admite, sobre todo `$document`, que bloquea páginas enteras.

Cosas que conviene saber:

- Solo van las reglas de peticiones. Las de estilo (ocultar los huecos de los anuncios) hacen fallar el indexador de Chromium 160, que todavía es experimental.
- Las reglas necesitan `anchor_right` explícito: si se queda sin especificar, el indexador las descarta todas sin avisar (se ve en `chrome://histograms/SubresourceFilter.IndexRuleset.NumUnsupportedRules`).
- Si cambias la lista corta de `escudos.cc`, sube `kVersionLista`.

## Pendiente

- Los mensajes de Chromium dicen «anuncios abusivos» (en la consola de la web y en el icono de la barra de direcciones). Cambiarlos por un texto de Rumba.
- Incluir `rumba_escudos.dat` en el instalador cuando lo haya.
- Ocultar los huecos que dejan los anuncios (reglas de estilo).
- Contador de lo bloqueado en el botón.

## Cómo probarlo

Abre `https://example.com` y, en la consola de DevTools, carga un script de un dominio de las listas (por ejemplo `https://www.google-analytics.com/analytics.js`): la pestaña Red lo muestra bloqueado por `subresource-filter`. Con el escudo quitado, carga. En una web real como elpais.com se ven bloqueadas las peticiones a Adobe, Google Ads o Demdex, y la web funciona.
