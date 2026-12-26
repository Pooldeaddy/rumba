# Marca de Rumba

| Archivo | Uso |
|---|---|
| `logo.svg` | Icono de la aplicación: la ola. De aquí salen todos los iconos (`core/herramientas/generar_iconos.py`) |
| `documento.svg`, `documento-pdf.svg` | Los archivos `.html` y `.pdf` en Windows: el Explorador y «Aplicaciones predeterminadas». Para rehacer solo estos: `python core/herramientas/generar_iconos.py . --documentos` |
| `logo-mac.svg`, `logo-mac-oscuro.svg`, `logo-mac-original.svg` | Los tres iconos de Mac (ver abajo) |
| `logo-r.svg` | Marca secundaria, la ola con la «r»: web, redes, materiales |
| `nombre-oscuro.svg`, `nombre-blanco.svg` | El nombre solo, para fondos claros y oscuros |
| `logotipo-oscuro.svg`, `logotipo-blanco.svg` | Icono y nombre en horizontal |

## Colores

| Nombre | Hex | Uso |
|---|---|---|
| Coral | `#FF6B57` | Mitad superior de la ola, color principal |
| Violeta | `#6E56F7` | Mitad inferior de la ola |
| Tinta | `#1E1B24` | Nombre sobre fondo claro |
| Blanco | `#FFFFFF` | Nombre y «r» sobre color o fondo oscuro |

## Nombre

Siempre en minúsculas, dibujado con un trazo monolínea de grosor constante, terminaciones redondas y curvas geométricas: el mismo trazo de la «r» del icono. No es una fuente instalada; las letras están dibujadas a mano en SVG.

## macOS

Desde macOS 26 el sistema encaja los iconos en un cuadrado redondeado. En Mac la esfera va centrada en ese cuadrado, blanco o gris oscuro, y ocupa el 80 % (660 de 824 px): los mismos márgenes que la brújula de Safari, medidos el 2026-12-26. El original, con la ola llenando el cuadrado, se puede elegir en Configuración → Aspecto (`core/icono_mac/`, que dibuja los tres con las mismas medidas que los SVG):

- `logo-mac.svg`: el icono hasta macOS 15, ya con la forma, el margen y la sombra de la rejilla de Apple (824 px de 1024). De aquí salen `app.icns` y `Assets.xcassets`.
- macOS 26: `generar_iconos.py` escribe `AppIcon.icon` (formato de Icon Composer) con el fondo blanco, el oscuro para el sistema en oscuro y la esfera como capa; el sistema pone la forma, las luces y la variante tintada.

Para rehacer solo estos: `python core/herramientas/generar_iconos.py . --mac`.

El archivo que usa el `.app`, `Assets.car`, se compila en un Mac: ver [docs/compilar-chromium-mac.md](../../docs/compilar-chromium-mac.md).

## Dentro de la interfaz

Además del icono de la aplicación, `generar_iconos.py` cambia por la ola los logos de Chromium que se ven dentro del navegador:

- el icono de la pestaña nueva (`favicon_ntp.png`);
- el de los perfiles, la elección de buscador y el primer arranque (`product_logo.svg`, su versión animada y la ilustración), el de `rumba://version` y la ventana de pagos (con el nombre), el de la caja de búsqueda de las páginas y el de la bandeja del sistema. Para rehacer solo estos: `python core/herramientas/generar_iconos.py . --paginas`. El de la Chrome Web Store se deja: identifica a la tienda;
- los iconos vectoriales del producto (`.icon`): el de la barra de direcciones en las páginas internas, los menús y los diálogos. En un color, la parte de arriba va al 50 %;
- `chrome_logo_dark.svg` de las páginas internas.

Los SVG de la vista previa de Personalizar y los iconos `chrome-product` de las páginas internas (Configuración y demás) van en el parche 0014.

En los textos, `core/herramientas/marca.py` cambia «Chromium» y también «Chrome» cuando es el nombre del navegador («IA en Chrome» → «IA en Rumba»). Respeta los nombres que no son el navegador: Chrome Web Store, Google Chrome, Chrome Enterprise, ChromeOS, las aplicaciones de Chrome y las direcciones `chrome://`.
