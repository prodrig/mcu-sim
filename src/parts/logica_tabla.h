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
    // Nivel C (fase L5): el ESTADO. tipo 0, combinacional; 1, biestable por
    // flanco de subida de `reloj`; 2, de bajada; 3, cerrojo transparente con
    // `reloj` a 1. borra y pone, asincronos y activos a 1 (pone manda)
    unsigned char tipo;
    const unsigned char* reloj; unsigned char n_reloj;
    const unsigned char* borra; unsigned char n_borra;
    const unsigned char* pone;  unsigned char n_pone;
    bool observable;           // un estado que se ve: la casilla U1.<nombre>
};

// Lo electrico de una salida que es de la FUNCION (fase L6): abierta -solo
// tira a masa- y con pull-up por dentro (ohmios; 0, sin el). Y lo de la
// hoja de esa funcion en unas familias ("LS", "LS HC", "*"): la R a
// nivel bajo y a nivel alto y la caida del alto (< 0: la de la familia)
struct SalidaEspLogica { unsigned char pin; bool abierta; float pullup; };
struct ElectricaLogica { const char* familias; unsigned char pin; float r_baja, r_alta, caida; };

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
    const char* const* internas;  // sus nombres, para los que se ven
    // Nivel D (fase L6): lo electrico de algunas salidas
    const SalidaEspLogica* especiales; unsigned n_especiales;
    const ElectricaLogica* electricas; unsigned n_electricas;
};

