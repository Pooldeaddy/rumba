#include "rumba/instalador/progreso.h"

#include <windows.h>

#include <dwmapi.h>
#include <objidl.h>
#include <uxtheme.h>
#include <windowsx.h>

#include <algorithm>
#include <array>
#include <atomic>
#include <cmath>
#include <memory>
#include <string>

// gdiplus.h usa min y max sin espacio de nombres.
namespace Gdiplus {
using std::max;
using std::min;
}  // namespace Gdiplus
#include <gdiplus.h>

#include "base/threading/platform_thread.h"
#include "base/threading/simple_thread.h"
#include "base/win/registry.h"
#include "base/win/windows_version.h"

namespace rumba::instalador {
namespace {

constexpr wchar_t kClase[] = L"RumbaInstalador";
constexpr int kAncho = 460;
constexpr int kAlto = 210;
constexpr int kAltoBarra = 6;
constexpr UINT kTerminar = WM_APP + 1;
constexpr UINT_PTR kReloj = 1;

// Hasta dónde llega la barra en cada fase (de 0 a 1), según lo que tarda cada
// una en un disco normal. Dentro de la fase avanza cada vez más despacio hacia
// el principio de la siguiente, así que nunca la adelanta.
struct DatosFase {
  float desde;
  float hasta;
  const wchar_t* es;
  const wchar_t* en;
};
constexpr auto kFases = std::to_array<DatosFase>({
    {0.00f, 0.05f, L"Preparando la instalación…", L"Getting ready…"},
    {0.05f, 0.55f, L"Descomprimiendo los archivos…", L"Extracting files…"},
    {0.55f, 0.70f, L"Copiando los archivos…", L"Copying files…"},
    {0.70f, 0.86f, L"Instalando Rumba…", L"Installing Rumba…"},
    {0.86f, 0.90f, L"Creando los accesos directos…", L"Creating shortcuts…"},
    {0.90f, 0.94f, L"Registrando Rumba en Windows…",
     L"Registering Rumba with Windows…"},
    {0.94f, 0.97f, L"Quitando la versión anterior…",
     L"Removing the previous version…"},
    {0.10f, 0.30f, L"Deshaciendo los cambios…", L"Undoing the changes…"},
    {0.97f, 0.99f, L"Abriendo Rumba…", L"Opening Rumba…"},
});

struct DatosFinal {
  const wchar_t* es;
  const wchar_t* en;
};
constexpr auto kFinales = std::to_array<DatosFinal>({
    {L"Listo", L"Done"},
    {L"Ya tienes instalada una versión más nueva de Rumba. No se ha cambiado "
     L"nada.",
     L"You already have a newer version of Rumba. Nothing was changed."},
    {L"Ya hay otra instalación de Rumba en marcha. Espera a que termine y "
     L"vuelve a intentarlo.",
     L"Another Rumba installation is running. Wait for it to finish and try "
     L"again."},
    {L"Windows no ha dado permiso para instalar Rumba.",
     L"Windows did not allow installing Rumba."},
    {L"No se ha podido instalar Rumba. Comprueba que hay espacio en el disco, "
     L"cierra Rumba si está abierto y vuelve a intentarlo.",
     L"Rumba could not be installed. Check your free disk space, close Rumba "
     L"if it is open, and try again."},
});

bool EnEspanol() {
  return PRIMARYLANGID(::GetUserDefaultUILanguage()) == LANG_SPANISH;
}

const wchar_t* Elegir(const wchar_t* es, const wchar_t* en) {
  return EnEspanol() ? es : en;
}

bool TemaOscuro() {
  DWORD claro = 1;
  base::win::RegKey clave(
      HKEY_CURRENT_USER,
      L"Software\\Microsoft\\Windows\\CurrentVersion\\Themes\\Personalize",
      KEY_READ);
  return clave.ReadValueDW(L"AppsUseLightTheme", &claro) == ERROR_SUCCESS &&
         claro == 0;
}

class Ventana : public base::SimpleThread {
 public:
  explicit Ventana(int icono)
      : base::SimpleThread("RumbaInstalador"), icono_(icono) {
    lista_ = ::CreateEvent(nullptr, TRUE, FALSE, nullptr);
  }
  Ventana(const Ventana&) = delete;
  Ventana& operator=(const Ventana&) = delete;
  ~Ventana() override { ::CloseHandle(lista_); }

