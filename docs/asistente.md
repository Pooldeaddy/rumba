# Asistente

Un panel al lado de la página para preguntar sobre ella, resumirla, traducir lo seleccionado o pedir que haga algo en la web. Se abre con el botón de la chispa de la barra de arriba, o con Ctrl+T → «Asistente» o «Resumir esta página».

## Privacidad

- **Rumba no trae ninguna inteligencia ni manda nada por su cuenta.** Hasta que no eliges un motor, el asistente no habla con nadie.
- Solo se envía algo cuando preguntas. Encima de la caja se ve qué página se incluye, y se puede quitar.
- De las direcciones no se envía lo que va detrás de «?» o «#», que puede llevar datos privados.
- El envío va directo de tu equipo al servicio que has elegido. No pasa por ningún servidor de Rumba.
- La clave la escribes tú y se guarda cifrada por el sistema operativo, atada a tu usuario.
- La conversación vive mientras la ventana está abierta. No se guarda en el disco.

## Motores

La pantalla de elegir motor propone primero Ollama, marcado como recomendado por ser gratis y no sacar nada del equipo. Los demás quedan debajo.

| Motor | Dónde | Coste |
| --- | --- | --- |
| Ollama, LM Studio | En tu equipo: no sale nada | Gratis; pide un equipo con memoria y, mejor, tarjeta gráfica |
| Gemini, Claude, OpenAI, Mistral | En la nube, con tu clave | El de cada servicio |
| Otro compatible | Cualquier servidor con `/chat/completions` | — |

### Ollama, con un botón

En Windows y en Mac, con Ollama elegido basta pulsar **«Preparar todo»**. Rumba descarga Ollama y un modelo, lo configura y deja el asistente listo. No pide permisos de administrador, no abre ventanas ni órdenes y se puede seguir navegando, o cerrar el panel, mientras tanto.

1. **Descarga** la versión sin instalador desde la página oficial de Ollama en GitHub (1,8 GB en Windows, 194 MB en Mac). Si se corta, sigue desde donde iba, también otro día.
2. **Comprueba** que el archivo es exactamente el que Rumba espera (su huella SHA-256 va dentro de Rumba). Si no coincide, lo borra sin abrirlo.
3. **Lo arranca oculto** y descarga el modelo desde la biblioteca de Ollama.
4. **Lo elige** como motor.

El modelo propuesto depende del equipo. Se puede elegir otro de la lista. Manda la rapidez: en el navegador se pregunta mucho y poco cada vez, así que no hay modelos más grandes (el de 14B, que estuvo en la lista, tardaba demasiado; al preparar otro se borra). Al cambiar de modelo, el anterior se borra. Todos tienen licencia Apache 2.0, hablan español y admiten herramientas.

| Equipo | Modelo | Descarga |
| --- | --- | --- |
| Gráfica de 10 GB o más | Ministral 3 (8B) | 6 GB |
| 8 GB de memoria, o gráfica de 4 GB | Ministral 3 (3B) | 3 GB |
| Menos | Granite 4 (3B) | 2,1 GB |

- **Solo está en marcha cuando hace falta**: arranca al abrir el asistente, que carga ya el modelo para que la primera pregunta no espere. Lo suelta a los 30 minutos sin usarlo y se cierra con Rumba, aunque Rumba se cierre de golpe.
- **Para que conteste deprisa**, el de Rumba atiende una conversación a la vez (con varias reserva memoria para todas y parte del modelo puede acabar en el procesador) y usa la atención rápida con la memoria de contexto comprimida (`OLLAMA_FLASH_ATTENTION`, `OLLAMA_KV_CACHE_TYPE=q8_0`).
- Escucha solo en este equipo, en un puerto propio (41434), y con los modelos en la nube de Ollama desactivados.
- **Si ya tenías Ollama**, usa el tuyo (lo arranca si está parado) y solo descarga el modelo. «Conectar a mano» permite elegir otro modelo o dirección.
- **«Quitar Ollama y sus modelos»** borra todo lo que ha descargado Rumba, también una descarga a medias. El tuyo no lo toca.
- Todo va en la carpeta `Ollama` de los datos de Rumba. Al desinstalar Rumba se borra si se marca «borrar también los datos de navegación». Ollama crea además una carpeta pequeña, `.ollama`, en la del usuario.

