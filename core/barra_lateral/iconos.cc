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

// Cuatro flechas desde el centro: mover.
constexpr gfx::PathElement kMover[] = {
    CANVAS_DIMENSIONS, 20,
    STROKE, 1.5f,
    MOVE_TO, 10, 2.5f, V_LINE_TO, 17.5f,
    MOVE_TO, 2.5f, 10, H_LINE_TO, 17.5f,
    MOVE_TO, 7.8f, 4.7f, LINE_TO, 10, 2.5f, LINE_TO, 12.2f, 4.7f,
    MOVE_TO, 7.8f, 15.3f, LINE_TO, 10, 17.5f, LINE_TO, 12.2f, 15.3f,
    MOVE_TO, 4.7f, 7.8f, LINE_TO, 2.5f, 10, LINE_TO, 4.7f, 12.2f,
    MOVE_TO, 15.3f, 7.8f, LINE_TO, 17.5f, 10, LINE_TO, 15.3f, 12.2f};

// Una diagonal con flecha en cada punta: cambiar el tamaño.
constexpr gfx::PathElement kTamano[] = {
    CANVAS_DIMENSIONS, 20,
    STROKE, 1.5f,
    MOVE_TO, 4, 4, LINE_TO, 16, 16,
    MOVE_TO, 4, 9, V_LINE_TO, 4, H_LINE_TO, 9,
    MOVE_TO, 16, 11, V_LINE_TO, 16, H_LINE_TO, 11};

// Escudo con los hombros curvos y una marca blanca dentro: protegido.
constexpr gfx::PathElement kEscudo[] = {
    CANVAS_DIMENSIONS, 20,
    MOVE_TO, 10, 1.8f,
    CUBIC_TO, 12.1f, 3.1f, 14.3f, 3.8f, 16.5f, 3.9f,
    V_LINE_TO, 9.4f,
    CUBIC_TO, 16.5f, 13.6f, 13.8f, 16.7f, 10, 18.2f,
    CUBIC_TO, 6.2f, 16.7f, 3.5f, 13.6f, 3.5f, 9.4f,
    V_LINE_TO, 3.9f,
    CUBIC_TO, 5.7f, 3.8f, 7.9f, 3.1f, 10, 1.8f,
    CLOSE,
    NEW_PATH,
    PATH_COLOR_ARGB, 0xFF, 0xFF, 0xFF, 0xFF,
    STROKE, 1.7f,
    MOVE_TO, 7, 9.9f,
    LINE_TO, 9.2f, 12.1f,
    LINE_TO, 13.2f, 7.8f};

// Escudo solo con el contorno, para páginas donde los escudos no actúan
// (las internas de Rumba, archivos locales…).
constexpr gfx::PathElement kEscudoContorno[] = {
    CANVAS_DIMENSIONS, 20,
    STROKE, 1.5f,
    MOVE_TO, 10, 2.7f,
    CUBIC_TO, 12, 3.9f, 14, 4.5f, 15.75f, 4.6f,
    V_LINE_TO, 9.4f,
    CUBIC_TO, 15.75f, 13.1f, 13.4f, 15.9f, 10, 17.3f,
    CUBIC_TO, 6.6f, 15.9f, 4.25f, 13.1f, 4.25f, 9.4f,
    V_LINE_TO, 4.6f,
    CUBIC_TO, 6, 4.5f, 8, 3.9f, 10, 2.7f,
    CLOSE};

// Escudo en contorno y tachado: escudos quitados en esta web.
constexpr gfx::PathElement kEscudoApagado[] = {
    CANVAS_DIMENSIONS, 20,
    STROKE, 1.5f,
    MOVE_TO, 10, 2.7f,
    CUBIC_TO, 12, 3.9f, 14, 4.5f, 15.75f, 4.6f,
    V_LINE_TO, 9.4f,
    CUBIC_TO, 15.75f, 13.1f, 13.4f, 15.9f, 10, 17.3f,
    CUBIC_TO, 6.6f, 15.9f, 4.25f, 13.1f, 4.25f, 9.4f,
    V_LINE_TO, 4.6f,
    CUBIC_TO, 6, 4.5f, 8, 3.9f, 10, 2.7f,
    CLOSE,
    NEW_PATH,
    STROKE, 1.5f,
    CAP_SQUARE,
    MOVE_TO, 3, 3,
    LINE_TO, 17, 17};

// Chispa de cuatro puntas, con otra pequeña arriba a la derecha.
constexpr gfx::PathElement kChispa[] = {
    CANVAS_DIMENSIONS, 20,
    MOVE_TO, 8.5f, 4,
    CUBIC_TO, 9.2f, 8.4f, 10.6f, 9.8f, 15, 10.5f,
    CUBIC_TO, 10.6f, 11.2f, 9.2f, 12.6f, 8.5f, 17,
    CUBIC_TO, 7.8f, 12.6f, 6.4f, 11.2f, 2, 10.5f,
    CUBIC_TO, 6.4f, 9.8f, 7.8f, 8.4f, 8.5f, 4,
    CLOSE,
    MOVE_TO, 15.5f, 2,
    CUBIC_TO, 15.8f, 3.9f, 16.1f, 4.2f, 18, 4.5f,
    CUBIC_TO, 16.1f, 4.8f, 15.8f, 5.1f, 15.5f, 7,
    CUBIC_TO, 15.2f, 5.1f, 14.9f, 4.8f, 13, 4.5f,
    CUBIC_TO, 14.9f, 4.2f, 15.2f, 3.9f, 15.5f, 2,
    CLOSE};

