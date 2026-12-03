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

// Una ecuacion del nivel B (fase L4), en notacion polaca inversa: cada codigo
// es un operando -1..patillas, el nivel de una patilla; patillas + 1 + k, el
// de la interna k- o una operacion, sobre los tres valores 0, 1 y X.
enum : unsigned char { LogOpNo = 250, LogOpY, LogOpO, LogOpXo, LogOp0, LogOp1 };
struct EcuacionLogica {
    unsigned char destino;     // la patilla de la salida, o patillas + 1 + k
    const unsigned char* valor; unsigned char n_valor;
    const unsigned char* habilita; unsigned char n_habilita;   // 0: siempre
    bool bidir;                // la patilla tambien se lee (A1 de un 245)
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
    // Nivel B: las ecuaciones, en orden -las internas antes de usarse-
    const EcuacionLogica* ecuaciones; unsigned n_ecuaciones; unsigned n_internas;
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
// 74xx42: Decodificador BCD a decimal (patillaje de la hoja SN74HC42)
inline const char* const kNom42[] = {"", "Y0", "Y1", "Y2", "Y3", "Y4", "Y5", "Y6", "GND", "Y7", "Y8", "Y9", "D", "C", "B", "A", "VCC"};
inline const unsigned char kVal42_0[] = {12, LogOpNo, 13, LogOpNo, LogOpY, 14, LogOpNo, LogOpY, 15, LogOpNo, LogOpY, LogOpNo};
inline const unsigned char kVal42_1[] = {12, LogOpNo, 13, LogOpNo, LogOpY, 14, LogOpNo, LogOpY, 15, LogOpY, LogOpNo};
inline const unsigned char kVal42_2[] = {12, LogOpNo, 13, LogOpNo, LogOpY, 14, LogOpY, 15, LogOpNo, LogOpY, LogOpNo};
inline const unsigned char kVal42_3[] = {12, LogOpNo, 13, LogOpNo, LogOpY, 14, LogOpY, 15, LogOpY, LogOpNo};
inline const unsigned char kVal42_4[] = {12, LogOpNo, 13, LogOpY, 14, LogOpNo, LogOpY, 15, LogOpNo, LogOpY, LogOpNo};
inline const unsigned char kVal42_5[] = {12, LogOpNo, 13, LogOpY, 14, LogOpNo, LogOpY, 15, LogOpY, LogOpNo};
inline const unsigned char kVal42_6[] = {12, LogOpNo, 13, LogOpY, 14, LogOpY, 15, LogOpNo, LogOpY, LogOpNo};
inline const unsigned char kVal42_7[] = {12, LogOpNo, 13, LogOpY, 14, LogOpY, 15, LogOpY, LogOpNo};
inline const unsigned char kVal42_8[] = {12, 13, LogOpNo, LogOpY, 14, LogOpNo, LogOpY, 15, LogOpNo, LogOpY, LogOpNo};
inline const unsigned char kVal42_9[] = {12, 13, LogOpNo, LogOpY, 14, LogOpNo, LogOpY, 15, LogOpY, LogOpNo};
inline const EcuacionLogica kEcu42[] = {
    {1, kVal42_0, 12, nullptr, 0, false},
    {2, kVal42_1, 11, nullptr, 0, false},
    {3, kVal42_2, 11, nullptr, 0, false},
    {4, kVal42_3, 10, nullptr, 0, false},
    {5, kVal42_4, 11, nullptr, 0, false},
    {6, kVal42_5, 10, nullptr, 0, false},
    {7, kVal42_6, 10, nullptr, 0, false},
    {9, kVal42_7, 9, nullptr, 0, false},
    {10, kVal42_8, 11, nullptr, 0, false},
    {11, kVal42_9, 10, nullptr, 0, false},
};
// 74xx85: Comparador de magnitud de 4 bits (patillaje de la hoja SN74HC85)
inline const char* const kNom85[] = {"", "B3", "IAltB", "IAeqB", "IAgtB", "QAgtB", "QAeqB", "QAltB", "GND", "B0", "A0", "B1", "A1", "A2", "B2", "A3", "VCC"};
// internas: 17 E0, 18 E1, 19 E2, 20 E3, 21 MAY, 22 MEN, 23 IG
inline const unsigned char kVal85_0[] = {10, 9, LogOpXo, LogOpNo};
inline const unsigned char kVal85_1[] = {12, 11, LogOpXo, LogOpNo};
inline const unsigned char kVal85_2[] = {13, 14, LogOpXo, LogOpNo};
inline const unsigned char kVal85_3[] = {15, 1, LogOpXo, LogOpNo};
inline const unsigned char kVal85_4[] = {15, 1, LogOpNo, LogOpY, 20, 13, LogOpY, 14, LogOpNo, LogOpY, LogOpO, 20, 19, LogOpY, 12, LogOpY, 11, LogOpNo, LogOpY, LogOpO, 20, 19, LogOpY, 18, LogOpY, 10, LogOpY, 9, LogOpNo, LogOpY, LogOpO};
inline const unsigned char kVal85_5[] = {15, LogOpNo, 1, LogOpY, 20, 13, LogOpNo, LogOpY, 14, LogOpY, LogOpO, 20, 19, LogOpY, 12, LogOpNo, LogOpY, 11, LogOpY, LogOpO, 20, 19, LogOpY, 18, LogOpY, 10, LogOpNo, LogOpY, 9, LogOpY, LogOpO};
inline const unsigned char kVal85_6[] = {20, 19, LogOpY, 18, LogOpY, 17, LogOpY};
inline const unsigned char kVal85_7[] = {21, 23, 3, LogOpNo, LogOpY, 2, LogOpNo, LogOpY, LogOpO};
inline const unsigned char kVal85_8[] = {23, 3, LogOpY};
inline const unsigned char kVal85_9[] = {22, 23, 3, LogOpNo, LogOpY, 4, LogOpNo, LogOpY, LogOpO};
inline const EcuacionLogica kEcu85[] = {
    {17, kVal85_0, 4, nullptr, 0, false},
    {18, kVal85_1, 4, nullptr, 0, false},
    {19, kVal85_2, 4, nullptr, 0, false},
    {20, kVal85_3, 4, nullptr, 0, false},
    {21, kVal85_4, 31, nullptr, 0, false},
    {22, kVal85_5, 31, nullptr, 0, false},
    {23, kVal85_6, 7, nullptr, 0, false},
    {5, kVal85_7, 9, nullptr, 0, false},
    {6, kVal85_8, 3, nullptr, 0, false},
    {7, kVal85_9, 9, nullptr, 0, false},
};
// 74xx138: Decodificador de 3 a 8 lineas (patillaje de la hoja SN74HC138)
inline const char* const kNom138[] = {"", "A", "B", "C", "G2A", "G2B", "G1", "Y7", "GND", "Y6", "Y5", "Y4", "Y3", "Y2", "Y1", "Y0", "VCC"};
// internas: 17 EN
inline const unsigned char kVal138_0[] = {6, 4, LogOpNo, LogOpY, 5, LogOpNo, LogOpY};
inline const unsigned char kVal138_1[] = {17, 3, LogOpNo, LogOpY, 2, LogOpNo, LogOpY, 1, LogOpNo, LogOpY, LogOpNo};
inline const unsigned char kVal138_2[] = {17, 3, LogOpNo, LogOpY, 2, LogOpNo, LogOpY, 1, LogOpY, LogOpNo};
inline const unsigned char kVal138_3[] = {17, 3, LogOpNo, LogOpY, 2, LogOpY, 1, LogOpNo, LogOpY, LogOpNo};
inline const unsigned char kVal138_4[] = {17, 3, LogOpNo, LogOpY, 2, LogOpY, 1, LogOpY, LogOpNo};
inline const unsigned char kVal138_5[] = {17, 3, LogOpY, 2, LogOpNo, LogOpY, 1, LogOpNo, LogOpY, LogOpNo};
inline const unsigned char kVal138_6[] = {17, 3, LogOpY, 2, LogOpNo, LogOpY, 1, LogOpY, LogOpNo};
inline const unsigned char kVal138_7[] = {17, 3, LogOpY, 2, LogOpY, 1, LogOpNo, LogOpY, LogOpNo};
inline const unsigned char kVal138_8[] = {17, 3, LogOpY, 2, LogOpY, 1, LogOpY, LogOpNo};
inline const EcuacionLogica kEcu138[] = {
    {17, kVal138_0, 7, nullptr, 0, false},
    {15, kVal138_1, 11, nullptr, 0, false},
    {14, kVal138_2, 10, nullptr, 0, false},
    {13, kVal138_3, 10, nullptr, 0, false},
    {12, kVal138_4, 9, nullptr, 0, false},
    {11, kVal138_5, 10, nullptr, 0, false},
    {10, kVal138_6, 9, nullptr, 0, false},
    {9, kVal138_7, 9, nullptr, 0, false},
    {7, kVal138_8, 8, nullptr, 0, false},
};
// 74xx139: 2 x decodificador de 2 a 4 lineas (patillaje de la hoja SN74HC139)
inline const char* const kNom139[] = {"", "1G", "1A", "1B", "1Y0", "1Y1", "1Y2", "1Y3", "GND", "2Y3", "2Y2", "2Y1", "2Y0", "2B", "2A", "2G", "VCC"};
inline const unsigned char kVal139_0[] = {1, LogOpNo, 3, LogOpNo, LogOpY, 2, LogOpNo, LogOpY, LogOpNo};
inline const unsigned char kVal139_1[] = {1, LogOpNo, 3, LogOpNo, LogOpY, 2, LogOpY, LogOpNo};
inline const unsigned char kVal139_2[] = {1, LogOpNo, 3, LogOpY, 2, LogOpNo, LogOpY, LogOpNo};
inline const unsigned char kVal139_3[] = {1, LogOpNo, 3, LogOpY, 2, LogOpY, LogOpNo};
inline const unsigned char kVal139_4[] = {15, LogOpNo, 13, LogOpNo, LogOpY, 14, LogOpNo, LogOpY, LogOpNo};
inline const unsigned char kVal139_5[] = {15, LogOpNo, 13, LogOpNo, LogOpY, 14, LogOpY, LogOpNo};
inline const unsigned char kVal139_6[] = {15, LogOpNo, 13, LogOpY, 14, LogOpNo, LogOpY, LogOpNo};
inline const unsigned char kVal139_7[] = {15, LogOpNo, 13, LogOpY, 14, LogOpY, LogOpNo};
inline const EcuacionLogica kEcu139[] = {
    {4, kVal139_0, 9, nullptr, 0, false},
    {5, kVal139_1, 8, nullptr, 0, false},
    {6, kVal139_2, 8, nullptr, 0, false},
    {7, kVal139_3, 7, nullptr, 0, false},
    {12, kVal139_4, 9, nullptr, 0, false},
    {11, kVal139_5, 8, nullptr, 0, false},
    {10, kVal139_6, 8, nullptr, 0, false},
    {9, kVal139_7, 7, nullptr, 0, false},
};
// 74xx151: Multiplexor de 8 a 1 con salidas complementarias (patillaje de la hoja SN74HC151)
inline const char* const kNom151[] = {"", "D3", "D2", "D1", "D0", "Y", "W", "G", "GND", "C", "B", "A", "D7", "D6", "D5", "D4", "VCC"};
// internas: 17 M
inline const unsigned char kVal151_0[] = {9, LogOpNo, 10, LogOpNo, LogOpY, 11, LogOpNo, LogOpY, 4, LogOpY, 9, LogOpNo, 10, LogOpNo, LogOpY, 11, LogOpY, 3, LogOpY, LogOpO, 9, LogOpNo, 10, LogOpY, 11, LogOpNo, LogOpY, 2, LogOpY, LogOpO, 9, LogOpNo, 10, LogOpY, 11, LogOpY, 1, LogOpY, LogOpO, 9, 10, LogOpNo, LogOpY, 11, LogOpNo, LogOpY, 15, LogOpY, LogOpO, 9, 10, LogOpNo, LogOpY, 11, LogOpY, 14, LogOpY, LogOpO, 9, 10, LogOpY, 11, LogOpNo, LogOpY, 13, LogOpY, LogOpO, 9, 10, LogOpY, 11, LogOpY, 12, LogOpY, LogOpO};
inline const unsigned char kVal151_1[] = {7, LogOpNo, 17, LogOpY};
inline const unsigned char kVal151_2[] = {7, LogOpNo, 17, LogOpY, LogOpNo};
inline const EcuacionLogica kEcu151[] = {
    {17, kVal151_0, 75, nullptr, 0, false},
    {5, kVal151_1, 4, nullptr, 0, false},
    {6, kVal151_2, 5, nullptr, 0, false},
};
// 74xx153: 2 x multiplexor de 4 a 1 (patillaje de la hoja SN74HC153)
inline const char* const kNom153[] = {"", "1G", "B", "1C3", "1C2", "1C1", "1C0", "1Y", "GND", "2Y", "2C0", "2C1", "2C2", "2C3", "A", "2G", "VCC"};
inline const unsigned char kVal153_0[] = {1, LogOpNo, 2, LogOpNo, 14, LogOpNo, LogOpY, 6, LogOpY, 2, LogOpNo, 14, LogOpY, 5, LogOpY, LogOpO, 2, 14, LogOpNo, LogOpY, 4, LogOpY, LogOpO, 2, 14, LogOpY, 3, LogOpY, LogOpO, LogOpY};
inline const unsigned char kVal153_1[] = {15, LogOpNo, 2, LogOpNo, 14, LogOpNo, LogOpY, 10, LogOpY, 2, LogOpNo, 14, LogOpY, 11, LogOpY, LogOpO, 2, 14, LogOpNo, LogOpY, 12, LogOpY, LogOpO, 2, 14, LogOpY, 13, LogOpY, LogOpO, LogOpY};
inline const EcuacionLogica kEcu153[] = {
    {7, kVal153_0, 30, nullptr, 0, false},
    {9, kVal153_1, 30, nullptr, 0, false},
};
// 74xx157: 4 x multiplexor de 2 a 1 (patillaje de la hoja SN74HC157)
inline const char* const kNom157[] = {"", "S", "1A", "1B", "1Y", "2A", "2B", "2Y", "GND", "3Y", "3B", "3A", "4Y", "4B", "4A", "G", "VCC"};
inline const unsigned char kVal157_0[] = {15, LogOpNo, 1, LogOpNo, 2, LogOpY, 1, 3, LogOpY, LogOpO, LogOpY};
inline const unsigned char kVal157_1[] = {15, LogOpNo, 1, LogOpNo, 5, LogOpY, 1, 6, LogOpY, LogOpO, LogOpY};
inline const unsigned char kVal157_2[] = {15, LogOpNo, 1, LogOpNo, 11, LogOpY, 1, 10, LogOpY, LogOpO, LogOpY};
inline const unsigned char kVal157_3[] = {15, LogOpNo, 1, LogOpNo, 14, LogOpY, 1, 13, LogOpY, LogOpO, LogOpY};
inline const EcuacionLogica kEcu157[] = {
    {4, kVal157_0, 11, nullptr, 0, false},
    {7, kVal157_1, 11, nullptr, 0, false},
    {9, kVal157_2, 11, nullptr, 0, false},
    {12, kVal157_3, 11, nullptr, 0, false},
};
// 74xx158: 4 x multiplexor de 2 a 1, salidas invertidas (patillaje de la hoja 74HC158 de Nexperia)
inline const char* const kNom158[] = {"", "S", "1A", "1B", "1Y", "2A", "2B", "2Y", "GND", "3Y", "3B", "3A", "4Y", "4B", "4A", "G", "VCC"};
inline const unsigned char kVal158_0[] = {15, LogOpNo, 1, LogOpNo, 2, LogOpY, 1, 3, LogOpY, LogOpO, LogOpY, LogOpNo};
inline const unsigned char kVal158_1[] = {15, LogOpNo, 1, LogOpNo, 5, LogOpY, 1, 6, LogOpY, LogOpO, LogOpY, LogOpNo};
inline const unsigned char kVal158_2[] = {15, LogOpNo, 1, LogOpNo, 11, LogOpY, 1, 10, LogOpY, LogOpO, LogOpY, LogOpNo};
inline const unsigned char kVal158_3[] = {15, LogOpNo, 1, LogOpNo, 14, LogOpY, 1, 13, LogOpY, LogOpO, LogOpY, LogOpNo};
inline const EcuacionLogica kEcu158[] = {
    {4, kVal158_0, 12, nullptr, 0, false},
    {7, kVal158_1, 12, nullptr, 0, false},
    {9, kVal158_2, 12, nullptr, 0, false},
    {12, kVal158_3, 12, nullptr, 0, false},
};
// 74xx244: 2 x 4 buffers de tres estados, OE activo a nivel bajo (patillaje de la hoja SN74HC244)
inline const char* const kNom244[] = {"", "1OE", "1A1", "2Y4", "1A2", "2Y3", "1A3", "2Y2", "1A4", "2Y1", "GND", "2A1", "1Y4", "2A2", "1Y3", "2A3", "1Y2", "2A4", "1Y1", "2OE", "VCC"};
inline const unsigned char kVal244_0[] = {2};
inline const unsigned char kHab244_0[] = {1, LogOpNo};
inline const unsigned char kVal244_1[] = {4};
inline const unsigned char kHab244_1[] = {1, LogOpNo};
inline const unsigned char kVal244_2[] = {6};
inline const unsigned char kHab244_2[] = {1, LogOpNo};
inline const unsigned char kVal244_3[] = {8};
inline const unsigned char kHab244_3[] = {1, LogOpNo};
inline const unsigned char kVal244_4[] = {11};
inline const unsigned char kHab244_4[] = {19, LogOpNo};
inline const unsigned char kVal244_5[] = {13};
inline const unsigned char kHab244_5[] = {19, LogOpNo};
inline const unsigned char kVal244_6[] = {15};
inline const unsigned char kHab244_6[] = {19, LogOpNo};
inline const unsigned char kVal244_7[] = {17};
inline const unsigned char kHab244_7[] = {19, LogOpNo};
inline const EcuacionLogica kEcu244[] = {
    {18, kVal244_0, 1, kHab244_0, 2, false},
    {16, kVal244_1, 1, kHab244_1, 2, false},
    {14, kVal244_2, 1, kHab244_2, 2, false},
    {12, kVal244_3, 1, kHab244_3, 2, false},
    {9, kVal244_4, 1, kHab244_4, 2, false},
    {7, kVal244_5, 1, kHab244_5, 2, false},
    {5, kVal244_6, 1, kHab244_6, 2, false},
    {3, kVal244_7, 1, kHab244_7, 2, false},
};
// 74xx245: Transceptor de 8 bits de tres estados (patillaje de la hoja SN74HC245)
inline const char* const kNom245[] = {"", "DIR", "A1", "A2", "A3", "A4", "A5", "A6", "A7", "A8", "GND", "B8", "B7", "B6", "B5", "B4", "B3", "B2", "B1", "OE", "VCC"};
inline const unsigned char kVal245_0[] = {18};
inline const unsigned char kHab245_0[] = {19, LogOpNo, 1, LogOpNo, LogOpY};
inline const unsigned char kVal245_1[] = {17};
inline const unsigned char kHab245_1[] = {19, LogOpNo, 1, LogOpNo, LogOpY};
inline const unsigned char kVal245_2[] = {16};
inline const unsigned char kHab245_2[] = {19, LogOpNo, 1, LogOpNo, LogOpY};
inline const unsigned char kVal245_3[] = {15};
inline const unsigned char kHab245_3[] = {19, LogOpNo, 1, LogOpNo, LogOpY};
inline const unsigned char kVal245_4[] = {14};
inline const unsigned char kHab245_4[] = {19, LogOpNo, 1, LogOpNo, LogOpY};
inline const unsigned char kVal245_5[] = {13};
inline const unsigned char kHab245_5[] = {19, LogOpNo, 1, LogOpNo, LogOpY};
inline const unsigned char kVal245_6[] = {12};
inline const unsigned char kHab245_6[] = {19, LogOpNo, 1, LogOpNo, LogOpY};
inline const unsigned char kVal245_7[] = {11};
inline const unsigned char kHab245_7[] = {19, LogOpNo, 1, LogOpNo, LogOpY};
inline const unsigned char kVal245_8[] = {2};
inline const unsigned char kHab245_8[] = {19, LogOpNo, 1, LogOpY};
inline const unsigned char kVal245_9[] = {3};
inline const unsigned char kHab245_9[] = {19, LogOpNo, 1, LogOpY};
inline const unsigned char kVal245_10[] = {4};
inline const unsigned char kHab245_10[] = {19, LogOpNo, 1, LogOpY};
inline const unsigned char kVal245_11[] = {5};
inline const unsigned char kHab245_11[] = {19, LogOpNo, 1, LogOpY};
inline const unsigned char kVal245_12[] = {6};
inline const unsigned char kHab245_12[] = {19, LogOpNo, 1, LogOpY};
inline const unsigned char kVal245_13[] = {7};
inline const unsigned char kHab245_13[] = {19, LogOpNo, 1, LogOpY};
inline const unsigned char kVal245_14[] = {8};
inline const unsigned char kHab245_14[] = {19, LogOpNo, 1, LogOpY};
inline const unsigned char kVal245_15[] = {9};
inline const unsigned char kHab245_15[] = {19, LogOpNo, 1, LogOpY};
inline const EcuacionLogica kEcu245[] = {
    {2, kVal245_0, 1, kHab245_0, 5, true},
    {3, kVal245_1, 1, kHab245_1, 5, true},
    {4, kVal245_2, 1, kHab245_2, 5, true},
    {5, kVal245_3, 1, kHab245_3, 5, true},
    {6, kVal245_4, 1, kHab245_4, 5, true},
    {7, kVal245_5, 1, kHab245_5, 5, true},
    {8, kVal245_6, 1, kHab245_6, 5, true},
    {9, kVal245_7, 1, kHab245_7, 5, true},
    {18, kVal245_8, 1, kHab245_8, 4, true},
    {17, kVal245_9, 1, kHab245_9, 4, true},
    {16, kVal245_10, 1, kHab245_10, 4, true},
    {15, kVal245_11, 1, kHab245_11, 4, true},
    {14, kVal245_12, 1, kHab245_12, 4, true},
    {13, kVal245_13, 1, kHab245_13, 4, true},
    {12, kVal245_14, 1, kHab245_14, 4, true},
    {11, kVal245_15, 1, kHab245_15, 4, true},
};
// 74xx280: Generador y comprobador de paridad de 9 bits (patillaje de la hoja CD74HC280)
inline const char* const kNom280[] = {"", "G", "H", "", "I", "EVEN", "ODD", "GND", "A", "B", "C", "D", "E", "F", "VCC"};
// internas: 15 P
inline const unsigned char kVal280_0[] = {8, 9, LogOpXo, 10, LogOpXo, 11, LogOpXo, 12, LogOpXo, 13, LogOpXo, 1, LogOpXo, 2, LogOpXo, 4, LogOpXo};
inline const unsigned char kVal280_1[] = {15, LogOpNo};
inline const unsigned char kVal280_2[] = {15};
inline const EcuacionLogica kEcu280[] = {
    {15, kVal280_0, 17, nullptr, 0, false},
    {5, kVal280_1, 2, nullptr, 0, false},
    {6, kVal280_2, 1, nullptr, 0, false},
};
// 74xx283: Sumador binario de 4 bits con acarreo rapido (patillaje de la hoja CD74HC283)
inline const char* const kNom283[] = {"", "S1", "B1", "A1", "S0", "A0", "B0", "CIN", "GND", "COUT", "S3", "B3", "A3", "S2", "A2", "B2", "VCC"};
// internas: 17 C1, 18 C2, 19 C3
inline const unsigned char kVal283_0[] = {5, 6, LogOpY, 7, 5, 6, LogOpXo, LogOpY, LogOpO};
inline const unsigned char kVal283_1[] = {3, 2, LogOpY, 17, 3, 2, LogOpXo, LogOpY, LogOpO};
inline const unsigned char kVal283_2[] = {14, 15, LogOpY, 18, 14, 15, LogOpXo, LogOpY, LogOpO};
inline const unsigned char kVal283_3[] = {5, 6, LogOpXo, 7, LogOpXo};
inline const unsigned char kVal283_4[] = {3, 2, LogOpXo, 17, LogOpXo};
inline const unsigned char kVal283_5[] = {14, 15, LogOpXo, 18, LogOpXo};
inline const unsigned char kVal283_6[] = {12, 11, LogOpXo, 19, LogOpXo};
inline const unsigned char kVal283_7[] = {12, 11, LogOpY, 19, 12, 11, LogOpXo, LogOpY, LogOpO};
inline const EcuacionLogica kEcu283[] = {
    {17, kVal283_0, 9, nullptr, 0, false},
    {18, kVal283_1, 9, nullptr, 0, false},
    {19, kVal283_2, 9, nullptr, 0, false},
    {4, kVal283_3, 5, nullptr, 0, false},
    {1, kVal283_4, 5, nullptr, 0, false},
    {13, kVal283_5, 5, nullptr, 0, false},
    {10, kVal283_6, 5, nullptr, 0, false},
    {9, kVal283_7, 9, nullptr, 0, false},
};
// 74xx541: 8 buffers de tres estados, dos OE activos a nivel bajo (patillaje de la hoja SN74HC541)
inline const char* const kNom541[] = {"", "OE1", "A1", "A2", "A3", "A4", "A5", "A6", "A7", "A8", "GND", "Y8", "Y7", "Y6", "Y5", "Y4", "Y3", "Y2", "Y1", "OE2", "VCC"};
inline const unsigned char kVal541_0[] = {2};
inline const unsigned char kHab541_0[] = {1, LogOpNo, 19, LogOpNo, LogOpY};
inline const unsigned char kVal541_1[] = {3};
inline const unsigned char kHab541_1[] = {1, LogOpNo, 19, LogOpNo, LogOpY};
inline const unsigned char kVal541_2[] = {4};
inline const unsigned char kHab541_2[] = {1, LogOpNo, 19, LogOpNo, LogOpY};
inline const unsigned char kVal541_3[] = {5};
inline const unsigned char kHab541_3[] = {1, LogOpNo, 19, LogOpNo, LogOpY};
inline const unsigned char kVal541_4[] = {6};
inline const unsigned char kHab541_4[] = {1, LogOpNo, 19, LogOpNo, LogOpY};
inline const unsigned char kVal541_5[] = {7};
inline const unsigned char kHab541_5[] = {1, LogOpNo, 19, LogOpNo, LogOpY};
inline const unsigned char kVal541_6[] = {8};
inline const unsigned char kHab541_6[] = {1, LogOpNo, 19, LogOpNo, LogOpY};
inline const unsigned char kVal541_7[] = {9};
inline const unsigned char kHab541_7[] = {1, LogOpNo, 19, LogOpNo, LogOpY};
inline const EcuacionLogica kEcu541[] = {
    {18, kVal541_0, 1, kHab541_0, 5, false},
    {17, kVal541_1, 1, kHab541_1, 5, false},
    {16, kVal541_2, 1, kHab541_2, 5, false},
    {15, kVal541_3, 1, kHab541_3, 5, false},
    {14, kVal541_4, 1, kHab541_4, 5, false},
    {13, kVal541_5, 1, kHab541_5, 5, false},
    {12, kVal541_6, 1, kHab541_6, 5, false},
    {11, kVal541_7, 1, kHab541_7, 5, false},
};

inline const FuncionLogica kFuncionesLogica[] = {
    {"00", "4 x NAND de 2 entradas", "SN74HC00", 14, kNom00, 14, 7, false, false, kPue00, 4, nullptr, 0, 0},
    {"02", "4 x NOR de 2 entradas", "SN74HC02", 14, kNom02, 14, 7, false, false, kPue02, 4, nullptr, 0, 0},
    {"03", "4 x NAND de 2 entradas, salida abierta", "SN74HC03", 14, kNom03, 14, 7, true, false, kPue03, 4, nullptr, 0, 0},
    {"04", "6 x inversor", "SN74HC04", 14, kNom04, 14, 7, false, false, kPue04, 6, nullptr, 0, 0},
    {"05", "6 x inversor, salida abierta", "SN74HC05", 14, kNom05, 14, 7, true, false, kPue05, 6, nullptr, 0, 0},
    {"08", "4 x AND de 2 entradas", "SN74HC08", 14, kNom08, 14, 7, false, false, kPue08, 4, nullptr, 0, 0},
    {"10", "3 x NAND de 3 entradas", "SN74HC10", 14, kNom10, 14, 7, false, false, kPue10, 3, nullptr, 0, 0},
    {"11", "3 x AND de 3 entradas", "SN74HC11", 14, kNom11, 14, 7, false, false, kPue11, 3, nullptr, 0, 0},
    {"14", "6 x inversor Schmitt", "SN74HC14", 14, kNom14, 14, 7, false, true, kPue14, 6, nullptr, 0, 0},
    {"20", "2 x NAND de 4 entradas", "SN74HC20", 14, kNom20, 14, 7, false, false, kPue20, 2, nullptr, 0, 0},
    {"27", "3 x NOR de 3 entradas", "SN74HC27", 14, kNom27, 14, 7, false, false, kPue27, 3, nullptr, 0, 0},
    {"32", "4 x OR de 2 entradas", "SN74HC32", 14, kNom32, 14, 7, false, false, kPue32, 4, nullptr, 0, 0},
    {"86", "4 x XOR de 2 entradas", "SN74HC86", 14, kNom86, 14, 7, false, false, kPue86, 4, nullptr, 0, 0},
    {"125", "4 x buffer de tres estados, OE activo a nivel bajo", "SN74HC125", 14, kNom125, 14, 7, false, false, kPue125, 4, nullptr, 0, 0},
    {"126", "4 x buffer de tres estados, OE activo a nivel alto", "SN74HC126", 14, kNom126, 14, 7, false, false, kPue126, 4, nullptr, 0, 0},
    {"132", "4 x NAND Schmitt de 2 entradas", "SN74HC132", 14, kNom132, 14, 7, false, true, kPue132, 4, nullptr, 0, 0},
    {"42", "Decodificador BCD a decimal", "SN74HC42", 16, kNom42, 16, 8, false, false, nullptr, 0, kEcu42, 10, 0},
    {"85", "Comparador de magnitud de 4 bits", "SN74HC85", 16, kNom85, 16, 8, false, false, nullptr, 0, kEcu85, 10, 7},
    {"138", "Decodificador de 3 a 8 lineas", "SN74HC138", 16, kNom138, 16, 8, false, false, nullptr, 0, kEcu138, 9, 1},
    {"139", "2 x decodificador de 2 a 4 lineas", "SN74HC139", 16, kNom139, 16, 8, false, false, nullptr, 0, kEcu139, 8, 0},
    {"151", "Multiplexor de 8 a 1 con salidas complementarias", "SN74HC151", 16, kNom151, 16, 8, false, false, nullptr, 0, kEcu151, 3, 1},
    {"153", "2 x multiplexor de 4 a 1", "SN74HC153", 16, kNom153, 16, 8, false, false, nullptr, 0, kEcu153, 2, 0},
    {"157", "4 x multiplexor de 2 a 1", "SN74HC157", 16, kNom157, 16, 8, false, false, nullptr, 0, kEcu157, 4, 0},
    {"158", "4 x multiplexor de 2 a 1, salidas invertidas", "74HC158 de Nexperia", 16, kNom158, 16, 8, false, false, nullptr, 0, kEcu158, 4, 0},
    {"244", "2 x 4 buffers de tres estados, OE activo a nivel bajo", "SN74HC244", 20, kNom244, 20, 10, false, false, nullptr, 0, kEcu244, 8, 0},
    {"245", "Transceptor de 8 bits de tres estados", "SN74HC245", 20, kNom245, 20, 10, false, false, nullptr, 0, kEcu245, 16, 0},
    {"280", "Generador y comprobador de paridad de 9 bits", "CD74HC280", 14, kNom280, 14, 7, false, false, nullptr, 0, kEcu280, 3, 1},
    {"283", "Sumador binario de 4 bits con acarreo rapido", "CD74HC283", 16, kNom283, 16, 8, false, false, nullptr, 0, kEcu283, 8, 3},
    {"541", "8 buffers de tres estados, dos OE activos a nivel bajo", "SN74HC541", 20, kNom541, 20, 10, false, false, nullptr, 0, kEcu541, 8, 0},
};
inline constexpr unsigned kNFuncionesLogica = 29;

} // namespace stm32
#endif // STM32_PARTS_LOGICA_TABLA_H
