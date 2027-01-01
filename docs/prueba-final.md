# Prueba de conjunto

Lista para probar Rumba entero, con el instalador de distribución (`out\Release\mini_installer.exe`, compilado con `compilar-chromium.ps1 -Distribucion`). Cada punto dice qué hacer y qué tiene que pasar. Lo que falle, apúntalo con el número.

Antes de empezar: cierra Rumba si está abierto y ejecuta `mini_installer.exe` (instala encima de la versión que haya; los datos del perfil se quedan).

## 1. Instalación y arranque

1. El instalador enseña una ventana con el progreso («Instalando Rumba») mientras trabaja (entre 15 segundos y un minuto). Termina sin pedir permisos de administrador y entonces se abre Rumba, también al instalar encima de otra versión.
2. `rumba://settings/help` dice «Rumba 160.0.8195.1912 (Build oficial)»; las dos últimas cifras son la revisión de Rumba. Debajo, que está actualizado.
3. En el Administrador de tareas aparece «Actualizador de Rumba» como proceso de vez en cuando, y en «Aplicaciones instaladas» de Windows está «Rumba», de Codingvibe.

## 2. Bienvenida e importar (con un perfil nuevo)

Para verla: cierra Rumba y ábrelo una vez con `rumba.exe --user-data-dir=%TEMP%\rumba-nuevo`.

4. La bienvenida sale en español; elige buscador (DuckDuckGo marcado) y ofrece «Usar Rumba» como predeterminado.
5. Si Arc está instalado: «¿Vienes de Arc?» con el resumen. «Traer mis espacios» crea los espacios con sus pestañas, pines e historial.
6. Ctrl+T → «importar»: aparecen Arc, Chrome, Edge, Brave, Vivaldi, Opera, Firefox y Zen (los que estén instalados). Importar uno trae sus marcadores e historial. Con Zen (cerrado) vienen además sus espacios, esenciales, fijadas y carpetas.

## 3. Barra lateral, espacios y barra de comandos

7. El botón de arriba del lateral pasa por tres modos: desplegado, solo iconos y oculto del todo. Oculto, lleva el ratón al borde izquierdo: sale el lateral entero flotando sobre la web, y se va al apartar el ratón. Ctrl+Mayús+S lo oculta y lo devuelve como estaba. Cierra Rumba con el lateral oculto y ábrelo: sigue oculto.
7a. La web tiene las cuatro esquinas redondeadas y una línea fina alrededor algo más oscura que la ventana, también con la vista dividida y el panel del asistente abierto. Prueba con varias paletas.
7b. El logo de Rumba, a la izquierda del todo, abre el menú hacia la derecha: corto, con iconos y submenús. En «Espacios» salen los tuyos con su color y al pulsar uno vas a él. Ctrl+coma abre Configuración. Las flechas están encima de la esquina de la web. Arrastra un botón del lateral junto a las flechas y al revés: se queda donde lo sueltas, también al reabrir. Los botones de minimizar, maximizar y cerrar están centrados en la barra superior.
7c. La barra de direcciones está centrada respecto a la web en los tres modos del lateral y al estrechar la ventana.
7d. Abre una web lenta: un trazo corto va y viene por debajo de la dirección hasta que termina de cargar.
8. Crear un espacio con «+», cambiarle nombre y color (clic derecho en su punto), cambiar entre espacios: cada uno enseña solo sus pestañas.
9. Ctrl+T, o el «+» ancho del lateral, abre la barra de comandos: escribe una web, una búsqueda, el nombre de una pestaña abierta («Ir a la pestaña») y acciones («oscuro», «dividida», «exportar»…).
9a. En la barra de comandos, escribe algo, baja con la flecha a otra sugerencia y pulsa Intro: abre esa.
10. `rumba://history`, `rumba://downloads` y `rumba://extensions` se abren y la barra de direcciones los enseña como `rumba://`. Al escribir `rumba://set` sale `rumba://settings` entre las sugerencias.

