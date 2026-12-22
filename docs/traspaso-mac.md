# Seguir Rumba en un Mac

Nota para quien siga el trabajo en el Mac, persona o Claude. Puesta al día el 2026-12-22: Windows está terminado y para Mac **no se ha compilado nada todavía**.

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

1. **Que compile.** Saldrán errores: `browser_native_widget_mac.mm`, `browser_frame_view_mac.mm` (parche 0021) y lo del parche 0013 se escribieron sin compilar.
2. **Que se use bien como aplicación de Mac:**
   - los botones de la ventana (cerrar, minimizar, pantalla completa) a la izquierda, sin pisar el logo ni los botones de la barra superior, también con el lateral oculto, en iconos y flotante;
   - los atajos con ⌘: ⌘T abre la barra de comandos, ⌘⇧S oculta el lateral y ⌘, abre la configuración (esta última ya está en la barra de menús: que no se ejecute dos veces);
   - la barra de menús del sistema: textos con la marca y las acciones de Rumba;
   - clic derecho en el hueco vacío del lateral: en Windows va por el marco de la ventana, y en Mac necesita su propio enganche.
3. **Listas de los escudos dentro de `Rumba.app`.** Un `bundle_data` a `Resources` del framework, y que `RutaLista` (`core/escudos/actualizar_listas.cc`) las busque ahí con `base::apple::FrameworkBundlePath()`. Sin eso se usa la lista corta de respaldo.
4. **Textos que nombran teclas de Windows:** «Ctrl», «Alt» y «Mayús» en `core/espacios/selector_espacios.cc` y `core/paginas/biblioteca.{html,ts}`.
5. **`Assets.car`** (el icono) y el `.dmg` sin firmar. La firma y la notarización van al final y necesitan la cuenta de Apple.

## Lo de diciembre, por revisar en Mac

| Función | Qué mirar |
| --- | --- |
| [Candado](espacios-con-candado.md) | Que pida Touch ID, y la contraseña si el Mac no lo tiene |
| [Leer el QR](sincronizacion.md) | «Leer el QR con la cámara» solo sale en Mac (`BarcodeDetector`): **nunca se ha probado**. Mira también el permiso de cámara de macOS |
| [Importar de Arc](importar-arc.md) | Con espacios, carpetas y pestañas reales. Arc se lee, no se toca |
| [Importar de otros navegadores](importar-navegadores.md) | Las rutas en `~/Library/Application Support`; Safari no está |
| [Recordatorios](recordatorios.md) y [calendario](calendario.md) | Las notificaciones de macOS y su permiso |
| Importar de Zen ([importar-navegadores.md](importar-navegadores.md)) | Que encuentre el perfil de Zen y traiga espacios, esenciales, fijadas y carpetas |
| [Leer en voz alta](voz.md) | Las voces del sistema |
| [Asistente](asistente.md) | «Preparar todo» solo está en Windows: en Mac hay que instalar Ollama aparte |
| [Atajos propios](atajos.md) | Grabar una combinación con ⌘ y con ⌥ (⌥ cambia la letra que se escribe) |
| [Cristal](aspecto.md) de la ventana y el lateral | Un solo cristal, el de los menús: `NSVisualEffectMaterialMenu` en `browser_native_widget_mac.mm`. Escrito sin compilar. `core/cristal` es solo de Windows. El lateral en iconos u oculto, al desplegarse sobre la web, tiene que desenfocarla |
| Menús | Los del clic derecho son los de macOS: no llevan el cristal ni los iconos de Rumba |
| [Vista dividida](vista-dividida.md) de 3 y 4 paneles, lateral flotante | El tamaño y las esquinas |
| [Paneles web](paneles.md) | Los no leídos, los avisos con el panel cerrado y los permisos de macOS para micrófono, cámara y notificaciones (WhatsApp y Telegram) |
| [Biblioteca](biblioteca.md) y dirección en el lateral ([aspecto.md](aspecto.md)) | Que se vean igual que en Windows |
| [Vídeo](codecs.md) | H.264 y AAC. Widevine necesita la firma VMP de castLabs |

Una herramienta que falta: `chromium/rumba-pruebas/` está fuera de git y maneja ventanas de Windows. En Mac, las páginas se comprueban con `--remote-debugging-port=9333` y el resto, a mano.
