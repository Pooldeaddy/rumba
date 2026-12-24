#include "rumba/importar_arc/lector_zen.h"

#include <string>

#include "testing/gtest/include/gtest/gtest.h"

namespace rumba::zen {
namespace {

using Tipo = arc::Elemento::Tipo;

// Ejemplo inventado con la forma de zen-sessions.jsonlz4 de Zen 1.27.
constexpr char kSesiones[] = R"json({
  "lastCollected": 1,
  "spaces": [
    {"uuid": "{a}", "name": "Casa", "icon": "🏠", "containerTabId": 0,
     "theme": {"gradientColors": [
       {"c": [1, 2, 3], "isPrimary": false},
       {"c": [91, 110, 164], "isPrimary": true}]}},
    {"uuid": "{b}", "name": "", "icon": "chrome://browser/skin/moon.svg",
     "containerTabId": 2, "theme": {}}
  ],
  "folders": [
    {"id": "f1", "name": "Viajes", "collapsed": true, "parentId": null},
    {"id": "f2", "name": "Italia", "collapsed": false, "parentId": "f1"},
    {"id": "f3", "name": "Vacía", "collapsed": true, "parentId": null},
    {"id": "s1", "name": "", "splitViewGroup": true, "parentId": "f2"}
  ],
  "groups": [{"id": "f1", "name": "otro"}, {"id": "g1", "name": ""}],
  "splitViewData": [{"groupId": "s1", "tabs": ["x", "y"]}],
  "tabs": [
    {"zenEssential": true, "pinned": true, "userContextId": 0,
     "zenWorkspace": "{a}", "index": 2,
     "entries": [{"url": "https://correo.test/", "title": "Correo"},
                 {"url": "https://correo.test/hilo/7", "title": "Hilo"}],
     "_zenPinnedInitialState":
       {"entry": {"url": "https://correo.test/", "title": "Correo"}}},
    {"zenEssential": true, "pinned": true, "userContextId": 2,
     "entries": [{"url": "https://trabajo.test/", "title": "Trabajo"}]},
    {"zenEssential": true, "pinned": true, "userContextId": 9,
     "entries": [{"url": "https://banco.test/", "title": "Banco"}]},
    {"pinned": true, "zenWorkspace": "{a}", "zenStaticLabel": "Mi nombre",
     "entries": [{"url": "https://uno.test/", "title": "Uno"}]},
    {"pinned": true, "zenWorkspace": "{a}", "groupId": "f1",
     "zenIsEmpty": true, "entries": [{"url": "about:blank"}]},
    {"pinned": true, "zenWorkspace": "{a}", "groupId": "f1",
     "entries": [{"url": "https://dos.test/", "title": "Dos"}]},
    {"pinned": true, "zenWorkspace": "{a}", "groupId": "s1",
     "entries": [{"url": "https://roma.test/", "title": "Roma"}]},
    {"pinned": true, "zenWorkspace": "{a}", "groupId": "s1",
     "entries": [{"url": "https://pisa.test/", "title": "Pisa"}]},
    {"pinned": true, "zenWorkspace": "{a}", "groupId": "f1",
     "entries": [{"url": "https://tres.test/", "title": "Tres"}]},
    {"pinned": true, "zenWorkspace": "{a}", "groupId": "f3",
     "zenIsEmpty": true, "entries": []},
    {"pinned": false, "zenWorkspace": "{b}", "groupId": "g1", "index": 1,
     "entries": [{"url": "https://hoy.test/", "title": "Hoy"},
                 {"url": "https://luego.test/", "title": "Luego"}]},
    {"pinned": false, "zenWorkspace": "{b}",
     "entries": [{"url": "about:config", "title": "No"}]},
    {"pinned": false, "zenWorkspace": "{b}", "zenIsGlance": true,
     "entries": [{"url": "https://vistazo.test/", "title": "No"}]}
  ]
})json";

