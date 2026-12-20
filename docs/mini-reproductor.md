# Mini reproductor

Como el de Arc: si dejas una pestaña que suena (música, un vídeo, un pódcast), aparece al pie del lateral, sobre la barra de los espacios, con:

- el icono de la web, el título (el de la canción si la web lo da) y el artista o la web;
- reproducir o pausa, anterior y siguiente (si la web los admite), ver el vídeo flotando (si hay vídeo) y cerrar, que pausa y lo quita;
- un clic en el título vuelve a la pestaña, aunque esté en otro espacio.

Se va al volver a la pestaña y vuelve al dejarla si sigue sonando. Si se pausa, sigue ahí hasta que se cierra o se cierra la pestaña. Si suenan dos, sale la primera que suena; con el lateral plegado no sale.

## Cómo está hecho

| Qué | Dónde |
| --- | --- |
| La vista y su lógica | `core/reproductor/mini_reproductor.cc` |
| Colocarla al pie del lateral | `chrome/browser/ui/views/tabs/vertical/vertical_tab_strip_bottom_container.cc` (parche 0008) |
| Iconos | `core/barra_lateral/iconos.cc` |

Usa la sesión multimedia de cada pestaña (`content::MediaSession`): su estado dice si suena, sus datos dan el título y sus acciones, qué botones enseñar. Se revisa cuando cambia el sonido de una pestaña (`OnTabAudioChanged`) o la pestaña activa, y cada segundo mientras se ve, para el título y la pausa.

## Cómo probarlo

En una pestaña, poner algo con sonido; cambiar a otra: sale el reproductor. Pausa, siguiente y el título deben funcionar. Probado el 2026-12-20 con un tono de prueba y `navigator.mediaSession` (título, artista, anterior y siguiente).
