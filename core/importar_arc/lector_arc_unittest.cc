#include "rumba/importar_arc/lector_arc.h"

#include <algorithm>

#include "base/strings/string_number_conversions.h"
#include <string>

#include "testing/gtest/include/gtest/gtest.h"

namespace rumba::arc {
namespace {

using Tipo = Elemento::Tipo;

// Ejemplo inventado con la forma de StorableSidebar.json de Arc 1.136.
constexpr char kBarra[] = R"json({
  "version": 1,
  "firebaseSyncState": {},
  "sidebar": {"containers": [
    {"global": {}},
    {
      "topAppsContainerIDs": [
        {"default": true}, "favoritos",
        {"custom": {"_0": {"directoryBasename": "Profile 1"}}}, "favoritos-otro"
      ],
      "spaces": [
        "thebrowser.company.defaultPersonalSpaceID",
        {"id": "thebrowser.company.defaultPersonalSpaceID",
         "profile": {"default": true},
         "customInfo": {"iconType": {"icon": "planet"}},
         "containerIDs": ["unpinned", "p-sueltas", "pinned", "p-fijadas"]},
        "E1",
        {"id": "E1", "title": "Trabajo", "profile": {"default": true},
         "customInfo": {
           "iconType": {"emoji": 128513, "emoji_v2": "😁"},
           "windowTheme": {"primaryColorPalette": {"midTone":
             {"red": 0.8509803921568627, "green": 0.48627450980392156,
              "blue": 0.49019607843137253, "alpha": 1,
              "colorSpace": "extendedSRGB"}}}},
         "containerIDs": ["pinned", "t-fijadas", "unpinned", "t-sueltas"]},
        "E2",
        {"id": "E2", "profile": {"default": true},
         "customInfo": {"iconType": {"emoji": 128640}},
         "containerIDs": ["pinned", "x-fijadas", "unpinned", "x-sueltas"]},
        "E3",
        {"id": "E3", "title": "Otro perfil",
         "profile": {"custom": {"_0": {"directoryBasename": "Profile 1"}}},
         "containerIDs": []}
      ],
      "items": [
        "favoritos", {"id": "favoritos", "parentID": null, "childrenIds": ["f1", "f2"],
          "data": {"itemContainer": {"containerType": {"topApps": {}}}}},
        "f1", {"id": "f1", "title": null, "parentID": "favoritos", "childrenIds": [],
          "data": {"tab": {"savedURL": "https://correo.example/", "savedTitle": "Correo"}}},
        "f2", {"id": "f2", "title": "Agenda", "parentID": "favoritos", "childrenIds": [],
          "data": {"tab": {"savedURL": "https://agenda.example/", "savedTitle": "Otra"}}},
        "favoritos-otro", {"id": "favoritos-otro", "childrenIds": ["f3"],
          "data": {"itemContainer": {}}},
        "f3", {"id": "f3", "childrenIds": [],
          "data": {"tab": {"savedURL": "https://otro.example/"}}},

        "p-fijadas", {"id": "p-fijadas", "childrenIds": ["carpeta"],
          "data": {"itemContainer": {}}},
        "carpeta", {"id": "carpeta", "title": "Lecturas", "childrenIds": ["a", "dentro", "div", "nota"],
          "data": {"list": {}}},
        "a", {"id": "a", "title": null, "childrenIds": [],
          "data": {"tab": {"savedURL": "https://a.example/", "savedTitle": "A"}}},
        "dentro", {"id": "dentro", "title": "Más", "childrenIds": ["b"],
          "data": {"list": {}}},
        "b", {"id": "b", "childrenIds": [],
          "data": {"tab": {"savedURL": "https://b.example/", "savedTitle": "B"}}},
        "div", {"id": "div", "title": null, "childrenIds": ["c", "d"],
          "data": {"splitView": {"layoutOrientation": "horizontal"}}},
        "c", {"id": "c", "childrenIds": [],
          "data": {"tab": {"savedURL": "https://c.example/"}}},
        "d", {"id": "d", "childrenIds": [],
          "data": {"tab": {"savedURL": "https://d.example/"}}},
        "nota", {"id": "nota", "title": "Nota", "childrenIds": [],
          "data": {"easel": {}}},
        "p-sueltas", {"id": "p-sueltas", "childrenIds": ["s1", "interna"],
          "data": {"itemContainer": {}}},
        "s1", {"id": "s1", "childrenIds": [],
          "data": {"tab": {"savedURL": "https://suelta.example/", "savedTitle": "Suelta"}}},
        "interna", {"id": "interna", "childrenIds": [],
          "data": {"tab": {"savedURL": "arc://boost/123"}}},

        "t-fijadas", {"id": "t-fijadas", "childrenIds": ["vacia"],
          "data": {"itemContainer": {}}},
        "vacia", {"id": "vacia", "title": "Vacía", "childrenIds": ["no-existe"],
          "data": {"list": {}}},
        "t-sueltas", {"id": "t-sueltas", "childrenIds": [],
          "data": {"itemContainer": {}}},
        "x-fijadas", {"id": "x-fijadas", "childrenIds": [], "data": {"itemContainer": {}}},
        "x-sueltas", {"id": "x-sueltas", "childrenIds": [], "data": {"itemContainer": {}}}
      ]
    }
  ]}
})json";

