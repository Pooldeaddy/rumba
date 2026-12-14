#include "rumba/barra_lateral/iconos.h"

namespace rumba {

namespace {

using enum gfx::CommandType;

// Luna creciente: un círculo de radio 7 al que le quita un bocado otro de
// radio 6 desplazado arriba a la derecha.
constexpr gfx::PathElement kLuna[] = {
    CANVAS_DIMENSIONS, 20,
    MOVE_TO, 8.36f, 3.19f,
    ARC_TO, 7, 7, 0, 1, 0, 16.81f, 11.64f,
    ARC_TO, 6, 6, 0, 0, 1, 8.36f, 3.19f,
    CLOSE};

// Escudo.
constexpr gfx::PathElement kEscudo[] = {
    CANVAS_DIMENSIONS, 20,
    MOVE_TO, 10, 2,
    LINE_TO, 16.5f, 4.5f,
    V_LINE_TO, 9.5f,
    CUBIC_TO, 16.5f, 13.5f, 13.7f, 16.6f, 10, 18,
    CUBIC_TO, 6.3f, 16.6f, 3.5f, 13.5f, 3.5f, 9.5f,
    V_LINE_TO, 4.5f,
    CLOSE};

constexpr gfx::VectorIconRep kLunaRep[] = {{kLuna}};
constexpr gfx::VectorIconRep kEscudoRep[] = {{kEscudo}};

}  // namespace

constexpr gfx::VectorIcon kIconoLuna(kLunaRep, 1, "rumba::kIconoLuna");
constexpr gfx::VectorIcon kIconoEscudo(kEscudoRep, 1, "rumba::kIconoEscudo");

}  // namespace rumba
