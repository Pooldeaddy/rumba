// Al terminar una descarga con un nombre que no dice nada, la IA de este
// equipo propone uno claro y Rumba pregunta antes de cambiarlo. Ver
// docs/descargas.md.

#ifndef RUMBA_DESCARGAS_RENOMBRAR_H_
#define RUMBA_DESCARGAS_RENOMBRAR_H_

class Profile;

namespace rumba::descargas {

// Empieza a mirar las descargas del perfil (una vez por perfil; nada en
// incógnito).
void Vigilar(Profile* perfil);

}  // namespace rumba::descargas

#endif  // RUMBA_DESCARGAS_RENOMBRAR_H_