10a. Clic derecho en un sitio vacío del lateral → «Nueva carpeta»: aparece con el nombre listo para escribir. Clic derecho en ella → «Nueva carpeta dentro». Un clic la cierra y la abre.
10b. Arrastra pestañas dentro y fuera de las carpetas, y unas carpetas dentro de otras. Para un momento sobre una carpeta cerrada: se abre.
10b2. Clic derecho en una pestaña → «Añadir a favoritos»: sube por encima de la línea. Navega a otra página dentro de ella y ciérrala con la ×: sigue ahí, apagada, y al pulsarla vuelve a su página. Ciérrala y reinicia Rumba: sigue apagada y en su página, no en la otra.
10b2a. Pasa el ratón por los favoritos: la × sale solo en los que están cargados. Recién abierta Rumba, en ninguno salvo el que se ve.
10b3. Arrastra una web por encima del nombre del espacio: pasa a pines. Arrastra un pin hacia abajo, hasta una carpeta: entra en ella.
10b3a. Añade a pines una web que esté dentro de una carpeta, con el menú y arrastrándola: sale arriba y sigue en su carpeta, en el mismo sitio. Al reiniciar Rumba siguen las dos.
10b3b. Al llevar una pestaña hacia los pines, toda la zona se ilumina, con un «+» donde va a caer. Si vuelves al espacio sin soltar, se apaga. El nombre del espacio no cambia. Los cuadros de los pines se distinguen del fondo con cualquier paleta, en claro y en oscuro.
10b3c. Los pines llenan siempre el ancho: con 1, 2, 3 y 4 no queda hueco, y con 5 se reparten en 3 y 2. Al anclar o quitar uno, los demás se recolocan con un rebote suave.
10b4. Arrastra la única pestaña de un espacio a pines, y otra hasta el borde de arriba de la ventana: las dos pasan a pines y el espacio sigue ahí con una pestaña nueva.
10b5. Coge una pestaña, sácala del lateral y, sin soltar, vuelve a entrar y suéltala: se queda en el espacio y Rumba no se cierra. Repítelo soltándola fuera: se queda en su propia ventana.
10c. Cierra Rumba y ábrelo: los favoritos y las carpetas siguen igual, también las vacías.
10c2. Apaga Rumba a lo bruto (Administrador de tareas → finalizar tarea) y ábrelo: vuelve todo sin preguntar.
10d. Configuración → Aspecto: cambia paleta e intensidad. La ventana cambia al momento, en claro y en oscuro.

10e. Clic derecho en el punto de un espacio: sale su menú, con el nombre, el color, «Sesión propia y enlaces…» y «Eliminar el espacio» (pregunta antes).

10f. Arrastra despacio los botones de arriba para ordenarlos: el que coges crece, los demás se apartan deslizándose y al soltar vuelve a su hueco con un rebote. No sale el menú de mantener pulsado ni se queda ninguno encima de otro. El de cambiar el modo del lateral, el de espacios y grupos y el de buscar pestañas están arriba, y el lateral ya no tiene su fila de botones.
10g. Configuración → Aspecto: quita «Barra de direcciones centrada en la web» y se centra en toda la ventana; pon «Botones con fondo y sombra» y los botones de arriba se ven en relieve, más al pasar el ratón.
10g bis. Configuración → Aspecto → «Barra de direcciones en el lateral»: pasa encima de los pines. Escribe algo: las sugerencias salen por encima de la web, más anchas que el lateral. Estrecha el lateral arrastrando su borde: la dirección encoge con él. Con Ctrl+Mayús+L (iconos y oculto) y con F11 vuelve arriba, y al desplegarlo baja otra vez.
10h. Con el lateral oculto, lleva el ratón al borde izquierdo: sale flotando, separado de los bordes, más bajo y redondeado por las cuatro esquinas. Entra en él y recorre sus pestañas: sigue abierto hasta que vas hacia la web.
10i. Clic derecho en el lateral, en una pestaña o en una carpeta: el menú baja desde arriba. El de una pestaña es corto y con iconos.
10j. Las carpetas son de colores y algo más altas; al abrirlas y cerrarlas se mueve la tapa. Clic derecho → «Color» cambia el de cada una, y se queda al cerrar Rumba.
10k. Importa los marcadores de Chrome o Edge (Configuración → Importar): aparece en el lateral una carpeta cerrada «Importado de …» con sus subcarpetas.
10l. Configuración → Tú y Rumba → Personalizar perfil → «Usar una foto tuya…»: elige una foto y pasa a ser la imagen del perfil arriba a la derecha. Sigue al cerrar y abrir Rumba.
10m. El «+» abre un cuadro más pequeño, con las webs que más usas y acciones con iconos. Escribe «you»: se completa en el cuadro con una web que ya hayas visitado e Intro la abre.
10n. Abre y cierra una carpeta con varias webs: lo de dentro aparece y se recoge deslizándose, sin saltos.
10o. Configuración → Al iniciar: con «Abrir la página Nueva pestaña», cierra Rumba con varias pestañas sueltas y ábrelo: los espacios, carpetas, favoritos y pines siguen; las sueltas están en «Pestañas archivadas» y estás en una pestaña nueva. Con «Abrir una página específica…» se abren esas páginas. Con «Continuar por donde lo dejaste» vuelve todo como estaba.
10p. Configuración, el gestor de contraseñas, el historial y las descargas usan los colores de Rumba (violeta si no has elegido otro) y esquinas redondeadas.
10q. Clic derecho en una pestaña del lateral: sale su menú y Rumba no se cierra. «Copiar el enlace» copia su dirección.

