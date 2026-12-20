# Recordatorios

Para que Rumba te avise de algo, o te devuelva una pestaña cuando la necesites.

## Cómo se crean

- **Barra de comandos** (Ctrl+T): «recuérdame llamar a Ana mañana a las 5», «recordar pagar el alquiler el lunes», «en 20 minutos sacar la ropa». Sale la fila «Recordatorio: … · mañana a las 17:00»; Intro lo guarda. Entiende español, inglés, portugués y francés («remind me…», «lembra-me…», «rappelle-moi…»).
- **Una pestaña**: clic derecho → «Recuérdamela…» → dentro de una hora, esta tarde, esta noche, mañana a las 9 o la semana que viene. Con varias pestañas elegidas, todas. Las pestañas se cierran y un aviso abajo dice «Te la recuerdo …» con «Deshacer». También desde la barra de comandos: «Recuérdame esta pestaña mañana».
- **El calendario**: Biblioteca → Calendario → «Recordarme…», con texto y hora.

## El aviso

A su hora sale una notificación del sistema con dos botones: «Posponer 10 min» y «Hecho». Si era una pestaña, vuelve a abrirse en su espacio, en segundo plano; pulsar la notificación lleva a ella (o al calendario, si no tenía web). Si Rumba estaba cerrado a esa hora, avisa al abrirlo.

## Dónde se guardan

En el perfil, en `Rumba Recordatorios.json`. Viajan con la [sincronización](sincronizacion.md), cifrados como lo demás. En incógnito no hay recordatorios.

| Qué | Dónde |
| --- | --- |
| Entender «mañana a las 5» | `core/recordatorios/interpretar.cc` (y sus pruebas) |
| Lista y guardado | `core/recordatorios/recordatorios.cc` |
| Avisos y el menú de la pestaña | `core/recordatorios/avisos.cc`, `menu.cc` |
| Notificación propia | `chrome/browser/notifications/rumba_notification_handler.*` |
