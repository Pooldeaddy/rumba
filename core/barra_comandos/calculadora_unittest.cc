#include "rumba/barra_comandos/calculadora.h"

#include "testing/gtest/include/gtest/gtest.h"

namespace rumba::barra_comandos {
namespace {

std::u16string T(const std::u16string& s) {
  auto r = Calcular(s, /*es=*/true);
  return r ? r->texto : u"-";
}

TEST(Calculadora, Cuentas) {
  EXPECT_EQ(T(u"2+3*4"), u"= 14");
  EXPECT_EQ(T(u"(1,5+2)^2"), u"= 12,25");
  EXPECT_EQ(T(u"10 / 4"), u"= 2,5");
  EXPECT_EQ(T(u"15% de 80"), u"= 12");
  EXPECT_EQ(T(u"80 + 10%"), u"= 88");
  EXPECT_EQ(T(u"3 x 4"), u"= 12");
  EXPECT_EQ(T(u"6 ÷ 3 ="), u"= 2");
  EXPECT_EQ(T(u"-2^2"), u"= -4");
  EXPECT_EQ(T(u"1/3"), u"= 0,3333333333");
}

TEST(Calculadora, NoEsCuenta) {
  EXPECT_EQ(T(u"42"), u"-");
  EXPECT_EQ(T(u"youtube.com"), u"-");
  EXPECT_EQ(T(u"1/0"), u"-");
  EXPECT_EQ(T(u"2+"), u"-");
  EXPECT_EQ(T(u"192.168.1.1"), u"-");
  EXPECT_EQ(T(u"hola"), u"-");
}

TEST(Calculadora, Unidades) {
  EXPECT_EQ(T(u"10 km en millas"), u"10 km = 6,2137 mi");
  EXPECT_EQ(T(u"70 °F a C"), u"70 °F = 21,1111 °C");
  EXPECT_EQ(T(u"1,5 kg en lb"), u"1,5 kg = 3,3069 lb");
  EXPECT_EQ(T(u"5gb to mb"), u"5 GB = 5000 MB");
  EXPECT_EQ(T(u"10 km en kg"), u"-");
}

}  // namespace
}  // namespace rumba::barra_comandos