## 3 bis. Archivo, notas, sesiones y enlaces

A0. **Biblioteca**: el botón de los libros, abajo a la izquierda, la abre en Inicio; otro clic desde otra pestaña vuelve a ella. Menú arriba; ensancha y estrecha la ventana: todo se recoloca sin cortarse.
A0b. En Inicio, escribe «llamar a Ana mañana a las 5» en «Recuérdame…»: sale en «Más adelante» y con un punto en el día.
A0c. «Buscar en todo»: escribe parte de una nota o de una pestaña archivada y sale; Esc vuelve a donde estabas.
A1. Clic derecho en ese botón → «Archivar las demás pestañas del espacio», menos los favoritos. En Biblioteca → Archivo, un clic en una pestaña la recupera en su espacio.
A2. En Archivo, «Archivar las pestañas que no uses» está en «Al día». Mañana, las que no hayas tocado estarán allí.
A3. Ctrl+T → «Notas»: crea una, cierra Rumba y ábrelo: sigue ahí. «Guardar como archivo» la baja.
A4. Biblioteca → Ajustes → «Sesión separada por espacio»: enciende la sesión propia de un espacio y entra con **otra cuenta** de una web que ya uses (correo, redes). Las dos cuentas quedan abiertas a la vez, cada una en su espacio, también al cerrar y abrir Rumba.
A5. En la misma página, añade una regla (por ejemplo `github.com` → Trabajo) y abre un enlace a esa web desde otro espacio en pestaña nueva: va a su espacio.
A6. Con Rumba como navegador predeterminado y abierto, pulsa un enlace del correo: se abre en una ventana pequeña. «Abrir en…» la pasa al espacio.

## 3 ter. Asistente

A7. El botón de la chispa abre el panel. La primera vez pide elegir motor; la clave la escribes tú.
A7b. Con Ollama elegido, «Preparar todo»: descarga, prepara y queda listo para preguntar sin abrir ninguna ventana (varios GB; enseña cuánto antes de empezar). Prueba a cerrar el panel a mitad y volver a abrirlo.
A8. En un artículo, Ctrl+T → «Resumir esta página»: abre el panel y lo resume.
A9. Pídele que pulse un botón o escriba en un buscador: enseña qué va a hacer y espera tu permiso. Con «No» no hace nada.
A10. En una ventana de incógnito no está ni la chispa ni el botón de la Biblioteca.

## 3 quater. Sincronización (con el relevo ya en el VPS)

S1. En un equipo: Biblioteca → Ajustes → Sincronización → «Empezar en este dispositivo». «Ver el código» lo enseña.
S2. En otro equipo (o en otro perfil): «Unirme» con ese código. En unos segundos pone «Sincronizada con 1 dispositivo» y aparecen los espacios, carpetas (con su color), favoritos y pines del primero. Su «Personal» se junta con el del otro: no sale repetido.
S3. Crea, renombra y borra un marcador en uno: en el otro pasa lo mismo en unos segundos. Igual con una contraseña guardada.
S4. Cambia «Botones con fondo y sombra» en uno: cambia en el otro.
S5. Instala una extensión de la tienda en uno: en el otro sale en «Extensiones de tus otros dispositivos» con su botón «Instalar».
S6. Apaga el wifi de uno, cambia cosas en los dos y vuelve a encenderlo: se juntan sin perder nada (en la misma cosa, gana el último cambio).
S7. «Dejar de sincronizar» en uno: lo que ya tiene se queda y deja de recibir cambios.
S8. «Ver el código» enseña también un QR. En «Tus dispositivos» salen los dos; el otro, con «Conectado ahora».
S9. «Cambiar el nombre» en uno: el otro lo ve con el nombre nuevo.
S10. «Quitar» el otro desde uno: desaparece de la lista y el quitado vuelve a «Empezar / Unirme» él solo. Si se une otra vez con el código, entra sin problema.

## 4. Actualizaciones

11. Ctrl+T → «Recibir las versiones beta de Rumba»: abre «Información de Rumba». «Volver a las versiones estables» también.
11z. Con una versión más nueva publicada y Rumba abierta, en una instalación normal y en una para todo el equipo: «Información de Rumba» la descarga y pide reiniciar. Al reiniciar, dice la nueva, y en la carpeta `Application` ya no queda `new_rumba.exe`. Lo mismo si se actualizó sola antes de abrir esa página: pide reiniciar, no dice que está al día. (Para todo el equipo, a partir de la 1912: de la 1911 a la 1912 hay un paso a mano, en `actualizaciones.md`.)

