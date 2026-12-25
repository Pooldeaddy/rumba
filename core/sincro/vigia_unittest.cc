#include "rumba/sincro/vigia.h"

#include <string>
#include <utility>
#include <vector>

#include "base/json/json_reader.h"
#include "base/json/json_writer.h"
#include "base/time/time.h"
#include "testing/gtest/include/gtest/gtest.h"

namespace rumba::sincro::lateral {
namespace {

std::string Url(const std::string& nombre) {
  return "https://" + nombre + ".example/";
}

base::ListValue Webs(const std::vector<std::string>& nombres) {
  base::ListValue lista;
  for (const std::string& nombre : nombres) {
    lista.Append(base::DictValue().Set("u", Url(nombre)).Set("t", nombre));
  }
  return lista;
}

base::DictValue Carpeta(const std::string& id,
                        const std::string& nombre,
                        base::ListValue hijos) {
  return base::DictValue()
      .Set("id", id)
      .Set("n", nombre)
      .Set("c", -1)
      .Set("h", std::move(hijos));
}

std::string Texto(base::ValueView valor) {
  return base::WriteJson(valor).value_or("");
}

std::string Espacio(const std::string& nombre, base::ListValue webs) {
  return Texto(base::DictValue()
                   .Set("n", nombre)
                   .Set("c", 0)
                   .Set("o", 0)
                   .Set("f", std::move(webs)));
}

class VigiaTest : public testing::Test {
 protected:
  // Lo que se ve, y lo que el servicio hace con el plan.
  Plan Pasar(const Retrato& retrato) {
    Plan plan = vigia_.Revisar(almacen_, retrato);
    for (const Cambio& c : plan.publicar) {
      if (almacen_.Cambiar(c.tipo, c.id, c.valor)) {
        ++mandados_;
      }
    }
    for (const std::string& id : plan.borrar) {
      almacen_.Borrar(kTipoEspacio, id, base::Time::Now());
    }
    return plan;
  }

  base::ListValue Guardadas(const std::string& id) {
    const Registro* registro = almacen_.Buscar(kTipoEspacio, id);
    if (!registro || registro->borrado()) {
      return base::ListValue();
    }
    return base::JSONReader::ReadDict(*registro->valor, base::JSON_PARSE_RFC)
        ->FindList("f")
        ->Clone();
  }

  std::string PinesGuardados() {
    const Registro* registro = almacen_.Buscar(kTipoFavoritos, kIdFavoritos);
    return registro && registro->valor ? *registro->valor : "";
  }

  // Una ventana con todo: el espacio «Trabajo» (t) con dos webs y dos pines.
  Retrato Entera(int ventana = 1) {
    Retrato r;
    r.ventanas = {ventana};
    r.espacios["t"] = {Espacio("Trabajo", Webs({"a", "b"})), ventana};
    r.espacios["p"] = {Espacio("Personal", Webs({"c"})), ventana};
    r.pines[ventana] = Webs({"x", "y"});
    return r;
  }

