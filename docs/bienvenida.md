# Bienvenida de Rumba

La primera vez que se abre Rumba con un perfil nuevo aparece la bienvenida de Rumba en lugar de los pasos de Chromium (inicio de sesión con Google, buscador, navegador predeterminado y presentación de funciones).

## Pantallas

1. **Saludo.** Logotipo, «Hola, esto es Rumba» y, al pie, «Hecho en Málaga, Andalucía, con amor para el mundo».
2. **Buscador.** La lista oficial de buscadores de Chromium para el país, en orden aleatorio en la Unión Europea. Hay que elegir uno para seguir. La elección se registra igual que en la pantalla de Chromium, así que después no vuelve a preguntarse dentro del navegador. Si una política o una extensión fijan el buscador, esta pantalla no aparece.
3. **Apariencia.** Como el sistema, claro u oscuro. Se aplica al momento.
4. **Navegador predeterminado.** Solo aparece si Rumba aún no lo es y Windows lo permite. En Windows 10 y 11 abre la Configuración de Windows para confirmarlo; la bienvenida sigue sin esperar.
5. **Todo listo.** Resumen de lo que Rumba trae activado de serie y del buscador elegido. «Empezar a navegar» abre el navegador.

La bienvenida está en español y en inglés (para cualquier otro idioma), según el idioma de Rumba.

## Cómo verla

Con un perfil nuevo y sin `--no-first-run`:

```powershell
& "E:\CLAUDE\RUMBA\chromium\src\out\Default\chrome.exe" --user-data-dir="E:\CLAUDE\RUMBA\chromium\perfil-nuevo"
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

Chromium solo incluye los logotipos de los buscadores en las compilaciones oficiales de Google. Rumba los busca en `core/bienvenida/recursos/logos/<nombre>.png`, con los nombres de Chromium (`google`, `bing`, `duckduckgo`, `ecosia`, `brave`, `yahoo`, `perplexity`, `privacywall`…; la lista está en `LogoDe()` de `bienvenida_ui.cc`). Si falta un logotipo se muestra la inicial del buscador en un círculo de color. Cada archivo nuevo hay que añadirlo a `static_files` en `core/bienvenida/recursos/BUILD.gn`.

## Pendiente

- Los logotipos de los buscadores (ver arriba).
- Que «Usar Rumba» funcione de verdad: Windows solo ofrece navegadores instalados, y Rumba aún no tiene instalador.
- Un paso «Importar desde otro navegador», con Arc primero.
- Traducciones a más idiomas, cuando Rumba tenga su sistema de traducciones.
