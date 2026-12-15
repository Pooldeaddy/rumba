#include "rumba/enlaces/reglas.h"

#include "testing/gtest/include/gtest/gtest.h"
#include "url/gurl.h"

namespace rumba::enlaces {
namespace {

TEST(ReglasTest, Limpiar) {
  EXPECT_EQ(Limpiar("github.com"), "github.com");
  EXPECT_EQ(Limpiar("  https://www.GitHub.com/ "), "github.com");
  EXPECT_EQ(Limpiar("google.com/maps"), "google.com/maps");
  EXPECT_EQ(Limpiar("http://localhost:3000/a?b=c#d"), "localhost/a");
  EXPECT_EQ(Limpiar(""), "");
  EXPECT_EQ(Limpiar("chrome://settings"), "");
  EXPECT_EQ(Limpiar("no vale esto"), "");
}

TEST(ReglasTest, Dominio) {
  EXPECT_TRUE(Coincide("github.com", GURL("https://github.com/a")));
  EXPECT_TRUE(Coincide("github.com", GURL("https://gist.github.com/")));
  EXPECT_TRUE(Coincide("github.com", GURL("http://www.github.com")));
  EXPECT_FALSE(Coincide("github.com", GURL("https://mygithub.com/")));
  EXPECT_FALSE(Coincide("github.com", GURL("https://github.com.evil.es/")));
  EXPECT_FALSE(Coincide("github.com", GURL("chrome://github.com/")));
  EXPECT_FALSE(Coincide("", GURL("https://github.com/")));
}

TEST(ReglasTest, Ruta) {
  EXPECT_TRUE(Coincide("google.com/maps", GURL("https://google.com/maps")));
  EXPECT_TRUE(Coincide("google.com/maps", GURL("https://google.com/maps/x")));
  EXPECT_TRUE(Coincide("google.com/maps/", GURL("https://google.com/maps")));
  EXPECT_TRUE(Coincide("google.com/maps", GURL("https://google.com/maps?q=1")));
  EXPECT_FALSE(Coincide("google.com/maps", GURL("https://google.com/mapsta")));
  EXPECT_FALSE(Coincide("google.com/maps", GURL("https://google.com/")));
}

}  // namespace
}  // namespace rumba::enlaces
