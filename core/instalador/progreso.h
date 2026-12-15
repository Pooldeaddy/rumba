#ifndef RUMBA_INSTALADOR_PROGRESO_H_
#define RUMBA_INSTALADOR_PROGRESO_H_

// Ventana que enseña cómo va la instalación. Va en un hilo aparte, para que no
// se quede parada mientras el instalador trabaja.
namespace rumba::instalador {

enum class Fase {
  kPreparar,
  kDescomprimir,
  kCopiar,
  kInstalar,
  kAccesos,
  kRegistrar,
  kLimpiar,
  kDeshacer,
  kAbrir,
};

enum class Final {
  kBien,
  kHayOtraMasNueva,    // Ya está instalada una versión posterior.
  kHayOtraInstalando,  // Otro instalador de Rumba en marcha.
  kSinPermisos,
  kError,
};

// Abre la ventana. `icono` es el recurso del ejecutable con el icono.
void Mostrar(int icono);

// Pasa a otra fase. No hace nada si la ventana no está abierta.
void PonerFase(Fase fase);

// Si ha ido bien, llena la barra y cierra la ventana. Si no, explica el
// problema y espera a que la persona la cierre.
void Terminar(Final final);

}  // namespace rumba::instalador

#endif  // RUMBA_INSTALADOR_PROGRESO_H_
