#include <string>

#include "base/containers/span.h"
#include "base/time/time.h"
#include "rumba/sincro/almacen.h"
#include "rumba/sincro/cadena.h"
#include "testing/gtest/include/gtest/gtest.h"

namespace rumba::sincro {
namespace {

TEST(CadenaTest, ElCodigoDevuelveLaMismaCadena) {
  const Cadena cadena = Cadena::Nueva();
  const std::string codigo = cadena.Codigo();
  EXPECT_EQ(codigo.size(), 55u + 10u);  // 55 caracteres en 11 grupos.
  std::optional<Cadena> leida = Cadena::DeCodigo(codigo);
  ASSERT_TRUE(leida);
  EXPECT_EQ(leida->secreto(), cadena.secreto());
  EXPECT_EQ(leida->Sala(), cadena.Sala());
  EXPECT_EQ(cadena.Sala().size(), 64u);
}

TEST(CadenaTest, ElCodigoSeEscribeComoSea) {
  const Cadena cadena = Cadena::Nueva();
  std::string codigo = cadena.Codigo();
  std::string escrito;
  for (char c : codigo) {
    if (c == '-') {
      escrito += ' ';
    } else if (c == '0') {
      escrito += 'o';
    } else if (c == '1') {
      escrito += 'l';
    } else {
      escrito += static_cast<char>(tolower(c));
    }
  }
  std::optional<Cadena> leida = Cadena::DeCodigo(escrito);
  ASSERT_TRUE(leida);
  EXPECT_EQ(leida->secreto(), cadena.secreto());
}

TEST(CadenaTest, UnCodigoMalEscritoSeRechaza) {
  std::string codigo = Cadena::Nueva().Codigo();
  codigo[3] = codigo[3] == 'A' ? 'B' : 'A';
  EXPECT_FALSE(Cadena::DeCodigo(codigo));
  EXPECT_FALSE(Cadena::DeCodigo("ABC"));
  EXPECT_FALSE(Cadena::DeCodigo(""));
}

TEST(CadenaTest, SoloLaMismaCadenaDescifra) {
  const Cadena cadena = Cadena::Nueva();
  const std::string texto = "mis espacios";
  const auto cifrado = cadena.Cifrar(base::as_byte_span(texto));
  EXPECT_NE(cadena.Cifrar(base::as_byte_span(texto)), cifrado);  // nonce nuevo

  const auto descifrado = cadena.Descifrar(cifrado);
  ASSERT_TRUE(descifrado);
  EXPECT_EQ(std::string(descifrado->begin(), descifrado->end()), texto);

  EXPECT_FALSE(Cadena::Nueva().Descifrar(cifrado));
  auto alterado = cifrado;
  alterado.back() ^= 1;
  EXPECT_FALSE(cadena.Descifrar(alterado));
}

// Pasa a `destino` lo que le falta de `origen`, como al conectarse.
void PonerAlDia(const Almacen& origen, Almacen& destino) {
  for (const Registro& registro : origen.QueLeFalta(destino.vector())) {
    destino.Mezclar(registro);
  }
}

TEST(AlmacenTest, CosasDistintasNoChocan) {
  Almacen portatil("portatil"), sobremesa("sobremesa");
  portatil.Cambiar("ajuste", "paleta", "azul");
  sobremesa.Cambiar("ajuste", "pestanas", "arriba");
  PonerAlDia(portatil, sobremesa);
  PonerAlDia(sobremesa, portatil);
  for (Almacen* a : {&portatil, &sobremesa}) {
    EXPECT_EQ(*a->Buscar("ajuste", "paleta")->valor, "azul");
    EXPECT_EQ(*a->Buscar("ajuste", "pestanas")->valor, "arriba");
  }
}

TEST(AlmacenTest, LoMismoEnDosSitiosGanaElMasReciente) {
  Almacen portatil("portatil"), sobremesa("sobremesa");
  portatil.Cambiar("ajuste", "paleta", "azul");
  PonerAlDia(portatil, sobremesa);
  // El sobremesa cambia después de haber visto el cambio del portátil.
  sobremesa.Cambiar("ajuste", "paleta", "verde");
  PonerAlDia(sobremesa, portatil);
  PonerAlDia(portatil, sobremesa);
  EXPECT_EQ(*portatil.Buscar("ajuste", "paleta")->valor, "verde");
  EXPECT_EQ(*sobremesa.Buscar("ajuste", "paleta")->valor, "verde");
}

TEST(AlmacenTest, SinVerseLosDosAcabanIgual) {
  Almacen a("a"), b("b");
  a.Cambiar("ajuste", "paleta", "azul");
  b.Cambiar("ajuste", "paleta", "verde");
  PonerAlDia(a, b);
  PonerAlDia(b, a);
  EXPECT_EQ(*a.Buscar("ajuste", "paleta")->valor,
            *b.Buscar("ajuste", "paleta")->valor);
}

TEST(AlmacenTest, BorrarYDespuesCambiarConserva) {
  Almacen portatil("portatil"), movil("movil");
  portatil.Cambiar("carpeta", "c1", "Viaje");
  PonerAlDia(portatil, movil);
  portatil.Borrar("carpeta", "c1");
  // El otro la cambia más tarde (su reloj va por delante).
  movil.Cambiar("ajuste", "x", "1");
  movil.Cambiar("carpeta", "c1", "Viaje a Lisboa");
  PonerAlDia(portatil, movil);
  PonerAlDia(movil, portatil);
  ASSERT_FALSE(portatil.Buscar("carpeta", "c1")->borrado());
  EXPECT_EQ(*portatil.Buscar("carpeta", "c1")->valor, "Viaje a Lisboa");
}

TEST(AlmacenTest, UnBorradoNoResucita) {
  Almacen a("a"), b("b");
  a.Cambiar("carpeta", "c1", "Viaje");
  PonerAlDia(a, b);
  b.Borrar("carpeta", "c1");
  PonerAlDia(b, a);
  PonerAlDia(a, b);
  EXPECT_TRUE(a.Buscar("carpeta", "c1")->borrado());
  EXPECT_TRUE(b.Buscar("carpeta", "c1")->borrado());
}

TEST(AlmacenTest, SoloSeMandaLoQueFalta) {
  Almacen a("a"), b("b");
  a.Cambiar("ajuste", "1", "x");
  a.Cambiar("ajuste", "2", "y");
  PonerAlDia(a, b);
  EXPECT_TRUE(a.QueLeFalta(b.vector()).empty());
  a.Cambiar("ajuste", "3", "z");
  ASSERT_EQ(a.QueLeFalta(b.vector()).size(), 1u);
  EXPECT_EQ(a.QueLeFalta(b.vector())[0].id, "3");
}

TEST(AlmacenTest, UnCambioIgualNoSeManda) {
  Almacen a("a");
  EXPECT_TRUE(a.Cambiar("ajuste", "1", "x"));
  EXPECT_FALSE(a.Cambiar("ajuste", "1", "x"));
}

TEST(AlmacenTest, SeGuardaYSeLee) {
  Almacen a("a");
  a.Cambiar("ajuste", "1", "x");
  a.Cambiar("carpeta", "c", "y");
  a.Borrar("carpeta", "c", base::Time::Now());
  Almacen leido("a");
  leido.CargarDeValor(a.AValor());
  EXPECT_EQ(leido.size(), 2u);
  EXPECT_EQ(*leido.Buscar("ajuste", "1")->valor, "x");
  EXPECT_TRUE(leido.Buscar("carpeta", "c")->borrado());
  // El reloj sigue por donde iba: lo nuevo gana a lo guardado.
  const auto nuevo = leido.Cambiar("ajuste", "1", "z");
  ASSERT_TRUE(nuevo);
  EXPECT_GT(nuevo->marca, a.Buscar("ajuste", "1")->marca);
}

TEST(AlmacenTest, LasLapidasViejasSeOlvidan) {
  Almacen a("a");
  a.Cambiar("carpeta", "c", "y");
  const base::Time hace_un_ano = base::Time::Now() - base::Days(365);
  a.Borrar("carpeta", "c", hace_un_ano);
  a.OlvidarLapidas(base::Time::Now() - base::Days(90));
  EXPECT_EQ(a.Buscar("carpeta", "c"), nullptr);
}

}  // namespace
}  // namespace rumba::sincro
