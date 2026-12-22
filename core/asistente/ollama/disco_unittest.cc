#include "rumba/asistente/ollama/disco.h"

#include "base/command_line.h"
#include "base/containers/span.h"
#include "base/files/file_util.h"
#include "base/files/scoped_temp_dir.h"
#include "base/memory/scoped_refptr.h"
#include "base/process/launch.h"
#include "base/strings/string_number_conversions.h"
#include "build/build_config.h"
#include "crypto/hash.h"
#include "testing/gtest/include/gtest/gtest.h"
#include "third_party/zlib/google/zip.h"

namespace rumba::asistente {
namespace {

constexpr int64_t kGB = 1000 * 1000 * 1000;
#if BUILDFLAG(IS_WIN)
constexpr char kPrograma[] = "ollama.exe";
#else
constexpr char kPrograma[] = "ollama";
#endif

class OllamaDiscoTest : public testing::Test {
 protected:
  void SetUp() override {
    ASSERT_TRUE(temporal_.CreateUniqueTempDir());
    carpeta_ = temporal_.GetPath().AppendASCII("Ollama");
  }

  // Deja en su sitio una descarga con esos archivos.
  void Empaquetar(const std::string& nombre) {
    const base::FilePath origen = temporal_.GetPath().AppendASCII("origen");
    ASSERT_TRUE(base::CreateDirectory(origen.AppendASCII("lib")));
    ASSERT_TRUE(base::WriteFile(origen.AppendASCII(nombre), "programa"));
    ASSERT_TRUE(
        base::WriteFile(origen.AppendASCII("lib").AppendASCII("a.dll"), "a"));
    ASSERT_TRUE(base::CreateDirectory(carpeta_));
#if BUILDFLAG(IS_MAC)
    base::CommandLine tar(base::FilePath("/usr/bin/tar"));
    tar.AppendArg("-czf");
    tar.AppendArgPath(RutaDescarga(carpeta_));
    tar.AppendArg("-C");
    tar.AppendArgPath(origen);
    tar.AppendArg(".");
    std::string salida;
    ASSERT_TRUE(base::GetAppOutput(tar, &salida));
#else
    ASSERT_TRUE(zip::Zip(origen, RutaDescarga(carpeta_), false));
#endif
  }

  static std::string Huella(const std::string& datos) {
    return base::HexEncode(crypto::hash::Sha256(base::as_byte_span(datos)));
  }

  base::ScopedTempDir temporal_;
  base::FilePath carpeta_;
};

TEST_F(OllamaDiscoTest, SigueUnaDescargaAMedias) {
  const base::FilePath ruta = RutaDescarga(carpeta_);
  {
    Descarga d(ruta);
    EXPECT_EQ(0, d.Abrir());
    EXPECT_TRUE(d.Escribir("hola "));
  }
  EXPECT_EQ(5, MirarEquipo(carpeta_).a_medias);
  Descarga d(ruta);
  EXPECT_EQ(5, d.Abrir());
  EXPECT_TRUE(d.Escribir("mundo"));
  EXPECT_TRUE(d.Comprobar(10, Huella("hola mundo")));
  EXPECT_TRUE(base::PathExists(ruta));
}

TEST_F(OllamaDiscoTest, ReiniciaLaDescarga) {
  const base::FilePath ruta = RutaDescarga(carpeta_);
  Descarga d(ruta);
  ASSERT_EQ(0, d.Abrir());
  EXPECT_TRUE(d.Escribir("esto sobra"));
  EXPECT_TRUE(d.Reiniciar());
  EXPECT_TRUE(d.Escribir("bien"));
  EXPECT_TRUE(d.Comprobar(4, Huella("bien")));
}

TEST_F(OllamaDiscoTest, BorraLoQueNoCoincide) {
  const base::FilePath ruta = RutaDescarga(carpeta_);
  Descarga d(ruta);
  ASSERT_EQ(0, d.Abrir());
  EXPECT_TRUE(d.Escribir("otra cosa"));
  EXPECT_FALSE(d.Comprobar(9, Huella("hola mundo")));
  EXPECT_FALSE(base::PathExists(ruta));
}

TEST_F(OllamaDiscoTest, SacaElPrograma) {
  Empaquetar(kPrograma);
  // Una versión de antes, que se quita.
  const base::FilePath vieja =
      carpeta_.AppendASCII("programa").AppendASCII("0.0.1");
  ASSERT_TRUE(base::CreateDirectory(vieja));
  EXPECT_TRUE(MirarEquipo(carpeta_).nuestro.empty());

  EXPECT_TRUE(Extraer(carpeta_, base::MakeRefCounted<Parada>()));
  const Equipo equipo = MirarEquipo(carpeta_);
  EXPECT_TRUE(equipo.al_dia);
  EXPECT_FALSE(equipo.nuestro.empty());
  EXPECT_FALSE(base::PathExists(vieja));
  EXPECT_FALSE(base::PathExists(RutaDescarga(carpeta_)));
  EXPECT_TRUE(Borrar(carpeta_));
  EXPECT_FALSE(base::PathExists(carpeta_));
}

TEST_F(OllamaDiscoTest, NoVaLoQueNoEsOllama) {
  Empaquetar("otro.exe");
  EXPECT_FALSE(Extraer(carpeta_, base::MakeRefCounted<Parada>()));
  EXPECT_TRUE(MirarEquipo(carpeta_).nuestro.empty());
}

TEST_F(OllamaDiscoTest, SePuedeParar) {
  Empaquetar(kPrograma);
  auto parada = base::MakeRefCounted<Parada>();
  parada->data.Set();
  EXPECT_FALSE(Extraer(carpeta_, parada));
  EXPECT_TRUE(MirarEquipo(carpeta_).nuestro.empty());
  // Lo descargado se queda, para no volver a bajarlo.
  EXPECT_TRUE(base::PathExists(RutaDescarga(carpeta_)));
}

TEST(OllamaModelosTest, SegunElEquipo) {
  EXPECT_STREQ("granite4:3b", ModeloPara(0, 4 * kGB).id);
  EXPECT_STREQ("ministral-3:3b", ModeloPara(0, 8 * kGB).id);
  // Sin tarjeta gráfica, uno grande iría demasiado lento.
  EXPECT_STREQ("ministral-3:3b", ModeloPara(0, 64 * kGB).id);
  EXPECT_STREQ("ministral-3:3b", ModeloPara(8 * kGB, 16 * kGB).id);
  // Aunque la tarjeta pueda con más: el de 8B ya contesta deprisa.
  EXPECT_STREQ("ministral-3:8b", ModeloPara(12 * kGB, 16 * kGB).id);
  EXPECT_STREQ("ministral-3:8b", ModeloPara(24 * kGB, 32 * kGB).id);
}

}  // namespace
}  // namespace rumba::asistente
