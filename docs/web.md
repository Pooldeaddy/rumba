# Web de Rumba

Web de presentación y descarga en **rumbabrowser.com**: HTML y CSS estáticos, sin scripts, sin cookies, sin fuentes ni nada de terceros (no carga nada de fuera, así que no hace falta aviso de cookies).

En cinco idiomas: español, inglés, portugués, francés y alemán. Cada idioma tiene su dirección (`/es/`, `/en/`, `/pt/`, `/fr/`, `/de/`). La portada (`/`) lleva a cada visitante al suyo según el idioma de su navegador (lo hace `web/.htaccess`, con la cabecera `Accept-Language`); lo que no se reconoce va al español. Arriba a la derecha hay un selector para cambiar de idioma.

| Archivo | Qué es |
| --- | --- |
| `web/fuente/plantilla.html` | La página, con marcas `{{clave}}` donde va cada texto |
| `web/fuente/textos.py` | Los textos de cada idioma, con las mismas claves |
| `web/estilos.css` | Estilos, con modo claro y oscuro según el sistema |
| `web/marca/` | Logos copiados de `core/marca/` |
| `web/.htaccess` | El salto de la portada a cada idioma |
| `web/construir.py` | Junta todo en `web/publicar/` (no va a git) |
| `web/publicar.sh` | Construye y deja el resultado en la rama `web-publicada`, la que despliega Plesk |

Para cambiar un texto: edítalo en `textos.py` **en los cinco idiomas** y ejecuta `python web/construir.py`. Si falta o sobra alguna clave en un idioma, avisa y no construye.

- Los botones de descarga de arriba bajan a la sección **Descarga**, para que se lea el aviso de versión de prueba. El de esa sección lleva al instalador de la última versión publicada en GitHub (`DESCARGA` en `construir.py`): el archivo tiene que llamarse siempre `Rumba-Instalador.exe` y la versión no puede ir marcada como «pre-release», o el enlace no la encuentra.
- **Cuando el servidor funcione**: pon `DESCARGA = '/descargar/windows'` (lo responde `servidor/actualizaciones/servidor.py` con la última versión estable), quita de `descarga_aviso` que no se actualiza sola y vuelve a decir en `nota` y `f12_p` que se actualiza sola. **Cuando esté firmada**, quita el resto del aviso.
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

## Pendiente

- Capturas o un vídeo corto de Rumba de verdad, cuando la interfaz esté cerrada.
- La página de Mac cuando haya versión para Mac.
- La página de ayuda (`/ayuda`, la enlaza el instalador: `rumba_web_ayuda` en `core/actualizador/actualizador.gni`).
- Firma de código y AAC del sistema (`docs/codecs.md`), también para la versión de prueba.
