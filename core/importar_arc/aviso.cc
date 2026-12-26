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
AccionVentana g_exportar_html = nullptr;
AccionVentana g_traer_marcadores = nullptr;
AccionMarcadores g_marcadores = nullptr;
AccionZen g_zen = nullptr;

}  // namespace

void RegistrarArchivo(AccionVentana exportar,
                      AccionVentana importar,
                      AccionVentana recuperar,
                      AccionVentana exportar_html,
                      AccionVentana traer_marcadores) {
  g_exportar = exportar;
  g_importar = importar;
  g_recuperar = recuperar;
  g_exportar_html = exportar_html;
  g_traer_marcadores = traer_marcadores;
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

void ExportarHtml(BrowserWindowInterface* ventana) {
  if (g_exportar_html) {
    g_exportar_html(ventana);
  }
}

void TraerMarcadores(BrowserWindowInterface* ventana) {
  if (g_traer_marcadores) {
    g_traer_marcadores(ventana);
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
