#include "rumba/sincro/vigia.h"

#include <optional>
#include <string>
#include <utility>
#include <vector>

#include "base/json/json_reader.h"
#include "base/json/json_writer.h"
#include "base/time/time.h"
#include "rumba/sincro/mezcla.h"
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
  Plan Mirar(const Retrato& retrato, bool revivir = false) {
    Plan plan = vigia_.Revisar(almacen_, retrato, hora_, revivir);
    hora_ += base::Seconds(1);
    mandados_ += plan.mandar.size();
    return plan;
  }

  // Lo mismo, esperando a que se resuelvan las dudas.
  Plan Pasar(const Retrato& retrato) {
    Plan plan = Mirar(retrato);
    while (plan.en_duda) {
      Plan otro = Mirar(retrato);
      for (Registro& registro : otro.mandar) {
        plan.mandar.push_back(std::move(registro));
      }
      for (Cambio& cambio : otro.poner) {
        plan.poner.push_back(std::move(cambio));
      }
      plan.en_duda = otro.en_duda;
    }
    return plan;
  }

  static std::vector<std::string> Borrados(const Plan& plan) {
    std::vector<std::string> ids;
    for (const Registro& registro : plan.mandar) {
      if (registro.borrado()) {
        ids.push_back(registro.id);
      }
    }
    return ids;
  }

  base::ListValue Guardadas(const std::string& id) {
    const Registro* registro = almacen_.Buscar(kTipoEspacio, id);
    if (!registro || registro->borrado()) {
      return base::ListValue();
    }
    return base::JSONReader::ReadDict(mezcla::Limpiar(*registro->valor),
                                      base::JSON_PARSE_RFC)
        ->FindList("f")
        ->Clone();
  }

  std::string PinesGuardados() {
    const Registro* registro = almacen_.Buscar(kTipoFavoritos, kIdFavoritos);
    return registro && registro->valor ? mezcla::Limpiar(*registro->valor) : "";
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
  base::Time hora_ = base::Time::Now();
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

  EXPECT_TRUE(Borrados(plan).empty());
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
  vigia_.TrasPoner(repuesta,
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
  EXPECT_TRUE(Borrados(plan).empty());
  EXPECT_EQ(plan.poner.size(), 3u);
  EXPECT_EQ(Guardadas("p"), Webs({"c"}));
}

// Dos equipos crean «Trabajo» cada uno por su lado.
TEST_F(VigiaTest, DosEspaciosIgualesSeUnen) {
  Pasar(Entera(1));
  Retrato r = Entera(1);
  r.espacios["a"] = {Espacio("Trabajo", Webs({"b", "nueva"})), 1};
  const Plan plan = Pasar(r);
  EXPECT_EQ(Borrados(plan), std::vector<std::string>{"t"});
  EXPECT_EQ(Guardadas("a"), Webs({"b", "nueva", "a"}));
  ASSERT_EQ(plan.poner.size(), 2u);
  EXPECT_EQ(plan.poner[0].id, "a");
  EXPECT_EQ(plan.poner[1].id, "t");
  EXPECT_TRUE(plan.poner[1].valor.empty());

  // Ya unidos, no pasa nada más.
  Retrato unido = Entera(1);
  unido.espacios.erase("t");
  unido.espacios["a"] = {Espacio("Trabajo", Webs({"b", "nueva", "a"})), 1};
  vigia_.TrasPoner(unido, {{kTipoEspacio, "a"}, {kTipoEspacio, "t"}});
  mandados_ = 0;
  EXPECT_TRUE(Pasar(unido).poner.empty());
  EXPECT_EQ(mandados_, 0);
}

TEST_F(VigiaTest, ConOtroColorOSinNombreNoSonElMismo) {
  Retrato r = Entera(1);
  r.espacios["a"] = {Texto(base::DictValue()
                               .Set("n", "Trabajo")
                               .Set("c", 3)
                               .Set("o", 0)
                               .Set("f", Webs({"z"}))),
                     1};
  r.espacios["s1"] = {Espacio("", Webs({"m"})), 1};
  r.espacios["s2"] = {Espacio("", Webs({"n"})), 1};
  const Plan plan = Pasar(r);
  EXPECT_TRUE(Borrados(plan).empty());
  EXPECT_TRUE(plan.poner.empty());
}

// Los dos equipos los unen a la vez, sin haberse hablado.
TEST_F(VigiaTest, UnidosALaVezEnDosEquiposQuedanIgual) {
  Almacen otro("dos");
  Vigia su_vigia;
  Retrato r = Entera(1);
  Pasar(r);
  Retrato suyo;
  suyo.ventanas = {7};
  suyo.espacios["a"] = {Espacio("Trabajo", Webs({"b", "nueva"})), 7};
  su_vigia.Revisar(otro, suyo, hora_);
  // Cada uno recibe lo del otro.
  const Registro de_aqui = *almacen_.Buscar(kTipoEspacio, "t");
  const Registro de_alli = *otro.Buscar(kTipoEspacio, "a");
  mezcla::Recibir(almacen_, de_alli);
  mezcla::Recibir(otro, de_aqui);
  const Plan mio = vigia_.Revisar(almacen_, r, hora_);
  const Plan de_el = su_vigia.Revisar(otro, suyo, hora_);
  for (const Registro& registro : mio.mandar) {
    mezcla::Recibir(otro, registro);
  }
  for (const Registro& registro : de_el.mandar) {
    mezcla::Recibir(almacen_, registro);
  }
  for (const Almacen* almacen : {&almacen_, &otro}) {
    EXPECT_TRUE(almacen->Buscar(kTipoEspacio, "t")->borrado());
    EXPECT_EQ(mezcla::Limpiar(*almacen->Buscar(kTipoEspacio, "a")->valor),
              Espacio("Trabajo", Webs({"b", "nueva", "a"})));
  }
}

// La misma web con otro nombre no se pierde al unirlos.
TEST(UnirEspaciosTest, ConservaLosNombres) {
  const auto web = [](const std::string& nombre) {
    base::DictValue v;
    v.Set("u", "https://misma.example/");
    v.Set("t", "Misma");
    if (!nombre.empty()) {
      v.Set("n", nombre);
    }
    return v;
  };
  EXPECT_EQ(UnirEspacios(base::ListValue().Append(web("uno")),
                         base::ListValue().Append(web("dos"))),
            base::ListValue().Append(web("uno")).Append(web("dos")));
  EXPECT_EQ(UnirEspacios(base::ListValue().Append(web("")),
                         base::ListValue().Append(web("dos"))),
            base::ListValue().Append(web("dos")));
  EXPECT_EQ(UnirEspacios(base::ListValue().Append(web("uno")),
                         base::ListValue().Append(web("uno"))),
            base::ListValue().Append(web("uno")));
}

// La sesión vuelve con el espacio, pero le faltan webs.
TEST_F(VigiaTest, UnEspacioQueVuelveIncompletoSeCompleta) {
  Pasar(Entera(1));
  vigia_.Olvidar();
  Retrato r = Entera(5);
  r.espacios["t"].valor = Espacio("Trabajo", Webs({"b", "nueva"}));
  const Plan plan = Pasar(r);
  ASSERT_EQ(plan.poner.size(), 1u);
  EXPECT_EQ(Guardadas("t"), Webs({"a", "b", "nueva"}));
}

// Con la misma dirección, cada uno conserva su nombre.
base::DictValue Igual(const std::string& nombre) {
  return base::DictValue()
      .Set("u", "https://misma.example/")
      .Set("t", "misma")
      .Set("n", nombre);
}

base::ListValue Iguales(const std::vector<std::string>& nombres) {
  base::ListValue lista;
  for (const std::string& nombre : nombres) {
    lista.Append(Igual(nombre));
  }
  return lista;
}

TEST_F(VigiaTest, UnirReponeElQueFaltaYNoOtroIgual) {
  EXPECT_EQ(Texto(Unir(Iguales({"b", "c"}), Iguales({"a", "b", "c"}),
                       /*todo=*/true)),
            Texto(Iguales({"b", "c", "a"})));
}

TEST_F(VigiaTest, PinesIgualesConservanSuNombre) {
  Retrato r = Entera();
  r.pines[1] = Iguales({"a", "b", "c"});
  Pasar(r);
  EXPECT_EQ(PinesGuardados(), Texto(Iguales({"a", "b", "c"})));
  r.pines[1] = Iguales({"a", "B", "c"});
  Pasar(r);
  EXPECT_EQ(PinesGuardados(), Texto(Iguales({"a", "B", "c"})));
  r.pines[1] = Iguales({"B", "c"});
  Pasar(r);
  EXPECT_EQ(PinesGuardados(), Texto(Iguales({"B", "c"})));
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
  EXPECT_EQ(Borrados(plan), std::vector<std::string>{"t"});
  EXPECT_TRUE(plan.poner.empty());
  EXPECT_TRUE(Pasar(r).poner.empty());
}

// Se borran todos los espacios, uno detrás de otro: no se reponen.
TEST_F(VigiaTest, BorrarlosTodosVale) {
  Pasar(Entera());
  Retrato r = Entera();
  r.espacios.clear();
  r.espacios["nuevo"] = {Espacio("Otro", base::ListValue()), 1};
  EXPECT_EQ(Borrados(Pasar(r)).size(), 2u);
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
  EXPECT_TRUE(Borrados(plan).empty());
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
// El fallo del 27 de diciembre de 2026: los nombres puestos en un equipo volvían
// a los de antes al abrir Rumba en otro que estaba cerrado.
TEST_F(VigiaTest, LosPinesRenombradosMientrasEstabaCerradoNoVuelven) {
  Pasar(Entera(1));
  Almacen otro{"otro"};
  const Registro* const mio = almacen_.Buscar(kTipoFavoritos, kIdFavoritos);
  otro.Mezclar(*mio);
  base::ListValue nuevos = Webs({"y", "x"});
  nuevos[0].GetDict().Set("n", "Mi web");
  const std::optional<Registro> llegado = otro.Cambiar(
      kTipoFavoritos, kIdFavoritos,
      mezcla::Anotar(mio,
                     {.antes = PinesGuardados(),
                      .ahora = Texto(nuevos),
                      .quitar = true},
                     otro.Proxima(), hora_));
  ASSERT_TRUE(llegado);

  // Se cierra, y al abrir llega el cambio antes de mirar las ventanas.
  const base::DictValue guardado = vigia_.AValor();
  vigia_.CargarDeValor(guardado);
  mezcla::Recibir(almacen_, *llegado);
  const Plan plan = Pasar(Entera(5));

  EXPECT_TRUE(plan.mandar.empty());
  EXPECT_EQ(PinesGuardados(), Texto(nuevos));
  // Y se ponen en la ventana.
  ASSERT_EQ(plan.poner.size(), 1u);
  EXPECT_EQ(plan.poner[0].tipo, kTipoFavoritos);
  EXPECT_EQ(plan.poner[0].valor, Texto(nuevos));
}

TEST_F(VigiaTest, OtraVentanaNoDevuelveLosNombresDeAntes) {
  Retrato r = Entera(1);
  r.ventanas = {1, 2};
  r.pines[2] = Webs({"x", "y"});
  Pasar(r);
  r.pines[1][0].GetDict().Set("n", "Mi web");
  Pasar(r);
  // En la segunda sigue con el de antes, y se cambia otra cosa.
  r.pines[2][1].GetDict().Set("n", "Otra");
  Pasar(r);
  base::ListValue los_dos = Webs({"x", "y"});
  los_dos[0].GetDict().Set("n", "Mi web");
  los_dos[1].GetDict().Set("n", "Otra");
  EXPECT_EQ(PinesGuardados(), Texto(los_dos));
}

TEST_F(VigiaTest, LoQueLlegaNoVuelve) {
  Pasar(Entera());
  Retrato r = Entera();
  r.espacios["t"].valor = Espacio("Trabajo", Webs({"a"}));
  vigia_.TrasPoner(r, {{kTipoEspacio, "t"}});
  mandados_ = 0;
  Pasar(r);
  EXPECT_EQ(mandados_, 0);
  r.espacios["t"].valor = Espacio("Trabajo", Webs({"a", "mia"}));
  Pasar(r);
  EXPECT_EQ(mandados_, 1);
}

// Un espacio que desaparece o se vacía un momento no se borra en los demás.
TEST_F(VigiaTest, UnaAusenciaBreveNoCuenta) {
  Pasar(Entera());
  mandados_ = 0;
  Retrato r = Entera();
  r.espacios.erase("t");
  r.espacios["p"].valor = Espacio("Personal", Webs({"c"}));
  EXPECT_TRUE(Mirar(r).en_duda);
  EXPECT_TRUE(Mirar(r).mandar.empty());
  EXPECT_TRUE(Mirar(Entera()).mandar.empty());

  r = Entera();
  r.espacios["t"].valor = Espacio("Trabajo", base::ListValue());
  r.pines[1] = base::ListValue();
  const Plan plan = Mirar(r);
  EXPECT_TRUE(plan.en_duda);
  EXPECT_TRUE(plan.mandar.empty());
  EXPECT_TRUE(plan.poner.empty());
  EXPECT_FALSE(Mirar(Entera()).en_duda);
  EXPECT_EQ(mandados_, 0);
  EXPECT_EQ(Guardadas("t"), Webs({"a", "b"}));
}

// Al volver a abrir: lo que se quitó en otro equipo no resucita, y lo que se
// añadió aquí justo antes de cerrar sí sale.
TEST_F(VigiaTest, AlVolverAAbrirSabeQuienHaCambiadoQue) {
  Pasar(Entera());
  const base::DictValue guardado = vigia_.AValor();
  Almacen otro("dos");
  for (const Registro& registro : almacen_.QueLeFalta({})) {
    otro.Mezclar(registro);
  }
  // El otro quita «b» y el pin «y», y borra «Personal».
  const auto cambiar = [&](const std::string& tipo, const std::string& id,
                           const std::string& antes, const std::string& ahora) {
    mezcla::Recibir(almacen_,
                    *otro.Cambiar(tipo, id,
                                  mezcla::Anotar(otro.Buscar(tipo, id),
                                                 {.antes = antes,
                                                  .ahora = ahora,
                                                  .quitar = true},
                                                 otro.Proxima(), hora_)));
  };
  cambiar(kTipoEspacio, "t", Espacio("Trabajo", Webs({"a", "b"})),
          Espacio("Trabajo", Webs({"a"})));
  cambiar(kTipoFavoritos, kIdFavoritos, Texto(Webs({"x", "y"})),
          Texto(Webs({"x"})));
  mezcla::Recibir(almacen_, *otro.Borrar(kTipoEspacio, "p", hora_));

  vigia_.CargarDeValor(guardado);
  Retrato r = Entera(7);
  r.espacios["t"].valor = Espacio("Trabajo", Webs({"a", "b", "mia"}));
  const Plan plan = Pasar(r);
  EXPECT_EQ(Guardadas("t"), Webs({"a", "mia"}));
  EXPECT_EQ(PinesGuardados(), Texto(Webs({"x"})));
  EXPECT_TRUE(almacen_.Buscar(kTipoEspacio, "p")->borrado());
  ASSERT_EQ(plan.poner.size(), 2u);
  EXPECT_EQ(plan.poner[0].id, "p");
  EXPECT_TRUE(plan.poner[0].valor.empty());
  EXPECT_EQ(plan.poner[1].valor, Espacio("Trabajo", Webs({"a", "mia"})));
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