  void EsperarLista() { ::WaitForSingleObject(lista_, 2000); }

  void PonerFase(Fase fase) { fase_ = static_cast<int>(fase); }

  void Terminar(Final final) {
    if (hwnd_) {
      ::PostMessage(hwnd_, kTerminar, static_cast<WPARAM>(final), 0);
    }
  }

  // base::SimpleThread:
  void Run() override {
    // setup.exe no declara que sepa dibujar a la escala de cada pantalla, y sin
    // eso Windows dibuja la ventana a 96 ppp y la estira: borrosa en 4K. Se
    // pide solo para este hilo, que es el único con ventanas.
    ::SetThreadDpiAwarenessContext(DPI_AWARENESS_CONTEXT_PER_MONITOR_AWARE_V2);
    Gdiplus::GdiplusStartupInput entrada;
    ULONG_PTR gdi = 0;
    if (Gdiplus::GdiplusStartup(&gdi, &entrada, nullptr) == Gdiplus::Ok) {
      if (Crear()) {
        ::SetEvent(lista_);
        MSG mensaje;
        while (::GetMessage(&mensaje, nullptr, 0, 0) > 0) {
          if (!::IsDialogMessage(hwnd_, &mensaje)) {
            ::TranslateMessage(&mensaje);
            ::DispatchMessage(&mensaje);
          }
        }
      }
      imagen_.reset();
      Gdiplus::GdiplusShutdown(gdi);
    }
    ::SetEvent(lista_);
  }

 private:
  bool Crear() {
    const HINSTANCE modulo = ::GetModuleHandle(nullptr);
    oscuro_ = TemaOscuro();
    material_ = base::win::GetVersion() >= base::win::Version::WIN11_22H2;

    WNDCLASSEX clase = {sizeof(clase)};
    clase.lpfnWndProc = &Ventana::Recibir;
    clase.hInstance = modulo;
    clase.hCursor = ::LoadCursor(nullptr, IDC_ARROW);
    clase.lpszClassName = kClase;
    if (!::RegisterClassEx(&clase)) {
      return false;
    }
    const DWORD estilo = WS_OVERLAPPED | WS_CAPTION | WS_SYSMENU;
    RECT trabajo = {};
    ::SystemParametersInfo(SPI_GETWORKAREA, 0, &trabajo, 0);
    // Se crea en la pantalla principal y, ya con su escala, se le da el tamaño.
    hwnd_ = ::CreateWindowEx(
        0, kClase, Elegir(L"Instalar Rumba", L"Install Rumba"), estilo,
        trabajo.left, trabajo.top, kAncho, kAlto, nullptr, nullptr, modulo,
        this);
    if (!hwnd_) {
      return false;
    }
    dpi_ = ::GetDpiForWindow(hwnd_);
    RECT marco = {0, 0, Escalar(kAncho), Escalar(kAlto)};
    ::AdjustWindowRectExForDpi(&marco, estilo, FALSE, 0, dpi_);
    const int ancho = marco.right - marco.left;
    const int alto = marco.bottom - marco.top;
    ::SetWindowPos(hwnd_, nullptr,
                   trabajo.left + (trabajo.right - trabajo.left - ancho) / 2,
                   trabajo.top + (trabajo.bottom - trabajo.top - alto) / 2,
                   ancho, alto, SWP_NOZORDER | SWP_NOACTIVATE);
    PonerIconos();

    BOOL oscuro = oscuro_;
    ::DwmSetWindowAttribute(hwnd_, DWMWA_USE_IMMERSIVE_DARK_MODE, &oscuro,
                            sizeof(oscuro));
    if (material_) {
      // Lo más parecido al cristal de Rumba (rumba/cristal), que aquí taparía
      // lo dibujado.
      DWM_SYSTEMBACKDROP_TYPE tipo = DWMSBT_TRANSIENTWINDOW;
      const MARGINS todo = {-1, -1, -1, -1};
      material_ =
          SUCCEEDED(::DwmSetWindowAttribute(hwnd_, DWMWA_SYSTEMBACKDROP_TYPE,
                                            &tipo, sizeof(tipo))) &&
          SUCCEEDED(::DwmExtendFrameIntoClientArea(hwnd_, &todo));
    }
    // Mientras instala no se puede cerrar: la instalación no se puede cortar a
    // medias.
    ::EnableMenuItem(::GetSystemMenu(hwnd_, FALSE), SC_CLOSE,
                     MF_BYCOMMAND | MF_GRAYED);
    CargarIcono(modulo);
    ::SetTimer(hwnd_, kReloj, 16, nullptr);
    ::ShowWindow(hwnd_, SW_SHOWNORMAL);
    ::SetForegroundWindow(hwnd_);
    ::UpdateWindow(hwnd_);
    return true;
  }

