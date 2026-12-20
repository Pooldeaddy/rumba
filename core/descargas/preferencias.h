#ifndef RUMBA_DESCARGAS_PREFERENCIAS_H_
#define RUMBA_DESCARGAS_PREFERENCIAS_H_

class PrefRegistrySimple;

namespace rumba::descargas {

// Si se proponen nombres para las descargas («Nunca» lo apaga).
inline constexpr char kPrefRenombrar[] = "rumba.descargas.renombrar";

void Registrar(PrefRegistrySimple* registro);

}  // namespace rumba::descargas

#endif  // RUMBA_DESCARGAS_PREFERENCIAS_H_
