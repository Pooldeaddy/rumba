# Seguir Rumba en otro equipo con Windows

Para quien siga el trabajo en un segundo equipo con Windows, persona o Claude. Escrita el 1 de enero de 2027, con la 1922 publicada.

- Cómo se trabaja: [CLAUDE.md](../CLAUDE.md).
- Cómo se prepara el equipo y se compila, paso a paso: [compilar-chromium-windows.md](compilar-chromium-windows.md).
- Qué hace cada función: `docs/<función>.md`. Qué se prueba a mano: [prueba-final.md](prueba-final.md).

## Qué va por GitHub y qué no

| Qué | Cómo llega |
|---|---|
| `core/`, `parches/`, `docs/`, `scripts/`, `servidor/`, `web/`, `CLAUDE.md` | `git clone` |
| `depot_tools/` y `chromium/src` | Se descargan de Google con los guiones |
| Herramientas de prueba (`chromium/rumba-pruebas/`) y memoria de Claude | En un USB, con la carpeta `traspaso-windows` |
| `claves/` | La copia el usuario, cifrada. Solo hace falta para publicar |
| Conversaciones con Claude | No pasan: lo importante está en la memoria y en `docs/` |

## Antes de dejar el equipo de ahora

1. Que no quede nada sin guardar. Lo cambiado en `chromium/src` no está en git hasta que se exporta:

   ```bash
   python -X utf8 scripts/desarrollo/exportar_parches.py   # no debe salir «MAL»
   git status
   ```

2. Commit y push.
3. Volver a montar la carpeta del USB, para que lleve la memoria de hoy. Queda en `chromium/traspaso-windows`:

   ```bash
   python -X utf8 chromium/rumba-pruebas/traspaso.py "$USERPROFILE/.claude/projects/E--CLAUDE-RUMBA/memory"
   ```

   Solo copia una lista cerrada de archivos: ni perfiles, ni registros, ni favoritos, ni claves. La memoria es privada: que no acabe en el repositorio.

## En el equipo nuevo

**Equipo:** Windows 11, SSD en NTFS con 100 GB libres (mejor 300 si va a generar instaladores) y 32 GB de memoria; con 16 puede faltar memoria al enlazar (se limita con `-Trabajos`).

**Ruta:** mejor la misma, `E:\CLAUDE\RUMBA`. Vale otra sin espacios: los guiones y las herramientas de prueba sacan la ruta de dónde están. Las órdenes de las guías llevan `E:\CLAUDE\RUMBA` escrito y habría que cambiarlas.

1. Instalar a mano: Git para Windows, Python 3, Node 22 o posterior (las pruebas usan su `WebSocket`) y Visual Studio 2026 con el SDK 10.0.28000 y las Debugging Tools ([sección 3](compilar-chromium-windows.md)).
2. Bajar el proyecto:

   ```powershell
   git clone https://github.com/Pooldeaddy/rumba.git E:\CLAUDE\RUMBA
   ```

3. Desde la carpeta del USB, colocar las herramientas y la memoria. No pisa la memoria que ya haya:

   ```powershell
   powershell -ExecutionPolicy Bypass -File poner.ps1 -Proyecto E:\CLAUDE\RUMBA
   ```

4. Abrir Claude en esa carpeta. Con la memoria puesta ya sabe qué está decidido y qué falta.
5. Preparar, descargar y compilar, en este orden, desde la carpeta del proyecto:

   ```powershell
   powershell -ExecutionPolicy Bypass -File scripts\windows\configurar-entorno.ps1
   powershell -ExecutionPolicy Bypass -File scripts\windows\comprobar-entorno.ps1
   powershell -ExecutionPolicy Bypass -File scripts\windows\descargar-chromium.ps1
   powershell -ExecutionPolicy Bypass -File scripts\windows\aplicar-parches.ps1
   powershell -ExecutionPolicy Bypass -File scripts\windows\compilar-chromium.ps1
   ```

   La descarga tarda de 1 a 3 horas y la primera compilación, de 2 a 5 en un i9 con 32 GB. Después, `scripts/desarrollo/compilar.sh`.

6. Comprobar que todo está en su sitio, con la compilación terminada:

   ```bash
   cd chromium/rumba-pruebas && python -X utf8 v3.py   # varias ventanas; acaba en «TODO BIEN»
   ```

## Con los dos equipos a la vez

- Al terminar en uno: exportar parches, commit y push. Al empezar en el otro: `git pull`, `aplicar-parches.ps1` y compilar. Solo se recompila lo que ha cambiado.
- No tocar los mismos archivos en los dos sin pasar por GitHub: los parches se mezclan mal.
- Publicar desde uno solo. El número de revisión (`-Revision`) no se puede repetir, y es común con el Mac.
- Si no se copia `chromium/src/out/Release`, el primer instalador del equipo nuevo se compila entero: más de 3 horas.

## Para publicar desde el equipo nuevo

Hace falta `claves/crx-rumba.pkcs8.der`, la misma de siempre: con otra, las Rumbas instaladas rechazan la actualización. `claves/servidor.txt` se vuelve a crear solo la primera vez que se usa `scripts/subir.py`. Lo demás, en [actualizaciones.md](actualizaciones.md).

Herramientas que ayudan, en `chromium/rumba-pruebas/` y lanzadas desde la raíz del proyecto:

- `unir_datos.py`: ordena `publicaciones.json` después de `publicar.ps1`; con `mac`, toma lo del Mac de `origin/main`.
- `ver_crx.py <archivo.crx>`: comprueba la firma del paquete.
- `servicio.py`: pregunta al servidor si ya ofrece la versión.
- `v7.py`: arranca la versión oficial (`out\Release`) como si se actualizara desde la 1920.

## Qué no va en la carpeta

- Los guiones de un solo uso, las capturas y los registros: no hacen falta.
- El rescate de la 1913 y la comparación de favoritos de diciembre: son datos del usuario.
