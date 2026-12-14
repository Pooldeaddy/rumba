# Listas de los escudos

| Archivo | Qué es | Origen y licencia |
| --- | --- | --- |
| `easylist.txt` | Anuncios | [EasyList](https://easylist.to/), por los autores de EasyList. Doble licencia GPLv3 / CC BY-SA 3.0 ([licencia](https://easylist.to/pages/licence.html)). |
| `easyprivacy.txt` | Rastreadores | [EasyPrivacy](https://easylist.to/), misma autoría y licencia que EasyList. |
| `rumba.txt` | Dominios que solo sirven anuncios o rastreo | De Rumba. |
| `escudos.dat` | Las tres juntas, convertidas al formato del filtro de Chromium | Generado con `core/herramientas/actualizar_escudos.ps1`. Se distribuye con Rumba bajo CC BY-SA 3.0, como EasyList. |

Versión incluida: EasyList y EasyPrivacy del 14 de diciembre de 2026.

Para actualizarlas, ejecuta `core/herramientas/actualizar_escudos.ps1` (descarga unos 4 MB de easylist.to) y recompila.
