# Seguir Rumba en un Mac

Nota para quien siga el trabajo en el Mac, persona o Claude. Windows está terminado (instalador 160.0.8195.1906, 2026-12-18). La guía para compilar es [compilar-chromium-mac.md](compilar-chromium-mac.md), y lo que hay que comprobar está en su sección 8.

## Cómo se trabaja en este proyecto

Está en [CLAUDE.md](../CLAUDE.md), que vale también para Mac. Aquí, `core/` lo copia `scripts/mac/sincronizar-core.sh`.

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
