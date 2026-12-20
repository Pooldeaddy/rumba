#include "rumba/descargas/nombres.h"

#include "base/strings/utf_string_conversions.h"
#include "testing/gtest/include/gtest/gtest.h"

namespace rumba::descargas {
namespace {

TEST(NombresDescargas, Genericos) {
  for (const char16_t* n :
       {u"document", u"Documento (3)", u"download", u"file_2", u"descarga-1",
        u"IMG_20261220_123456", u"DSC0001", u"Screenshot_2026-12-20",
        u"1734567890123", u"2026-12-20", u"8f3a2c1e-77d4-4f0e-9a1b-0c2d3e4f5a6b",
        u"a", u"blob", u"Untitled", u"invoice", u"x7"}) {
    EXPECT_TRUE(NombreGenerico(n)) << base::UTF16ToUTF8(n);
  }
  for (const char16_t* n :
       {u"Factura Iberdrola marzo 2026", u"Contrato alquiler", u"CV Ana López",
        u"rumba-installer", u"informe-anual-2025", u"Presupuesto cocina"}) {
    EXPECT_FALSE(NombreGenerico(n)) << base::UTF16ToUTF8(n);
  }
}

TEST(NombresDescargas, Limpio) {
  EXPECT_EQ(NombreLimpio(u"Factura: luz / marzo"), u"Factura luz marzo");
  EXPECT_EQ(NombreLimpio(u"  Contrato alquiler.pdf "), u"Contrato alquiler");
  EXPECT_EQ(NombreLimpio(u"Notas de la reunión."), u"Notas de la reunión");
  EXPECT_EQ(NombreLimpio(u"documento"), u"");
  EXPECT_EQ(NombreLimpio(u"??"), u"");
  EXPECT_EQ(NombreLimpio(std::u16string(100, u'z')).size(), 80u);
}

}  // namespace
}  // namespace rumba::descargas
