# Modo concentración

Un rato sin lateral y con las webs que distraen frenadas.

## Cómo se usa

- **Barra de comandos** (Ctrl+T), escribiendo «concentrarme»: «Concentrarme 25 minutos» o «Concentrarme 50 minutos». Mientras dura sale «Dejar de concentrarme».
- Se oculta el lateral (si estaba a la vista) y arriba, sobre la web, sale una píldora con el tiempo que queda: «◎ 24:13 · sin lateral ni distracciones ✕». El ✕ termina antes.
- Si abres una web de la lista (redes, vídeo, foros, periódicos…), sale «Estás concentrado · Quedan N min» con **Volver** y **Entrar igual**. «Entrar igual» deja esa web abierta hasta que acabe esta concentración.
- Al acabar el tiempo, o con el ✕, el lateral vuelve como estaba.
- Si cierras el navegador a mitad, al volver a abrirlo la concentración está terminada y el lateral vuelve.
- Vale para todas las ventanas abiertas del perfil.

La lista está en la preferencia `rumba.concentracion.webs`: X/Twitter, Facebook, Instagram, TikTok, Reddit, YouTube, Twitch, LinkedIn, Pinterest, Threads, Bluesky, Netflix, Prime Video, Disney+, Max, Forocoches, Menéame, los periódicos más leídos (El País, El Mundo, ABC, La Vanguardia, 20minutos, elDiario.es, El Confidencial, Marca, AS, Mundo Deportivo, Sport, RTVE, Xataka) y CNN, BBC, The Guardian, The New York Times y Hacker News. Cada dominio cuenta también con sus subdominios.

## Dónde está

| Qué | Dónde |
| --- | --- |
| Estado (en las preferencias del perfil: `rumba.concentracion.fin` y `.oculto`) y la lista | `core/concentracion/concentracion.cc` |
| Aviso en las webs de la lista | `core/concentracion/freno.cc`, desde `ChromeContentBrowserClient::CreateThrottlesForNavigation()` |
| Píldora y lateral oculto | `core/concentracion/pildora.cc`, compilado con `chrome/browser/ui/views/frame/BUILD.gn` |
| Acciones de la barra de comandos | `core/barra_comandos/barra_comandos.cc` |
| Lateral de vuelta tras cerrar a mitad | `AlAbrirVentana()`, desde `chrome/browser/ui/browser_window/internal/browser_window_features.cc` |

El estado va en preferencias y no en memoria porque, en la versión de pruebas (`out/Default`), la ventana y el aviso van en bibliotecas distintas y no compartirían una variable.

## Comprobado (2026-12-20, out/Default)

- Al empezar se oculta el lateral y sale la píldora con la cuenta atrás.
- reddit.com enseña «Estás concentrado · Quedan 25 min».
- El ✕ termina y el lateral vuelve.
- Cerrando el navegador a mitad, al abrirlo ya no hay concentración y el lateral está a la vista.
