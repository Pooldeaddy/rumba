// Pestañas archivadas: las que Rumba ha cerrado por llevar tiempo sin usarse,
// o las que se han quitado con «Limpiar». Se guardan la dirección, el título,
// el espacio y cuándo, para poder volver a abrirlas. Ver docs/archivo.md.

#ifndef RUMBA_ARCHIVO_ARCHIVO_H_
#define RUMBA_ARCHIVO_ARCHIVO_H_

#include <string>
#include <vector>

#include "base/callback_list.h"
#include "base/functional/callback.h"
#include "base/time/time.h"

class GURL;
class PrefRegistrySimple;

namespace content {
class BrowserContext;
}

namespace rumba::archivo {

// Horas sin usar una pestaña para archivarla; 0, nunca.
inline constexpr char kPrefHoras[] = "rumba.archivo.horas";
// Desde cuándo está encendido: lo anterior no cuenta, para no archivarlo todo
// de golpe al encenderlo o al actualizar.
inline constexpr char kPrefDesde[] = "rumba.archivo.desde";

void RegistrarPreferencias(PrefRegistrySimple* registro);

struct Archivada {
  std::string id;
  std::string titulo;
  std::string url;
  std::string espacio;
  base::Time fecha;
};

// Solo guarda webs; las páginas internas no hacen falta.
void Anadir(content::BrowserContext* contexto,
            const std::u16string& titulo,
            const GURL& url,
            const std::u16string& espacio);

// De la más reciente a la más antigua.
void Obtener(content::BrowserContext* contexto,
             base::OnceCallback<void(std::vector<Archivada>)> listo);

void Quitar(content::BrowserContext* contexto,
            const std::vector<std::string>& ids);
void Vaciar(content::BrowserContext* contexto);
// Al borrar el historial de navegación.
void BorrarEntre(content::BrowserContext* contexto,
                 base::Time desde,
                 base::Time hasta);

base::CallbackListSubscription AlCambiar(content::BrowserContext* contexto,
                                         base::RepeatingClosure aviso);

}  // namespace rumba::archivo

#endif  // RUMBA_ARCHIVO_ARCHIVO_H_