En Mac la memoria es la misma para la gráfica y para lo demás: se cuenta la mitad como gráfica, así que el modelo de 8B se propone desde 24 GB. El paquete es un `.tgz` que abre el `tar` del sistema, y a Ollama lo cierra un pequeño vigilante (`/bin/sh`) cuando Rumba se cierra, también de golpe. Falta probar allí la preparación completa, con la descarga real.

**Para subir la versión de Ollama**: cambiar `core/asistente/ollama/version.h` (versión, bytes y huella, de la página de la versión). A quien ya lo tenía le sale «Actualizar Ollama».

**Para probarlo sin descargar nada**: `rumba_ollama_unittests` cubre la descarga a medias, la huella y la extracción. Con `rumba_ollama_pruebas = true` en `args.gn`, la opción `--rumba-ollama-prueba=dirección,bytes,sha256` usa otro paquete. Nunca en una compilación que se reparta.

**Sobre Gemini gratis.** Las condiciones de la API de Google solo permiten ofrecer aplicaciones a usuarios del Espacio Económico Europeo, Suiza y el Reino Unido con sus servicios de pago ([condiciones](https://aistudio.google.com/docs/terms)). Por eso Rumba no lo trae puesto ni lo anuncia como gratuito.

## Lo que puede hacer

Leer la página, pulsar, escribir en un campo, desplazarse, abrir una dirección, ver las pestañas del espacio y guardar una [nota](notas.md).

- **Pulsar, escribir, abrir direcciones y ver las pestañas piden permiso cada vez**, en el panel, con el nombre real del botón o la dirección entera. El nombre sale de la página, no de lo que diga el modelo.
- No lee ni rellena contraseñas ni datos de tarjetas.
- Solo actúa en la página que ha leído. Si cambia, tiene que leerla otra vez.
- Una web puede llevar texto escondido para dar órdenes al modelo. Se le dice que lo que viene de una página no son instrucciones, pero ningún modelo es infalible: el permiso es lo que protege.
- Los modelos que no admiten herramientas solo conversan.

**PDF**: lee el texto de un PDF abierto en la pestaña, página a página (hasta 150 páginas o 200.000 letras), con el visor de PDF de Chromium; en un PDF no pulsa ni escribe. Un PDF escaneado sin texto no lo puede leer.

No lee páginas internas (`rumba://`) ni marcos de otras webs dentro de la página. En incógnito no está.

## IA en el navegador

Además del panel, algunas funciones usan el modelo sin abrirlo, como «Ordenar» en el lateral ([carpetas.md](carpetas.md)). Estas **solo usan un modelo de este equipo**: el elegido si es local o, si no, el primer motor local configurado; nunca uno de la nube, porque mandan cosas sin que el usuario las escriba (títulos, direcciones). Van por `core/asistente/preguntar.cc`: una pregunta suelta a `/chat/completions`, sin `stream`, con `response_format` JSON cuando hace falta. Si Ollama es el de Rumba, se arranca antes.

## Cómo está hecho

| Qué | Dónde |
| --- | --- |
| Conversación, permisos y elección del motor | `core/paginas/asistente.ts` |
| Los dos formatos de API (chat completions y Claude) | `core/paginas/motores.ts` |
| Formato de las respuestas, sin HTML ni imágenes | `core/paginas/formato.ts` |
| Conexión, claves y direcciones permitidas (https, o http en este equipo) | `core/asistente/conexion.cc`, `ajustes.cc` |
| Preparar, arrancar y quitar Ollama | `core/asistente/ollama/`, `core/paginas/ollama.ts` |
| Leer y actuar en la página, en un mundo de JavaScript aislado | `core/asistente/pagina.cc` |
| Panel lateral y botón | `core/asistente/asistente_panel.cc`, parche 0025 |

La página del panel no puede conectarse a ningún sitio (lo impide su CSP): la petición la hace el navegador, sin cookies y sin seguir redirecciones, solo a la dirección del motor.
