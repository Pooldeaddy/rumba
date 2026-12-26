#include "rumba/novedades/versiones.h"

#include "base/version.h"
#include "build/build_config.h"
#include "testing/gtest/include/gtest/gtest.h"

namespace rumba::novedades {
namespace {

constexpr Textos kTexto = {u"a", u"a", u"a", u"a"};
constexpr Punto kUno[] = {{Solo::kTodos, kTexto, kTexto}};
constexpr Punto kDos[] = {{Solo::kTodos, kTexto, kTexto},
                          {Solo::kTodos, kTexto, kTexto}};
constexpr Punto kDeCadaSistema[] = {{Solo::kWindows, kTexto, kTexto},
                                    {Solo::kMac, kTexto, kTexto}};
constexpr Version kTabla[] = {
    {"161.0.8300.1201", kUno, {}},
    {"160.0.8195.1915", kDos, kUno},
    {"160.0.8195.1914", kDos, kDos},
    {"160.0.8195.1913", {}, kDos},
};

std::string Lista(const char* ultima, const char* creado, const char* actual) {
  std::string texto;
  for (const Version* v : Pendientes(kTabla, ultima, creado, actual)) {
    texto += NombreCorto(v->version) + " ";
  }
  return texto;
}

TEST(NovedadesTest, SoloLoQueNoHaVisto) {
  EXPECT_EQ("1915 ", Lista("160.0.8195.1914", "1.0.0.0", "160.0.8195.1915"));
  EXPECT_EQ("1915 1914 ",
            Lista("160.0.8195.1913", "1.0.0.0", "160.0.8195.1915"));
  EXPECT_EQ("", Lista("160.0.8195.1915", "1.0.0.0", "160.0.8195.1915"));
}

TEST(NovedadesTest, ConOtroChromiumElUltimoNumeroPuedeBajar) {
  EXPECT_EQ("1201 ", Lista("160.0.8195.1915", "1.0.0.0", "161.0.8300.1201"));
}

TEST(NovedadesTest, LaPrimeraVezSoloLaMasNueva) {
  EXPECT_EQ("1915 ", Lista("", "1.0.0.0", "160.0.8195.1915"));
  EXPECT_EQ("1915 ", Lista("", "160.0.8195.1914", "160.0.8195.1915"));
}

TEST(NovedadesTest, NadaEnUnPerfilNuevoNiAlBajarDeVersion) {
  EXPECT_EQ("", Lista("", "160.0.8195.1915", "160.0.8195.1915"));
  EXPECT_EQ("", Lista("160.0.8195.1915", "1.0.0.0", "160.0.8195.1914"));
  EXPECT_EQ("", Lista("", "", "160.0.8195.1915"));
}

TEST(NovedadesTest, UnaVersionSinNovedadesNoRepiteLasAnteriores) {
  EXPECT_EQ("", Lista("160.0.8195.1915", "1.0.0.0", "160.0.8195.1916"));
}

TEST(NovedadesTest, DesarrolloCuentaComoLaMasNueva) {
  EXPECT_EQ("161.0.8300.1201", VersionActual(kTabla, "160.0.8195.19"));
  EXPECT_EQ("160.0.8195.1914", VersionActual(kTabla, "160.0.8195.1914"));
}

TEST(NovedadesTest, LoQueCabeEnLaVentanita) {
  Resumen r = Resumir({&kTabla[1]});
  EXPECT_EQ(2u, r.puntos.size());
  EXPECT_EQ(0, r.mas_nuevo);
  EXPECT_EQ(1, r.mas_corregido);
  r = Resumir({&kTabla[1], &kTabla[2]});
  EXPECT_EQ(3u, r.puntos.size());
  EXPECT_EQ(1, r.mas_nuevo);
  EXPECT_EQ(3, r.mas_corregido);
  r = Resumir({&kTabla[3]});
  EXPECT_EQ(2u, r.puntos.size());
  EXPECT_EQ(0, r.mas_nuevo + r.mas_corregido);
}

TEST(NovedadesTest, SoloLoDeEsteSistema) {
  const Version version = {"1.0.0.100", kDeCadaSistema, {}};
  EXPECT_EQ(1u, Resumir({&version}).puntos.size());
}

TEST(NovedadesTest, UnaVersionSoloDelOtroSistemaNoSale) {
#if BUILDFLAG(IS_MAC)
  static constexpr Punto kDelOtro[] = {{Solo::kWindows, kTexto, kTexto}};
#else
  static constexpr Punto kDelOtro[] = {{Solo::kMac, kTexto, kTexto}};
#endif
  static constexpr Version kConOtra[] = {
      {"160.0.8195.1917", kDelOtro, kDelOtro},
      {"160.0.8195.1916", kDos, kDelOtro},
  };
  EXPECT_TRUE(Pendientes(kConOtra, "160.0.8195.1916", "1.0.0.0",
                         "160.0.8195.1917")
                  .empty());
  const std::vector<const Version*> desde_antes = Pendientes(
      kConOtra, "160.0.8195.1915", "1.0.0.0", "160.0.8195.1917");
  ASSERT_EQ(1u, desde_antes.size());
  EXPECT_STREQ("160.0.8195.1916", desde_antes[0]->version);
  EXPECT_EQ(1u,
            Pendientes(kConOtra, "", "1.0.0.0", "160.0.8195.1917").size());
}

TEST(NovedadesTest, LosTextosDeVerdadEstanEnOrden) {
  ASSERT_FALSE(Todas().empty());
  base::Version anterior;
  for (const Version& v : Todas()) {
    const base::Version version(v.version);
    ASSERT_TRUE(version.IsValid()) << v.version;
    if (anterior.IsValid()) {
      EXPECT_GT(anterior, version);
    }
    anterior = version;
  }
}

}  // namespace
}  // namespace rumba::novedades
