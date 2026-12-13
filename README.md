# Rumba

Navegador de escritorio para Windows y macOS que continúa el legado de Arc: barra lateral vertical, espacios, pestañas fijadas y barra de comandos. Privacidad por defecto, con bloqueador de anuncios y escudos integrados. Basado en Chromium.

## Estructura

| Carpeta | Contenido | ¿En git? |
|---|---|---|
| `core/` | Código propio de Rumba. Se enlaza dentro de Chromium como `src/rumba` | Sí |
| `parches/` | Cambios mínimos a archivos de Chromium, en orden | Sí |
| `CHROMIUM_VERSION` | Versión estable de Chromium sobre la que se construye Rumba | Sí |
| `scripts/windows/` | Configurar el equipo, descargar, aplicar parches y compilar | Sí |
| `docs/` | Guías | Sí |
| `diseno/` | Prototipo de interfaz | Sí |
| `chromium/` | Código de Chromium (se descarga) | No |
| `depot_tools/` | Herramientas de Google (se descargan) | No |

## Empezar en Windows

Guía completa: [docs/compilar-chromium-windows.md](docs/compilar-chromium-windows.md).

```powershell
.\scripts\windows\configurar-entorno.ps1    # una vez por equipo
.\scripts\windows\descargar-chromium.ps1    # descarga la versión de CHROMIUM_VERSION
.\scripts\windows\aplicar-parches.ps1       # enlaza core\ y aplica parches\
.\scripts\windows\compilar-chromium.ps1     # compila
```
