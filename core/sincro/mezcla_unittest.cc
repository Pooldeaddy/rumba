#include "rumba/sincro/mezcla.h"

#include <algorithm>
#include <map>
#include <memory>
#include <random>
#include <set>
#include <string>
#include <utility>
#include <vector>

#include "base/json/json_reader.h"
#include "base/json/json_writer.h"
#include "base/strings/string_number_conversions.h"
#include "base/values.h"
#include "testing/gtest/include/gtest/gtest.h"

namespace rumba::sincro::mezcla {
namespace {

constexpr char kTipo[] = "espacio";
constexpr char kId[] = "e";

base::DictValue Web(const std::string& nombre) {
  return base::DictValue()
      .Set("u", "https://" + nombre + ".example/")
      .Set("t", nombre);
}

base::DictValue Carpeta(const std::string& id, base::ListValue hijos) {
  return base::DictValue()
      .Set("id", id)
      .Set("n", id)
      .Set("c", -1)
      .Set("h", std::move(hijos));
}

template <typename... Cosas>
base::ListValue Lista(Cosas... cosas) {
  base::ListValue lista;
  (lista.Append(std::move(cosas)), ...);
  return lista;
}

std::string Espacio(base::ListValue lista, const std::string& nombre = "E") {
  return *base::WriteJson(base::DictValue()
                              .Set("n", nombre)
                              .Set("c", 0)
                              .Set("o", 0)
                              .Set("f", std::move(lista)));
}

// Un equipo: su almacén y lo que se ve en su lateral.
struct Equipo {
  explicit Equipo(const std::string& nombre) : almacen(nombre) {}

  // Cambia el lateral y lo apunta. Devuelve lo que manda.
  std::vector<Registro> Hacer(std::string ahora) {
    Cambios cambios{.ahora = ahora, .quitar = true};
    if (!lateral.empty()) {
      cambios.antes = lateral;
    }
    std::optional<Registro> registro = almacen.Cambiar(
        kTipo, kId,
        Anotar(almacen.Buscar(kTipo, kId), cambios, almacen.Proxima(),
               base::Time::Now()));
    lateral = std::move(ahora);
    return registro ? std::vector{*registro} : std::vector<Registro>();
  }

  std::vector<Registro> Llega(const Registro& registro) {
    Resultado resultado = Recibir(almacen, registro);
    return resultado.mandar ? std::vector{*resultado.mandar}
                            : std::vector<Registro>();
  }

  void Aplicar() { lateral = Visible(); }

  std::string Visible() const {
    const Registro* registro = almacen.Buscar(kTipo, kId);
    return registro && registro->valor ? Limpiar(*registro->valor) : "";
  }

  Almacen almacen;
  std::string lateral;
};

// Reparte lo mandado hasta que nadie tiene nada más que decir.
void Repartir(std::vector<Equipo*> equipos,
              std::vector<std::pair<Equipo*, Registro>> cola) {
  int vueltas = 0;
  while (!cola.empty()) {
    ASSERT_LT(++vueltas, 200) << "No paran de contestarse";
    auto [de, registro] = std::move(cola.front());
    cola.erase(cola.begin());
    for (Equipo* equipo : equipos) {
      if (equipo == de) {
        continue;
      }
      for (Registro& otro : equipo->Llega(registro)) {
        cola.emplace_back(equipo, std::move(otro));
      }
    }
  }
}

class MezclaTest : public testing::Test {
 protected:
  void Empezar(base::ListValue lista) {
    std::vector<std::pair<Equipo*, Registro>> cola;
    for (Registro& r : uno.Hacer(Espacio(std::move(lista)))) {
      cola.emplace_back(&uno, std::move(r));
    }
    Repartir({&uno, &dos}, std::move(cola));
    uno.Aplicar();
    dos.Aplicar();
  }