constexpr char kVentanas[] =
    R"json({"version": 1, "windows": [{"focusedSpaceID": "E1"}]})json";

TEST(LectorArcTest, LeeEspaciosFavoritosYCarpetas) {
  std::optional<Datos> datos = Interpretar(kBarra, kVentanas);
  ASSERT_TRUE(datos);

  // Favoritos del perfil por defecto; el título propio manda sobre el
  // guardado.
  ASSERT_EQ(datos->favoritos.size(), 2u);
  EXPECT_EQ(datos->favoritos[0].titulo, "Correo");
  EXPECT_EQ(datos->favoritos[0].url, GURL("https://correo.example/"));
  EXPECT_EQ(datos->favoritos[1].titulo, "Agenda");
  // Solo es propio el que se puso a mano, no el de la web.
  EXPECT_EQ(datos->favoritos[0].nombre, "");
  EXPECT_EQ(datos->favoritos[1].nombre, "Agenda");
  EXPECT_TRUE(datos->otros_perfiles);

  // Los favoritos de otro perfil van aparte, por la carpeta del perfil.
  ASSERT_EQ(datos->favoritos_otros.size(), 1u);
  ASSERT_EQ(datos->favoritos_otros["Profile 1"].size(), 1u);
  EXPECT_EQ(datos->favoritos_otros["Profile 1"][0].url,
            GURL("https://otro.example/"));

  // El espacio de otro perfil también se importa, con su perfil.
  ASSERT_EQ(datos->espacios.size(), 4u);
  EXPECT_EQ(datos->espacio_activo, "E1");
  EXPECT_EQ(datos->espacios[0].perfil, "");
  EXPECT_EQ(datos->espacios[3].titulo, "Otro perfil");
  EXPECT_EQ(datos->espacios[3].perfil, "Profile 1");

  // El espacio por defecto sin nombre se llama «Personal» y no tiene color.
  const Espacio& personal = datos->espacios[0];
  EXPECT_EQ(personal.titulo, "Personal");
  EXPECT_EQ(personal.emoji, "");
  EXPECT_FALSE(personal.color);

  // Carpeta con una pestaña, una carpeta dentro y una vista dividida; la
  // nota de Arc se descarta.
  ASSERT_EQ(personal.fijadas.size(), 1u);
  const Elemento& carpeta = personal.fijadas[0];
  EXPECT_EQ(carpeta.tipo, Tipo::kCarpeta);
  EXPECT_EQ(carpeta.titulo, "Lecturas");
  ASSERT_EQ(carpeta.hijos.size(), 3u);
  EXPECT_EQ(carpeta.hijos[0].titulo, "A");
  EXPECT_EQ(carpeta.hijos[1].tipo, Tipo::kCarpeta);
  EXPECT_EQ(carpeta.hijos[1].hijos[0].url, GURL("https://b.example/"));
  EXPECT_EQ(carpeta.hijos[2].tipo, Tipo::kDividida);
  EXPECT_EQ(carpeta.hijos[2].hijos.size(), 2u);

  // Las páginas internas de Arc se descartan.
  ASSERT_EQ(personal.abiertas.size(), 1u);
  EXPECT_EQ(personal.abiertas[0].titulo, "Suelta");

  // Nombre, emoji y color del tema.
  const Espacio& trabajo = datos->espacios[1];
  EXPECT_EQ(trabajo.titulo, "Trabajo");
  EXPECT_EQ(trabajo.emoji, "😁");
  ASSERT_TRUE(trabajo.color);
  EXPECT_EQ(*trabajo.color, SkColorSetRGB(217, 124, 125));
  // Las carpetas vacías también se traen.
  ASSERT_EQ(trabajo.fijadas.size(), 1u);
  EXPECT_EQ(trabajo.fijadas[0].titulo, "Vacía");
  EXPECT_TRUE(trabajo.fijadas[0].hijos.empty());

  // Sin nombre: «Espacio N». Emoji solo con el número de Unicode.
  const Espacio& tercero = datos->espacios[2];
  EXPECT_EQ(tercero.titulo, "Espacio 3");
  EXPECT_EQ(tercero.emoji, "🚀");

  EXPECT_EQ(datos->ContarFavoritos(), 2);
  EXPECT_EQ(datos->ContarPestanas(), 5);
}

