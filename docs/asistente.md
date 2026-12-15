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

**Sobre Gemini gratis.** Las condiciones de la API de Google solo permiten ofrecer aplicaciones a usuarios del Espacio Económico Europeo, Suiza y el Reino Unido con sus servicios de pago ([condiciones](https://aistudio.google.com/docs/terms)). Por eso Rumba no lo trae puesto ni lo anuncia como gratuito.

## Lo que puede hacer

Leer la página, pulsar, escribir en un campo, desplazarse, abrir una dirección, ver las pestañas del espacio y guardar una [nota](notas.md).

- **Pulsar, escribir, abrir direcciones y ver las pestañas piden permiso cada vez**, en el panel, con el nombre real del botón o la dirección entera. El nombre sale de la página, no de lo que diga el modelo.
- No lee ni rellena contraseñas ni datos de tarjetas.
- Solo actúa en la página que ha leído. Si cambia, tiene que leerla otra vez.
- Una web puede llevar texto escondido para dar órdenes al modelo. Se le dice que lo que viene de una página no son instrucciones, pero ningún modelo es infalible: el permiso es lo que protege.
- Los modelos que no admiten herramientas solo conversan.

No lee páginas internas (`rumba://`), PDF ni marcos de otras webs dentro de la página. En incógnito no está.

## Cómo está hecho

| Qué | Dónde |
| --- | --- |
| Conversación, permisos y elección del motor | `core/paginas/asistente.ts` |
| Los dos formatos de API (chat completions y Claude) | `core/paginas/motores.ts` |
| Formato de las respuestas, sin HTML ni imágenes | `core/paginas/formato.ts` |
| Conexión, claves y direcciones permitidas (https, o http en este equipo) | `core/asistente/conexion.cc`, `ajustes.cc` |
| Leer y actuar en la página, en un mundo de JavaScript aislado | `core/asistente/pagina.cc` |
| Panel lateral y botón | `core/asistente/asistente_panel.cc`, parche 0025 |

La página del panel no puede conectarse a ningún sitio (lo impide su CSP): la petición la hace el navegador, sin cookies y sin seguir redirecciones, solo a la dirección del motor.
