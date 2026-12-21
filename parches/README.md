# parches

Cambios a archivos de Chromium, en el orden de su número.

- `NNNN-descripcion.patch`: diferencias de texto, aplicadas con `git apply` dentro de `chromium/src`.
- `archivos/`: archivos que se copian encima de los de Chromium con la misma ruta (iconos y otros binarios).

Se aplican con `scripts/windows/aplicar-parches.ps1` y se retiran con `-Revertir`.

## Rehacer un parche

1. Cambia los archivos en `chromium/src`.
2. Desde la raíz del repositorio, `python -X utf8 scripts/desarrollo/exportar_parches.py`: devuelve cada archivo al parche que ya lo tenía y comprueba que todos encajan.
3. Comprueba que se aplica sobre la versión limpia: `aplicar-parches.ps1 -Revertir` y después `aplicar-parches.ps1`.

## Al actualizar Chromium

1. Cambia la versión en `CHROMIUM_VERSION`.
2. Ejecuta `descargar-chromium.ps1`, que retira los parches, cambia de versión y los vuelve a aplicar.
3. Los parches que salgan con `XX` no encajan: rehazlos sobre la nueva versión.