// El círculo del logo en contorno, con la mitad de abajo (la ola) rellena.
constexpr gfx::PathElement kRumba[] = {
    CANVAS_DIMENSIONS, 20,
    STROKE, 1.5f,
    CIRCLE, 10, 10, 7.25f,
    NEW_PATH,
    MOVE_TO, 3, 11,
    CUBIC_TO, 5.4f, 8.7f, 7.6f, 8.7f, 10, 11,
    CUBIC_TO, 12.4f, 13.3f, 14.6f, 13.3f, 17, 11,
    ARC_TO, 7.1f, 7.1f, 0, 0, 1, 3, 11,
    CLOSE};

constexpr gfx::PathElement kPunto[] = {
    CANVAS_DIMENSIONS, 20,
    CIRCLE, 10, 10, 5.5f};

// Diana del modo concentración.
constexpr gfx::PathElement kDiana[] = {
    CANVAS_DIMENSIONS, 20,
    STROKE, 1.6f,
    CIRCLE, 10, 10, 7.2f,
    CIRCLE, 10, 10, 3.8f,
    CIRCLE, 10, 10, 0.7f};

constexpr gfx::PathElement kCorazon[] = {
    CANVAS_DIMENSIONS, 20,
    STROKE, 1.5f,
    MOVE_TO, 10, 16.2f,
    CUBIC_TO, 5.5f, 12.6f, 3, 10.3f, 3, 7.4f,
    CUBIC_TO, 3, 5.2f, 4.6f, 3.8f, 6.5f, 3.8f,
    CUBIC_TO, 8, 3.8f, 9.2f, 4.6f, 10, 6,
    CUBIC_TO, 10.8f, 4.6f, 12, 3.8f, 13.5f, 3.8f,
    CUBIC_TO, 15.4f, 3.8f, 17, 5.2f, 17, 7.4f,
    CUBIC_TO, 17, 10.3f, 14.5f, 12.6f, 10, 16.2f,
    CLOSE};

// Flecha hasta una barra.
constexpr gfx::PathElement kImportar[] = {
    CANVAS_DIMENSIONS, 20,
    STROKE, 1.5f,
    MOVE_TO, 2.5f, 10,
    H_LINE_TO, 13,
    NEW_PATH,
    STROKE, 1.5f,
    MOVE_TO, 9.2f, 5.8f,
    LINE_TO, 13.4f, 10,
    LINE_TO, 9.2f, 14.2f,
    NEW_PATH,
    STROKE, 1.5f,
    MOVE_TO, 16.8f, 4.5f,
    V_LINE_TO, 15.5f};

constexpr gfx::VectorIconRep kRumbaRep[] = {{kRumba}};
constexpr gfx::VectorIconRep kPuntoRep[] = {{kPunto}};
constexpr gfx::VectorIconRep kCorazonRep[] = {{kCorazon}};
constexpr gfx::VectorIconRep kDianaRep[] = {{kDiana}};
constexpr gfx::VectorIconRep kImportarRep[] = {{kImportar}};
constexpr gfx::VectorIconRep kChispaRep[] = {{kChispa}};
constexpr gfx::VectorIconRep kLunaRep[] = {{kLuna}};
constexpr gfx::VectorIconRep kEscudoRep[] = {{kEscudo}};
constexpr gfx::VectorIconRep kEscudoContornoRep[] = {{kEscudoContorno}};
constexpr gfx::VectorIconRep kEscudoApagadoRep[] = {{kEscudoApagado}};

constexpr gfx::PathElement kReproducir[] = {
    CANVAS_DIMENSIONS, 20,
    MOVE_TO, 6.5f, 4.2f,
    LINE_TO, 15.8f, 10,
    LINE_TO, 6.5f, 15.8f,
    CLOSE};
constexpr gfx::PathElement kPausa[] = {
    CANVAS_DIMENSIONS, 20,
    ROUND_RECT, 5.5f, 4.5f, 3, 11, 1,
    NEW_PATH,
    ROUND_RECT, 11.5f, 4.5f, 3, 11, 1};
constexpr gfx::PathElement kAnterior[] = {
    CANVAS_DIMENSIONS, 20,
    ROUND_RECT, 4.5f, 5, 2, 10, 0.8f,
    NEW_PATH,
    MOVE_TO, 15.5f, 5,
    LINE_TO, 15.5f, 15,
    LINE_TO, 7.5f, 10,
    CLOSE};
constexpr gfx::PathElement kSiguiente[] = {
    CANVAS_DIMENSIONS, 20,
    ROUND_RECT, 13.5f, 5, 2, 10, 0.8f,
    NEW_PATH,
    MOVE_TO, 4.5f, 5,
    LINE_TO, 4.5f, 15,
    LINE_TO, 12.5f, 10,
    CLOSE};
