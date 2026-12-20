#ifndef RUMBA_BARRA_COMANDOS_CALCULADORA_H_
#define RUMBA_BARRA_COMANDOS_CALCULADORA_H_

#include <optional>
#include <string>

// La calculadora de la barra de comandos: cuentas («2+3*4», «15% de 80»,
// «(1,5+2)^2») y unidades («10 km en millas», «70 °F a C»). Todo en el
// equipo, sin preguntar a ningún buscador. Ver docs/barra-comandos.md.
namespace rumba::barra_comandos {

struct Resultado {
  // Lo que se enseña: «= 14» o «10 km = 6,214 mi».
  std::u16string texto;
  // Lo que se copia: «14» o «6,214».
  std::u16string valor;
};

// Vacío si lo escrito no es una cuenta ni una conversión. `es`: con coma
// decimal y los nombres en español.
std::optional<Resultado> Calcular(const std::u16string& escrito, bool es);

}  // namespace rumba::barra_comandos

#endif  // RUMBA_BARRA_COMANDOS_CALCULADORA_H_
