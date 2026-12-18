# Seguir Rumba en un Mac

Nota para quien siga el trabajo en el Mac, persona o Claude. Windows está terminado (instalador 160.0.8195.1906, 2026-12-18). La guía para compilar es [compilar-chromium-mac.md](compilar-chromium-mac.md), y lo que hay que comprobar está en su sección 8.

## Cómo se trabaja en este proyecto

- Todo en español: la interfaz, los textos, la documentación y las respuestas.
- Primero la privacidad, después el español y luego que funcionen las extensiones de Chrome. El editor es **Codingvibe**.
- Nuestro código va en `core/`. `scripts/mac/sincronizar-core.sh` lo copia a `chromium/src/rumba`, así que se edita siempre en `core/`. Los cambios a Chromium se hacen en `chromium/src/...` y se guardan como `parches/NNNN-*.patch`.
- Los cambios se prueban en `out/Default`. `out/Release` es solo para el instalador final, porque tarda horas.
- Antes de un cambio visual grande, se enseña una maqueta.
- Se terminan tandas enteras antes de pedir pruebas, y cada aviso de avance lleva un porcentaje.
- Se hace commit, pero no push. Los commits llevan `Co-Authored-By`.
- Las claves de firma (`claves/`) nunca van en git ni salen del equipo de Windows. Las contraseñas y claves de servicios las escribe siempre el usuario.
- Los datos de Arc solo se leen, nunca se modifican. No se leen contraseñas ni se descifran datos de otros navegadores.

## Qué queda para Mac

1. Que compile. Es la primera vez que los parches y `core/` se compilan para Mac, y saldrán errores de cosas escritas solo para Windows.
2. Revisar lo hecho en Windows con la barra de menús y los atajos de Mac (⌘):
   - lateral oculto y flotante;
   - carpetas;
   - barra de comandos;
   - sincronización;
   - pantallas con los colores de Rumba.
3. Enganche propio de Mac para el clic derecho en el hueco vacío del lateral, que en Windows va por otro camino.
4. Listas de los escudos dentro de `Rumba.app` (`bundle_data`) y que `RutaLista` las busque ahí.
5. `.dmg` sin firmar. La firma y la notarización van al final y necesitan la cuenta de desarrollador de Apple.
