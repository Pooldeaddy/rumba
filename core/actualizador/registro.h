// Claves del registro de Windows del actualizador de Rumba (chrome/updater con
// updater_company_short_name = "Codingvibe", chrome/updater/branding.gni). El
// actualizador solo actualiza las apps que tienen su clave en Clients, y lee
// el canal («ap») de ClientState. Ver docs/actualizaciones.md.

#ifndef RUMBA_ACTUALIZADOR_REGISTRO_H_
#define RUMBA_ACTUALIZADOR_REGISTRO_H_

namespace rumba::actualizador {

inline constexpr wchar_t kClaveClients[] =
    L"Software\\Codingvibe\\Update\\Clients\\";
inline constexpr wchar_t kClaveClientState[] =
    L"Software\\Codingvibe\\Update\\ClientState\\";

// Valores de «ap» de cada canal. El servidor da la versión beta si «ap»
// contiene «beta». No puede quedar vacío: el actualizador ignora un «ap»
// vacío y seguiría con el anterior.
inline constexpr wchar_t kCanalBeta[] = L"beta";
inline constexpr wchar_t kCanalEstable[] = L"estable";

}  // namespace rumba::actualizador

#endif  // RUMBA_ACTUALIZADOR_REGISTRO_H_
