# Seguir Rumba en un Mac

Nota para quien siga el trabajo en el Mac, persona o Claude. Puesta al día el 2026-12-22: Windows está terminado y en Mac **la versión de desarrollo compila y funciona** (macOS 27.2, Xcode 27.3, M4 con 16 GB: unas 2 horas y cuarto la primera vez). Las 11 pruebas automáticas pasan.

- Cómo se trabaja: [CLAUDE.md](../CLAUDE.md), que vale también para Mac. Aquí `core/` lo copia `scripts/mac/sincronizar-core.sh` (lo llaman los demás scripts).
- Cómo se compila: [compilar-chromium-mac.md](compilar-chromium-mac.md).
- Qué hace cada función: `docs/<función>.md`. Qué se prueba a mano: [prueba-final.md](prueba-final.md) (donde dice Ctrl, ⌘).

## Para empezar

Con Xcode instalado y abierto una vez (sección 2 de la guía):

```bash
git clone https://github.com/Pooldeaddy/rumba.git ~/RUMBA
cd ~/RUMBA
scripts/mac/configurar-entorno.sh     # comprueba el equipo y descarga depot_tools
scripts/mac/descargar-chromium.sh     # unos 100 GB, de 1 a 3 horas
scripts/mac/aplicar-parches.sh
scripts/mac/compilar-chromium.sh      # out/Default
```

`claves/` no está en git ni hace falta: solo se usa para publicar.

Al corregir algo en `chromium/src`, márcalo con `// Rumba: ...` y expórtalo con `python3 scripts/desarrollo/exportar_parches.py`. Los cambios tienen que seguir compilando en Windows: usa `BUILDFLAG(IS_MAC)`, y `is_mac` en los `BUILD.gn`.

## Qué queda para Mac

En este orden:

1. **Hecho: compila.** Hace falta el componente Metal de Xcode: `xcodebuild -downloadComponent MetalToolchain` (839 MB).
2. **Que se use bien como aplicación de Mac.** Hechos los botones de la ventana, la barra de comandos y el lateral desde la barra de menús (menú Visualización). En Mac los atajos llegan a `BrowserNativeWidgetMac::ExecuteCommand`, no a `BrowserView::AcceleratorPressed`, y el menú pregunta antes a `ValidateUserInterfaceItem`: un comando propio sin acción registrada (`chrome_action_id.h`) sale desactivado, y su atajo no hace nada, si no se admite ahí. Falta probar a mano, con el teclado:
   - los botones de la ventana (cerrar, minimizar, pantalla completa) a la izquierda, sin pisar el logo ni los botones de la barra superior, también con el lateral oculto, en iconos y flotante;
   - los atajos con ⌘: ⌘T abre la barra de comandos, ⌘⇧S oculta el lateral y ⌘, abre la configuración (esta última ya está en la barra de menús: que no se ejecute dos veces);
   - la barra de menús del sistema: textos con la marca y las acciones de Rumba;
   - clic derecho en el hueco vacío del lateral: en Windows va por el marco de la ventana, y en Mac necesita su propio enganche.
3. **Hecho: listas de los escudos dentro de `Rumba.app`** (`en_el_paquete`, en `core/escudos/BUILD.gn`).
4. **Hecho: teclas de Mac en los textos** (`teclas()`, en `core/paginas/comun.ts`).
5. **Hecho: `Assets.car`** (el icono) y el `.dmg` sin firmar. Falta instalarlo en `/Applications` y usarlo a diario. El actualizador ya se instala y se registra solo (le faltaban las claves `KS…` de `Info.plist`; sin ellas daba el error 9). «Información de Rumba» da ahora `-1003`, que es que el servidor de actualizaciones aún no existe (`docs/actualizaciones.md`). Para quitarlo de un Mac de pruebas: `RumbaUpdater --uninstall`, con el de `~/Library/Application Support/Codingvibe/RumbaUpdater/<versión>/`. El `.dmg` firmado y notarizado está hecho (22 de diciembre de 2026). La firma y la notarización van al final y necesitan la cuenta de Apple.

