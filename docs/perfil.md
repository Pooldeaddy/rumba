# Imagen de perfil

En Configuración → Tú y Rumba → «Personalizar perfil», debajo de los avatares, **«Usar una foto tuya…»** abre un diálogo para elegir una imagen del equipo (PNG, JPG, WebP, GIF o BMP, hasta 20 MB). Se recorta en cuadrado por el centro, se reduce a 256 px y pasa a ser la imagen del perfil: el botón de arriba, el menú, el selector de perfiles y el icono de la barra de tareas. Sale la primera de la lista de avatares, así que se puede cambiar por otro y volver a ella.

- La imagen se descodifica en un proceso aislado, no en el del navegador.
- Se guarda en la carpeta del perfil como la foto de la cuenta de Chromium (`Google Profile Picture.png`), con la marca `rumba:propia:…`. Por esa marca, Chromium no la borra aunque no haya cuenta, ni la cambia por la de una cuenta al iniciar sesión.

| Qué | Dónde |
| --- | --- |
| Botón | `chrome/browser/resources/settings/people_page/manage_profile.{html.ts,ts}` |
| Diálogo, descodificar, recortar y guardar | `HandleRumbaElegirFoto()` y siguientes en `chrome/browser/ui/webui/settings/settings_manage_profile_handler.cc` |
| Que no se borre ni se sustituya | `RumbaFotoPropia()` en `chrome/browser/profiles/gaia_info_update_service.cc` |
| Textos | `core/aspecto/textos.cc` |
