# Listas de los escudos

| Archivo | Qué es | Origen y licencia |
| --- | --- | --- |
| `easylist.txt` | Anuncios | [EasyList](https://easylist.to/), por los autores de EasyList (*The EasyList authors*). Doble licencia GPLv3 / CC BY-SA 3.0 o posterior ([licencia](https://easylist.to/pages/licence.html)). |
| `easyprivacy.txt` | Rastreadores | [EasyPrivacy](https://easylist.to/), misma autoría y licencia que EasyList. |
| `rumba.txt` | Dominios que solo sirven anuncios o rastreo | De Rumba. |
| `cosmetico.json` | Reglas de ocultar elementos (los huecos de los anuncios) de las tres anteriores | Generado con `core/herramientas/cosmetico.py`. Misma licencia que EasyList. |
| `peligrosas.txt` | Webs de estafa y de suplantación (*phishing*), para el aviso de webs peligrosas | [Lista de avisos de CERT Polska](https://cert.pl/en/warning-list/) (NASK-PIB), entera, y parte de [Phishing.Database](https://github.com/Phishing-Database/Phishing.Database). Ver abajo. Generado con `actualizar_escudos.ps1` y `peligrosas.py`. |
| `escudos.dat` | Las tres juntas, convertidas al formato del filtro de Chromium | Generado con `core/herramientas/actualizar_escudos.ps1`. Se distribuye con Rumba bajo CC BY-SA 3.0, como EasyList. |

Los autores y las licencias salen en `rumba://credits`: los lee de `README.chromium` y `licencias/`. Si se añade o se quita una lista, hay que cambiarlos ahí también. La página completa solo se genera en `out\Release`.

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
- Phishing.Database es de todo el mundo, pero **solo se usa una parte** (unos 162 000 de 388 000 dominios). Entera, marca como estafa webs buenas: Mercado Libre Argentina, `sites.google.com`, Gravatar, servidores enteros de Amazon S3 y muchas webs españolas que alguien pirateó alguna vez (ayuntamientos, agencias de viajes, pequeños negocios). `peligrosas.py` se queda con lo que parece creado para engañar:
  - lo que cuelga de servicios donde cualquiera crea una web (`weebly.com`, `web.app`, `duckdns.org`…; en `github.io`, solo si además lleva una marca);
  - dominios con terminaciones gratuitas o muy baratas (`.tk`, `.top`, `.xyz`…);
  - dominios con el nombre de una marca que se suele suplantar (`mybbva.es`, `correos-certificados.es`).

  A cambio, una web corriente pirateada para engañar, o un dominio de estafa sin marca en el nombre, no avisa si no está en CERT Polska.
- De las dos se dejan fuera los sufijos públicos (`vercel.app`, `com.pl`…) y las webs más visitadas según Chromium, con sus subdominios.
- Los filtros se revisaron con muestras, no dominio a dominio: puede quedar alguna web buena. «Entrar de todos modos» deja abrirla.

Versión incluida: EasyList y EasyPrivacy del 14 de diciembre de 2026; webs peligrosas (269 984 dominios): CERT Polska del 16 de diciembre de 2026 y Phishing.Database del 10 de diciembre de 2026.

Para actualizarlas, ejecuta `core/herramientas/actualizar_escudos.ps1` (descarga unos 18 MB; con `-SoloPeligrosas`, solo las de webs peligrosas) y recompila. CERT Polska quita cada dominio a los 6 meses, así que hay que rehacer la lista a menudo: a diario, con `publicar-listas.ps1`. Phishing.Database se baja de su GitHub y se comprueba su huella SHA-256; su servidor (`phish.co.za`) rechazaba las descargas el 16 de diciembre de 2026. Si falla, se usa la última copia (hasta 7 días) o se sigue sin ella.