## El `.dmg`, por revisar (apuntado el 25 de diciembre de 2026)

- [x] **Sale con un icono blanco en vez del de Rumba** (26 de diciembre de 2026). Eran dos fallos. El de la app: `actool` no entiende `<clipPath>`, y `esfera.svg` lo usaba, así que en macOS 26 y posteriores `Assets.car` llevaba el icono sin la ola; ahora son trazos sencillos. El del disco: `_package_dmg` le pasa ya `app.icns` a `pkg-dmg`. Para ver el icono que da macOS, pídeselo a `NSWorkspace.icon(forFile:)`; que `Assets.car` vaya dentro no basta. Lo que se había apuntado: Causa vista en el código, sin probar en Mac: en `chrome/installer/mac/signing/pipeline.py`, `_package_dmg` solo pasa `--icon` a `pkg-dmg` si es el Chrome oficial (`is_chrome_branded()`), y la rama de Rumba no lo hace.
  - **Al pasar de la 1914 a la 1915 seguía en blanco**, aunque la 1915 lleva el icono bueno. macOS guarda el icono de cada app, uno por tamaño, y solo lo vuelve a leer si cambia la fecha de la carpeta `Rumba.app`, que era la misma en todas las versiones. Por eso podía verse bien pequeño, en la lista de Aplicaciones, y en blanco grande, en Dock+. `empaquetar.sh` le pone ya la fecha del día (`fechar`), y se corrige solo al actualizar a la 1916. En un Mac que siga en blanco: `touch /Applications/Rumba.app`.
  - Arreglo propuesto: añadir en esa rama `--icon` con `chrome/app/theme/chromium/mac/app.icns`, copiado antes a `Rumba Packaging` (lista `copies` de `chrome/installer/mac/BUILD.gn`). Tiene que ir ahí, antes de firmar: cambiar el `.dmg` después rompe la firma y la notarización. El `.dmg` sin firmar de `empaquetar.sh` (`hdiutil`) tampoco lleva icono.
  - Eso pone el icono al disco montado. El del propio archivo `.dmg` en Finder es aparte: se guarda fuera del contenido y se pierde al descargarlo, así que ahí es normal ver el genérico de macOS.
  - Mira también que `Rumba.app` salga con su icono dentro de la ventana del disco y en Aplicaciones. Si el blanco es ese, el fallo es otro: `Assets.car` o `app.icns`.
- [ ] **Notarización, para poder distribuirlo.** Desde Windows se ha leído la firma del `.dmg` de la 1914 publicado: lleva «Developer ID Application» y el sello de notarización de Apple grapado. Falta que lo confirme macOS, mejor en un Mac que no haya tenido Rumba y con el `.dmg` bajado de la web:

```bash
xcrun stapler validate Rumba-160.0.8195.1914.dmg
hdiutil attach Rumba-160.0.8195.1914.dmg
spctl --assess -vv /Volumes/Rumba/Rumba.app    # tiene que decir «source=Notarized Developer ID»
```

## Lo de diciembre, por revisar en Mac