TEST(LectorArcTest, SinVentanasNoHayEspacioActivo) {
  std::optional<Datos> datos = Interpretar(kBarra, "");
  ASSERT_TRUE(datos);
  EXPECT_EQ(datos->espacio_activo, "");
}

TEST(LectorArcTest, RechazaArchivosRotos) {
  EXPECT_FALSE(Interpretar("", ""));
  EXPECT_FALSE(Interpretar("{\"sidebar\": {\"contai", ""));
  EXPECT_FALSE(Interpretar("{\"sidebar\": {\"containers\": []}}", ""));
  EXPECT_FALSE(Interpretar("[1, 2, 3]", ""));
}

TEST(LectorArcTest, ArchivoDeRumbaIdaYVuelta) {
  std::optional<Datos> arc = Interpretar(kBarra, kVentanas);
  ASSERT_TRUE(arc);
  const std::string archivo = EscribirArchivoRumba(*arc);
  std::optional<Datos> leido = LeerArchivoRumba(archivo);
  ASSERT_TRUE(leido);

  EXPECT_EQ(leido->ContarFavoritos(), arc->ContarFavoritos());
  EXPECT_EQ(leido->ContarPestanas(), arc->ContarPestanas());
  ASSERT_EQ(leido->espacios.size(), arc->espacios.size());
  EXPECT_EQ(leido->favoritos[0].nombre, "");
  EXPECT_EQ(leido->favoritos[1].nombre, "Agenda");
  EXPECT_EQ(leido->espacios[1].titulo, "Trabajo");
  EXPECT_EQ(leido->espacios[1].emoji, "😁");
  EXPECT_EQ(leido->espacios[1].color, arc->espacios[1].color);
  // El espacio activo se guarda por posición.
  EXPECT_EQ(leido->espacio_activo, leido->espacios[1].id);
  // Carpetas y vistas divididas se conservan.
  const Elemento& carpeta = leido->espacios[0].fijadas[0];
  EXPECT_EQ(carpeta.tipo, Tipo::kCarpeta);
  EXPECT_EQ(carpeta.hijos[2].tipo, Tipo::kDividida);
  EXPECT_EQ(carpeta.hijos[2].hijos[1].url, GURL("https://d.example/"));
  EXPECT_TRUE(carpeta.plegada);
  // Las de dentro y las vacías, también.
  EXPECT_EQ(carpeta.hijos[1].tipo, Tipo::kCarpeta);
  ASSERT_EQ(leido->espacios[1].fijadas.size(), 1u);
  EXPECT_EQ(leido->espacios[1].fijadas[0].tipo, Tipo::kCarpeta);
  EXPECT_TRUE(leido->espacios[1].fijadas[0].hijos.empty());
}