  // Los de la barra de título y la barra de tareas, a la escala de ahora.
  void PonerIconos() {
    const HINSTANCE modulo = ::GetModuleHandle(nullptr);
    const auto poner = [&](WPARAM cual, int medida) {
      const int lado = ::GetSystemMetricsForDpi(medida, dpi_);
      if (HANDLE icono = ::LoadImage(modulo, MAKEINTRESOURCE(icono_),
                                     IMAGE_ICON, lado, lado, LR_SHARED)) {
        ::SendMessage(hwnd_, WM_SETICON, cual, reinterpret_cast<LPARAM>(icono));
      }
    };
    poner(ICON_SMALL, SM_CXSMICON);
    poner(ICON_BIG, SM_CXICON);
  }

  // El icono con su transparencia: Gdiplus::Bitmap::FromHICON la pierde. Se
  // carga el grande y se reduce al pintar, para que salga nítido a cualquier
  // escala.
  void CargarIcono(HINSTANCE modulo) {
    const int lado = 256;
    HICON icono = static_cast<HICON>(::LoadImage(
        modulo, MAKEINTRESOURCE(icono_), IMAGE_ICON, lado, lado, 0));
    if (!icono) {
      return;
    }
    ICONINFO datos = {};
    if (::GetIconInfo(icono, &datos)) {
      auto imagen = std::make_unique<Gdiplus::Bitmap>(lado, lado,
                                                      PixelFormat32bppARGB);
      Gdiplus::Rect zona(0, 0, lado, lado);
      Gdiplus::BitmapData bits;
      if (datos.hbmColor && imagen->LockBits(&zona, Gdiplus::ImageLockModeWrite,
                                             PixelFormat32bppARGB,
                                             &bits) == Gdiplus::Ok) {
        BITMAPINFO formato = {};
        formato.bmiHeader.biSize = sizeof(BITMAPINFOHEADER);
        formato.bmiHeader.biWidth = lado;
        formato.bmiHeader.biHeight = -lado;
        formato.bmiHeader.biPlanes = 1;
        formato.bmiHeader.biBitCount = 32;
        HDC pantalla = ::GetDC(nullptr);
        ::GetDIBits(pantalla, datos.hbmColor, 0, lado, bits.Scan0, &formato,
                    DIB_RGB_COLORS);
        ::ReleaseDC(nullptr, pantalla);
        imagen->UnlockBits(&bits);
        imagen_ = std::move(imagen);
      }
      ::DeleteObject(datos.hbmColor);
      ::DeleteObject(datos.hbmMask);
    }
    ::DestroyIcon(icono);
  }

  static LRESULT CALLBACK Recibir(HWND hwnd, UINT mensaje, WPARAM w, LPARAM l) {
    if (mensaje == WM_NCCREATE) {
      ::SetWindowLongPtr(
          hwnd, GWLP_USERDATA,
          reinterpret_cast<LONG_PTR>(
              reinterpret_cast<CREATESTRUCT*>(l)->lpCreateParams));
    }
    auto* const yo =
        reinterpret_cast<Ventana*>(::GetWindowLongPtr(hwnd, GWLP_USERDATA));
    return yo ? yo->Atender(hwnd, mensaje, w, l)
              : ::DefWindowProc(hwnd, mensaje, w, l);
  }

