# Captura con notas

Una foto de la web que estás viendo, para marcarla y guardarla.

## Cómo se usa

- **Barra de comandos** (Ctrl+T), escribiendo «captura»: «Captura con notas». Se captura la web visible (no el lateral) y se abre la Biblioteca en `#captura`.
- Herramientas: **Recortar** (arrastra la zona; un clic la quita), **Lápiz**, **Recuadro**, **Flecha** y **Texto** (clic donde va, escribe, Intro). **Deshacer** quita la última marca y, sin marcas, el recorte. Todo en coral.
- **Copiar** la deja en el portapapeles como imagen; **Guardar como archivo** la descarga en PNG; **A notas** crea una nota «Captura de <página>» con la imagen y la dirección, y la abre.
- En las notas, la imagen sale bajo el título. Al borrar la nota se borra su imagen.
- En incógnito no está (no se guarda nada).

## Dónde está

| Qué | Dónde |
| --- | --- |
| Capturar y guardar las imágenes (carpeta del perfil «Rumba Capturas»: `pendiente.png` y `<id de la nota>.png`) | `core/captura/captura.cc` |
| Acción de la barra de comandos | `core/barra_comandos/barra_comandos.cc` (`kCaptura`) |
| Editor y notas con imagen | `core/paginas/biblioteca.{html,ts,css}` |
| `ObtenerCaptura`, `GuardarCaptura`, `ObtenerImagen` | `core/biblioteca/biblioteca_ui.cc` |
| Campo `imagen` de las notas | `core/notas/notas.cc` |

La Biblioteca se abre en `#captura/<hora>` para que, si ya estaba en la captura anterior, cambie de dirección y cargue la nueva.

## Comprobado (2026-12-20, out/Default)

- Captura de la Wikipedia (3743×2024), con recuadro, flecha y recorte.
- «A notas» crea la nota con la imagen recortada (3182×1720) y quita la pendiente.