## 5. Vista dividida, vista previa y modo oscuro

11a. Arrastra una pestaña del lateral sobre la web: se ve al momento dónde quedará (izquierda, derecha o abajo) y la pestaña va junto al puntero. Suelta: se divide. Repítelo volviendo al lateral sin soltar, y con Esc: todo queda como estaba.
11b. Lo mismo con un favorito delante: la que sueltas entra con él, por encima de la línea.
12. Ctrl+Alt+N: vista dividida con una pestaña nueva. Desde Ctrl+T: «Vista dividida con la pestaña siguiente», «Intercambiar los lados», «Separar».
12a. Con una vista dividida delante, arrastra otra pestaña sobre la web: entra como tercera (tres columnas). Otra más: cuatro en rejilla de 2×2. Con cuatro ya no entra ninguna.
12b. Con tres o cuatro: mueve los separadores, clic derecho en otra pestaña → «Añadir a la vista dividida», «Intercambiar los lados» (les da la vuelta) y cierra una: las demás siguen divididas. En el lateral se ven en filas de dos.
13. Mayús+clic en un enlace, o clic derecho en él → «Vista previa del enlace»: ventana flotante; Ctrl+W la cierra y «Abrir en…» la pasa al espacio.
14. La luna de arriba oscurece la web actual al momento y se acuerda al volver.

## 6. Escudos

15. En elpais.com o as.com el escudo está relleno y en coral, con un número abajo a la derecha (lo bloqueado). Al pasar el ratón: «Escudos activados en esta web: N bloqueos…».
16. No se ven recuadros vacíos donde iban los anuncios.
17. Clic en el escudo: se recarga sin escudos (escudo tachado, sin número, salen los anuncios). Otro clic los vuelve a poner.
18. `http://peligrosa.rumba.invalid/` enseña «Rumba ha parado esta web». «Volver a un sitio seguro» vuelve atrás; «Entrar de todos modos» intenta abrirla (no existe, así que da error de dirección: es lo esperado).
19. `rumba://settings/content/ads` se llama «Escudos (anuncios y rastreadores)» y habla de los escudos de Rumba.
20. En Configuración, la primera sección es «Tú y Rumba» y no hay página «IA».

20a. Clic derecho en el escudo: «Quitar los escudos en esta web» la añade a «Webs sin escudos»; «Quitarlos solo hasta cerrar Rumba» dura hasta cerrar. En Configuración → Privacidad y seguridad → Escudos se pueden añadir y borrar webs.

20b. `rumba://credits`: están «EasyList and EasyPrivacy», «Phishing.Database» y «CERT Polska warning list», cada una con su licencia.

## 7. Vídeo

21. Una web de vídeo en MP4/H.264 que antes no iba (la que fallaba, o cualquier vídeo de una web de noticias) se reproduce con sonido.
22. `rumba://components`: «Widevine Content Decryption Module» aparece con versión al cabo de unos minutos (lo descarga el actualizador de componentes). Después, Netflix, Disney+ o Spotify web reproducen; puede que en calidad baja hasta tener la firma VMP de castLabs.

## 8. Datos

23. Ctrl+T → «Exportar mis espacios a un archivo» guarda un `.json`; «Importar espacios de un archivo» con ese archivo no duplica nada.
24. Las extensiones de la Chrome Web Store se instalan y funcionan (prueba la de tu gestor de contraseñas).

## 9. Memoria y rendimiento

25. Con 20 o 30 pestañas abiertas, Rumba va fluido. `rumba://settings/performance` tiene el ahorro de memoria activado.
26. Vídeo a pantalla completa en YouTube sin tirones (aceleración por hardware: `rumba://gpu` dice «Hardware accelerated» en casi todo).

## 9 bis. Lo nuevo de diciembre

Las de IA necesitan una IA en este equipo (Ollama, preparado desde el asistente).