constexpr gfx::PathElement kFlotante[] = {
    CANVAS_DIMENSIONS, 20,
    STROKE, 1.5f,
    ROUND_RECT, 2.75f, 4.25f, 14.5f, 11.5f, 2,
    NEW_PATH,
    ROUND_RECT, 9.5f, 9.5f, 5.5f, 4, 1};
constexpr gfx::PathElement kCerrar[] = {
    CANVAS_DIMENSIONS, 20,
    STROKE, 1.6f,
    MOVE_TO, 5.5f, 5.5f,
    LINE_TO, 14.5f, 14.5f,
    MOVE_TO, 14.5f, 5.5f,
    LINE_TO, 5.5f, 14.5f};

constexpr gfx::PathElement kMinimizar[] = {
    CANVAS_DIMENSIONS, 20,
    STROKE, 1.6f,
    MOVE_TO, 5, 14,
    LINE_TO, 15, 14};

// Tres libros: dos de pie y uno apoyado.
constexpr gfx::PathElement kBiblioteca[] = {
    CANVAS_DIMENSIONS, 20,
    STROKE, 1.5f,
    ROUND_RECT, 2.75f, 3.25f, 3.75f, 13.5f, 1,
    ROUND_RECT, 6.5f, 5.25f, 3.75f, 11.5f, 1,
    MOVE_TO, 11.6f, 5.3f,
    LINE_TO, 14.3f, 4.55f,
    LINE_TO, 17.4f, 15.9f,
    LINE_TO, 14.7f, 16.65f,
    CLOSE};
constexpr gfx::VectorIconRep kMoverRep[] = {{kMover}};
constexpr gfx::VectorIconRep kTamanoRep[] = {{kTamano}};
constexpr gfx::VectorIconRep kBibliotecaRep[] = {{kBiblioteca}};
constexpr gfx::VectorIconRep kReproducirRep[] = {{kReproducir}};
constexpr gfx::VectorIconRep kPausaRep[] = {{kPausa}};
constexpr gfx::VectorIconRep kAnteriorRep[] = {{kAnterior}};
constexpr gfx::VectorIconRep kSiguienteRep[] = {{kSiguiente}};
constexpr gfx::VectorIconRep kFlotanteRep[] = {{kFlotante}};
constexpr gfx::VectorIconRep kCerrarRep[] = {{kCerrar}};
constexpr gfx::VectorIconRep kMinimizarRep[] = {{kMinimizar}};

}  // namespace

constexpr gfx::VectorIcon kIconoBiblioteca(kBibliotecaRep, 1, "rumba::kIconoBiblioteca");
constexpr gfx::VectorIcon kIconoMover(kMoverRep, 1, "rumba::kIconoMover");
constexpr gfx::VectorIcon kIconoTamano(kTamanoRep, 1, "rumba::kIconoTamano");
constexpr gfx::VectorIcon kIconoRumba(kRumbaRep, 1, "rumba::kIconoRumba");
constexpr gfx::VectorIcon kIconoReproducir(kReproducirRep, 1, "rumba::kIconoReproducir");
constexpr gfx::VectorIcon kIconoPausa(kPausaRep, 1, "rumba::kIconoPausa");
constexpr gfx::VectorIcon kIconoAnterior(kAnteriorRep, 1, "rumba::kIconoAnterior");
constexpr gfx::VectorIcon kIconoSiguiente(kSiguienteRep, 1, "rumba::kIconoSiguiente");
constexpr gfx::VectorIcon kIconoFlotante(kFlotanteRep, 1, "rumba::kIconoFlotante");
constexpr gfx::VectorIcon kIconoCerrar(kCerrarRep, 1, "rumba::kIconoCerrar");
constexpr gfx::VectorIcon kIconoMinimizar(kMinimizarRep, 1, "rumba::kIconoMinimizar");
constexpr gfx::VectorIcon kIconoPunto(kPuntoRep, 1, "rumba::kIconoPunto");
constexpr gfx::VectorIcon kIconoCorazon(kCorazonRep, 1, "rumba::kIconoCorazon");
constexpr gfx::VectorIcon kIconoDiana(kDianaRep, 1, "rumba::kIconoDiana");
constexpr gfx::VectorIcon kIconoImportar(kImportarRep,
                                         1,
                                         "rumba::kIconoImportar");
constexpr gfx::VectorIcon kIconoChispa(kChispaRep, 1, "rumba::kIconoChispa");
constexpr gfx::VectorIcon kIconoLuna(kLunaRep, 1, "rumba::kIconoLuna");
constexpr gfx::VectorIcon kIconoEscudo(kEscudoRep, 1, "rumba::kIconoEscudo");
constexpr gfx::VectorIcon kIconoEscudoContorno(kEscudoContornoRep,
                                               1,
                                               "rumba::kIconoEscudoContorno");
constexpr gfx::VectorIcon kIconoEscudoApagado(kEscudoApagadoRep,
                                              1,
                                              "rumba::kIconoEscudoApagado");

}  // namespace rumba
