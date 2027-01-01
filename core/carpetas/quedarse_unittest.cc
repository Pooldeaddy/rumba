#include "rumba/carpetas/quedarse.h"

#include "testing/gtest/include/gtest/gtest.h"

namespace rumba::carpetas {
namespace {

Viaje De(const char* ahora, const char* destino) {
  Viaje viaje;
  viaje.casa = GURL("https://banco.example/inicio");
  viaje.ahora = GURL(ahora);
  viaje.destino = GURL(destino);
  return viaje;
}

constexpr char kCasa[] = "https://banco.example/inicio";

TEST(QuedarseTest, LosEnlacesSalen) {
  EXPECT_FALSE(SeQueda(De(kCasa, "https://otra.example/")));
  EXPECT_FALSE(SeQueda(De(kCasa, "https://banco.example/cuentas")));
  EXPECT_FALSE(SeQueda(De(kCasa, "chrome://settings/")));
}

TEST(QuedarseTest, SuPaginaSeQueda) {
  EXPECT_TRUE(SeQueda(De(kCasa, kCasa)));
  EXPECT_TRUE(SeQueda(De(kCasa, "https://banco.example/inicio#abajo")));
  EXPECT_TRUE(SeQueda(De("https://otra.example/", kCasa)));
  EXPECT_TRUE(SeQueda(De(kCasa, "mailto:alguien@banco.example")));
}

TEST(QuedarseTest, LaPrimeraCargaYLaRecarga) {
  EXPECT_TRUE(SeQueda(De("", "https://otra.example/")));
  Viaje viaje = De(kCasa, "https://otra.example/");
  viaje.recarga = true;
  EXPECT_TRUE(SeQueda(viaje));
}

TEST(QuedarseTest, SinPaginaNoSeProtege) {
  Viaje viaje = De("chrome://newtab/", "https://otra.example/");
  viaje.casa = GURL();
  EXPECT_TRUE(SeQueda(viaje));
}

TEST(QuedarseTest, AtrasSoloParaVolver) {
  Viaje viaje = De(kCasa, "https://otra.example/");
  viaje.historial = true;
  EXPECT_FALSE(SeQueda(viaje));
  viaje = De("https://otra.example/2", "https://otra.example/1");
  viaje.historial = true;
  EXPECT_TRUE(SeQueda(viaje));
}

TEST(QuedarseTest, EntrarEnLaCuenta) {
  // La web manda sola a la de entrar, se envía el formulario y vuelve.
  Viaje viaje = De(kCasa, "https://entrar.example/");
  viaje.sola = true;
  EXPECT_TRUE(SeQueda(viaje));
  viaje = De("https://entrar.example/", "https://entrar.example/clave");
  viaje.envio = true;
  EXPECT_TRUE(SeQueda(viaje));
  EXPECT_TRUE(SeQueda(
      De("https://entrar.example/clave", "https://www.banco.example/ya")));
  // Pero un enlace de allí a otro sitio, sale.
  EXPECT_FALSE(
      SeQueda(De("https://entrar.example/", "https://entrar.example/ayuda")));
}

}  // namespace
}  // namespace rumba::carpetas
