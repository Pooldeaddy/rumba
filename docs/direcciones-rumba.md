# Direcciones rumba://

Las páginas internas se abren y se muestran como `rumba://`: `rumba://settings`, `rumba://history`, `rumba://downloads`, `rumba://extensions`, `rumba://flags`…

Por dentro siguen siendo las `chrome://` de Chromium, así que cualquier `chrome://` también funciona, y las extensiones y los ajustes que esperan `chrome://` no notan nada.

## Cómo funciona

1. Al abrir `rumba://algo` desde la barra de direcciones, la barra de comandos o un marcador, se cambia por `chrome://algo` antes de cargar.
2. Al terminar de cargar, la entrada del historial de la pestaña queda como la `chrome://` real.
3. La barra de direcciones muestra las `chrome://` como `rumba://`. Al editarla y pulsar Intro se vuelve al paso 1.

Una web no puede abrir `rumba://`, igual que no puede abrir `chrome://`.

| Qué | Dónde |
| --- | --- |
| `rumba://` → `chrome://` y entrada final con la `chrome://` real | `chrome/browser/chrome_content_browser_client.cc`, `HandleWebUI` y `HandleWebUIReverse` (parche 0008) |
| La barra de direcciones trata `rumba:` como dirección | `chrome/browser/autocomplete/chrome_autocomplete_scheme_classifier.cc` (parche 0015) |
| Mostrar `rumba://` | `components/omnibox/browser/location_bar_model_impl.cc`, `GetFormattedURL` (parche 0015) |

## Pendiente

- Que las sugerencias de páginas internas al escribir `rumba://` salgan como en `chrome://`.
- Los textos de Configuración que nombran `chrome://` (por ejemplo, `chrome://flags`).
