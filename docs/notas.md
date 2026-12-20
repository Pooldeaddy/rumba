# Notas

Un sitio para apuntar algo sin salir del navegador: biblioteca → «Notas», o Ctrl+T → «Notas».

- Se guardan solas mientras escribes.
- El [asistente](asistente.md) puede guardar una respuesta como nota, con el enlace a la página de la que salió.
- «Guardar como archivo» baja la nota en Markdown (`.md`).
- Borrar una nota es definitivo, por eso se pregunta antes.
- **Casillas**: el botón ☐, o escribir `[]` al empezar una línea, la convierte en casilla; Ctrl+Intro la marca. Se guardan como Markdown (`- [ ]` y `- [x]`).
- **Nota de una web**: Ctrl+T → «Nota de esta web» abre (o crea) la nota de la web que estás viendo. Mientras estás en esa web, abajo en el lateral sale la tarjeta de la nota con las casillas que quedan por hacer.
- Viajan con la [sincronización](sincronizacion.md), salvo las imágenes de las capturas.

Son texto sin formato y están en este equipo, en `Rumba notas.json`, dentro del perfil. «Borrar datos de navegación» no las toca: son tuyas, no rastro de navegación.

Los lienzos de Arc («Easels») no están: casi nadie los usaba y piden un editor entero.

| Qué | Dónde |
| --- | --- |
| Guardado | `core/notas/notas.cc` |
| Página | `core/biblioteca/`, `core/paginas/biblioteca.*` |
