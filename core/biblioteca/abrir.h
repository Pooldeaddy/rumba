// Abrir la biblioteca de Rumba en una de sus secciones.

#ifndef RUMBA_BIBLIOTECA_ABRIR_H_
#define RUMBA_BIBLIOTECA_ABRIR_H_

class BrowserWindowInterface;

namespace rumba::biblioteca {

inline constexpr char kHost[] = "rumba-biblioteca";
inline constexpr char kSeccionArchivo[] = "archivo";
inline constexpr char kSeccionNotas[] = "notas";
inline constexpr char kSeccionEspacios[] = "espacios";
inline constexpr char kSeccionCalendario[] = "calendario";
inline constexpr char kSeccionDescargas[] = "descargas";

// Va a la pestaña de la biblioteca si ya está abierta; si no, abre una. Sin
// `seccion`, la deja donde estuviera, o en el inicio.
void Abrir(BrowserWindowInterface* ventana, const char* seccion = nullptr);

}  // namespace rumba::biblioteca

#endif  // RUMBA_BIBLIOTECA_ABRIR_H_
