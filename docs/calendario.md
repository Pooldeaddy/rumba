# Calendario

Biblioteca → Calendario (o Ctrl+T → «Calendario y recordatorios»): el mes con tus citas y tus [recordatorios](recordatorios.md), y a la derecha lo del día elegido.

## Tus calendarios

Rumba no entra en tu cuenta de Google ni de Microsoft: lee la **dirección secreta en formato iCal** que dan todos los calendarios.

- Google Calendar: Configuración → tu calendario → «Dirección secreta en formato iCal».
- Outlook y Microsoft 365: Configuración → Calendario → Calendarios compartidos → Publicar → enlace ICS.
- iCloud: compartir como público y copiar el enlace `webcal://`.

Se pegan en «Tus calendarios». Rumba los descarga cada 10 minutos sin cookies ni cuenta, los guarda solo en memoria y **no los sincroniza**: quien tiene esa dirección puede ver la agenda. Entiende eventos que se repiten (diarios, semanales, mensuales, anuales, con excepciones), zonas horarias y eventos de todo el día.

## La próxima reunión, en el lateral

Desde 15 minutos antes y mientras dura, abajo en el lateral sale una tarjeta con la reunión («en 8 min · 10:30»). Si lleva enlace de Meet, Teams, Zoom, Webex, Whereby o Jitsi, el botón «Unirse» la abre. La ✕ la esconde.

| Qué | Dónde |
| --- | --- |
| Leer iCal | `core/calendario/ics.cc` (y sus pruebas) |
| Descargar y avisar | `core/calendario/calendario.cc` |
| Tarjetas del lateral | `core/tarjetas/tarjetas.cc` |
| Página | `core/paginas/biblioteca.*` |
