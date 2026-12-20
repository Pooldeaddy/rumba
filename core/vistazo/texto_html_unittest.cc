#include "rumba/vistazo/texto_html.h"

#include "testing/gtest/include/gtest/gtest.h"

namespace rumba::vistazo {
namespace {

TEST(TextoHtml, TituloDescripcionYTexto) {
  const Legible l = LeerHtml(R"(<html><head><title>Paella &amp; arroz</title>
<meta name="description" content="Receta de paella valenciana">
<style>p{color:red}</style><script>var x = "<p>no</p>";</script></head>
<body><nav>Menú</nav><p>La paella se hace con arroz.</p>
<p>Lleva azafr&aacute;n.</p><footer>Pie</footer></body></html>)",
                             1000);
  EXPECT_EQ(l.titulo, "Paella & arroz");
  EXPECT_EQ(l.descripcion, "Receta de paella valenciana");
  EXPECT_EQ(l.texto, "Paella & arroz\nLa paella se hace con arroz.\nLleva azafrán.");
}

TEST(TextoHtml, OpenGraphYCorte) {
  const Legible l = LeerHtml(
      R"(<meta content="Título bueno" property="og:title"><title>x</title><p>ñññññ</p>)",
      5);
  EXPECT_EQ(l.titulo, "Título bueno");
  EXPECT_LE(l.texto.size(), 5u);
}

}  // namespace
}  // namespace rumba::vistazo
