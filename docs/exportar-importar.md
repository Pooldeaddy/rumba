# Exportar e importar

Hasta que Rumba tenga su propia sincronización cifrada, los datos se llevan de un equipo a otro con archivos. Todo está en la barra de comandos (Ctrl+T), escribiendo «exportar» o «importar».

| Qué | Cómo | Formato |
| --- | --- | --- |
| Espacios y favoritos | «Exportar mis espacios a un archivo» / «Importar espacios de un archivo» | JSON de Rumba (abajo) |
| Marcadores | «Exportar marcadores» abre el administrador de marcadores (menú ⋮ → Exportar). Se importan en Configuración → «Importar marcadores y configuración» → «Archivo HTML de marcadores». | HTML, el de todos los navegadores |
| Contraseñas | «Exportar contraseñas» abre el gestor de contraseñas (Configuración → Exportar). Se importan desde el mismo sitio. | CSV, el de todos los navegadores |
| Desde otro navegador | Ver [importar-navegadores.md](importar-navegadores.md) | |

El historial, las cookies y las extensiones no van en estos archivos.

## Archivo de espacios

Al exportar, Rumba propone `Rumba - espacios - AAAA-MM-DD.json` en la carpeta de descargas. Al importarlo en otro Rumba:

- los favoritos pasan a ser favoritos (sin repetir los que ya están);
- cada espacio vuelve con su nombre, emoji y color, sus carpetas, sus pestañas y sus vistas divididas (también las de favoritos). Si ya hay un espacio con ese nombre, se completa en vez de repetirse;
- las pestañas a las que les cambiaste el nombre lo conservan (`"nombre"`, junto a su `"titulo"`);
- las pestañas se crean sin cargar, y el espacio que estaba activo queda activo.

Es el mismo código que importa desde Arc: el archivo usa las mismas estructuras (`arc::Datos`).

```json
{
  "formato": "rumba-espacios",
  "version": 1,
  "favoritos": [{"titulo": "Correo", "url": "https://correo.example/"}],
  "espacios": [
    {
      "titulo": "😁 Trabajo",
      "color": "#CC5C33",
      "activo": true,
      "fijadas": [
        {"titulo": "Lecturas", "plegada": true, "carpeta": [
          {"url": "https://c.example/"},
          {"titulo": "Para luego", "carpeta": []}
        ]}
      ],
      "abiertas": [
        {"titulo": "Agenda", "url": "https://agenda.example/"},
        {"dividida": [{"url": "https://a.example/"}, {"url": "https://b.example/"}]}
      ]
    }
  ]
}
```

- Solo se guardan e importan direcciones http, https y file.
- De una web fijada se guarda la página con la que se fijó, no la que se esté viendo.
- Los archivos de las primeras versiones traen las carpetas en «abiertas»: se importan como fijadas.
- Un archivo con una `version` mayor que la que entiende este Rumba se rechaza.

## Dónde está

| Qué | Dónde |
| --- | --- |
| Formato: escribir y leer | `core/importar_arc/lector_arc.cc` (`EscribirArchivoRumba`, `LeerArchivoRumba`), con pruebas en `lector_arc_unittest.cc` |
| Espacios de una ventana → datos, y datos → ventana | `core/importar_arc/importar_arc.cc` (`DatosDeVentana`, `ImportarDatos`) |
| Diálogos para elegir el archivo | `core/importar_arc/archivo.cc` |
| Acciones de la barra de comandos | `core/barra_comandos/barra_comandos.cc`, a través de `core/importar_arc/aviso.h` |

## Pendiente

- Sincronización propia cifrada de extremo a extremo (después de la versión 1).