// CD4000B (SCHS015C), tpd: 5 V: tip, CL 50 pF; 10 V: tip, CL 50 pF; 15 V: tip, CL 50 pF
inline const UmbralLogica kUmbCD4000B[] = {{5.0f, 3.5f, 0.0f, 1.5f, 0.0f}, {10.0f, 7.0f, 0.0f, 3.0f, 0.0f}, {15.0f, 11.0f, 0.0f, 4.0f, 0.0f}};
inline const RoutLogica kBajaCD4000B[] = {{5.0f, 952.381f}, {10.0f, 454.545f}, {15.0f, 535.714f}};
inline const RoutLogica kAltaCD4000B[] = {{5.0f, 1923.08f}, {10.0f, 454.545f}, {15.0f, 535.714f}};
inline const RetardoLogica kRetCD4000B[] = {{5.0f, 1.25e-07f, 1.25e-07f}, {10.0f, 6e-08f, 6e-08f}, {15.0f, 4.5e-08f, 4.5e-08f}};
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
    {"CD4000B", "SCHS015C", false, 3.0f, 5.0f, 18.0f, -1.0f, false, kUmbCD4000B, 3, kBajaCD4000B, 3, kAltaCD4000B, 3, 0.0f, 0.0f, kRetCD4000B, 3},
    {"AC", "SCAS524G", false, 2.0f, 5.0f, 6.0f, -1.0f, false, kUmbAC, 3, kBajaAC, 3, kAltaAC, 3, 0.0f, 0.0f, kRetAC, 2},
    {"ACT", "SCAS523F", false, 4.5f, 5.0f, 5.5f, -1.0f, true, kUmbACT, 1, kBajaACT, 2, kAltaACT, 2, 0.0f, 0.0f, kRetACT, 1},
    {"AHC", "SCLS227M", false, 2.0f, 5.0f, 5.5f, 5.5f, false, kUmbAHC, 3, kBajaAHC, 2, kAltaAHC, 2, 0.0f, 0.0f, kRetAHC, 2},
    {"ALS", "SDAS187A", true, 4.5f, 5.0f, 5.5f, 7.0f, true, kUmbALS, 1, kBajaALS, 1, kAltaALS, 1, 2.0f, 39000.0f, kRetALS, 1},
    {"HC", "SCLS181H", false, 2.0f, 5.0f, 6.0f, -1.0f, false, kUmbHC, 3, kBajaHC, 2, kAltaHC, 2, 0.0f, 0.0f, kRetHC, 3},
    {"HCT", "SCLS062F", false, 4.5f, 5.0f, 5.5f, -1.0f, true, kUmbHCT, 1, kBajaHCT, 1, kAltaHCT, 1, 0.0f, 0.0f, kRetHCT, 2},
    {"LS", "SDLS025D", true, 4.75f, 5.0f, 5.25f, 7.0f, true, kUmbLS, 1, kBajaLS, 1, kAltaLS, 1, 1.6f, 9750.0f, kRetLS, 1},
    {"LVC", "SCAS279U", false, 1.65f, 3.3f, 3.6f, 5.5f, false, kUmbLVC, 5, kBajaLVC, 4, kAltaLVC, 4, 0.0f, 0.0f, kRetLVC, 4},
};
inline constexpr unsigned kNFamiliasLogica = 9;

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
    {1, kVal42_0, 12, nullptr, 0, false, 0, nullptr, 0, nullptr, 0, nullptr, 0, false},
    {2, kVal42_1, 11, nullptr, 0, false, 0, nullptr, 0, nullptr, 0, nullptr, 0, false},
    {3, kVal42_2, 11, nullptr, 0, false, 0, nullptr, 0, nullptr, 0, nullptr, 0, false},
    {4, kVal42_3, 10, nullptr, 0, false, 0, nullptr, 0, nullptr, 0, nullptr, 0, false},
    {5, kVal42_4, 11, nullptr, 0, false, 0, nullptr, 0, nullptr, 0, nullptr, 0, false},
    {6, kVal42_5, 10, nullptr, 0, false, 0, nullptr, 0, nullptr, 0, nullptr, 0, false},
    {7, kVal42_6, 10, nullptr, 0, false, 0, nullptr, 0, nullptr, 0, nullptr, 0, false},
    {9, kVal42_7, 9, nullptr, 0, false, 0, nullptr, 0, nullptr, 0, nullptr, 0, false},
    {10, kVal42_8, 11, nullptr, 0, false, 0, nullptr, 0, nullptr, 0, nullptr, 0, false},
    {11, kVal42_9, 10, nullptr, 0, false, 0, nullptr, 0, nullptr, 0, nullptr, 0, false},
};
// 74xx85: Comparador de magnitud de 4 bits (patillaje de la hoja CD74HC85)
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
inline const char* const kInt85[] = {"E0", "E1", "E2", "E3", "MAY", "MEN", "IG"};
inline const EcuacionLogica kEcu85[] = {
    {17, kVal85_0, 4, nullptr, 0, false, 0, nullptr, 0, nullptr, 0, nullptr, 0, false},
    {18, kVal85_1, 4, nullptr, 0, false, 0, nullptr, 0, nullptr, 0, nullptr, 0, false},
    {19, kVal85_2, 4, nullptr, 0, false, 0, nullptr, 0, nullptr, 0, nullptr, 0, false},
    {20, kVal85_3, 4, nullptr, 0, false, 0, nullptr, 0, nullptr, 0, nullptr, 0, false},
    {21, kVal85_4, 31, nullptr, 0, false, 0, nullptr, 0, nullptr, 0, nullptr, 0, false},
    {22, kVal85_5, 31, nullptr, 0, false, 0, nullptr, 0, nullptr, 0, nullptr, 0, false},
    {23, kVal85_6, 7, nullptr, 0, false, 0, nullptr, 0, nullptr, 0, nullptr, 0, false},
    {5, kVal85_7, 9, nullptr, 0, false, 0, nullptr, 0, nullptr, 0, nullptr, 0, false},
    {6, kVal85_8, 3, nullptr, 0, false, 0, nullptr, 0, nullptr, 0, nullptr, 0, false},
    {7, kVal85_9, 9, nullptr, 0, false, 0, nullptr, 0, nullptr, 0, nullptr, 0, false},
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
inline const char* const kInt138[] = {"EN"};
inline const EcuacionLogica kEcu138[] = {
    {17, kVal138_0, 7, nullptr, 0, false, 0, nullptr, 0, nullptr, 0, nullptr, 0, false},
    {15, kVal138_1, 11, nullptr, 0, false, 0, nullptr, 0, nullptr, 0, nullptr, 0, false},
    {14, kVal138_2, 10, nullptr, 0, false, 0, nullptr, 0, nullptr, 0, nullptr, 0, false},
    {13, kVal138_3, 10, nullptr, 0, false, 0, nullptr, 0, nullptr, 0, nullptr, 0, false},
    {12, kVal138_4, 9, nullptr, 0, false, 0, nullptr, 0, nullptr, 0, nullptr, 0, false},
    {11, kVal138_5, 10, nullptr, 0, false, 0, nullptr, 0, nullptr, 0, nullptr, 0, false},
    {10, kVal138_6, 9, nullptr, 0, false, 0, nullptr, 0, nullptr, 0, nullptr, 0, false},
    {9, kVal138_7, 9, nullptr, 0, false, 0, nullptr, 0, nullptr, 0, nullptr, 0, false},
    {7, kVal138_8, 8, nullptr, 0, false, 0, nullptr, 0, nullptr, 0, nullptr, 0, false},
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
    {4, kVal139_0, 9, nullptr, 0, false, 0, nullptr, 0, nullptr, 0, nullptr, 0, false},
    {5, kVal139_1, 8, nullptr, 0, false, 0, nullptr, 0, nullptr, 0, nullptr, 0, false},
    {6, kVal139_2, 8, nullptr, 0, false, 0, nullptr, 0, nullptr, 0, nullptr, 0, false},
    {7, kVal139_3, 7, nullptr, 0, false, 0, nullptr, 0, nullptr, 0, nullptr, 0, false},
    {12, kVal139_4, 9, nullptr, 0, false, 0, nullptr, 0, nullptr, 0, nullptr, 0, false},
    {11, kVal139_5, 8, nullptr, 0, false, 0, nullptr, 0, nullptr, 0, nullptr, 0, false},
    {10, kVal139_6, 8, nullptr, 0, false, 0, nullptr, 0, nullptr, 0, nullptr, 0, false},
    {9, kVal139_7, 7, nullptr, 0, false, 0, nullptr, 0, nullptr, 0, nullptr, 0, false},
};
// 74xx151: Multiplexor de 8 a 1 con salidas complementarias (patillaje de la hoja SN74HC151)
inline const char* const kNom151[] = {"", "D3", "D2", "D1", "D0", "Y", "W", "G", "GND", "C", "B", "A", "D7", "D6", "D5", "D4", "VCC"};
// internas: 17 M
inline const unsigned char kVal151_0[] = {9, LogOpNo, 10, LogOpNo, LogOpY, 11, LogOpNo, LogOpY, 4, LogOpY, 9, LogOpNo, 10, LogOpNo, LogOpY, 11, LogOpY, 3, LogOpY, LogOpO, 9, LogOpNo, 10, LogOpY, 11, LogOpNo, LogOpY, 2, LogOpY, LogOpO, 9, LogOpNo, 10, LogOpY, 11, LogOpY, 1, LogOpY, LogOpO, 9, 10, LogOpNo, LogOpY, 11, LogOpNo, LogOpY, 15, LogOpY, LogOpO, 9, 10, LogOpNo, LogOpY, 11, LogOpY, 14, LogOpY, LogOpO, 9, 10, LogOpY, 11, LogOpNo, LogOpY, 13, LogOpY, LogOpO, 9, 10, LogOpY, 11, LogOpY, 12, LogOpY, LogOpO};
inline const unsigned char kVal151_1[] = {7, LogOpNo, 17, LogOpY};
inline const unsigned char kVal151_2[] = {7, LogOpNo, 17, LogOpY, LogOpNo};
inline const char* const kInt151[] = {"M"};
inline const EcuacionLogica kEcu151[] = {
    {17, kVal151_0, 75, nullptr, 0, false, 0, nullptr, 0, nullptr, 0, nullptr, 0, false},
    {5, kVal151_1, 4, nullptr, 0, false, 0, nullptr, 0, nullptr, 0, nullptr, 0, false},
    {6, kVal151_2, 5, nullptr, 0, false, 0, nullptr, 0, nullptr, 0, nullptr, 0, false},
};
// 74xx153: 2 x multiplexor de 4 a 1 (patillaje de la hoja SN74HC153)
inline const char* const kNom153[] = {"", "1G", "B", "1C3", "1C2", "1C1", "1C0", "1Y", "GND", "2Y", "2C0", "2C1", "2C2", "2C3", "A", "2G", "VCC"};
inline const unsigned char kVal153_0[] = {1, LogOpNo, 2, LogOpNo, 14, LogOpNo, LogOpY, 6, LogOpY, 2, LogOpNo, 14, LogOpY, 5, LogOpY, LogOpO, 2, 14, LogOpNo, LogOpY, 4, LogOpY, LogOpO, 2, 14, LogOpY, 3, LogOpY, LogOpO, LogOpY};
inline const unsigned char kVal153_1[] = {15, LogOpNo, 2, LogOpNo, 14, LogOpNo, LogOpY, 10, LogOpY, 2, LogOpNo, 14, LogOpY, 11, LogOpY, LogOpO, 2, 14, LogOpNo, LogOpY, 12, LogOpY, LogOpO, 2, 14, LogOpY, 13, LogOpY, LogOpO, LogOpY};
inline const EcuacionLogica kEcu153[] = {
    {7, kVal153_0, 30, nullptr, 0, false, 0, nullptr, 0, nullptr, 0, nullptr, 0, false},
    {9, kVal153_1, 30, nullptr, 0, false, 0, nullptr, 0, nullptr, 0, nullptr, 0, false},
};
// 74xx157: 4 x multiplexor de 2 a 1 (patillaje de la hoja SN74HC157)
inline const char* const kNom157[] = {"", "S", "1A", "1B", "1Y", "2A", "2B", "2Y", "GND", "3Y", "3B", "3A", "4Y", "4B", "4A", "G", "VCC"};
inline const unsigned char kVal157_0[] = {15, LogOpNo, 1, LogOpNo, 2, LogOpY, 1, 3, LogOpY, LogOpO, LogOpY};
inline const unsigned char kVal157_1[] = {15, LogOpNo, 1, LogOpNo, 5, LogOpY, 1, 6, LogOpY, LogOpO, LogOpY};
inline const unsigned char kVal157_2[] = {15, LogOpNo, 1, LogOpNo, 11, LogOpY, 1, 10, LogOpY, LogOpO, LogOpY};
inline const unsigned char kVal157_3[] = {15, LogOpNo, 1, LogOpNo, 14, LogOpY, 1, 13, LogOpY, LogOpO, LogOpY};
inline const EcuacionLogica kEcu157[] = {
    {4, kVal157_0, 11, nullptr, 0, false, 0, nullptr, 0, nullptr, 0, nullptr, 0, false},
    {7, kVal157_1, 11, nullptr, 0, false, 0, nullptr, 0, nullptr, 0, nullptr, 0, false},
    {9, kVal157_2, 11, nullptr, 0, false, 0, nullptr, 0, nullptr, 0, nullptr, 0, false},
    {12, kVal157_3, 11, nullptr, 0, false, 0, nullptr, 0, nullptr, 0, nullptr, 0, false},
};
// 74xx158: 4 x multiplexor de 2 a 1, salidas invertidas (patillaje de la hoja SN74HC158)
inline const char* const kNom158[] = {"", "S", "1A", "1B", "1Y", "2A", "2B", "2Y", "GND", "3Y", "3B", "3A", "4Y", "4B", "4A", "G", "VCC"};
inline const unsigned char kVal158_0[] = {15, LogOpNo, 1, LogOpNo, 2, LogOpY, 1, 3, LogOpY, LogOpO, LogOpY, LogOpNo};
inline const unsigned char kVal158_1[] = {15, LogOpNo, 1, LogOpNo, 5, LogOpY, 1, 6, LogOpY, LogOpO, LogOpY, LogOpNo};
inline const unsigned char kVal158_2[] = {15, LogOpNo, 1, LogOpNo, 11, LogOpY, 1, 10, LogOpY, LogOpO, LogOpY, LogOpNo};
inline const unsigned char kVal158_3[] = {15, LogOpNo, 1, LogOpNo, 14, LogOpY, 1, 13, LogOpY, LogOpO, LogOpY, LogOpNo};
inline const EcuacionLogica kEcu158[] = {
    {4, kVal158_0, 12, nullptr, 0, false, 0, nullptr, 0, nullptr, 0, nullptr, 0, false},
    {7, kVal158_1, 12, nullptr, 0, false, 0, nullptr, 0, nullptr, 0, nullptr, 0, false},
    {9, kVal158_2, 12, nullptr, 0, false, 0, nullptr, 0, nullptr, 0, nullptr, 0, false},
    {12, kVal158_3, 12, nullptr, 0, false, 0, nullptr, 0, nullptr, 0, nullptr, 0, false},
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
    {18, kVal244_0, 1, kHab244_0, 2, false, 0, nullptr, 0, nullptr, 0, nullptr, 0, false},
    {16, kVal244_1, 1, kHab244_1, 2, false, 0, nullptr, 0, nullptr, 0, nullptr, 0, false},
    {14, kVal244_2, 1, kHab244_2, 2, false, 0, nullptr, 0, nullptr, 0, nullptr, 0, false},
    {12, kVal244_3, 1, kHab244_3, 2, false, 0, nullptr, 0, nullptr, 0, nullptr, 0, false},
    {9, kVal244_4, 1, kHab244_4, 2, false, 0, nullptr, 0, nullptr, 0, nullptr, 0, false},
    {7, kVal244_5, 1, kHab244_5, 2, false, 0, nullptr, 0, nullptr, 0, nullptr, 0, false},
    {5, kVal244_6, 1, kHab244_6, 2, false, 0, nullptr, 0, nullptr, 0, nullptr, 0, false},
    {3, kVal244_7, 1, kHab244_7, 2, false, 0, nullptr, 0, nullptr, 0, nullptr, 0, false},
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
    {2, kVal245_0, 1, kHab245_0, 5, true, 0, nullptr, 0, nullptr, 0, nullptr, 0, false},
    {3, kVal245_1, 1, kHab245_1, 5, true, 0, nullptr, 0, nullptr, 0, nullptr, 0, false},
    {4, kVal245_2, 1, kHab245_2, 5, true, 0, nullptr, 0, nullptr, 0, nullptr, 0, false},
    {5, kVal245_3, 1, kHab245_3, 5, true, 0, nullptr, 0, nullptr, 0, nullptr, 0, false},
    {6, kVal245_4, 1, kHab245_4, 5, true, 0, nullptr, 0, nullptr, 0, nullptr, 0, false},
    {7, kVal245_5, 1, kHab245_5, 5, true, 0, nullptr, 0, nullptr, 0, nullptr, 0, false},
    {8, kVal245_6, 1, kHab245_6, 5, true, 0, nullptr, 0, nullptr, 0, nullptr, 0, false},
    {9, kVal245_7, 1, kHab245_7, 5, true, 0, nullptr, 0, nullptr, 0, nullptr, 0, false},
    {18, kVal245_8, 1, kHab245_8, 4, true, 0, nullptr, 0, nullptr, 0, nullptr, 0, false},
    {17, kVal245_9, 1, kHab245_9, 4, true, 0, nullptr, 0, nullptr, 0, nullptr, 0, false},
    {16, kVal245_10, 1, kHab245_10, 4, true, 0, nullptr, 0, nullptr, 0, nullptr, 0, false},
    {15, kVal245_11, 1, kHab245_11, 4, true, 0, nullptr, 0, nullptr, 0, nullptr, 0, false},
    {14, kVal245_12, 1, kHab245_12, 4, true, 0, nullptr, 0, nullptr, 0, nullptr, 0, false},
    {13, kVal245_13, 1, kHab245_13, 4, true, 0, nullptr, 0, nullptr, 0, nullptr, 0, false},
    {12, kVal245_14, 1, kHab245_14, 4, true, 0, nullptr, 0, nullptr, 0, nullptr, 0, false},
    {11, kVal245_15, 1, kHab245_15, 4, true, 0, nullptr, 0, nullptr, 0, nullptr, 0, false},
};
// 74xx280: Generador y comprobador de paridad de 9 bits (patillaje de la hoja CD74HC280)
inline const char* const kNom280[] = {"", "I6", "I7", "", "I8", "EVEN", "ODD", "GND", "I0", "I1", "I2", "I3", "I4", "I5", "VCC"};
// internas: 15 P
inline const unsigned char kVal280_0[] = {8, 9, LogOpXo, 10, LogOpXo, 11, LogOpXo, 12, LogOpXo, 13, LogOpXo, 1, LogOpXo, 2, LogOpXo, 4, LogOpXo};
inline const unsigned char kVal280_1[] = {15, LogOpNo};
inline const unsigned char kVal280_2[] = {15};
inline const char* const kInt280[] = {"P"};
inline const EcuacionLogica kEcu280[] = {
    {15, kVal280_0, 17, nullptr, 0, false, 0, nullptr, 0, nullptr, 0, nullptr, 0, false},
    {5, kVal280_1, 2, nullptr, 0, false, 0, nullptr, 0, nullptr, 0, nullptr, 0, false},
    {6, kVal280_2, 1, nullptr, 0, false, 0, nullptr, 0, nullptr, 0, nullptr, 0, false},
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
inline const char* const kInt283[] = {"C1", "C2", "C3"};
inline const EcuacionLogica kEcu283[] = {
    {17, kVal283_0, 9, nullptr, 0, false, 0, nullptr, 0, nullptr, 0, nullptr, 0, false},
    {18, kVal283_1, 9, nullptr, 0, false, 0, nullptr, 0, nullptr, 0, nullptr, 0, false},
    {19, kVal283_2, 9, nullptr, 0, false, 0, nullptr, 0, nullptr, 0, nullptr, 0, false},
    {4, kVal283_3, 5, nullptr, 0, false, 0, nullptr, 0, nullptr, 0, nullptr, 0, false},
    {1, kVal283_4, 5, nullptr, 0, false, 0, nullptr, 0, nullptr, 0, nullptr, 0, false},
    {13, kVal283_5, 5, nullptr, 0, false, 0, nullptr, 0, nullptr, 0, nullptr, 0, false},
    {10, kVal283_6, 5, nullptr, 0, false, 0, nullptr, 0, nullptr, 0, nullptr, 0, false},
    {9, kVal283_7, 9, nullptr, 0, false, 0, nullptr, 0, nullptr, 0, nullptr, 0, false},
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
    {18, kVal541_0, 1, kHab541_0, 5, false, 0, nullptr, 0, nullptr, 0, nullptr, 0, false},
    {17, kVal541_1, 1, kHab541_1, 5, false, 0, nullptr, 0, nullptr, 0, nullptr, 0, false},
    {16, kVal541_2, 1, kHab541_2, 5, false, 0, nullptr, 0, nullptr, 0, nullptr, 0, false},
    {15, kVal541_3, 1, kHab541_3, 5, false, 0, nullptr, 0, nullptr, 0, nullptr, 0, false},
    {14, kVal541_4, 1, kHab541_4, 5, false, 0, nullptr, 0, nullptr, 0, nullptr, 0, false},
    {13, kVal541_5, 1, kHab541_5, 5, false, 0, nullptr, 0, nullptr, 0, nullptr, 0, false},
    {12, kVal541_6, 1, kHab541_6, 5, false, 0, nullptr, 0, nullptr, 0, nullptr, 0, false},
    {11, kVal541_7, 1, kHab541_7, 5, false, 0, nullptr, 0, nullptr, 0, nullptr, 0, false},
};
// 74xx74: 2 x biestable D con puesta a 1 y a 0 (patillaje de la hoja SN74HC74)
inline const char* const kNom74[] = {"", "1CLR", "1D", "1CLK", "1PRE", "1Q", "1QN", "GND", "2QN", "2Q", "2PRE", "2CLK", "2D", "2CLR", "VCC"};
// internas: 15 F1, 16 F2
inline const unsigned char kVal74_0[] = {2};
inline const unsigned char kRel74_0[] = {3};
inline const unsigned char kBor74_0[] = {1, LogOpNo};
inline const unsigned char kPon74_0[] = {4, LogOpNo};
inline const unsigned char kVal74_1[] = {12};
inline const unsigned char kRel74_1[] = {11};
inline const unsigned char kBor74_1[] = {13, LogOpNo};
inline const unsigned char kPon74_1[] = {10, LogOpNo};
inline const unsigned char kVal74_2[] = {15};
inline const unsigned char kVal74_3[] = {15, LogOpNo, 4, LogOpNo, 1, LogOpNo, LogOpY, LogOpO};
inline const unsigned char kVal74_4[] = {16};
inline const unsigned char kVal74_5[] = {16, LogOpNo, 10, LogOpNo, 13, LogOpNo, LogOpY, LogOpO};
inline const char* const kInt74[] = {"F1", "F2"};
inline const EcuacionLogica kEcu74[] = {
    {15, kVal74_0, 1, nullptr, 0, false, 1, kRel74_0, 1, kBor74_0, 2, kPon74_0, 2, false},
    {16, kVal74_1, 1, nullptr, 0, false, 1, kRel74_1, 1, kBor74_1, 2, kPon74_1, 2, false},
    {5, kVal74_2, 1, nullptr, 0, false, 0, nullptr, 0, nullptr, 0, nullptr, 0, false},
    {6, kVal74_3, 8, nullptr, 0, false, 0, nullptr, 0, nullptr, 0, nullptr, 0, false},
    {9, kVal74_4, 1, nullptr, 0, false, 0, nullptr, 0, nullptr, 0, nullptr, 0, false},
    {8, kVal74_5, 8, nullptr, 0, false, 0, nullptr, 0, nullptr, 0, nullptr, 0, false},
};
// 74xx112: 2 x biestable JK por flanco de bajada, con puesta a 1 y a 0 (patillaje de la hoja SN74HC112)
inline const char* const kNom112[] = {"", "1CLK", "1K", "1J", "1PRE", "1Q", "1QN", "2QN", "GND", "2Q", "2PRE", "2J", "2K", "2CLK", "2CLR", "1CLR", "VCC"};
// internas: 17 F1, 18 F2
inline const unsigned char kVal112_0[] = {3, 2, LogOpNo, LogOpY, 3, 17, LogOpNo, LogOpY, LogOpO, 2, LogOpNo, 17, LogOpY, LogOpO};
inline const unsigned char kRel112_0[] = {1};
inline const unsigned char kBor112_0[] = {15, LogOpNo};
inline const unsigned char kPon112_0[] = {4, LogOpNo};
inline const unsigned char kVal112_1[] = {11, 12, LogOpNo, LogOpY, 11, 18, LogOpNo, LogOpY, LogOpO, 12, LogOpNo, 18, LogOpY, LogOpO};
inline const unsigned char kRel112_1[] = {13};
inline const unsigned char kBor112_1[] = {14, LogOpNo};
inline const unsigned char kPon112_1[] = {10, LogOpNo};
inline const unsigned char kVal112_2[] = {17};
inline const unsigned char kVal112_3[] = {17, LogOpNo};
inline const unsigned char kVal112_4[] = {18};
inline const unsigned char kVal112_5[] = {18, LogOpNo};
inline const char* const kInt112[] = {"F1", "F2"};
inline const EcuacionLogica kEcu112[] = {
    {17, kVal112_0, 14, nullptr, 0, false, 2, kRel112_0, 1, kBor112_0, 2, kPon112_0, 2, false},
    {18, kVal112_1, 14, nullptr, 0, false, 2, kRel112_1, 1, kBor112_1, 2, kPon112_1, 2, false},
    {5, kVal112_2, 1, nullptr, 0, false, 0, nullptr, 0, nullptr, 0, nullptr, 0, false},
    {6, kVal112_3, 2, nullptr, 0, false, 0, nullptr, 0, nullptr, 0, nullptr, 0, false},
    {9, kVal112_4, 1, nullptr, 0, false, 0, nullptr, 0, nullptr, 0, nullptr, 0, false},
    {7, kVal112_5, 2, nullptr, 0, false, 0, nullptr, 0, nullptr, 0, nullptr, 0, false},
};
// 74xx164: Registro de desplazamiento de 8 bits, entrada serie y salida paralelo (patillaje de la hoja SN74HC164)
inline const char* const kNom164[] = {"", "A", "B", "QA", "QB", "QC", "QD", "GND", "CLK", "CLR", "QE", "QF", "QG", "QH", "VCC"};
// internas: 15 F0, 16 F1, 17 F2, 18 F3, 19 F4, 20 F5, 21 F6, 22 F7
inline const unsigned char kVal164_0[] = {1, 2, LogOpY};
inline const unsigned char kRel164_0[] = {8};
inline const unsigned char kBor164_0[] = {9, LogOpNo};
inline const unsigned char kVal164_1[] = {15};
inline const unsigned char kRel164_1[] = {8};
inline const unsigned char kBor164_1[] = {9, LogOpNo};
inline const unsigned char kVal164_2[] = {16};
inline const unsigned char kRel164_2[] = {8};
inline const unsigned char kBor164_2[] = {9, LogOpNo};
inline const unsigned char kVal164_3[] = {17};
inline const unsigned char kRel164_3[] = {8};
inline const unsigned char kBor164_3[] = {9, LogOpNo};
inline const unsigned char kVal164_4[] = {18};
inline const unsigned char kRel164_4[] = {8};
inline const unsigned char kBor164_4[] = {9, LogOpNo};
inline const unsigned char kVal164_5[] = {19};
inline const unsigned char kRel164_5[] = {8};
inline const unsigned char kBor164_5[] = {9, LogOpNo};
inline const unsigned char kVal164_6[] = {20};
inline const unsigned char kRel164_6[] = {8};
inline const unsigned char kBor164_6[] = {9, LogOpNo};
inline const unsigned char kVal164_7[] = {21};
inline const unsigned char kRel164_7[] = {8};
inline const unsigned char kBor164_7[] = {9, LogOpNo};
inline const unsigned char kVal164_8[] = {15};
inline const unsigned char kVal164_9[] = {16};
inline const unsigned char kVal164_10[] = {17};
inline const unsigned char kVal164_11[] = {18};
inline const unsigned char kVal164_12[] = {19};
inline const unsigned char kVal164_13[] = {20};
inline const unsigned char kVal164_14[] = {21};
inline const unsigned char kVal164_15[] = {22};
inline const char* const kInt164[] = {"F0", "F1", "F2", "F3", "F4", "F5", "F6", "F7"};
inline const EcuacionLogica kEcu164[] = {
    {15, kVal164_0, 3, nullptr, 0, false, 1, kRel164_0, 1, kBor164_0, 2, nullptr, 0, false},
    {16, kVal164_1, 1, nullptr, 0, false, 1, kRel164_1, 1, kBor164_1, 2, nullptr, 0, false},
    {17, kVal164_2, 1, nullptr, 0, false, 1, kRel164_2, 1, kBor164_2, 2, nullptr, 0, false},
    {18, kVal164_3, 1, nullptr, 0, false, 1, kRel164_3, 1, kBor164_3, 2, nullptr, 0, false},
    {19, kVal164_4, 1, nullptr, 0, false, 1, kRel164_4, 1, kBor164_4, 2, nullptr, 0, false},
    {20, kVal164_5, 1, nullptr, 0, false, 1, kRel164_5, 1, kBor164_5, 2, nullptr, 0, false},
    {21, kVal164_6, 1, nullptr, 0, false, 1, kRel164_6, 1, kBor164_6, 2, nullptr, 0, false},
    {22, kVal164_7, 1, nullptr, 0, false, 1, kRel164_7, 1, kBor164_7, 2, nullptr, 0, false},
    {3, kVal164_8, 1, nullptr, 0, false, 0, nullptr, 0, nullptr, 0, nullptr, 0, false},
    {4, kVal164_9, 1, nullptr, 0, false, 0, nullptr, 0, nullptr, 0, nullptr, 0, false},
    {5, kVal164_10, 1, nullptr, 0, false, 0, nullptr, 0, nullptr, 0, nullptr, 0, false},
    {6, kVal164_11, 1, nullptr, 0, false, 0, nullptr, 0, nullptr, 0, nullptr, 0, false},
    {10, kVal164_12, 1, nullptr, 0, false, 0, nullptr, 0, nullptr, 0, nullptr, 0, false},
    {11, kVal164_13, 1, nullptr, 0, false, 0, nullptr, 0, nullptr, 0, nullptr, 0, false},
    {12, kVal164_14, 1, nullptr, 0, false, 0, nullptr, 0, nullptr, 0, nullptr, 0, false},
    {13, kVal164_15, 1, nullptr, 0, false, 0, nullptr, 0, nullptr, 0, nullptr, 0, false},
};
// 74xx165: Registro de desplazamiento de 8 bits, entrada paralelo y salida serie (patillaje de la hoja SN74HC165)
inline const char* const kNom165[] = {"", "SH_LD", "CLK", "E", "F", "G", "H", "QHN", "GND", "QH", "SER", "A", "B", "C", "D", "CLKINH", "VCC"};
// internas: 17 SR0, 18 SR1, 19 SR2, 20 SR3, 21 SR4, 22 SR5, 23 SR6, 24 SR7
inline const unsigned char kVal165_0[] = {10};
inline const unsigned char kRel165_0[] = {2, 15, LogOpO};
inline const unsigned char kBor165_0[] = {1, LogOpNo, 11, LogOpNo, LogOpY};
inline const unsigned char kPon165_0[] = {1, LogOpNo, 11, LogOpY};
inline const unsigned char kVal165_1[] = {17};
inline const unsigned char kRel165_1[] = {2, 15, LogOpO};
inline const unsigned char kBor165_1[] = {1, LogOpNo, 12, LogOpNo, LogOpY};
inline const unsigned char kPon165_1[] = {1, LogOpNo, 12, LogOpY};
inline const unsigned char kVal165_2[] = {18};
inline const unsigned char kRel165_2[] = {2, 15, LogOpO};
inline const unsigned char kBor165_2[] = {1, LogOpNo, 13, LogOpNo, LogOpY};
inline const unsigned char kPon165_2[] = {1, LogOpNo, 13, LogOpY};
inline const unsigned char kVal165_3[] = {19};
inline const unsigned char kRel165_3[] = {2, 15, LogOpO};
inline const unsigned char kBor165_3[] = {1, LogOpNo, 14, LogOpNo, LogOpY};
inline const unsigned char kPon165_3[] = {1, LogOpNo, 14, LogOpY};
inline const unsigned char kVal165_4[] = {20};
inline const unsigned char kRel165_4[] = {2, 15, LogOpO};
inline const unsigned char kBor165_4[] = {1, LogOpNo, 3, LogOpNo, LogOpY};
inline const unsigned char kPon165_4[] = {1, LogOpNo, 3, LogOpY};
inline const unsigned char kVal165_5[] = {21};
inline const unsigned char kRel165_5[] = {2, 15, LogOpO};
inline const unsigned char kBor165_5[] = {1, LogOpNo, 4, LogOpNo, LogOpY};
inline const unsigned char kPon165_5[] = {1, LogOpNo, 4, LogOpY};
inline const unsigned char kVal165_6[] = {22};
inline const unsigned char kRel165_6[] = {2, 15, LogOpO};
inline const unsigned char kBor165_6[] = {1, LogOpNo, 5, LogOpNo, LogOpY};
inline const unsigned char kPon165_6[] = {1, LogOpNo, 5, LogOpY};
inline const unsigned char kVal165_7[] = {23};
inline const unsigned char kRel165_7[] = {2, 15, LogOpO};
inline const unsigned char kBor165_7[] = {1, LogOpNo, 6, LogOpNo, LogOpY};
inline const unsigned char kPon165_7[] = {1, LogOpNo, 6, LogOpY};
inline const unsigned char kVal165_8[] = {24};
inline const unsigned char kVal165_9[] = {24, LogOpNo};
inline const char* const kInt165[] = {"SR0", "SR1", "SR2", "SR3", "SR4", "SR5", "SR6", "SR7"};
inline const EcuacionLogica kEcu165[] = {
    {17, kVal165_0, 1, nullptr, 0, false, 1, kRel165_0, 3, kBor165_0, 5, kPon165_0, 4, true},
    {18, kVal165_1, 1, nullptr, 0, false, 1, kRel165_1, 3, kBor165_1, 5, kPon165_1, 4, true},
    {19, kVal165_2, 1, nullptr, 0, false, 1, kRel165_2, 3, kBor165_2, 5, kPon165_2, 4, true},
    {20, kVal165_3, 1, nullptr, 0, false, 1, kRel165_3, 3, kBor165_3, 5, kPon165_3, 4, true},
    {21, kVal165_4, 1, nullptr, 0, false, 1, kRel165_4, 3, kBor165_4, 5, kPon165_4, 4, true},
    {22, kVal165_5, 1, nullptr, 0, false, 1, kRel165_5, 3, kBor165_5, 5, kPon165_5, 4, true},
    {23, kVal165_6, 1, nullptr, 0, false, 1, kRel165_6, 3, kBor165_6, 5, kPon165_6, 4, true},
    {24, kVal165_7, 1, nullptr, 0, false, 1, kRel165_7, 3, kBor165_7, 5, kPon165_7, 4, true},
    {9, kVal165_8, 1, nullptr, 0, false, 0, nullptr, 0, nullptr, 0, nullptr, 0, false},
    {7, kVal165_9, 2, nullptr, 0, false, 0, nullptr, 0, nullptr, 0, nullptr, 0, false},
};
// 74xx174: 6 x biestable D con borrado comun (patillaje de la hoja SN74HC174)
inline const char* const kNom174[] = {"", "CLR", "1Q", "1D", "2D", "2Q", "3D", "3Q", "GND", "CLK", "4Q", "4D", "5Q", "5D", "6D", "6Q", "VCC"};
// internas: 17 F1, 18 F2, 19 F3, 20 F4, 21 F5, 22 F6
inline const unsigned char kVal174_0[] = {3};
inline const unsigned char kRel174_0[] = {9};
inline const unsigned char kBor174_0[] = {1, LogOpNo};
inline const unsigned char kVal174_1[] = {4};
inline const unsigned char kRel174_1[] = {9};
inline const unsigned char kBor174_1[] = {1, LogOpNo};
inline const unsigned char kVal174_2[] = {6};
inline const unsigned char kRel174_2[] = {9};
inline const unsigned char kBor174_2[] = {1, LogOpNo};
inline const unsigned char kVal174_3[] = {11};
inline const unsigned char kRel174_3[] = {9};
inline const unsigned char kBor174_3[] = {1, LogOpNo};
inline const unsigned char kVal174_4[] = {13};
inline const unsigned char kRel174_4[] = {9};
inline const unsigned char kBor174_4[] = {1, LogOpNo};
inline const unsigned char kVal174_5[] = {14};
inline const unsigned char kRel174_5[] = {9};
inline const unsigned char kBor174_5[] = {1, LogOpNo};
inline const unsigned char kVal174_6[] = {17};
inline const unsigned char kVal174_7[] = {18};
inline const unsigned char kVal174_8[] = {19};
inline const unsigned char kVal174_9[] = {20};
inline const unsigned char kVal174_10[] = {21};
inline const unsigned char kVal174_11[] = {22};
inline const char* const kInt174[] = {"F1", "F2", "F3", "F4", "F5", "F6"};
inline const EcuacionLogica kEcu174[] = {
    {17, kVal174_0, 1, nullptr, 0, false, 1, kRel174_0, 1, kBor174_0, 2, nullptr, 0, false},
    {18, kVal174_1, 1, nullptr, 0, false, 1, kRel174_1, 1, kBor174_1, 2, nullptr, 0, false},
    {19, kVal174_2, 1, nullptr, 0, false, 1, kRel174_2, 1, kBor174_2, 2, nullptr, 0, false},
    {20, kVal174_3, 1, nullptr, 0, false, 1, kRel174_3, 1, kBor174_3, 2, nullptr, 0, false},
    {21, kVal174_4, 1, nullptr, 0, false, 1, kRel174_4, 1, kBor174_4, 2, nullptr, 0, false},
    {22, kVal174_5, 1, nullptr, 0, false, 1, kRel174_5, 1, kBor174_5, 2, nullptr, 0, false},
    {2, kVal174_6, 1, nullptr, 0, false, 0, nullptr, 0, nullptr, 0, nullptr, 0, false},
    {5, kVal174_7, 1, nullptr, 0, false, 0, nullptr, 0, nullptr, 0, nullptr, 0, false},
    {7, kVal174_8, 1, nullptr, 0, false, 0, nullptr, 0, nullptr, 0, nullptr, 0, false},
    {10, kVal174_9, 1, nullptr, 0, false, 0, nullptr, 0, nullptr, 0, nullptr, 0, false},
    {12, kVal174_10, 1, nullptr, 0, false, 0, nullptr, 0, nullptr, 0, nullptr, 0, false},
    {15, kVal174_11, 1, nullptr, 0, false, 0, nullptr, 0, nullptr, 0, nullptr, 0, false},
};
// 74xx273: 8 x biestable D con borrado comun (patillaje de la hoja SN74HC273)
inline const char* const kNom273[] = {"", "CLR", "1Q", "1D", "2D", "2Q", "3Q", "3D", "4D", "4Q", "GND", "CLK", "5Q", "5D", "6D", "6Q", "7Q", "7D", "8D", "8Q", "VCC"};
// internas: 21 F1, 22 F2, 23 F3, 24 F4, 25 F5, 26 F6, 27 F7, 28 F8
inline const unsigned char kVal273_0[] = {3};
inline const unsigned char kRel273_0[] = {11};
inline const unsigned char kBor273_0[] = {1, LogOpNo};
inline const unsigned char kVal273_1[] = {4};
inline const unsigned char kRel273_1[] = {11};
inline const unsigned char kBor273_1[] = {1, LogOpNo};
inline const unsigned char kVal273_2[] = {7};
inline const unsigned char kRel273_2[] = {11};
inline const unsigned char kBor273_2[] = {1, LogOpNo};
inline const unsigned char kVal273_3[] = {8};
inline const unsigned char kRel273_3[] = {11};
inline const unsigned char kBor273_3[] = {1, LogOpNo};
inline const unsigned char kVal273_4[] = {13};
inline const unsigned char kRel273_4[] = {11};
inline const unsigned char kBor273_4[] = {1, LogOpNo};
inline const unsigned char kVal273_5[] = {14};
inline const unsigned char kRel273_5[] = {11};
inline const unsigned char kBor273_5[] = {1, LogOpNo};
inline const unsigned char kVal273_6[] = {17};
inline const unsigned char kRel273_6[] = {11};
inline const unsigned char kBor273_6[] = {1, LogOpNo};
inline const unsigned char kVal273_7[] = {18};
inline const unsigned char kRel273_7[] = {11};
inline const unsigned char kBor273_7[] = {1, LogOpNo};
inline const unsigned char kVal273_8[] = {21};
inline const unsigned char kVal273_9[] = {22};
inline const unsigned char kVal273_10[] = {23};
inline const unsigned char kVal273_11[] = {24};
inline const unsigned char kVal273_12[] = {25};
inline const unsigned char kVal273_13[] = {26};
inline const unsigned char kVal273_14[] = {27};
inline const unsigned char kVal273_15[] = {28};
inline const char* const kInt273[] = {"F1", "F2", "F3", "F4", "F5", "F6", "F7", "F8"};
inline const EcuacionLogica kEcu273[] = {
    {21, kVal273_0, 1, nullptr, 0, false, 1, kRel273_0, 1, kBor273_0, 2, nullptr, 0, false},
    {22, kVal273_1, 1, nullptr, 0, false, 1, kRel273_1, 1, kBor273_1, 2, nullptr, 0, false},
    {23, kVal273_2, 1, nullptr, 0, false, 1, kRel273_2, 1, kBor273_2, 2, nullptr, 0, false},
    {24, kVal273_3, 1, nullptr, 0, false, 1, kRel273_3, 1, kBor273_3, 2, nullptr, 0, false},
    {25, kVal273_4, 1, nullptr, 0, false, 1, kRel273_4, 1, kBor273_4, 2, nullptr, 0, false},
    {26, kVal273_5, 1, nullptr, 0, false, 1, kRel273_5, 1, kBor273_5, 2, nullptr, 0, false},
    {27, kVal273_6, 1, nullptr, 0, false, 1, kRel273_6, 1, kBor273_6, 2, nullptr, 0, false},
    {28, kVal273_7, 1, nullptr, 0, false, 1, kRel273_7, 1, kBor273_7, 2, nullptr, 0, false},
    {2, kVal273_8, 1, nullptr, 0, false, 0, nullptr, 0, nullptr, 0, nullptr, 0, false},
    {5, kVal273_9, 1, nullptr, 0, false, 0, nullptr, 0, nullptr, 0, nullptr, 0, false},
    {6, kVal273_10, 1, nullptr, 0, false, 0, nullptr, 0, nullptr, 0, nullptr, 0, false},
    {9, kVal273_11, 1, nullptr, 0, false, 0, nullptr, 0, nullptr, 0, nullptr, 0, false},
    {12, kVal273_12, 1, nullptr, 0, false, 0, nullptr, 0, nullptr, 0, nullptr, 0, false},
    {15, kVal273_13, 1, nullptr, 0, false, 0, nullptr, 0, nullptr, 0, nullptr, 0, false},
    {16, kVal273_14, 1, nullptr, 0, false, 0, nullptr, 0, nullptr, 0, nullptr, 0, false},
    {19, kVal273_15, 1, nullptr, 0, false, 0, nullptr, 0, nullptr, 0, nullptr, 0, false},
};
// 74xx373: 8 x cerrojo D transparente, salidas de tres estados (patillaje de la hoja SN74HC373)
inline const char* const kNom373[] = {"", "OE", "1Q", "1D", "2D", "2Q", "3Q", "3D", "4D", "4Q", "GND", "LE", "5Q", "5D", "6D", "6Q", "7Q", "7D", "8D", "8Q", "VCC"};
// internas: 21 L1, 22 L2, 23 L3, 24 L4, 25 L5, 26 L6, 27 L7, 28 L8
inline const unsigned char kVal373_0[] = {3};
inline const unsigned char kRel373_0[] = {11};
inline const unsigned char kVal373_1[] = {4};
inline const unsigned char kRel373_1[] = {11};
inline const unsigned char kVal373_2[] = {7};
inline const unsigned char kRel373_2[] = {11};
inline const unsigned char kVal373_3[] = {8};
inline const unsigned char kRel373_3[] = {11};
inline const unsigned char kVal373_4[] = {13};
inline const unsigned char kRel373_4[] = {11};
inline const unsigned char kVal373_5[] = {14};
inline const unsigned char kRel373_5[] = {11};
inline const unsigned char kVal373_6[] = {17};
inline const unsigned char kRel373_6[] = {11};
inline const unsigned char kVal373_7[] = {18};
inline const unsigned char kRel373_7[] = {11};
inline const unsigned char kVal373_8[] = {21};
inline const unsigned char kHab373_8[] = {1, LogOpNo};
inline const unsigned char kVal373_9[] = {22};
inline const unsigned char kHab373_9[] = {1, LogOpNo};
inline const unsigned char kVal373_10[] = {23};
inline const unsigned char kHab373_10[] = {1, LogOpNo};
inline const unsigned char kVal373_11[] = {24};
inline const unsigned char kHab373_11[] = {1, LogOpNo};
inline const unsigned char kVal373_12[] = {25};
inline const unsigned char kHab373_12[] = {1, LogOpNo};
inline const unsigned char kVal373_13[] = {26};
inline const unsigned char kHab373_13[] = {1, LogOpNo};
inline const unsigned char kVal373_14[] = {27};
inline const unsigned char kHab373_14[] = {1, LogOpNo};
inline const unsigned char kVal373_15[] = {28};
inline const unsigned char kHab373_15[] = {1, LogOpNo};
inline const char* const kInt373[] = {"L1", "L2", "L3", "L4", "L5", "L6", "L7", "L8"};
inline const EcuacionLogica kEcu373[] = {
    {21, kVal373_0, 1, nullptr, 0, false, 3, kRel373_0, 1, nullptr, 0, nullptr, 0, false},
    {22, kVal373_1, 1, nullptr, 0, false, 3, kRel373_1, 1, nullptr, 0, nullptr, 0, false},
    {23, kVal373_2, 1, nullptr, 0, false, 3, kRel373_2, 1, nullptr, 0, nullptr, 0, false},
    {24, kVal373_3, 1, nullptr, 0, false, 3, kRel373_3, 1, nullptr, 0, nullptr, 0, false},
    {25, kVal373_4, 1, nullptr, 0, false, 3, kRel373_4, 1, nullptr, 0, nullptr, 0, false},
    {26, kVal373_5, 1, nullptr, 0, false, 3, kRel373_5, 1, nullptr, 0, nullptr, 0, false},
    {27, kVal373_6, 1, nullptr, 0, false, 3, kRel373_6, 1, nullptr, 0, nullptr, 0, false},
    {28, kVal373_7, 1, nullptr, 0, false, 3, kRel373_7, 1, nullptr, 0, nullptr, 0, false},
    {2, kVal373_8, 1, kHab373_8, 2, false, 0, nullptr, 0, nullptr, 0, nullptr, 0, false},
    {5, kVal373_9, 1, kHab373_9, 2, false, 0, nullptr, 0, nullptr, 0, nullptr, 0, false},
    {6, kVal373_10, 1, kHab373_10, 2, false, 0, nullptr, 0, nullptr, 0, nullptr, 0, false},
    {9, kVal373_11, 1, kHab373_11, 2, false, 0, nullptr, 0, nullptr, 0, nullptr, 0, false},
    {12, kVal373_12, 1, kHab373_12, 2, false, 0, nullptr, 0, nullptr, 0, nullptr, 0, false},
    {15, kVal373_13, 1, kHab373_13, 2, false, 0, nullptr, 0, nullptr, 0, nullptr, 0, false},
    {16, kVal373_14, 1, kHab373_14, 2, false, 0, nullptr, 0, nullptr, 0, nullptr, 0, false},
    {19, kVal373_15, 1, kHab373_15, 2, false, 0, nullptr, 0, nullptr, 0, nullptr, 0, false},
};
// 74xx374: 8 x biestable D, salidas de tres estados (patillaje de la hoja SN74HC374)
inline const char* const kNom374[] = {"", "OE", "1Q", "1D", "2D", "2Q", "3Q", "3D", "4D", "4Q", "GND", "CLK", "5Q", "5D", "6D", "6Q", "7Q", "7D", "8D", "8Q", "VCC"};
// internas: 21 F1, 22 F2, 23 F3, 24 F4, 25 F5, 26 F6, 27 F7, 28 F8
inline const unsigned char kVal374_0[] = {3};
inline const unsigned char kRel374_0[] = {11};
inline const unsigned char kVal374_1[] = {4};
inline const unsigned char kRel374_1[] = {11};
inline const unsigned char kVal374_2[] = {7};
inline const unsigned char kRel374_2[] = {11};
inline const unsigned char kVal374_3[] = {8};
inline const unsigned char kRel374_3[] = {11};
inline const unsigned char kVal374_4[] = {13};
inline const unsigned char kRel374_4[] = {11};
inline const unsigned char kVal374_5[] = {14};
inline const unsigned char kRel374_5[] = {11};
inline const unsigned char kVal374_6[] = {17};
inline const unsigned char kRel374_6[] = {11};
inline const unsigned char kVal374_7[] = {18};
inline const unsigned char kRel374_7[] = {11};
inline const unsigned char kVal374_8[] = {21};
inline const unsigned char kHab374_8[] = {1, LogOpNo};
inline const unsigned char kVal374_9[] = {22};
inline const unsigned char kHab374_9[] = {1, LogOpNo};
inline const unsigned char kVal374_10[] = {23};
inline const unsigned char kHab374_10[] = {1, LogOpNo};
inline const unsigned char kVal374_11[] = {24};
inline const unsigned char kHab374_11[] = {1, LogOpNo};
inline const unsigned char kVal374_12[] = {25};
inline const unsigned char kHab374_12[] = {1, LogOpNo};
inline const unsigned char kVal374_13[] = {26};
inline const unsigned char kHab374_13[] = {1, LogOpNo};
inline const unsigned char kVal374_14[] = {27};
inline const unsigned char kHab374_14[] = {1, LogOpNo};
inline const unsigned char kVal374_15[] = {28};
inline const unsigned char kHab374_15[] = {1, LogOpNo};
inline const char* const kInt374[] = {"F1", "F2", "F3", "F4", "F5", "F6", "F7", "F8"};
inline const EcuacionLogica kEcu374[] = {
    {21, kVal374_0, 1, nullptr, 0, false, 1, kRel374_0, 1, nullptr, 0, nullptr, 0, false},
    {22, kVal374_1, 1, nullptr, 0, false, 1, kRel374_1, 1, nullptr, 0, nullptr, 0, false},
    {23, kVal374_2, 1, nullptr, 0, false, 1, kRel374_2, 1, nullptr, 0, nullptr, 0, false},
    {24, kVal374_3, 1, nullptr, 0, false, 1, kRel374_3, 1, nullptr, 0, nullptr, 0, false},
    {25, kVal374_4, 1, nullptr, 0, false, 1, kRel374_4, 1, nullptr, 0, nullptr, 0, false},
    {26, kVal374_5, 1, nullptr, 0, false, 1, kRel374_5, 1, nullptr, 0, nullptr, 0, false},
    {27, kVal374_6, 1, nullptr, 0, false, 1, kRel374_6, 1, nullptr, 0, nullptr, 0, false},
    {28, kVal374_7, 1, nullptr, 0, false, 1, kRel374_7, 1, nullptr, 0, nullptr, 0, false},
    {2, kVal374_8, 1, kHab374_8, 2, false, 0, nullptr, 0, nullptr, 0, nullptr, 0, false},
    {5, kVal374_9, 1, kHab374_9, 2, false, 0, nullptr, 0, nullptr, 0, nullptr, 0, false},
    {6, kVal374_10, 1, kHab374_10, 2, false, 0, nullptr, 0, nullptr, 0, nullptr, 0, false},
    {9, kVal374_11, 1, kHab374_11, 2, false, 0, nullptr, 0, nullptr, 0, nullptr, 0, false},
    {12, kVal374_12, 1, kHab374_12, 2, false, 0, nullptr, 0, nullptr, 0, nullptr, 0, false},
    {15, kVal374_13, 1, kHab374_13, 2, false, 0, nullptr, 0, nullptr, 0, nullptr, 0, false},
    {16, kVal374_14, 1, kHab374_14, 2, false, 0, nullptr, 0, nullptr, 0, nullptr, 0, false},
    {19, kVal374_15, 1, kHab374_15, 2, false, 0, nullptr, 0, nullptr, 0, nullptr, 0, false},
};
// 74xx573: 8 x cerrojo D transparente, salidas de tres estados (patillaje de bus) (patillaje de la hoja SN74HC573A)
inline const char* const kNom573[] = {"", "OE", "1D", "2D", "3D", "4D", "5D", "6D", "7D", "8D", "GND", "LE", "8Q", "7Q", "6Q", "5Q", "4Q", "3Q", "2Q", "1Q", "VCC"};
// internas: 21 L1, 22 L2, 23 L3, 24 L4, 25 L5, 26 L6, 27 L7, 28 L8
inline const unsigned char kVal573_0[] = {2};
inline const unsigned char kRel573_0[] = {11};
inline const unsigned char kVal573_1[] = {3};
inline const unsigned char kRel573_1[] = {11};
inline const unsigned char kVal573_2[] = {4};
inline const unsigned char kRel573_2[] = {11};
inline const unsigned char kVal573_3[] = {5};
inline const unsigned char kRel573_3[] = {11};
inline const unsigned char kVal573_4[] = {6};
inline const unsigned char kRel573_4[] = {11};
inline const unsigned char kVal573_5[] = {7};
inline const unsigned char kRel573_5[] = {11};
inline const unsigned char kVal573_6[] = {8};
inline const unsigned char kRel573_6[] = {11};
inline const unsigned char kVal573_7[] = {9};
inline const unsigned char kRel573_7[] = {11};
inline const unsigned char kVal573_8[] = {21};
inline const unsigned char kHab573_8[] = {1, LogOpNo};
inline const unsigned char kVal573_9[] = {22};
inline const unsigned char kHab573_9[] = {1, LogOpNo};
inline const unsigned char kVal573_10[] = {23};
inline const unsigned char kHab573_10[] = {1, LogOpNo};
inline const unsigned char kVal573_11[] = {24};
inline const unsigned char kHab573_11[] = {1, LogOpNo};
inline const unsigned char kVal573_12[] = {25};
inline const unsigned char kHab573_12[] = {1, LogOpNo};
inline const unsigned char kVal573_13[] = {26};
inline const unsigned char kHab573_13[] = {1, LogOpNo};
inline const unsigned char kVal573_14[] = {27};
inline const unsigned char kHab573_14[] = {1, LogOpNo};
inline const unsigned char kVal573_15[] = {28};
inline const unsigned char kHab573_15[] = {1, LogOpNo};
inline const char* const kInt573[] = {"L1", "L2", "L3", "L4", "L5", "L6", "L7", "L8"};
inline const EcuacionLogica kEcu573[] = {
    {21, kVal573_0, 1, nullptr, 0, false, 3, kRel573_0, 1, nullptr, 0, nullptr, 0, false},
    {22, kVal573_1, 1, nullptr, 0, false, 3, kRel573_1, 1, nullptr, 0, nullptr, 0, false},
    {23, kVal573_2, 1, nullptr, 0, false, 3, kRel573_2, 1, nullptr, 0, nullptr, 0, false},
    {24, kVal573_3, 1, nullptr, 0, false, 3, kRel573_3, 1, nullptr, 0, nullptr, 0, false},
    {25, kVal573_4, 1, nullptr, 0, false, 3, kRel573_4, 1, nullptr, 0, nullptr, 0, false},
    {26, kVal573_5, 1, nullptr, 0, false, 3, kRel573_5, 1, nullptr, 0, nullptr, 0, false},
    {27, kVal573_6, 1, nullptr, 0, false, 3, kRel573_6, 1, nullptr, 0, nullptr, 0, false},
    {28, kVal573_7, 1, nullptr, 0, false, 3, kRel573_7, 1, nullptr, 0, nullptr, 0, false},
    {19, kVal573_8, 1, kHab573_8, 2, false, 0, nullptr, 0, nullptr, 0, nullptr, 0, false},
    {18, kVal573_9, 1, kHab573_9, 2, false, 0, nullptr, 0, nullptr, 0, nullptr, 0, false},
    {17, kVal573_10, 1, kHab573_10, 2, false, 0, nullptr, 0, nullptr, 0, nullptr, 0, false},
    {16, kVal573_11, 1, kHab573_11, 2, false, 0, nullptr, 0, nullptr, 0, nullptr, 0, false},
    {15, kVal573_12, 1, kHab573_12, 2, false, 0, nullptr, 0, nullptr, 0, nullptr, 0, false},
    {14, kVal573_13, 1, kHab573_13, 2, false, 0, nullptr, 0, nullptr, 0, nullptr, 0, false},
    {13, kVal573_14, 1, kHab573_14, 2, false, 0, nullptr, 0, nullptr, 0, nullptr, 0, false},
    {12, kVal573_15, 1, kHab573_15, 2, false, 0, nullptr, 0, nullptr, 0, nullptr, 0, false},
};
// 74xx574: 8 x biestable D, salidas de tres estados (patillaje de bus) (patillaje de la hoja SN74HC574)
inline const char* const kNom574[] = {"", "OE", "1D", "2D", "3D", "4D", "5D", "6D", "7D", "8D", "GND", "CLK", "8Q", "7Q", "6Q", "5Q", "4Q", "3Q", "2Q", "1Q", "VCC"};
// internas: 21 F1, 22 F2, 23 F3, 24 F4, 25 F5, 26 F6, 27 F7, 28 F8
inline const unsigned char kVal574_0[] = {2};
inline const unsigned char kRel574_0[] = {11};
inline const unsigned char kVal574_1[] = {3};
inline const unsigned char kRel574_1[] = {11};
inline const unsigned char kVal574_2[] = {4};
inline const unsigned char kRel574_2[] = {11};
inline const unsigned char kVal574_3[] = {5};
inline const unsigned char kRel574_3[] = {11};
inline const unsigned char kVal574_4[] = {6};
inline const unsigned char kRel574_4[] = {11};
inline const unsigned char kVal574_5[] = {7};
inline const unsigned char kRel574_5[] = {11};
inline const unsigned char kVal574_6[] = {8};
inline const unsigned char kRel574_6[] = {11};
inline const unsigned char kVal574_7[] = {9};
inline const unsigned char kRel574_7[] = {11};
inline const unsigned char kVal574_8[] = {21};
inline const unsigned char kHab574_8[] = {1, LogOpNo};
inline const unsigned char kVal574_9[] = {22};
inline const unsigned char kHab574_9[] = {1, LogOpNo};
inline const unsigned char kVal574_10[] = {23};
inline const unsigned char kHab574_10[] = {1, LogOpNo};
inline const unsigned char kVal574_11[] = {24};
inline const unsigned char kHab574_11[] = {1, LogOpNo};
inline const unsigned char kVal574_12[] = {25};
inline const unsigned char kHab574_12[] = {1, LogOpNo};
inline const unsigned char kVal574_13[] = {26};
inline const unsigned char kHab574_13[] = {1, LogOpNo};
inline const unsigned char kVal574_14[] = {27};
inline const unsigned char kHab574_14[] = {1, LogOpNo};
inline const unsigned char kVal574_15[] = {28};
inline const unsigned char kHab574_15[] = {1, LogOpNo};
inline const char* const kInt574[] = {"F1", "F2", "F3", "F4", "F5", "F6", "F7", "F8"};
inline const EcuacionLogica kEcu574[] = {
    {21, kVal574_0, 1, nullptr, 0, false, 1, kRel574_0, 1, nullptr, 0, nullptr, 0, false},
    {22, kVal574_1, 1, nullptr, 0, false, 1, kRel574_1, 1, nullptr, 0, nullptr, 0, false},
    {23, kVal574_2, 1, nullptr, 0, false, 1, kRel574_2, 1, nullptr, 0, nullptr, 0, false},
    {24, kVal574_3, 1, nullptr, 0, false, 1, kRel574_3, 1, nullptr, 0, nullptr, 0, false},
    {25, kVal574_4, 1, nullptr, 0, false, 1, kRel574_4, 1, nullptr, 0, nullptr, 0, false},
    {26, kVal574_5, 1, nullptr, 0, false, 1, kRel574_5, 1, nullptr, 0, nullptr, 0, false},
    {27, kVal574_6, 1, nullptr, 0, false, 1, kRel574_6, 1, nullptr, 0, nullptr, 0, false},
    {28, kVal574_7, 1, nullptr, 0, false, 1, kRel574_7, 1, nullptr, 0, nullptr, 0, false},
    {19, kVal574_8, 1, kHab574_8, 2, false, 0, nullptr, 0, nullptr, 0, nullptr, 0, false},
    {18, kVal574_9, 1, kHab574_9, 2, false, 0, nullptr, 0, nullptr, 0, nullptr, 0, false},
    {17, kVal574_10, 1, kHab574_10, 2, false, 0, nullptr, 0, nullptr, 0, nullptr, 0, false},
    {16, kVal574_11, 1, kHab574_11, 2, false, 0, nullptr, 0, nullptr, 0, nullptr, 0, false},
    {15, kVal574_12, 1, kHab574_12, 2, false, 0, nullptr, 0, nullptr, 0, nullptr, 0, false},
    {14, kVal574_13, 1, kHab574_13, 2, false, 0, nullptr, 0, nullptr, 0, nullptr, 0, false},
    {13, kVal574_14, 1, kHab574_14, 2, false, 0, nullptr, 0, nullptr, 0, nullptr, 0, false},
    {12, kVal574_15, 1, kHab574_15, 2, false, 0, nullptr, 0, nullptr, 0, nullptr, 0, false},
};
// 74xx595: Registro de desplazamiento de 8 bits con registro de salida de tres estados (patillaje de la hoja SN74HC595)
inline const char* const kNom595[] = {"", "QB", "QC", "QD", "QE", "QF", "QG", "QH", "GND", "QH'", "SRCLR", "SRCLK", "RCLK", "OE", "SER", "QA", "VCC"};
// internas: 17 SR0, 18 SR1, 19 SR2, 20 SR3, 21 SR4, 22 SR5, 23 SR6, 24 SR7, 25 ST0, 26 ST1, 27 ST2, 28 ST3, 29 ST4, 30 ST5, 31 ST6, 32 ST7
inline const unsigned char kVal595_0[] = {14};
inline const unsigned char kRel595_0[] = {11};
inline const unsigned char kBor595_0[] = {10, LogOpNo};
inline const unsigned char kVal595_1[] = {17};
inline const unsigned char kRel595_1[] = {11};
inline const unsigned char kBor595_1[] = {10, LogOpNo};
inline const unsigned char kVal595_2[] = {18};
inline const unsigned char kRel595_2[] = {11};
inline const unsigned char kBor595_2[] = {10, LogOpNo};
inline const unsigned char kVal595_3[] = {19};
inline const unsigned char kRel595_3[] = {11};
inline const unsigned char kBor595_3[] = {10, LogOpNo};
inline const unsigned char kVal595_4[] = {20};
inline const unsigned char kRel595_4[] = {11};
inline const unsigned char kBor595_4[] = {10, LogOpNo};
inline const unsigned char kVal595_5[] = {21};
inline const unsigned char kRel595_5[] = {11};
inline const unsigned char kBor595_5[] = {10, LogOpNo};
inline const unsigned char kVal595_6[] = {22};
inline const unsigned char kRel595_6[] = {11};
inline const unsigned char kBor595_6[] = {10, LogOpNo};
inline const unsigned char kVal595_7[] = {23};
inline const unsigned char kRel595_7[] = {11};
inline const unsigned char kBor595_7[] = {10, LogOpNo};
inline const unsigned char kVal595_8[] = {17};
inline const unsigned char kRel595_8[] = {12};
inline const unsigned char kVal595_9[] = {18};
inline const unsigned char kRel595_9[] = {12};
inline const unsigned char kVal595_10[] = {19};
inline const unsigned char kRel595_10[] = {12};
inline const unsigned char kVal595_11[] = {20};
inline const unsigned char kRel595_11[] = {12};
inline const unsigned char kVal595_12[] = {21};
inline const unsigned char kRel595_12[] = {12};
inline const unsigned char kVal595_13[] = {22};
inline const unsigned char kRel595_13[] = {12};
inline const unsigned char kVal595_14[] = {23};
inline const unsigned char kRel595_14[] = {12};
inline const unsigned char kVal595_15[] = {24};
inline const unsigned char kRel595_15[] = {12};
inline const unsigned char kVal595_16[] = {25};
inline const unsigned char kHab595_16[] = {13, LogOpNo};
inline const unsigned char kVal595_17[] = {26};
inline const unsigned char kHab595_17[] = {13, LogOpNo};
inline const unsigned char kVal595_18[] = {27};
inline const unsigned char kHab595_18[] = {13, LogOpNo};
inline const unsigned char kVal595_19[] = {28};
inline const unsigned char kHab595_19[] = {13, LogOpNo};
inline const unsigned char kVal595_20[] = {29};
inline const unsigned char kHab595_20[] = {13, LogOpNo};
inline const unsigned char kVal595_21[] = {30};
inline const unsigned char kHab595_21[] = {13, LogOpNo};
inline const unsigned char kVal595_22[] = {31};
inline const unsigned char kHab595_22[] = {13, LogOpNo};
inline const unsigned char kVal595_23[] = {32};
inline const unsigned char kHab595_23[] = {13, LogOpNo};
inline const unsigned char kVal595_24[] = {24};
inline const char* const kInt595[] = {"SR0", "SR1", "SR2", "SR3", "SR4", "SR5", "SR6", "SR7", "ST0", "ST1", "ST2", "ST3", "ST4", "ST5", "ST6", "ST7"};
inline const EcuacionLogica kEcu595[] = {
    {17, kVal595_0, 1, nullptr, 0, false, 1, kRel595_0, 1, kBor595_0, 2, nullptr, 0, true},
    {18, kVal595_1, 1, nullptr, 0, false, 1, kRel595_1, 1, kBor595_1, 2, nullptr, 0, true},
    {19, kVal595_2, 1, nullptr, 0, false, 1, kRel595_2, 1, kBor595_2, 2, nullptr, 0, true},
    {20, kVal595_3, 1, nullptr, 0, false, 1, kRel595_3, 1, kBor595_3, 2, nullptr, 0, true},
    {21, kVal595_4, 1, nullptr, 0, false, 1, kRel595_4, 1, kBor595_4, 2, nullptr, 0, true},
    {22, kVal595_5, 1, nullptr, 0, false, 1, kRel595_5, 1, kBor595_5, 2, nullptr, 0, true},
    {23, kVal595_6, 1, nullptr, 0, false, 1, kRel595_6, 1, kBor595_6, 2, nullptr, 0, true},
    {24, kVal595_7, 1, nullptr, 0, false, 1, kRel595_7, 1, kBor595_7, 2, nullptr, 0, true},
    {25, kVal595_8, 1, nullptr, 0, false, 1, kRel595_8, 1, nullptr, 0, nullptr, 0, false},
    {26, kVal595_9, 1, nullptr, 0, false, 1, kRel595_9, 1, nullptr, 0, nullptr, 0, false},
    {27, kVal595_10, 1, nullptr, 0, false, 1, kRel595_10, 1, nullptr, 0, nullptr, 0, false},
    {28, kVal595_11, 1, nullptr, 0, false, 1, kRel595_11, 1, nullptr, 0, nullptr, 0, false},
    {29, kVal595_12, 1, nullptr, 0, false, 1, kRel595_12, 1, nullptr, 0, nullptr, 0, false},
    {30, kVal595_13, 1, nullptr, 0, false, 1, kRel595_13, 1, nullptr, 0, nullptr, 0, false},
    {31, kVal595_14, 1, nullptr, 0, false, 1, kRel595_14, 1, nullptr, 0, nullptr, 0, false},
    {32, kVal595_15, 1, nullptr, 0, false, 1, kRel595_15, 1, nullptr, 0, nullptr, 0, false},
    {15, kVal595_16, 1, kHab595_16, 2, false, 0, nullptr, 0, nullptr, 0, nullptr, 0, false},
    {1, kVal595_17, 1, kHab595_17, 2, false, 0, nullptr, 0, nullptr, 0, nullptr, 0, false},
    {2, kVal595_18, 1, kHab595_18, 2, false, 0, nullptr, 0, nullptr, 0, nullptr, 0, false},
    {3, kVal595_19, 1, kHab595_19, 2, false, 0, nullptr, 0, nullptr, 0, nullptr, 0, false},
    {4, kVal595_20, 1, kHab595_20, 2, false, 0, nullptr, 0, nullptr, 0, nullptr, 0, false},
    {5, kVal595_21, 1, kHab595_21, 2, false, 0, nullptr, 0, nullptr, 0, nullptr, 0, false},
    {6, kVal595_22, 1, kHab595_22, 2, false, 0, nullptr, 0, nullptr, 0, nullptr, 0, false},
    {7, kVal595_23, 1, kHab595_23, 2, false, 0, nullptr, 0, nullptr, 0, nullptr, 0, false},
    {9, kVal595_24, 1, nullptr, 0, false, 0, nullptr, 0, nullptr, 0, nullptr, 0, false},
};
// 74xx161: Contador binario sincrono de 4 bits, borrado asincrono (patillaje de la hoja SN74HC161)
inline const char* const kNom161[] = {"", "CLR", "CLK", "A", "B", "C", "D", "ENP", "GND", "LOAD", "ENT", "QD", "QC", "QB", "QA", "RCO", "VCC"};
// internas: 17 T0, 18 T1, 19 T2, 20 T3, 21 F0, 22 F1, 23 F2, 24 F3
inline const unsigned char kVal161_0[] = {7, 10, LogOpY};
inline const unsigned char kVal161_1[] = {17, 21, LogOpY};
inline const unsigned char kVal161_2[] = {18, 22, LogOpY};
inline const unsigned char kVal161_3[] = {19, 23, LogOpY};
inline const unsigned char kVal161_4[] = {9, LogOpNo, 3, LogOpY, 9, 21, 17, LogOpXo, LogOpY, LogOpO};
inline const unsigned char kRel161_4[] = {2};
inline const unsigned char kBor161_4[] = {1, LogOpNo};
inline const unsigned char kVal161_5[] = {9, LogOpNo, 4, LogOpY, 9, 22, 18, LogOpXo, LogOpY, LogOpO};
inline const unsigned char kRel161_5[] = {2};
inline const unsigned char kBor161_5[] = {1, LogOpNo};
inline const unsigned char kVal161_6[] = {9, LogOpNo, 5, LogOpY, 9, 23, 19, LogOpXo, LogOpY, LogOpO};
inline const unsigned char kRel161_6[] = {2};
inline const unsigned char kBor161_6[] = {1, LogOpNo};
inline const unsigned char kVal161_7[] = {9, LogOpNo, 6, LogOpY, 9, 24, 20, LogOpXo, LogOpY, LogOpO};
inline const unsigned char kRel161_7[] = {2};
inline const unsigned char kBor161_7[] = {1, LogOpNo};
inline const unsigned char kVal161_8[] = {21};
inline const unsigned char kVal161_9[] = {22};
inline const unsigned char kVal161_10[] = {23};
inline const unsigned char kVal161_11[] = {24};
inline const unsigned char kVal161_12[] = {10, 21, LogOpY, 22, LogOpY, 23, LogOpY, 24, LogOpY};
inline const char* const kInt161[] = {"T0", "T1", "T2", "T3", "F0", "F1", "F2", "F3"};
inline const EcuacionLogica kEcu161[] = {
    {17, kVal161_0, 3, nullptr, 0, false, 0, nullptr, 0, nullptr, 0, nullptr, 0, false},
    {18, kVal161_1, 3, nullptr, 0, false, 0, nullptr, 0, nullptr, 0, nullptr, 0, false},
    {19, kVal161_2, 3, nullptr, 0, false, 0, nullptr, 0, nullptr, 0, nullptr, 0, false},
    {20, kVal161_3, 3, nullptr, 0, false, 0, nullptr, 0, nullptr, 0, nullptr, 0, false},
    {21, kVal161_4, 10, nullptr, 0, false, 1, kRel161_4, 1, kBor161_4, 2, nullptr, 0, false},
    {22, kVal161_5, 10, nullptr, 0, false, 1, kRel161_5, 1, kBor161_5, 2, nullptr, 0, false},
    {23, kVal161_6, 10, nullptr, 0, false, 1, kRel161_6, 1, kBor161_6, 2, nullptr, 0, false},
    {24, kVal161_7, 10, nullptr, 0, false, 1, kRel161_7, 1, kBor161_7, 2, nullptr, 0, false},
    {14, kVal161_8, 1, nullptr, 0, false, 0, nullptr, 0, nullptr, 0, nullptr, 0, false},
    {13, kVal161_9, 1, nullptr, 0, false, 0, nullptr, 0, nullptr, 0, nullptr, 0, false},
    {12, kVal161_10, 1, nullptr, 0, false, 0, nullptr, 0, nullptr, 0, nullptr, 0, false},
    {11, kVal161_11, 1, nullptr, 0, false, 0, nullptr, 0, nullptr, 0, nullptr, 0, false},
    {15, kVal161_12, 9, nullptr, 0, false, 0, nullptr, 0, nullptr, 0, nullptr, 0, false},
};
// 74xx163: Contador binario sincrono de 4 bits, borrado sincrono (patillaje de la hoja SN74HC163)
inline const char* const kNom163[] = {"", "CLR", "CLK", "A", "B", "C", "D", "ENP", "GND", "LOAD", "ENT", "QD", "QC", "QB", "QA", "RCO", "VCC"};
// internas: 17 T0, 18 T1, 19 T2, 20 T3, 21 F0, 22 F1, 23 F2, 24 F3
inline const unsigned char kVal163_0[] = {7, 10, LogOpY};
inline const unsigned char kVal163_1[] = {17, 21, LogOpY};
inline const unsigned char kVal163_2[] = {18, 22, LogOpY};
inline const unsigned char kVal163_3[] = {19, 23, LogOpY};
inline const unsigned char kVal163_4[] = {1, 9, LogOpNo, 3, LogOpY, 9, 21, 17, LogOpXo, LogOpY, LogOpO, LogOpY};
inline const unsigned char kRel163_4[] = {2};
inline const unsigned char kVal163_5[] = {1, 9, LogOpNo, 4, LogOpY, 9, 22, 18, LogOpXo, LogOpY, LogOpO, LogOpY};
inline const unsigned char kRel163_5[] = {2};
inline const unsigned char kVal163_6[] = {1, 9, LogOpNo, 5, LogOpY, 9, 23, 19, LogOpXo, LogOpY, LogOpO, LogOpY};
inline const unsigned char kRel163_6[] = {2};
inline const unsigned char kVal163_7[] = {1, 9, LogOpNo, 6, LogOpY, 9, 24, 20, LogOpXo, LogOpY, LogOpO, LogOpY};
inline const unsigned char kRel163_7[] = {2};
inline const unsigned char kVal163_8[] = {21};
inline const unsigned char kVal163_9[] = {22};
inline const unsigned char kVal163_10[] = {23};
inline const unsigned char kVal163_11[] = {24};
inline const unsigned char kVal163_12[] = {10, 21, LogOpY, 22, LogOpY, 23, LogOpY, 24, LogOpY};
inline const char* const kInt163[] = {"T0", "T1", "T2", "T3", "F0", "F1", "F2", "F3"};
inline const EcuacionLogica kEcu163[] = {
    {17, kVal163_0, 3, nullptr, 0, false, 0, nullptr, 0, nullptr, 0, nullptr, 0, false},
    {18, kVal163_1, 3, nullptr, 0, false, 0, nullptr, 0, nullptr, 0, nullptr, 0, false},
    {19, kVal163_2, 3, nullptr, 0, false, 0, nullptr, 0, nullptr, 0, nullptr, 0, false},
    {20, kVal163_3, 3, nullptr, 0, false, 0, nullptr, 0, nullptr, 0, nullptr, 0, false},
    {21, kVal163_4, 12, nullptr, 0, false, 1, kRel163_4, 1, nullptr, 0, nullptr, 0, false},
    {22, kVal163_5, 12, nullptr, 0, false, 1, kRel163_5, 1, nullptr, 0, nullptr, 0, false},
    {23, kVal163_6, 12, nullptr, 0, false, 1, kRel163_6, 1, nullptr, 0, nullptr, 0, false},
    {24, kVal163_7, 12, nullptr, 0, false, 1, kRel163_7, 1, nullptr, 0, nullptr, 0, false},
    {14, kVal163_8, 1, nullptr, 0, false, 0, nullptr, 0, nullptr, 0, nullptr, 0, false},
    {13, kVal163_9, 1, nullptr, 0, false, 0, nullptr, 0, nullptr, 0, nullptr, 0, false},
    {12, kVal163_10, 1, nullptr, 0, false, 0, nullptr, 0, nullptr, 0, nullptr, 0, false},
    {11, kVal163_11, 1, nullptr, 0, false, 0, nullptr, 0, nullptr, 0, nullptr, 0, false},
    {15, kVal163_12, 9, nullptr, 0, false, 0, nullptr, 0, nullptr, 0, nullptr, 0, false},
};
// 74xx393: 2 x contador binario asincrono de 4 bits (patillaje de la hoja SN74HC393)
inline const char* const kNom393[] = {"", "1CLK", "1CLR", "1QA", "1QB", "1QC", "1QD", "GND", "2QD", "2QC", "2QB", "2QA", "2CLR", "2CLK", "VCC"};
// internas: 15 1F0, 16 1F1, 17 1F2, 18 1F3, 19 2F0, 20 2F1, 21 2F2, 22 2F3
inline const unsigned char kVal393_0[] = {15, LogOpNo};
inline const unsigned char kRel393_0[] = {1};
inline const unsigned char kBor393_0[] = {2};
inline const unsigned char kVal393_1[] = {16, LogOpNo};
inline const unsigned char kRel393_1[] = {15};
inline const unsigned char kBor393_1[] = {2};
inline const unsigned char kVal393_2[] = {17, LogOpNo};
inline const unsigned char kRel393_2[] = {16};
inline const unsigned char kBor393_2[] = {2};
inline const unsigned char kVal393_3[] = {18, LogOpNo};
inline const unsigned char kRel393_3[] = {17};
inline const unsigned char kBor393_3[] = {2};
inline const unsigned char kVal393_4[] = {19, LogOpNo};
inline const unsigned char kRel393_4[] = {13};
inline const unsigned char kBor393_4[] = {12};
inline const unsigned char kVal393_5[] = {20, LogOpNo};
inline const unsigned char kRel393_5[] = {19};
inline const unsigned char kBor393_5[] = {12};
inline const unsigned char kVal393_6[] = {21, LogOpNo};
inline const unsigned char kRel393_6[] = {20};
inline const unsigned char kBor393_6[] = {12};
inline const unsigned char kVal393_7[] = {22, LogOpNo};
inline const unsigned char kRel393_7[] = {21};
inline const unsigned char kBor393_7[] = {12};
inline const unsigned char kVal393_8[] = {15};
inline const unsigned char kVal393_9[] = {16};
inline const unsigned char kVal393_10[] = {17};
inline const unsigned char kVal393_11[] = {18};
inline const unsigned char kVal393_12[] = {19};
inline const unsigned char kVal393_13[] = {20};
inline const unsigned char kVal393_14[] = {21};
inline const unsigned char kVal393_15[] = {22};
inline const char* const kInt393[] = {"1F0", "1F1", "1F2", "1F3", "2F0", "2F1", "2F2", "2F3"};
inline const EcuacionLogica kEcu393[] = {
    {15, kVal393_0, 2, nullptr, 0, false, 2, kRel393_0, 1, kBor393_0, 1, nullptr, 0, false},
    {16, kVal393_1, 2, nullptr, 0, false, 2, kRel393_1, 1, kBor393_1, 1, nullptr, 0, false},
    {17, kVal393_2, 2, nullptr, 0, false, 2, kRel393_2, 1, kBor393_2, 1, nullptr, 0, false},
    {18, kVal393_3, 2, nullptr, 0, false, 2, kRel393_3, 1, kBor393_3, 1, nullptr, 0, false},
    {19, kVal393_4, 2, nullptr, 0, false, 2, kRel393_4, 1, kBor393_4, 1, nullptr, 0, false},
    {20, kVal393_5, 2, nullptr, 0, false, 2, kRel393_5, 1, kBor393_5, 1, nullptr, 0, false},
    {21, kVal393_6, 2, nullptr, 0, false, 2, kRel393_6, 1, kBor393_6, 1, nullptr, 0, false},
    {22, kVal393_7, 2, nullptr, 0, false, 2, kRel393_7, 1, kBor393_7, 1, nullptr, 0, false},
    {3, kVal393_8, 1, nullptr, 0, false, 0, nullptr, 0, nullptr, 0, nullptr, 0, false},
    {4, kVal393_9, 1, nullptr, 0, false, 0, nullptr, 0, nullptr, 0, nullptr, 0, false},
    {5, kVal393_10, 1, nullptr, 0, false, 0, nullptr, 0, nullptr, 0, nullptr, 0, false},
    {6, kVal393_11, 1, nullptr, 0, false, 0, nullptr, 0, nullptr, 0, nullptr, 0, false},
    {11, kVal393_12, 1, nullptr, 0, false, 0, nullptr, 0, nullptr, 0, nullptr, 0, false},
    {10, kVal393_13, 1, nullptr, 0, false, 0, nullptr, 0, nullptr, 0, nullptr, 0, false},
    {9, kVal393_14, 1, nullptr, 0, false, 0, nullptr, 0, nullptr, 0, nullptr, 0, false},
    {8, kVal393_15, 1, nullptr, 0, false, 0, nullptr, 0, nullptr, 0, nullptr, 0, false},
};
// 74xx4017: Contador Johnson de decadas con 10 salidas decodificadas (patillaje de la hoja CD74HC4017)
inline const char* const kNom4017[] = {"", "Q5", "Q1", "Q0", "Q2", "Q6", "Q7", "Q3", "GND", "Q8", "Q4", "Q9", "TC", "CE", "CP", "MR", "VCC"};
// internas: 17 J0, 18 J1, 19 J2, 20 J3, 21 J4
inline const unsigned char kVal4017_0[] = {21, LogOpNo};
inline const unsigned char kRel4017_0[] = {14, 13, LogOpNo, LogOpY};
inline const unsigned char kBor4017_0[] = {15};
inline const unsigned char kVal4017_1[] = {17};
inline const unsigned char kRel4017_1[] = {14, 13, LogOpNo, LogOpY};
inline const unsigned char kBor4017_1[] = {15};
inline const unsigned char kVal4017_2[] = {18};
inline const unsigned char kRel4017_2[] = {14, 13, LogOpNo, LogOpY};
inline const unsigned char kBor4017_2[] = {15};
inline const unsigned char kVal4017_3[] = {19};
inline const unsigned char kRel4017_3[] = {14, 13, LogOpNo, LogOpY};
inline const unsigned char kBor4017_3[] = {15};
inline const unsigned char kVal4017_4[] = {20};
inline const unsigned char kRel4017_4[] = {14, 13, LogOpNo, LogOpY};
inline const unsigned char kBor4017_4[] = {15};
inline const unsigned char kVal4017_5[] = {17, LogOpNo, 21, LogOpNo, LogOpY};
inline const unsigned char kVal4017_6[] = {17, 18, LogOpNo, LogOpY};
inline const unsigned char kVal4017_7[] = {18, 19, LogOpNo, LogOpY};
inline const unsigned char kVal4017_8[] = {19, 20, LogOpNo, LogOpY};
inline const unsigned char kVal4017_9[] = {20, 21, LogOpNo, LogOpY};
inline const unsigned char kVal4017_10[] = {17, 21, LogOpY};
inline const unsigned char kVal4017_11[] = {17, LogOpNo, 18, LogOpY};
inline const unsigned char kVal4017_12[] = {18, LogOpNo, 19, LogOpY};
inline const unsigned char kVal4017_13[] = {19, LogOpNo, 20, LogOpY};
inline const unsigned char kVal4017_14[] = {20, LogOpNo, 21, LogOpY};
inline const unsigned char kVal4017_15[] = {21, LogOpNo};
inline const char* const kInt4017[] = {"J0", "J1", "J2", "J3", "J4"};
inline const EcuacionLogica kEcu4017[] = {
    {17, kVal4017_0, 2, nullptr, 0, false, 1, kRel4017_0, 4, kBor4017_0, 1, nullptr, 0, false},
    {18, kVal4017_1, 1, nullptr, 0, false, 1, kRel4017_1, 4, kBor4017_1, 1, nullptr, 0, false},
    {19, kVal4017_2, 1, nullptr, 0, false, 1, kRel4017_2, 4, kBor4017_2, 1, nullptr, 0, false},
    {20, kVal4017_3, 1, nullptr, 0, false, 1, kRel4017_3, 4, kBor4017_3, 1, nullptr, 0, false},
    {21, kVal4017_4, 1, nullptr, 0, false, 1, kRel4017_4, 4, kBor4017_4, 1, nullptr, 0, false},
    {3, kVal4017_5, 5, nullptr, 0, false, 0, nullptr, 0, nullptr, 0, nullptr, 0, false},
    {2, kVal4017_6, 4, nullptr, 0, false, 0, nullptr, 0, nullptr, 0, nullptr, 0, false},
    {4, kVal4017_7, 4, nullptr, 0, false, 0, nullptr, 0, nullptr, 0, nullptr, 0, false},
    {7, kVal4017_8, 4, nullptr, 0, false, 0, nullptr, 0, nullptr, 0, nullptr, 0, false},
    {10, kVal4017_9, 4, nullptr, 0, false, 0, nullptr, 0, nullptr, 0, nullptr, 0, false},
    {1, kVal4017_10, 3, nullptr, 0, false, 0, nullptr, 0, nullptr, 0, nullptr, 0, false},
    {5, kVal4017_11, 4, nullptr, 0, false, 0, nullptr, 0, nullptr, 0, nullptr, 0, false},
    {6, kVal4017_12, 4, nullptr, 0, false, 0, nullptr, 0, nullptr, 0, nullptr, 0, false},
    {9, kVal4017_13, 4, nullptr, 0, false, 0, nullptr, 0, nullptr, 0, nullptr, 0, false},
    {11, kVal4017_14, 4, nullptr, 0, false, 0, nullptr, 0, nullptr, 0, nullptr, 0, false},
    {12, kVal4017_15, 2, nullptr, 0, false, 0, nullptr, 0, nullptr, 0, nullptr, 0, false},
};
// 74xx47: Decodificador BCD a 7 segmentos, salidas abiertas activas a nivel bajo (patillaje de la hoja SN74LS47)
inline const char* const kNom47[] = {"", "B", "C", "LT", "BIRBO", "RBI", "D", "A", "GND", "e", "d", "c", "b", "a", "g", "f", "VCC"};
// internas: 17 M0, 18 M1, 19 M2, 20 M3, 21 M4, 22 M5, 23 M6, 24 M7, 25 M8, 26 M9, 27 M10, 28 M11, 29 M12, 30 M13, 31 M14, 32 M15
inline const unsigned char kVal47_0[] = {6, LogOpNo, 2, LogOpNo, LogOpY, 1, LogOpNo, LogOpY, 7, LogOpNo, LogOpY};
inline const unsigned char kVal47_1[] = {6, LogOpNo, 2, LogOpNo, LogOpY, 1, LogOpNo, LogOpY, 7, LogOpY};
inline const unsigned char kVal47_2[] = {6, LogOpNo, 2, LogOpNo, LogOpY, 1, LogOpY, 7, LogOpNo, LogOpY};
inline const unsigned char kVal47_3[] = {6, LogOpNo, 2, LogOpNo, LogOpY, 1, LogOpY, 7, LogOpY};
inline const unsigned char kVal47_4[] = {6, LogOpNo, 2, LogOpY, 1, LogOpNo, LogOpY, 7, LogOpNo, LogOpY};
inline const unsigned char kVal47_5[] = {6, LogOpNo, 2, LogOpY, 1, LogOpNo, LogOpY, 7, LogOpY};
inline const unsigned char kVal47_6[] = {6, LogOpNo, 2, LogOpY, 1, LogOpY, 7, LogOpNo, LogOpY};
inline const unsigned char kVal47_7[] = {6, LogOpNo, 2, LogOpY, 1, LogOpY, 7, LogOpY};
inline const unsigned char kVal47_8[] = {6, 2, LogOpNo, LogOpY, 1, LogOpNo, LogOpY, 7, LogOpNo, LogOpY};
inline const unsigned char kVal47_9[] = {6, 2, LogOpNo, LogOpY, 1, LogOpNo, LogOpY, 7, LogOpY};
inline const unsigned char kVal47_10[] = {6, 2, LogOpNo, LogOpY, 1, LogOpY, 7, LogOpNo, LogOpY};
inline const unsigned char kVal47_11[] = {6, 2, LogOpNo, LogOpY, 1, LogOpY, 7, LogOpY};
inline const unsigned char kVal47_12[] = {6, 2, LogOpY, 1, LogOpNo, LogOpY, 7, LogOpNo, LogOpY};
inline const unsigned char kVal47_13[] = {6, 2, LogOpY, 1, LogOpNo, LogOpY, 7, LogOpY};
inline const unsigned char kVal47_14[] = {6, 2, LogOpY, 1, LogOpY, 7, LogOpNo, LogOpY};
inline const unsigned char kVal47_15[] = {6, 2, LogOpY, 1, LogOpY, 7, LogOpY};
inline const unsigned char kVal47_16[] = {LogOp0};
inline const unsigned char kHab47_16[] = {3, 5, LogOpNo, LogOpY, 17, LogOpY};
inline const unsigned char kVal47_17[] = {4, 3, LogOpNo, 17, LogOpO, 19, LogOpO, 20, LogOpO, 22, LogOpO, 24, LogOpO, 25, LogOpO, 26, LogOpO, 30, LogOpO, LogOpY, LogOpNo};
inline const unsigned char kVal47_18[] = {4, 3, LogOpNo, 17, LogOpO, 18, LogOpO, 19, LogOpO, 20, LogOpO, 21, LogOpO, 24, LogOpO, 25, LogOpO, 26, LogOpO, 29, LogOpO, LogOpY, LogOpNo};
inline const unsigned char kVal47_19[] = {4, 3, LogOpNo, 17, LogOpO, 18, LogOpO, 20, LogOpO, 21, LogOpO, 22, LogOpO, 23, LogOpO, 24, LogOpO, 25, LogOpO, 26, LogOpO, 28, LogOpO, LogOpY, LogOpNo};
inline const unsigned char kVal47_20[] = {4, 3, LogOpNo, 17, LogOpO, 19, LogOpO, 20, LogOpO, 22, LogOpO, 23, LogOpO, 25, LogOpO, 27, LogOpO, 28, LogOpO, 30, LogOpO, 31, LogOpO, LogOpY, LogOpNo};
inline const unsigned char kVal47_21[] = {4, 3, LogOpNo, 17, LogOpO, 19, LogOpO, 23, LogOpO, 25, LogOpO, 27, LogOpO, 31, LogOpO, LogOpY, LogOpNo};
inline const unsigned char kVal47_22[] = {4, 3, LogOpNo, 17, LogOpO, 21, LogOpO, 22, LogOpO, 23, LogOpO, 25, LogOpO, 26, LogOpO, 29, LogOpO, 30, LogOpO, 31, LogOpO, LogOpY, LogOpNo};
inline const unsigned char kVal47_23[] = {4, 3, LogOpNo, 19, LogOpO, 20, LogOpO, 21, LogOpO, 22, LogOpO, 23, LogOpO, 25, LogOpO, 26, LogOpO, 27, LogOpO, 28, LogOpO, 29, LogOpO, 30, LogOpO, 31, LogOpO, LogOpY, LogOpNo};
inline const char* const kInt47[] = {"M0", "M1", "M2", "M3", "M4", "M5", "M6", "M7", "M8", "M9", "M10", "M11", "M12", "M13", "M14", "M15"};
inline const EcuacionLogica kEcu47[] = {
    {17, kVal47_0, 11, nullptr, 0, false, 0, nullptr, 0, nullptr, 0, nullptr, 0, false},
    {18, kVal47_1, 10, nullptr, 0, false, 0, nullptr, 0, nullptr, 0, nullptr, 0, false},
    {19, kVal47_2, 10, nullptr, 0, false, 0, nullptr, 0, nullptr, 0, nullptr, 0, false},
    {20, kVal47_3, 9, nullptr, 0, false, 0, nullptr, 0, nullptr, 0, nullptr, 0, false},
    {21, kVal47_4, 10, nullptr, 0, false, 0, nullptr, 0, nullptr, 0, nullptr, 0, false},
    {22, kVal47_5, 9, nullptr, 0, false, 0, nullptr, 0, nullptr, 0, nullptr, 0, false},
    {23, kVal47_6, 9, nullptr, 0, false, 0, nullptr, 0, nullptr, 0, nullptr, 0, false},
    {24, kVal47_7, 8, nullptr, 0, false, 0, nullptr, 0, nullptr, 0, nullptr, 0, false},
    {25, kVal47_8, 10, nullptr, 0, false, 0, nullptr, 0, nullptr, 0, nullptr, 0, false},
    {26, kVal47_9, 9, nullptr, 0, false, 0, nullptr, 0, nullptr, 0, nullptr, 0, false},
    {27, kVal47_10, 9, nullptr, 0, false, 0, nullptr, 0, nullptr, 0, nullptr, 0, false},
    {28, kVal47_11, 8, nullptr, 0, false, 0, nullptr, 0, nullptr, 0, nullptr, 0, false},
    {29, kVal47_12, 9, nullptr, 0, false, 0, nullptr, 0, nullptr, 0, nullptr, 0, false},
    {30, kVal47_13, 8, nullptr, 0, false, 0, nullptr, 0, nullptr, 0, nullptr, 0, false},
    {31, kVal47_14, 8, nullptr, 0, false, 0, nullptr, 0, nullptr, 0, nullptr, 0, false},
    {32, kVal47_15, 7, nullptr, 0, false, 0, nullptr, 0, nullptr, 0, nullptr, 0, false},
    {4, kVal47_16, 1, kHab47_16, 6, true, 0, nullptr, 0, nullptr, 0, nullptr, 0, false},
    {13, kVal47_17, 21, nullptr, 0, false, 0, nullptr, 0, nullptr, 0, nullptr, 0, false},
    {12, kVal47_18, 23, nullptr, 0, false, 0, nullptr, 0, nullptr, 0, nullptr, 0, false},
    {11, kVal47_19, 25, nullptr, 0, false, 0, nullptr, 0, nullptr, 0, nullptr, 0, false},
    {10, kVal47_20, 25, nullptr, 0, false, 0, nullptr, 0, nullptr, 0, nullptr, 0, false},
    {9, kVal47_21, 17, nullptr, 0, false, 0, nullptr, 0, nullptr, 0, nullptr, 0, false},
    {15, kVal47_22, 23, nullptr, 0, false, 0, nullptr, 0, nullptr, 0, nullptr, 0, false},
    {14, kVal47_23, 29, nullptr, 0, false, 0, nullptr, 0, nullptr, 0, nullptr, 0, false},
};
inline const SalidaEspLogica kEsp47[] = {{4, false, 3800.0f}, {13, true, 0.0f}, {12, true, 0.0f}, {11, true, 0.0f}, {10, true, 0.0f}, {9, true, 0.0f}, {15, true, 0.0f}, {14, true, 0.0f}};
inline const ElectricaLogica kEle47[] = {{"LS", 13, 20.8f, -1.0f, -1.0f}, {"LS", 12, 20.8f, -1.0f, -1.0f}, {"LS", 11, 20.8f, -1.0f, -1.0f}, {"LS", 10, 20.8f, -1.0f, -1.0f}, {"LS", 9, 20.8f, -1.0f, -1.0f}, {"LS", 15, 20.8f, -1.0f, -1.0f}, {"LS", 14, 20.8f, -1.0f, -1.0f}, {"LS", 4, 156.0f, -1.0f, -1.0f}};
// 74xx247: Decodificador BCD a 7 segmentos, salidas abiertas activas a nivel bajo, 6 y 9 con cola (patillaje de la hoja SN74LS247)
inline const char* const kNom247[] = {"", "B", "C", "LT", "BIRBO", "RBI", "D", "A", "GND", "e", "d", "c", "b", "a", "g", "f", "VCC"};
// internas: 17 M0, 18 M1, 19 M2, 20 M3, 21 M4, 22 M5, 23 M6, 24 M7, 25 M8, 26 M9, 27 M10, 28 M11, 29 M12, 30 M13, 31 M14, 32 M15
inline const unsigned char kVal247_0[] = {6, LogOpNo, 2, LogOpNo, LogOpY, 1, LogOpNo, LogOpY, 7, LogOpNo, LogOpY};
inline const unsigned char kVal247_1[] = {6, LogOpNo, 2, LogOpNo, LogOpY, 1, LogOpNo, LogOpY, 7, LogOpY};
inline const unsigned char kVal247_2[] = {6, LogOpNo, 2, LogOpNo, LogOpY, 1, LogOpY, 7, LogOpNo, LogOpY};
inline const unsigned char kVal247_3[] = {6, LogOpNo, 2, LogOpNo, LogOpY, 1, LogOpY, 7, LogOpY};
inline const unsigned char kVal247_4[] = {6, LogOpNo, 2, LogOpY, 1, LogOpNo, LogOpY, 7, LogOpNo, LogOpY};
inline const unsigned char kVal247_5[] = {6, LogOpNo, 2, LogOpY, 1, LogOpNo, LogOpY, 7, LogOpY};
inline const unsigned char kVal247_6[] = {6, LogOpNo, 2, LogOpY, 1, LogOpY, 7, LogOpNo, LogOpY};
inline const unsigned char kVal247_7[] = {6, LogOpNo, 2, LogOpY, 1, LogOpY, 7, LogOpY};
inline const unsigned char kVal247_8[] = {6, 2, LogOpNo, LogOpY, 1, LogOpNo, LogOpY, 7, LogOpNo, LogOpY};
inline const unsigned char kVal247_9[] = {6, 2, LogOpNo, LogOpY, 1, LogOpNo, LogOpY, 7, LogOpY};
inline const unsigned char kVal247_10[] = {6, 2, LogOpNo, LogOpY, 1, LogOpY, 7, LogOpNo, LogOpY};
inline const unsigned char kVal247_11[] = {6, 2, LogOpNo, LogOpY, 1, LogOpY, 7, LogOpY};
inline const unsigned char kVal247_12[] = {6, 2, LogOpY, 1, LogOpNo, LogOpY, 7, LogOpNo, LogOpY};
inline const unsigned char kVal247_13[] = {6, 2, LogOpY, 1, LogOpNo, LogOpY, 7, LogOpY};
inline const unsigned char kVal247_14[] = {6, 2, LogOpY, 1, LogOpY, 7, LogOpNo, LogOpY};
inline const unsigned char kVal247_15[] = {6, 2, LogOpY, 1, LogOpY, 7, LogOpY};
inline const unsigned char kVal247_16[] = {LogOp0};
inline const unsigned char kHab247_16[] = {3, 5, LogOpNo, LogOpY, 17, LogOpY};
inline const unsigned char kVal247_17[] = {4, 3, LogOpNo, 17, LogOpO, 19, LogOpO, 20, LogOpO, 22, LogOpO, 23, LogOpO, 24, LogOpO, 25, LogOpO, 26, LogOpO, 30, LogOpO, LogOpY, LogOpNo};
inline const unsigned char kVal247_18[] = {4, 3, LogOpNo, 17, LogOpO, 18, LogOpO, 19, LogOpO, 20, LogOpO, 21, LogOpO, 24, LogOpO, 25, LogOpO, 26, LogOpO, 29, LogOpO, LogOpY, LogOpNo};
inline const unsigned char kVal247_19[] = {4, 3, LogOpNo, 17, LogOpO, 18, LogOpO, 20, LogOpO, 21, LogOpO, 22, LogOpO, 23, LogOpO, 24, LogOpO, 25, LogOpO, 26, LogOpO, 28, LogOpO, LogOpY, LogOpNo};
inline const unsigned char kVal247_20[] = {4, 3, LogOpNo, 17, LogOpO, 19, LogOpO, 20, LogOpO, 22, LogOpO, 23, LogOpO, 25, LogOpO, 26, LogOpO, 27, LogOpO, 28, LogOpO, 30, LogOpO, 31, LogOpO, LogOpY, LogOpNo};
inline const unsigned char kVal247_21[] = {4, 3, LogOpNo, 17, LogOpO, 19, LogOpO, 23, LogOpO, 25, LogOpO, 27, LogOpO, 31, LogOpO, LogOpY, LogOpNo};
inline const unsigned char kVal247_22[] = {4, 3, LogOpNo, 17, LogOpO, 21, LogOpO, 22, LogOpO, 23, LogOpO, 25, LogOpO, 26, LogOpO, 29, LogOpO, 30, LogOpO, 31, LogOpO, LogOpY, LogOpNo};
inline const unsigned char kVal247_23[] = {4, 3, LogOpNo, 19, LogOpO, 20, LogOpO, 21, LogOpO, 22, LogOpO, 23, LogOpO, 25, LogOpO, 26, LogOpO, 27, LogOpO, 28, LogOpO, 29, LogOpO, 30, LogOpO, 31, LogOpO, LogOpY, LogOpNo};
inline const char* const kInt247[] = {"M0", "M1", "M2", "M3", "M4", "M5", "M6", "M7", "M8", "M9", "M10", "M11", "M12", "M13", "M14", "M15"};
inline const EcuacionLogica kEcu247[] = {
    {17, kVal247_0, 11, nullptr, 0, false, 0, nullptr, 0, nullptr, 0, nullptr, 0, false},
    {18, kVal247_1, 10, nullptr, 0, false, 0, nullptr, 0, nullptr, 0, nullptr, 0, false},
    {19, kVal247_2, 10, nullptr, 0, false, 0, nullptr, 0, nullptr, 0, nullptr, 0, false},
    {20, kVal247_3, 9, nullptr, 0, false, 0, nullptr, 0, nullptr, 0, nullptr, 0, false},
    {21, kVal247_4, 10, nullptr, 0, false, 0, nullptr, 0, nullptr, 0, nullptr, 0, false},
    {22, kVal247_5, 9, nullptr, 0, false, 0, nullptr, 0, nullptr, 0, nullptr, 0, false},
    {23, kVal247_6, 9, nullptr, 0, false, 0, nullptr, 0, nullptr, 0, nullptr, 0, false},
    {24, kVal247_7, 8, nullptr, 0, false, 0, nullptr, 0, nullptr, 0, nullptr, 0, false},
    {25, kVal247_8, 10, nullptr, 0, false, 0, nullptr, 0, nullptr, 0, nullptr, 0, false},
    {26, kVal247_9, 9, nullptr, 0, false, 0, nullptr, 0, nullptr, 0, nullptr, 0, false},
    {27, kVal247_10, 9, nullptr, 0, false, 0, nullptr, 0, nullptr, 0, nullptr, 0, false},
    {28, kVal247_11, 8, nullptr, 0, false, 0, nullptr, 0, nullptr, 0, nullptr, 0, false},
    {29, kVal247_12, 9, nullptr, 0, false, 0, nullptr, 0, nullptr, 0, nullptr, 0, false},
    {30, kVal247_13, 8, nullptr, 0, false, 0, nullptr, 0, nullptr, 0, nullptr, 0, false},
    {31, kVal247_14, 8, nullptr, 0, false, 0, nullptr, 0, nullptr, 0, nullptr, 0, false},
    {32, kVal247_15, 7, nullptr, 0, false, 0, nullptr, 0, nullptr, 0, nullptr, 0, false},
    {4, kVal247_16, 1, kHab247_16, 6, true, 0, nullptr, 0, nullptr, 0, nullptr, 0, false},
    {13, kVal247_17, 23, nullptr, 0, false, 0, nullptr, 0, nullptr, 0, nullptr, 0, false},
    {12, kVal247_18, 23, nullptr, 0, false, 0, nullptr, 0, nullptr, 0, nullptr, 0, false},
    {11, kVal247_19, 25, nullptr, 0, false, 0, nullptr, 0, nullptr, 0, nullptr, 0, false},
    {10, kVal247_20, 27, nullptr, 0, false, 0, nullptr, 0, nullptr, 0, nullptr, 0, false},
    {9, kVal247_21, 17, nullptr, 0, false, 0, nullptr, 0, nullptr, 0, nullptr, 0, false},
    {15, kVal247_22, 23, nullptr, 0, false, 0, nullptr, 0, nullptr, 0, nullptr, 0, false},
    {14, kVal247_23, 29, nullptr, 0, false, 0, nullptr, 0, nullptr, 0, nullptr, 0, false},
};
inline const SalidaEspLogica kEsp247[] = {{4, false, 3800.0f}, {13, true, 0.0f}, {12, true, 0.0f}, {11, true, 0.0f}, {10, true, 0.0f}, {9, true, 0.0f}, {15, true, 0.0f}, {14, true, 0.0f}};
inline const ElectricaLogica kEle247[] = {{"LS", 13, 20.8f, -1.0f, -1.0f}, {"LS", 12, 20.8f, -1.0f, -1.0f}, {"LS", 11, 20.8f, -1.0f, -1.0f}, {"LS", 10, 20.8f, -1.0f, -1.0f}, {"LS", 9, 20.8f, -1.0f, -1.0f}, {"LS", 15, 20.8f, -1.0f, -1.0f}, {"LS", 14, 20.8f, -1.0f, -1.0f}, {"LS", 4, 156.0f, -1.0f, -1.0f}};
// 74xx48: Decodificador BCD a 7 segmentos, salidas activas a nivel alto con pull-up (patillaje de la hoja SN74LS47)
inline const char* const kNom48[] = {"", "B", "C", "LT", "BIRBO", "RBI", "D", "A", "GND", "e", "d", "c", "b", "a", "g", "f", "VCC"};
// internas: 17 M0, 18 M1, 19 M2, 20 M3, 21 M4, 22 M5, 23 M6, 24 M7, 25 M8, 26 M9, 27 M10, 28 M11, 29 M12, 30 M13, 31 M14, 32 M15
inline const unsigned char kVal48_0[] = {6, LogOpNo, 2, LogOpNo, LogOpY, 1, LogOpNo, LogOpY, 7, LogOpNo, LogOpY};
inline const unsigned char kVal48_1[] = {6, LogOpNo, 2, LogOpNo, LogOpY, 1, LogOpNo, LogOpY, 7, LogOpY};
inline const unsigned char kVal48_2[] = {6, LogOpNo, 2, LogOpNo, LogOpY, 1, LogOpY, 7, LogOpNo, LogOpY};
inline const unsigned char kVal48_3[] = {6, LogOpNo, 2, LogOpNo, LogOpY, 1, LogOpY, 7, LogOpY};
inline const unsigned char kVal48_4[] = {6, LogOpNo, 2, LogOpY, 1, LogOpNo, LogOpY, 7, LogOpNo, LogOpY};
inline const unsigned char kVal48_5[] = {6, LogOpNo, 2, LogOpY, 1, LogOpNo, LogOpY, 7, LogOpY};
inline const unsigned char kVal48_6[] = {6, LogOpNo, 2, LogOpY, 1, LogOpY, 7, LogOpNo, LogOpY};
inline const unsigned char kVal48_7[] = {6, LogOpNo, 2, LogOpY, 1, LogOpY, 7, LogOpY};
inline const unsigned char kVal48_8[] = {6, 2, LogOpNo, LogOpY, 1, LogOpNo, LogOpY, 7, LogOpNo, LogOpY};
inline const unsigned char kVal48_9[] = {6, 2, LogOpNo, LogOpY, 1, LogOpNo, LogOpY, 7, LogOpY};
inline const unsigned char kVal48_10[] = {6, 2, LogOpNo, LogOpY, 1, LogOpY, 7, LogOpNo, LogOpY};
inline const unsigned char kVal48_11[] = {6, 2, LogOpNo, LogOpY, 1, LogOpY, 7, LogOpY};
inline const unsigned char kVal48_12[] = {6, 2, LogOpY, 1, LogOpNo, LogOpY, 7, LogOpNo, LogOpY};
inline const unsigned char kVal48_13[] = {6, 2, LogOpY, 1, LogOpNo, LogOpY, 7, LogOpY};
inline const unsigned char kVal48_14[] = {6, 2, LogOpY, 1, LogOpY, 7, LogOpNo, LogOpY};
inline const unsigned char kVal48_15[] = {6, 2, LogOpY, 1, LogOpY, 7, LogOpY};
inline const unsigned char kVal48_16[] = {LogOp0};
inline const unsigned char kHab48_16[] = {3, 5, LogOpNo, LogOpY, 17, LogOpY};
inline const unsigned char kVal48_17[] = {4, 3, LogOpNo, 17, LogOpO, 19, LogOpO, 20, LogOpO, 22, LogOpO, 24, LogOpO, 25, LogOpO, 26, LogOpO, 30, LogOpO, LogOpY};
inline const unsigned char kVal48_18[] = {4, 3, LogOpNo, 17, LogOpO, 18, LogOpO, 19, LogOpO, 20, LogOpO, 21, LogOpO, 24, LogOpO, 25, LogOpO, 26, LogOpO, 29, LogOpO, LogOpY};
inline const unsigned char kVal48_19[] = {4, 3, LogOpNo, 17, LogOpO, 18, LogOpO, 20, LogOpO, 21, LogOpO, 22, LogOpO, 23, LogOpO, 24, LogOpO, 25, LogOpO, 26, LogOpO, 28, LogOpO, LogOpY};
inline const unsigned char kVal48_20[] = {4, 3, LogOpNo, 17, LogOpO, 19, LogOpO, 20, LogOpO, 22, LogOpO, 23, LogOpO, 25, LogOpO, 27, LogOpO, 28, LogOpO, 30, LogOpO, 31, LogOpO, LogOpY};
inline const unsigned char kVal48_21[] = {4, 3, LogOpNo, 17, LogOpO, 19, LogOpO, 23, LogOpO, 25, LogOpO, 27, LogOpO, 31, LogOpO, LogOpY};
inline const unsigned char kVal48_22[] = {4, 3, LogOpNo, 17, LogOpO, 21, LogOpO, 22, LogOpO, 23, LogOpO, 25, LogOpO, 26, LogOpO, 29, LogOpO, 30, LogOpO, 31, LogOpO, LogOpY};
inline const unsigned char kVal48_23[] = {4, 3, LogOpNo, 19, LogOpO, 20, LogOpO, 21, LogOpO, 22, LogOpO, 23, LogOpO, 25, LogOpO, 26, LogOpO, 27, LogOpO, 28, LogOpO, 29, LogOpO, 30, LogOpO, 31, LogOpO, LogOpY};
inline const char* const kInt48[] = {"M0", "M1", "M2", "M3", "M4", "M5", "M6", "M7", "M8", "M9", "M10", "M11", "M12", "M13", "M14", "M15"};
inline const EcuacionLogica kEcu48[] = {
    {17, kVal48_0, 11, nullptr, 0, false, 0, nullptr, 0, nullptr, 0, nullptr, 0, false},
    {18, kVal48_1, 10, nullptr, 0, false, 0, nullptr, 0, nullptr, 0, nullptr, 0, false},
    {19, kVal48_2, 10, nullptr, 0, false, 0, nullptr, 0, nullptr, 0, nullptr, 0, false},
    {20, kVal48_3, 9, nullptr, 0, false, 0, nullptr, 0, nullptr, 0, nullptr, 0, false},
    {21, kVal48_4, 10, nullptr, 0, false, 0, nullptr, 0, nullptr, 0, nullptr, 0, false},
    {22, kVal48_5, 9, nullptr, 0, false, 0, nullptr, 0, nullptr, 0, nullptr, 0, false},
    {23, kVal48_6, 9, nullptr, 0, false, 0, nullptr, 0, nullptr, 0, nullptr, 0, false},
    {24, kVal48_7, 8, nullptr, 0, false, 0, nullptr, 0, nullptr, 0, nullptr, 0, false},
    {25, kVal48_8, 10, nullptr, 0, false, 0, nullptr, 0, nullptr, 0, nullptr, 0, false},
    {26, kVal48_9, 9, nullptr, 0, false, 0, nullptr, 0, nullptr, 0, nullptr, 0, false},
    {27, kVal48_10, 9, nullptr, 0, false, 0, nullptr, 0, nullptr, 0, nullptr, 0, false},
    {28, kVal48_11, 8, nullptr, 0, false, 0, nullptr, 0, nullptr, 0, nullptr, 0, false},
    {29, kVal48_12, 9, nullptr, 0, false, 0, nullptr, 0, nullptr, 0, nullptr, 0, false},
    {30, kVal48_13, 8, nullptr, 0, false, 0, nullptr, 0, nullptr, 0, nullptr, 0, false},
    {31, kVal48_14, 8, nullptr, 0, false, 0, nullptr, 0, nullptr, 0, nullptr, 0, false},
    {32, kVal48_15, 7, nullptr, 0, false, 0, nullptr, 0, nullptr, 0, nullptr, 0, false},
    {4, kVal48_16, 1, kHab48_16, 6, true, 0, nullptr, 0, nullptr, 0, nullptr, 0, false},
    {13, kVal48_17, 20, nullptr, 0, false, 0, nullptr, 0, nullptr, 0, nullptr, 0, false},
    {12, kVal48_18, 22, nullptr, 0, false, 0, nullptr, 0, nullptr, 0, nullptr, 0, false},
    {11, kVal48_19, 24, nullptr, 0, false, 0, nullptr, 0, nullptr, 0, nullptr, 0, false},
    {10, kVal48_20, 24, nullptr, 0, false, 0, nullptr, 0, nullptr, 0, nullptr, 0, false},
    {9, kVal48_21, 16, nullptr, 0, false, 0, nullptr, 0, nullptr, 0, nullptr, 0, false},
    {15, kVal48_22, 22, nullptr, 0, false, 0, nullptr, 0, nullptr, 0, nullptr, 0, false},
    {14, kVal48_23, 28, nullptr, 0, false, 0, nullptr, 0, nullptr, 0, nullptr, 0, false},
};
inline const SalidaEspLogica kEsp48[] = {{4, false, 3800.0f}, {13, true, 3190.0f}, {12, true, 3190.0f}, {11, true, 3190.0f}, {10, true, 3190.0f}, {9, true, 3190.0f}, {15, true, 3190.0f}, {14, true, 3190.0f}};
inline const ElectricaLogica kEle48[] = {{"LS", 13, 83.3f, -1.0f, -1.0f}, {"LS", 12, 83.3f, -1.0f, -1.0f}, {"LS", 11, 83.3f, -1.0f, -1.0f}, {"LS", 10, 83.3f, -1.0f, -1.0f}, {"LS", 9, 83.3f, -1.0f, -1.0f}, {"LS", 15, 83.3f, -1.0f, -1.0f}, {"LS", 14, 83.3f, -1.0f, -1.0f}, {"LS", 4, 156.0f, -1.0f, -1.0f}};
// 74xx248: Decodificador BCD a 7 segmentos, salidas activas a nivel alto con pull-up, 6 y 9 con cola (patillaje de la hoja SN74LS247)
inline const char* const kNom248[] = {"", "B", "C", "LT", "BIRBO", "RBI", "D", "A", "GND", "e", "d", "c", "b", "a", "g", "f", "VCC"};
// internas: 17 M0, 18 M1, 19 M2, 20 M3, 21 M4, 22 M5, 23 M6, 24 M7, 25 M8, 26 M9, 27 M10, 28 M11, 29 M12, 30 M13, 31 M14, 32 M15
inline const unsigned char kVal248_0[] = {6, LogOpNo, 2, LogOpNo, LogOpY, 1, LogOpNo, LogOpY, 7, LogOpNo, LogOpY};
inline const unsigned char kVal248_1[] = {6, LogOpNo, 2, LogOpNo, LogOpY, 1, LogOpNo, LogOpY, 7, LogOpY};
inline const unsigned char kVal248_2[] = {6, LogOpNo, 2, LogOpNo, LogOpY, 1, LogOpY, 7, LogOpNo, LogOpY};
inline const unsigned char kVal248_3[] = {6, LogOpNo, 2, LogOpNo, LogOpY, 1, LogOpY, 7, LogOpY};
inline const unsigned char kVal248_4[] = {6, LogOpNo, 2, LogOpY, 1, LogOpNo, LogOpY, 7, LogOpNo, LogOpY};
inline const unsigned char kVal248_5[] = {6, LogOpNo, 2, LogOpY, 1, LogOpNo, LogOpY, 7, LogOpY};
inline const unsigned char kVal248_6[] = {6, LogOpNo, 2, LogOpY, 1, LogOpY, 7, LogOpNo, LogOpY};
inline const unsigned char kVal248_7[] = {6, LogOpNo, 2, LogOpY, 1, LogOpY, 7, LogOpY};
inline const unsigned char kVal248_8[] = {6, 2, LogOpNo, LogOpY, 1, LogOpNo, LogOpY, 7, LogOpNo, LogOpY};
inline const unsigned char kVal248_9[] = {6, 2, LogOpNo, LogOpY, 1, LogOpNo, LogOpY, 7, LogOpY};
inline const unsigned char kVal248_10[] = {6, 2, LogOpNo, LogOpY, 1, LogOpY, 7, LogOpNo, LogOpY};
inline const unsigned char kVal248_11[] = {6, 2, LogOpNo, LogOpY, 1, LogOpY, 7, LogOpY};
inline const unsigned char kVal248_12[] = {6, 2, LogOpY, 1, LogOpNo, LogOpY, 7, LogOpNo, LogOpY};
inline const unsigned char kVal248_13[] = {6, 2, LogOpY, 1, LogOpNo, LogOpY, 7, LogOpY};
inline const unsigned char kVal248_14[] = {6, 2, LogOpY, 1, LogOpY, 7, LogOpNo, LogOpY};
inline const unsigned char kVal248_15[] = {6, 2, LogOpY, 1, LogOpY, 7, LogOpY};
inline const unsigned char kVal248_16[] = {LogOp0};
inline const unsigned char kHab248_16[] = {3, 5, LogOpNo, LogOpY, 17, LogOpY};
inline const unsigned char kVal248_17[] = {4, 3, LogOpNo, 17, LogOpO, 19, LogOpO, 20, LogOpO, 22, LogOpO, 23, LogOpO, 24, LogOpO, 25, LogOpO, 26, LogOpO, 30, LogOpO, LogOpY};
inline const unsigned char kVal248_18[] = {4, 3, LogOpNo, 17, LogOpO, 18, LogOpO, 19, LogOpO, 20, LogOpO, 21, LogOpO, 24, LogOpO, 25, LogOpO, 26, LogOpO, 29, LogOpO, LogOpY};
inline const unsigned char kVal248_19[] = {4, 3, LogOpNo, 17, LogOpO, 18, LogOpO, 20, LogOpO, 21, LogOpO, 22, LogOpO, 23, LogOpO, 24, LogOpO, 25, LogOpO, 26, LogOpO, 28, LogOpO, LogOpY};
inline const unsigned char kVal248_20[] = {4, 3, LogOpNo, 17, LogOpO, 19, LogOpO, 20, LogOpO, 22, LogOpO, 23, LogOpO, 25, LogOpO, 26, LogOpO, 27, LogOpO, 28, LogOpO, 30, LogOpO, 31, LogOpO, LogOpY};
inline const unsigned char kVal248_21[] = {4, 3, LogOpNo, 17, LogOpO, 19, LogOpO, 23, LogOpO, 25, LogOpO, 27, LogOpO, 31, LogOpO, LogOpY};
inline const unsigned char kVal248_22[] = {4, 3, LogOpNo, 17, LogOpO, 21, LogOpO, 22, LogOpO, 23, LogOpO, 25, LogOpO, 26, LogOpO, 29, LogOpO, 30, LogOpO, 31, LogOpO, LogOpY};
inline const unsigned char kVal248_23[] = {4, 3, LogOpNo, 19, LogOpO, 20, LogOpO, 21, LogOpO, 22, LogOpO, 23, LogOpO, 25, LogOpO, 26, LogOpO, 27, LogOpO, 28, LogOpO, 29, LogOpO, 30, LogOpO, 31, LogOpO, LogOpY};
inline const char* const kInt248[] = {"M0", "M1", "M2", "M3", "M4", "M5", "M6", "M7", "M8", "M9", "M10", "M11", "M12", "M13", "M14", "M15"};
inline const EcuacionLogica kEcu248[] = {
    {17, kVal248_0, 11, nullptr, 0, false, 0, nullptr, 0, nullptr, 0, nullptr, 0, false},
    {18, kVal248_1, 10, nullptr, 0, false, 0, nullptr, 0, nullptr, 0, nullptr, 0, false},
    {19, kVal248_2, 10, nullptr, 0, false, 0, nullptr, 0, nullptr, 0, nullptr, 0, false},
    {20, kVal248_3, 9, nullptr, 0, false, 0, nullptr, 0, nullptr, 0, nullptr, 0, false},
    {21, kVal248_4, 10, nullptr, 0, false, 0, nullptr, 0, nullptr, 0, nullptr, 0, false},
    {22, kVal248_5, 9, nullptr, 0, false, 0, nullptr, 0, nullptr, 0, nullptr, 0, false},
    {23, kVal248_6, 9, nullptr, 0, false, 0, nullptr, 0, nullptr, 0, nullptr, 0, false},
    {24, kVal248_7, 8, nullptr, 0, false, 0, nullptr, 0, nullptr, 0, nullptr, 0, false},
    {25, kVal248_8, 10, nullptr, 0, false, 0, nullptr, 0, nullptr, 0, nullptr, 0, false},
    {26, kVal248_9, 9, nullptr, 0, false, 0, nullptr, 0, nullptr, 0, nullptr, 0, false},
    {27, kVal248_10, 9, nullptr, 0, false, 0, nullptr, 0, nullptr, 0, nullptr, 0, false},
    {28, kVal248_11, 8, nullptr, 0, false, 0, nullptr, 0, nullptr, 0, nullptr, 0, false},
    {29, kVal248_12, 9, nullptr, 0, false, 0, nullptr, 0, nullptr, 0, nullptr, 0, false},
    {30, kVal248_13, 8, nullptr, 0, false, 0, nullptr, 0, nullptr, 0, nullptr, 0, false},
    {31, kVal248_14, 8, nullptr, 0, false, 0, nullptr, 0, nullptr, 0, nullptr, 0, false},
    {32, kVal248_15, 7, nullptr, 0, false, 0, nullptr, 0, nullptr, 0, nullptr, 0, false},
    {4, kVal248_16, 1, kHab248_16, 6, true, 0, nullptr, 0, nullptr, 0, nullptr, 0, false},
    {13, kVal248_17, 22, nullptr, 0, false, 0, nullptr, 0, nullptr, 0, nullptr, 0, false},
    {12, kVal248_18, 22, nullptr, 0, false, 0, nullptr, 0, nullptr, 0, nullptr, 0, false},
    {11, kVal248_19, 24, nullptr, 0, false, 0, nullptr, 0, nullptr, 0, nullptr, 0, false},
    {10, kVal248_20, 26, nullptr, 0, false, 0, nullptr, 0, nullptr, 0, nullptr, 0, false},
    {9, kVal248_21, 16, nullptr, 0, false, 0, nullptr, 0, nullptr, 0, nullptr, 0, false},
    {15, kVal248_22, 22, nullptr, 0, false, 0, nullptr, 0, nullptr, 0, nullptr, 0, false},
    {14, kVal248_23, 28, nullptr, 0, false, 0, nullptr, 0, nullptr, 0, nullptr, 0, false},
};
inline const SalidaEspLogica kEsp248[] = {{4, false, 3800.0f}, {13, true, 3190.0f}, {12, true, 3190.0f}, {11, true, 3190.0f}, {10, true, 3190.0f}, {9, true, 3190.0f}, {15, true, 3190.0f}, {14, true, 3190.0f}};
inline const ElectricaLogica kEle248[] = {{"LS", 13, 83.3f, -1.0f, -1.0f}, {"LS", 12, 83.3f, -1.0f, -1.0f}, {"LS", 11, 83.3f, -1.0f, -1.0f}, {"LS", 10, 83.3f, -1.0f, -1.0f}, {"LS", 9, 83.3f, -1.0f, -1.0f}, {"LS", 15, 83.3f, -1.0f, -1.0f}, {"LS", 14, 83.3f, -1.0f, -1.0f}, {"LS", 4, 156.0f, -1.0f, -1.0f}};
// 74xx49: Decodificador BCD a 7 segmentos, salidas abiertas activas a nivel alto (patillaje de la hoja SN74LS47)
inline const char* const kNom49[] = {"", "B", "C", "BI", "D", "A", "e", "GND", "d", "c", "b", "a", "g", "f", "VCC"};
// internas: 15 M0, 16 M1, 17 M2, 18 M3, 19 M4, 20 M5, 21 M6, 22 M7, 23 M8, 24 M9, 25 M10, 26 M11, 27 M12, 28 M13, 29 M14, 30 M15
inline const unsigned char kVal49_0[] = {4, LogOpNo, 2, LogOpNo, LogOpY, 1, LogOpNo, LogOpY, 5, LogOpNo, LogOpY};
inline const unsigned char kVal49_1[] = {4, LogOpNo, 2, LogOpNo, LogOpY, 1, LogOpNo, LogOpY, 5, LogOpY};
inline const unsigned char kVal49_2[] = {4, LogOpNo, 2, LogOpNo, LogOpY, 1, LogOpY, 5, LogOpNo, LogOpY};
inline const unsigned char kVal49_3[] = {4, LogOpNo, 2, LogOpNo, LogOpY, 1, LogOpY, 5, LogOpY};
inline const unsigned char kVal49_4[] = {4, LogOpNo, 2, LogOpY, 1, LogOpNo, LogOpY, 5, LogOpNo, LogOpY};
inline const unsigned char kVal49_5[] = {4, LogOpNo, 2, LogOpY, 1, LogOpNo, LogOpY, 5, LogOpY};
inline const unsigned char kVal49_6[] = {4, LogOpNo, 2, LogOpY, 1, LogOpY, 5, LogOpNo, LogOpY};
inline const unsigned char kVal49_7[] = {4, LogOpNo, 2, LogOpY, 1, LogOpY, 5, LogOpY};
inline const unsigned char kVal49_8[] = {4, 2, LogOpNo, LogOpY, 1, LogOpNo, LogOpY, 5, LogOpNo, LogOpY};
inline const unsigned char kVal49_9[] = {4, 2, LogOpNo, LogOpY, 1, LogOpNo, LogOpY, 5, LogOpY};
inline const unsigned char kVal49_10[] = {4, 2, LogOpNo, LogOpY, 1, LogOpY, 5, LogOpNo, LogOpY};
inline const unsigned char kVal49_11[] = {4, 2, LogOpNo, LogOpY, 1, LogOpY, 5, LogOpY};
inline const unsigned char kVal49_12[] = {4, 2, LogOpY, 1, LogOpNo, LogOpY, 5, LogOpNo, LogOpY};
inline const unsigned char kVal49_13[] = {4, 2, LogOpY, 1, LogOpNo, LogOpY, 5, LogOpY};
inline const unsigned char kVal49_14[] = {4, 2, LogOpY, 1, LogOpY, 5, LogOpNo, LogOpY};
inline const unsigned char kVal49_15[] = {4, 2, LogOpY, 1, LogOpY, 5, LogOpY};
inline const unsigned char kVal49_16[] = {3, 15, 17, LogOpO, 18, LogOpO, 20, LogOpO, 22, LogOpO, 23, LogOpO, 24, LogOpO, 28, LogOpO, LogOpY};
inline const unsigned char kVal49_17[] = {3, 15, 16, LogOpO, 17, LogOpO, 18, LogOpO, 19, LogOpO, 22, LogOpO, 23, LogOpO, 24, LogOpO, 27, LogOpO, LogOpY};
inline const unsigned char kVal49_18[] = {3, 15, 16, LogOpO, 18, LogOpO, 19, LogOpO, 20, LogOpO, 21, LogOpO, 22, LogOpO, 23, LogOpO, 24, LogOpO, 26, LogOpO, LogOpY};
inline const unsigned char kVal49_19[] = {3, 15, 17, LogOpO, 18, LogOpO, 20, LogOpO, 21, LogOpO, 23, LogOpO, 25, LogOpO, 26, LogOpO, 28, LogOpO, 29, LogOpO, LogOpY};
inline const unsigned char kVal49_20[] = {3, 15, 17, LogOpO, 21, LogOpO, 23, LogOpO, 25, LogOpO, 29, LogOpO, LogOpY};
inline const unsigned char kVal49_21[] = {3, 15, 19, LogOpO, 20, LogOpO, 21, LogOpO, 23, LogOpO, 24, LogOpO, 27, LogOpO, 28, LogOpO, 29, LogOpO, LogOpY};
inline const unsigned char kVal49_22[] = {3, 17, 18, LogOpO, 19, LogOpO, 20, LogOpO, 21, LogOpO, 23, LogOpO, 24, LogOpO, 25, LogOpO, 26, LogOpO, 27, LogOpO, 28, LogOpO, 29, LogOpO, LogOpY};
inline const char* const kInt49[] = {"M0", "M1", "M2", "M3", "M4", "M5", "M6", "M7", "M8", "M9", "M10", "M11", "M12", "M13", "M14", "M15"};
inline const EcuacionLogica kEcu49[] = {
    {15, kVal49_0, 11, nullptr, 0, false, 0, nullptr, 0, nullptr, 0, nullptr, 0, false},
    {16, kVal49_1, 10, nullptr, 0, false, 0, nullptr, 0, nullptr, 0, nullptr, 0, false},
    {17, kVal49_2, 10, nullptr, 0, false, 0, nullptr, 0, nullptr, 0, nullptr, 0, false},
    {18, kVal49_3, 9, nullptr, 0, false, 0, nullptr, 0, nullptr, 0, nullptr, 0, false},
    {19, kVal49_4, 10, nullptr, 0, false, 0, nullptr, 0, nullptr, 0, nullptr, 0, false},
    {20, kVal49_5, 9, nullptr, 0, false, 0, nullptr, 0, nullptr, 0, nullptr, 0, false},
    {21, kVal49_6, 9, nullptr, 0, false, 0, nullptr, 0, nullptr, 0, nullptr, 0, false},
    {22, kVal49_7, 8, nullptr, 0, false, 0, nullptr, 0, nullptr, 0, nullptr, 0, false},
    {23, kVal49_8, 10, nullptr, 0, false, 0, nullptr, 0, nullptr, 0, nullptr, 0, false},
    {24, kVal49_9, 9, nullptr, 0, false, 0, nullptr, 0, nullptr, 0, nullptr, 0, false},
    {25, kVal49_10, 9, nullptr, 0, false, 0, nullptr, 0, nullptr, 0, nullptr, 0, false},
    {26, kVal49_11, 8, nullptr, 0, false, 0, nullptr, 0, nullptr, 0, nullptr, 0, false},
    {27, kVal49_12, 9, nullptr, 0, false, 0, nullptr, 0, nullptr, 0, nullptr, 0, false},
    {28, kVal49_13, 8, nullptr, 0, false, 0, nullptr, 0, nullptr, 0, nullptr, 0, false},
    {29, kVal49_14, 8, nullptr, 0, false, 0, nullptr, 0, nullptr, 0, nullptr, 0, false},
    {30, kVal49_15, 7, nullptr, 0, false, 0, nullptr, 0, nullptr, 0, nullptr, 0, false},
    {11, kVal49_16, 17, nullptr, 0, false, 0, nullptr, 0, nullptr, 0, nullptr, 0, false},
    {10, kVal49_17, 19, nullptr, 0, false, 0, nullptr, 0, nullptr, 0, nullptr, 0, false},
    {9, kVal49_18, 21, nullptr, 0, false, 0, nullptr, 0, nullptr, 0, nullptr, 0, false},
    {8, kVal49_19, 21, nullptr, 0, false, 0, nullptr, 0, nullptr, 0, nullptr, 0, false},
    {6, kVal49_20, 13, nullptr, 0, false, 0, nullptr, 0, nullptr, 0, nullptr, 0, false},
    {13, kVal49_21, 19, nullptr, 0, false, 0, nullptr, 0, nullptr, 0, nullptr, 0, false},
    {12, kVal49_22, 25, nullptr, 0, false, 0, nullptr, 0, nullptr, 0, nullptr, 0, false},
};
inline const SalidaEspLogica kEsp49[] = {{11, true, 0.0f}, {10, true, 0.0f}, {9, true, 0.0f}, {8, true, 0.0f}, {6, true, 0.0f}, {13, true, 0.0f}, {12, true, 0.0f}};
inline const ElectricaLogica kEle49[] = {{"LS", 11, 62.5f, -1.0f, -1.0f}, {"LS", 10, 62.5f, -1.0f, -1.0f}, {"LS", 9, 62.5f, -1.0f, -1.0f}, {"LS", 8, 62.5f, -1.0f, -1.0f}, {"LS", 6, 62.5f, -1.0f, -1.0f}, {"LS", 13, 62.5f, -1.0f, -1.0f}, {"LS", 12, 62.5f, -1.0f, -1.0f}};
// 74xx4511: Cerrojo y decodificador BCD a 7 segmentos, salidas activas a nivel alto (patillaje de la hoja CD74HC4511)
inline const char* const kNom4511[] = {"", "D1", "D2", "LT", "BL", "LE", "D3", "D0", "GND", "e", "d", "c", "b", "a", "g", "f", "VCC"};
// internas: 17 L0, 18 L1, 19 L2, 20 L3, 21 M0, 22 M1, 23 M2, 24 M3, 25 M4, 26 M5, 27 M6, 28 M7, 29 M8, 30 M9, 31 M10, 32 M11, 33 M12, 34 M13, 35 M14, 36 M15
inline const unsigned char kVal4511_0[] = {7};
inline const unsigned char kRel4511_0[] = {5, LogOpNo};
inline const unsigned char kVal4511_1[] = {1};
inline const unsigned char kRel4511_1[] = {5, LogOpNo};
inline const unsigned char kVal4511_2[] = {2};
inline const unsigned char kRel4511_2[] = {5, LogOpNo};
inline const unsigned char kVal4511_3[] = {6};
inline const unsigned char kRel4511_3[] = {5, LogOpNo};
inline const unsigned char kVal4511_4[] = {20, LogOpNo, 19, LogOpNo, LogOpY, 18, LogOpNo, LogOpY, 17, LogOpNo, LogOpY};
inline const unsigned char kVal4511_5[] = {20, LogOpNo, 19, LogOpNo, LogOpY, 18, LogOpNo, LogOpY, 17, LogOpY};
inline const unsigned char kVal4511_6[] = {20, LogOpNo, 19, LogOpNo, LogOpY, 18, LogOpY, 17, LogOpNo, LogOpY};
inline const unsigned char kVal4511_7[] = {20, LogOpNo, 19, LogOpNo, LogOpY, 18, LogOpY, 17, LogOpY};
inline const unsigned char kVal4511_8[] = {20, LogOpNo, 19, LogOpY, 18, LogOpNo, LogOpY, 17, LogOpNo, LogOpY};
inline const unsigned char kVal4511_9[] = {20, LogOpNo, 19, LogOpY, 18, LogOpNo, LogOpY, 17, LogOpY};
inline const unsigned char kVal4511_10[] = {20, LogOpNo, 19, LogOpY, 18, LogOpY, 17, LogOpNo, LogOpY};
inline const unsigned char kVal4511_11[] = {20, LogOpNo, 19, LogOpY, 18, LogOpY, 17, LogOpY};
inline const unsigned char kVal4511_12[] = {20, 19, LogOpNo, LogOpY, 18, LogOpNo, LogOpY, 17, LogOpNo, LogOpY};
inline const unsigned char kVal4511_13[] = {20, 19, LogOpNo, LogOpY, 18, LogOpNo, LogOpY, 17, LogOpY};
inline const unsigned char kVal4511_14[] = {20, 19, LogOpNo, LogOpY, 18, LogOpY, 17, LogOpNo, LogOpY};
inline const unsigned char kVal4511_15[] = {20, 19, LogOpNo, LogOpY, 18, LogOpY, 17, LogOpY};
inline const unsigned char kVal4511_16[] = {20, 19, LogOpY, 18, LogOpNo, LogOpY, 17, LogOpNo, LogOpY};
inline const unsigned char kVal4511_17[] = {20, 19, LogOpY, 18, LogOpNo, LogOpY, 17, LogOpY};
inline const unsigned char kVal4511_18[] = {20, 19, LogOpY, 18, LogOpY, 17, LogOpNo, LogOpY};
inline const unsigned char kVal4511_19[] = {20, 19, LogOpY, 18, LogOpY, 17, LogOpY};
inline const unsigned char kVal4511_20[] = {3, LogOpNo, 4, 21, 23, LogOpO, 24, LogOpO, 26, LogOpO, 28, LogOpO, 29, LogOpO, 30, LogOpO, LogOpY, LogOpO};
inline const unsigned char kVal4511_21[] = {3, LogOpNo, 4, 21, 22, LogOpO, 23, LogOpO, 24, LogOpO, 25, LogOpO, 28, LogOpO, 29, LogOpO, 30, LogOpO, LogOpY, LogOpO};
inline const unsigned char kVal4511_22[] = {3, LogOpNo, 4, 21, 22, LogOpO, 24, LogOpO, 25, LogOpO, 26, LogOpO, 27, LogOpO, 28, LogOpO, 29, LogOpO, 30, LogOpO, LogOpY, LogOpO};
inline const unsigned char kVal4511_23[] = {3, LogOpNo, 4, 21, 23, LogOpO, 24, LogOpO, 26, LogOpO, 27, LogOpO, 29, LogOpO, LogOpY, LogOpO};
inline const unsigned char kVal4511_24[] = {3, LogOpNo, 4, 21, 23, LogOpO, 27, LogOpO, 29, LogOpO, LogOpY, LogOpO};
inline const unsigned char kVal4511_25[] = {3, LogOpNo, 4, 21, 25, LogOpO, 26, LogOpO, 27, LogOpO, 29, LogOpO, 30, LogOpO, LogOpY, LogOpO};
inline const unsigned char kVal4511_26[] = {3, LogOpNo, 4, 23, 24, LogOpO, 25, LogOpO, 26, LogOpO, 27, LogOpO, 29, LogOpO, 30, LogOpO, LogOpY, LogOpO};
inline const char* const kInt4511[] = {"L0", "L1", "L2", "L3", "M0", "M1", "M2", "M3", "M4", "M5", "M6", "M7", "M8", "M9", "M10", "M11", "M12", "M13", "M14", "M15"};
inline const EcuacionLogica kEcu4511[] = {
    {17, kVal4511_0, 1, nullptr, 0, false, 3, kRel4511_0, 2, nullptr, 0, nullptr, 0, true},
    {18, kVal4511_1, 1, nullptr, 0, false, 3, kRel4511_1, 2, nullptr, 0, nullptr, 0, true},
    {19, kVal4511_2, 1, nullptr, 0, false, 3, kRel4511_2, 2, nullptr, 0, nullptr, 0, true},
    {20, kVal4511_3, 1, nullptr, 0, false, 3, kRel4511_3, 2, nullptr, 0, nullptr, 0, true},
    {21, kVal4511_4, 11, nullptr, 0, false, 0, nullptr, 0, nullptr, 0, nullptr, 0, false},
    {22, kVal4511_5, 10, nullptr, 0, false, 0, nullptr, 0, nullptr, 0, nullptr, 0, false},
    {23, kVal4511_6, 10, nullptr, 0, false, 0, nullptr, 0, nullptr, 0, nullptr, 0, false},
    {24, kVal4511_7, 9, nullptr, 0, false, 0, nullptr, 0, nullptr, 0, nullptr, 0, false},
    {25, kVal4511_8, 10, nullptr, 0, false, 0, nullptr, 0, nullptr, 0, nullptr, 0, false},
    {26, kVal4511_9, 9, nullptr, 0, false, 0, nullptr, 0, nullptr, 0, nullptr, 0, false},
    {27, kVal4511_10, 9, nullptr, 0, false, 0, nullptr, 0, nullptr, 0, nullptr, 0, false},
    {28, kVal4511_11, 8, nullptr, 0, false, 0, nullptr, 0, nullptr, 0, nullptr, 0, false},
    {29, kVal4511_12, 10, nullptr, 0, false, 0, nullptr, 0, nullptr, 0, nullptr, 0, false},
    {30, kVal4511_13, 9, nullptr, 0, false, 0, nullptr, 0, nullptr, 0, nullptr, 0, false},
    {31, kVal4511_14, 9, nullptr, 0, false, 0, nullptr, 0, nullptr, 0, nullptr, 0, false},
    {32, kVal4511_15, 8, nullptr, 0, false, 0, nullptr, 0, nullptr, 0, nullptr, 0, false},
    {33, kVal4511_16, 9, nullptr, 0, false, 0, nullptr, 0, nullptr, 0, nullptr, 0, false},
    {34, kVal4511_17, 8, nullptr, 0, false, 0, nullptr, 0, nullptr, 0, nullptr, 0, false},
    {35, kVal4511_18, 8, nullptr, 0, false, 0, nullptr, 0, nullptr, 0, nullptr, 0, false},
    {36, kVal4511_19, 7, nullptr, 0, false, 0, nullptr, 0, nullptr, 0, nullptr, 0, false},
    {13, kVal4511_20, 18, nullptr, 0, false, 0, nullptr, 0, nullptr, 0, nullptr, 0, false},
    {12, kVal4511_21, 20, nullptr, 0, false, 0, nullptr, 0, nullptr, 0, nullptr, 0, false},
    {11, kVal4511_22, 22, nullptr, 0, false, 0, nullptr, 0, nullptr, 0, nullptr, 0, false},
    {10, kVal4511_23, 16, nullptr, 0, false, 0, nullptr, 0, nullptr, 0, nullptr, 0, false},
    {9, kVal4511_24, 12, nullptr, 0, false, 0, nullptr, 0, nullptr, 0, nullptr, 0, false},
    {15, kVal4511_25, 16, nullptr, 0, false, 0, nullptr, 0, nullptr, 0, nullptr, 0, false},
    {14, kVal4511_26, 18, nullptr, 0, false, 0, nullptr, 0, nullptr, 0, nullptr, 0, false},
};
inline const ElectricaLogica kEle4511[] = {{"CD4000B", 13, -1.0f, 22.5f, 1.0f}, {"CD4000B", 12, -1.0f, 22.5f, 1.0f}, {"CD4000B", 11, -1.0f, 22.5f, 1.0f}, {"CD4000B", 10, -1.0f, 22.5f, 1.0f}, {"CD4000B", 9, -1.0f, 22.5f, 1.0f}, {"CD4000B", 15, -1.0f, 22.5f, 1.0f}, {"CD4000B", 14, -1.0f, 22.5f, 1.0f}};
// 74xx4543: Cerrojo y decodificador BCD a 7 segmentos para LCD (patillaje de la hoja CD74HC4543)
inline const char* const kNom4543[] = {"", "LD", "D2", "D1", "D3", "D0", "PH", "BI", "GND", "a", "b", "c", "d", "e", "g", "f", "VCC"};
// internas: 17 L0, 18 L1, 19 L2, 20 L3, 21 M0, 22 M1, 23 M2, 24 M3, 25 M4, 26 M5, 27 M6, 28 M7, 29 M8, 30 M9, 31 M10, 32 M11, 33 M12, 34 M13, 35 M14, 36 M15
inline const unsigned char kVal4543_0[] = {5};
inline const unsigned char kRel4543_0[] = {1};
inline const unsigned char kVal4543_1[] = {3};
inline const unsigned char kRel4543_1[] = {1};
inline const unsigned char kVal4543_2[] = {2};
inline const unsigned char kRel4543_2[] = {1};
inline const unsigned char kVal4543_3[] = {4};
inline const unsigned char kRel4543_3[] = {1};
inline const unsigned char kVal4543_4[] = {20, LogOpNo, 19, LogOpNo, LogOpY, 18, LogOpNo, LogOpY, 17, LogOpNo, LogOpY};
inline const unsigned char kVal4543_5[] = {20, LogOpNo, 19, LogOpNo, LogOpY, 18, LogOpNo, LogOpY, 17, LogOpY};
inline const unsigned char kVal4543_6[] = {20, LogOpNo, 19, LogOpNo, LogOpY, 18, LogOpY, 17, LogOpNo, LogOpY};
inline const unsigned char kVal4543_7[] = {20, LogOpNo, 19, LogOpNo, LogOpY, 18, LogOpY, 17, LogOpY};
inline const unsigned char kVal4543_8[] = {20, LogOpNo, 19, LogOpY, 18, LogOpNo, LogOpY, 17, LogOpNo, LogOpY};
inline const unsigned char kVal4543_9[] = {20, LogOpNo, 19, LogOpY, 18, LogOpNo, LogOpY, 17, LogOpY};
inline const unsigned char kVal4543_10[] = {20, LogOpNo, 19, LogOpY, 18, LogOpY, 17, LogOpNo, LogOpY};
inline const unsigned char kVal4543_11[] = {20, LogOpNo, 19, LogOpY, 18, LogOpY, 17, LogOpY};
inline const unsigned char kVal4543_12[] = {20, 19, LogOpNo, LogOpY, 18, LogOpNo, LogOpY, 17, LogOpNo, LogOpY};
inline const unsigned char kVal4543_13[] = {20, 19, LogOpNo, LogOpY, 18, LogOpNo, LogOpY, 17, LogOpY};
inline const unsigned char kVal4543_14[] = {20, 19, LogOpNo, LogOpY, 18, LogOpY, 17, LogOpNo, LogOpY};
inline const unsigned char kVal4543_15[] = {20, 19, LogOpNo, LogOpY, 18, LogOpY, 17, LogOpY};
inline const unsigned char kVal4543_16[] = {20, 19, LogOpY, 18, LogOpNo, LogOpY, 17, LogOpNo, LogOpY};
inline const unsigned char kVal4543_17[] = {20, 19, LogOpY, 18, LogOpNo, LogOpY, 17, LogOpY};
inline const unsigned char kVal4543_18[] = {20, 19, LogOpY, 18, LogOpY, 17, LogOpNo, LogOpY};
inline const unsigned char kVal4543_19[] = {20, 19, LogOpY, 18, LogOpY, 17, LogOpY};
inline const unsigned char kVal4543_20[] = {7, LogOpNo, 21, 23, LogOpO, 24, LogOpO, 26, LogOpO, 27, LogOpO, 28, LogOpO, 29, LogOpO, 30, LogOpO, LogOpY, 6, LogOpXo};
inline const unsigned char kVal4543_21[] = {7, LogOpNo, 21, 22, LogOpO, 23, LogOpO, 24, LogOpO, 25, LogOpO, 28, LogOpO, 29, LogOpO, 30, LogOpO, LogOpY, 6, LogOpXo};
inline const unsigned char kVal4543_22[] = {7, LogOpNo, 21, 22, LogOpO, 24, LogOpO, 25, LogOpO, 26, LogOpO, 27, LogOpO, 28, LogOpO, 29, LogOpO, 30, LogOpO, LogOpY, 6, LogOpXo};
inline const unsigned char kVal4543_23[] = {7, LogOpNo, 21, 23, LogOpO, 24, LogOpO, 26, LogOpO, 27, LogOpO, 29, LogOpO, 30, LogOpO, LogOpY, 6, LogOpXo};
inline const unsigned char kVal4543_24[] = {7, LogOpNo, 21, 23, LogOpO, 27, LogOpO, 29, LogOpO, LogOpY, 6, LogOpXo};
inline const unsigned char kVal4543_25[] = {7, LogOpNo, 21, 25, LogOpO, 26, LogOpO, 27, LogOpO, 29, LogOpO, 30, LogOpO, LogOpY, 6, LogOpXo};
inline const unsigned char kVal4543_26[] = {7, LogOpNo, 23, 24, LogOpO, 25, LogOpO, 26, LogOpO, 27, LogOpO, 29, LogOpO, 30, LogOpO, LogOpY, 6, LogOpXo};
inline const char* const kInt4543[] = {"L0", "L1", "L2", "L3", "M0", "M1", "M2", "M3", "M4", "M5", "M6", "M7", "M8", "M9", "M10", "M11", "M12", "M13", "M14", "M15"};
inline const EcuacionLogica kEcu4543[] = {
    {17, kVal4543_0, 1, nullptr, 0, false, 3, kRel4543_0, 1, nullptr, 0, nullptr, 0, true},
    {18, kVal4543_1, 1, nullptr, 0, false, 3, kRel4543_1, 1, nullptr, 0, nullptr, 0, true},
    {19, kVal4543_2, 1, nullptr, 0, false, 3, kRel4543_2, 1, nullptr, 0, nullptr, 0, true},
    {20, kVal4543_3, 1, nullptr, 0, false, 3, kRel4543_3, 1, nullptr, 0, nullptr, 0, true},
    {21, kVal4543_4, 11, nullptr, 0, false, 0, nullptr, 0, nullptr, 0, nullptr, 0, false},
    {22, kVal4543_5, 10, nullptr, 0, false, 0, nullptr, 0, nullptr, 0, nullptr, 0, false},
    {23, kVal4543_6, 10, nullptr, 0, false, 0, nullptr, 0, nullptr, 0, nullptr, 0, false},
    {24, kVal4543_7, 9, nullptr, 0, false, 0, nullptr, 0, nullptr, 0, nullptr, 0, false},
    {25, kVal4543_8, 10, nullptr, 0, false, 0, nullptr, 0, nullptr, 0, nullptr, 0, false},
    {26, kVal4543_9, 9, nullptr, 0, false, 0, nullptr, 0, nullptr, 0, nullptr, 0, false},
    {27, kVal4543_10, 9, nullptr, 0, false, 0, nullptr, 0, nullptr, 0, nullptr, 0, false},
    {28, kVal4543_11, 8, nullptr, 0, false, 0, nullptr, 0, nullptr, 0, nullptr, 0, false},
    {29, kVal4543_12, 10, nullptr, 0, false, 0, nullptr, 0, nullptr, 0, nullptr, 0, false},
    {30, kVal4543_13, 9, nullptr, 0, false, 0, nullptr, 0, nullptr, 0, nullptr, 0, false},
    {31, kVal4543_14, 9, nullptr, 0, false, 0, nullptr, 0, nullptr, 0, nullptr, 0, false},
    {32, kVal4543_15, 8, nullptr, 0, false, 0, nullptr, 0, nullptr, 0, nullptr, 0, false},
    {33, kVal4543_16, 9, nullptr, 0, false, 0, nullptr, 0, nullptr, 0, nullptr, 0, false},
    {34, kVal4543_17, 8, nullptr, 0, false, 0, nullptr, 0, nullptr, 0, nullptr, 0, false},
    {35, kVal4543_18, 8, nullptr, 0, false, 0, nullptr, 0, nullptr, 0, nullptr, 0, false},
    {36, kVal4543_19, 7, nullptr, 0, false, 0, nullptr, 0, nullptr, 0, nullptr, 0, false},
    {9, kVal4543_20, 20, nullptr, 0, false, 0, nullptr, 0, nullptr, 0, nullptr, 0, false},
    {10, kVal4543_21, 20, nullptr, 0, false, 0, nullptr, 0, nullptr, 0, nullptr, 0, false},
    {11, kVal4543_22, 22, nullptr, 0, false, 0, nullptr, 0, nullptr, 0, nullptr, 0, false},
    {12, kVal4543_23, 18, nullptr, 0, false, 0, nullptr, 0, nullptr, 0, nullptr, 0, false},
    {13, kVal4543_24, 12, nullptr, 0, false, 0, nullptr, 0, nullptr, 0, nullptr, 0, false},
    {15, kVal4543_25, 16, nullptr, 0, false, 0, nullptr, 0, nullptr, 0, nullptr, 0, false},
    {14, kVal4543_26, 18, nullptr, 0, false, 0, nullptr, 0, nullptr, 0, nullptr, 0, false},
};
// 74xx4026: Contador de decadas con decodificador de 7 segmentos y habilitacion del display (patillaje de la hoja CD4026B)
inline const char* const kNom4026[] = {"", "CLK", "CLKINH", "DEI", "DEO", "CO", "f", "g", "GND", "d", "a", "e", "b", "c", "UCS", "RST", "VCC"};
// internas: 17 J0, 18 J1, 19 J2, 20 J3, 21 J4, 22 N0, 23 N1, 24 N2, 25 N3, 26 N4, 27 N5, 28 N6, 29 N7, 30 N8, 31 N9
inline const unsigned char kVal4026_0[] = {21, LogOpNo};
inline const unsigned char kRel4026_0[] = {1, 2, LogOpNo, LogOpY};
inline const unsigned char kBor4026_0[] = {15};
inline const unsigned char kVal4026_1[] = {17};
inline const unsigned char kRel4026_1[] = {1, 2, LogOpNo, LogOpY};
inline const unsigned char kBor4026_1[] = {15};
inline const unsigned char kVal4026_2[] = {18};
inline const unsigned char kRel4026_2[] = {1, 2, LogOpNo, LogOpY};
inline const unsigned char kBor4026_2[] = {15};
inline const unsigned char kVal4026_3[] = {19};
inline const unsigned char kRel4026_3[] = {1, 2, LogOpNo, LogOpY};
inline const unsigned char kBor4026_3[] = {15};
inline const unsigned char kVal4026_4[] = {20};
inline const unsigned char kRel4026_4[] = {1, 2, LogOpNo, LogOpY};
inline const unsigned char kBor4026_4[] = {15};
inline const unsigned char kVal4026_5[] = {17, LogOpNo, 21, LogOpNo, LogOpY};
inline const unsigned char kVal4026_6[] = {17, 18, LogOpNo, LogOpY};
inline const unsigned char kVal4026_7[] = {18, 19, LogOpNo, LogOpY};
inline const unsigned char kVal4026_8[] = {19, 20, LogOpNo, LogOpY};
inline const unsigned char kVal4026_9[] = {20, 21, LogOpNo, LogOpY};
inline const unsigned char kVal4026_10[] = {17, 21, LogOpY};
inline const unsigned char kVal4026_11[] = {17, LogOpNo, 18, LogOpY};
inline const unsigned char kVal4026_12[] = {18, LogOpNo, 19, LogOpY};
inline const unsigned char kVal4026_13[] = {19, LogOpNo, 20, LogOpY};
inline const unsigned char kVal4026_14[] = {20, LogOpNo, 21, LogOpY};
inline const unsigned char kVal4026_15[] = {3, 22, 24, LogOpO, 25, LogOpO, 27, LogOpO, 28, LogOpO, 29, LogOpO, 30, LogOpO, 31, LogOpO, LogOpY};
inline const unsigned char kVal4026_16[] = {3, 22, 23, LogOpO, 24, LogOpO, 25, LogOpO, 26, LogOpO, 29, LogOpO, 30, LogOpO, 31, LogOpO, LogOpY};
inline const unsigned char kVal4026_17[] = {3, 22, 23, LogOpO, 25, LogOpO, 26, LogOpO, 27, LogOpO, 28, LogOpO, 29, LogOpO, 30, LogOpO, 31, LogOpO, LogOpY};
inline const unsigned char kVal4026_18[] = {3, 22, 24, LogOpO, 25, LogOpO, 27, LogOpO, 28, LogOpO, 30, LogOpO, 31, LogOpO, LogOpY};
inline const unsigned char kVal4026_19[] = {3, 22, 24, LogOpO, 28, LogOpO, 30, LogOpO, LogOpY};
inline const unsigned char kVal4026_20[] = {3, 22, 26, LogOpO, 27, LogOpO, 28, LogOpO, 30, LogOpO, 31, LogOpO, LogOpY};
inline const unsigned char kVal4026_21[] = {3, 24, 25, LogOpO, 26, LogOpO, 27, LogOpO, 28, LogOpO, 30, LogOpO, 31, LogOpO, LogOpY};
inline const unsigned char kVal4026_22[] = {3};
inline const unsigned char kVal4026_23[] = {21, LogOpNo};
inline const unsigned char kVal4026_24[] = {22, 23, LogOpO, 25, LogOpO, 26, LogOpO, 27, LogOpO, 28, LogOpO, 29, LogOpO, 30, LogOpO, 31, LogOpO};
inline const char* const kInt4026[] = {"J0", "J1", "J2", "J3", "J4", "N0", "N1", "N2", "N3", "N4", "N5", "N6", "N7", "N8", "N9"};
inline const EcuacionLogica kEcu4026[] = {
    {17, kVal4026_0, 2, nullptr, 0, false, 1, kRel4026_0, 4, kBor4026_0, 1, nullptr, 0, true},
    {18, kVal4026_1, 1, nullptr, 0, false, 1, kRel4026_1, 4, kBor4026_1, 1, nullptr, 0, true},
    {19, kVal4026_2, 1, nullptr, 0, false, 1, kRel4026_2, 4, kBor4026_2, 1, nullptr, 0, true},
    {20, kVal4026_3, 1, nullptr, 0, false, 1, kRel4026_3, 4, kBor4026_3, 1, nullptr, 0, true},
    {21, kVal4026_4, 1, nullptr, 0, false, 1, kRel4026_4, 4, kBor4026_4, 1, nullptr, 0, true},
    {22, kVal4026_5, 5, nullptr, 0, false, 0, nullptr, 0, nullptr, 0, nullptr, 0, false},
    {23, kVal4026_6, 4, nullptr, 0, false, 0, nullptr, 0, nullptr, 0, nullptr, 0, false},
    {24, kVal4026_7, 4, nullptr, 0, false, 0, nullptr, 0, nullptr, 0, nullptr, 0, false},
    {25, kVal4026_8, 4, nullptr, 0, false, 0, nullptr, 0, nullptr, 0, nullptr, 0, false},
    {26, kVal4026_9, 4, nullptr, 0, false, 0, nullptr, 0, nullptr, 0, nullptr, 0, false},
    {27, kVal4026_10, 3, nullptr, 0, false, 0, nullptr, 0, nullptr, 0, nullptr, 0, false},
    {28, kVal4026_11, 4, nullptr, 0, false, 0, nullptr, 0, nullptr, 0, nullptr, 0, false},
    {29, kVal4026_12, 4, nullptr, 0, false, 0, nullptr, 0, nullptr, 0, nullptr, 0, false},
    {30, kVal4026_13, 4, nullptr, 0, false, 0, nullptr, 0, nullptr, 0, nullptr, 0, false},
    {31, kVal4026_14, 4, nullptr, 0, false, 0, nullptr, 0, nullptr, 0, nullptr, 0, false},
    {10, kVal4026_15, 17, nullptr, 0, false, 0, nullptr, 0, nullptr, 0, nullptr, 0, false},
    {12, kVal4026_16, 17, nullptr, 0, false, 0, nullptr, 0, nullptr, 0, nullptr, 0, false},
    {13, kVal4026_17, 19, nullptr, 0, false, 0, nullptr, 0, nullptr, 0, nullptr, 0, false},
    {9, kVal4026_18, 15, nullptr, 0, false, 0, nullptr, 0, nullptr, 0, nullptr, 0, false},
    {11, kVal4026_19, 9, nullptr, 0, false, 0, nullptr, 0, nullptr, 0, nullptr, 0, false},
    {6, kVal4026_20, 13, nullptr, 0, false, 0, nullptr, 0, nullptr, 0, nullptr, 0, false},
    {7, kVal4026_21, 15, nullptr, 0, false, 0, nullptr, 0, nullptr, 0, nullptr, 0, false},
    {4, kVal4026_22, 1, nullptr, 0, false, 0, nullptr, 0, nullptr, 0, nullptr, 0, false},
    {5, kVal4026_23, 2, nullptr, 0, false, 0, nullptr, 0, nullptr, 0, nullptr, 0, false},
    {14, kVal4026_24, 17, nullptr, 0, false, 0, nullptr, 0, nullptr, 0, nullptr, 0, false},
};
// 74xx4033: Contador de decadas con decodificador de 7 segmentos y apagado de ceros (patillaje de la hoja CD4026B)
inline const char* const kNom4033[] = {"", "CLK", "CLKINH", "RBI", "RBO", "CO", "f", "g", "GND", "d", "a", "e", "b", "c", "LT", "RST", "VCC"};
// internas: 17 J0, 18 J1, 19 J2, 20 J3, 21 J4, 22 N0, 23 N1, 24 N2, 25 N3, 26 N4, 27 N5, 28 N6, 29 N7, 30 N8, 31 N9
inline const unsigned char kVal4033_0[] = {21, LogOpNo};
inline const unsigned char kRel4033_0[] = {1, 2, LogOpNo, LogOpY};
inline const unsigned char kBor4033_0[] = {15};
inline const unsigned char kVal4033_1[] = {17};
inline const unsigned char kRel4033_1[] = {1, 2, LogOpNo, LogOpY};
inline const unsigned char kBor4033_1[] = {15};
inline const unsigned char kVal4033_2[] = {18};
inline const unsigned char kRel4033_2[] = {1, 2, LogOpNo, LogOpY};
inline const unsigned char kBor4033_2[] = {15};
inline const unsigned char kVal4033_3[] = {19};
inline const unsigned char kRel4033_3[] = {1, 2, LogOpNo, LogOpY};
inline const unsigned char kBor4033_3[] = {15};
inline const unsigned char kVal4033_4[] = {20};
inline const unsigned char kRel4033_4[] = {1, 2, LogOpNo, LogOpY};
inline const unsigned char kBor4033_4[] = {15};
inline const unsigned char kVal4033_5[] = {17, LogOpNo, 21, LogOpNo, LogOpY};
inline const unsigned char kVal4033_6[] = {17, 18, LogOpNo, LogOpY};
inline const unsigned char kVal4033_7[] = {18, 19, LogOpNo, LogOpY};
inline const unsigned char kVal4033_8[] = {19, 20, LogOpNo, LogOpY};
inline const unsigned char kVal4033_9[] = {20, 21, LogOpNo, LogOpY};
inline const unsigned char kVal4033_10[] = {17, 21, LogOpY};
inline const unsigned char kVal4033_11[] = {17, LogOpNo, 18, LogOpY};
inline const unsigned char kVal4033_12[] = {18, LogOpNo, 19, LogOpY};
inline const unsigned char kVal4033_13[] = {19, LogOpNo, 20, LogOpY};
inline const unsigned char kVal4033_14[] = {20, LogOpNo, 21, LogOpY};
inline const unsigned char kVal4033_15[] = {14, 3, LogOpNo, 22, LogOpY, LogOpNo, 22, 24, LogOpO, 25, LogOpO, 27, LogOpO, 28, LogOpO, 29, LogOpO, 30, LogOpO, 31, LogOpO, LogOpY, LogOpO};
inline const unsigned char kVal4033_16[] = {14, 3, LogOpNo, 22, LogOpY, LogOpNo, 22, 23, LogOpO, 24, LogOpO, 25, LogOpO, 26, LogOpO, 29, LogOpO, 30, LogOpO, 31, LogOpO, LogOpY, LogOpO};
inline const unsigned char kVal4033_17[] = {14, 3, LogOpNo, 22, LogOpY, LogOpNo, 22, 23, LogOpO, 25, LogOpO, 26, LogOpO, 27, LogOpO, 28, LogOpO, 29, LogOpO, 30, LogOpO, 31, LogOpO, LogOpY, LogOpO};
inline const unsigned char kVal4033_18[] = {14, 3, LogOpNo, 22, LogOpY, LogOpNo, 22, 24, LogOpO, 25, LogOpO, 27, LogOpO, 28, LogOpO, 30, LogOpO, 31, LogOpO, LogOpY, LogOpO};
inline const unsigned char kVal4033_19[] = {14, 3, LogOpNo, 22, LogOpY, LogOpNo, 22, 24, LogOpO, 28, LogOpO, 30, LogOpO, LogOpY, LogOpO};
inline const unsigned char kVal4033_20[] = {14, 3, LogOpNo, 22, LogOpY, LogOpNo, 22, 26, LogOpO, 27, LogOpO, 28, LogOpO, 30, LogOpO, 31, LogOpO, LogOpY, LogOpO};
inline const unsigned char kVal4033_21[] = {14, 3, LogOpNo, 22, LogOpY, LogOpNo, 24, 25, LogOpO, 26, LogOpO, 27, LogOpO, 28, LogOpO, 30, LogOpO, 31, LogOpO, LogOpY, LogOpO};
inline const unsigned char kVal4033_22[] = {3, 22, LogOpNo, LogOpO};
inline const unsigned char kVal4033_23[] = {21, LogOpNo};
inline const char* const kInt4033[] = {"J0", "J1", "J2", "J3", "J4", "N0", "N1", "N2", "N3", "N4", "N5", "N6", "N7", "N8", "N9"};
inline const EcuacionLogica kEcu4033[] = {
    {17, kVal4033_0, 2, nullptr, 0, false, 1, kRel4033_0, 4, kBor4033_0, 1, nullptr, 0, true},
    {18, kVal4033_1, 1, nullptr, 0, false, 1, kRel4033_1, 4, kBor4033_1, 1, nullptr, 0, true},
    {19, kVal4033_2, 1, nullptr, 0, false, 1, kRel4033_2, 4, kBor4033_2, 1, nullptr, 0, true},
    {20, kVal4033_3, 1, nullptr, 0, false, 1, kRel4033_3, 4, kBor4033_3, 1, nullptr, 0, true},
    {21, kVal4033_4, 1, nullptr, 0, false, 1, kRel4033_4, 4, kBor4033_4, 1, nullptr, 0, true},
    {22, kVal4033_5, 5, nullptr, 0, false, 0, nullptr, 0, nullptr, 0, nullptr, 0, false},
    {23, kVal4033_6, 4, nullptr, 0, false, 0, nullptr, 0, nullptr, 0, nullptr, 0, false},
    {24, kVal4033_7, 4, nullptr, 0, false, 0, nullptr, 0, nullptr, 0, nullptr, 0, false},
    {25, kVal4033_8, 4, nullptr, 0, false, 0, nullptr, 0, nullptr, 0, nullptr, 0, false},
    {26, kVal4033_9, 4, nullptr, 0, false, 0, nullptr, 0, nullptr, 0, nullptr, 0, false},
    {27, kVal4033_10, 3, nullptr, 0, false, 0, nullptr, 0, nullptr, 0, nullptr, 0, false},
    {28, kVal4033_11, 4, nullptr, 0, false, 0, nullptr, 0, nullptr, 0, nullptr, 0, false},
    {29, kVal4033_12, 4, nullptr, 0, false, 0, nullptr, 0, nullptr, 0, nullptr, 0, false},
    {30, kVal4033_13, 4, nullptr, 0, false, 0, nullptr, 0, nullptr, 0, nullptr, 0, false},
    {31, kVal4033_14, 4, nullptr, 0, false, 0, nullptr, 0, nullptr, 0, nullptr, 0, false},
    {10, kVal4033_15, 23, nullptr, 0, false, 0, nullptr, 0, nullptr, 0, nullptr, 0, false},
    {12, kVal4033_16, 23, nullptr, 0, false, 0, nullptr, 0, nullptr, 0, nullptr, 0, false},
    {13, kVal4033_17, 25, nullptr, 0, false, 0, nullptr, 0, nullptr, 0, nullptr, 0, false},
    {9, kVal4033_18, 21, nullptr, 0, false, 0, nullptr, 0, nullptr, 0, nullptr, 0, false},
    {11, kVal4033_19, 15, nullptr, 0, false, 0, nullptr, 0, nullptr, 0, nullptr, 0, false},
    {6, kVal4033_20, 19, nullptr, 0, false, 0, nullptr, 0, nullptr, 0, nullptr, 0, false},
    {7, kVal4033_21, 21, nullptr, 0, false, 0, nullptr, 0, nullptr, 0, nullptr, 0, false},
    {4, kVal4033_22, 4, nullptr, 0, false, 0, nullptr, 0, nullptr, 0, nullptr, 0, false},
    {5, kVal4033_23, 2, nullptr, 0, false, 0, nullptr, 0, nullptr, 0, nullptr, 0, false},
};
// 74xx160: Contador de decadas sincrono, borrado asincrono (patillaje de la hoja SN74LS161A)
inline const char* const kNom160[] = {"", "CLR", "CLK", "A", "B", "C", "D", "ENP", "GND", "LOAD", "ENT", "QD", "QC", "QB", "QA", "RCO", "VCC"};
// internas: 17 T0, 18 F0, 19 F1, 20 F2, 21 F3
inline const unsigned char kVal160_0[] = {7, 10, LogOpY};
inline const unsigned char kVal160_1[] = {9, LogOpNo, 3, LogOpY, 9, 18, 17, LogOpXo, LogOpY, LogOpO};
inline const unsigned char kRel160_1[] = {2};
inline const unsigned char kBor160_1[] = {1, LogOpNo};
inline const unsigned char kVal160_2[] = {9, LogOpNo, 4, LogOpY, 9, 19, 17, 18, LogOpY, 21, LogOpNo, LogOpY, LogOpXo, LogOpY, LogOpO};
inline const unsigned char kRel160_2[] = {2};
inline const unsigned char kBor160_2[] = {1, LogOpNo};
inline const unsigned char kVal160_3[] = {9, LogOpNo, 5, LogOpY, 9, 20, 17, 18, LogOpY, 19, LogOpY, LogOpXo, LogOpY, LogOpO};
inline const unsigned char kRel160_3[] = {2};
inline const unsigned char kBor160_3[] = {1, LogOpNo};
inline const unsigned char kVal160_4[] = {9, LogOpNo, 6, LogOpY, 9, 21, 17, 18, LogOpY, 19, 20, LogOpY, 21, LogOpO, LogOpY, LogOpXo, LogOpY, LogOpO};
inline const unsigned char kRel160_4[] = {2};
inline const unsigned char kBor160_4[] = {1, LogOpNo};
inline const unsigned char kVal160_5[] = {18};
inline const unsigned char kVal160_6[] = {19};
inline const unsigned char kVal160_7[] = {20};
inline const unsigned char kVal160_8[] = {21};
inline const unsigned char kVal160_9[] = {10, 18, LogOpY, 21, LogOpY};
inline const char* const kInt160[] = {"T0", "F0", "F1", "F2", "F3"};
inline const EcuacionLogica kEcu160[] = {
    {17, kVal160_0, 3, nullptr, 0, false, 0, nullptr, 0, nullptr, 0, nullptr, 0, false},
    {18, kVal160_1, 10, nullptr, 0, false, 1, kRel160_1, 1, kBor160_1, 2, nullptr, 0, false},
    {19, kVal160_2, 15, nullptr, 0, false, 1, kRel160_2, 1, kBor160_2, 2, nullptr, 0, false},
    {20, kVal160_3, 14, nullptr, 0, false, 1, kRel160_3, 1, kBor160_3, 2, nullptr, 0, false},
    {21, kVal160_4, 18, nullptr, 0, false, 1, kRel160_4, 1, kBor160_4, 2, nullptr, 0, false},
    {14, kVal160_5, 1, nullptr, 0, false, 0, nullptr, 0, nullptr, 0, nullptr, 0, false},
    {13, kVal160_6, 1, nullptr, 0, false, 0, nullptr, 0, nullptr, 0, nullptr, 0, false},
    {12, kVal160_7, 1, nullptr, 0, false, 0, nullptr, 0, nullptr, 0, nullptr, 0, false},
    {11, kVal160_8, 1, nullptr, 0, false, 0, nullptr, 0, nullptr, 0, nullptr, 0, false},
    {15, kVal160_9, 5, nullptr, 0, false, 0, nullptr, 0, nullptr, 0, nullptr, 0, false},
};
// 74xx162: Contador de decadas sincrono, borrado sincrono (patillaje de la hoja SN74LS161A)
inline const char* const kNom162[] = {"", "CLR", "CLK", "A", "B", "C", "D", "ENP", "GND", "LOAD", "ENT", "QD", "QC", "QB", "QA", "RCO", "VCC"};
// internas: 17 T0, 18 F0, 19 F1, 20 F2, 21 F3
inline const unsigned char kVal162_0[] = {7, 10, LogOpY};
inline const unsigned char kVal162_1[] = {1, 9, LogOpNo, 3, LogOpY, 9, 18, 17, LogOpXo, LogOpY, LogOpO, LogOpY};
inline const unsigned char kRel162_1[] = {2};
inline const unsigned char kVal162_2[] = {1, 9, LogOpNo, 4, LogOpY, 9, 19, 17, 18, LogOpY, 21, LogOpNo, LogOpY, LogOpXo, LogOpY, LogOpO, LogOpY};
inline const unsigned char kRel162_2[] = {2};
inline const unsigned char kVal162_3[] = {1, 9, LogOpNo, 5, LogOpY, 9, 20, 17, 18, LogOpY, 19, LogOpY, LogOpXo, LogOpY, LogOpO, LogOpY};
inline const unsigned char kRel162_3[] = {2};
inline const unsigned char kVal162_4[] = {1, 9, LogOpNo, 6, LogOpY, 9, 21, 17, 18, LogOpY, 19, 20, LogOpY, 21, LogOpO, LogOpY, LogOpXo, LogOpY, LogOpO, LogOpY};
inline const unsigned char kRel162_4[] = {2};
inline const unsigned char kVal162_5[] = {18};
inline const unsigned char kVal162_6[] = {19};
inline const unsigned char kVal162_7[] = {20};
inline const unsigned char kVal162_8[] = {21};
inline const unsigned char kVal162_9[] = {10, 18, LogOpY, 21, LogOpY};
inline const char* const kInt162[] = {"T0", "F0", "F1", "F2", "F3"};
inline const EcuacionLogica kEcu162[] = {
    {17, kVal162_0, 3, nullptr, 0, false, 0, nullptr, 0, nullptr, 0, nullptr, 0, false},
    {18, kVal162_1, 12, nullptr, 0, false, 1, kRel162_1, 1, nullptr, 0, nullptr, 0, false},
    {19, kVal162_2, 17, nullptr, 0, false, 1, kRel162_2, 1, nullptr, 0, nullptr, 0, false},
    {20, kVal162_3, 16, nullptr, 0, false, 1, kRel162_3, 1, nullptr, 0, nullptr, 0, false},
    {21, kVal162_4, 20, nullptr, 0, false, 1, kRel162_4, 1, nullptr, 0, nullptr, 0, false},
    {14, kVal162_5, 1, nullptr, 0, false, 0, nullptr, 0, nullptr, 0, nullptr, 0, false},
    {13, kVal162_6, 1, nullptr, 0, false, 0, nullptr, 0, nullptr, 0, nullptr, 0, false},
    {12, kVal162_7, 1, nullptr, 0, false, 0, nullptr, 0, nullptr, 0, nullptr, 0, false},
    {11, kVal162_8, 1, nullptr, 0, false, 0, nullptr, 0, nullptr, 0, nullptr, 0, false},
    {15, kVal162_9, 5, nullptr, 0, false, 0, nullptr, 0, nullptr, 0, nullptr, 0, false},
};
// 74xx4518: 2 x contador de decadas sincrono (patillaje de la hoja CD74HC4518)
inline const char* const kNom4518[] = {"", "1CP", "1E", "1Q0", "1Q1", "1Q2", "1Q3", "1MR", "GND", "2CP", "2E", "2Q0", "2Q1", "2Q2", "2Q3", "2MR", "VCC"};
// internas: 17 1F0, 18 1F1, 19 1F2, 20 1F3, 21 2F0, 22 2F1, 23 2F2, 24 2F3
inline const unsigned char kVal4518_0[] = {17, LogOpNo};
inline const unsigned char kRel4518_0[] = {1, 2, LogOpNo, LogOpO};
inline const unsigned char kBor4518_0[] = {7};
inline const unsigned char kVal4518_1[] = {18, 17, 20, LogOpNo, LogOpY, LogOpXo};
inline const unsigned char kRel4518_1[] = {1, 2, LogOpNo, LogOpO};
inline const unsigned char kBor4518_1[] = {7};
inline const unsigned char kVal4518_2[] = {19, 17, 18, LogOpY, LogOpXo};
inline const unsigned char kRel4518_2[] = {1, 2, LogOpNo, LogOpO};
inline const unsigned char kBor4518_2[] = {7};
inline const unsigned char kVal4518_3[] = {20, 17, 18, 19, LogOpY, 20, LogOpO, LogOpY, LogOpXo};
inline const unsigned char kRel4518_3[] = {1, 2, LogOpNo, LogOpO};
inline const unsigned char kBor4518_3[] = {7};
inline const unsigned char kVal4518_4[] = {17};
inline const unsigned char kVal4518_5[] = {18};
inline const unsigned char kVal4518_6[] = {19};
inline const unsigned char kVal4518_7[] = {20};
inline const unsigned char kVal4518_8[] = {21, LogOpNo};
inline const unsigned char kRel4518_8[] = {9, 10, LogOpNo, LogOpO};
inline const unsigned char kBor4518_8[] = {15};
inline const unsigned char kVal4518_9[] = {22, 21, 24, LogOpNo, LogOpY, LogOpXo};
inline const unsigned char kRel4518_9[] = {9, 10, LogOpNo, LogOpO};
inline const unsigned char kBor4518_9[] = {15};
inline const unsigned char kVal4518_10[] = {23, 21, 22, LogOpY, LogOpXo};
inline const unsigned char kRel4518_10[] = {9, 10, LogOpNo, LogOpO};
inline const unsigned char kBor4518_10[] = {15};
inline const unsigned char kVal4518_11[] = {24, 21, 22, 23, LogOpY, 24, LogOpO, LogOpY, LogOpXo};
inline const unsigned char kRel4518_11[] = {9, 10, LogOpNo, LogOpO};
inline const unsigned char kBor4518_11[] = {15};
inline const unsigned char kVal4518_12[] = {21};
inline const unsigned char kVal4518_13[] = {22};
inline const unsigned char kVal4518_14[] = {23};
inline const unsigned char kVal4518_15[] = {24};
inline const char* const kInt4518[] = {"1F0", "1F1", "1F2", "1F3", "2F0", "2F1", "2F2", "2F3"};
inline const EcuacionLogica kEcu4518[] = {
    {17, kVal4518_0, 2, nullptr, 0, false, 1, kRel4518_0, 4, kBor4518_0, 1, nullptr, 0, false},
    {18, kVal4518_1, 6, nullptr, 0, false, 1, kRel4518_1, 4, kBor4518_1, 1, nullptr, 0, false},
    {19, kVal4518_2, 5, nullptr, 0, false, 1, kRel4518_2, 4, kBor4518_2, 1, nullptr, 0, false},
    {20, kVal4518_3, 9, nullptr, 0, false, 1, kRel4518_3, 4, kBor4518_3, 1, nullptr, 0, false},
    {3, kVal4518_4, 1, nullptr, 0, false, 0, nullptr, 0, nullptr, 0, nullptr, 0, false},
    {4, kVal4518_5, 1, nullptr, 0, false, 0, nullptr, 0, nullptr, 0, nullptr, 0, false},
    {5, kVal4518_6, 1, nullptr, 0, false, 0, nullptr, 0, nullptr, 0, nullptr, 0, false},
    {6, kVal4518_7, 1, nullptr, 0, false, 0, nullptr, 0, nullptr, 0, nullptr, 0, false},
    {21, kVal4518_8, 2, nullptr, 0, false, 1, kRel4518_8, 4, kBor4518_8, 1, nullptr, 0, false},
    {22, kVal4518_9, 6, nullptr, 0, false, 1, kRel4518_9, 4, kBor4518_9, 1, nullptr, 0, false},
    {23, kVal4518_10, 5, nullptr, 0, false, 1, kRel4518_10, 4, kBor4518_10, 1, nullptr, 0, false},
    {24, kVal4518_11, 9, nullptr, 0, false, 1, kRel4518_11, 4, kBor4518_11, 1, nullptr, 0, false},
    {11, kVal4518_12, 1, nullptr, 0, false, 0, nullptr, 0, nullptr, 0, nullptr, 0, false},
    {12, kVal4518_13, 1, nullptr, 0, false, 0, nullptr, 0, nullptr, 0, nullptr, 0, false},
    {13, kVal4518_14, 1, nullptr, 0, false, 0, nullptr, 0, nullptr, 0, nullptr, 0, false},
    {14, kVal4518_15, 1, nullptr, 0, false, 0, nullptr, 0, nullptr, 0, nullptr, 0, false},
};
// 74xx190: Contador de decadas sincrono arriba/abajo, carga asincrona (patillaje de la hoja CD74HC190)
inline const char* const kNom190[] = {"", "B", "QB", "QA", "CTEN", "DU", "QC", "QD", "GND", "D", "C", "LOAD", "MAXMIN", "RCO", "CLK", "A", "VCC"};
// internas: 17 S0, 18 S1, 19 S2, 20 S3, 21 S4, 22 S5, 23 S6, 24 S7, 25 S8, 26 S9, 27 S10, 28 S11, 29 S12, 30 S13, 31 S14, 32 S15, 33 F0, 34 F1, 35 F2, 36 F3, 37 MAXMIN_
inline const unsigned char kVal190_0[] = {36, LogOpNo, 35, LogOpNo, LogOpY, 34, LogOpNo, LogOpY, 33, LogOpNo, LogOpY};
inline const unsigned char kVal190_1[] = {36, LogOpNo, 35, LogOpNo, LogOpY, 34, LogOpNo, LogOpY, 33, LogOpY};
inline const unsigned char kVal190_2[] = {36, LogOpNo, 35, LogOpNo, LogOpY, 34, LogOpY, 33, LogOpNo, LogOpY};
inline const unsigned char kVal190_3[] = {36, LogOpNo, 35, LogOpNo, LogOpY, 34, LogOpY, 33, LogOpY};
inline const unsigned char kVal190_4[] = {36, LogOpNo, 35, LogOpY, 34, LogOpNo, LogOpY, 33, LogOpNo, LogOpY};
inline const unsigned char kVal190_5[] = {36, LogOpNo, 35, LogOpY, 34, LogOpNo, LogOpY, 33, LogOpY};
inline const unsigned char kVal190_6[] = {36, LogOpNo, 35, LogOpY, 34, LogOpY, 33, LogOpNo, LogOpY};
inline const unsigned char kVal190_7[] = {36, LogOpNo, 35, LogOpY, 34, LogOpY, 33, LogOpY};
inline const unsigned char kVal190_8[] = {36, 35, LogOpNo, LogOpY, 34, LogOpNo, LogOpY, 33, LogOpNo, LogOpY};
inline const unsigned char kVal190_9[] = {36, 35, LogOpNo, LogOpY, 34, LogOpNo, LogOpY, 33, LogOpY};
inline const unsigned char kVal190_10[] = {36, 35, LogOpNo, LogOpY, 34, LogOpY, 33, LogOpNo, LogOpY};
inline const unsigned char kVal190_11[] = {36, 35, LogOpNo, LogOpY, 34, LogOpY, 33, LogOpY};
inline const unsigned char kVal190_12[] = {36, 35, LogOpY, 34, LogOpNo, LogOpY, 33, LogOpNo, LogOpY};
inline const unsigned char kVal190_13[] = {36, 35, LogOpY, 34, LogOpNo, LogOpY, 33, LogOpY};
inline const unsigned char kVal190_14[] = {36, 35, LogOpY, 34, LogOpY, 33, LogOpNo, LogOpY};
inline const unsigned char kVal190_15[] = {36, 35, LogOpY, 34, LogOpY, 33, LogOpY};
inline const unsigned char kVal190_16[] = {4, 33, LogOpY, 4, LogOpNo, 5, LogOpNo, 17, 19, LogOpO, 21, LogOpO, 23, LogOpO, 25, LogOpO, 27, LogOpO, 29, LogOpO, 31, LogOpO, LogOpY, 5, 17, 19, LogOpO, 21, LogOpO, 23, LogOpO, 25, LogOpO, 27, LogOpO, 29, LogOpO, 31, LogOpO, LogOpY, LogOpO, LogOpY, LogOpO};
inline const unsigned char kRel190_16[] = {14};
inline const unsigned char kBor190_16[] = {11, LogOpNo, 15, LogOpNo, LogOpY};
inline const unsigned char kPon190_16[] = {11, LogOpNo, 15, LogOpY};
inline const unsigned char kVal190_17[] = {4, 34, LogOpY, 4, LogOpNo, 5, LogOpNo, 18, 19, LogOpO, 22, LogOpO, 23, LogOpO, LogOpY, 5, 20, 21, LogOpO, 24, LogOpO, 25, LogOpO, 28, LogOpO, 29, LogOpO, 32, LogOpO, LogOpY, LogOpO, LogOpY, LogOpO};
inline const unsigned char kRel190_17[] = {14};
inline const unsigned char kBor190_17[] = {11, LogOpNo, 1, LogOpNo, LogOpY};
inline const unsigned char kPon190_17[] = {11, LogOpNo, 1, LogOpY};
inline const unsigned char kVal190_18[] = {4, 35, LogOpY, 4, LogOpNo, 5, LogOpNo, 20, 21, LogOpO, 22, LogOpO, 23, LogOpO, 28, LogOpO, LogOpY, 5, 22, 23, LogOpO, 24, LogOpO, 25, LogOpO, 30, LogOpO, 31, LogOpO, 32, LogOpO, LogOpY, LogOpO, LogOpY, LogOpO};
inline const unsigned char kRel190_18[] = {14};
inline const unsigned char kBor190_18[] = {11, LogOpNo, 10, LogOpNo, LogOpY};
inline const unsigned char kPon190_18[] = {11, LogOpNo, 10, LogOpY};
inline const unsigned char kVal190_19[] = {4, 36, LogOpY, 4, LogOpNo, 5, LogOpNo, 24, 25, LogOpO, 27, LogOpO, 29, LogOpO, 31, LogOpO, LogOpY, 5, 17, 26, LogOpO, 27, LogOpO, 28, LogOpO, LogOpY, LogOpO, LogOpY, LogOpO};
inline const unsigned char kRel190_19[] = {14};
inline const unsigned char kBor190_19[] = {11, LogOpNo, 9, LogOpNo, LogOpY};
inline const unsigned char kPon190_19[] = {11, LogOpNo, 9, LogOpY};
inline const unsigned char kVal190_20[] = {33};
inline const unsigned char kVal190_21[] = {34};
inline const unsigned char kVal190_22[] = {35};
inline const unsigned char kVal190_23[] = {36};
inline const unsigned char kVal190_24[] = {5, LogOpNo, 26, LogOpY, 5, 17, LogOpY, LogOpO};
inline const unsigned char kVal190_25[] = {5, LogOpNo, 26, LogOpY, 5, 17, LogOpY, LogOpO};
inline const unsigned char kVal190_26[] = {37, 14, LogOpNo, LogOpY, 4, LogOpNo, LogOpY, LogOpNo};
inline const char* const kInt190[] = {"S0", "S1", "S2", "S3", "S4", "S5", "S6", "S7", "S8", "S9", "S10", "S11", "S12", "S13", "S14", "S15", "F0", "F1", "F2", "F3", "MAXMIN_"};
inline const EcuacionLogica kEcu190[] = {
    {17, kVal190_0, 11, nullptr, 0, false, 0, nullptr, 0, nullptr, 0, nullptr, 0, false},
    {18, kVal190_1, 10, nullptr, 0, false, 0, nullptr, 0, nullptr, 0, nullptr, 0, false},
    {19, kVal190_2, 10, nullptr, 0, false, 0, nullptr, 0, nullptr, 0, nullptr, 0, false},
    {20, kVal190_3, 9, nullptr, 0, false, 0, nullptr, 0, nullptr, 0, nullptr, 0, false},
    {21, kVal190_4, 10, nullptr, 0, false, 0, nullptr, 0, nullptr, 0, nullptr, 0, false},
    {22, kVal190_5, 9, nullptr, 0, false, 0, nullptr, 0, nullptr, 0, nullptr, 0, false},
    {23, kVal190_6, 9, nullptr, 0, false, 0, nullptr, 0, nullptr, 0, nullptr, 0, false},
    {24, kVal190_7, 8, nullptr, 0, false, 0, nullptr, 0, nullptr, 0, nullptr, 0, false},
    {25, kVal190_8, 10, nullptr, 0, false, 0, nullptr, 0, nullptr, 0, nullptr, 0, false},
    {26, kVal190_9, 9, nullptr, 0, false, 0, nullptr, 0, nullptr, 0, nullptr, 0, false},
    {27, kVal190_10, 9, nullptr, 0, false, 0, nullptr, 0, nullptr, 0, nullptr, 0, false},
    {28, kVal190_11, 8, nullptr, 0, false, 0, nullptr, 0, nullptr, 0, nullptr, 0, false},
    {29, kVal190_12, 9, nullptr, 0, false, 0, nullptr, 0, nullptr, 0, nullptr, 0, false},
    {30, kVal190_13, 8, nullptr, 0, false, 0, nullptr, 0, nullptr, 0, nullptr, 0, false},
    {31, kVal190_14, 8, nullptr, 0, false, 0, nullptr, 0, nullptr, 0, nullptr, 0, false},
    {32, kVal190_15, 7, nullptr, 0, false, 0, nullptr, 0, nullptr, 0, nullptr, 0, false},
    {33, kVal190_16, 43, nullptr, 0, false, 1, kRel190_16, 1, kBor190_16, 5, kPon190_16, 4, false},
    {34, kVal190_17, 33, nullptr, 0, false, 1, kRel190_17, 1, kBor190_17, 5, kPon190_17, 4, false},
    {35, kVal190_18, 35, nullptr, 0, false, 1, kRel190_18, 1, kBor190_18, 5, kPon190_18, 4, false},
    {36, kVal190_19, 29, nullptr, 0, false, 1, kRel190_19, 1, kBor190_19, 5, kPon190_19, 4, false},
    {3, kVal190_20, 1, nullptr, 0, false, 0, nullptr, 0, nullptr, 0, nullptr, 0, false},
    {2, kVal190_21, 1, nullptr, 0, false, 0, nullptr, 0, nullptr, 0, nullptr, 0, false},
    {6, kVal190_22, 1, nullptr, 0, false, 0, nullptr, 0, nullptr, 0, nullptr, 0, false},
    {7, kVal190_23, 1, nullptr, 0, false, 0, nullptr, 0, nullptr, 0, nullptr, 0, false},
    {37, kVal190_24, 8, nullptr, 0, false, 0, nullptr, 0, nullptr, 0, nullptr, 0, false},
    {12, kVal190_25, 8, nullptr, 0, false, 0, nullptr, 0, nullptr, 0, nullptr, 0, false},
    {13, kVal190_26, 8, nullptr, 0, false, 0, nullptr, 0, nullptr, 0, nullptr, 0, false},
};
// 74xx192: Contador de decadas sincrono arriba/abajo con dos relojes (patillaje de la hoja CD74HC192)
inline const char* const kNom192[] = {"", "P1", "Q1", "Q0", "CPD", "CPU", "Q2", "Q3", "GND", "P3", "P2", "PL", "TCU", "TCD", "MR", "P0", "VCC"};
// internas: 17 DIR, 18 S0, 19 S1, 20 S2, 21 S3, 22 S4, 23 S5, 24 S6, 25 S7, 26 S8, 27 S9, 28 S10, 29 S11, 30 S12, 31 S13, 32 S14, 33 S15, 34 F0, 35 F1, 36 F2, 37 F3
inline const unsigned char kVal192_0[] = {5, LogOpNo};
inline const unsigned char kRel192_0[] = {5, 4, LogOpY, LogOpNo};
inline const unsigned char kVal192_1[] = {37, LogOpNo, 36, LogOpNo, LogOpY, 35, LogOpNo, LogOpY, 34, LogOpNo, LogOpY};
inline const unsigned char kVal192_2[] = {37, LogOpNo, 36, LogOpNo, LogOpY, 35, LogOpNo, LogOpY, 34, LogOpY};
inline const unsigned char kVal192_3[] = {37, LogOpNo, 36, LogOpNo, LogOpY, 35, LogOpY, 34, LogOpNo, LogOpY};
inline const unsigned char kVal192_4[] = {37, LogOpNo, 36, LogOpNo, LogOpY, 35, LogOpY, 34, LogOpY};
inline const unsigned char kVal192_5[] = {37, LogOpNo, 36, LogOpY, 35, LogOpNo, LogOpY, 34, LogOpNo, LogOpY};
inline const unsigned char kVal192_6[] = {37, LogOpNo, 36, LogOpY, 35, LogOpNo, LogOpY, 34, LogOpY};
inline const unsigned char kVal192_7[] = {37, LogOpNo, 36, LogOpY, 35, LogOpY, 34, LogOpNo, LogOpY};
inline const unsigned char kVal192_8[] = {37, LogOpNo, 36, LogOpY, 35, LogOpY, 34, LogOpY};
inline const unsigned char kVal192_9[] = {37, 36, LogOpNo, LogOpY, 35, LogOpNo, LogOpY, 34, LogOpNo, LogOpY};
inline const unsigned char kVal192_10[] = {37, 36, LogOpNo, LogOpY, 35, LogOpNo, LogOpY, 34, LogOpY};
inline const unsigned char kVal192_11[] = {37, 36, LogOpNo, LogOpY, 35, LogOpY, 34, LogOpNo, LogOpY};
inline const unsigned char kVal192_12[] = {37, 36, LogOpNo, LogOpY, 35, LogOpY, 34, LogOpY};
inline const unsigned char kVal192_13[] = {37, 36, LogOpY, 35, LogOpNo, LogOpY, 34, LogOpNo, LogOpY};
inline const unsigned char kVal192_14[] = {37, 36, LogOpY, 35, LogOpNo, LogOpY, 34, LogOpY};
inline const unsigned char kVal192_15[] = {37, 36, LogOpY, 35, LogOpY, 34, LogOpNo, LogOpY};
inline const unsigned char kVal192_16[] = {37, 36, LogOpY, 35, LogOpY, 34, LogOpY};
inline const unsigned char kVal192_17[] = {17, 18, 20, LogOpO, 22, LogOpO, 24, LogOpO, 26, LogOpO, 28, LogOpO, 30, LogOpO, 32, LogOpO, LogOpY, 17, LogOpNo, 18, 20, LogOpO, 22, LogOpO, 24, LogOpO, 26, LogOpO, 28, LogOpO, 30, LogOpO, 32, LogOpO, LogOpY, LogOpO};
inline const unsigned char kRel192_17[] = {5, 4, LogOpY};
inline const unsigned char kBor192_17[] = {14, 11, LogOpNo, 15, LogOpNo, LogOpY, LogOpO};
inline const unsigned char kPon192_17[] = {11, LogOpNo, 14, LogOpNo, LogOpY, 15, LogOpY};
inline const unsigned char kVal192_18[] = {17, 19, 20, LogOpO, 23, LogOpO, 24, LogOpO, LogOpY, 17, LogOpNo, 21, 22, LogOpO, 25, LogOpO, 26, LogOpO, 29, LogOpO, 30, LogOpO, 33, LogOpO, LogOpY, LogOpO};
inline const unsigned char kRel192_18[] = {5, 4, LogOpY};
inline const unsigned char kBor192_18[] = {14, 11, LogOpNo, 1, LogOpNo, LogOpY, LogOpO};
inline const unsigned char kPon192_18[] = {11, LogOpNo, 14, LogOpNo, LogOpY, 1, LogOpY};
inline const unsigned char kVal192_19[] = {17, 21, 22, LogOpO, 23, LogOpO, 24, LogOpO, 29, LogOpO, LogOpY, 17, LogOpNo, 23, 24, LogOpO, 25, LogOpO, 26, LogOpO, 31, LogOpO, 32, LogOpO, 33, LogOpO, LogOpY, LogOpO};
inline const unsigned char kRel192_19[] = {5, 4, LogOpY};
inline const unsigned char kBor192_19[] = {14, 11, LogOpNo, 10, LogOpNo, LogOpY, LogOpO};
inline const unsigned char kPon192_19[] = {11, LogOpNo, 14, LogOpNo, LogOpY, 10, LogOpY};
inline const unsigned char kVal192_20[] = {17, 25, 26, LogOpO, 28, LogOpO, 30, LogOpO, 32, LogOpO, LogOpY, 17, LogOpNo, 18, 27, LogOpO, 28, LogOpO, 29, LogOpO, LogOpY, LogOpO};
inline const unsigned char kRel192_20[] = {5, 4, LogOpY};
inline const unsigned char kBor192_20[] = {14, 11, LogOpNo, 9, LogOpNo, LogOpY, LogOpO};
inline const unsigned char kPon192_20[] = {11, LogOpNo, 14, LogOpNo, LogOpY, 9, LogOpY};
inline const unsigned char kVal192_21[] = {34};
inline const unsigned char kVal192_22[] = {35};
inline const unsigned char kVal192_23[] = {36};
inline const unsigned char kVal192_24[] = {37};
inline const unsigned char kVal192_25[] = {5, LogOpNo, 27, LogOpY, LogOpNo};
inline const unsigned char kVal192_26[] = {4, LogOpNo, 18, LogOpY, LogOpNo};
inline const char* const kInt192[] = {"DIR", "S0", "S1", "S2", "S3", "S4", "S5", "S6", "S7", "S8", "S9", "S10", "S11", "S12", "S13", "S14", "S15", "F0", "F1", "F2", "F3"};
inline const EcuacionLogica kEcu192[] = {
    {17, kVal192_0, 2, nullptr, 0, false, 3, kRel192_0, 4, nullptr, 0, nullptr, 0, false},
    {18, kVal192_1, 11, nullptr, 0, false, 0, nullptr, 0, nullptr, 0, nullptr, 0, false},
    {19, kVal192_2, 10, nullptr, 0, false, 0, nullptr, 0, nullptr, 0, nullptr, 0, false},
    {20, kVal192_3, 10, nullptr, 0, false, 0, nullptr, 0, nullptr, 0, nullptr, 0, false},
    {21, kVal192_4, 9, nullptr, 0, false, 0, nullptr, 0, nullptr, 0, nullptr, 0, false},
    {22, kVal192_5, 10, nullptr, 0, false, 0, nullptr, 0, nullptr, 0, nullptr, 0, false},
    {23, kVal192_6, 9, nullptr, 0, false, 0, nullptr, 0, nullptr, 0, nullptr, 0, false},
    {24, kVal192_7, 9, nullptr, 0, false, 0, nullptr, 0, nullptr, 0, nullptr, 0, false},
    {25, kVal192_8, 8, nullptr, 0, false, 0, nullptr, 0, nullptr, 0, nullptr, 0, false},
    {26, kVal192_9, 10, nullptr, 0, false, 0, nullptr, 0, nullptr, 0, nullptr, 0, false},
    {27, kVal192_10, 9, nullptr, 0, false, 0, nullptr, 0, nullptr, 0, nullptr, 0, false},
    {28, kVal192_11, 9, nullptr, 0, false, 0, nullptr, 0, nullptr, 0, nullptr, 0, false},
    {29, kVal192_12, 8, nullptr, 0, false, 0, nullptr, 0, nullptr, 0, nullptr, 0, false},
    {30, kVal192_13, 9, nullptr, 0, false, 0, nullptr, 0, nullptr, 0, nullptr, 0, false},
    {31, kVal192_14, 8, nullptr, 0, false, 0, nullptr, 0, nullptr, 0, nullptr, 0, false},
    {32, kVal192_15, 8, nullptr, 0, false, 0, nullptr, 0, nullptr, 0, nullptr, 0, false},
    {33, kVal192_16, 7, nullptr, 0, false, 0, nullptr, 0, nullptr, 0, nullptr, 0, false},
    {34, kVal192_17, 36, nullptr, 0, false, 1, kRel192_17, 3, kBor192_17, 7, kPon192_17, 7, false},
    {35, kVal192_18, 26, nullptr, 0, false, 1, kRel192_18, 3, kBor192_18, 7, kPon192_18, 7, false},
    {36, kVal192_19, 28, nullptr, 0, false, 1, kRel192_19, 3, kBor192_19, 7, kPon192_19, 7, false},
    {37, kVal192_20, 22, nullptr, 0, false, 1, kRel192_20, 3, kBor192_20, 7, kPon192_20, 7, false},
    {3, kVal192_21, 1, nullptr, 0, false, 0, nullptr, 0, nullptr, 0, nullptr, 0, false},
    {2, kVal192_22, 1, nullptr, 0, false, 0, nullptr, 0, nullptr, 0, nullptr, 0, false},
    {6, kVal192_23, 1, nullptr, 0, false, 0, nullptr, 0, nullptr, 0, nullptr, 0, false},
    {7, kVal192_24, 1, nullptr, 0, false, 0, nullptr, 0, nullptr, 0, nullptr, 0, false},
    {12, kVal192_25, 5, nullptr, 0, false, 0, nullptr, 0, nullptr, 0, nullptr, 0, false},
    {13, kVal192_26, 5, nullptr, 0, false, 0, nullptr, 0, nullptr, 0, nullptr, 0, false},
};
// 74xx4510: Contador de decadas arriba/abajo con carga (patillaje de la hoja CD4510B)
inline const char* const kNom4510[] = {"", "PE", "Q4", "P4", "P1", "CI", "Q1", "CO", "GND", "RST", "UD", "Q2", "P2", "P3", "Q3", "CLK", "VCC"};
// internas: 17 S0, 18 S1, 19 S2, 20 S3, 21 S4, 22 S5, 23 S6, 24 S7, 25 S8, 26 S9, 27 S10, 28 S11, 29 S12, 30 S13, 31 S14, 32 S15, 33 F1, 34 F2, 35 F3, 36 F4
inline const unsigned char kVal4510_0[] = {36, LogOpNo, 35, LogOpNo, LogOpY, 34, LogOpNo, LogOpY, 33, LogOpNo, LogOpY};
inline const unsigned char kVal4510_1[] = {36, LogOpNo, 35, LogOpNo, LogOpY, 34, LogOpNo, LogOpY, 33, LogOpY};
inline const unsigned char kVal4510_2[] = {36, LogOpNo, 35, LogOpNo, LogOpY, 34, LogOpY, 33, LogOpNo, LogOpY};
inline const unsigned char kVal4510_3[] = {36, LogOpNo, 35, LogOpNo, LogOpY, 34, LogOpY, 33, LogOpY};
inline const unsigned char kVal4510_4[] = {36, LogOpNo, 35, LogOpY, 34, LogOpNo, LogOpY, 33, LogOpNo, LogOpY};
inline const unsigned char kVal4510_5[] = {36, LogOpNo, 35, LogOpY, 34, LogOpNo, LogOpY, 33, LogOpY};
inline const unsigned char kVal4510_6[] = {36, LogOpNo, 35, LogOpY, 34, LogOpY, 33, LogOpNo, LogOpY};
inline const unsigned char kVal4510_7[] = {36, LogOpNo, 35, LogOpY, 34, LogOpY, 33, LogOpY};
inline const unsigned char kVal4510_8[] = {36, 35, LogOpNo, LogOpY, 34, LogOpNo, LogOpY, 33, LogOpNo, LogOpY};
inline const unsigned char kVal4510_9[] = {36, 35, LogOpNo, LogOpY, 34, LogOpNo, LogOpY, 33, LogOpY};
inline const unsigned char kVal4510_10[] = {36, 35, LogOpNo, LogOpY, 34, LogOpY, 33, LogOpNo, LogOpY};
inline const unsigned char kVal4510_11[] = {36, 35, LogOpNo, LogOpY, 34, LogOpY, 33, LogOpY};
inline const unsigned char kVal4510_12[] = {36, 35, LogOpY, 34, LogOpNo, LogOpY, 33, LogOpNo, LogOpY};
inline const unsigned char kVal4510_13[] = {36, 35, LogOpY, 34, LogOpNo, LogOpY, 33, LogOpY};
inline const unsigned char kVal4510_14[] = {36, 35, LogOpY, 34, LogOpY, 33, LogOpNo, LogOpY};
inline const unsigned char kVal4510_15[] = {36, 35, LogOpY, 34, LogOpY, 33, LogOpY};
inline const unsigned char kVal4510_16[] = {5, 33, LogOpY, 5, LogOpNo, 10, 17, 19, LogOpO, 21, LogOpO, 23, LogOpO, 25, LogOpO, LogOpY, 10, LogOpNo, 17, 19, LogOpO, 21, LogOpO, 23, LogOpO, 25, LogOpO, 27, LogOpO, 28, LogOpO, 29, LogOpO, 30, LogOpO, 31, LogOpO, 32, LogOpO, LogOpY, LogOpO, LogOpY, LogOpO};
inline const unsigned char kRel4510_16[] = {15};
inline const unsigned char kBor4510_16[] = {9, 1, 4, LogOpNo, LogOpY, LogOpO};
inline const unsigned char kPon4510_16[] = {1, 4, LogOpY, 9, LogOpNo, LogOpY};
inline const unsigned char kVal4510_17[] = {5, 34, LogOpY, 5, LogOpNo, 10, 18, 19, LogOpO, 22, LogOpO, 23, LogOpO, LogOpY, 10, LogOpNo, 20, 21, LogOpO, 24, LogOpO, 25, LogOpO, LogOpY, LogOpO, LogOpY, LogOpO};
inline const unsigned char kRel4510_17[] = {15};
inline const unsigned char kBor4510_17[] = {9, 1, 12, LogOpNo, LogOpY, LogOpO};
inline const unsigned char kPon4510_17[] = {1, 12, LogOpY, 9, LogOpNo, LogOpY};
inline const unsigned char kVal4510_18[] = {5, 35, LogOpY, 5, LogOpNo, 10, 20, 21, LogOpO, 22, LogOpO, 23, LogOpO, LogOpY, 10, LogOpNo, 22, 23, LogOpO, 24, LogOpO, 25, LogOpO, LogOpY, LogOpO, LogOpY, LogOpO};
inline const unsigned char kRel4510_18[] = {15};
inline const unsigned char kBor4510_18[] = {9, 1, 13, LogOpNo, LogOpY, LogOpO};
inline const unsigned char kPon4510_18[] = {1, 13, LogOpY, 9, LogOpNo, LogOpY};
inline const unsigned char kVal4510_19[] = {5, 36, LogOpY, 5, LogOpNo, 10, 24, 25, LogOpO, LogOpY, 10, LogOpNo, 17, 26, LogOpO, 27, LogOpO, 28, LogOpO, 29, LogOpO, 30, LogOpO, 31, LogOpO, 32, LogOpO, LogOpY, LogOpO, LogOpY, LogOpO};
inline const unsigned char kRel4510_19[] = {15};
inline const unsigned char kBor4510_19[] = {9, 1, 3, LogOpNo, LogOpY, LogOpO};
inline const unsigned char kPon4510_19[] = {1, 3, LogOpY, 9, LogOpNo, LogOpY};
inline const unsigned char kVal4510_20[] = {33};
inline const unsigned char kVal4510_21[] = {34};
inline const unsigned char kVal4510_22[] = {35};
inline const unsigned char kVal4510_23[] = {36};
inline const unsigned char kVal4510_24[] = {5, LogOpNo, 10, 26, LogOpY, 10, LogOpNo, 17, LogOpY, LogOpO, LogOpY, LogOpNo};
inline const char* const kInt4510[] = {"S0", "S1", "S2", "S3", "S4", "S5", "S6", "S7", "S8", "S9", "S10", "S11", "S12", "S13", "S14", "S15", "F1", "F2", "F3", "F4"};
inline const EcuacionLogica kEcu4510[] = {
    {17, kVal4510_0, 11, nullptr, 0, false, 0, nullptr, 0, nullptr, 0, nullptr, 0, false},
    {18, kVal4510_1, 10, nullptr, 0, false, 0, nullptr, 0, nullptr, 0, nullptr, 0, false},
    {19, kVal4510_2, 10, nullptr, 0, false, 0, nullptr, 0, nullptr, 0, nullptr, 0, false},
    {20, kVal4510_3, 9, nullptr, 0, false, 0, nullptr, 0, nullptr, 0, nullptr, 0, false},
    {21, kVal4510_4, 10, nullptr, 0, false, 0, nullptr, 0, nullptr, 0, nullptr, 0, false},
    {22, kVal4510_5, 9, nullptr, 0, false, 0, nullptr, 0, nullptr, 0, nullptr, 0, false},
    {23, kVal4510_6, 9, nullptr, 0, false, 0, nullptr, 0, nullptr, 0, nullptr, 0, false},
    {24, kVal4510_7, 8, nullptr, 0, false, 0, nullptr, 0, nullptr, 0, nullptr, 0, false},
    {25, kVal4510_8, 10, nullptr, 0, false, 0, nullptr, 0, nullptr, 0, nullptr, 0, false},
    {26, kVal4510_9, 9, nullptr, 0, false, 0, nullptr, 0, nullptr, 0, nullptr, 0, false},
    {27, kVal4510_10, 9, nullptr, 0, false, 0, nullptr, 0, nullptr, 0, nullptr, 0, false},
    {28, kVal4510_11, 8, nullptr, 0, false, 0, nullptr, 0, nullptr, 0, nullptr, 0, false},
    {29, kVal4510_12, 9, nullptr, 0, false, 0, nullptr, 0, nullptr, 0, nullptr, 0, false},
    {30, kVal4510_13, 8, nullptr, 0, false, 0, nullptr, 0, nullptr, 0, nullptr, 0, false},
    {31, kVal4510_14, 8, nullptr, 0, false, 0, nullptr, 0, nullptr, 0, nullptr, 0, false},
    {32, kVal4510_15, 7, nullptr, 0, false, 0, nullptr, 0, nullptr, 0, nullptr, 0, false},
    {33, kVal4510_16, 43, nullptr, 0, false, 1, kRel4510_16, 1, kBor4510_16, 6, kPon4510_16, 6, false},
    {34, kVal4510_17, 27, nullptr, 0, false, 1, kRel4510_17, 1, kBor4510_17, 6, kPon4510_17, 6, false},
    {35, kVal4510_18, 27, nullptr, 0, false, 1, kRel4510_18, 1, kBor4510_18, 6, kPon4510_18, 6, false},
    {36, kVal4510_19, 31, nullptr, 0, false, 1, kRel4510_19, 1, kBor4510_19, 6, kPon4510_19, 6, false},
    {6, kVal4510_20, 1, nullptr, 0, false, 0, nullptr, 0, nullptr, 0, nullptr, 0, false},
    {11, kVal4510_21, 1, nullptr, 0, false, 0, nullptr, 0, nullptr, 0, nullptr, 0, false},
    {14, kVal4510_22, 1, nullptr, 0, false, 0, nullptr, 0, nullptr, 0, nullptr, 0, false},
    {2, kVal4510_23, 1, nullptr, 0, false, 0, nullptr, 0, nullptr, 0, nullptr, 0, false},
    {7, kVal4510_24, 12, nullptr, 0, false, 0, nullptr, 0, nullptr, 0, nullptr, 0, false},
};
// 74xx4029: Contador binario o de decadas arriba/abajo con carga (patillaje de la hoja CD4029B)
inline const char* const kNom4029[] = {"", "PE", "Q4", "JAM4", "JAM1", "CI", "Q1", "CO", "GND", "BD", "UD", "Q2", "JAM2", "JAM3", "Q3", "CLK", "VCC"};
// internas: 17 S0, 18 S1, 19 S2, 20 S3, 21 S4, 22 S5, 23 S6, 24 S7, 25 S8, 26 S9, 27 S10, 28 S11, 29 S12, 30 S13, 31 S14, 32 S15, 33 F1, 34 F2, 35 F3, 36 F4
inline const unsigned char kVal4029_0[] = {36, LogOpNo, 35, LogOpNo, LogOpY, 34, LogOpNo, LogOpY, 33, LogOpNo, LogOpY};
inline const unsigned char kVal4029_1[] = {36, LogOpNo, 35, LogOpNo, LogOpY, 34, LogOpNo, LogOpY, 33, LogOpY};
inline const unsigned char kVal4029_2[] = {36, LogOpNo, 35, LogOpNo, LogOpY, 34, LogOpY, 33, LogOpNo, LogOpY};
inline const unsigned char kVal4029_3[] = {36, LogOpNo, 35, LogOpNo, LogOpY, 34, LogOpY, 33, LogOpY};
inline const unsigned char kVal4029_4[] = {36, LogOpNo, 35, LogOpY, 34, LogOpNo, LogOpY, 33, LogOpNo, LogOpY};
inline const unsigned char kVal4029_5[] = {36, LogOpNo, 35, LogOpY, 34, LogOpNo, LogOpY, 33, LogOpY};
inline const unsigned char kVal4029_6[] = {36, LogOpNo, 35, LogOpY, 34, LogOpY, 33, LogOpNo, LogOpY};
inline const unsigned char kVal4029_7[] = {36, LogOpNo, 35, LogOpY, 34, LogOpY, 33, LogOpY};
inline const unsigned char kVal4029_8[] = {36, 35, LogOpNo, LogOpY, 34, LogOpNo, LogOpY, 33, LogOpNo, LogOpY};
inline const unsigned char kVal4029_9[] = {36, 35, LogOpNo, LogOpY, 34, LogOpNo, LogOpY, 33, LogOpY};
inline const unsigned char kVal4029_10[] = {36, 35, LogOpNo, LogOpY, 34, LogOpY, 33, LogOpNo, LogOpY};
inline const unsigned char kVal4029_11[] = {36, 35, LogOpNo, LogOpY, 34, LogOpY, 33, LogOpY};
inline const unsigned char kVal4029_12[] = {36, 35, LogOpY, 34, LogOpNo, LogOpY, 33, LogOpNo, LogOpY};
inline const unsigned char kVal4029_13[] = {36, 35, LogOpY, 34, LogOpNo, LogOpY, 33, LogOpY};
inline const unsigned char kVal4029_14[] = {36, 35, LogOpY, 34, LogOpY, 33, LogOpNo, LogOpY};
inline const unsigned char kVal4029_15[] = {36, 35, LogOpY, 34, LogOpY, 33, LogOpY};
inline const unsigned char kVal4029_16[] = {5, 33, LogOpY, 5, LogOpNo, 9, 10, 17, 19, LogOpO, 21, LogOpO, 23, LogOpO, 25, LogOpO, 27, LogOpO, 29, LogOpO, 31, LogOpO, LogOpY, 10, LogOpNo, 17, 19, LogOpO, 21, LogOpO, 23, LogOpO, 25, LogOpO, 27, LogOpO, 29, LogOpO, 31, LogOpO, LogOpY, LogOpO, LogOpY, 9, LogOpNo, 10, 17, 19, LogOpO, 21, LogOpO, 23, LogOpO, 25, LogOpO, LogOpY, 10, LogOpNo, 17, 19, LogOpO, 21, LogOpO, 23, LogOpO, 25, LogOpO, 27, LogOpO, 28, LogOpO, 29, LogOpO, 30, LogOpO, 31, LogOpO, 32, LogOpO, LogOpY, LogOpO, LogOpY, LogOpO, LogOpY, LogOpO};
inline const unsigned char kRel4029_16[] = {15};
inline const unsigned char kBor4029_16[] = {1, 4, LogOpNo, LogOpY};
inline const unsigned char kPon4029_16[] = {1, 4, LogOpY};
inline const unsigned char kVal4029_17[] = {5, 34, LogOpY, 5, LogOpNo, 9, 10, 18, 19, LogOpO, 22, LogOpO, 23, LogOpO, 26, LogOpO, 27, LogOpO, 30, LogOpO, 31, LogOpO, LogOpY, 10, LogOpNo, 17, 20, LogOpO, 21, LogOpO, 24, LogOpO, 25, LogOpO, 28, LogOpO, 29, LogOpO, 32, LogOpO, LogOpY, LogOpO, LogOpY, 9, LogOpNo, 10, 18, 19, LogOpO, 22, LogOpO, 23, LogOpO, LogOpY, 10, LogOpNo, 20, 21, LogOpO, 24, LogOpO, 25, LogOpO, LogOpY, LogOpO, LogOpY, LogOpO, LogOpY, LogOpO};
inline const unsigned char kRel4029_17[] = {15};
inline const unsigned char kBor4029_17[] = {1, 12, LogOpNo, LogOpY};
inline const unsigned char kPon4029_17[] = {1, 12, LogOpY};
inline const unsigned char kVal4029_18[] = {5, 35, LogOpY, 5, LogOpNo, 9, 10, 20, 21, LogOpO, 22, LogOpO, 23, LogOpO, 28, LogOpO, 29, LogOpO, 30, LogOpO, 31, LogOpO, LogOpY, 10, LogOpNo, 17, 22, LogOpO, 23, LogOpO, 24, LogOpO, 25, LogOpO, 30, LogOpO, 31, LogOpO, 32, LogOpO, LogOpY, LogOpO, LogOpY, 9, LogOpNo, 10, 20, 21, LogOpO, 22, LogOpO, 23, LogOpO, LogOpY, 10, LogOpNo, 22, 23, LogOpO, 24, LogOpO, 25, LogOpO, LogOpY, LogOpO, LogOpY, LogOpO, LogOpY, LogOpO};
inline const unsigned char kRel4029_18[] = {15};
inline const unsigned char kBor4029_18[] = {1, 13, LogOpNo, LogOpY};
inline const unsigned char kPon4029_18[] = {1, 13, LogOpY};
inline const unsigned char kVal4029_19[] = {5, 36, LogOpY, 5, LogOpNo, 9, 10, 24, 25, LogOpO, 26, LogOpO, 27, LogOpO, 28, LogOpO, 29, LogOpO, 30, LogOpO, 31, LogOpO, LogOpY, 10, LogOpNo, 17, 26, LogOpO, 27, LogOpO, 28, LogOpO, 29, LogOpO, 30, LogOpO, 31, LogOpO, 32, LogOpO, LogOpY, LogOpO, LogOpY, 9, LogOpNo, 10, 24, 25, LogOpO, LogOpY, 10, LogOpNo, 17, 26, LogOpO, 27, LogOpO, 28, LogOpO, 29, LogOpO, 30, LogOpO, 31, LogOpO, 32, LogOpO, LogOpY, LogOpO, LogOpY, LogOpO, LogOpY, LogOpO};
inline const unsigned char kRel4029_19[] = {15};
inline const unsigned char kBor4029_19[] = {1, 3, LogOpNo, LogOpY};
inline const unsigned char kPon4029_19[] = {1, 3, LogOpY};
inline const unsigned char kVal4029_20[] = {33};
inline const unsigned char kVal4029_21[] = {34};
inline const unsigned char kVal4029_22[] = {35};
inline const unsigned char kVal4029_23[] = {36};
inline const unsigned char kVal4029_24[] = {5, LogOpNo, 10, 9, 32, LogOpY, 9, LogOpNo, 26, LogOpY, LogOpO, LogOpY, 10, LogOpNo, 17, LogOpY, LogOpO, LogOpY, LogOpNo};
inline const char* const kInt4029[] = {"S0", "S1", "S2", "S3", "S4", "S5", "S6", "S7", "S8", "S9", "S10", "S11", "S12", "S13", "S14", "S15", "F1", "F2", "F3", "F4"};
inline const EcuacionLogica kEcu4029[] = {
    {17, kVal4029_0, 11, nullptr, 0, false, 0, nullptr, 0, nullptr, 0, nullptr, 0, false},
    {18, kVal4029_1, 10, nullptr, 0, false, 0, nullptr, 0, nullptr, 0, nullptr, 0, false},
    {19, kVal4029_2, 10, nullptr, 0, false, 0, nullptr, 0, nullptr, 0, nullptr, 0, false},
    {20, kVal4029_3, 9, nullptr, 0, false, 0, nullptr, 0, nullptr, 0, nullptr, 0, false},
    {21, kVal4029_4, 10, nullptr, 0, false, 0, nullptr, 0, nullptr, 0, nullptr, 0, false},
    {22, kVal4029_5, 9, nullptr, 0, false, 0, nullptr, 0, nullptr, 0, nullptr, 0, false},
    {23, kVal4029_6, 9, nullptr, 0, false, 0, nullptr, 0, nullptr, 0, nullptr, 0, false},
    {24, kVal4029_7, 8, nullptr, 0, false, 0, nullptr, 0, nullptr, 0, nullptr, 0, false},
    {25, kVal4029_8, 10, nullptr, 0, false, 0, nullptr, 0, nullptr, 0, nullptr, 0, false},
    {26, kVal4029_9, 9, nullptr, 0, false, 0, nullptr, 0, nullptr, 0, nullptr, 0, false},
    {27, kVal4029_10, 9, nullptr, 0, false, 0, nullptr, 0, nullptr, 0, nullptr, 0, false},
    {28, kVal4029_11, 8, nullptr, 0, false, 0, nullptr, 0, nullptr, 0, nullptr, 0, false},
    {29, kVal4029_12, 9, nullptr, 0, false, 0, nullptr, 0, nullptr, 0, nullptr, 0, false},
    {30, kVal4029_13, 8, nullptr, 0, false, 0, nullptr, 0, nullptr, 0, nullptr, 0, false},
    {31, kVal4029_14, 8, nullptr, 0, false, 0, nullptr, 0, nullptr, 0, nullptr, 0, false},
    {32, kVal4029_15, 7, nullptr, 0, false, 0, nullptr, 0, nullptr, 0, nullptr, 0, false},
    {33, kVal4029_16, 85, nullptr, 0, false, 1, kRel4029_16, 1, kBor4029_16, 4, kPon4029_16, 3, false},
    {34, kVal4029_17, 69, nullptr, 0, false, 1, kRel4029_17, 1, kBor4029_17, 4, kPon4029_17, 3, false},
    {35, kVal4029_18, 69, nullptr, 0, false, 1, kRel4029_18, 1, kBor4029_18, 4, kPon4029_18, 3, false},
    {36, kVal4029_19, 73, nullptr, 0, false, 1, kRel4029_19, 1, kBor4029_19, 4, kPon4029_19, 3, false},
    {6, kVal4029_20, 1, nullptr, 0, false, 0, nullptr, 0, nullptr, 0, nullptr, 0, false},
    {11, kVal4029_21, 1, nullptr, 0, false, 0, nullptr, 0, nullptr, 0, nullptr, 0, false},
    {14, kVal4029_22, 1, nullptr, 0, false, 0, nullptr, 0, nullptr, 0, nullptr, 0, false},
    {2, kVal4029_23, 1, nullptr, 0, false, 0, nullptr, 0, nullptr, 0, nullptr, 0, false},
    {7, kVal4029_24, 19, nullptr, 0, false, 0, nullptr, 0, nullptr, 0, nullptr, 0, false},
};
// 74xx90: Contador de decadas asincrono (un divisor por 2 y uno por 5) (patillaje de la hoja SN74LS90)
inline const char* const kNom90[] = {"", "CKB", "R01", "R02", "", "VCC", "R91", "R92", "QC", "QB", "GND", "QD", "QA", "", "CKA"};
// internas: 15 FA, 16 FB, 17 FC, 18 FD
inline const unsigned char kVal90_0[] = {15, LogOpNo};
inline const unsigned char kRel90_0[] = {14};
inline const unsigned char kBor90_0[] = {2, 3, LogOpY};
inline const unsigned char kPon90_0[] = {6, 7, LogOpY};
inline const unsigned char kVal90_1[] = {16, LogOpNo, 18, LogOpNo, LogOpY};
inline const unsigned char kRel90_1[] = {1};
inline const unsigned char kBor90_1[] = {2, 3, LogOpY, 6, 7, LogOpY, LogOpO};
inline const unsigned char kVal90_2[] = {17, 16, LogOpXo};
inline const unsigned char kRel90_2[] = {1};
inline const unsigned char kBor90_2[] = {2, 3, LogOpY, 6, 7, LogOpY, LogOpO};
inline const unsigned char kVal90_3[] = {16, 17, LogOpY};
inline const unsigned char kRel90_3[] = {1};
inline const unsigned char kBor90_3[] = {2, 3, LogOpY, 6, 7, LogOpY, LogOpO};
inline const unsigned char kPon90_3[] = {6, 7, LogOpY};
inline const unsigned char kVal90_4[] = {15};
inline const unsigned char kVal90_5[] = {16};
inline const unsigned char kVal90_6[] = {17};
inline const unsigned char kVal90_7[] = {18};
inline const char* const kInt90[] = {"FA", "FB", "FC", "FD"};
inline const EcuacionLogica kEcu90[] = {
    {15, kVal90_0, 2, nullptr, 0, false, 2, kRel90_0, 1, kBor90_0, 3, kPon90_0, 3, false},
    {16, kVal90_1, 5, nullptr, 0, false, 2, kRel90_1, 1, kBor90_1, 7, nullptr, 0, false},
    {17, kVal90_2, 3, nullptr, 0, false, 2, kRel90_2, 1, kBor90_2, 7, nullptr, 0, false},
    {18, kVal90_3, 3, nullptr, 0, false, 2, kRel90_3, 1, kBor90_3, 7, kPon90_3, 3, false},
    {12, kVal90_4, 1, nullptr, 0, false, 0, nullptr, 0, nullptr, 0, nullptr, 0, false},
    {9, kVal90_5, 1, nullptr, 0, false, 0, nullptr, 0, nullptr, 0, nullptr, 0, false},
    {8, kVal90_6, 1, nullptr, 0, false, 0, nullptr, 0, nullptr, 0, nullptr, 0, false},
    {11, kVal90_7, 1, nullptr, 0, false, 0, nullptr, 0, nullptr, 0, nullptr, 0, false},
};
// 74xx390: 2 x contador de decadas asincrono (divisores por 2 y por 5) (patillaje de la hoja CD74HC390)
inline const char* const kNom390[] = {"", "1CLKA", "1CLR", "1QA", "1CLKB", "1QB", "1QC", "1QD", "GND", "2QD", "2QC", "2QB", "2CLKB", "2QA", "2CLR", "2CLKA", "VCC"};
// internas: 17 1FA, 18 1FB, 19 1FC, 20 1FD, 21 2FA, 22 2FB, 23 2FC, 24 2FD
inline const unsigned char kVal390_0[] = {17, LogOpNo};
inline const unsigned char kRel390_0[] = {1};
inline const unsigned char kBor390_0[] = {2};
inline const unsigned char kVal390_1[] = {18, LogOpNo, 20, LogOpNo, LogOpY};
inline const unsigned char kRel390_1[] = {4};
inline const unsigned char kBor390_1[] = {2};
inline const unsigned char kVal390_2[] = {19, 18, LogOpXo};
inline const unsigned char kRel390_2[] = {4};
inline const unsigned char kBor390_2[] = {2};
inline const unsigned char kVal390_3[] = {18, 19, LogOpY};
inline const unsigned char kRel390_3[] = {4};
inline const unsigned char kBor390_3[] = {2};
inline const unsigned char kVal390_4[] = {17};
inline const unsigned char kVal390_5[] = {18};
inline const unsigned char kVal390_6[] = {19};
inline const unsigned char kVal390_7[] = {20};
inline const unsigned char kVal390_8[] = {21, LogOpNo};
inline const unsigned char kRel390_8[] = {15};
inline const unsigned char kBor390_8[] = {14};
inline const unsigned char kVal390_9[] = {22, LogOpNo, 24, LogOpNo, LogOpY};
inline const unsigned char kRel390_9[] = {12};
inline const unsigned char kBor390_9[] = {14};
inline const unsigned char kVal390_10[] = {23, 22, LogOpXo};
inline const unsigned char kRel390_10[] = {12};
inline const unsigned char kBor390_10[] = {14};
inline const unsigned char kVal390_11[] = {22, 23, LogOpY};
inline const unsigned char kRel390_11[] = {12};
inline const unsigned char kBor390_11[] = {14};
inline const unsigned char kVal390_12[] = {21};
inline const unsigned char kVal390_13[] = {22};
inline const unsigned char kVal390_14[] = {23};
inline const unsigned char kVal390_15[] = {24};
inline const char* const kInt390[] = {"1FA", "1FB", "1FC", "1FD", "2FA", "2FB", "2FC", "2FD"};
inline const EcuacionLogica kEcu390[] = {
    {17, kVal390_0, 2, nullptr, 0, false, 2, kRel390_0, 1, kBor390_0, 1, nullptr, 0, false},
    {18, kVal390_1, 5, nullptr, 0, false, 2, kRel390_1, 1, kBor390_1, 1, nullptr, 0, false},
    {19, kVal390_2, 3, nullptr, 0, false, 2, kRel390_2, 1, kBor390_2, 1, nullptr, 0, false},
    {20, kVal390_3, 3, nullptr, 0, false, 2, kRel390_3, 1, kBor390_3, 1, nullptr, 0, false},
    {3, kVal390_4, 1, nullptr, 0, false, 0, nullptr, 0, nullptr, 0, nullptr, 0, false},
    {5, kVal390_5, 1, nullptr, 0, false, 0, nullptr, 0, nullptr, 0, nullptr, 0, false},
    {6, kVal390_6, 1, nullptr, 0, false, 0, nullptr, 0, nullptr, 0, nullptr, 0, false},
    {7, kVal390_7, 1, nullptr, 0, false, 0, nullptr, 0, nullptr, 0, nullptr, 0, false},
    {21, kVal390_8, 2, nullptr, 0, false, 2, kRel390_8, 1, kBor390_8, 1, nullptr, 0, false},
    {22, kVal390_9, 5, nullptr, 0, false, 2, kRel390_9, 1, kBor390_9, 1, nullptr, 0, false},
    {23, kVal390_10, 3, nullptr, 0, false, 2, kRel390_10, 1, kBor390_10, 1, nullptr, 0, false},
    {24, kVal390_11, 3, nullptr, 0, false, 2, kRel390_11, 1, kBor390_11, 1, nullptr, 0, false},
    {13, kVal390_12, 1, nullptr, 0, false, 0, nullptr, 0, nullptr, 0, nullptr, 0, false},
    {11, kVal390_13, 1, nullptr, 0, false, 0, nullptr, 0, nullptr, 0, nullptr, 0, false},
    {10, kVal390_14, 1, nullptr, 0, false, 0, nullptr, 0, nullptr, 0, nullptr, 0, false},
    {9, kVal390_15, 1, nullptr, 0, false, 0, nullptr, 0, nullptr, 0, nullptr, 0, false},
};

inline const FuncionLogica kFuncionesLogica[] = {
    {"00", "4 x NAND de 2 entradas", "SN74HC00", 14, kNom00, 14, 7, false, false, kPue00, 4, nullptr, 0, 0, nullptr, nullptr, 0, nullptr, 0},
    {"02", "4 x NOR de 2 entradas", "SN74HC02", 14, kNom02, 14, 7, false, false, kPue02, 4, nullptr, 0, 0, nullptr, nullptr, 0, nullptr, 0},
    {"03", "4 x NAND de 2 entradas, salida abierta", "SN74HC03", 14, kNom03, 14, 7, true, false, kPue03, 4, nullptr, 0, 0, nullptr, nullptr, 0, nullptr, 0},
    {"04", "6 x inversor", "SN74HC04", 14, kNom04, 14, 7, false, false, kPue04, 6, nullptr, 0, 0, nullptr, nullptr, 0, nullptr, 0},
    {"05", "6 x inversor, salida abierta", "SN74HC05", 14, kNom05, 14, 7, true, false, kPue05, 6, nullptr, 0, 0, nullptr, nullptr, 0, nullptr, 0},
    {"08", "4 x AND de 2 entradas", "SN74HC08", 14, kNom08, 14, 7, false, false, kPue08, 4, nullptr, 0, 0, nullptr, nullptr, 0, nullptr, 0},
    {"10", "3 x NAND de 3 entradas", "SN74HC10", 14, kNom10, 14, 7, false, false, kPue10, 3, nullptr, 0, 0, nullptr, nullptr, 0, nullptr, 0},
    {"11", "3 x AND de 3 entradas", "SN74HC11", 14, kNom11, 14, 7, false, false, kPue11, 3, nullptr, 0, 0, nullptr, nullptr, 0, nullptr, 0},
    {"14", "6 x inversor Schmitt", "SN74HC14", 14, kNom14, 14, 7, false, true, kPue14, 6, nullptr, 0, 0, nullptr, nullptr, 0, nullptr, 0},
    {"20", "2 x NAND de 4 entradas", "SN74HC20", 14, kNom20, 14, 7, false, false, kPue20, 2, nullptr, 0, 0, nullptr, nullptr, 0, nullptr, 0},
    {"27", "3 x NOR de 3 entradas", "SN74HC27", 14, kNom27, 14, 7, false, false, kPue27, 3, nullptr, 0, 0, nullptr, nullptr, 0, nullptr, 0},
    {"32", "4 x OR de 2 entradas", "SN74HC32", 14, kNom32, 14, 7, false, false, kPue32, 4, nullptr, 0, 0, nullptr, nullptr, 0, nullptr, 0},
    {"86", "4 x XOR de 2 entradas", "SN74HC86", 14, kNom86, 14, 7, false, false, kPue86, 4, nullptr, 0, 0, nullptr, nullptr, 0, nullptr, 0},
    {"125", "4 x buffer de tres estados, OE activo a nivel bajo", "SN74HC125", 14, kNom125, 14, 7, false, false, kPue125, 4, nullptr, 0, 0, nullptr, nullptr, 0, nullptr, 0},
    {"126", "4 x buffer de tres estados, OE activo a nivel alto", "SN74HC126", 14, kNom126, 14, 7, false, false, kPue126, 4, nullptr, 0, 0, nullptr, nullptr, 0, nullptr, 0},
    {"132", "4 x NAND Schmitt de 2 entradas", "SN74HC132", 14, kNom132, 14, 7, false, true, kPue132, 4, nullptr, 0, 0, nullptr, nullptr, 0, nullptr, 0},
    {"42", "Decodificador BCD a decimal", "SN74HC42", 16, kNom42, 16, 8, false, false, nullptr, 0, kEcu42, 10, 0, nullptr, nullptr, 0, nullptr, 0},
    {"85", "Comparador de magnitud de 4 bits", "CD74HC85", 16, kNom85, 16, 8, false, false, nullptr, 0, kEcu85, 10, 7, kInt85, nullptr, 0, nullptr, 0},
    {"138", "Decodificador de 3 a 8 lineas", "SN74HC138", 16, kNom138, 16, 8, false, false, nullptr, 0, kEcu138, 9, 1, kInt138, nullptr, 0, nullptr, 0},
    {"139", "2 x decodificador de 2 a 4 lineas", "SN74HC139", 16, kNom139, 16, 8, false, false, nullptr, 0, kEcu139, 8, 0, nullptr, nullptr, 0, nullptr, 0},
    {"151", "Multiplexor de 8 a 1 con salidas complementarias", "SN74HC151", 16, kNom151, 16, 8, false, false, nullptr, 0, kEcu151, 3, 1, kInt151, nullptr, 0, nullptr, 0},
    {"153", "2 x multiplexor de 4 a 1", "SN74HC153", 16, kNom153, 16, 8, false, false, nullptr, 0, kEcu153, 2, 0, nullptr, nullptr, 0, nullptr, 0},
    {"157", "4 x multiplexor de 2 a 1", "SN74HC157", 16, kNom157, 16, 8, false, false, nullptr, 0, kEcu157, 4, 0, nullptr, nullptr, 0, nullptr, 0},
    {"158", "4 x multiplexor de 2 a 1, salidas invertidas", "SN74HC158", 16, kNom158, 16, 8, false, false, nullptr, 0, kEcu158, 4, 0, nullptr, nullptr, 0, nullptr, 0},
    {"244", "2 x 4 buffers de tres estados, OE activo a nivel bajo", "SN74HC244", 20, kNom244, 20, 10, false, false, nullptr, 0, kEcu244, 8, 0, nullptr, nullptr, 0, nullptr, 0},
    {"245", "Transceptor de 8 bits de tres estados", "SN74HC245", 20, kNom245, 20, 10, false, false, nullptr, 0, kEcu245, 16, 0, nullptr, nullptr, 0, nullptr, 0},
    {"280", "Generador y comprobador de paridad de 9 bits", "CD74HC280", 14, kNom280, 14, 7, false, false, nullptr, 0, kEcu280, 3, 1, kInt280, nullptr, 0, nullptr, 0},
    {"283", "Sumador binario de 4 bits con acarreo rapido", "CD74HC283", 16, kNom283, 16, 8, false, false, nullptr, 0, kEcu283, 8, 3, kInt283, nullptr, 0, nullptr, 0},
    {"541", "8 buffers de tres estados, dos OE activos a nivel bajo", "SN74HC541", 20, kNom541, 20, 10, false, false, nullptr, 0, kEcu541, 8, 0, nullptr, nullptr, 0, nullptr, 0},
    {"74", "2 x biestable D con puesta a 1 y a 0", "SN74HC74", 14, kNom74, 14, 7, false, false, nullptr, 0, kEcu74, 6, 2, kInt74, nullptr, 0, nullptr, 0},
    {"112", "2 x biestable JK por flanco de bajada, con puesta a 1 y a 0", "SN74HC112", 16, kNom112, 16, 8, false, false, nullptr, 0, kEcu112, 6, 2, kInt112, nullptr, 0, nullptr, 0},
    {"164", "Registro de desplazamiento de 8 bits, entrada serie y salida paralelo", "SN74HC164", 14, kNom164, 14, 7, false, false, nullptr, 0, kEcu164, 16, 8, kInt164, nullptr, 0, nullptr, 0},
    {"165", "Registro de desplazamiento de 8 bits, entrada paralelo y salida serie", "SN74HC165", 16, kNom165, 16, 8, false, false, nullptr, 0, kEcu165, 10, 8, kInt165, nullptr, 0, nullptr, 0},
    {"174", "6 x biestable D con borrado comun", "SN74HC174", 16, kNom174, 16, 8, false, false, nullptr, 0, kEcu174, 12, 6, kInt174, nullptr, 0, nullptr, 0},
    {"273", "8 x biestable D con borrado comun", "SN74HC273", 20, kNom273, 20, 10, false, false, nullptr, 0, kEcu273, 16, 8, kInt273, nullptr, 0, nullptr, 0},
    {"373", "8 x cerrojo D transparente, salidas de tres estados", "SN74HC373", 20, kNom373, 20, 10, false, false, nullptr, 0, kEcu373, 16, 8, kInt373, nullptr, 0, nullptr, 0},
    {"374", "8 x biestable D, salidas de tres estados", "SN74HC374", 20, kNom374, 20, 10, false, false, nullptr, 0, kEcu374, 16, 8, kInt374, nullptr, 0, nullptr, 0},
    {"573", "8 x cerrojo D transparente, salidas de tres estados (patillaje de bus)", "SN74HC573A", 20, kNom573, 20, 10, false, false, nullptr, 0, kEcu573, 16, 8, kInt573, nullptr, 0, nullptr, 0},
    {"574", "8 x biestable D, salidas de tres estados (patillaje de bus)", "SN74HC574", 20, kNom574, 20, 10, false, false, nullptr, 0, kEcu574, 16, 8, kInt574, nullptr, 0, nullptr, 0},
    {"595", "Registro de desplazamiento de 8 bits con registro de salida de tres estados", "SN74HC595", 16, kNom595, 16, 8, false, false, nullptr, 0, kEcu595, 25, 16, kInt595, nullptr, 0, nullptr, 0},
    {"161", "Contador binario sincrono de 4 bits, borrado asincrono", "SN74HC161", 16, kNom161, 16, 8, false, false, nullptr, 0, kEcu161, 13, 8, kInt161, nullptr, 0, nullptr, 0},
    {"163", "Contador binario sincrono de 4 bits, borrado sincrono", "SN74HC163", 16, kNom163, 16, 8, false, false, nullptr, 0, kEcu163, 13, 8, kInt163, nullptr, 0, nullptr, 0},
    {"393", "2 x contador binario asincrono de 4 bits", "SN74HC393", 14, kNom393, 14, 7, false, false, nullptr, 0, kEcu393, 16, 8, kInt393, nullptr, 0, nullptr, 0},
    {"4017", "Contador Johnson de decadas con 10 salidas decodificadas", "CD74HC4017", 16, kNom4017, 16, 8, false, false, nullptr, 0, kEcu4017, 16, 5, kInt4017, nullptr, 0, nullptr, 0},
    {"47", "Decodificador BCD a 7 segmentos, salidas abiertas activas a nivel bajo", "SN74LS47", 16, kNom47, 16, 8, false, false, nullptr, 0, kEcu47, 24, 16, kInt47, kEsp47, 8, kEle47, 8},
    {"247", "Decodificador BCD a 7 segmentos, salidas abiertas activas a nivel bajo, 6 y 9 con cola", "SN74LS247", 16, kNom247, 16, 8, false, false, nullptr, 0, kEcu247, 24, 16, kInt247, kEsp247, 8, kEle247, 8},
    {"48", "Decodificador BCD a 7 segmentos, salidas activas a nivel alto con pull-up", "SN74LS47", 16, kNom48, 16, 8, false, false, nullptr, 0, kEcu48, 24, 16, kInt48, kEsp48, 8, kEle48, 8},
    {"248", "Decodificador BCD a 7 segmentos, salidas activas a nivel alto con pull-up, 6 y 9 con cola", "SN74LS247", 16, kNom248, 16, 8, false, false, nullptr, 0, kEcu248, 24, 16, kInt248, kEsp248, 8, kEle248, 8},
    {"49", "Decodificador BCD a 7 segmentos, salidas abiertas activas a nivel alto", "SN74LS47", 14, kNom49, 14, 7, false, false, nullptr, 0, kEcu49, 23, 16, kInt49, kEsp49, 7, kEle49, 7},
    {"4511", "Cerrojo y decodificador BCD a 7 segmentos, salidas activas a nivel alto", "CD74HC4511", 16, kNom4511, 16, 8, false, false, nullptr, 0, kEcu4511, 27, 20, kInt4511, nullptr, 0, kEle4511, 7},
    {"4543", "Cerrojo y decodificador BCD a 7 segmentos para LCD", "CD74HC4543", 16, kNom4543, 16, 8, false, false, nullptr, 0, kEcu4543, 27, 20, kInt4543, nullptr, 0, nullptr, 0},
    {"4026", "Contador de decadas con decodificador de 7 segmentos y habilitacion del display", "CD4026B", 16, kNom4026, 16, 8, false, false, nullptr, 0, kEcu4026, 25, 15, kInt4026, nullptr, 0, nullptr, 0},
    {"4033", "Contador de decadas con decodificador de 7 segmentos y apagado de ceros", "CD4026B", 16, kNom4033, 16, 8, false, false, nullptr, 0, kEcu4033, 24, 15, kInt4033, nullptr, 0, nullptr, 0},
    {"160", "Contador de decadas sincrono, borrado asincrono", "SN74LS161A", 16, kNom160, 16, 8, false, false, nullptr, 0, kEcu160, 10, 5, kInt160, nullptr, 0, nullptr, 0},
    {"162", "Contador de decadas sincrono, borrado sincrono", "SN74LS161A", 16, kNom162, 16, 8, false, false, nullptr, 0, kEcu162, 10, 5, kInt162, nullptr, 0, nullptr, 0},
    {"4518", "2 x contador de decadas sincrono", "CD74HC4518", 16, kNom4518, 16, 8, false, false, nullptr, 0, kEcu4518, 16, 8, kInt4518, nullptr, 0, nullptr, 0},
    {"190", "Contador de decadas sincrono arriba/abajo, carga asincrona", "CD74HC190", 16, kNom190, 16, 8, false, false, nullptr, 0, kEcu190, 27, 21, kInt190, nullptr, 0, nullptr, 0},
    {"192", "Contador de decadas sincrono arriba/abajo con dos relojes", "CD74HC192", 16, kNom192, 16, 8, false, false, nullptr, 0, kEcu192, 27, 21, kInt192, nullptr, 0, nullptr, 0},
    {"4510", "Contador de decadas arriba/abajo con carga", "CD4510B", 16, kNom4510, 16, 8, false, false, nullptr, 0, kEcu4510, 25, 20, kInt4510, nullptr, 0, nullptr, 0},
    {"4029", "Contador binario o de decadas arriba/abajo con carga", "CD4029B", 16, kNom4029, 16, 8, false, false, nullptr, 0, kEcu4029, 25, 20, kInt4029, nullptr, 0, nullptr, 0},
    {"90", "Contador de decadas asincrono (un divisor por 2 y uno por 5)", "SN74LS90", 14, kNom90, 5, 10, false, false, nullptr, 0, kEcu90, 8, 4, kInt90, nullptr, 0, nullptr, 0},
    {"390", "2 x contador de decadas asincrono (divisores por 2 y por 5)", "CD74HC390", 16, kNom390, 16, 8, false, false, nullptr, 0, kEcu390, 16, 8, kInt390, nullptr, 0, nullptr, 0},
};
inline constexpr unsigned kNFuncionesLogica = 62;

} // namespace stm32
#endif // STM32_PARTS_LOGICA_TABLA_H
