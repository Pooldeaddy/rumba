// Leer en voz alta la página (o lo seleccionado, o un PDF) con las voces del
// sistema: nada sale del equipo. Mientras lee, una píldora arriba con pausa y
// parar. Ver docs/voz.md.

#ifndef RUMBA_VOZ_VOZ_H_
#define RUMBA_VOZ_VOZ_H_

class BrowserWindowInterface;

namespace rumba::voz {

void LeerEnVozAlta(BrowserWindowInterface* ventana);
bool Leyendo();
void Parar();

}  // namespace rumba::voz

#endif  // RUMBA_VOZ_VOZ_H_