  LRESULT Atender(HWND hwnd, UINT mensaje, WPARAM w, LPARAM l) {
    switch (mensaje) {
      case WM_TIMER:
        Avanzar();
        ::InvalidateRect(hwnd, nullptr, FALSE);
        return 0;
      case WM_DPICHANGED: {
        // Se ha movido a una pantalla con otra escala.
        dpi_ = HIWORD(w);
        const RECT* const r = reinterpret_cast<const RECT*>(l);
        ::SetWindowPos(hwnd, nullptr, r->left, r->top, r->right - r->left,
                       r->bottom - r->top, SWP_NOZORDER | SWP_NOACTIVATE);
        PonerIconos();
        ColocarBoton();
        ::InvalidateRect(hwnd, nullptr, FALSE);
        return 0;
      }
      case WM_ERASEBKGND:
        return 1;
      case WM_PAINT:
        Pintar();
        return 0;
      case kTerminar:
        AlTerminar(static_cast<Final>(w));
        return 0;
      case WM_COMMAND:
        ::DestroyWindow(hwnd);
        return 0;
      case WM_CLOSE:
        // Solo se cierra al acabar.
        if (final_ != -1) {
          ::DestroyWindow(hwnd);
        }
        return 0;
      case WM_DESTROY:
        ::PostQuitMessage(0);
        return 0;
    }
    return ::DefWindowProc(hwnd, mensaje, w, l);
  }

  void AlTerminar(Final final) {
    final_ = static_cast<int>(final);
    if (final == Final::kBien) {
      return;  // Avanzar() llena la barra y cierra.
    }
    ::KillTimer(hwnd_, kReloj);
    ::EnableMenuItem(::GetSystemMenu(hwnd_, FALSE), SC_CLOSE,
                     MF_BYCOMMAND | MF_ENABLED);
    boton_ = ::CreateWindowEx(
        0, L"BUTTON", Elegir(L"Cerrar", L"Close"),
        WS_CHILD | WS_VISIBLE | WS_TABSTOP | BS_DEFPUSHBUTTON, 0, 0, 0, 0,
        hwnd_, reinterpret_cast<HMENU>(static_cast<INT_PTR>(IDCANCEL)),
        ::GetModuleHandle(nullptr), nullptr);
    if (oscuro_) {
      ::SetWindowTheme(boton_, L"DarkMode_Explorer", nullptr);
    }
    ColocarBoton();
    ::SetFocus(boton_);
    ::SetForegroundWindow(hwnd_);
    ::InvalidateRect(hwnd_, nullptr, FALSE);
  }

  // El botón «Cerrar», si está, con el sitio y la letra de la escala de ahora.
  void ColocarBoton() {
    if (!boton_) {
      return;
    }
    const int ancho = Escalar(100);
    const int alto = Escalar(32);
    ::SetWindowPos(boton_, nullptr, Escalar(kAncho - 24) - ancho,
                   Escalar(kAlto - 20) - alto, ancho, alto,
                   SWP_NOZORDER | SWP_NOACTIVATE);
    NONCLIENTMETRICS letras = {sizeof(letras)};
    ::SystemParametersInfoForDpi(SPI_GETNONCLIENTMETRICS, sizeof(letras),
                                 &letras, 0, dpi_);
    const HFONT anterior = letra_;
    letra_ = ::CreateFontIndirect(&letras.lfMessageFont);
    ::SendMessage(boton_, WM_SETFONT, reinterpret_cast<WPARAM>(letra_), TRUE);
    if (anterior) {
      ::DeleteObject(anterior);
    }
  }