27a. **Barra de comandos**: `2+2*3` da 8 (Intro lo copia); `5 km en millas`; una palabra de una nota la encuentra («· Nota»).
27b. **Avisos de cookies**: en una web de noticias con aviso, desaparece solo sin aceptar nada. Biblioteca → Ajustes → Escudos cuenta «Avisos de cookies rechazados».
27c. **Mini reproductor**: con un vídeo o música sonando, cambia de pestaña: abajo en el lateral sale el reproductor con pausa y «volver a la pestaña».
27d. **Ordenar con IA**: en el lateral, «Ordenar» reparte las pestañas del día en carpetas; «Deshacer» lo deja como estaba.
27e. **Paneles web**: Ctrl+T → «Añadir esta web como panel del lateral». Su icono, abajo en el lateral, abre la web en un panel sobre la página; otro clic lo cierra.
27e2. **WhatsApp y Telegram**: clic derecho en el lateral → «Paneles web» → «WhatsApp»: se añade y se abre. Entra con tu móvil y activa los avisos cuando los pida. Cierra el panel y que te escriban: sale el número en el icono y el aviso de Windows; al pulsarlo se abre el panel. Prueba una nota de voz y adjuntar una foto.
27e3. Arrastra el borde derecho del panel: cambia el ancho y se recuerda. Con el lateral en iconos (Ctrl+Mayús+L), los paneles siguen al pie.
27f. **Captura con notas**: Ctrl+T → «Captura con notas»: marcar con lápiz, recuadro, flecha y texto, recortar, copiar o guardar en notas.
27g. **Modo concentración**: Ctrl+T → «Concentrarme 25 minutos»: una píldora con el tiempo; las webs que distraen enseñan «Estás concentrado».
27h. **Asistente y PDF**: abre un PDF y pídele al asistente que lo resuma.
27i. **Leer en voz alta**: Ctrl+T → «Leer en voz alta»: lee la página (o lo seleccionado) con las voces de Windows; pausa y ✕ en la píldora de abajo.
27j. **Renombrar descargas**: descarga un archivo con nombre genérico (`document.pdf`, `IMG_1234.jpg`): arriba a la derecha pregunta si le cambia el nombre.
27k. **Vistazo**: con el ratón sobre un enlace, pulsa **Mayúsculas** (sola): sale una tarjeta con el título y un resumen. Es Mayúsculas y no Alt porque Alt abre el menú de la ventana en Windows.
27l. **Recordar**: Ctrl+T y escribe algo como «esa receta de arroz de la otra semana»: la fila «Buscar en mi historial con IA» lleva a Biblioteca → Recordar con lo encontrado.
27m. **Enviar pestaña**: con la sincronización entre dos equipos, Ctrl+T → «Enviar esta pestaña a mis otros dispositivos»: se abre en el otro con el aviso «Pestaña enviada desde…».
27n. **Atajos de teclado**: Biblioteca → Ajustes → Atajos de teclado: pon Ctrl+Alt+J a «Duplicar esta pestaña» y pruébalo en una web.
27o. **Idiomas**: en Configuración → Idiomas, pon Rumba en portugués o francés y reinicia: la barra de comandos, el lateral, la Biblioteca y la bienvenida salen en ese idioma.
27p. **Teclado en el lateral**: Ctrl+T → «Ir al lateral con el teclado»; flechas, Tab e Intro para moverse; Esc para volver.

## 9 ter. Productividad (tanda de Navidad)

