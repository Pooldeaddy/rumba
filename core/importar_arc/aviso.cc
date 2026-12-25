#include "rumba/importar_arc/aviso.h"

#include "base/containers/flat_set.h"
#include "base/no_destructor.h"

namespace rumba::importar_arc {
namespace {

base::flat_set<const void*>& Peticiones() {
  static base::NoDestructor<base::flat_set<const void*>> peticiones;
  return *peticiones;
}

base::RepeatingClosureList& Avisos() {
  static base::NoDestructor<base::RepeatingClosureList> avisos;
  return *avisos;
}

AccionVentana g_exportar = nullptr;
AccionVentana g_importar = nullptr;
AccionVentana g_recuperar = nullptr;
AccionMarcadores g_marcadores = nullptr;
AccionZen g_zen = nullptr;

}  // namespace

void RegistrarArchivo(AccionVentana exportar,
                      AccionVentana importar,
                      AccionVentana recuperar) {
  g_exportar = exportar;
  g_importar = importar;
  g_recuperar = recuperar;
}

void ExportarArchivo(BrowserWindowInterface* ventana) {
  if (g_exportar) {
    g_exportar(ventana);
  }
}

void ImportarArchivo(BrowserWindowInterface* ventana) {
  if (g_importar) {
    g_importar(ventana);
  }
}

void RecuperarArchivo(BrowserWindowInterface* ventana) {
  if (g_recuperar) {
    g_recuperar(ventana);
  }
}

void RegistrarMarcadores(AccionMarcadores accion) {
  g_marcadores = accion;
}

void MarcadoresACarpetas(Profile* perfil, int64_t carpeta) {
  if (g_marcadores) {
    g_marcadores(perfil, carpeta);
  }
}

void RegistrarZen(AccionZen accion) {
  g_zen = accion;
}

void ImportarZen(Profile* perfil, const base::FilePath& carpeta) {
  if (g_zen) {
    g_zen(perfil, carpeta);
  }
}

void Pedir(const void* perfil) {
  Peticiones().insert(perfil);
  Avisos().Notify();
}

bool Tomar(const void* perfil) {
  return Peticiones().erase(perfil) > 0;
}

base::CallbackListSubscription AlPedir(base::RepeatingClosure aviso) {
  return Avisos().Add(std::move(aviso));
}

}  // namespace rumba::importar_arc
