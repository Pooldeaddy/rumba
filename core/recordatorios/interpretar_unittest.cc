#include "rumba/recordatorios/interpretar.h"

#include "base/strings/utf_string_conversions.h"
#include "testing/gtest/include/gtest/gtest.h"

namespace rumba::recordatorios {
namespace {

// Miércoles 16 de diciembre de 2026, 14:00 (hora local).
base::Time Ahora() {
  base::Time::Exploded e = {};
  e.year = 2026;
  e.month = 12;
  e.day_of_month = 16;
  e.day_of_week = 3;
  e.hour = 14;
  base::Time t;
  EXPECT_TRUE(base::Time::FromLocalExploded(e, &t));
  return t;
}

base::Time::Exploded Partido(base::Time t) {
  base::Time::Exploded e;
  t.LocalExplode(&e);
  return e;
}

struct Caso {
  const char* texto;
  const char* que;
  int mes, dia, hora, minuto;
};

TEST(InterpretarTest, Casos) {
  const Caso casos[] = {
      {"recuérdame llamar a Ana mañana a las 5", "llamar a Ana", 12, 17, 17, 0},
      {"Recuérdame comprar pan a las 9 de la mañana", "comprar pan", 12, 17, 9,
       0},
      {"recuérdame regar las plantas a las 17:30", "regar las plantas", 12, 16,
       17, 30},
      {"recuérdame la reunión el lunes", "la reunión", 12, 21, 9, 0},
      {"recuérdame pagar el alquiler el 3 de enero a las 10",
       "pagar el alquiler", 1, 3, 10, 0},
      {"recuérdame que tengo dentista pasado mañana a las 11 y media",
       "tengo dentista", 12, 18, 11, 30},
      {"recuérdame sacar la basura esta noche", "sacar la basura", 12, 16, 21,
       0},
      {"remind me to call mum tomorrow at 6pm", "call mum", 12, 17, 18, 0},
      {"remind me to pay rent on december 24", "pay rent", 12, 24, 9, 0},
      {"recuérdame revisar el correo a las 9", "revisar el correo", 12, 16, 21,
       0},
      {"lembra-me de ligar ao João amanhã às 15h", "ligar ao João", 12, 17, 15,
       0},
      {"rappelle-moi d'acheter du pain demain à 8h", "d'acheter du pain", 12,
       17, 8, 0},
  };
  for (const Caso& caso : casos) {
    SCOPED_TRACE(caso.texto);
    const auto r = Interpretar(base::UTF8ToUTF16(caso.texto), Ahora());
    ASSERT_TRUE(r.has_value());
    EXPECT_EQ(base::UTF16ToUTF8(r->que), caso.que);
    ASSERT_TRUE(r->cuando.has_value());
    const base::Time::Exploded e = Partido(*r->cuando);
    EXPECT_EQ(e.month, caso.mes);
    EXPECT_EQ(e.day_of_month, caso.dia);
    EXPECT_EQ(e.hour, caso.hora);
    EXPECT_EQ(e.minute, caso.minuto);
  }
}

TEST(InterpretarTest, DentroDe) {
  const auto r =
      Interpretar(u"recuérdame sacar el pan del horno en 20 minutos", Ahora());
  ASSERT_TRUE(r && r->cuando);
  EXPECT_EQ(*r->cuando - Ahora(), base::Minutes(20));
  EXPECT_EQ(r->que, u"sacar el pan del horno");
  const auto h = Interpretar(u"recuérdame esto dentro de una hora y media",
                             Ahora());
  ASSERT_TRUE(h && h->cuando);
  EXPECT_EQ(*h->cuando - Ahora(), base::Minutes(90));
}

TEST(InterpretarTest, Pestana) {
  const auto r = Interpretar(u"recuérdame esta pestaña mañana", Ahora());
  ASSERT_TRUE(r && r->cuando);
  EXPECT_TRUE(r->pestana);
  EXPECT_EQ(r->que, u"");
}

TEST(InterpretarTest, SinPedirNoEsRecordatorio) {
  EXPECT_FALSE(Interpretar(u"llamar a Ana mañana", Ahora()).has_value());
  EXPECT_FALSE(Interpretar(u"tiempo mañana", Ahora()).has_value());
}

TEST(InterpretarTest, SinCuando) {
  const auto r = Interpretar(u"recuérdame comprar leche", Ahora());
  ASSERT_TRUE(r.has_value());
  EXPECT_FALSE(r->cuando.has_value());
  EXPECT_EQ(r->que, u"comprar leche");
}

TEST(InterpretarTest, LlamarANoEsUnaHora) {
  const auto r = Interpretar(u"recuérdame llamar a 3 clientes mañana", Ahora());
  ASSERT_TRUE(r && r->cuando);
  EXPECT_EQ(Partido(*r->cuando).hour, 9);
  EXPECT_EQ(r->que, u"llamar a 3 clientes");
}

}  // namespace
}  // namespace rumba::recordatorios
