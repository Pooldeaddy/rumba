# core

Código propio de Rumba: barra lateral, espacios, escudos y el resto de funciones.

Chromium lo compila como `//rumba`, porque `scripts/windows/sincronizar-core.ps1` copia esta carpeta en `chromium/src/rumba`. Lo ejecutan solos `aplicar-parches.ps1` y `compilar-chromium.ps1`.

Edita siempre aquí, nunca en `chromium/src/rumba`: esa copia se sobrescribe. Es una copia y no un enlace porque Siso, el motor de compilación, no sigue las uniones de directorios de Windows.

Regla de oro: todo el código posible va aquí. Lo que obliga a tocar archivos de Chromium va en `parches/`, y en la menor cantidad posible, porque cada parche hay que revisarlo en cada actualización mensual de Chromium.

## Contenido

| Carpeta | Qué hace |
|---|---|
| `barra_lateral/` | Barra lateral tipo Arc: botones y barra de direcciones en el lateral, web en un recuadro. Se engancha con el parche 0008. Ver [docs/barra-lateral.md](../docs/barra-lateral.md). |
| `espacios/` | Espacios tipo Arc sobre los grupos de pestañas: puntos de color, «Limpiar» y espacio nuevo. Se engancha con el parche 0008. Ver [docs/espacios.md](../docs/espacios.md). |
| `barra_comandos/` | Barra de comandos centrada (Ctrl+T). Se compila dentro de Chromium con el parche 0008. Ver [docs/barra-comandos.md](../docs/barra-comandos.md). |
| `escudos/` | EasyList, EasyPrivacy y lista propia, convertidas para el filtro de Chromium. Se engancha con el parche 0010. Ver [docs/escudos.md](../docs/escudos.md). |
| `importar_arc/` | Importar desde Arc: lee sus archivos en el equipo y trae espacios, favoritos, pestañas, carpetas e historial. Lo piden la bienvenida y la barra de comandos. Ver [docs/importar-arc.md](../docs/importar-arc.md). |
| `bienvenida/` | Bienvenida del primer arranque (`chrome://rumba-bienvenida`). Se engancha con el parche 0006. Ver [docs/bienvenida.md](../docs/bienvenida.md). |
| `funciones/` | Funciones de Chromium activadas o desactivadas por defecto. Se engancha con el parche 0005. Ver [docs/privacidad.md](../docs/privacidad.md) y [docs/memoria.md](../docs/memoria.md). |
| `origen/` | Frase «Hecho en Málaga, Andalucía, con amor para el mundo» de «Acerca de Rumba» (parche 0007). |
| `preferencias/` | Valores por defecto de privacidad y memoria. Se engancha con los parches 0003 (perfil) y 0011 (generales). Ver [docs/privacidad.md](../docs/privacidad.md) y [docs/memoria.md](../docs/memoria.md). |
| `marca/` | Icono, logotipo y nombre. |
| `herramientas/` | Scripts de apoyo: textos con la marca (`marca.py`) e iconos (`generar_iconos.py`). |
