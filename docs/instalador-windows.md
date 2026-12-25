# Instalador de Windows

Cómo se crea el instalador de Rumba para Windows, qué hace al instalar y qué falta para publicarlo. La versión para Mac está en [compilar-chromium-mac.md](compilar-chromium-mac.md).

Estado: **funciona, sin firmar**. Todavía no está firmado, y para actualizarse solo falta el servidor. Probado el 14 de diciembre de 2026 en Windows 11:

- instala en la cuenta del usuario;
- Rumba arranca como «Rumba 160.0.8195.19 (Build oficial)»;
- el escudo bloquea los rastreadores (16 peticiones en elmundo.es);
- la desinstalación no deja el programa, los accesos directos ni las entradas del registro.

## 1. Crear el instalador

```powershell
.\scripts\windows\compilar-chromium.ps1 -Distribucion
```

- Compila en `chromium\src\out\Release`, separada de `out\Default` (la de desarrollo), así que las dos conviven.
- Ajustes de `args.gn`: `is_official_build = true` (optimización completa con ThinLTO), `chrome_pgo_phase = 0` (no descargamos los perfiles PGO de Google), sin símbolos de depuración y los ajustes obligatorios de Rumba.
- Objetivo: `mini_installer`. El resultado es `out\Release\mini_installer.exe`, de unos 200 MB.
- Tiempo en este equipo (24 hilos, 32 GB): unas 2 h 45 min la primera vez; 43 min al añadir los códecs de vídeo a una compilación que ya existía. Después solo se recompila lo que cambia; por ejemplo, un cambio en `setup.exe` tarda unos minutos.

## 2. Qué hace al instalar

El instalador no pide permisos de administrador: instala Rumba solo para el usuario que lo ejecuta. Mientras trabaja enseña una ventana pequeña con lo que está haciendo y una barra de progreso, y al terminar abre Rumba, también al instalar encima de otra versión (parche 0020; Chromium solo lo abre la primera vez). Las actualizaciones automáticas no lo abren: llevan `--do-not-launch-chrome`, y con esa opción tampoco sale la ventana.

La ventana de progreso está en `core/instalador/progreso.cc` (parche 0023). La enseña `setup.exe`, así que aparece uno o dos segundos después del doble clic, cuando `mini_installer.exe` ya lo ha sacado del paquete. Sale en español o en inglés, según el idioma de Windows, y respeta el modo oscuro. Se dibuja a la escala real de la pantalla (también en 4K): `setup.exe` no lo declara, así que lo pide el hilo de la ventana. La barra avanza por fases (preparar, descomprimir, copiar, registrar): Chromium no da un porcentaje real, así que dentro de cada fase es una estimación. Para verla sin instalar nada: `autoninja -C out\Release rumba_prueba_progreso` y abrir `rumba_prueba_progreso.exe` (con `error` como argumento, acaba en fallo).

| Qué | Dónde |
|---|---|
| Programa | `%LOCALAPPDATA%\Rumba\Application\rumba.exe` |
| Archivos de la versión | `%LOCALAPPDATA%\Rumba\Application\160.0.8195.19\` (incluye `rumba_escudos.dat`, la lista de los escudos, y `UpdaterSetup.exe`, el actualizador) |
| Desinstalador | `...\160.0.8195.19\Installer\setup.exe` |
| Datos del usuario | `%LOCALAPPDATA%\Rumba\User Data` (los mismos que usa la compilación de desarrollo) |
| Accesos directos | Escritorio y menú Inicio, «Rumba» |
| Aplicaciones instaladas | «Rumba», editor «Codingvibe», con su versión, icono y desinstalación |
| Navegador predeterminado | Rumba se registra como navegador y se puede elegir en *Configuración > Aplicaciones > Aplicaciones predeterminadas* |
| Mosaico del menú Inicio | `rumba.VisualElementsManifest.xml`, logo de Rumba sobre fondo coral `#FF6B57` |

Lo que lo hace «Rumba» y no «Chromium» está en estos parches:

