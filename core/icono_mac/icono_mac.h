// El icono de Rumba en el Dock y al cambiar de aplicación, mientras está
// abierta: el blanco, el oscuro o el original. Con Rumba cerrada se ve el del
// paquete (el blanco y, desde macOS 26, el oscuro con el sistema en oscuro).

#ifndef RUMBA_ICONO_MAC_ICONO_MAC_H_
#define RUMBA_ICONO_MAC_ICONO_MAC_H_

namespace rumba::icono_mac {

// Los valores de la preferencia kPrefIconoMac (rumba/aspecto/aspecto.h).
enum class Icono {
  kAutomatico = 0,  // El blanco o el oscuro, según el sistema.
  kBlanco = 1,
  kOscuro = 2,
  kOriginal = 3,
  // El 4 fue el blanco con la ola grande, en la 1916. Vale como el blanco.
};

// Lo pone. Un valor desconocido es como el automático.
void Poner(int icono);

}  // namespace rumba::icono_mac

#endif  // RUMBA_ICONO_MAC_ICONO_MAC_H_
