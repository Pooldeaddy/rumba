# Web de Rumba

Web de presentación y descarga en **rumbabrowser.com**: HTML y CSS estáticos, sin scripts, sin cookies, sin fuentes ni nada de terceros (no carga nada de fuera, así que no hace falta aviso de cookies).

En cinco idiomas: español, inglés, portugués, francés y alemán. Cada idioma tiene su dirección (`/es/`, `/en/`, `/pt/`, `/fr/`, `/de/`). La portada (`/`) lleva a cada visitante al suyo según el idioma de su navegador (lo hace `web/.htaccess`, con la cabecera `Accept-Language`); lo que no se reconoce va al español. Arriba a la derecha hay un selector para cambiar de idioma.

| Archivo | Qué es |
| --- | --- |
| `web/fuente/plantilla.html` | La página, con marcas `{{clave}}` donde va cada texto |
| `web/fuente/textos.py` | Los textos de cada idioma, con las mismas claves |
| `core/novedades/novedades.json` | Los textos de `/<idioma>/novedades/`, los mismos que enseña Rumba al actualizarse ([novedades.md](novedades.md)) |
| `web/estilos.css` | Estilos, con modo claro y oscuro según el sistema |
| `web/marca/` | Logos copiados de `core/marca/` |
| `web/.htaccess` | El salto de la portada a cada idioma |
| `web/construir.py` | Junta todo en `web/publicar/` (no va a git) |
| `web/publicar.sh` | Construye y deja el resultado en la rama `web-publicada`, la que despliega Plesk |

Para cambiar un texto: edítalo en `textos.py` **en los cinco idiomas** y ejecuta `python web/construir.py`. Si falta o sobra alguna clave en un idioma, avisa y no construye.

La página de novedades sale de la misma plantilla: misma cabecera y mismo pie, con la lista de versiones publicadas en medio. **Al publicar una versión**, construye y sube la web para que aparezca.

- Los botones de descarga de arriba bajan a la sección **Descarga**, para que se lea el aviso de versión de prueba. Los dos de esa sección, Windows y Mac, van a `https://actualizaciones.rumbabrowser.com/descargar/windows` y `/descargar/mac` (`DESCARGA` y `DESCARGA_MAC` en `construir.py`), que lleva al instalador de la última versión **Estable** publicada ([actualizaciones.md](actualizaciones.md)). Mientras no haya ninguna Estable de Windows, da 404.
- **Cuando se haya visto actualizarse una Rumba instalada**: quita de `descarga_aviso` que no se actualiza sola y vuelve a decir en `nota` y `f12_p` que se actualiza sola. **Cuando esté firmada**, quita el resto del aviso.
- El navegador de la portada y los dispositivos de la sincronización están dibujados con CSS (no hay capturas): no se quedan viejos cuando cambia la interfaz.
- **Funciones**: la rejilla de arriba lleva lo principal, y «Y para el día a día» las funciones pequeñas en cuatro grupos (`g1_` a `g4_`: `g1_1b` es el nombre y `g1_1s` la frase). Al terminar una función que se note, añádela aquí. Solo va lo que ya funciona en Windows, y se dice lo que necesita (las de `g4_` piden una IA en el equipo).
- La sincronización ya está hecha en el navegador, pero sale como «Muy pronto» hasta que el relevo funcione en el VPS. Entonces, cambia `sync_etiqueta` en los cinco idiomas. No se menciona el QR porque Rumba no puede leerlo en Windows.
- Rumba no tiene sus textos propios en alemán: la web en alemán lo dice en `descarga_intro`.

## Dominios

| Dominio | Qué sirve |
| --- | --- |
| `rumbabrowser.com` | La web y `/descargar/` |
| `www.rumbabrowser.com` | Redirige a `rumbabrowser.com` |
| `actualizaciones.rumbabrowser.com` | Actualizaciones, `/descargas/` y `/listas/` (`core/actualizador/actualizador.gni`) |
| `sincro.rumbabrowser.com` | El relevo de la sincronización (`docs/sincronizacion.md`) |

En el proveedor del dominio, los nombres tienen que apuntar (registros A y, si el servidor tiene IPv6, AAAA) a la IP del servidor.

