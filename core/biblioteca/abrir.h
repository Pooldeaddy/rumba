// Abrir la biblioteca de Rumba en una de sus secciones.

#ifndef RUMBA_BIBLIOTECA_ABRIR_H_
#define RUMBA_BIBLIOTECA_ABRIR_H_

class BrowserWindowInterface;

namespace rumba::biblioteca {

inline constexpr char kHost[] = "rumba-biblioteca";
inline constexpr char kSeccionArchivo[] = "archivo";
inline constexpr char kSeccionNotas[] = "notas";
inline constexpr char kSeccionEspacios[] = "espacios";

// Va a la pestaña de la biblioteca si ya está abierta; si no, abre una.
void Abrir(BrowserWindowInterface* ventana, const char* seccion);

}  // namespace rumba::biblioteca

#endif  // RUMBA_BIBLIOTECA_ABRIR_H_
