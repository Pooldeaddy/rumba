// Las acciones de Rumba que no son comandos de Chromium. Las usan la barra de
// comandos y el menú principal (AppMenuModel::RumbaBuild(), parche 0008).

#ifndef RUMBA_BARRA_COMANDOS_ACCIONES_H_
#define RUMBA_BARRA_COMANDOS_ACCIONES_H_

class BrowserWindowInterface;

namespace rumba {

constexpr int kOcultarBarra = 0;
constexpr int kImportarArc = -1;
constexpr int kDividirConSiguiente = -2;
constexpr int kSepararVista = -3;
constexpr int kIntercambiarVista = -4;
constexpr int kExportarEspacios = -5;
constexpr int kImportarEspacios = -6;
constexpr int kCanalBeta = -7;
constexpr int kCanalEstable = -8;
constexpr int kWebsSinEscudos = -9;
constexpr int kAspecto = -10;
constexpr int kNuevaCarpeta = -11;
constexpr int kArchivo = -12;
constexpr int kNotas = -13;
constexpr int kEspaciosYEnlaces = -14;
constexpr int kSesionPropia = -15;
constexpr int kAsistente = -16;
constexpr int kResumir = -17;
constexpr int kCarpetaVacia = -18;
constexpr int kFijar = -19;
constexpr int kNuevoEspacio = -20;
constexpr int kPredeterminado = -21;
constexpr int kConcentrarme25 = -22;
constexpr int kConcentrarme50 = -23;
constexpr int kDejarDeConcentrarme = -24;
constexpr int kCaptura = -25;
constexpr int kPanelWeb = -26;
constexpr int kPanelWhatsApp = -41;
constexpr int kPanelTelegram = -42;
constexpr int kLeerEnVozAlta = -27;
constexpr int kDejarDeLeer = -28;
constexpr int kEnviarPestana = -29;
constexpr int kIrAlLateral = -30;
constexpr int kRecordarPestanaHora = -31;
constexpr int kRecordarPestanaManana = -32;
constexpr int kRecordarPestanaSemana = -33;
constexpr int kCalendario = -34;
constexpr int kNotaDeEstaWeb = -35;
constexpr int kBloquearEspacio = -36;
constexpr int kBloquearAhora = -37;
constexpr int kDireccionAlLateral = -38;
constexpr int kDireccionArriba = -39;
constexpr int kBiblioteca = -40;
constexpr int kRecuperarEspacios = -43;
constexpr int kNovedades = -44;
constexpr int kExportarFavoritos = -45;
constexpr int kTraerMarcadores = -46;

// Hace una de las de arriba o un comando IDC_.
void EjecutarAccion(BrowserWindowInterface* browser, int accion);

// Los atajos de teclado propios (core/atajos): apunta en el perfil las
// acciones que se pueden elegir, con su nombre, para la Biblioteca.
void PublicarAccionesParaAtajos(BrowserWindowInterface* browser);
// Hace la acción de esa combinación, si tiene atajo propio. `mods`: los de
// atajos.h. True si había una.
bool AtajoPropio(BrowserWindowInterface* browser, int tecla, int mods);

}  // namespace rumba

#endif  // RUMBA_BARRA_COMANDOS_ACCIONES_H_