27q. **Recordatorios**: Ctrl+T → «recuérdame probar Rumba en 2 minutos» → Intro. A los 2 minutos sale la notificación de Windows con «Posponer 10 min» y «Hecho». Clic derecho en una pestaña → «Recuérdamela…» → «Dentro de una hora»: se cierra y abajo sale «Te la recuerdo…» con «Deshacer».
27r. **Calendario**: Biblioteca → Calendario. Pulsa «Tus calendarios» y pega la dirección secreta iCal de tu Google Calendar u Outlook: salen tus citas en el mes. Desde 15 minutos antes de una reunión con Meet, Teams o Zoom, abajo en el lateral sale su tarjeta con «Unirse».
27s. **Notas con casillas**: en una nota, escribe `[] ` al empezar la línea: se vuelve casilla; Ctrl+Intro la marca. En una web, Ctrl+T → «Nota de esta web»: la nota queda unida a esa web y su tarjeta sale en el lateral mientras estás en ella.
27t. **Avisos sin leer**: añade a pines Gmail u Outlook: con correo sin leer, su casilla lleva la píldora con el número.
27u. **Espacio con candado**: Ctrl+T → «Candado en este espacio»; luego «Bloquear ahora»: la web y las pestañas se tapan. «Desbloquear con Windows Hello» pide cara, huella o PIN y vuelve todo.
27v. **Buscar en webs con Tab**: en la dirección escribe `rae`, Tab, `rumba`, Intro: abre la definición en la RAE. Prueba también `wikipedia`, `amazon`, `boe`, `idealista`, `youtube`, `github` y `reddit`.
27w. **Nueva ventana**: el menú principal (logo de Rumba) tiene «Nueva ventana» y abre una ventana vacía.
27x. **Lateral flotante**: oculta el lateral y lleva el ratón al borde: sale del mismo tamaño desde el principio, sin crecer, con todo el alto y las esquinas bien redondeadas. Se ve la web de detrás desenfocada, como en el menú del clic derecho, también al sacarlo con el botón o con Ctrl+Mayús+S.
27y. **Barra superior por zonas**: arrastra un botón (por ejemplo, recargar) a la derecha de la barra de direcciones: mientras arrastras se ven las cinco zonas; al soltar queda pegado a la dirección. Llévalo también al borde derecho. Nunca quedan dos botones montados, y al soltarlo el botón no se queda resaltado.
27z. **Sincronización**: con dos equipos unidos, una nota o un recordatorio nuevos en uno aparecen en el otro.
28a. **Ocultar botones**: clic derecho en el botón de grupos o en el de buscar pestañas → «Ocultar este botón»: desaparece al momento. Vuelve en Configuración → Aspecto. Con el de buscar oculto, Ctrl+Mayús+A sigue funcionando.
28b. **Personalizar la barra** (Windows y Mac): clic derecho en un hueco de la barra superior → «Personalizar la barra…»: sale un panel con un interruptor por botón. Apaga «Escudos» y «Recargar» y enciende «Descargas» e «Imprimir»: cambian al momento, sin cerrarse el panel. Un clic fuera lo cierra. Reinicia Rumba: siguen igual.
28c. **Menús de cristal**: clic derecho en la barra superior y en un hueco del lateral: los dos llevan iconos y dejan ver, desenfocado, lo de detrás. En el primero, prueba Mover y Tamaño con las flechas del teclado.
28d. **Cristal**: el lateral, la barra superior y los menús se ven igual: lo de detrás, desenfocado. Pruébalo con una web de colores detrás del lateral en iconos (al pasar el ratón) y oculto (al llevarlo al borde), y con otra ventana detrás de Rumba. En Configuración → Aspecto ya no se elige material ni transparencia.
28e. **Carpetas con el lateral en iconos**: Ctrl+Mayús+L: las carpetas siguen ahí con su icono. Un clic las abre y salen los iconos de sus webs sobre un fondo de su color; otro las cierra. Arrastra una pestaña dentro y fuera de una carpeta, y una carpeta entera.
28f. **Barra de direcciones**: en una web, el icono de la izquierda no lleva círculo; en Configuración sale «Rumba» y una raya, sin pastilla. Al pasar el ratón se marcan.
28g. **Segunda fila en Mac**: con el lateral desplegado, los iconos van debajo del semáforo. Arrastra uno de esa fila a la zona de las flechas y de vuelta; arrastra la ventana desde un hueco de la fila; entra y sal de pantalla completa: todo vuelve a su sitio. En Configuración › Aspecto, «Iconos debajo del semáforo» los sube y los baja al momento.
28h. **Dirección en el lateral** (Windows y Mac): queda separada de lo de arriba. En la sincronización, «Copiar» dice «Copiado» un momento.
28i. **Panel de «»»** (Windows y Mac): arrastrar una fila arriba y abajo la cambia de sitio; arrastrarla a la barra (sobre el lateral, junto a la dirección, a la derecha) la saca, y el panel sigue abierto. Un botón de la barra soltado sobre «»» se guarda dentro. Un clic en una fila abre lo suyo.
28j. **Cambiar el nombre de una pestaña** (Windows y Mac): doble clic en una del día y en una de una carpeta, escribe y pulsa Intro; Esc no cambia nada. En un pin, clic derecho → «Cambiar el nombre» abre un cuadro al lado. Navega a otra página y reinicia Rumba: siguen con su nombre. «Volver al nombre de la web» lo quita. Con dos equipos unidos (los dos en la 1913), el nombre llega al otro.
28k. **«Recuérdamela…»** vuelve a salir en el menú de una pestaña.
28l. **Extensiones sueltas** (Windows y Mac): con dos o más extensiones fijadas, arrastra una a otra zona de la barra: las demás y el botón de las extensiones se quedan donde estaban. Llévala también a «»» y sácala. Un clic abre su ventana debajo de ella. Reinicia Rumba: siguen en su sitio.
28m. **Ocultar el botón de extensiones**: clic derecho en él → «Ocultar este botón»: se va y las fijadas se quedan. Vuelve en Configuración → Aspecto. Fija otra desde `rumba://extensions` → Detalles: sale junto a donde estaba el botón.
28n. **Escribir en un panel**: abre WhatsApp en el lateral, entra en un chat y escribe en «Escribe un mensaje». Con el panel abierto, escribe también en la página y en la barra de direcciones.
28o. **Minimizar un panel**: el botón de la raya (o un clic en su icono) lo guarda con un punto en el icono; al abrirlo sigue igual, sin cargar de nuevo. La ✕ lo descarga del todo.
28p. **Descargas en la Biblioteca**: Ctrl+J abre Biblioteca → Descargas. Descarga algo grande: sale arriba con su avance; páusalo y síguelo. Baja por el histórico, filtra por tipo y abre una carpeta.
28q. **Configuración nueva** (Windows y Mac): recorre los ocho apartados de la barra de arriba. En Aspecto, la ventana de muestra cambia con los ajustes. Busca «zoom» y «cookies». Entra en Privacidad → «Todos los permisos y cada web» y vuelve. Prueba con otra paleta, en oscuro y con la ventana estrecha.
28r. **Extensiones**: `rumba://extensions` lleva la misma barra; enciende y apaga una, entra en «Detalles» y en «Combinaciones de teclas», y vuelve.
28s. **Un enlace con Rumba cerrada** (Windows y Mac, con Rumba de navegador predeterminado): cierra Rumba y pulsa un enlace en el correo o en un chat. Se abre Rumba con lo que había y ese enlace delante. Repite con Configuración → Navegación → Al iniciar → «Abrir la página Nueva pestaña»: sale el enlace, y no una pestaña nueva.
28t. **Leídos en un panel** (Windows y Mac): con un mensaje de WhatsApp sin leer, abre su panel y entra en el chat: se va su burbuja y el número del icono.
28u. **Favoritos y pines**: el menú de una pestaña dice «Añadir a favoritos» (con estrella: va a la zona de arriba de la línea) y «Añadir a pines» (con chincheta: va a los iconos grandes). Cambia el nombre de un favorito dentro de una carpeta con doble clic.
28v. **Copias de los espacios**: Ctrl+T → «Recuperar espacios de una copia»: se abre la carpeta con las copias, con su fecha. Elige una: completa lo que falte y no quita nada.
28w. **Sincronización sin pérdidas**: con dos equipos en la 1914, une los dos: se suman los espacios de ambos. Pasados dos minutos, quita un favorito en uno: se va del otro. Cierra Rumba en uno: el otro no pierde nada.
28x. **Icono de Rumba** (Mac): Configuración → Aspecto → «Icono de Rumba en el Dock»: prueba los cuatro. Con «Automático», cambia macOS entre claro y oscuro.
28y. **Cada icono de arriba, por separado** (Windows y Mac): con descargas, historial e incógnito en la barra, arrastra solo uno a otra zona: los otros no se mueven. Mételo en «»» y sácalo. Cierra y abre Rumba: siguen donde los dejaste. Baja un archivo: el aviso sale de su botón, esté donde esté.
28z. **Icono en Windows**, con el instalador nuevo: Configuración de Windows → Aplicaciones predeterminadas → Rumba: las webs y los PDF salen con la ola, no con el logo azul de Chromium. Windows guarda los iconos: si sigue el viejo, cierra la sesión y vuelve a entrar.
28aa. **[Novedades](novedades.md)**, al actualizar desde la 1914 con el instalador nuevo: a los tres segundos sale la ventanita abajo a la derecha, con la versión 1915, y la pestaña «Novedades de Rumba» detrás. «Ver todo» la abre. Al cerrar y abrir Rumba no vuelve a salir. En un perfil nuevo no sale.
28ab. **Sincronización de la 1916**, con todos los equipos en ella: crea una carpeta en uno y, a la vez, quita una web del mismo espacio en el otro: quedan los dos cambios. Apaga uno, cambia cosas en los dos y enciéndelo: se juntan. Une un equipo nuevo: a los pocos segundos tiene los mismos colores, botones (en su sitio), paneles, atajos y buscadores.
28ac. **Soltar en una carpeta**: arrastra una pestaña encima de una carpeta cerrada: se ilumina y entra. Igual con un enlace de una página.
28ad. **Carpetas nuevas**: por cualquier vía, el nombre sale marcado para escribir encima.
28ae. **Sin barra de marcadores**: Ctrl+Mayús+B no hace nada; la estrella y Ctrl+D añaden al lateral y quitan.
28af. **Exportar favoritos**: Biblioteca → Ajustes → «Tus favoritos y espacios»: el HTML se importa en otro navegador con sus carpetas.
28ag. **La web principal, primero**: escribe el principio de una que uses mucho: sale la primera, con su portada. Con la dirección entera y Tab, se busca dentro de ella.
28ah. **Un solo clic en un panel web** (Mac): abre WhatsApp en su panel, con otra parte de Rumba activa, y pulsa un botón suyo: responde a la primera. Escribe un mensaje, pulsa en la página de detrás, escribe allí y vuelve al panel: cada letra va donde has pulsado. El borde derecho cambia el ancho.
28ai. **La configuración viaja**: cambia en un equipo el color, los botones de arriba y su orden: en el otro quedan igual en unos segundos.
28aj. **Renombrar un favorito**: con otra página abierta, dale a «Cambiar nombre» y escribe un nombre con espacios: no se abre la web ni se pierde el foco. Igual con una carpeta.
28ak. **Favoritos con la misma dirección**, con todos los equipos en la 1918: ten tres con nombres distintos, quita el primero en un equipo y cambia el nombre del último en el otro: cada uno conserva el suyo, también al reabrir.
28al. **Menús de WhatsApp en su panel**: con la ventana baja, clic derecho en el último mensaje de un chat: el menú sale entero y, si no cabe, se desplaza.
28am. **Espacios repetidos**, con todos los equipos en la 1918: los que tuvieran el mismo nombre y color quedan en uno, con los favoritos de los dos y las pestañas que hubiera abiertas. Con dos ventanas que tengan ese espacio, ninguna se cierra.
28an. **Nombres de favoritos**, con todos los equipos en la 1918: cambia el nombre de varios con el otro equipo abierto y luego con él cerrado. Al abrirlo llegan todos, y en el primero no vuelven los de antes. Pruébalo también con un pin de arriba y con dos ventanas. Si algo no llega, «Mostrar el registro» en los dos.
28ao. **Ventana cerrada, en Mac** (desde la 1919): con favoritos, carpetas, pines y alguna pestaña suelta, cierra la ventana sin salir de Rumba y pulsa su icono en el Dock. Vuelve todo al momento, sin pasar por una ventana en blanco. Repítelo abriendo un enlace desde otra aplicación: sale el enlace junto a lo demás, sin un segundo «Personal».

