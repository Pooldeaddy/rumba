# Buscar en una web con Tab

En la barra de direcciones, escribe el nombre corto de una web **o su dirección** (`youtube.com`) y pulsa **Tab**: el buscador pasa a ser el de esa web y lo que escribas después se busca directamente en ella.

Vale también para las webs que visitas y tienen buscador propio, que Chromium reconoce solo: con su dirección y Tab. Se quitan en Configuración → Buscador.

## La web principal, primero

Al escribir el principio de una web, la primera propuesta es la portada de la que más usas: con `you`, `youtube.com`. Debajo, las búsquedas y las páginas relacionadas. Sale del historial de este equipo (`core/webs_frecuentes/`, que se compila dentro de `builtin_provider.cc`), hacen falta dos letras y no se manda nada a ningún sitio.

## Las que trae Rumba

| Escribe | Busca en |
| --- | --- |
| `wikipedia` | Wikipedia (en el idioma de Rumba) |
| `amazon` | Amazon.es |
| `rae` | Diccionario de la RAE |
| `boe` | BOE |
| `idealista` | Idealista |
| `youtube` | YouTube |
| `github` | GitHub |
| `reddit` | Reddit |
| `maps`, `x.com`, `twitch`, `spotify`, `netflix`, `linkedin`, `pinterest`, `ebay`, `aliexpress`, `wallapop`, `pccomponentes`, `filmaffinity`, `imdb`, `stackoverflow` | Cada una en la suya |

Se añaden una sola vez a los buscadores; si ya tenías uno con ese nombre, se respeta. Se cambian o borran en Configuración → Buscador → Gestionar buscadores.

Código: `core/buscadores_web/buscadores_web.cc`; la dirección con Tab, en `KeywordProvider::GetTemplateUrlForText`.