  // Los dos cambian a la vez, sin saber del otro.
  void ALaVez(std::string de_uno, std::string de_dos) {
    std::vector<std::pair<Equipo*, Registro>> cola;
    for (Registro& r : uno.Hacer(std::move(de_uno))) {
      cola.emplace_back(&uno, std::move(r));
    }
    for (Registro& r : dos.Hacer(std::move(de_dos))) {
      cola.emplace_back(&dos, std::move(r));
    }
    Repartir({&uno, &dos}, std::move(cola));
    EXPECT_EQ(uno.Visible(), dos.Visible());
  }

  Equipo uno{"a1"};
  Equipo dos{"b2"};
};

// El fallo del 26 de diciembre de 2026: una carpeta creada en un equipo
// desaparecía si el otro cambiaba algo del mismo espacio.
TEST_F(MezclaTest, UnaCarpetaNuevaNoSePierde) {
  Empezar(Lista(Web("a"), Web("b")));
  ALaVez(Espacio(Lista(Web("a"), Web("b"),
                       Carpeta("nueva", Lista(Web("c"))),
                       Carpeta("vacia", Lista()))),
         Espacio(Lista(Web("a"))));
  EXPECT_EQ(uno.Visible(),
            Espacio(Lista(Web("a"), Carpeta("nueva", Lista(Web("c"))),
                          Carpeta("vacia", Lista()))));
}

// Varios favoritos con la misma dirección, cada uno con su nombre.
base::DictValue Igual(const std::string& nombre) {
  return Web("misma").Set("n", nombre);
}

// El fallo del 27 de diciembre de 2026: al abrir faltaba el primero de los que
// tienen la misma dirección, y cada uno se quedaba con el nombre del de debajo.
TEST_F(MezclaTest, SiFaltaUnoIgualLosDemasNoCambianDeNombre) {
  const std::string todos =
      Espacio(Lista(Igual("a"), Web("x"), Igual("b"), Igual("c")));
  Empezar(Lista(Igual("a"), Web("x"), Igual("b"), Igual("c")));
  uno.almacen.Cambiar(
      kTipo, kId,
      Anotar(uno.almacen.Buscar(kTipo, kId),
             {.antes = todos,
              .ahora = Espacio(Lista(Web("x"), Igual("b"), Igual("c")))},
             uno.almacen.Proxima(), base::Time::Now()));
  EXPECT_EQ(uno.Visible(), todos);
}

TEST_F(MezclaTest, QuitarUnoIgualMientrasElOtroCambiaUnNombre) {
  Empezar(Lista(Igual("a"), Igual("b"), Igual("c")));
  ALaVez(Espacio(Lista(Igual("b"), Igual("c"))),
         Espacio(Lista(Igual("a"), Igual("b"), Igual("C"))));
  EXPECT_EQ(uno.Visible(), Espacio(Lista(Igual("b"), Igual("C"))));
}

TEST_F(MezclaTest, PonerUnoIgualDelanteMientrasElOtroCambiaUnNombre) {
  Empezar(Lista(Igual("a"), Igual("b")));
  ALaVez(Espacio(Lista(Igual("nuevo"), Igual("a"), Igual("b"))),
         Espacio(Lista(Igual("a"), Igual("B"))));
  EXPECT_EQ(uno.Visible(),
            Espacio(Lista(Igual("nuevo"), Igual("a"), Igual("B"))));
}

TEST_F(MezclaTest, OrdenarLosIgualesNoCambiaSusNombres) {
  Empezar(Lista(Igual("a"), Igual("b"), Igual("c")));
  ALaVez(Espacio(Lista(Igual("c"), Igual("a"), Igual("b"))),
         Espacio(Lista(Igual("a"), Igual("B"), Igual("c"))));
  EXPECT_EQ(uno.Visible(), Espacio(Lista(Igual("c"), Igual("a"), Igual("B"))));
}

// Al azar: los dos quitan, mueven y añaden webs con la misma dirección. Ningún
// nombre se repite ni se pierde si nadie lo ha quitado.
TEST_F(MezclaTest, IgualesAlAzar) {
  std::mt19937 azar(27);
  for (int vez = 0; vez < 300; ++vez) {
    Equipo a("a" + base::NumberToString(vez));
    Equipo b("b" + base::NumberToString(vez));
    std::vector<std::string> nombres = {"1", "2", "3", "4"};
    const auto espacio = [](const std::vector<std::string>& cuales) {
      base::ListValue lista;
      for (const std::string& nombre : cuales) {
        lista.Append(Igual(nombre));
      }
      return Espacio(std::move(lista));
    };
    int siguiente = 5;
    for (int ronda = 0; ronda < 6; ++ronda) {
      std::set<std::string> quitados;
      std::set<std::string> todos(nombres.begin(), nombres.end());
      std::vector<std::pair<Equipo*, Registro>> cola;
      for (Equipo* equipo : {&a, &b}) {
        std::vector<std::string> suyos = nombres;
        if (ronda > 0) {
          // Quitar una y poner otra igual a la vez es cambiarle el nombre.
          const int que = azar() % 3;
          if (suyos.size() > 2 && que == 0) {
            const auto cual = suyos.begin() + azar() % suyos.size();
            quitados.insert(*cual);
            suyos.erase(cual);
          }
          if (que == 1) {
            const std::string nuevo = base::NumberToString(siguiente++);
            suyos.insert(suyos.begin() + azar() % (suyos.size() + 1), nuevo);
            todos.insert(nuevo);
          }
          if (azar() % 3 == 0) {
            std::ranges::shuffle(suyos, azar);
          }
        } else if (equipo == &b) {
          continue;
        }
        for (Registro& r : equipo->Hacer(espacio(suyos))) {
          cola.emplace_back(equipo, std::move(r));
        }
      }
      Repartir({&a, &b}, std::move(cola));
      ASSERT_EQ(a.Visible(), b.Visible());
      a.Aplicar();
      b.Aplicar();
      const base::DictValue visible =
          *base::JSONReader::ReadDict(a.Visible(), base::JSON_PARSE_RFC);
      nombres.clear();
      for (const base::Value& web : *visible.FindList("f")) {
        nombres.push_back(*web.GetDict().FindString("n"));
      }
      std::erase_if(todos, [&](const std::string& nombre) {
        return quitados.contains(nombre);
      });
      ASSERT_EQ(std::set<std::string>(nombres.begin(), nombres.end()), todos);
      ASSERT_EQ(nombres.size(), todos.size());
    }
  }
}

// Lo de aquí aún sin mandar, cuando llega lo del otro.
TEST_F(MezclaTest, LoDeAquiSeApuntaAntesDeAplicarLoQueLlega) {
  Empezar(Lista(Web("a")));
  const std::vector<Registro> suyo =
      dos.Hacer(Espacio(Lista(Web("a"), Web("dos"))));
  uno.Llega(suyo[0]);
  // El lateral de «uno» aún no enseña «dos», y se crea una carpeta.
  const std::vector<Registro> mio =
      uno.Hacer(Espacio(Lista(Web("a"), Carpeta("f", Lista()))));
  EXPECT_NE(uno.Visible().find("dos.example"), std::string::npos);
  EXPECT_NE(uno.Visible().find("\"id\":\"f\""), std::string::npos);
  Repartir({&uno, &dos}, {{&uno, mio[0]}});
  EXPECT_EQ(uno.Visible(), dos.Visible());
}

// Una web cambia sola de título: eso no quita el nombre puesto en otro equipo.
TEST_F(MezclaTest, UnTituloNuevoNoQuitaElNombre) {
  Empezar(Lista(Web("a"), Web("b")));
  // El segundo va por delante en cambios: su marca es mayor.
  dos.almacen.Cambiar("otro", "x", "1");
  dos.almacen.Cambiar("otro", "x", "2");
  ALaVez(Espacio(Lista(Web("a").Set("n", "Mi web"), Web("b"))),
         Espacio(Lista(Web("a").Set("t", "(3) a"), Web("b"))));
  EXPECT_EQ(uno.Visible(),
            Espacio(Lista(Web("a").Set("t", "(3) a").Set("n", "Mi web"),
                          Web("b"))));
}

TEST_F(MezclaTest, RenombrarYMoverALaVez) {
  Empezar(Lista(Web("a"), Web("b"), Carpeta("f", Lista())));
  base::DictValue renombrada = Web("a");
  renombrada.Set("n", "Mi web");
  ALaVez(Espacio(Lista(renombrada.Clone(), Web("b"), Carpeta("f", Lista())),
                 "Otro nombre"),
         Espacio(Lista(Web("a"), Carpeta("f", Lista(Web("b"))))));
  EXPECT_EQ(uno.Visible(), Espacio(Lista(renombrada.Clone(),
                                         Carpeta("f", Lista(Web("b")))),
                                   "Otro nombre"));
}

TEST_F(MezclaTest, BorrarUnaCarpetaMientrasOtroMeteAlgo) {
  Empezar(Lista(Web("a"), Carpeta("f", Lista(Web("b")))));
  ALaVez(Espacio(Lista(Web("a"))),
         Espacio(Lista(Web("a"), Carpeta("f", Lista(Web("b"), Web("c"))))));
  EXPECT_NE(uno.Visible().find("c.example"), std::string::npos);
  EXPECT_EQ(uno.Visible().find("b.example"), std::string::npos);
}

TEST_F(MezclaTest, UnaDentroDeLaOtraYAlReves) {
  Empezar(Lista(Carpeta("f", Lista(Web("a"))), Carpeta("g", Lista(Web("b")))));
  ALaVez(Espacio(Lista(Carpeta("g", Lista(Web("b"),
                                          Carpeta("f", Lista(Web("a"))))))),
         Espacio(Lista(Carpeta("f", Lista(Web("a"),
                                          Carpeta("g", Lista(Web("b"))))))));
  for (const char* trozo : {"a.example", "b.example", "\"f\"", "\"g\""}) {
    EXPECT_NE(uno.Visible().find(trozo), std::string::npos) << trozo;
  }
}

TEST_F(MezclaTest, LoBorradoNoVuelve) {
  Empezar(Lista(Web("a"), Web("b"), Carpeta("f", Lista(Web("c")))));
  ALaVez(Espacio(Lista(Web("a"))),
         Espacio(Lista(Web("a"), Web("b"), Carpeta("f", Lista(Web("c"))),
                       Web("d"))));
  EXPECT_EQ(uno.Visible(), Espacio(Lista(Web("a"), Web("d"))));
}

// De una versión anterior, sin marcas: se suma, no se borra nada.
TEST_F(MezclaTest, UnaVersionAnteriorNoBorra) {
  Empezar(Lista(Web("a"), Carpeta("f", Lista())));
  Almacen vieja("c3");
  vieja.Mezclar(*uno.almacen.Buscar(kTipo, kId));
  const Registro suyo =
      *vieja.Cambiar(kTipo, kId, Espacio(Lista(Web("a"), Web("z"))));
  uno.Llega(suyo);
  EXPECT_NE(uno.Visible().find("\"f\""), std::string::npos);
  EXPECT_NE(uno.Visible().find("z.example"), std::string::npos);
}

TEST_F(MezclaTest, SinConfianzaNoSeQuitaNada) {
  Empezar(Lista(Web("a"), Carpeta("f", Lista())));
  const Registro guardado = *uno.almacen.Buscar(kTipo, kId);
  const std::string valor =
      Anotar(&guardado,
             {.antes = uno.lateral, .ahora = Espacio(Lista()), .quitar = false},
             uno.almacen.Proxima(), base::Time::Now());
  EXPECT_EQ(valor, *guardado.valor);
}

TEST_F(MezclaTest, LosPinesTambien) {
  const auto pines = [](base::ListValue lista) {
    return *base::WriteJson(lista);
  };
  Empezar(Lista());
  Almacen a("a1");
  Almacen b("b2");
  const Registro primero = *a.Cambiar(
      "favoritos", "f",
      Anotar(nullptr, {.ahora = pines(Lista(Web("x"), Web("y")))}, a.Proxima(),
             base::Time::Now()));
  b.Mezclar(primero);
  const auto cambiar = [&](Almacen& almacen, base::ListValue ahora) {
    return *almacen.Cambiar(
        "favoritos", "f",
        Anotar(almacen.Buscar("favoritos", "f"),
               {.antes = pines(Lista(Web("x"), Web("y"))),
                .ahora = pines(std::move(ahora)),
                .quitar = true},
               almacen.Proxima(), base::Time::Now()));
  };
  const Registro de_a = cambiar(a, Lista(Web("y")));
  const Registro de_b = cambiar(b, Lista(Web("x"), Web("y"), Web("z")));
  Recibir(a, de_b);
  Recibir(b, de_a);
  EXPECT_EQ(Limpiar(*a.Buscar("favoritos", "f")->valor),
            pines(Lista(Web("y"), Web("z"))));
  EXPECT_EQ(Limpiar(*b.Buscar("favoritos", "f")->valor),
            pines(Lista(Web("y"), Web("z"))));
}

TEST(AlmacenTest, LoQueSePerdioSeEncuentra) {
  Almacen a("a1");
  Almacen b("b2");
  a.Cambiar("t", "perdido", "1");  // Este mensaje no llega.
  b.Mezclar(*a.Cambiar("t", "llega", "2"));
  // El vector no lo nota; las huellas, sí.
  EXPECT_TRUE(a.QueLeFalta(b.vector()).empty());
  EXPECT_NE(a.Resumen(), b.Resumen());
  const std::vector<std::string> huellas = b.Huellas();
  for (const Registro& registro :
       a.QueNoEsta({huellas.begin(), huellas.end()})) {
    b.Mezclar(registro);
  }
  EXPECT_EQ(a.Resumen(), b.Resumen());
}

// --- Tres equipos haciendo cosas al azar, con mensajes perdidos ---

using Azar = std::mt19937;

void Webs(const base::ListValue& lista, std::multiset<std::string>& webs) {
  for (const base::Value& valor : lista) {
    if (const base::ListValue* hijos = valor.GetDict().FindList("h")) {
      webs.insert("c:" + *valor.GetDict().FindString("id"));
      Webs(*hijos, webs);
    } else {
      webs.insert(*valor.GetDict().FindString("u"));
    }
  }
}

std::multiset<std::string> Cosas(const std::string& espacio) {
  std::multiset<std::string> webs;
  if (auto dict = base::JSONReader::ReadDict(espacio, base::JSON_PARSE_RFC)) {
    Webs(*dict->FindList("f"), webs);
  }
  return webs;
}

void TodasLasListas(base::ListValue& lista,
                    std::vector<base::ListValue*>& listas) {
  listas.push_back(&lista);
  for (base::Value& valor : lista) {
    if (base::ListValue* hijos = valor.GetDict().FindList("h")) {
      TodasLasListas(*hijos, listas);
    }
  }
}

TEST(MezclaAzarTest, SiempreAcabanIgualYNoSePierdeNada) {
  for (unsigned semilla = 1; semilla <= 400; ++semilla) {
    SCOPED_TRACE(semilla);
    Azar azar(semilla);
    const auto hasta = [&](size_t n) {
      return static_cast<size_t>(azar() % std::max<size_t>(n, 1));
    };
    std::vector<std::unique_ptr<Equipo>> equipos;
    for (const char* nombre : {"a1", "b2", "c3"}) {
      equipos.push_back(std::make_unique<Equipo>(nombre));
    }
    int numero = 0;
    std::set<std::string> creadas;
    std::set<std::string> quitadas;
    std::vector<std::pair<Equipo*, Registro>> cola;
    const auto entregar = [&](bool perder) {
      for (int i = 0; i < 300 && !cola.empty(); ++i) {
        auto [de, registro] = std::move(cola.front());
        cola.erase(cola.begin());
        for (auto& equipo : equipos) {
          if (equipo.get() == de || (perder && hasta(3) == 0)) {
            continue;
          }
          for (Registro& otro : equipo->Llega(registro)) {
            cola.emplace_back(equipo.get(), std::move(otro));
          }
        }
      }
      ASSERT_TRUE(cola.empty()) << "No paran de contestarse";
    };
    for (int paso = 0; paso < 40; ++paso) {
      Equipo& equipo = *equipos[hasta(3)];
      if (equipo.lateral.empty()) {
        if (equipo.Visible().empty() && paso > 0) {
          continue;
        }
        equipo.lateral = equipo.Visible();
      }
      base::DictValue dict =
          equipo.lateral.empty()
              ? base::DictValue().Set("n", "E").Set("c", 0).Set("o", 0).Set(
                    "f", base::ListValue())
              : *base::JSONReader::ReadDict(equipo.lateral,
                                            base::JSON_PARSE_RFC);
      const auto antes = Cosas(equipo.lateral);
      std::vector<base::ListValue*> listas;
      TodasLasListas(*dict.FindList("f"), listas);
      base::ListValue& lista = *listas[hasta(listas.size())];
      const size_t cual = hasta(lista.size());
      switch (hasta(6)) {
        case 0:
        case 1:
          lista.Append(Web("w" + base::NumberToString(++numero)));
          break;
        case 2:
          lista.Append(
              Carpeta("f" + base::NumberToString(++numero), Lista()));
          break;
        case 3:
          if (!lista.empty() && !lista[cual].GetDict().contains("h")) {
            lista.erase(lista.begin() + cual);
          }
          break;
        case 4:
          // A la raíz, como al sacarla de su carpeta.
          if (!lista.empty()) {
            base::Value cosa = lista[cual].Clone();
            lista.erase(lista.begin() + cual);
            dict.FindList("f")->Append(std::move(cosa));
          }
          break;
        case 5:
          if (!lista.empty()) {
            lista[cual].GetDict().Set("n", "n" + base::NumberToString(paso));
          }
          break;
      }
      const std::string ahora = *base::WriteJson(dict);
      const auto despues = Cosas(ahora);
      for (const std::string& cosa : despues) {
        if (!antes.contains(cosa)) {
          creadas.insert(cosa);
        }
      }
      for (const std::string& cosa : antes) {
        if (!despues.contains(cosa)) {
          quitadas.insert(cosa);
        }
      }
      for (Registro& r : equipo.Hacer(ahora)) {
        cola.emplace_back(&equipo, std::move(r));
      }
      if (hasta(3) == 0) {
        entregar(/*perder=*/true);
      }
      if (hasta(2) == 0) {
        Equipo& otro = *equipos[hasta(3)];
        if (!otro.Visible().empty()) {
          otro.Aplicar();
        }
      }
    }
    // Se vuelven a encontrar: huellas, hasta que coinciden.
    for (int vuelta = 0; vuelta < 6; ++vuelta) {
      for (auto& de : equipos) {
        for (auto& a : equipos) {
          const std::vector<std::string> huellas = a->almacen.Huellas();
          for (Registro& r :
               de->almacen.QueNoEsta({huellas.begin(), huellas.end()})) {
            cola.emplace_back(de.get(), std::move(r));
          }
        }
      }
      entregar(/*perder=*/false);
    }
    EXPECT_EQ(equipos[0]->almacen.Resumen(), equipos[1]->almacen.Resumen());
    EXPECT_EQ(equipos[1]->almacen.Resumen(), equipos[2]->almacen.Resumen());
    EXPECT_EQ(equipos[0]->Visible(), equipos[1]->Visible());
    EXPECT_EQ(equipos[1]->Visible(), equipos[2]->Visible());
    const auto final = Cosas(equipos[0]->Visible());
    for (const std::string& cosa : creadas) {
      if (!quitadas.contains(cosa)) {
        EXPECT_EQ(final.count(cosa), 1u) << cosa;
      }
    }
    if (testing::Test::HasFailure()) {
      break;
    }
  }
}

}  // namespace
}  // namespace rumba::sincro::mezcla
