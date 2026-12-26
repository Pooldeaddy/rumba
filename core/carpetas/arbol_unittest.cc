#include "rumba/carpetas/arbol.h"

#include <string>
#include <vector>

#include "base/strings/string_number_conversions.h"
#include "testing/gtest/include/gtest/gtest.h"

namespace rumba::carpetas {
namespace {

// «1 a(2 b()) 3»: las pestañas, por su número; las carpetas, por su nombre.
std::string Texto(const Arbol& arbol) {
  std::string texto;
  for (const Nodo& nodo : arbol) {
    if (!texto.empty()) {
      texto += " ";
    }
    texto += nodo.clave.es_carpeta()
                 ? nodo.clave.carpeta + "(" + Texto(nodo.hijos) + ")"
                 : base::NumberToString(nodo.clave.pestana);
  }
  return texto;
}

Fila Pestana(int numero, const std::string& padre, int y) {
  return {.tipo = Fila::Tipo::kPestana,
          .clave = {.pestana = numero},
          .padre = padre,
          .y = y,
          .alto = 30};
}

Fila Carpeta(const std::string& id, const std::string& padre, int y) {
  return {.tipo = Fila::Tipo::kCarpeta,
          .clave = {.carpeta = id},
          .padre = padre,
          .y = y,
          .alto = 30};
}

Fila Linea(int y) {
  return {.tipo = Fila::Tipo::kLinea, .y = y, .alto = 12};
}

Fila Dia(int numero, int y) {
  return {.tipo = Fila::Tipo::kDia,
          .clave = {.pestana = numero},
          .y = y,
          .alto = 30};
}

}  // namespace

TEST(RumbaArbol, CarpetasDentroDeCarpetas) {
  EXPECT_EQ(Texto(Rehacer({}, {{1, ""}, {2, "a"}, {3, "b"}, {4, ""}},
                          {{"a", ""}, {"b", "a"}})),
            "1 a(2 b(3)) 4");
}

TEST(RumbaArbol, LasPestanasDeUnaCarpetaVanJuntas) {
  // Una suelta entre dos de la carpeta queda detrás de ella.
  const Arbol arbol =
      Rehacer({}, {{1, "a"}, {2, ""}, {3, "a"}}, {{"a", ""}});
  EXPECT_EQ(Texto(arbol), "a(1 3) 2");
  EXPECT_EQ(Pestanas(arbol), (std::vector<int>{1, 3, 2}));
}

TEST(RumbaArbol, LasVaciasSeQuedanEnSuSitio) {
  const std::vector<CarpetaDelArbol> carpetas = {{"a", ""}, {"v", ""}};
  Arbol arbol = Rehacer({}, {{1, ""}, {2, "a"}, {3, ""}}, carpetas);
  EXPECT_EQ(Texto(arbol), "1 a(2) 3 v()");
  std::optional<Nodo> vacia = Quitar(arbol, {.carpeta = "v"});
  ASSERT_TRUE(vacia);
  Poner(arbol, std::move(*vacia), "", Clave{.carpeta = "a"});
  EXPECT_EQ(Texto(arbol), "1 v() a(2) 3");
  // Aunque lo de delante se cierre.
  EXPECT_EQ(Texto(Rehacer(arbol, {{1, ""}, {2, "a"}, {3, ""}}, carpetas)),
            "1 v() a(2) 3");
  arbol = Rehacer(arbol, {{2, "a"}, {3, ""}}, carpetas);
  EXPECT_EQ(Texto(arbol), "v() a(2) 3");
  // Y una que se queda sin pestañas no desaparece.
  arbol = Rehacer(arbol, {{3, ""}}, carpetas);
  EXPECT_EQ(Texto(arbol), "v() a() 3");
  EXPECT_EQ(Texto(Rehacer(arbol, {}, carpetas)), "v() a()");
}

TEST(RumbaArbol, VaciasAlRecuperarLaSesion) {
  EXPECT_EQ(Texto(Rehacer({}, {{1, ""}, {2, "a"}, {3, ""}},
                          {{"v", "", 0},
                           {"a", "", 1},
                           {"w", "a", 1},
                           {"x", "", 2},
                           {"y", "", 3}})),
            "v() 1 a(w() 2) x() 3 y()");
}

TEST(RumbaArbol, PadresPerdidosOEnCirculo) {
  EXPECT_EQ(Texto(Rehacer({}, {{1, "a"}, {2, "nada"}}, {{"a", "falta"}})),
            "a(1) 2");
  const Arbol arbol = Rehacer({}, {{1, "a"}}, {{"a", "b"}, {"b", "a"}});
  EXPECT_EQ(Aplanar(arbol).size(), 3u);
}

// a(1 b(2)) línea 9, a 32 de una fila a otra.
TEST(RumbaArbol, SoltarEnCadaNivel) {
  const std::vector<Fila> filas = {
      Carpeta("a", "", 0),    Pestana(1, "a", 32), Carpeta("b", "a", 64),
      Pestana(2, "b", 96),    Pestana(3, "", 128), Linea(160),
      Dia(9, 174),
  };
  auto en = [&](int arriba) {
    return ElegirDestino(filas, arriba, std::nullopt);
  };
  EXPECT_EQ(en(-5), (Destino{true, "", Clave{.carpeta = "a"}}));
  // Bajo la cabecera de «a», ya dentro.
  EXPECT_EQ(en(32), (Destino{true, "a", Clave{.pestana = 1}}));
  EXPECT_EQ(en(64), (Destino{true, "a", Clave{.carpeta = "b"}}));
  EXPECT_EQ(en(96), (Destino{true, "b", Clave{.pestana = 2}}));
  // Tras la última de «b»: en «b», en «a» o fuera, según se baja.
  EXPECT_EQ(en(113), (Destino{true, "b", std::nullopt}));
  EXPECT_EQ(en(127), (Destino{true, "a", std::nullopt}));
  EXPECT_EQ(en(140), (Destino{true, "", Clave{.pestana = 3}}));
  // Antes y después de la línea.
  EXPECT_EQ(en(155), (Destino{true, "", std::nullopt}));
  EXPECT_EQ(en(170), (Destino{false, "", Clave{.pestana = 9}}));
  EXPECT_EQ(en(300), (Destino{false, "", std::nullopt}));
}

TEST(RumbaArbol, LoQueYaEstaDentroTardaEnSalir) {
  const std::vector<Fila> filas = {Carpeta("a", "", 0), Pestana(1, "a", 32),
                                   Pestana(2, "", 64)};
  const Destino dentro{true, "a", std::nullopt};
  const Destino fuera{true, "", Clave{.pestana = 2}};
  EXPECT_EQ(ElegirDestino(filas, 64, dentro), dentro);
  EXPECT_EQ(ElegirDestino(filas, 64, fuera), fuera);
  EXPECT_EQ(ElegirDestino(filas, 76, dentro), fuera);
  EXPECT_EQ(ElegirDestino(filas, 49, fuera), dentro);
}

TEST(RumbaArbol, EnUnaCarpetaPlegadaNoSeEntra) {
  std::vector<Fila> filas = {Carpeta("a", "", 0), Pestana(2, "", 32)};
  // Vacía y abierta, se entra por arriba.
  EXPECT_EQ(ElegirDestino(filas, 17, std::nullopt),
            (Destino{true, "a", std::nullopt}));
  filas[0].plegada = true;
  EXPECT_EQ(ElegirDestino(filas, 17, std::nullopt),
            (Destino{true, "", Clave{.pestana = 2}}));
}

// a(1 b()) línea 9: se llega a cada nivel y en la línea no se duda.
TEST(RumbaArbol, SoltarEnUnaVaciaDeDentro) {
  const std::vector<Fila> filas = {
      Carpeta("a", "", 0), Pestana(1, "a", 32), Carpeta("b", "a", 64),
      Linea(96),           Dia(9, 110),
  };
  std::optional<Destino> ahora;
  std::vector<std::string> pasos;
  for (int arriba = 50; arriba < 130; ++arriba) {
    ahora = ElegirDestino(filas, arriba, ahora);
    const std::string paso = !ahora->fijada           ? "día"
                             : ahora->antes_de        ? "antes"
                             : ahora->padre.empty()   ? "fuera"
                                                      : ahora->padre;
    if (pasos.empty() || pasos.back() != paso) {
      pasos.push_back(paso);
    }
    EXPECT_EQ(ElegirDestino(filas, arriba, ahora), *ahora) << arriba;
  }
  EXPECT_EQ(pasos,
            (std::vector<std::string>{"antes", "b", "a", "fuera", "día"}));
}

// a(1 2 3) 4: dónde se queda la copia de una que se hace favorita.
TEST(RumbaArbol, SitioDeUnaFijada) {
  Arbol arbol;
  Poner(arbol, Nodo(Clave{.carpeta = "a"}), "", std::nullopt);
  for (int pestana : {1, 2, 3}) {
    Poner(arbol, Nodo(Clave{.pestana = pestana}), "a", std::nullopt);
  }
  Poner(arbol, Nodo(Clave{.pestana = 4}), "", std::nullopt);

  EXPECT_EQ(SitioDe(arbol, {.pestana = 1}, {}),
            (Destino{true, "a", Clave{.pestana = 2}}));
  EXPECT_EQ(SitioDe(arbol, {.pestana = 1}, {{.pestana = 1}, {.pestana = 2}}),
            (Destino{true, "a", Clave{.pestana = 3}}));
  EXPECT_EQ(SitioDe(arbol, {.pestana = 3}, {}),
            (Destino{true, "a", std::nullopt}));
  EXPECT_EQ(SitioDe(arbol, {.pestana = 4}, {}),
            (Destino{true, "", std::nullopt}));
  EXPECT_EQ(SitioDe(arbol, {.pestana = 9}, {}), std::nullopt);
}

// Una carpeta cerrada de 0 a 32, arrastrando una fila de 32: subiendo y
// bajando se pasa por dentro antes de saltarla.
TEST(RumbaArbol, EncimaDeUnaCerrada) {
  Fila cerrada = Carpeta("a", "", 0);
  cerrada.plegada = true;
  cerrada.alto = 32;
  // Desde abajo, con el hueco detrás.
  EXPECT_FALSE(EncimaDe(cerrada, 0, 20));
  EXPECT_TRUE(EncimaDe(cerrada, 0, 16));
  EXPECT_TRUE(EncimaDe(cerrada, 0, -8));
  EXPECT_FALSE(EncimaDe(cerrada, 0, -9));
  // Desde arriba, con el hueco delante.
  EXPECT_FALSE(EncimaDe(cerrada, 32, 15));
  EXPECT_TRUE(EncimaDe(cerrada, 32, 16));
  EXPECT_TRUE(EncimaDe(cerrada, 32, 40));
  EXPECT_FALSE(EncimaDe(cerrada, 32, 41));
}

TEST(RumbaArbol, SinNadaFijado) {
  const std::vector<Fila> filas = {Linea(0), Dia(1, 14)};
  EXPECT_EQ(ElegirDestino(filas, -3, std::nullopt),
            (Destino{true, "", std::nullopt}));
  EXPECT_EQ(ElegirDestino(filas, 12, std::nullopt),
            (Destino{false, "", Clave{.pestana = 1}}));
}

}  // namespace rumba::carpetas
