# Web de Rumba

Página de presentación en `web/`: HTML y CSS estáticos, sin scripts, sin fuentes ni nada de terceros (no carga nada de fuera, así que no hace falta aviso de cookies).

| Archivo | Qué es |
| --- | --- |
| `web/index.html` | Español, la principal |
| `web/en/index.html` | Inglés |
| `web/estilos.css` | Estilos de las dos, con modo claro y oscuro según el sistema |
| `web/marca/` | Logos copiados de `core/marca/` |

- El botón **Descargar para Windows** va a `/descargar/windows`. Lo responde `servidor/actualizaciones/servidor.py` con una redirección al instalador de la última versión **estable** (`Rumba-<versión>-instalador.exe` en `/descargas/`, el que sube `publicar.ps1`). Así la web no cambia con cada versión.
- El navegador de la portada está dibujado con CSS (no hay capturas): no se queda viejo cuando cambia la interfaz.
- Los textos se revisan a mano en los dos idiomas: no hay sistema de traducciones.

## Publicarla

1. En el servidor, copia la carpeta: `scp -r web/* usuario@servidor:/srv/rumba/web/`.
2. En `/etc/caddy/Caddyfile` (copiado de `servidor/actualizaciones/Caddyfile`), cambia `WEB` por el dominio de la web y recarga Caddy: `systemctl reload caddy`.
3. Comprueba que `https://WEB/descargar/windows` descarga el instalador (hace falta una versión estable publicada).

Para verla en local: `python -m http.server 8770` dentro de `web/` y abrir `http://127.0.0.1:8770/` (el botón de descarga no va en local).

## Pendiente

- Capturas o un vídeo corto de Rumba de verdad, cuando la interfaz esté cerrada.
- La página de Mac cuando haya versión para Mac.
- Una página de ayuda (`rumba_web_ayuda` en `core/actualizador/actualizador.gni` apunta a ella).
