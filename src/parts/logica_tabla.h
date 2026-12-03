// =============================================================================
// logica_tabla.h — Las familias y las funciones de la pieza `Logica`
//
// GENERADO por biblioteca/herramientas/genera_logica.py: no se edita a mano.
// Sale de biblioteca/fuentes/ti/logica/ (los .datos de cada familia y
// funciones.xml); las reglas, en doc/analisis_logica_7400.md §3.1 y §5.
// `make biblioteca-logica` lo regenera y `make biblioteca-comprueba` mira que
// este al dia.
// =============================================================================
#ifndef STM32_PARTS_LOGICA_TABLA_H
#define STM32_PARTS_LOGICA_TABLA_H

namespace stm32 {

// Un umbral a una VCC: VIH = vih_abs + vih_rel * VCC, y lo mismo VIL.
struct UmbralLogica { float vcc, vih_abs, vih_rel, vil_abs, vil_rel; };
// Una resistencia de salida a una VCC.
struct RoutLogica { float vcc, r; };
// Los retardos a una VCC, en s: de 0 a 1 (tPLH) y de 1 a 0 (tPHL).
struct RetardoLogica { float vcc, tplh, tphl; };

struct FamiliaLogica {
    const char* nombre;        // "HC"
    const char* doc;           // el datasheet de TI del 00: "SCLS181H"
    bool  ttl;                 // entradas que cargan y salida alta que no llega a VCC
    float vcc_min, vcc_nom, vcc_max;
    float vi_max;              // < 0: VCC (no tolera); si no, el maximo con cualquier VCC
    bool  umbral_fijo;         // una sola fila, la misma con cualquier VCC
    const UmbralLogica* umbrales; unsigned n_umbrales;
    const RoutLogica* baja;    unsigned n_baja;
    const RoutLogica* alta;    unsigned n_alta;
    float caida;               // TTL: el nivel alto es VCC - caida
    float r_entrada;           // TTL: Thevenin de la entrada, a VCC - 0,7 V
    const RetardoLogica* retardos; unsigned n_retardos;   // por VCC, se interpola
};

enum TipoPuerta { LogAnd, LogNand, LogOr, LogNor, LogXor, LogBuf, LogNot };

struct PuertaLogica {
    TipoPuerta    tipo;
    unsigned char ent[8];      // patillas de las entradas
    unsigned char n_ent;
    unsigned char sal;         // patilla de la salida
    unsigned char oe;          // patilla de la habilitacion; 0: no tiene
    bool          oe_bajo;     // activa a nivel bajo
};

struct FuncionLogica {
    const char* ref;           // "00"
    const char* titulo;
    const char* hoja;          // de donde sale el patillaje
    unsigned    patillas;
    const char* const* nombre; // nombre[1..patillas]; "" = sin conectar (NC)
    unsigned    vcc, gnd;      // patillas
    bool        abierta;       // salida de colector o drenador abierto
    bool        schmitt;       // entradas Schmitt
    const PuertaLogica* puertas; unsigned n_puertas;
};

// AC (SCAS524G), tpd: 3.3 V: tip, CL 50 pF; 5 V: tip, CL 50 pF
inline const UmbralLogica kUmbAC[] = {{3.0f, 2.1f, 0.0f, 0.9f, 0.0f}, {4.5f, 3.15f, 0.0f, 1.35f, 0.0f}, {5.5f, 3.85f, 0.0f, 1.65f, 0.0f}};
inline const RoutLogica kBajaAC[] = {{3.0f, 36.6667f}, {4.5f, 18.3333f}, {5.5f, 18.3333f}};
inline const RoutLogica kAltaAC[] = {{3.0f, 45.0f}, {4.5f, 30.8333f}, {5.5f, 30.8333f}};
inline const RetardoLogica kRetAC[] = {{3.3f, 7e-09f, 5.5e-09f}, {5.0f, 6e-09f, 4.5e-09f}};
// ACT (SCAS523F), tpd: 5 V: tip, CL 50 pF
inline const UmbralLogica kUmbACT[] = {{0.0f, 2.0f, 0.0f, 0.8f, 0.0f}};
inline const RoutLogica kBajaACT[] = {{4.5f, 18.3333f}, {5.5f, 18.3333f}};
inline const RoutLogica kAltaACT[] = {{4.5f, 30.8333f}, {5.5f, 30.8333f}};
inline const RetardoLogica kRetACT[] = {{5.0f, 5.5e-09f, 4e-09f}};
// AHC (SCLS227M), tpd: 3.3 V: tip, CL 50 pF; 5 V: tip, CL 50 pF
inline const UmbralLogica kUmbAHC[] = {{2.0f, 1.5f, 0.0f, 0.5f, 0.0f}, {3.0f, 2.1f, 0.0f, 0.9f, 0.0f}, {5.5f, 3.85f, 0.0f, 1.65f, 0.0f}};
inline const RoutLogica kBajaAHC[] = {{3.0f, 110.0f}, {4.5f, 55.0f}};
inline const RoutLogica kAltaAHC[] = {{3.0f, 130.0f}, {4.5f, 87.5f}};
inline const RetardoLogica kRetAHC[] = {{3.3f, 8e-09f, 8e-09f}, {5.0f, 5.2e-09f, 5.2e-09f}};
// ALS (SDAS187A), tpd: 5 V: SIN TIPICO: max, CL 50 pF
inline const UmbralLogica kUmbALS[] = {{0.0f, 2.0f, 0.0f, 0.8f, 0.0f}};
inline const RoutLogica kBajaALS[] = {{4.5f, 62.5f}};
inline const RoutLogica kAltaALS[] = {{5.0f, 41.6667f}};
inline const RetardoLogica kRetALS[] = {{5.0f, 1.1e-08f, 8e-09f}};
// HC (SCLS181H), tpd: 2 V: tip, CL 50 pF; 4.5 V: tip, CL 50 pF; 6 V: tip, CL 50 pF
inline const UmbralLogica kUmbHC[] = {{2.0f, 1.5f, 0.0f, 0.5f, 0.0f}, {4.5f, 3.15f, 0.0f, 1.35f, 0.0f}, {6.0f, 4.2f, 0.0f, 1.8f, 0.0f}};
inline const RoutLogica kBajaHC[] = {{4.5f, 82.5f}, {6.0f, 63.4615f}};
inline const RoutLogica kAltaHC[] = {{4.5f, 165.0f}, {6.0f, 126.923f}};
inline const RetardoLogica kRetHC[] = {{2.0f, 4.5e-08f, 4.5e-08f}, {4.5f, 9e-09f, 9e-09f}, {6.0f, 8e-09f, 8e-09f}};
// HCT (SCLS062F), tpd: 4.5 V: tip, CL 50 pF; 5.5 V: tip, CL 50 pF
inline const UmbralLogica kUmbHCT[] = {{0.0f, 2.0f, 0.0f, 0.8f, 0.0f}};
inline const RoutLogica kBajaHCT[] = {{5.5f, 82.5f}};
inline const RoutLogica kAltaHCT[] = {{4.5f, 165.0f}};
inline const RetardoLogica kRetHCT[] = {{4.5f, 1.1e-08f, 1.1e-08f}, {5.5f, 1e-08f, 1e-08f}};
// LS (SDLS025D), tpd: 5 V: tip, CL 15 pF
inline const UmbralLogica kUmbLS[] = {{0.0f, 2.0f, 0.0f, 0.8f, 0.0f}};
inline const RoutLogica kBajaLS[] = {{4.75f, 62.5f}};
inline const RoutLogica kAltaLS[] = {{5.0f, 182.5f}};
inline const RetardoLogica kRetLS[] = {{5.0f, 9e-09f, 1e-08f}};
// LVC (SCAS279U), tpd: 1.8 V: tip, CL 30 pF; 2.5 V: tip, CL 30 pF; 2.7 V: tip, CL 50 pF; 3.3 V: tip, CL 50 pF
inline const UmbralLogica kUmbLVC[] = {{1.65f, 0.0f, 0.65f, 0.0f, 0.35f}, {1.95f, 0.0f, 0.65f, 0.0f, 0.35f}, {2.3f, 1.7f, 0.0f, 0.7f, 0.0f}, {2.7f, 2.0f, 0.0f, 0.8f, 0.0f}, {3.6f, 2.0f, 0.0f, 0.8f, 0.0f}};
inline const RoutLogica kBajaLVC[] = {{1.65f, 112.5f}, {2.3f, 87.5f}, {2.7f, 33.3333f}, {3.0f, 22.9167f}};
inline const RoutLogica kAltaLVC[] = {{1.65f, 112.5f}, {2.3f, 75.0f}, {2.7f, 41.6667f}, {3.0f, 33.3333f}};
inline const RetardoLogica kRetLVC[] = {{1.8f, 6e-09f, 6e-09f}, {2.5f, 4.6e-09f, 4.6e-09f}, {2.7f, 4.3e-09f, 4.3e-09f}, {3.3f, 3.5e-09f, 3.5e-09f}};

inline const FamiliaLogica kFamiliasLogica[] = {
    {"AC", "SCAS524G", false, 2.0f, 5.0f, 6.0f, -1.0f, false, kUmbAC, 3, kBajaAC, 3, kAltaAC, 3, 0.0f, 0.0f, kRetAC, 2},
    {"ACT", "SCAS523F", false, 4.5f, 5.0f, 5.5f, -1.0f, true, kUmbACT, 1, kBajaACT, 2, kAltaACT, 2, 0.0f, 0.0f, kRetACT, 1},
    {"AHC", "SCLS227M", false, 2.0f, 5.0f, 5.5f, 5.5f, false, kUmbAHC, 3, kBajaAHC, 2, kAltaAHC, 2, 0.0f, 0.0f, kRetAHC, 2},
    {"ALS", "SDAS187A", true, 4.5f, 5.0f, 5.5f, 7.0f, true, kUmbALS, 1, kBajaALS, 1, kAltaALS, 1, 2.0f, 39000.0f, kRetALS, 1},
    {"HC", "SCLS181H", false, 2.0f, 5.0f, 6.0f, -1.0f, false, kUmbHC, 3, kBajaHC, 2, kAltaHC, 2, 0.0f, 0.0f, kRetHC, 3},
    {"HCT", "SCLS062F", false, 4.5f, 5.0f, 5.5f, -1.0f, true, kUmbHCT, 1, kBajaHCT, 1, kAltaHCT, 1, 0.0f, 0.0f, kRetHCT, 2},
    {"LS", "SDLS025D", true, 4.75f, 5.0f, 5.25f, 7.0f, true, kUmbLS, 1, kBajaLS, 1, kAltaLS, 1, 1.6f, 9750.0f, kRetLS, 1},
    {"LVC", "SCAS279U", false, 1.65f, 3.3f, 3.6f, 5.5f, false, kUmbLVC, 5, kBajaLVC, 4, kAltaLVC, 4, 0.0f, 0.0f, kRetLVC, 4},
};
inline constexpr unsigned kNFamiliasLogica = 8;

// 74xx00: 4 x NAND de 2 entradas (patillaje de la hoja SN74HC00)
inline const char* const kNom00[] = {"", "1A", "1B", "1Y", "2A", "2B", "2Y", "GND", "3Y", "3A", "3B", "4Y", "4A", "4B", "VCC"};
inline const PuertaLogica kPue00[] = {
    {LogNand, {1, 2}, 2, 3, 0, false},
    {LogNand, {4, 5}, 2, 6, 0, false},
    {LogNand, {9, 10}, 2, 8, 0, false},
    {LogNand, {12, 13}, 2, 11, 0, false},
};
// 74xx02: 4 x NOR de 2 entradas (patillaje de la hoja SN74HC02)
inline const char* const kNom02[] = {"", "1Y", "1A", "1B", "2Y", "2A", "2B", "GND", "3A", "3B", "3Y", "4A", "4B", "4Y", "VCC"};
inline const PuertaLogica kPue02[] = {
    {LogNor, {2, 3}, 2, 1, 0, false},
    {LogNor, {5, 6}, 2, 4, 0, false},
    {LogNor, {8, 9}, 2, 10, 0, false},
    {LogNor, {11, 12}, 2, 13, 0, false},
};
// 74xx03: 4 x NAND de 2 entradas, salida abierta (patillaje de la hoja SN74HC03)
inline const char* const kNom03[] = {"", "1A", "1B", "1Y", "2A", "2B", "2Y", "GND", "3Y", "3A", "3B", "4Y", "4A", "4B", "VCC"};
inline const PuertaLogica kPue03[] = {
    {LogNand, {1, 2}, 2, 3, 0, false},
    {LogNand, {4, 5}, 2, 6, 0, false},
    {LogNand, {9, 10}, 2, 8, 0, false},
    {LogNand, {12, 13}, 2, 11, 0, false},
};
// 74xx04: 6 x inversor (patillaje de la hoja SN74HC04)
inline const char* const kNom04[] = {"", "1A", "1Y", "2A", "2Y", "3A", "3Y", "GND", "4Y", "4A", "5Y", "5A", "6Y", "6A", "VCC"};
inline const PuertaLogica kPue04[] = {
    {LogNot, {1}, 1, 2, 0, false},
    {LogNot, {3}, 1, 4, 0, false},
    {LogNot, {5}, 1, 6, 0, false},
    {LogNot, {9}, 1, 8, 0, false},
    {LogNot, {11}, 1, 10, 0, false},
    {LogNot, {13}, 1, 12, 0, false},
};
// 74xx05: 6 x inversor, salida abierta (patillaje de la hoja SN74HC05)
inline const char* const kNom05[] = {"", "1A", "1Y", "2A", "2Y", "3A", "3Y", "GND", "4Y", "4A", "5Y", "5A", "6Y", "6A", "VCC"};
inline const PuertaLogica kPue05[] = {
    {LogNot, {1}, 1, 2, 0, false},
    {LogNot, {3}, 1, 4, 0, false},
    {LogNot, {5}, 1, 6, 0, false},
    {LogNot, {9}, 1, 8, 0, false},
    {LogNot, {11}, 1, 10, 0, false},
    {LogNot, {13}, 1, 12, 0, false},
};
// 74xx08: 4 x AND de 2 entradas (patillaje de la hoja SN74HC08)
inline const char* const kNom08[] = {"", "1A", "1B", "1Y", "2A", "2B", "2Y", "GND", "3Y", "3A", "3B", "4Y", "4A", "4B", "VCC"};
inline const PuertaLogica kPue08[] = {
    {LogAnd, {1, 2}, 2, 3, 0, false},
    {LogAnd, {4, 5}, 2, 6, 0, false},
    {LogAnd, {9, 10}, 2, 8, 0, false},
    {LogAnd, {12, 13}, 2, 11, 0, false},
};
// 74xx10: 3 x NAND de 3 entradas (patillaje de la hoja SN74HC10)
inline const char* const kNom10[] = {"", "1A", "1B", "2A", "2B", "2C", "2Y", "GND", "3Y", "3A", "3B", "3C", "1Y", "1C", "VCC"};
inline const PuertaLogica kPue10[] = {
    {LogNand, {1, 2, 13}, 3, 12, 0, false},
    {LogNand, {3, 4, 5}, 3, 6, 0, false},
    {LogNand, {9, 10, 11}, 3, 8, 0, false},
};
// 74xx11: 3 x AND de 3 entradas (patillaje de la hoja SN74HC11)
inline const char* const kNom11[] = {"", "1A", "1B", "2A", "2B", "2C", "2Y", "GND", "3Y", "3A", "3B", "3C", "1Y", "1C", "VCC"};
inline const PuertaLogica kPue11[] = {
    {LogAnd, {1, 2, 13}, 3, 12, 0, false},
    {LogAnd, {3, 4, 5}, 3, 6, 0, false},
    {LogAnd, {9, 10, 11}, 3, 8, 0, false},
};
// 74xx14: 6 x inversor Schmitt (patillaje de la hoja SN74HC14)
inline const char* const kNom14[] = {"", "1A", "1Y", "2A", "2Y", "3A", "3Y", "GND", "4Y", "4A", "5Y", "5A", "6Y", "6A", "VCC"};
inline const PuertaLogica kPue14[] = {
    {LogNot, {1}, 1, 2, 0, false},
    {LogNot, {3}, 1, 4, 0, false},
    {LogNot, {5}, 1, 6, 0, false},
    {LogNot, {9}, 1, 8, 0, false},
    {LogNot, {11}, 1, 10, 0, false},
    {LogNot, {13}, 1, 12, 0, false},
};
// 74xx20: 2 x NAND de 4 entradas (patillaje de la hoja SN74HC20)
inline const char* const kNom20[] = {"", "1A", "1B", "", "1C", "1D", "1Y", "GND", "2Y", "2A", "2B", "", "2C", "2D", "VCC"};
inline const PuertaLogica kPue20[] = {
    {LogNand, {1, 2, 4, 5}, 4, 6, 0, false},
    {LogNand, {9, 10, 12, 13}, 4, 8, 0, false},
};
// 74xx27: 3 x NOR de 3 entradas (patillaje de la hoja SN74HC27)
inline const char* const kNom27[] = {"", "1A", "1B", "2A", "2B", "2C", "2Y", "GND", "3Y", "3A", "3B", "3C", "1Y", "1C", "VCC"};
inline const PuertaLogica kPue27[] = {
    {LogNor, {1, 2, 13}, 3, 12, 0, false},
    {LogNor, {3, 4, 5}, 3, 6, 0, false},
    {LogNor, {9, 10, 11}, 3, 8, 0, false},
};
// 74xx32: 4 x OR de 2 entradas (patillaje de la hoja SN74HC32)
inline const char* const kNom32[] = {"", "1A", "1B", "1Y", "2A", "2B", "2Y", "GND", "3Y", "3A", "3B", "4Y", "4A", "4B", "VCC"};
inline const PuertaLogica kPue32[] = {
    {LogOr, {1, 2}, 2, 3, 0, false},
    {LogOr, {4, 5}, 2, 6, 0, false},
    {LogOr, {9, 10}, 2, 8, 0, false},
    {LogOr, {12, 13}, 2, 11, 0, false},
};
// 74xx86: 4 x XOR de 2 entradas (patillaje de la hoja SN74HC86)
inline const char* const kNom86[] = {"", "1A", "1B", "1Y", "2A", "2B", "2Y", "GND", "3Y", "3A", "3B", "4Y", "4A", "4B", "VCC"};
inline const PuertaLogica kPue86[] = {
    {LogXor, {1, 2}, 2, 3, 0, false},
    {LogXor, {4, 5}, 2, 6, 0, false},
    {LogXor, {9, 10}, 2, 8, 0, false},
    {LogXor, {12, 13}, 2, 11, 0, false},
};
// 74xx125: 4 x buffer de tres estados, OE activo a nivel bajo (patillaje de la hoja SN74HC125)
inline const char* const kNom125[] = {"", "1OE", "1A", "1Y", "2OE", "2A", "2Y", "GND", "3Y", "3A", "3OE", "4Y", "4A", "4OE", "VCC"};
inline const PuertaLogica kPue125[] = {
    {LogBuf, {2}, 1, 3, 1, true},
    {LogBuf, {5}, 1, 6, 4, true},
    {LogBuf, {9}, 1, 8, 10, true},
    {LogBuf, {12}, 1, 11, 13, true},
};
// 74xx126: 4 x buffer de tres estados, OE activo a nivel alto (patillaje de la hoja SN74HC126)
inline const char* const kNom126[] = {"", "1OE", "1A", "1Y", "2OE", "2A", "2Y", "GND", "3Y", "3A", "3OE", "4Y", "4A", "4OE", "VCC"};
inline const PuertaLogica kPue126[] = {
    {LogBuf, {2}, 1, 3, 1, false},
    {LogBuf, {5}, 1, 6, 4, false},
    {LogBuf, {9}, 1, 8, 10, false},
    {LogBuf, {12}, 1, 11, 13, false},
};
// 74xx132: 4 x NAND Schmitt de 2 entradas (patillaje de la hoja SN74HC132)
inline const char* const kNom132[] = {"", "1A", "1B", "1Y", "2A", "2B", "2Y", "GND", "3Y", "3A", "3B", "4Y", "4A", "4B", "VCC"};
inline const PuertaLogica kPue132[] = {
    {LogNand, {1, 2}, 2, 3, 0, false},
    {LogNand, {4, 5}, 2, 6, 0, false},
    {LogNand, {9, 10}, 2, 8, 0, false},
    {LogNand, {12, 13}, 2, 11, 0, false},
};

inline const FuncionLogica kFuncionesLogica[] = {
    {"00", "4 x NAND de 2 entradas", "SN74HC00", 14, kNom00, 14, 7, false, false, kPue00, 4},
    {"02", "4 x NOR de 2 entradas", "SN74HC02", 14, kNom02, 14, 7, false, false, kPue02, 4},
    {"03", "4 x NAND de 2 entradas, salida abierta", "SN74HC03", 14, kNom03, 14, 7, true, false, kPue03, 4},
    {"04", "6 x inversor", "SN74HC04", 14, kNom04, 14, 7, false, false, kPue04, 6},
    {"05", "6 x inversor, salida abierta", "SN74HC05", 14, kNom05, 14, 7, true, false, kPue05, 6},
    {"08", "4 x AND de 2 entradas", "SN74HC08", 14, kNom08, 14, 7, false, false, kPue08, 4},
    {"10", "3 x NAND de 3 entradas", "SN74HC10", 14, kNom10, 14, 7, false, false, kPue10, 3},
    {"11", "3 x AND de 3 entradas", "SN74HC11", 14, kNom11, 14, 7, false, false, kPue11, 3},
    {"14", "6 x inversor Schmitt", "SN74HC14", 14, kNom14, 14, 7, false, true, kPue14, 6},
    {"20", "2 x NAND de 4 entradas", "SN74HC20", 14, kNom20, 14, 7, false, false, kPue20, 2},
    {"27", "3 x NOR de 3 entradas", "SN74HC27", 14, kNom27, 14, 7, false, false, kPue27, 3},
    {"32", "4 x OR de 2 entradas", "SN74HC32", 14, kNom32, 14, 7, false, false, kPue32, 4},
    {"86", "4 x XOR de 2 entradas", "SN74HC86", 14, kNom86, 14, 7, false, false, kPue86, 4},
    {"125", "4 x buffer de tres estados, OE activo a nivel bajo", "SN74HC125", 14, kNom125, 14, 7, false, false, kPue125, 4},
    {"126", "4 x buffer de tres estados, OE activo a nivel alto", "SN74HC126", 14, kNom126, 14, 7, false, false, kPue126, 4},
    {"132", "4 x NAND Schmitt de 2 entradas", "SN74HC132", 14, kNom132, 14, 7, false, true, kPue132, 4},
};
inline constexpr unsigned kNFuncionesLogica = 16;

} // namespace stm32
#endif // STM32_PARTS_LOGICA_TABLA_H
