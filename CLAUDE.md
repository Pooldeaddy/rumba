# Rumba

Navegador de escritorio basado en Chromium que continúa el legado de Arc, para Windows y macOS. Lo publica **Codingvibe**, una sola persona, sin ánimo de lucro. Prioridades, en orden: privacidad, español, compatibilidad con las extensiones de Chrome.

Todo va en español: interfaz, documentación, commits y respuestas.

<!-- Este archivo se carga en cada sesión: menos de 100 líneas y solo lo que no se deduce del código. El detalle va en docs/. -->

## Dónde se edita

- `core/`: código propio. Se copia a `chromium/src/rumba`, que se sobrescribe; no edites la copia. Lo que pueda ir aquí no va en un parche.
- `chromium/src/...`: cambios a Chromium, los mínimos, marcados con un comentario `// Rumba: ...`. No están en este git: se guardan al exportarlos a `parches/`.
- Textos nuevos de la interfaz: en C++, `rumba::idioma::Texto(u"español", u"inglés")`; en páginas, `t()` o `data-es`. Portugués y francés se añaden en `core/idioma/traducciones.json`, y luego `python scripts/traducciones.py`.
- `docs/<función>.md` explica cada función y dice en qué archivos está. Lee solo el de la función que toques, y actualízalo con ella. `docs/prueba-final.md` es la lista de pruebas a mano.
- `web/`: la web de presentación, en cinco idiomas. Cuando una función que se note esté terminada, añádela también ahí (`docs/web.md`).

## Compilar y guardar (Windows, Git Bash)

```bash
scripts/desarrollo/compilar.sh                               # out\Default; escribe OK o los errores
python -X utf8 scripts/desarrollo/exportar_parches.py        # tras tocar chromium/src; no debe salir «MAL»
```

- Compila en segundo plano y espera el aviso; no consultes el registro mientras tanto. Una compilación a la vez.
- Cierra antes la ventana de prueba: si está abierta, no se puede escribir `chrome.dll`.
- Tocar cabeceras muy incluidas (`browser_view.h`, `tab_strip_model.h`) recompila cientos de archivos: junta esos cambios en una sola compilación.
- `out\Release` y el instalador tardan más de 3 horas. Los lanza el usuario.
- Chromium compila con `-Werror`: sin variables sin usar, nombres que tapen a otros ni arrays de C.
- En Mac: `docs/compilar-chromium-mac.md` y `docs/traspaso-mac.md`.

## Probar

Las herramientas están en `chromium/rumba-pruebas/` (fuera de git; a otro equipo con Windows se llevan como dice `docs/traspaso-windows.md`). Ventana de prueba, desde `chromium/src/out/Default`:

```bash
./chrome.exe --user-data-dir='E:\CLAUDE\RUMBA\chromium\src\out\Default\perfil-prueba' --no-first-run --remote-debugging-port=9333
```

- `node cdp.js <trozo-url> "<js>"` ejecuta JavaScript en una página; `node cerrar.js` cierra la ventana.
- `python vent.py lista` da las ventanas; las acciones (`izq:x,y`, `der:x,y`, `txt:`, `tec:`, `ata:ctrl+T`) aceptan `#n` para elegir una. Los menús y la barra de comandos son ventanas aparte.
- `vent.py coge:x1,y1,x2,y2` arrastra sin mover el ratón real: sirve para los botones de la barra, el panel de «»» y el borde de los paneles web. Las pestañas no (las arrastra Windows): eso se deja apuntado para que lo pruebe el usuario.
- `python oculto.py [urls]` abre la ventana de prueba (`perfil-nuevo`, puerto 9444) en un escritorio aparte, sin quitarle el foco al usuario; las órdenes de `vent.py` van con `ESCRITORIO=RumbaPrueba` delante.
- En una ventana tapada o minimizada no hay fotogramas: las capturas salen viejas y los `<dialog>` no se cierran. No es un fallo de Rumba.

## Gastar menos

Lo que más tokens ha costado en este proyecto, y qué hacer en su lugar:

- **Capturas de la ventana entera** (hasta 3862×2110). Comprueba con datos si se puede: tamaños y visibilidad por `cdp.js`, estado por `vent.py lista`. Si hace falta verlo, recorta: `vent.py cap:f.png,x,y,ancho,alto`. Una captura por comprobación.
- **Buscar en todo `chromium/src`.** Tarda minutos. Acota a la carpeta (`chrome/browser/ui/tabs`), excluye los `*test*` y limita las líneas.
- **Leer archivos enteros de Chromium.** Muchos pasan de 5000 líneas: busca el símbolo y lee ese tramo.
- **Compilar de más.** Antes de compilar, busca todos los sitios que dan por hecho lo que cambias (`CHECK`, `NOTREACHED`, tamaños fijos) y corrígelos juntos.

Usa subagentes solo para búsquedas amplias en Chromium de las que baste la conclusión.

## Cómo se trabaja

- Termina la tanda entera antes de pedir pruebas; decide lo razonable y cuéntalo al final. En trabajos largos, da el porcentaje de avance.
- Antes de un cambio visual grande, enseña una maqueta.
- Haz commit de cada pieza terminada y probada. Push solo cuando lo pida el usuario: el repositorio es **público**, así que antes revisa que no vayan claves, direcciones del servidor ni datos personales.
- Di qué has comprobado y qué no.

## Límites

- Pide permiso antes de descargar algo, con el archivo, el origen y el tamaño. Todo se queda dentro de la carpeta del proyecto.
- `claves/` no sale nunca del equipo. Contraseñas, claves de servicios y avisos de administrador de Windows son cosa del usuario.
- Los datos de Arc se leen, no se modifican. No se leen contraseñas ni se descifran datos de otros navegadores.
- La Rumba instalada del usuario no se toca, ni su ratón, ni su portapapeles. Cierra solo los procesos que hayas abierto tú.

## Compact instructions

Al resumir, conserva: la última petición del usuario con sus palabras, lo hecho con su commit, los archivos con cambios sin guardar, lo pendiente y lo que no se ha podido probar. Quita el contenido de las capturas, las salidas de compilación, el código que ya está en un commit y lo que diga este archivo.