  void Avanzar() {
    if (final_ == static_cast<int>(Final::kBien)) {
      progreso_ += 0.06f;
      if (progreso_ >= 1.12f) {  // Un instante con la barra llena.
        ::KillTimer(hwnd_, kReloj);
        ::DestroyWindow(hwnd_);
      }
      return;
    }
    const DatosFase& fase = kFases[fase_.load()];
    if (&fase == &kFases[static_cast<int>(Fase::kDeshacer)]) {
      progreso_ += (fase.desde - progreso_) * 0.05f;
      return;
    }
    if (progreso_ < fase.desde) {
      // Se ha cambiado de fase antes de lo previsto: se alcanza sin saltos.
      progreso_ += (fase.desde - progreso_) * 0.12f + 0.0005f;
    } else {
      progreso_ += (fase.hasta - progreso_) * 0.004f;
    }
  }

  void Pintar() {
    PAINTSTRUCT pintura;
    HDC destino = ::BeginPaint(hwnd_, &pintura);
    RECT zona;
    ::GetClientRect(hwnd_, &zona);
    Gdiplus::Bitmap lienzo(zona.right, zona.bottom, PixelFormat32bppPARGB);
    {
      Gdiplus::Graphics g(&lienzo);
      Dibujar(g, zona);
    }
    BITMAPINFO formato = {};
    formato.bmiHeader.biSize = sizeof(BITMAPINFOHEADER);
    formato.bmiHeader.biWidth = zona.right;
    formato.bmiHeader.biHeight = -zona.bottom;
    formato.bmiHeader.biPlanes = 1;
    formato.bmiHeader.biBitCount = 32;
    Gdiplus::Rect todo(0, 0, zona.right, zona.bottom);
    Gdiplus::BitmapData bits;
    if (lienzo.LockBits(&todo, Gdiplus::ImageLockModeRead,
                        PixelFormat32bppPARGB, &bits) == Gdiplus::Ok) {
      // Con su transparencia: donde no hay nada, se ve el material.
      ::SetDIBitsToDevice(destino, 0, 0, zona.right, zona.bottom, 0, 0, 0,
                          zona.bottom, bits.Scan0, &formato, DIB_RGB_COLORS);
      lienzo.UnlockBits(&bits);
    }
    ::EndPaint(hwnd_, &pintura);
  }

