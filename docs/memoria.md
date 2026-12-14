# Memoria

Rumba intenta gastar menos RAM que Chromium sin quitar seguridad: mantiene el aislamiento de sitios (un proceso por web), que es lo que más memoria cuesta pero protege de webs maliciosas.

## Qué hace Rumba

| Cambio | Ahorro | Dónde |
| --- | --- | --- |
| **Ahorro de memoria encendido**, en modo intenso: descarta las pestañas que llevan 2 horas sin usarse (Chromium: apagado; si se enciende, 4 horas) y las recarga al volver a ellas. Se cambia en Configuración → Rendimiento. | Lo que ocupe cada pestaña descartada (de 30 a varios cientos de MB). | `core/preferencias/preferencias.cc` (`CambiarPreferenciasGenerales`), llamado desde `browser_prefs.cc` (parche 0011) |
| **Soltar el servicio de cámara** al minuto de no usarlo. Basta con que una web pida la lista de dispositivos sin permiso (lo hacen muchos rastreadores para identificar el equipo; elpais.com, por ejemplo) para que Chromium deje el servicio de cámara abierto hasta cerrar el navegador. Rumba activa `ReleaseVideoSourceProviderIfNotInUse` y arregla que el temporizador no arrancara en ese caso. | Unos 90 MB | `core/funciones/funciones.cc` y `media_devices_manager.cc` (parche 0011) |
| **Sin Gemini en Chrome** (`Glic` y su extensión interna, `ApiGlicPrivate`): solo funcionan con Google. | Unos 12 MB en el proceso principal | `core/funciones/funciones.cc` |
| **Espacios**: las pestañas de los espacios que no estás usando se congelan. | Según cuántas haya | Ver [espacios.md](espacios.md) |
| **Escudos**: sin anuncios ni rastreadores, las webs cargan menos scripts. Lo hace el navegador, sin extensión. | Según la web | Ver [escudos.md](escudos.md) |

Ya venían de [privacidad.md](privacidad.md): sin precarga de páginas (`net.network_prediction_options`), y con DuckDuckGo la precarga de búsquedas de Chromium no se activa (solo funciona con Google).

## Medidas

Con `core/herramientas/medir_ram.ps1`: perfil nuevo, 6 webs (Wikipedia, El País, GitHub, MDN, OpenStreetMap y DuckDuckGo), 90 s de espera, memoria privada de todos los procesos, mediana de 3 pasadas. Compilación de desarrollo en Windows 11, 14-12-2026.

| | Total | Procesos |
| --- | --- | --- |
| Antes | 1 369 MB | 17 |
| Después | 1 286 MB (−83 MB, −6 %) | 16 |

Por procesos, después: páginas 792 MB, GPU 269 MB, navegador 94 MB, red 51 MB, almacenamiento 39 MB, audio 37 MB. La prueba dura 90 s, así que no mide el ahorro de memoria (empieza a las 2 horas).

```powershell
.\core\herramientas\medir_ram.ps1 -Etiqueta prueba -Espera 90
```

`-Extra` pasa opciones a Rumba para probar una función antes de compilarla, por ejemplo `-Extra '--disable-features=SpareRendererForSitePerProcess'`.

## Probado y descartado (por ahora)

- **Proceso de reserva** (`SpareRendererForSitePerProcess`): Chromium deja un proceso de página preparado para que la siguiente se abra antes. Quitarlo ahorra unos 40 MB, pero cada pestaña nueva o cambio de web tarda algo más en empezar. Se deja como está.
- **Servicio de audio**: sigue abierto una vez que una web lo usa. No tiene cierre por inactividad y lo necesita cualquier web con sonido.

## Pendiente

- Medir en Mac.
- Probar el ahorro de memoria con una sesión larga (muchas pestañas, horas).
- Mirar la memoria de la GPU (unos 270 MB con 6 webs).
