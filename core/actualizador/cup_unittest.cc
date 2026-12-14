// Comprueba que el código CUP de Chromium (el mismo que usa el actualizador)
// acepta las respuestas que firma el servidor de Rumba con su clave.

#include "components/client_update_protocol/cup.h"

#include <memory>
#include <string>

#include "base/containers/span.h"
#include "rumba/actualizador/clave_cup.h"
#include "rumba/actualizador/prueba_cup.h"
#include "testing/gtest/include/gtest/gtest.h"

namespace {

std::unique_ptr<client_update_protocol::Cup> Preparar(uint32_t nonce = 42) {
  auto cup = std::make_unique<client_update_protocol::Cup>(
      rumba::actualizador::kVersionClaveCup,
      base::span<const uint8_t>(rumba::actualizador::kClaveCup));
  cup->PrepareRequestParameters(kPeticionCup);
  cup->OverrideNonceForTesting(rumba::actualizador::kVersionClaveCup, nonce);
  return cup;
}

}  // namespace

TEST(CupRumba, AceptaLaFirmaDelServidor) {
  EXPECT_TRUE(Preparar()->ValidateResponse(kRespuestaCup, kPruebaCup));
}

TEST(CupRumba, RechazaUnaRespuestaCambiada) {
  std::string cambiada(kRespuestaCup);
  cambiada.replace(cambiada.find("160.0.8195.1901"), 15, "999.0.8195.1901");
  EXPECT_FALSE(Preparar()->ValidateResponse(cambiada, kPruebaCup));
}

TEST(CupRumba, RechazaOtroNonce) {
  EXPECT_FALSE(Preparar(43)->ValidateResponse(kRespuestaCup, kPruebaCup));
}
