# Espacios con candado

Un espacio con candado esconde sus pestañas hasta que lo abres con **Windows Hello** (cara, huella o PIN) o **Touch ID** en Mac. Si el equipo no tiene Hello, Windows pide la contraseña de la cuenta: nunca te quedas fuera.

- Ponerlo o quitarlo: Ctrl+T → «Candado en este espacio». Al ponerlo, el espacio sigue abierto hasta que se bloquee.
- Se bloquea solo al suspender o bloquear el equipo, tras 5 minutos sin usarlo, o con Ctrl+T → «Bloquear ahora».
- Bloqueado, la web y la lista de pestañas se tapan con «Este espacio tiene candado» y el botón para desbloquear. Las pestañas siguen abiertas (la música sigue sonando).

No cifra nada: es para que nadie mire por encima del hombro, no contra quien tenga acceso a tu sesión de Windows. La lista de espacios con candado está en el perfil.

| Qué | Dónde |
| --- | --- |
| Todo | `core/espacios/candado.cc` |