28ap. **Un favorito no cambia de página** (desde la 1921): en una web de una carpeta, pulsa enlaces a otra web y a la misma, escribe una dirección y pulsa «atrás». Todo se abre abajo, en una pestaña nueva, y el favorito sigue en su página. Con uno que pida entrar en la cuenta, entra: se hace dentro del favorito. Repítelo con un pin.

28aq. **Cerrar un favorito** (desde la 1922): abre YouTube desde un favorito y ciérralo con la ×. Se apaga y pasas a la última pestaña usada; sin ninguna abajo, a una nueva.
28ar. **Ir a un favorito desde la barra**: escribe «youtube» en la barra de comandos y en la de direcciones teniéndolo en una carpeta cerrada. Vas al favorito y se ve debajo de la carpeta.
28as. **Ventana nueva** (Ctrl+N): sale con los mismos espacios, carpetas y pines. Crea una carpeta, renombra un espacio y quita un favorito en una: pasa a la otra. Arrastra una pestaña fijada de una ventana a otra. Cierra y abre Rumba con las dos: no hay nada repetido, ni aquí ni en otro equipo sincronizado.
28at. **Carpetas cerradas**: deja varias abiertas, cierra Rumba y ábrela: salen cerradas.
28au. **Importar**: importa de Chrome y de Firefox con Rumba recién instalada. Dice cuánto ha venido, está en el panel lateral y no sale la barra de marcadores.
28av. **YouTube como favorito**: pulsa un vídeo y busca algo en su caja. Las dos cosas se abren en una pestaña nueva y el favorito sigue en la portada. En una pestaña normal, todo como siempre.
28aw. **Nombre propio** (desde la 1922): cambia el nombre de un favorito. Abierto, se ve el tuyo y al lado, más suave, el de la web; cerrado, solo el tuyo. Cierra y abre Rumba: sigue. Importa marcadores con nombre cambiado y ábrelos: lo conservan.
28ax. **Iconos**: abre varios favoritos, cierra Rumba y ábrela. Los que están sin cargar tienen su icono.
28ay. **Solo favoritos**: deja solo favoritos, sin pestañas abajo, cierra Rumba y ábrela: abre con normalidad.
28az. **Otro gestor de contraseñas**: apaga «Preguntar si quiero guardar contraseñas» y pulsa la casilla del correo en una web donde ya lo hayas escrito. No sale ningún recuadro de Rumba. Enciéndelo: vuelven las sugerencias y las contraseñas guardadas.
28ba. **Pantalla completa en Mac**: entra y sale varias veces con el botón verde, con el lateral desplegado y oculto. Se ve como en ventana (misma barra, colores y web redondeada), y Rumba no se cierra al salir. Con la dirección en el lateral, escribe en ella y abre una web; luego oculta y muestra el lateral y repite. Con un vídeo, lo mismo.
28bb. **Ctrl+clic**: en YouTube, un buscador y una tienda, Ctrl+clic en un enlace lo abre detrás y la página no se mueve, también desde un favorito. En una lista en la que Ctrl marca varios (archivos, correos), sigue marcando.

## 10. Desinstalar (opcional, al final)

27. Desde «Aplicaciones instaladas» de Windows: se quita Rumba y el actualizador, sin dejar accesos directos.
