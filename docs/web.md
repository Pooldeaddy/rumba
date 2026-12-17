# Web de Rumba

Web de presentación y descarga en **rumbabrowser.com**: HTML y CSS estáticos, sin scripts, sin cookies, sin fuentes ni nada de terceros (no carga nada de fuera, así que no hace falta aviso de cookies).

En cinco idiomas: español, inglés, portugués, francés y alemán. Cada idioma tiene su dirección (`/es/`, `/en/`, `/pt/`, `/fr/`, `/de/`). La portada (`/`) lleva a cada visitante al suyo según el idioma de su navegador (lo hace Caddy, con la cabecera `Accept-Language`); lo que no se reconoce va al español. Arriba a la derecha hay un selector para cambiar de idioma.

| Archivo | Qué es |
| --- | --- |
| `web/fuente/plantilla.html` | La página, con marcas `{{clave}}` donde va cada texto |
| `web/fuente/textos.py` | Los textos de cada idioma, con las mismas claves |
| `web/estilos.css` | Estilos, con modo claro y oscuro según el sistema |
| `web/marca/` | Logos copiados de `core/marca/` |
| `web/construir.py` | Junta todo en `web/publicar/` (no va a git) |

Para cambiar un texto: edítalo en `textos.py` **en los cinco idiomas** y ejecuta `python web/construir.py`. Si falta o sobra alguna clave en un idioma, avisa y no construye.

- El botón **Descargar para Windows** va a `/descargar/windows`. Lo responde `servidor/actualizaciones/servidor.py` con una redirección al instalador de la última versión **estable**. Así la web no cambia con cada versión.
- El navegador de la portada y los dispositivos de la sincronización están dibujados con CSS (no hay capturas): no se quedan viejos cuando cambia la interfaz.
- La sincronización sale como «Muy pronto» hasta que esté hecha.

## Dominios

| Dominio | Qué sirve |
| --- | --- |
| `rumbabrowser.com` | La web y `/descargar/` |
| `www.rumbabrowser.com` | Redirige a `rumbabrowser.com` |
| `actualizaciones.rumbabrowser.com` | Actualizaciones, `/descargas/` y `/listas/` (`core/actualizador/actualizador.gni`) |
| `sincro.rumbabrowser.com` | El relevo de la sincronización (`docs/sincronizacion.md`) |

En el proveedor del dominio, los cuatro nombres tienen que apuntar (registros A y AAAA) a la IP del VPS. Caddy pide los certificados HTTPS solo.

## Publicarla

1. `python web/construir.py`
2. Copia el resultado al servidor: `scp -r web/publicar/* usuario@servidor:/srv/rumba/web/`.
3. Copia `servidor/actualizaciones/Caddyfile` a `/etc/caddy/Caddyfile` y recarga Caddy: `systemctl reload caddy`.
4. Comprueba que `https://rumbabrowser.com/` te lleva a tu idioma y que `https://rumbabrowser.com/descargar/windows` descarga el instalador (hace falta una versión estable publicada).

Para verla en local: `python -m http.server 8770` dentro de `web/publicar/` y abrir `http://127.0.0.1:8770/es/` (en local no hay redirección por idioma ni descarga).

## Pendiente

- Capturas o un vídeo corto de Rumba de verdad, cuando la interfaz esté cerrada.
- La página de Mac cuando haya versión para Mac.
- La página de ayuda (`/ayuda`, la enlaza el instalador: `rumba_web_ayuda` en `core/actualizador/actualizador.gni`).
- Abrir la descarga al público cuando estén la licencia de AAC y la firma de código.
