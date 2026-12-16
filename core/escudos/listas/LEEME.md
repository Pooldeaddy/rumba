# Listas de los escudos

| Archivo | Qué es | Origen y licencia |
| --- | --- | --- |
| `easylist.txt` | Anuncios | [EasyList](https://easylist.to/), por los autores de EasyList (*The EasyList authors*). Doble licencia GPLv3 / CC BY-SA 3.0 o posterior ([licencia](https://easylist.to/pages/licence.html)). |
| `easyprivacy.txt` | Rastreadores | [EasyPrivacy](https://easylist.to/), misma autoría y licencia que EasyList. |
| `rumba.txt` | Dominios que solo sirven anuncios o rastreo | De Rumba. |
| `cosmetico.json` | Reglas de ocultar elementos (los huecos de los anuncios) de las tres anteriores | Generado con `core/herramientas/cosmetico.py`. Misma licencia que EasyList. |
| `peligrosas.txt` | Webs de estafa y de suplantación (*phishing*), para el aviso de webs peligrosas | [Lista de avisos de CERT Polska](https://cert.pl/en/warning-list/) (NASK-PIB) y, cuando se pueda descargar, [Phishing.Database](https://github.com/Phishing-Database/Phishing.Database). Ver abajo. Generado con `actualizar_escudos.ps1` y `peligrosas.py`. |
| `escudos.dat` | Las tres juntas, convertidas al formato del filtro de Chromium | Generado con `core/herramientas/actualizar_escudos.ps1`. Se distribuye con Rumba bajo CC BY-SA 3.0, como EasyList. |

## Condiciones de las listas de webs peligrosas

Revisadas el 16 de diciembre de 2026.

| Datos | ¿Se pueden usar en Rumba? |
| --- | --- |
| [CERT Polska](https://cert.pl/en/warning-list/) | Sí: permite usarla para cualquier fin, también comercial, sin garantías y sin obligación de citarla. Si se cita, no puede parecer que CERT Polska o NASK-PIB avalan Rumba. |
| [Phishing.Database](https://github.com/Phishing-Database/Phishing.Database) | Sí: licencia MIT; su aviso tiene que ir con los datos (`peligrosas.py` lo pone al principio de `peligrosas.txt`). El proyecto no explica de dónde sale cada dato. |

Ya no se usan, por sus condiciones: OpenPhish ([prohíbe](https://openphish.com/terms.html) el uso comercial y redistribuirla sin permiso por escrito) y URLhaus ([puede exigir](https://abuse.ch/terms-of-use/) una suscripción de pago).

## Qué cubre y qué no

- CERT Polska reúne webs que engañan a usuarios de Polonia. Muchas son campañas internacionales, pero las estafas dirigidas solo a España pueden no estar.
- No hay ninguna lista de webs de malware: al quitar URLhaus se perdió.
- Phishing.Database, de todo el mundo, **no está incluida todavía**: el 16 de diciembre de 2026 su servidor (`phish.co.za`) respondía 503 y después 403. `actualizar_escudos.ps1` lo intenta cada vez y, si no puede, sigue sin ella.
- `peligrosas.py` deja fuera los sufijos públicos (`vercel.app`, `com.pl`…) y las webs más visitadas según Chromium, por si una lista trae un error.

Versión incluida: EasyList y EasyPrivacy del 14 de diciembre de 2026; webs peligrosas (109 023 dominios, de CERT Polska) del 16 de diciembre de 2026.

Para actualizarlas, ejecuta `core/herramientas/actualizar_escudos.ps1` (descarga unos 7 MB; con `-SoloPeligrosas`, solo las de webs peligrosas) y recompila. CERT Polska quita cada dominio a los 6 meses, así que hay que rehacer la lista a menudo: a diario, con `publicar-listas.ps1`.