TEST(RumbaLectorZen, EspaciosYCarpetas) {
  const std::optional<arc::Datos> datos = Interpretar(kSesiones, "{b}");
  ASSERT_TRUE(datos);
  EXPECT_EQ("{b}", datos->espacio_activo);
  ASSERT_EQ(2u, datos->espacios.size());

  const arc::Espacio& casa = datos->espacios[0];
  EXPECT_EQ("Casa", casa.titulo);
  EXPECT_EQ("🏠", casa.emoji);
  EXPECT_EQ(SkColorSetRGB(91, 110, 164), casa.color);
  EXPECT_TRUE(casa.abiertas.empty());

  ASSERT_EQ(3u, casa.fijadas.size());
  EXPECT_EQ("Mi nombre", casa.fijadas[0].titulo);
  EXPECT_EQ("Mi nombre", casa.fijadas[0].nombre);
  const arc::Elemento& viajes = casa.fijadas[1];
  EXPECT_EQ(Tipo::kCarpeta, viajes.tipo);
  EXPECT_EQ("Viajes", viajes.titulo);
  EXPECT_TRUE(viajes.plegada);
  ASSERT_EQ(3u, viajes.hijos.size());
  EXPECT_EQ("Dos", viajes.hijos[0].titulo);
  EXPECT_EQ("Tres", viajes.hijos[2].titulo);
  const arc::Elemento& italia = viajes.hijos[1];
  EXPECT_EQ("Italia", italia.titulo);
  EXPECT_FALSE(italia.plegada);
  ASSERT_EQ(1u, italia.hijos.size());
  EXPECT_EQ(Tipo::kDividida, italia.hijos[0].tipo);
  EXPECT_EQ(2u, italia.hijos[0].hijos.size());
  EXPECT_EQ("Vacía", casa.fijadas[2].titulo);
  EXPECT_TRUE(casa.fijadas[2].hijos.empty());

  const arc::Espacio& otro = datos->espacios[1];
  EXPECT_EQ("Espacio 2", otro.titulo);
  EXPECT_TRUE(otro.emoji.empty());
  EXPECT_FALSE(otro.color);
  // Un grupo sin nombre no hace carpeta; ni internas ni de vistazo.
  ASSERT_EQ(1u, otro.abiertas.size());
  EXPECT_EQ("https://hoy.test/", otro.abiertas[0].url.spec());
}

TEST(RumbaLectorZen, Esenciales) {
  const std::optional<arc::Datos> datos = Interpretar(kSesiones, "");
  ASSERT_TRUE(datos);
  // La página que se fijó, no la última que se vio.
  ASSERT_EQ(2u, datos->favoritos.size());
  EXPECT_EQ("https://correo.test/", datos->favoritos[0].url.spec());
  EXPECT_EQ("Banco", datos->favoritos[1].titulo);
  // Los del contenedor que tiene espacio van con él.
  ASSERT_EQ(1u, datos->favoritos_otros.size());
  EXPECT_EQ(datos->espacios[1].perfil, datos->favoritos_otros.begin()->first);
}

TEST(RumbaLectorZen, CarpetasEnCirculo) {
  const std::optional<arc::Datos> datos = Interpretar(R"json({
    "spaces": [{"uuid": "{a}", "name": "A"}],
    "folders": [{"id": "x", "name": "X", "parentId": "y"},
                {"id": "y", "name": "Y", "parentId": "x"}],
    "tabs": [{"pinned": true, "groupId": "x",
              "entries": [{"url": "https://a.test/"}]}]})json",
                                                      "");
  ASSERT_TRUE(datos);
  EXPECT_EQ(1, datos->ContarPestanas());
}

TEST(RumbaLectorZen, SinEspacios) {
  EXPECT_FALSE(Interpretar("", ""));
  EXPECT_FALSE(Interpretar("[]", ""));
  EXPECT_FALSE(Interpretar(R"({"spaces": [], "tabs": []})", ""));
}

TEST(RumbaLectorZen, Descomprimir) {
  const std::string marca("mozLz40\0", 8);
  // «ab» y copiar 8 desde 2 atrás (se solapa); luego, «fin».
  const std::string bloque("\x24" "ab" "\x02\x00" "\x30" "fin", 9);
  const std::string tamano("\x0d\x00\x00\x00", 4);
  EXPECT_EQ("ababababab" "fin", DescomprimirMozLz4(marca + tamano + bloque));

  // Tamaño que no es, cortado, copia de antes del principio y sin marca.
  EXPECT_FALSE(
      DescomprimirMozLz4(marca + std::string("\x0c\x00\x00\x00", 4) + bloque));
  EXPECT_FALSE(DescomprimirMozLz4(marca + tamano + bloque.substr(0, 4)));
  EXPECT_FALSE(DescomprimirMozLz4(
      marca + tamano + std::string("\x24" "ab" "\x09\x00" "\x30" "fin", 9)));
  EXPECT_FALSE(DescomprimirMozLz4(bloque));
  EXPECT_FALSE(DescomprimirMozLz4(""));
}

}  // namespace
}  // namespace rumba::zen
