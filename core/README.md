# core

Código propio de Rumba: barra lateral, espacios, escudos y el resto de funciones.

Chromium lo compila como `//rumba`, porque `scripts/windows/aplicar-parches.ps1` enlaza esta carpeta en `chromium/src/rumba`.

Regla de oro: todo el código posible va aquí. Lo que obliga a tocar archivos de Chromium va en `parches/`, y en la menor cantidad posible, porque cada parche hay que revisarlo en cada actualización mensual de Chromium.