  void Dibujar(Gdiplus::Graphics& g, const RECT& zona) {
    using Gdiplus::Color;
    using Gdiplus::REAL;
    const Color texto = oscuro_ ? Color(255, 255, 255) : Color(27, 27, 27);
    const Color secundario =
        oscuro_ ? Color(204, 204, 204) : Color(79, 79, 79);
    const Color fondo = material_
                            ? Color(0, 0, 0, 0)
                            : (oscuro_ ? Color(32, 32, 32)
                                       : Color(243, 243, 243));
    g.Clear(fondo);
    g.SetSmoothingMode(Gdiplus::SmoothingModeAntiAlias);
    g.SetTextRenderingHint(Gdiplus::TextRenderingHintAntiAliasGridFit);
    g.SetInterpolationMode(Gdiplus::InterpolationModeHighQualityBicubic);
    g.SetPixelOffsetMode(Gdiplus::PixelOffsetModeHighQuality);

    const int margen = Escalar(24);
    const int lado = Escalar(56);
    const int arriba = Escalar(28);
    if (imagen_) {
      g.DrawImage(imagen_.get(), margen, arriba, lado, lado);
    }

    const REAL x = static_cast<REAL>(margen + lado + Escalar(16));
    const REAL ancho = static_cast<REAL>(zona.right - margen) - x;
    const bool fallo = final_ > 0;
    Gdiplus::Font titulo(Familia(), static_cast<REAL>(Escalar(20)),
                         Gdiplus::FontStyleBold, Gdiplus::UnitPixel);
    Gdiplus::Font normal(Familia(), static_cast<REAL>(Escalar(14)),
                         Gdiplus::FontStyleRegular, Gdiplus::UnitPixel);
    Gdiplus::SolidBrush pincel(texto);
    Gdiplus::SolidBrush pincel2(secundario);
    const wchar_t* const cabecera =
        fallo ? Elegir(L"Rumba no se ha instalado", L"Rumba was not installed")
              : Elegir(L"Instalando Rumba", L"Installing Rumba");
    g.DrawString(cabecera, -1, &titulo,
                 Gdiplus::RectF(x, static_cast<REAL>(arriba), ancho,
                                static_cast<REAL>(Escalar(30))),
                 nullptr, &pincel);
    const wchar_t* const detalle =
        fallo ? Elegir(kFinales[final_].es, kFinales[final_].en)
              : (final_ == 0 ? Elegir(kFinales[0].es, kFinales[0].en)
                             : Elegir(kFases[fase_].es, kFases[fase_].en));
    g.DrawString(detalle, -1, &normal,
                 Gdiplus::RectF(x, static_cast<REAL>(arriba + Escalar(31)),
                                ancho, static_cast<REAL>(Escalar(70))),
                 nullptr, &pincel2);
    if (fallo) {
      return;
    }

    // La barra, con el degradado de Rumba.
    const Gdiplus::RectF barra(
        static_cast<REAL>(margen), static_cast<REAL>(Escalar(124)),
        static_cast<REAL>(zona.right - 2 * margen),
        static_cast<REAL>(Escalar(kAltoBarra)));
    Gdiplus::SolidBrush carril(oscuro_ ? Color(40, 255, 255, 255)
                                       : Color(30, 0, 0, 0));
    Pildora(g, barra, carril);
    Gdiplus::RectF lleno = barra;
    lleno.Width = std::max(barra.Height, barra.Width * std::min(progreso_, 1.f));
    Gdiplus::LinearGradientBrush color(
        Gdiplus::PointF(barra.X - 1, 0), Gdiplus::PointF(barra.GetRight() + 1, 0),
        Color(255, 107, 87), Color(110, 86, 247));
    Pildora(g, lleno, color);
    g.DrawString(
        Elegir(L"Rumba se abrirá solo cuando termine.",
               L"Rumba will open by itself when it is done."),
        -1, &normal,
        Gdiplus::RectF(static_cast<REAL>(margen),
                       static_cast<REAL>(Escalar(148)), barra.Width,
                       static_cast<REAL>(Escalar(24))),
        nullptr, &pincel2);
  }

  static void Pildora(Gdiplus::Graphics& g,
                      const Gdiplus::RectF& r,
                      const Gdiplus::Brush& pincel) {
    Gdiplus::GraphicsPath forma;
    forma.AddArc(r.X, r.Y, r.Height, r.Height, 90, 180);
    forma.AddArc(r.GetRight() - r.Height, r.Y, r.Height, r.Height, 270, 180);
    forma.CloseFigure();
    g.FillPath(&pincel, &forma);
  }

  static const wchar_t* Familia() {
    return base::win::GetVersion() >= base::win::Version::WIN11
               ? L"Segoe UI Variable Text"
               : L"Segoe UI";
  }

  int Escalar(int dip) const { return ::MulDiv(dip, dpi_, 96); }

  const int icono_;
  HANDLE lista_ = nullptr;
  std::atomic<HWND> hwnd_ = nullptr;
  std::atomic<int> fase_ = 0;
  // Del hilo de la ventana.
  UINT dpi_ = 96;
  bool oscuro_ = false;
  bool material_ = false;
  float progreso_ = 0;
  int final_ = -1;
  HWND boton_ = nullptr;
  HFONT letra_ = nullptr;
  std::unique_ptr<Gdiplus::Bitmap> imagen_;
};

// Vive hasta el final del proceso.
Ventana* g_ventana = nullptr;

}  // namespace

void Mostrar(int icono) {
  if (g_ventana) {
    return;
  }
  g_ventana = new Ventana(icono);
  g_ventana->Start();
  g_ventana->EsperarLista();
}

void PonerFase(Fase fase) {
  if (g_ventana) {
    g_ventana->PonerFase(fase);
  }
}

void Terminar(Final final) {
  if (!g_ventana) {
    return;
  }
  g_ventana->Terminar(final);
  g_ventana->Join();
  delete g_ventana;
  g_ventana = nullptr;
}

}  // namespace rumba::instalador
