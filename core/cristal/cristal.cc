#include "rumba/cristal/cristal.h"

#include <DispatcherQueue.h>
#include <dwmapi.h>
#include <windows.ui.composition.desktop.h>
#include <windows.ui.composition.interop.h>

#include "base/memory/ptr_util.h"
#include "base/win/core_winrt_util.h"
#include "base/win/scoped_hstring.h"

namespace rumba {

namespace {

namespace comp = ABI::Windows::UI::Composition;
using ABI::Windows::Foundation::TimeSpan;
using ABI::Windows::Foundation::Numerics::Vector2;
using ABI::Windows::Foundation::Numerics::Vector3;
using Microsoft::WRL::ComPtr;

// Composition necesita una cola de este tipo en el hilo. Va con los mensajes de
// Windows del hilo de la interfaz, y dura lo que el programa.
bool PrepararCola() {
  static const bool lista = [] {
    using Crear = HRESULT(WINAPI*)(DispatcherQueueOptions,
                                   PDISPATCHERQUEUECONTROLLER*);
    const HMODULE modulo = ::LoadLibraryExW(L"CoreMessaging.dll", nullptr,
                                            LOAD_LIBRARY_SEARCH_SYSTEM32);
    const auto crear =
        modulo ? reinterpret_cast<Crear>(::GetProcAddress(
                     modulo, "CreateDispatcherQueueController"))
               : nullptr;
    if (!crear) {
      return false;
    }
    PDISPATCHERQUEUECONTROLLER cola = nullptr;
    // Si ya había una en el hilo, falla, pero sirve la que hay.
    crear({sizeof(DispatcherQueueOptions), DQTYPE_THREAD_CURRENT, DQTAT_COM_NONE},
          &cola);
    return true;
  }();
  return lista;
}

// Uno para todo; se crea con el primero y no se borra.
comp::ICompositor* Compositor() {
  static comp::ICompositor* const compositor = []() -> comp::ICompositor* {
    if (!PrepararCola()) {
      return nullptr;
    }
    const auto clase = base::win::ScopedHString::Create(
        RuntimeClass_Windows_UI_Composition_Compositor);
    ComPtr<IInspectable> objeto;
    ComPtr<comp::ICompositor> creado;
    if (!clase.is_valid() ||
        FAILED(base::win::RoActivateInstance(clase.get(), &objeto)) ||
        FAILED(objeto.As(&creado))) {
      return nullptr;
    }
    return creado.Detach();
  }();
  return compositor;
}

void Animar(comp::IVisual* visual,
            const wchar_t* propiedad,
            float desde,
            float hasta,
            base::TimeDelta duracion) {
  comp::ICompositor* const compositor = Compositor();
  ComPtr<comp::IScalarKeyFrameAnimation> animacion;
  ComPtr<comp::ICubicBezierEasingFunction> curva;
  ComPtr<comp::ICompositionEasingFunction> curva_base;
  ComPtr<comp::IKeyFrameAnimation> tiempos;
  ComPtr<comp::ICompositionAnimation> animacion_base;
  ComPtr<comp::ICompositionObject> objeto;
  const auto nombre = base::win::ScopedHString::Create(propiedad);
  // La misma curva que el contenido (FAST_OUT_SLOW_IN).
  if (FAILED(compositor->CreateScalarKeyFrameAnimation(&animacion)) ||
      FAILED(compositor->CreateCubicBezierEasingFunction(
          Vector2{0.4f, 0.0f}, Vector2{0.2f, 1.0f}, &curva)) ||
      FAILED(curva.As(&curva_base)) || FAILED(animacion.As(&tiempos)) ||
      FAILED(animacion.As(&animacion_base)) ||
      FAILED(visual->QueryInterface(IID_PPV_ARGS(&objeto)))) {
    return;
  }
  animacion->InsertKeyFrame(0.0f, desde);
  animacion->InsertKeyFrameWithEasingFunction(1.0f, hasta, curva_base.Get());
  tiempos->put_Duration(TimeSpan{duracion.InMicroseconds() * 10});
  objeto->StartAnimation(nombre.get(), animacion_base.Get());
}

}  // namespace

// static
std::unique_ptr<Cristal> Cristal::Crear(HWND ventana) {
  comp::ICompositor* const compositor = Compositor();
  const BOOL si = TRUE;
  if (!compositor ||
      FAILED(::DwmSetWindowAttribute(ventana, DWMWA_USE_HOSTBACKDROPBRUSH, &si,
                                     sizeof(si)))) {
    return nullptr;
  }

  ComPtr<comp::Desktop::ICompositorDesktopInterop> escritorio;
  ComPtr<comp::Desktop::IDesktopWindowTarget> destino;
  ComPtr<comp::ICompositor3> compositor3;
  ComPtr<comp::ICompositor7> compositor7;
  ComPtr<comp::ICompositionBackdropBrush> detras;
  ComPtr<comp::ICompositionBrush> pincel;
  ComPtr<comp::ISpriteVisual> lamina;
  ComPtr<comp::ICompositionClip> recorte;
  auto cristal = base::WrapUnique(new Cristal());
  if (FAILED(compositor->QueryInterface(IID_PPV_ARGS(&escritorio))) ||
      FAILED(compositor->QueryInterface(IID_PPV_ARGS(&compositor3))) ||
      FAILED(compositor->QueryInterface(IID_PPV_ARGS(&compositor7))) ||
      FAILED(escritorio->CreateDesktopWindowTarget(ventana, FALSE, &destino)) ||
      FAILED(destino.As(&cristal->destino_)) ||
      FAILED(compositor3->CreateHostBackdropBrush(&detras)) ||
      FAILED(detras.As(&pincel)) ||
      FAILED(compositor->CreateSpriteVisual(&lamina)) ||
      FAILED(lamina->put_Brush(pincel.Get())) ||
      FAILED(lamina.As(&cristal->visual_)) ||
      FAILED(compositor7->CreateRectangleClip(&cristal->recorte_)) ||
      FAILED(cristal->recorte_.As(&recorte)) ||
      FAILED(cristal->visual_->put_Clip(recorte.Get())) ||
      FAILED(cristal->visual_->put_BorderMode(
          comp::CompositionBorderMode_Soft)) ||
      FAILED(cristal->destino_->put_Root(cristal->visual_.Get()))) {
    return nullptr;
  }
  return cristal;
}

Cristal::Cristal() = default;

Cristal::~Cristal() {
  if (destino_) {
    destino_->put_Root(nullptr);
  }
}

bool Cristal::Llenar() {
  ComPtr<comp::IVisual2> visual2;
  return SUCCEEDED(visual_.As(&visual2)) &&
         SUCCEEDED(visual_->put_Clip(nullptr)) &&
         SUCCEEDED(visual2->put_RelativeSizeAdjustment(Vector2{1.0f, 1.0f}));
}

void Cristal::Colocar(const gfx::RectF& sitio, float radio) {
  sitio_ = sitio;
  visual_->put_Offset(Vector3{sitio.x(), sitio.y(), 0.0f});
  visual_->put_Size(Vector2{sitio.width(), sitio.height()});
  recorte_->put_Right(sitio.width());
  recorte_->put_Bottom(sitio.height());
  const Vector2 esquina{radio, radio};
  recorte_->put_TopLeftRadius(esquina);
  recorte_->put_TopRightRadius(esquina);
  recorte_->put_BottomLeftRadius(esquina);
  recorte_->put_BottomRightRadius(esquina);
}

void Cristal::Aparecer(base::TimeDelta duracion, float subida) {
  Animar(visual_.Get(), L"Opacity", 0.0f, 1.0f, duracion);
  Animar(visual_.Get(), L"Offset.Y", sitio_.y() - subida, sitio_.y(), duracion);
}

}  // namespace rumba