TEST(LectorArcTest, MarcadoresHtml) {
  std::optional<Datos> datos = LeerArchivoRumba(R"json({
      "formato": "rumba-espacios", "version": 1,
      "favoritos": [{"titulo": "Correo", "url": "https://correo.example/"}],
      "espacios": [
        {"titulo": "Casa & <más>", "fijadas": [
          {"titulo": "Lecturas", "carpeta": [
            {"titulo": "Largo", "nombre": "Corto",
             "url": "https://c.example/?a=1&b=2"},
            {"dividida": [{"url": "https://d.example/"},
                          {"titulo": "E", "url": "https://e.example/"}]}]}],
         "abiertas": [{"titulo": "Hoy", "url": "https://hoy.example/"}]},
        {"titulo": "Sin nada", "abiertas": [{"url": "https://f.example/"}]}
      ]})json");
  ASSERT_TRUE(datos);
  const std::string html = EscribirMarcadoresHtml(*datos, "Pines");
  EXPECT_TRUE(html.starts_with("<!DOCTYPE NETSCAPE-Bookmark-file-1>"));
  EXPECT_NE(html.find(R"(    <DT><H3>Pines</H3>
    <DL><p>
        <DT><A HREF="https://correo.example/">Correo</A>
    </DL><p>
    <DT><H3>Casa &amp; &lt;más&gt;</H3>
    <DL><p>
        <DT><H3>Lecturas</H3>
        <DL><p>
            <DT><A HREF="https://c.example/?a=1&amp;b=2">Corto</A>
            <DT><A HREF="https://d.example/">https://d.example/</A>
            <DT><A HREF="https://e.example/">E</A>
        </DL><p>
    </DL><p>
</DL><p>
)"),
            std::string::npos);
  // Ni las del día ni los espacios sin favoritos.
  EXPECT_EQ(html.find("hoy.example"), std::string::npos);
  EXPECT_EQ(html.find("Sin nada"), std::string::npos);
}

TEST(LectorArcTest, ArchivoDeRumbaRechazaOtrosFormatos) {
  EXPECT_FALSE(LeerArchivoRumba(""));
  EXPECT_FALSE(LeerArchivoRumba("{}"));
  EXPECT_FALSE(LeerArchivoRumba(R"({"formato": "otro", "version": 1,
                                    "espacios": [{"titulo": "A"}]})"));
  // Una versión más nueva que este Rumba.
  EXPECT_FALSE(LeerArchivoRumba(R"({"formato": "rumba-espacios",
                                    "version": 99,
                                    "espacios": [{"titulo": "A"}]})"));
  // Sin espacios no hay nada que importar.
  EXPECT_FALSE(LeerArchivoRumba(
      R"({"formato": "rumba-espacios", "version": 1, "espacios": []})"));
  // Las direcciones internas o raras se descartan.
  std::optional<Datos> datos = LeerArchivoRumba(R"json({
      "formato": "rumba-espacios", "version": 1,
      "espacios": [{"titulo": "A", "abiertas": [
        {"url": "javascript:alert(1)"}, {"url": "chrome://settings"},
        {"url": "https://bien.example/"}]}]})json");
  ASSERT_TRUE(datos);
  ASSERT_EQ(datos->espacios[0].abiertas.size(), 1u);
}

TEST(CopiasTest, SeQuedanLasUltimasYLaMejorDeCadaDia) {
  std::vector<CopiaGuardada> copias;
  // Un día malo: la copia buena, por la mañana, y luego muchas casi vacías.
  copias.push_back({"2026-12-25 090000.json", 9000});
  for (int i = 10; i < 30; ++i) {
    copias.push_back({"2026-12-25 1000" + base::NumberToString(i) + ".json",
                      100});
  }
  copias.push_back({"2026-12-24 080000.json", 5000});
  copias.push_back({"2026-12-24 200000.json", 8000});
  const std::vector<std::string> sobran = CopiasQueSobran(copias);
  EXPECT_EQ(sobran.size(), 11u);
  auto sobra = [&](const char* nombre) {
    return std::ranges::contains(sobran, std::string(nombre));
  };
  EXPECT_FALSE(sobra("2026-12-25 090000.json"));
  EXPECT_FALSE(sobra("2026-12-25 100029.json"));
  EXPECT_TRUE(sobra("2026-12-25 100010.json"));
  EXPECT_TRUE(sobra("2026-12-24 080000.json"));
  EXPECT_FALSE(sobra("2026-12-24 200000.json"));
}

}  // namespace
}  // namespace rumba::arc