Los bloques de la web en `servidor/actualizaciones/Caddyfile` son para un servidor sin Plesk. En uno con Plesk, los puertos 80 y 443 ya están ocupados: Caddy no cabe. El relevo ya va detrás de su nginx (`docs/sincronizacion.md`); las actualizaciones, igual (`docs/actualizaciones.md`).

## Publicarla

La web se despliega en Plesk con su extensión de Git, desde la rama **`web-publicada`** de GitHub. Esa rama solo lleva la web ya construida; no se edita a mano ni se une con `main`.

Cada vez que cambie la web:

1. `bash web/publicar.sh --subir`: construye, guarda en `web-publicada` y sube la rama. Sin `--subir` no sube nada.
2. Plesk la despliega solo si tiene puesto el webhook; si no, en Plesk → Git → «Extraer actualizaciones» y «Desplegar».

La primera vez, en Plesk:

1. Dominio `rumbabrowser.com` → **Git** → repositorio remoto `https://github.com/Pooldeaddy/rumba.git` (es público, no pide clave).
2. Rama `web-publicada`, despliegue automático, y como ruta la raíz del sitio (`/httpdocs`), que tiene que estar vacía: hay que quitar la página de ejemplo de Plesk.
3. Certificado con Let's Encrypt, incluido `www`, y redirección de HTTP a HTTPS. En «Configuración de hosting», dominio preferido sin `www`.
4. Opcional: copia la URL del webhook de Plesk en GitHub → Settings → Webhooks (contenido `application/json`, solo «push»).
5. Comprueba que `https://rumbabrowser.com/` te lleva a tu idioma.

El `.htaccess` lo lee Apache. Si el dominio va solo con nginx (modo proxy apagado), la portada lleva siempre a `/es/` por `index.html`.

Para verla en local: `python -m http.server 8770` dentro de `web/publicar/` (o la configuración `web` de `.claude/launch.json`) y abrir `http://127.0.0.1:8770/es/` (en local no hay redirección por idioma ni descarga).

## Seguridad

Revisado el 25 de diciembre de 2026. La web no tiene scripts, formularios, cookies ni nada de terceros: hay muy poco que atacar.

- **Bien**: solo TLS 1.2 y 1.3, HTTP pasa a HTTPS, no se listan carpetas y `.git` y `.htaccess` no se pueden leer.
- **Faltaban las cabeceras**: nginx sirve las páginas sin pasar por Apache, así que el `.htaccess` solo actúa en la portada. Lo que se puede va ahora dentro de cada página (`Content-Security-Policy` y `referrer`, en `plantilla.html` y `construir.py`). Por eso no valen los `style="…"` en la plantilla: los colores van en `estilos.css`.
- **En Plesk**, dominio `rumbabrowser.com` → «Configuración de Apache y nginx» → «Directivas adicionales de nginx»:

```nginx
add_header Strict-Transport-Security "max-age=31536000" always;
add_header X-Content-Type-Options "nosniff" always;
add_header X-Frame-Options "DENY" always;
add_header Referrer-Policy "no-referrer" always;
add_header Permissions-Policy "camera=(), microphone=(), geolocation=(), payment=(), usb=()" always;
add_header Content-Security-Policy "default-src 'none'; img-src 'self' data:; style-src 'self'; base-uri 'none'; form-action 'none'; frame-ancestors 'none'" always;
```

  HSTS va sin `includeSubDomains` mientras `www` no tenga su certificado. Si un día la web carga algo de fuera, hay que añadirlo a las tres copias de la política: las páginas, el `.htaccess` y Plesk.
- **Por arreglar en Plesk o en el dominio**: el certificado no incluye `www`; `sincro.rumbabrowser.com/` enseña la página de muestra de Plesk; no hay registro CAA (`0 issue "letsencrypt.org"`) ni DNSSEC.

Para comprobarlo: `curl -sI https://rumbabrowser.com/es/`.

## Pendiente

- Capturas o un vídeo corto de Rumba de verdad, cuando la interfaz esté cerrada.
- La página de ayuda (`/ayuda`, la enlaza el instalador: `rumba_web_ayuda` en `core/actualizador/actualizador.gni`).
- Firma de código y AAC del sistema (`docs/codecs.md`), también para la versión de prueba.