- [0001](../parches/0001-marca-nombre-del-producto.patch): nombre, editor y versión del producto (archivo `BRANDING`).
- [0002](../parches/0002-marca-perfil-y-registro-windows.patch): carpeta `Rumba`, claves del registro e identificadores propios (GUID y CLSID), para no chocar con un Chromium instalado.
- [0012](../parches/0012-ejecutable-rumba-e-instalador.patch): el ejecutable se llama `rumba.exe`; el instalador empaqueta la lista de escudos y el manifiesto del mosaico.
- Iconos de los archivos `.html` y `.pdf`, que también salen en «Aplicaciones predeterminadas»: `chromium_doc.ico` y `chromium_pdf.ico` (`core/marca/documento.svg` y `documento-pdf.svg`). Hasta la 1914 eran los de Chromium.
- Icono del instalador: `chrome/installer/mini_installer/mini_installer.ico`, generado por `core/herramientas/generar_iconos.py`.

## 3. Probarlo

1. Ejecuta `out\Release\mini_installer.exe` con doble clic o desde una terminal normal. Tarda unos segundos y abre Rumba al terminar. Para que no lo abra: `mini_installer.exe --do-not-launch-chrome`.
2. Comprueba:
   - el acceso «Rumba» en el escritorio y en el menú Inicio;
   - «Rumba» de Codingvibe en *Configuración > Aplicaciones > Aplicaciones instaladas*;
   - que Rumba abre y que el escudo bloquea rastreadores.
3. Para desinstalar: *Aplicaciones instaladas > Rumba > Desinstalar*. Pregunta si quieres borrar también los datos de navegación.

Ojo con las terminales aisladas: algunas herramientas (como la app de escritorio de Claude) ejecutan comandos en un entorno que redirige `%LOCALAPPDATA%` y el registro del usuario a una copia privada. Un instalador lanzado desde ahí termina bien, pero Windows no ve los archivos: Rumba no aparece en el menú Inicio y al abrirlo da el error «la configuración en paralelo no es correcta». Instala siempre desde el Explorador o desde una terminal normal.

## Compartirlo con probadores

Solo con poca gente de confianza y por enlace privado, hasta tener la firma, el servidor de actualizaciones y aclarada la licencia de AAC. Se comparten `mini_installer.exe` y la nota `publicaciones/nota-probadores.html` en PDF. En cada versión nueva hay que cambiar el número en la nota y rehacer el PDF:

```powershell
& "C:\Program Files (x86)\Microsoft\Edge\Application\msedge.exe" --headless --no-first-run --no-pdf-header-footer --user-data-dir="$env:TEMP\rumba-pdf" --print-to-pdf="E:\CLAUDE\RUMBA\publicaciones\descargas\Probar Rumba.pdf" "file:///E:/CLAUDE/RUMBA/publicaciones/nota-probadores.html"
```

## 4. Qué falta para publicarlo

- **Firma de código.** Sin un certificado de Codingvibe, Windows SmartScreen avisa de que el programa es de un editor desconocido. Para quitar ese aviso hace falta firmar `rumba.exe`, `setup.exe`, las DLL y `mini_installer.exe`.
- **Actualizaciones.** El instalador ya lleva el actualizador de Rumba (`UpdaterSetup.exe`) y Rumba lo instala solo. Falta montar el servidor, que necesita un dominio. Ver [actualizaciones.md](actualizaciones.md).
- **Vídeo.** Las versiones de distribución llevan H.264, AAC y Widevine. Ver [codecs.md](codecs.md). Falta la firma VMP de Widevine (castLabs), que va con la firma de código.
- **Instalación para todos los usuarios** (en `Program Files`, con permisos de administrador): `mini_installer.exe --system-level`. Funciona pero todavía no la hemos probado.
- **1Password.** Su aplicación solo admite navegadores firmados o instalados en `C:\Program Files` ([requisitos](https://support.1password.com/additional-browsers/)). Sin firma, Rumba necesita la instalación para todos los usuarios; después se añade en 1Password → Settings → Browser → Add Browser. Con la firma valdrá la instalación normal. Al abrir la copia por usuario cuando ya hay una para todos, esta se desinstala sola y deja los datos (`CheckMachineLevelInstall`). Leído en el código, sin probar.
