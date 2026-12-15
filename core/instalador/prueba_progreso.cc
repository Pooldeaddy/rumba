// Enseña la ventana de progreso del instalador sin instalar nada.
#include <windows.h>

#include <string_view>

#include "base/at_exit.h"
#include "base/threading/platform_thread.h"
#include "base/time/time.h"
#include "rumba/instalador/progreso.h"

int WINAPI wWinMain(HINSTANCE, HINSTANCE, wchar_t* argumentos, int) {
  using rumba::instalador::Fase;
  using rumba::instalador::Final;
  base::AtExitManager al_salir;
  const bool error = std::wstring_view(argumentos) == L"error";

  rumba::instalador::Mostrar(/*icono=*/1);
  for (Fase fase :
       {Fase::kPreparar, Fase::kDescomprimir, Fase::kCopiar, Fase::kInstalar,
        Fase::kAccesos, Fase::kRegistrar, Fase::kLimpiar}) {
    rumba::instalador::PonerFase(fase);
    base::PlatformThread::Sleep(base::Seconds(2));
    if (error && fase == Fase::kInstalar) {
      rumba::instalador::PonerFase(Fase::kDeshacer);
      base::PlatformThread::Sleep(base::Seconds(2));
      rumba::instalador::Terminar(Final::kError);
      return 1;
    }
  }
  rumba::instalador::PonerFase(Fase::kAbrir);
  rumba::instalador::Terminar(Final::kBien);
  return 0;
}
