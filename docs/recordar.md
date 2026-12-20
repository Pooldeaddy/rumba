# Recordar: el historial por lo que recuerdas

«Esa receta de arroz que vi la semana pasada», «el artículo sobre baterías de hace un mes»: describe lo que recuerdas y la IA de este equipo lo busca en tu historial.

## Cómo se usa

- **Biblioteca → Recordar**: escribe lo que recuerdas y pulsa Buscar. Salen hasta 8 páginas, la que mejor encaja primero, con su web y cuándo la viste; un clic la abre.
- **Barra de comandos** (Ctrl+T): con tres palabras o más sale la fila «Buscar en mi historial con IA: «…»», que abre Recordar con la búsqueda ya hecha (`#recordar/<texto>`).

## Cómo funciona

1. El modelo **local** saca de la descripción las palabras que es probable que estén en el título o la dirección (con sinónimos y en inglés) y cuántos días atrás buscar («la semana pasada» → 15 días; si no se dice, 90).
2. Se busca cada palabra (y la frase entera) en el historial de ese tiempo: hasta 80 páginas.
3. El modelo elige, de esa lista numerada (título, web, cuándo), las que encajan.

Todo pasa en el equipo: sin un motor local elegido en el asistente, Recordar lo dice y no busca. En incógnito no hay.

## Dónde está

| Qué | Dónde |
| --- | --- |
| Búsqueda | `core/recordar/recordar.cc` |
| Sección de la Biblioteca | `core/paginas/biblioteca.{html,ts}`, `core/biblioteca/biblioteca_ui.cc` (`Recordar`) |
| Fila de la barra de comandos | `core/barra_comandos/barra_comandos.cc` (`PonerRecordar`) |

## Comprobado (2026-12-20, out/Default, con un modelo de prueba local)

- En la barra de comandos, «esa receta de arroz de la otra semana» saca la fila «Buscar en mi historial con IA».
- `#recordar/esa receta de arroz de la otra semana` encontró «Paella - Wikipedia, la enciclopedia libre».
