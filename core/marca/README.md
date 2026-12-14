# Marca de Rumba

| Archivo | Uso |
|---|---|
| `logo.svg` | Icono de la aplicación: la ola. De aquí salen todos los iconos (`core/herramientas/generar_iconos.py`) |
| `logo-mac.svg` | El mismo icono con la forma de macOS (ver abajo) |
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

Desde macOS 26 el sistema encaja los iconos en un cuadrado redondeado. En Mac la ola llena ese cuadrado en vez del círculo:

- `logo-mac.svg`: el icono hasta macOS 15, ya con la forma, el margen y la sombra de la rejilla de Apple (824 px de 1024). De aquí salen `app.icns` y `Assets.xcassets`.
- macOS 26: `generar_iconos.py` escribe `AppIcon.icon` (formato de Icon Composer) con el fondo coral y la ola violeta como capa; el sistema pone la forma, las luces y las variantes oscura y tintada.

El archivo que usa el `.app`, `Assets.car`, se compila en un Mac: ver [docs/compilar-chromium-mac.md](../../docs/compilar-chromium-mac.md).