  Almacen almacen_{"uno"};
  Vigia vigia_;
  int mandados_ = 0;
};

// El fallo del 25 de diciembre de 2026: se cierra la ventana con todo y queda
// una en blanco, con el «Personal» de serie.
TEST_F(VigiaTest, UnaVentanaEnBlancoNoBorraNada) {
  Pasar(Entera(1));
  Retrato blanca;
  blanca.ventanas = {2};
  blanca.espacios["p"] = {Espacio("Personal", base::ListValue()), 2,
                          /*adoptado=*/true};
  blanca.pines[2] = base::ListValue();
  const Plan plan = Pasar(blanca);

  EXPECT_TRUE(plan.borrar.empty());
  EXPECT_EQ(Guardadas("t"), Webs({"a", "b"}));
  EXPECT_EQ(Guardadas("p"), Webs({"c"}));
  EXPECT_EQ(PinesGuardados(), Texto(Webs({"x", "y"})));
  // Y se repone todo: los dos espacios y los pines.
  ASSERT_EQ(plan.poner.size(), 3u);
  EXPECT_EQ(plan.poner[0].id, "p");
  EXPECT_EQ(plan.poner[1].id, "t");
  EXPECT_EQ(plan.poner[2].valor, Texto(Webs({"x", "y"})));

  // Ya puesto, no se manda ni se repone nada más.
  const Retrato repuesta = Entera(2);
  vigia_.TrasPoner(almacen_, repuesta,
                   {{kTipoEspacio, "p"},
                    {kTipoEspacio, "t"},
                    {kTipoFavoritos, kIdFavoritos}});
  mandados_ = 0;
  EXPECT_TRUE(Pasar(repuesta).poner.empty());
  EXPECT_EQ(mandados_, 0);
}

TEST_F(VigiaTest, AlArrancarSinLaSesionTampoco) {
  Pasar(Entera(1));
  vigia_.Olvidar();
  Retrato blanca;
  blanca.ventanas = {1};
  blanca.espacios["p"] = {Espacio("Personal", base::ListValue()), 1, true};
  const Plan plan = Pasar(blanca);
  EXPECT_TRUE(plan.borrar.empty());
  EXPECT_EQ(plan.poner.size(), 3u);
  EXPECT_EQ(Guardadas("p"), Webs({"c"}));
}

// La sesión vuelve con el espacio, pero le faltan webs.
TEST_F(VigiaTest, UnEspacioQueVuelveIncompletoSeCompleta) {
  Pasar(Entera(1));
  vigia_.Olvidar();
  Retrato r = Entera(5);
  r.espacios["t"].valor = Espacio("Trabajo", Webs({"b", "nueva"}));
  const Plan plan = Pasar(r);
  ASSERT_EQ(plan.poner.size(), 1u);
  EXPECT_EQ(Guardadas("t"), Webs({"b", "nueva", "a"}));
}

TEST_F(VigiaTest, LoQueSeQuitaConLaVentanaAbiertaSeBorra) {
  Pasar(Entera());
  Retrato r = Entera();
  r.espacios["t"].valor = Espacio("Trabajo", Webs({"a"}));
  Plan plan = Pasar(r);
  EXPECT_TRUE(plan.poner.empty());
  EXPECT_EQ(Guardadas("t"), Webs({"a"}));

  r.espacios.erase("t");
  plan = Pasar(r);
  EXPECT_EQ(plan.borrar, std::vector<std::string>{"t"});
  EXPECT_TRUE(plan.poner.empty());
  EXPECT_TRUE(Pasar(r).poner.empty());
}

// Se borran todos los espacios, uno detrás de otro: no se reponen.
TEST_F(VigiaTest, BorrarlosTodosVale) {
  Pasar(Entera());
  Retrato r = Entera();
  r.espacios.clear();
  r.espacios["nuevo"] = {Espacio("Otro", base::ListValue()), 1};
  EXPECT_EQ(Pasar(r).borrar.size(), 2u);
  EXPECT_TRUE(Pasar(r).poner.empty());
}

// Borrar «Personal» y crear otro que se llama igual no lo resucita.
TEST_F(VigiaTest, OtroConElMismoNombreEnLaMismaVentanaEmpiezaVacio) {
  Pasar(Entera());
  Retrato r = Entera();
  r.espacios["p"] = {Espacio("Personal", base::ListValue()), 1, true};
  EXPECT_TRUE(Pasar(r).poner.empty());
  EXPECT_TRUE(Guardadas("p").empty());
}

TEST_F(VigiaTest, CerrarUnaDeDosVentanasNoBorraSusEspacios) {
  Retrato r = Entera(1);
  r.ventanas = {2, 1};
  r.espacios["otro"] = {Espacio("Otro", Webs({"o"})), 2};
  r.pines[2] = base::ListValue();
  Pasar(r);
  r.ventanas = {1};
  r.espacios.erase("otro");
  r.pines.erase(2);
  const Plan plan = Pasar(r);
  EXPECT_TRUE(plan.borrar.empty());
  EXPECT_TRUE(plan.poner.empty());  // Aquí siguen los demás: no se llenan.
  EXPECT_EQ(Guardadas("otro"), Webs({"o"}));
}

TEST_F(VigiaTest, LosPinesDeDosVentanasNoSePisan) {
  Retrato r = Entera(1);
  Pasar(r);
  // Una segunda ventana, sin pines, delante.
  r.ventanas = {2, 1};
  r.pines[2] = base::ListValue();
  mandados_ = 0;
  EXPECT_TRUE(Pasar(r).poner.empty());
  EXPECT_EQ(mandados_, 0);
  // En ella se añade uno: se suma.
  r.pines[2] = Webs({"z"});
  Pasar(r);
  EXPECT_EQ(PinesGuardados(), Texto(Webs({"x", "y", "z"})));
  // En la primera se quita otro.
  r.pines[1] = Webs({"y"});
  Pasar(r);
  EXPECT_EQ(PinesGuardados(), Texto(Webs({"y", "z"})));
  // Y al cerrarla, el suyo pasa a la que queda.
  r.ventanas = {2};
  r.pines.erase(1);
  const Plan plan = Pasar(r);
  ASSERT_EQ(plan.poner.size(), 1u);
  EXPECT_EQ(plan.poner[0].valor, Texto(Webs({"z", "y"})));
  EXPECT_EQ(PinesGuardados(), Texto(Webs({"y", "z"})));
}

TEST_F(VigiaTest, UnPinLlevadoAOtraVentanaSigue) {
  Retrato r = Entera(1);
  Pasar(r);
  r.ventanas = {2, 1};
  r.pines[1] = Webs({"x"});
  r.pines[2] = Webs({"y"});
  EXPECT_TRUE(Pasar(r).poner.empty());
  EXPECT_EQ(PinesGuardados(), Texto(Webs({"x", "y"})));
}

TEST_F(VigiaTest, QuitarOrdenarYRenombrarPines) {
  Retrato r = Entera();
  Pasar(r);
  r.pines[1] = Webs({"y", "x"});
  Pasar(r);
  EXPECT_EQ(PinesGuardados(), Texto(Webs({"y", "x"})));
  r.pines[1][0].GetDict().Set("n", "Mi web");
  Pasar(r);
  EXPECT_EQ(PinesGuardados(), Texto(r.pines[1]));
  r.pines[1] = base::ListValue();
  EXPECT_TRUE(Pasar(r).poner.empty());
  EXPECT_EQ(PinesGuardados(), "[]");
  EXPECT_TRUE(Pasar(r).poner.empty());
}

// Lo que llega de otro equipo no vuelve; lo que se le ha sumado aquí, sí.
TEST_F(VigiaTest, LoQueLlegaNoVuelve) {
  Pasar(Entera());
  Almacen otro("dos");
  for (const Registro& registro : almacen_.QueLeFalta({})) {
    otro.Mezclar(registro);
  }
  ASSERT_TRUE(almacen_.Mezclar(
      *otro.Cambiar(kTipoEspacio, "t", Espacio("Trabajo", Webs({"a"})))));
  Retrato r = Entera();
  r.espacios["t"].valor = Espacio("Trabajo", Webs({"a"}));
  vigia_.TrasPoner(almacen_, r, {{kTipoEspacio, "t"}});
  mandados_ = 0;
  Pasar(r);
  EXPECT_EQ(mandados_, 0);

  r.espacios["t"].valor = Espacio("Trabajo", Webs({"a", "mia"}));
  vigia_.TrasPoner(almacen_, r, {{kTipoEspacio, "t"}});
  Pasar(r);
  EXPECT_EQ(mandados_, 1);
  EXPECT_EQ(Guardadas("t"), Webs({"a", "mia"}));
}

TEST(UnirTest, CadaWebEnSuCarpeta) {
  base::ListValue aqui = Webs({"a"});
  aqui.Append(Carpeta("1", "Uno", Webs({"b"})));
  aqui.Append(Carpeta("local", "Dos", Webs({"c"})));

  base::ListValue otra = Webs({"a", "d"});
  otra.Append(Carpeta("1", "Uno (antes)", Webs({"b", "e"})));
  otra.Append(Carpeta("2", "Dos", Webs({"c", "f"})));
  base::ListValue dentro = Webs({"g"});
  dentro.Append(Carpeta("4", "Cuatro", Webs({"h"})));
  otra.Append(Carpeta("3", "Tres", std::move(dentro)));

  EXPECT_TRUE(FaltaAlgo(aqui, otra));
  const base::ListValue unida = Unir(aqui, otra);
  EXPECT_FALSE(FaltaAlgo(unida, otra));
  EXPECT_FALSE(FaltaAlgo(unida, aqui));

  base::ListValue esperada = Webs({"a"});
  esperada.Append(Carpeta("1", "Uno", Webs({"b", "e"})));
  esperada.Append(Carpeta("local", "Dos", Webs({"c", "f"})));
  esperada.Append(Webs({"d"})[0].Clone());
  // «d» se añade antes que lo de las carpetas que faltan.
  base::ListValue tres = Webs({"g"});
  tres.Append(Carpeta("4", "Cuatro", Webs({"h"})));
  esperada.Append(Carpeta("3", "Tres", std::move(tres)));
  EXPECT_EQ(unida, esperada);
}

TEST(UnirTest, LasRepetidasCuentanYLosArchivosNo) {
  EXPECT_TRUE(FaltaAlgo(Webs({"a"}), Webs({"a", "a"})));
  EXPECT_EQ(Unir(Webs({"a"}), Webs({"a", "a"})), Webs({"a", "a"}));
  base::ListValue archivo;
  archivo.Append(base::DictValue().Set("u", "file:///C:/a.pdf").Set("t", "a"));
  EXPECT_FALSE(FaltaAlgo(base::ListValue(), archivo));
  EXPECT_TRUE(Unir(base::ListValue(), archivo).empty());
  EXPECT_EQ(Unir(base::ListValue(), archivo, /*todo=*/true), archivo);
}

}  // namespace
}  // namespace rumba::sincro::lateral