| Función | Qué mirar |
| --- | --- |
| [Candado](espacios-con-candado.md) | Que pida Touch ID, y la contraseña si el Mac no lo tiene |
| [Leer el QR](sincronizacion.md) | «Leer el QR con la cámara» solo sale en Mac (`BarcodeDetector`): **nunca se ha probado**. Mira también el permiso de cámara de macOS |
| [Importar de Arc](importar-arc.md) | Con espacios, carpetas y pestañas reales. Arc se lee, no se toca |
| [Importar de otros navegadores](importar-navegadores.md) | Las rutas en `~/Library/Application Support`; Safari no está |
| [Recordatorios](recordatorios.md) y [calendario](calendario.md) | Las notificaciones de macOS y su permiso |
| Importar de Zen ([importar-navegadores.md](importar-navegadores.md)) | Hecho con datos reales: lo encuentra, trae el espacio y sus pestañas, y los marcadores en carpetas. Falta con esenciales y fijadas |
| [Leer en voz alta](voz.md) | Las voces del sistema |
| [Asistente](asistente.md) | «Preparar todo», con la descarga real |
| [Atajos propios](atajos.md) | Grabar una combinación con ⌘ y con ⌥ (⌥ cambia la letra que se escribe) |
| [Cristal](aspecto.md) de la ventana y el lateral | Un solo cristal, el de los menús: `NSVisualEffectMaterialMenu` en `browser_native_widget_mac.mm`. Se ve bien con el lateral abierto y en iconos. `core/cristal` es solo de Windows. El lateral en iconos u oculto, al desplegarse sobre la web, tiene que desenfocarla |
| Menús | Los del clic derecho son los de macOS: no llevan el cristal ni los iconos de Rumba |
| [Vista dividida](vista-dividida.md) de 3 y 4 paneles, lateral flotante | El tamaño y las esquinas |
| [Paneles web](paneles.md) | El de Telegram se abre y se cierra bien. Faltan los no leídos, los avisos con el panel cerrado y los permisos de macOS para micrófono, cámara y notificaciones (WhatsApp y Telegram) |
| [Biblioteca](biblioteca.md) y dirección en el lateral ([aspecto.md](aspecto.md)) | Que se vean igual que en Windows |
| [Configuración](configuracion.md) y Extensiones con diseño propio | Que compile el parche nuevo, el 0027, y que se vean igual que en Windows. ⌘, abre el inicio de Configuración |
| Iconos de extensiones sueltos ([barra-lateral.md](barra-lateral.md)) | Arrastrar cada uno a su sitio, y el clic derecho en una fila de «»»: en Mac el menú sale al pulsar, no al soltar |
| Descargas, historial, incógnito… sueltos en la barra ([barra-lateral.md](barra-lateral.md)) | Arrastrar cada uno a otra zona sin llevarse a los demás, meterlo en «»» y sacarlo, y que siga ahí al reabrir. Probado en Windows. En Mac, comprobado que cada uno guarda su sitio y sigue ahí al reabrir; falta arrastrarlos con el ratón |
| Escribir en los [paneles web](paneles.md) y minimizarlos | El foco se arregló en Windows: en Mac hay que probarlo aparte |
| **Iconos nuevos** ([aspecto.md](aspecto.md)) | Hecho (25 de diciembre de 2026): `core/icono_mac/` compila, `Assets.car` lleva el icono nuevo, los tres dibujos salen con sus colores y el ajuste se guarda. Falta mirar el Dock al cambiarlo, y macOS entre claro y oscuro |
| Sincronización de la 1914 ([sincronizacion.md](sincronizacion.md)) y copias ([exportar-importar.md](exportar-importar.md)) | Probado con dos perfiles y el relevo en el Mac: al unirse se suman, y un perfil abierto sin su sesión recupera sus favoritos sin quitar nada al otro. Las copias se hacen solas. Para perder la sesión a propósito hay que borrar `Sessions` **y** `Sessions_Encrypted`. Falta: que quitar un favorito lo quite en el otro, y recuperar desde una copia |
| «Personalizar la barra…» ([barra-lateral.md](barra-lateral.md)) | El clic derecho en un hueco de la barra: va el primero del menú y abre el panel junto a la barra |
| [Novedades al actualizar](novedades.md) | Hecho (26 de diciembre de 2026): ventanita, página y «Ver todo», en un perfil que viene de la 1914; no se repite al reabrir ni sale en un perfil nuevo |
| Leídos en los [paneles web](paneles.md) | Entrar en un chat de WhatsApp quita su burbuja y el número del icono |
| Descargas en la [Biblioteca](biblioteca.md) | ⌘⇧J las abre; «Ver en su carpeta» enseña el archivo en Finder |
| [Vídeo](codecs.md) | H.264 y AAC. Widevine necesita la firma VMP de castLabs |

Una herramienta que falta: `chromium/rumba-pruebas/` está fuera de git y maneja ventanas de Windows. En Mac, las páginas se comprueban con `--remote-debugging-port=9333` y el resto, a mano.
