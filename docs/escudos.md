# Escudos

Rumba bloquea anuncios y rastreadores de terceros en todas las webs, sin extensiones.

## Cómo se usa

- Vienen **activados de serie** en todas las webs.
- **Botón del escudo**, arriba del lateral: quita los escudos en la web actual (por si algo no funciona) y la recarga. Otro clic los vuelve a poner.
- Las webs sin escudos se ven y se cambian en `chrome://settings/content/ads` («Anuncios»: Permitir).
- Cuando una web tenía algo bloqueado, la barra de direcciones lo indica con el icono de anuncios bloqueados de Chromium.

## Cómo está hecho

Usa el **filtro de subrecursos** de Chromium, el que Chrome usa para quitar anuncios abusivos. Lo hace el propio navegador: no gasta memoria de extensión ni procesos de más.

- **La lista es de Rumba**: dominios que solo sirven publicidad o rastreo (`core/escudos/escudos.cc`), con sus subdominios. Se bloquea lo que pidan las webs; las páginas que abres tú directamente no se filtran. Al arrancar se escribe en `Rumba Escudos/lista.dat`, dentro de la carpeta de usuario, y el filtro la indexa una vez por versión.
- **Sustituye al componente de Google**, que descargaba su lista de gstatic.com: una conexión menos.
- **Activo en todas las webs**: configuración `ALL_SITES` con prioridad 600. Tiene que ganar a la prueba de Chromium en modo «solo medir» en todas las webs (500), que si no deja el filtro sin bloquear nada. Las de suplantación (1000) y anuncios abusivos (800) siguen mandando cuando coinciden.

| Qué | Dónde |
| --- | --- |
| Lista y publicación | `core/escudos/escudos.cc` |
| Usarla en lugar del componente de Google | `chrome/browser/component_updater/registration.cc` y `BUILD.gn` (parche 0010) |
| Activar el filtro en todas las webs | `components/subresource_filter/core/browser/subresource_filter_features.cc` (parche 0010) |
| Botón y comando | `toolbar_view.cc`, `browser_commands.cc` (`RumbaAlternarEscudos`) y `browser_actions.cc` (parche 0008) |

## Pendiente

- Los mensajes de Chromium dicen «anuncios abusivos» (en la consola de la web y en el icono de la barra de direcciones). Cambiarlos por un texto de Rumba.

- Usar listas completas (EasyList y EasyPrivacy) convertidas al formato del filtro con `ruleset_converter`, incluidas en Rumba. Hace falta descargarlas una vez para convertirlas.
- Contador de lo bloqueado en el botón.
- Ocultar los huecos que dejan los anuncios (reglas de estilo).

Al cambiar la lista, sube `kVersionLista` para que se vuelva a indexar. Las reglas necesitan `anchor_right` explícito (`ANCHOR_TYPE_NONE`): si se queda sin especificar, el indexador las descarta todas sin avisar (se ve en `chrome://histograms/SubresourceFilter.IndexRuleset.NumUnsupportedRules`).

## Cómo probarlo

Abre `https://example.com`, y en la consola de DevTools carga un script de un dominio de la lista (por ejemplo `https://www.google-analytics.com/analytics.js`): la pestaña Red lo muestra bloqueado por `subresource-filter`. Con el escudo quitado, carga.
