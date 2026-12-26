#include "rumba/webs_frecuentes/webs_frecuentes.h"

#include "testing/gtest/include/gtest/gtest.h"

namespace rumba {
namespace {

history::MostVisitedURL Visitada(const char* url, double uso) {
  history::MostVisitedURL visitada(GURL(url), u"");
  visitada.score = uso;
  return visitada;
}

TEST(WebsFrecuentesTest, LaMasUsadaConSuPortada) {
  WebsFrecuentes webs;
  webs.Poner({Visitada("https://www.youtube.com/watch?v=1", 3),
              Visitada("https://www.youtube.com/", 4),
              Visitada("https://youth.example/", 5),
              Visitada("http://localhost:8080/", 99),
              Visitada("https://elpais.com/", 1)});
  for (const char16_t* texto : {u"yo", u"you", u"YouTube", u"www.you",
                                u"youtube.com"}) {
    const auto web = webs.Mejor(texto);
    ASSERT_TRUE(web);
    EXPECT_EQ(web->host, "youtube.com");
    EXPECT_EQ(web->direccion, GURL("https://www.youtube.com/"));
  }
  EXPECT_EQ(webs.Mejor(u"yout")->host, "youtube.com");
  EXPECT_EQ(webs.Mejor(u"youth")->host, "youth.example");
}

TEST(WebsFrecuentesTest, LoQueNoEsUnaWeb) {
  WebsFrecuentes webs;
  webs.Poner({Visitada("https://www.youtube.com/", 4)});
  for (const char16_t* texto :
       {u"", u"y", u"tube", u"you tube", u"youtube.com/", u"ww", u"www.",
        u"yoú", u"https://you"}) {
    EXPECT_FALSE(webs.Mejor(texto)) << texto;
  }
}

}  // namespace
}  // namespace rumba
