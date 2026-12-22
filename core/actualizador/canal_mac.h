// Canal de actualizaciones en Mac: una preferencia de la aplicación, que el
// navegador pasa al actualizador al registrarse (parche 0017, en
// chrome/browser/updater/browser_updater_client_mac.mm). En Windows va en el
// registro: registro.h. Ver docs/actualizaciones.md.

#ifndef RUMBA_ACTUALIZADOR_CANAL_MAC_H_
#define RUMBA_ACTUALIZADOR_CANAL_MAC_H_

#include <CoreFoundation/CoreFoundation.h>

namespace rumba::actualizador {

inline bool CanalBeta() {
  return CFPreferencesGetAppBooleanValue(CFSTR("RumbaCanalBeta"),
                                         kCFPreferencesCurrentApplication,
                                         nullptr);
}

inline void PonerCanalBeta(bool beta) {
  CFPreferencesSetAppValue(CFSTR("RumbaCanalBeta"),
                           beta ? kCFBooleanTrue : kCFBooleanFalse,
                           kCFPreferencesCurrentApplication);
  CFPreferencesAppSynchronize(kCFPreferencesCurrentApplication);
}

}  // namespace rumba::actualizador

#endif  // RUMBA_ACTUALIZADOR_CANAL_MAC_H_
