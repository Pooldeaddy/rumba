# Listas de los escudos

| Archivo | Qué es | Origen y licencia |
| --- | --- | --- |
| `easylist.txt` | Anuncios | [EasyList](https://easylist.to/), por los autores de EasyList (*The EasyList authors*). Doble licencia GPLv3 / CC BY-SA 3.0 o posterior ([licencia](https://easylist.to/pages/licence.html)). |
| `easyprivacy.txt` | Rastreadores | [EasyPrivacy](https://easylist.to/), misma autoría y licencia que EasyList. |
| `rumba.txt` | Dominios que solo sirven anuncios o rastreo | De Rumba. |
| `cosmetico.json` | Reglas de ocultar elementos (los huecos de los anuncios) de las tres anteriores | Generado con `core/herramientas/cosmetico.py`. Misma licencia que EasyList. |
| `peligrosas.txt` | Webs de malware y de suplantación (*phishing*), para el aviso de webs peligrosas | [malware-filter](https://gitlab.com/malware-filter) de Ming Di Leom: `urlhaus-filter` (datos de [URLhaus](https://urlhaus.abuse.ch/), abuse.ch) y `phishing-filter` (datos de OpenPhish, IPThreat y PhishTank). **No se puede publicar: ver abajo.** Generado con `actualizar_escudos.ps1`. |
| `escudos.dat` | Las tres juntas, convertidas al formato del filtro de Chromium | Generado con `core/herramientas/actualizar_escudos.ps1`. Se distribuye con Rumba bajo CC BY-SA 3.0, como EasyList. |

## Condiciones de las listas de webs peligrosas

Revisadas el 16 de diciembre de 2026. `peligrosas.txt` vale para probar, pero **no para distribuirla con Rumba**:

| Datos | ¿Se pueden usar en Rumba? |
| --- | --- |
| OpenPhish | No. Sus [condiciones](https://openphish.com/terms.html) prohíben el uso comercial y redistribuirla sin permiso por escrito. |
| URLhaus (abuse.ch) | No sin hablar con ellos. Sus [condiciones](https://abuse.ch/terms-of-use/) pueden exigir una suscripción de pago para uso comercial. |
| PhishTank | Uso comercial permitido; redistribuirla no está claro. |
| IPThreat | CC BY-SA 4.0. |

Para sustituirlas:

- [CERT Polska](https://cert.pl/en/warning-list/): admite cualquier uso, también comercial. Sobre todo webs que atacan a usuarios de Polonia.
- [Phishing.Database](https://github.com/Phishing-Database/Phishing.Database): licencia MIT, muchos más dominios y de todo el mundo. No está confirmado de dónde sale cada dato.

Versión incluida: EasyList, EasyPrivacy y las de webs peligrosas (18 209 dominios) del 14 de diciembre de 2026.

Para actualizarlas, ejecuta `core/herramientas/actualizar_escudos.ps1` (descarga unos 4 MB de easylist.to) y recompila.
