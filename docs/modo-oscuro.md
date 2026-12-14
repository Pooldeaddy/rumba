# Modo oscuro para webs

Rumba puede oscurecer las webs que no tienen modo oscuro propio, como el modo oscuro de Arc.

## Cómo se usa

- **Botón de la luna**, arriba del lateral junto a las extensiones: activa o quita el modo oscuro **para la web actual** (todo el sitio, por ejemplo todo es.wikipedia.org). Se aplica al momento, sin recargar.
- **Para todas las webs**: comando `IDC_RUMBA_MODO_OSCURO_TODAS` (irá en la barra de comandos). Después, la luna sirve para hacer excepciones.

Viene apagado de serie: las webs se ven como las hizo su autor.

## Cómo está hecho

Usa el oscurecimiento automático de Blink (`force_dark_mode_enabled`), el mismo de la opción experimental «Auto Dark Mode for Web Contents», pero decidido por sitio con el ajuste de contenido `AUTO_DARK_WEB_CONTENT`, que en Chromium solo existía en Android.

| Qué | Dónde |
| --- | --- |
| Ajuste por sitio disponible en escritorio, apagado de serie | `components/content_settings/core/browser/content_settings_registry.cc` (parche 0008) |
| Decidir el modo oscuro de cada pestaña | `chrome/browser/chrome_content_browser_client.cc`, `RumbaModoOscuroWeb` (parche 0008) |
| Comandos | `chrome/browser/ui/browser_commands.cc`, `RumbaAlternarModoOscuroWeb`, y `browser_actions.cc` (parche 0008) |
| Botón | `chrome/browser/ui/views/toolbar/toolbar_view.cc` e icono en `core/barra_lateral/iconos.cc` |

Las excepciones se ven y se borran en `chrome://settings/content/all`.
