# Bienvenida de Rumba

La primera vez que se abre Rumba con un perfil nuevo aparece la bienvenida de Rumba en lugar de los pasos de Chromium (inicio de sesión con Google, buscador, navegador predeterminado y presentación de funciones).

## Pantallas

1. **Saludo.** Logotipo, «Hola, esto es Rumba» y, al pie, «Hecho en Málaga, Andalucía» con un corazón al final.
2. **¿Vienes de Arc?** Solo aparece si Rumba encuentra Arc en el equipo. Resume lo que hay (espacios, pines, pestañas, historial y carpetas) y «Traer mis espacios» los importa al abrir el navegador. Ver [importar-arc.md](importar-arc.md).
3. **Buscador.** La lista oficial de buscadores de Chromium para el país, en orden aleatorio en la Unión Europea. Hay que elegir uno para seguir. La elección se registra igual que en la pantalla de Chromium, así que después no vuelve a preguntarse dentro del navegador. Si una política o una extensión fijan el buscador, esta pantalla no aparece.
4. **Apariencia.** Como el sistema, claro u oscuro. Se aplica al momento.
5. **Navegador predeterminado.** Solo aparece si Rumba aún no lo es y Windows lo permite. En Windows 10 y 11 abre la Configuración de Windows para confirmarlo; la bienvenida sigue sin esperar.
6. **Todo listo.** Resumen de lo que Rumba trae activado de serie y del buscador elegido. «Empezar a navegar» abre el navegador.

La bienvenida está en español y en inglés (para cualquier otro idioma), según el idioma de Rumba.

## Cómo verla

Con un perfil nuevo y sin `--no-first-run`:

```powershell
& "E:\CLAUDE\RUMBA\chromium\src\out\Default\rumba.exe" --user-data-dir="E:\CLAUDE\RUMBA\chromium\perfil-nuevo"
```

También se puede abrir en una pestaña en cualquier momento: `chrome://rumba-bienvenida`. Ahí, al terminar, lleva a la página de nueva pestaña.

Para ver los pasos originales de Chromium, arranca con `--rumba-bienvenida-chromium`.

## Dónde está

| Qué | Dónde |
| --- | --- |
| Página (HTML, CSS y TypeScript) | `core/bienvenida/recursos/` |
| Textos en español e inglés | `core/bienvenida/recursos/textos.ts` |
| Conversación página-navegador (Mojo) | `core/bienvenida/bienvenida.mojom` |
| Lado del navegador | `core/bienvenida/bienvenida_ui.cc` |
| Frase «Hecho en Málaga» de «Acerca de» | `core/origen/` |
| Enganche al primer arranque y registro de la página | `parches/0006-bienvenida-primer-arranque.patch` |
| Línea «Hecho en Málaga» en «Acerca de Rumba» | `parches/0007-acerca-de-hecho-en-malaga.patch` |

El parche 0006 también hace que el primer arranque no se salte por tener desactivado el inicio de sesión de Google. Chromium lo trataba como una política de empresa, y en Rumba viene desactivado de serie (ver `privacidad.md`). Ahora solo cuenta si lo fija una política de verdad.

Para diseñar la página sin compilar el navegador, se puede compilar el TypeScript con el `tsc` de Chromium y servir la carpeta con cualquier servidor local, añadiendo una versión simulada de `bienvenida.mojom-webui.js`.

## Logotipos de los buscadores

Chromium solo incluye los logotipos de los buscadores en las compilaciones oficiales de Google, así que Rumba trae los suyos en `core/bienvenida/recursos/logos/<nombre>.png`. Van dentro del navegador: pedirlos a cada web al abrir la bienvenida avisaría a todos los buscadores de que alguien está instalando Rumba.

- Los nombres son los de Chromium (`google`, `bing`, `duckduckgo`…). La lista está en `LogoDe()` de `logos.cc`.
- Son PNG de 64 × 64 px, sacados del icono que cada buscador publica en su propia web (el mayor de su portada, su `apple-touch-icon` o su `favicon`), el 13 de diciembre de 2026. Se muestran a 24 px sobre un círculo blanco.
- Se usan solo para identificar a cada buscador, como hace Chrome en la misma pantalla. Son marcas de sus dueños.
- Hay 26 de los 27 buscadores de Chromium. Info.com no publica icono y sale con su inicial en un círculo de color, igual que cualquier buscador sin logotipo.
- Yahoo Japón bloquea las conexiones desde Europa; su logotipo viene de su servidor de imágenes (`s.yimg.jp`).
- Los usan también la pantalla de elegir buscador de Chromium (perfiles nuevos) y la lista de Configuración → Búsqueda, con `DireccionLogoDe()`. En esa lista, además, la página ya no pide el icono a la web de cada buscador.
- Para añadir uno, pon el PNG en `logos/` y añádelo a `static_files` en `core/bienvenida/recursos/BUILD.gn`.

## Pendiente

- Probar «Usar Rumba» con Rumba instalado (Windows solo ofrece navegadores instalados).
- Traducciones a más idiomas, cuando Rumba tenga su sistema de traducciones.
