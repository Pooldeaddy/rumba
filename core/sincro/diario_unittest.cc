#include "rumba/sincro/diario.h"

#include "base/files/file_util.h"
#include "base/files/scoped_temp_dir.h"
#include "base/task/sequenced_task_runner.h"
#include "base/test/task_environment.h"
#include "testing/gtest/include/gtest/gtest.h"

namespace rumba::sincro {
namespace {

class DiarioTest : public testing::Test {
 protected:
  void SetUp() override { ASSERT_TRUE(carpeta_.CreateUniqueTempDir()); }

  std::string Escrito() {
    entorno_.RunUntilIdle();
    std::string texto;
    base::ReadFileToString(Ruta(), &texto);
    return texto;
  }
  base::FilePath Ruta() { return carpeta_.GetPath().Append(kArchivoDiario); }

  base::test::TaskEnvironment entorno_;
  base::ScopedTempDir carpeta_;
};

constexpr char kAntes[] =
    R"({"n":"Casa","c":1,"o":0,"f":[{"u":"https://banco.example/","t":"Banco"}]})";
constexpr char kAhora[] =
    R"({"n":"Casa","c":1,"o":2,"f":[{"u":"https://banco.example/",)"
    R"("t":"Banco","n":"Mis ahorros"}]})";

TEST_F(DiarioTest, DiceQueCambiaSinDecirElQue) {
  Diario diario(Ruta(), "sal", base::SequencedTaskRunner::GetCurrentDefault());
  Registro registro;
  registro.tipo = "espacio";
  registro.id = "abcdef123456";
  registro.marca = {7, "equipo"};
  registro.valor = kAntes;
  diario.Partir(registro);
  registro.valor = kAhora;
  diario.Cambio("cambia aquí", registro);
  diario.Puesto("espacio", registro.id, kAhora, kAntes);

  const std::string texto = Escrito();
  EXPECT_NE(texto.find("web " + diario.Huella("https://banco.example/") +
                       ": nombre - -> " + diario.Huella("Mis ahorros")),
            std::string::npos)
      << texto;
  EXPECT_NE(texto.find("NO COINCIDE"), std::string::npos);
  for (const char* secreto : {"banco", "Banco", "ahorros", "Casa"}) {
    EXPECT_EQ(texto.find(secreto), std::string::npos) << secreto;
  }
}

TEST_F(DiarioTest, LaHuellaDependeDeLaCadena) {
  const auto archivo = base::SequencedTaskRunner::GetCurrentDefault();
  EXPECT_EQ(Diario(Ruta(), "a", archivo).Huella("x"),
            Diario(Ruta(), "a", archivo).Huella("x"));
  EXPECT_NE(Diario(Ruta(), "a", archivo).Huella("x"),
            Diario(Ruta(), "b", archivo).Huella("x"));
}

TEST_F(DiarioTest, ElMismoEstadoNoSeRepite) {
  Diario diario(Ruta(), "sal", base::SequencedTaskRunner::GetCurrentDefault());
  diario.Estado("a", "uno");
  const std::string texto = Escrito();
  diario.Estado("a", "uno");
  EXPECT_EQ(Escrito(), texto);
  diario.Estado("a", "dos");
  EXPECT_NE(Escrito(), texto);
}

}  // namespace
}  // namespace rumba::sincro
