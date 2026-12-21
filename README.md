# Rumba

Navegador de escritorio para Windows y macOS que continúa el legado de Arc: barra lateral vertical, espacios (con sesión propia si se quiere), carpetas, pestañas que se archivan solas, notas, barra de comandos y un asistente que usa el servicio de IA que elijas. Privacidad por defecto, con bloqueador de anuncios y escudos integrados. Basado en Chromium.

## Estructura

| Carpeta | Contenido | ¿En git? |
|---|---|---|
| `core/` | Código propio de Rumba. Se copia dentro de Chromium como `src/rumba` | Sí |
| `parches/` | Cambios mínimos a archivos de Chromium, en orden | Sí |
| `CHROMIUM_VERSION` | Versión estable de Chromium sobre la que se construye Rumba | Sí |
| `scripts/windows/` | Configurar el equipo, descargar, aplicar parches, compilar y crear el instalador | Sí |
| `scripts/mac/` | Lo mismo para Mac, más el icono y el `.dmg` | Sí |
| `scripts/desarrollo/` | Compilar para probar y exportar los parches | Sí |
| `docs/` | Guías | Sí |
| `diseno/` | Prototipo de interfaz | Sí |
| `servidor/` | Servidor de actualizaciones y de listas de los escudos (Python), y su configuración de Caddy | Sí |
| `publicaciones/` | Registro de versiones publicadas (`publicaciones.json`); los paquetes y las listas se generan aquí y no se versionan | Sí |
| `web/` | Web de presentación (estática) | Sí |
| `claves/` | Claves privadas de firma de las actualizaciones | **No, nunca** |
| `chromium/` | Código de Chromium (se descarga) | No |
| `depot_tools/` | Herramientas de Google (se descargan) | No |

## Empezar en Windows

Guía completa: [docs/compilar-chromium-windows.md](docs/compilar-chromium-windows.md).

```powershell
.\scripts\windows\configurar-entorno.ps1    # una vez por equipo
.\scripts\windows\descargar-chromium.ps1    # descarga la versión de CHROMIUM_VERSION
.\scripts\windows\aplicar-parches.ps1       # copia core\ y aplica parches\
.\scripts\windows\compilar-chromium.ps1     # compila
```

Instalador (`out\Release\mini_installer.exe`): [docs/instalador-windows.md](docs/instalador-windows.md).

```powershell
.\scripts\windows\compilar-chromium.ps1 -Distribucion
```

## Empezar en Mac

Guía completa: [docs/compilar-chromium-mac.md](docs/compilar-chromium-mac.md).

```bash
scripts/mac/configurar-entorno.sh              # una vez por equipo (Xcode instalado antes)
scripts/mac/descargar-chromium.sh
scripts/mac/aplicar-parches.sh
scripts/mac/compilar-chromium.sh               # desarrollo; --distribucion para publicar
scripts/mac/empaquetar.sh                      # crea el .dmg
```
