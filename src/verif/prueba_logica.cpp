// =============================================================================
// prueba_logica.cpp — La pieza `Logica` (fase L1 de doc/analisis_logica_7400.md)
//
// Un programa aparte, como `make serie` o `make gui-proto`: monta chips sueltos
// sobre nodos analógicos, sin MCU, y los mira. Las tres cifras de
// verif/invariantes.txt no se enteran de que existe.
//
//   make -f Makefile.mcu-sim logica
//
// Lo que comprueba (§8, L1 del análisis):
//
//   1. LAS TABLAS DE VERDAD, exhaustivas: cada función de la tabla en cada
//      familia, todas las combinaciones de entradas de cada puerta (y de su
//      OE, si la tiene).
//   2. LOS CASOS DE §3.1, con los números de la ficha: LS -> HC a 5 V es X y
//      LS -> HCT es 1; el fan-out de 20 entradas LS; LVC a 3,3 V -> HC a 5 V
//      es X; 5 V en un LVC a 3,3 V vale y en un HC a 3,3 V es una alarma; una
//      entrada al aire, X en CMOS y 1 en TTL; y el umbral típico.
//   3. EL RETARDO: tPLH al subir y tPHL al bajar, interpolados en VCC entre
//      las filas de la hoja; y un pulso más corto que el retardo no pasa.
//   4. UN LAZO: el biestable SR de dos NAND.
//   5. LA ALIMENTACIÓN: sin VCC todo es Z; fuera de rango, la alarma.
//   6. LO QUE SE OBSERVA: «conmutando» con un reloj de 1 MHz, Schmitt, colector
//      abierto en un bus.
//   7. EL XML: la pieza desde una placa, por nombre y por número de patilla, y
//      los errores de la ficha.
//
// Código de salida 0 si todo va bien.
// =============================================================================
#include <systemc>
#include <algorithm>
#include <cstdlib>
#include <cmath>
#include <cstring>
#include <cstdio>
#include <map>
#include <memory>
#include <string>
#include <vector>

#include "../parts/netlist_parts.h"
#include "../parts/netlist_xml.h"

using namespace stm32;
using sc_core::sc_time;
using sc_core::SC_NS;
using sc_core::SC_US;
using sc_core::SC_MS;

static unsigned g_ok = 0, g_mal = 0;
static bool comprueba(bool c, const std::string& que) {
    (c ? g_ok : g_mal)++;
    std::printf("  [%s] %s\n", c ? "OK  " : "FALLO", que.c_str());
    return c;
}
static void grupo(const char* t) { std::printf("%s\n", t); }

// --- El banco: nodos y fuentes ---------------------------------------------
static std::vector<std::unique_ptr<AnalogNet>> g_nodos;
static unsigned g_n = 0;
static AnalogNet* nodo() {
    g_nodos.emplace_back(new AnalogNet(("n" + std::to_string(++g_n)).c_str()));
    return g_nodos.back().get();
}
// Una fuente ideal sobre un nodo: lo que pone un generador o una alimentación
struct Fuente_ {
    analog_net_if* n; int id;
    explicit Fuente_(analog_net_if* nn, double v = -1.0, double r = 1.0) : n(nn), id(nn->register_driver("banco")) {
        if (v < 0) n->set_hiz(id); else n->set_drive(id, float(v), float(r));
    }
    void v(double x, double r = 1.0) { n->set_drive(id, float(x), float(r)); }
    void suelta() { n->set_hiz(id); }
};

// Un chip con un nodo por patilla, su alimentación, y fuentes en sus entradas
struct Chip {
    std::unique_ptr<Logica> u;
    std::vector<analog_net_if*> nets;
    std::vector<std::unique_ptr<Fuente_>> f;   // por patilla
    std::unique_ptr<Fuente_> vcc, gnd;
    const FamiliaLogica* fam; const FuncionLogica* fun;
    // `fuera`: patillas que van a un nodo de fuera (sin fuente propia);
    // `al_aire`: patillas sin nodo
    Chip(const char* nombre, const char* ref, double v, bool pullups, OpcionesLogica op = {},
         std::vector<unsigned> al_aire = {},
         std::vector<std::pair<unsigned, analog_net_if*>> fuera = {}) {
        parte_ref_logica(ref, fam, fun);
        const unsigned n = fun->patillas;
        nets.assign(n + 1, nullptr);
        f.resize(n + 1);
        for (unsigned p = 1; p <= n; ++p) {
            if (!*fun->nombre[p]) continue;
            bool aire = false;
            for (unsigned a : al_aire) aire = aire || a == p;
            if (aire) continue;
            nets[p] = nodo();
        }
        std::vector<bool> de_fuera(n + 1, false);
        for (auto& x : fuera) { nets[x.first] = x.second; de_fuera[x.first] = true; }
        vcc.reset(new Fuente_(nets[fun->vcc], v, 0.1));
        gnd.reset(new Fuente_(nets[fun->gnd], 0.0, 0.1));
        // Una fuente en cada entrada -y en cada bidireccional-, suelta; con
        // `pullups`, 10 kohm a VCC en cada salida (las abiertas lo necesitan)
        std::vector<bool> ent, sal;
        pines_logica(*fun, ent, sal);
        for (unsigned p = 1; p <= n; ++p) {
            if (!nets[p] || de_fuera[p] || p == fun->vcc || p == fun->gnd) continue;
            double pu = 0.0;
            const bool abierta = salida_abierta_logica(*fun, p, &pu);
            if (ent[p]) f[p].reset(new Fuente_(nets[p]));
            else if (sal[p] && (pullups || (abierta && pu <= 0.0))) f[p].reset(new Fuente_(nets[p], v, 10000.0));
        }
        u.reset(new Logica(nombre, *fam, *fun, nets, op));
        vcc_v = v;
    }
    double vcc_v;
    void pon(unsigned p, int nivel) {        // 0, 1 o -1 (suelta)
        if (p >= f.size() || !f[p]) {
            std::fprintf(stderr, "%s: la patilla %u no tiene fuente\n", ref_logica(*fam, *fun).c_str(), p);
            std::abort();
        }
        if (nivel < 0) f[p]->suelta(); else f[p]->v(nivel ? vcc_v : 0.0);
    }
    unsigned char nivel(unsigned p) const { return u->nivel(fun->nombre[p]); }
    double v(unsigned p) const { return nets[p]->voltage(); }
};

static const char* txt(unsigned char n) {
    static const char* t[] = {"0", "1", "X", "Z", "~"};
    return n < 5 ? t[n] : "?";
}

// --- Lo que se monta antes de simular ---------------------------------------
struct Montaje {
    std::vector<std::unique_ptr<Chip>> tabla;   // familia x funcion
    std::unique_ptr<Chip> ls_a, hc_b, hct_b, hc_tip, lvc_a, hc_c, lvc_d, hc33_d,
        hc_aire, ls_aire, hc_t, sr, hc_pot, hc_osc, hc14, ls03, ls_t, ac_t, ac_t2, hc_t3,
        r125, r_comodin, r_x, r_escala, r_sin_escala, r_pin_tpd, r_pieza, r_dos, b138, b244,
        c74, c595, c393, c138,
        d47, d47_msd, d47_lsd, d4511b, d4511hc, d4543, d4033_msd, d4033_lsd, d90;
    std::vector<std::unique_ptr<Led>> leds47;        // el display de ánodo común del 47
    std::unique_ptr<Led> led4511b, led4511hc, led_mux;
    analog_net_if *n_ca, *n_mux;
    std::unique_ptr<Fuente_> f_ca, f_mux;
    std::vector<std::unique_ptr<Chip>> carga;   // las 20 entradas LS
    std::unique_ptr<Chip> ls_fan;
    analog_net_if *n_ls, *n_fan, *n_lvc, *n_bus;
    std::unique_ptr<Fuente_> pull_bus;
};
static Montaje* M;

// Un <retardo> desde C++: pin (0 = `*`), salida (0 = todas) y los tiempos en ns
// por su nombre: {"tpzh", 20}, {"tpd", 3}...
static RetardoPinLogica rp(unsigned pin, unsigned a,
                           std::vector<std::pair<std::string, double>> t, bool escala = false) {
    RetardoPinLogica x;
    x.pin = pin; x.a = a; x.r.escala_vcc = escala;
    double tpd = -1.0;
    for (auto& k : t) {
        if (k.first == "tpd") { tpd = k.second * 1e-9; continue; }
        for (unsigned j = 0; j < NKind; ++j)
            if (k.first == kNombreKind[j]) x.r.t[j] = k.second * 1e-9;
    }
    if (tpd >= 0.0) for (double& v : x.r.t) if (v < 0.0) v = tpd;
    return x;
}

static void monta() {
    M = new Montaje;
    char nm[32];
    unsigned k = 0;
    for (unsigned a = 0; a < kNFamiliasLogica; ++a)
        for (unsigned b = 0; b < kNFuncionesLogica; ++b) {
            const std::string ref = std::string("74") + kFamiliasLogica[a].nombre + kFuncionesLogica[b].ref;
            std::snprintf(nm, sizeof nm, "T%u", ++k);
            M->tabla.emplace_back(new Chip(nm, ref.c_str(), kFamiliasLogica[a].vcc_nom,
                                           kFuncionesLogica[b].abierta));
        }
    // §3.1: una salida LS a 5 V en una entrada HC, una HCT y una HC típica
    // (las cuatro, 04: la entrada 1A es la patilla 1 y la salida 1Y la 2)
    typedef std::vector<std::pair<unsigned, analog_net_if*>> Fuera;
    OpcionesLogica tip; tip.tipico = true;
    M->n_ls = nodo();
    M->ls_a.reset(new Chip("LSA", "74LS04", 5.0, false, {}, {}, Fuera{{2, M->n_ls}}));
    M->hc_b.reset(new Chip("HCB", "74HC04", 5.0, false, {}, {}, Fuera{{1, M->n_ls}}));
    M->hct_b.reset(new Chip("HCTB", "74HCT04", 5.0, false, {}, {}, Fuera{{1, M->n_ls}}));
    M->hc_tip.reset(new Chip("HCTIP", "74HC04", 5.0, false, tip, {}, Fuera{{1, M->n_ls}}));
    // El fan-out: una LS a nivel bajo con 20 entradas LS
    M->n_fan = nodo();
    M->ls_fan.reset(new Chip("LSF", "74LS04", 5.0, false, {}, {}, Fuera{{2, M->n_fan}}));
    for (unsigned c = 0; c < 4; ++c) {
        std::snprintf(nm, sizeof nm, "CARGA%u", c);
        const unsigned ent[] = {1, 3, 5, 9, 11, 13};
        const unsigned cuantas = c < 3 ? 6 : 2;
        Fuera fu;
        for (unsigned i = 0; i < cuantas; ++i) fu.push_back({ent[i], M->n_fan});
        M->carga.emplace_back(new Chip(nm, "74LS04", 5.0, false, {}, {}, fu));
    }
    // LVC a 3,3 V -> HC a 5 V
    M->n_lvc = nodo();
    M->lvc_a.reset(new Chip("LVCA", "74LVC04", 3.3, false, {}, {}, Fuera{{2, M->n_lvc}}));
    M->hc_c.reset(new Chip("HCC", "74HC04", 5.0, false, {}, {}, Fuera{{1, M->n_lvc}}));
    // 5 V en la entrada de un LVC y de un HC, los dos a 3,3 V
    M->lvc_d.reset(new Chip("LVCD", "74LVC04", 3.3, false));
    M->hc33_d.reset(new Chip("HC33D", "74HC04", 3.3, false));
    // Entradas al aire
    M->hc_aire.reset(new Chip("HCAIRE", "74HC04", 5.0, false, {}, {1}));
    M->ls_aire.reset(new Chip("LSAIRE", "74LS04", 5.0, false, {}, {1}));
    // El retardo
    M->hc_t.reset(new Chip("HCT_RET", "74HC00", 5.0, false));
    M->hc_t3.reset(new Chip("HC3_RET", "74HC00", 3.0, false));
    M->ls_t.reset(new Chip("LS_RET", "74LS00", 5.0, false));
    M->ac_t.reset(new Chip("AC_RET", "74AC00", 5.0, false));
    M->ac_t2.reset(new Chip("AC4_RET", "74AC00", 4.15, false));
    // El biestable SR: 1A = /S, 1B = 2Y, 2A = /R, 2B = 1Y
    {
        analog_net_if* q = nodo();
        analog_net_if* nq = nodo();
        M->sr.reset(new Chip("SR", "74HC00", 5.0, false, {}, {},
                             Fuera{{3, q}, {5, q}, {6, nq}, {2, nq}}));
    }
    // Los <retardo>. 74HC125: 1OE = 1 (activo a 0), 1A = 2, 1Y = 3
    {
        OpcionesLogica o;
        o.retardos = {rp(1, 0, {{"tpzh", 20}, {"tpzl", 15}, {"tphz", 12}, {"tplz", 10}}),
                      rp(2, 0, {{"tplh", 5}, {"tphl", 7}})};
        M->r125.reset(new Chip("R125", "74HC125", 5.0, false, o));
    }
    // 74HC00: 1A = 1, 1B = 2, 1Y = 3; 2A = 4, 2B = 5, 2Y = 6. Los de 1B, el
    // comodín y el comodín para 2Y (en desorden: los ordena la pieza)
    {
        OpcionesLogica o;
        o.retardos = {rp(0, 0, {{"tpd", 3}}), rp(0, 6, {{"tpd", 13}}), rp(2, 0, {{"tplh", 11}})};
        M->r_comodin.reset(new Chip("RCOM", "74HC00", 5.0, false, o));
    }
    {
        OpcionesLogica o;
        o.retardos = {rp(1, 0, {{"tplh", 4}, {"tphl", 6}}), rp(2, 0, {{"tplh", 4}, {"tpx", 2}})};
        M->r_x.reset(new Chip("RX", "74HC00", 5.0, false, o));
    }
    {
        OpcionesLogica o;
        o.retardos = {rp(0, 0, {{"tpd", 10}}, true)};
        M->r_escala.reset(new Chip("RESC", "74HC00", 3.0, false, o));
        o.retardos = {rp(0, 0, {{"tpd", 10}})};
        M->r_sin_escala.reset(new Chip("RNOESC", "74HC00", 3.0, false, o));
    }
    {
        OpcionesLogica o;
        o.retardos = {rp(1, 0, {{"tpd", 7}, {"tphl", 2}})};
        M->r_pin_tpd.reset(new Chip("RPTPD", "74HC00", 5.0, false, o));
        o.tpd = 1e-9;
        o.retardos = {rp(1, 0, {{"tplh", 5}})};
        M->r_pieza.reset(new Chip("RPIEZA", "74HC00", 5.0, false, o));
    }
    {
        OpcionesLogica o;
        o.retardos = {rp(1, 0, {{"tphl", 9}}), rp(2, 0, {{"tphl", 4}})};
        M->r_dos.reset(new Chip("RDOS", "74HC00", 5.0, false, o));
    }
    // El nivel C: un 74, un 595, y el 393 con un 74AC138 detrás (1QA, 1QB y
    // 1QC del 393, patillas 3, 4 y 5, a A, B y C del 138, 1, 2 y 3)
    M->c74.reset(new Chip("C74", "74HC74", 5.0, false));
    M->c595.reset(new Chip("C595", "74HC595", 5.0, false));
    {
        analog_net_if* qa = nodo();
        analog_net_if* qb = nodo();
        analog_net_if* qc = nodo();
        M->c393.reset(new Chip("C393", "74HC393", 5.0, false, {}, {}, Fuera{{3, qa}, {4, qb}, {5, qc}}));
        M->c138.reset(new Chip("C138", "74AC138", 5.0, false, {}, {}, Fuera{{1, qa}, {2, qb}, {3, qc}}));
    }
    // El nivel D (L6). Un 74LS47 con un display de ánodo común: el común a
    // 5 V y cada segmento, con 330 ohm, en su salida (a-g: 13 12 11 10 9 15 14)
    {
        M->n_ca = nodo();
        M->f_ca.reset(new Fuente_(M->n_ca, 5.0, 0.1));
        Fuera fu;
        const unsigned seg[7] = {13, 12, 11, 10, 9, 15, 14};
        for (unsigned k = 0; k < 7; ++k) {
            analog_net_if* n = nodo();
            fu.push_back({seg[k], n});
            M->leds47.emplace_back(new Led(("SEG" + std::string(1, char('a' + k))).c_str(), *M->n_ca, *n, 1.8, 330.0));
        }
        M->d47.reset(new Chip("D47", "74LS47", 5.0, false, {}, {}, fu));
    }
    // Dos 74LS47 en cascada: el BIRBO del de las decenas al RBI de las unidades
    {
        analog_net_if* nb = nodo();
        M->d47_msd.reset(new Chip("D47M", "74LS47", 5.0, false, {}, {}, Fuera{{4, nb}}));
        M->d47_lsd.reset(new Chip("D47L", "74LS47", 5.0, false, {}, {}, Fuera{{5, nb}}));
    }
    // La a de una CD4511B y la de un 74HC4511 (patilla 13), cada una con un
    // LED rojo de 330 ohm a masa
    {
        analog_net_if* a1 = nodo();
        analog_net_if* a2 = nodo();
        M->d4511b.reset(new Chip("D4511B", "CD4511B", 5.0, false, {}, {}, Fuera{{13, a1}}));
        M->d4511hc.reset(new Chip("D4511H", "74HC4511", 5.0, false, {}, {}, Fuera{{13, a2}}));
        M->led4511b.reset(new Led("LEDB", *a1, true, 1.8, 330.0));
        M->led4511hc.reset(new Led("LEDH", *a2, true, 1.8, 330.0));
    }
    M->d4543.reset(new Chip("D4543", "74HC4543", 5.0, false));
    // Dos CD4033B: el RBO de las decenas (4) al RBI de las unidades (3)
    {
        analog_net_if* nr = nodo();
        M->d4033_msd.reset(new Chip("D4033M", "CD4033B", 5.0, false, {}, {}, Fuera{{4, nr}}));
        M->d4033_lsd.reset(new Chip("D4033L", "CD4033B", 5.0, false, {}, {}, Fuera{{3, nr}}));
    }
    // Un 74LS90 en BCD: QA (12) a CKB (1)
    {
        analog_net_if* q = nodo();
        M->d90.reset(new Chip("D90", "74LS90", 5.0, false, {}, {}, Fuera{{12, q}, {1, q}}));
    }
    // Un LED con persistencia, encendido a ratos
    M->n_mux = nodo();
    M->f_mux.reset(new Fuente_(M->n_mux, 0.0, 1.0));
    M->led_mux.reset(new Led("LEDMUX", *M->n_mux, true, 2.0, 330.0));
    M->led_mux->set_persistencia(20e-3);
    // El nivel B, sueltos
    M->b138.reset(new Chip("B138", "74HC138", 5.0, false));
    M->b244.reset(new Chip("B244", "74HC244", 5.0, false));
    // La alimentación
    M->hc_pot.reset(new Chip("HCPOT", "74HC04", 5.0, false));
    // Conmutando, y Schmitt, y colector abierto en un bus
    M->hc_osc.reset(new Chip("HCOSC", "74HC04", 5.0, false));
    M->hc14.reset(new Chip("HC14", "74HC14", 5.0, false));
    M->n_bus = nodo();
    M->ls03.reset(new Chip("LS03", "74LS03", 5.0, false, {}, {}, Fuera{{3, M->n_bus}, {6, M->n_bus}}));
    M->pull_bus.reset(new Fuente_(M->n_bus, 5.0, 4700.0));
}

// Lo que tiene que dar una puerta
static int espera(TipoPuerta t, const std::vector<int>& e) {
    int a = 1, o = 0, x = 0;
    for (int v : e) { a &= v; o |= v; x ^= v; }
    switch (t) {
        case LogAnd: return a;   case LogNand: return !a;
        case LogOr:  return o;   case LogNor:  return !o;
        case LogXor: return x;   case LogBuf:  return e[0];
        case LogNot: return !e[0];
    }
    return -1;
}

SC_MODULE(Estimulo) {
    SC_CTOR(Estimulo) { SC_THREAD(run); }
    void run() {
        wait(1, SC_US);
        tablas();
        casos();
        retardo();
        lazo();
        alimentacion();
        observables();
        por_pin();
        nivel_b();
        nivel_c();
        nivel_d();
        sc_core::sc_stop();
    }

    void tablas() {
        grupo("1. Las tablas de verdad: cada funcion, en cada familia");
        unsigned combos = 0;
        for (auto& cp : M->tabla) {
            Chip& c = *cp;
            bool bien = true;
            std::string fallo;
            for (unsigned g = 0; g < c.fun->n_puertas; ++g) {
                const PuertaLogica& pu = c.fun->puertas[g];
                const unsigned ne = pu.n_ent;
                const unsigned noe = pu.oe ? 2 : 1;
                for (unsigned oe = 0; oe < noe; ++oe)
                    for (unsigned m = 0; m < (1u << ne); ++m) {
                        std::vector<int> e(ne);
                        for (unsigned k = 0; k < ne; ++k) { e[k] = (m >> k) & 1; c.pon(pu.ent[k], e[k]); }
                        bool activa = true;
                        if (pu.oe) { c.pon(pu.oe, int(oe)); activa = pu.oe_bajo ? oe == 0 : oe == 1; }
                        wait(200, SC_NS);
                        ++combos;
                        const unsigned char q = c.nivel(pu.sal);
                        const unsigned char esp = activa ? (unsigned char)espera(pu.tipo, e) : NZ;
                        if (q != esp && bien) {
                            bien = false;
                            fallo = std::string(" (") + c.fun->nombre[pu.sal] + " = " + txt(q) +
                                    ", tenia que ser " + txt(esp) + ")";
                        }
                    }
            }
            if (!bien)
                comprueba(false, ref_logica(*c.fam, *c.fun) + fallo);
        }
        char m[160];
        std::snprintf(m, sizeof m, "%u chips (%u familias x %u funciones), %u combinaciones: todas como la tabla",
                      unsigned(M->tabla.size()), kNFamiliasLogica, kNFuncionesLogica, combos);
        comprueba(g_mal == 0, m);
    }

    void casos() {
        grupo("2. Los casos de la ficha (analisis, 3.1)");
        Chip& ls = *M->ls_a;
        ls.pon(1, 0);                      // LS04: entrada 0, salida alta
        wait(1, SC_US);
        char m[200];
        std::snprintf(m, sizeof m, "el 1 de una LS con tres entradas CMOS es %.2f V (VCC - 1,6)",
                      M->n_ls->voltage());
        comprueba(std::fabs(M->n_ls->voltage() - 3.4) < 0.01, m);
        std::snprintf(m, sizeof m, "LS -> HC a 5 V: VIH del HC = %.2f V; la entrada es X",
                      M->hc_b->u->vih());
        comprueba(M->hc_b->u->nivel("1A") == NX && std::fabs(M->hc_b->u->vih() - 3.5) < 0.01, m);
        comprueba(M->hc_b->u->nivel("1Y") == NX, "y la X se propaga: su salida es X");
        comprueba(M->hct_b->u->nivel("1A") == N1 && M->hct_b->u->nivel("1Y") == N0,
                  "LS -> HCT: la entrada es 1 (por eso existe HCT)");
        comprueba(M->hc_tip->u->nivel("1A") == N1,
                  "LS -> HC con umbral=\"tipico\": 1, como suele salir en la mesa");

        Chip& f = *M->ls_fan;
        f.pon(1, 1);                       // salida baja con 20 entradas LS
        wait(1, SC_US);
        std::snprintf(m, sizeof m, "una LS a nivel bajo con 20 entradas LS: %.3f V, un 0 en todas",
                      M->n_fan->voltage());
        bool ceros = true;
        for (auto& c : M->carga) ceros = ceros && c->u->nivel("1A") == N0;
        comprueba(std::fabs(M->n_fan->voltage() - 0.489) < 0.01 && ceros, m);
        f.pon(1, 0);
        wait(1, SC_US);
        std::snprintf(m, sizeof m, "y a nivel alto: %.2f V, un 1", M->n_fan->voltage());
        comprueba(M->n_fan->voltage() > 2.0 && M->carga[0]->u->nivel("1A") == N1, m);

        M->lvc_a->pon(1, 0);
        wait(1, SC_US);
        std::snprintf(m, sizeof m, "LVC a 3,3 V -> HC a 5 V: %.2f V < %.2f V, X", M->n_lvc->voltage(),
                      M->hc_c->u->vih());
        comprueba(M->hc_c->u->nivel("1A") == NX, m);

        M->lvc_d->f[1]->v(5.0);
        M->hc33_d->f[1]->v(5.0);
        wait(1, SC_US);
        comprueba(!M->lvc_d->u->sobretension() && M->lvc_d->u->nivel("1A") == N1,
                  "5 V en la entrada de un LVC a 3,3 V: vale, y es un 1");
        const Logica& h = *M->hc33_d->u;
        comprueba(h.sobretension() && h.sobretensiones() == 1 &&
                  h.valor_observable(h.n_observables() - 1) == 1.f,
                  "5 V en la de un HC a 3,3 V: la alarma sobretension, una vez");
        M->hc33_d->f[1]->v(3.3);
        wait(1, SC_US);
        comprueba(!h.sobretension() && h.valor_observable(h.n_observables() - 1) == 0.f,
                  "y se apaga cuando la entrada vuelve a su sitio");

        comprueba(M->hc_aire->u->nivel("1A") == NX && M->hc_aire->u->nivel("1Y") == NX,
                  "una entrada HC al aire es X, y su salida tambien");
        std::snprintf(m, sizeof m, "y la salida X se queda a VCC/2 (%.2f V), para que lo vea quien este detras",
                      M->hc_aire->v(2));
        comprueba(std::fabs(M->hc_aire->v(2) - 2.5) < 0.01, m);
        comprueba(M->ls_aire->u->nivel("1A") == N1 && M->ls_aire->u->nivel("1Y") == N0,
                  "una entrada LS al aire es 1");
    }

    // Cuánto tarda la salida 1Y de un 00 (con 1B a 1) en cambiar cuando 1A
    // pasa a `a`: con 1A a 1 baja (tPHL), con 1A a 0 sube (tPLH). Se mira
    // cada 10 ps, así que mide hasta 10 ps de más: la salida cambia en un
    // ciclo delta después del suceso, y el sondeo la ve en el siguiente paso.
    double mide(Chip& c, int a) {
        const sc_time t0 = sc_core::sc_time_stamp();
        const unsigned char quiere = a ? N0 : N1;
        c.pon(1, a);
        for (unsigned k = 0; k < 20000 && c.nivel(3) != quiere; ++k) wait(10, sc_core::SC_PS);
        const double ns = (sc_core::sc_time_stamp() - t0).to_seconds() * 1e9;
        wait(1, SC_US);
        return ns;
    }
    bool cerca(double a, double b) { return std::fabs(a - b) < 0.015; }
    // Lo que tarda la patilla `s` en llegar a `quiere` después de poner `e` a
    // `a` (0, 1, o -2: 2,5 V, una X)
    double mide_en(Chip& c, unsigned e, int a, unsigned s, unsigned char quiere) {
        const sc_time t0 = sc_core::sc_time_stamp();
        if (a == -2) c.f[e]->v(c.vcc_v / 2.0); else c.pon(e, a);
        for (unsigned k = 0; k < 20000 && c.nivel(s) != quiere; ++k) wait(10, sc_core::SC_PS);
        const double ns = (sc_core::sc_time_stamp() - t0).to_seconds() * 1e9;
        wait(1, SC_US);
        return ns;
    }
    void ve(double medido, double espera, const char* que) {
        char m[220];
        std::snprintf(m, sizeof m, "%s (mide %.3f)", que, medido);
        comprueba(cerca(medido, espera), m);
    }

    // --- Las letras de los displays de 7 segmentos (L6), de las tablas de
    // función de las hojas: los segmentos que lucen con cada cuenta, de 0 a 15
    static const char* fuente7(const std::string& ref, int v) {
        static const char* f47[16] = {"abcdef", "bc", "abdeg", "abcdg", "bcfg", "acdfg", "cdefg", "abc",
                                      "abcdefg", "abcfg", "deg", "cdg", "bfg", "adfg", "defg", ""};
        static const char* f247[16] = {"abcdef", "bc", "abdeg", "abcdg", "bcfg", "acdfg", "acdefg", "abc",
                                       "abcdefg", "abcdfg", "deg", "cdg", "bfg", "adfg", "defg", ""};
        const bool cola = ref == "247" || ref == "248" || ref == "4543" || ref == "4026" || ref == "4033";
        const bool en_blanco = ref == "4511" || ref == "4543";
        if (v < 0 || v > 15) return "";
        if (en_blanco && v > 9) return "";
        return cola ? f247[v] : f47[v];
    }
    static bool luce(const std::string& ref, int v, char s) {
        return std::strchr(fuente7(ref, v), s) != nullptr;
    }

    // --- El nivel B (fase L4): un oráculo por función, escrito aparte de las
    // ecuaciones de funciones.xml, para comprobarlas a ellas
    static int b(const std::map<std::string, int>& e, const std::string& n) { return e.at(n); }
    static std::map<std::string, int> oraculo(const std::string& ref, const std::map<std::string, int>& e) {
        std::map<std::string, int> y;
        auto bit = [&](const std::string& n) { return b(e, n); };
        if (ref == "42") {
            const int v = bit("D") * 8 + bit("C") * 4 + bit("B") * 2 + bit("A");
            for (int k = 0; k < 10; ++k) y["Y" + std::to_string(k)] = v == k ? 0 : 1;
        } else if (ref == "85") {
            const int a = bit("A3") * 8 + bit("A2") * 4 + bit("A1") * 2 + bit("A0");
            const int c = bit("B3") * 8 + bit("B2") * 4 + bit("B1") * 2 + bit("B0");
            const int gt = bit("IAgtB"), lt = bit("IAltB"), eq = bit("IAeqB");
            if (a > c) y = {{"QAgtB", 1}, {"QAltB", 0}, {"QAeqB", 0}};
            else if (a < c) y = {{"QAgtB", 0}, {"QAltB", 1}, {"QAeqB", 0}};
            // A = B: la tabla de la hoja, fila a fila
            else if (eq) y = {{"QAgtB", 0}, {"QAltB", 0}, {"QAeqB", 1}};
            else if (gt && lt) y = {{"QAgtB", 0}, {"QAltB", 0}, {"QAeqB", 0}};
            else if (gt) y = {{"QAgtB", 1}, {"QAltB", 0}, {"QAeqB", 0}};
            else if (lt) y = {{"QAgtB", 0}, {"QAltB", 1}, {"QAeqB", 0}};
            else y = {{"QAgtB", 1}, {"QAltB", 1}, {"QAeqB", 0}};
        } else if (ref == "138") {
            const bool en = bit("G1") && !bit("G2A") && !bit("G2B");
            const int v = bit("C") * 4 + bit("B") * 2 + bit("A");
            for (int k = 0; k < 8; ++k) y["Y" + std::to_string(k)] = en && v == k ? 0 : 1;
        } else if (ref == "139") {
            for (const char* g : {"1", "2"}) {
                const std::string G(g);
                const int v = bit(G + "B") * 2 + bit(G + "A");
                for (int k = 0; k < 4; ++k) y[G + "Y" + std::to_string(k)] = !bit(G + "G") && v == k ? 0 : 1;
            }
        } else if (ref == "151") {
            const int v = bit("C") * 4 + bit("B") * 2 + bit("A");
            const int d = bit("D" + std::to_string(v));
            y["Y"] = bit("G") ? 0 : d;
            y["W"] = bit("G") ? 1 : 1 - d;
        } else if (ref == "153") {
            const int v = bit("B") * 2 + bit("A");
            for (const char* g : {"1", "2"}) {
                const std::string G(g);
                y[G + "Y"] = bit(G + "G") ? 0 : bit(G + "C" + std::to_string(v));
            }
        } else if (ref == "157" || ref == "158") {
            for (int k = 1; k <= 4; ++k) {
                const std::string K = std::to_string(k);
                const int v = bit("G") ? 0 : bit(K + (bit("S") ? "B" : "A"));
                y[K + "Y"] = ref == "157" ? v : 1 - v;
            }
        } else if (ref == "244") {
            for (int k = 1; k <= 4; ++k) {
                const std::string K = std::to_string(k);
                y["1Y" + K] = bit("1OE") ? 3 : bit("1A" + K);
                y["2Y" + K] = bit("2OE") ? 3 : bit("2A" + K);
            }
        } else if (ref == "280") {
            int unos = 0;
            for (int k = 0; k < 9; ++k) unos += bit("I" + std::to_string(k));
            y["EVEN"] = unos % 2 == 0;
            y["ODD"] = unos % 2;
        } else if (ref == "283") {
            const int a = bit("A3") * 8 + bit("A2") * 4 + bit("A1") * 2 + bit("A0");
            const int c = bit("B3") * 8 + bit("B2") * 4 + bit("B1") * 2 + bit("B0");
            const int s = a + c + bit("CIN");
            for (int k = 0; k < 4; ++k) y["S" + std::to_string(k)] = (s >> k) & 1;
            y["COUT"] = s >> 4;
        } else if (ref == "47" || ref == "247" || ref == "48" || ref == "248") {
            // BIRBO con su pull-up y sin nadie fuera: el chip lo baja con RBI a
            // 0, LT a 1 y la cuenta en 0 (y entonces se apaga)
            const int v = bit("D") * 8 + bit("C") * 4 + bit("B") * 2 + bit("A");
            const int birbo = bit("LT") && !bit("RBI") && v == 0 ? 0 : 1;
            y["BIRBO"] = birbo;
            const bool baja = ref == "47" || ref == "247";
            for (char sg : std::string("abcdefg")) {
                const bool on = birbo && (!bit("LT") || luce(ref, v, sg));
                y[std::string(1, sg)] = baja ? !on : on;
            }
        } else if (ref == "49") {
            const int v = bit("D") * 8 + bit("C") * 4 + bit("B") * 2 + bit("A");
            for (char sg : std::string("abcdefg")) y[std::string(1, sg)] = bit("BI") && luce("49", v, sg);
        } else if (ref == "541") {
            for (int k = 1; k <= 8; ++k)
                y["Y" + std::to_string(k)] = bit("OE1") || bit("OE2") ? 3 : bit("A" + std::to_string(k));
        }
        return y;
    }
    static bool es_c(const FuncionLogica& f) {
        for (unsigned k = 0; k < f.n_ecuaciones; ++k)
            if (f.ecuaciones[k].tipo) return true;
        return false;
    }
    unsigned patilla(const Chip& c, const std::string& n) {
        for (unsigned p = 1; p <= c.fun->patillas; ++p)
            if (n == c.fun->nombre[p]) return p;
        return 0;
    }

    void nivel_b() {
        grupo("9. El nivel B (L4): tablas de verdad exhaustivas, contra un oraculo aparte");
        unsigned combos = 0, chips = 0;
        for (auto& cp : M->tabla) {
            Chip& c = *cp;
            if (!c.fun->n_ecuaciones || es_c(*c.fun)) continue;
            ++chips;
            const std::string ref = c.fun->ref;
            std::vector<bool> ent, sal;
            pines_logica(*c.fun, ent, sal);
            // Dos retardos de la familia y algo: el 47 baja BIRBO y BIRBO apaga
            // los segmentos (la CD4000B tarda 125 ns en cada uno)
            const unsigned espera_b = 400;
            std::string fallo;
            auto mira = [&](const std::map<std::string, int>& e, const std::map<std::string, int>& y) {
                for (const auto& o : y) {
                    const unsigned char q = c.nivel(patilla(c, o.first));
                    if (q != o.second && fallo.empty()) {
                        fallo = " (" + o.first + " = " + txt(q) + ", tenia que ser " +
                                txt((unsigned char)o.second) + ", con";
                        for (const auto& x : e) fallo += " " + x.first + "=" + std::to_string(x.second);
                        fallo += ")";
                    }
                }
            };
            if (ref == "245") {
                // Las dos direcciones, y suelto: el lado que entra, de la
                // prueba; el otro, suelto
                for (int oe = 0; oe < 2; ++oe)
                    for (int dir = 0; dir < 2; ++dir)
                        for (unsigned m = 0; m < 256; ++m) {
                            c.pon(patilla(c, "OE"), oe);
                            c.pon(patilla(c, "DIR"), dir);
                            std::map<std::string, int> e{{"OE", oe}, {"DIR", dir}}, y;
                            for (int k = 1; k <= 8; ++k) {
                                const std::string a = "A" + std::to_string(k), bb = "B" + std::to_string(k);
                                const int v = (m >> (k - 1)) & 1;
                                const std::string de = dir ? a : bb, a_ = dir ? bb : a;
                                c.pon(patilla(c, de), v);
                                c.pon(patilla(c, a_), -1);
                                e[de] = v;
                                y[a_] = oe ? 3 : v;
                            }
                            wait(200, SC_NS);
                            ++combos;
                            mira(e, y);
                        }
            } else {
                std::vector<unsigned> pins;
                for (unsigned p = 1; p <= c.fun->patillas; ++p)
                    if (ent[p] && !sal[p]) pins.push_back(p);
                for (unsigned m = 0; m < (1u << pins.size()); ++m) {
                    std::map<std::string, int> e;
                    for (unsigned k = 0; k < pins.size(); ++k) {
                        const int v = (m >> k) & 1;
                        c.pon(pins[k], v);
                        e[c.fun->nombre[pins[k]]] = v;
                    }
                    wait(espera_b, SC_NS);
                    ++combos;
                    mira(e, oraculo(ref, e));
                }
            }
            if (!fallo.empty()) comprueba(false, ref_logica(*c.fam, *c.fun) + fallo);
        }
        char m[200];
        std::snprintf(m, sizeof m, "%u chips del nivel B (%u familias), %u combinaciones: todas como el oraculo",
                      chips, kNFamiliasLogica, combos);
        comprueba(g_mal == 0 && chips == 18 * kNFamiliasLogica, m);

        // La X, en tres valores: un 0 en un * manda sobre ella
        Chip& d = *M->b138;
        d.pon(1, 0); d.pon(2, 0); d.pon(3, 0); d.pon(5, 0);
        d.pon(4, 0);
        d.f[6]->v(2.5);                     // G1 entre VIL y VIH: X
        wait(1, SC_US);
        bool resto_1 = true;
        for (unsigned p : {14u, 13u, 12u, 11u, 10u, 9u, 7u}) resto_1 = resto_1 && d.nivel(p) == N1;
        comprueba(d.nivel(6) == NX && d.nivel(15) == NX && resto_1,
                  "74HC138 con G1 en X, C B A = 0 y habilitado lo demas: Y0, la elegida, X; las otras "
                  "siete, 1 (un 0 de la seleccion manda sobre la X)");
        d.pon(4, 1);                        // G2A a 1: deshabilitado, aunque G1 sea X
        wait(1, SC_US);
        bool todas_1 = true;
        for (unsigned p : {15u, 14u, 13u, 12u, 11u, 10u, 9u, 7u}) todas_1 = todas_1 && d.nivel(p) == N1;
        comprueba(todas_1, "y con G2A a 1, todas a 1: el 0 de la habilitacion manda sobre la X");
        comprueba(d.u->retardo("G1", N1, N0, "Y3") == d.u->tphl(),
                  "el retardo de un decodificador, el de la familia (el del 00)");

        // Una salida de tres estados suelta se ve Z; la de un 244, con su OE
        Chip& t = *M->b244;
        t.pon(1, 1);
        t.pon(2, 1);
        wait(1, SC_US);
        comprueba(t.nivel(18) == NZ && t.nets[18]->floating(), "74HC244 con 1OE a 1: 1Y1 suelta (Z)");
        t.pon(1, 0);
        wait(1, SC_US);
        comprueba(t.nivel(18) == N1 && t.v(18) > 4.9, "y con 1OE a 0, 1Y1 sigue a 1A1: 5 V");
    }

    // --- El nivel C (fase L5): un oráculo con estado por función. -1: no se
    // sabe (el estado al encender, antes de fijarlo): no se compara
    typedef std::map<std::string, int> Ent;
    struct EstadoC { std::vector<int> st = std::vector<int>(24, -1); };
    static int neg(int v) { return v < 0 ? -1 : 1 - v; }
    static void oraculo_c(const std::string& ref, const Ent& a, const Ent& e, EstadoC& S,
                          std::map<std::string, int>& y) {
        auto sube = [&](const std::string& n) { return a.at(n) == 0 && e.at(n) == 1; };
        auto baja = [&](const std::string& n) { return a.at(n) == 1 && e.at(n) == 0; };
        auto v = [&](const std::string& n) { return e.at(n); };
        std::vector<int>& st = S.st;
        auto cuenta = [&](int base, int bits) {      // st[base..base+bits) como número; -1 si no se sabe
            int x = 0;
            for (int k = 0; k < bits; ++k) { if (st[base + k] < 0) return -1; x |= st[base + k] << k; }
            return x;
        };
        auto pon_cuenta = [&](int base, int bits, int x) {
            for (int k = 0; k < bits; ++k) st[base + k] = x < 0 ? -1 : (x >> k) & 1;
        };
        auto oe = [&](int q) { return v("OE") ? 3 : q; };
        if (ref == "74" || ref == "112") {
            for (int g = 1; g <= 2; ++g) {
                const std::string G = std::to_string(g);
                int& f = st[g];
                const bool pre = !v(G + "PRE"), clr = !v(G + "CLR");
                if (pre) f = 1;
                else if (clr) f = 0;
                else if (ref == "74" ? sube(G + "CLK") : baja(G + "CLK")) {
                    if (ref == "74") f = v(G + "D");
                    else {
                        const int j = v(G + "J"), k = v(G + "K");
                        f = j && !k ? 1 : !j && k ? 0 : !j && !k ? f : neg(f);
                    }
                }
                y[G + "Q"] = f;
                y[G + "QN"] = ref == "74" && pre && clr ? 1 : neg(f);
            }
        } else if (ref == "164") {
            if (!v("CLR")) for (int k = 0; k < 8; ++k) st[k] = 0;
            else if (sube("CLK")) { for (int k = 7; k > 0; --k) st[k] = st[k - 1]; st[0] = v("A") & v("B"); }
            for (int k = 0; k < 8; ++k) y[std::string("Q") + char('A' + k)] = st[k];
        } else if (ref == "165") {
            const int ca = a.at("CLK") | a.at("CLKINH"), ce = v("CLK") | v("CLKINH");
            if (!v("SH_LD")) for (int k = 0; k < 8; ++k) st[k] = v(std::string(1, char('A' + k)));
            else if (ca == 0 && ce == 1) { for (int k = 7; k > 0; --k) st[k] = st[k - 1]; st[0] = v("SER"); }
            y["QH"] = st[7];
            y["QHN"] = neg(st[7]);
        } else if (ref == "174" || ref == "273") {
            const int n = ref == "174" ? 6 : 8;
            for (int k = 1; k <= n; ++k) {
                const std::string K = std::to_string(k);
                if (!v("CLR")) st[k] = 0;
                else if (sube("CLK")) st[k] = v(K + "D");
                y[K + "Q"] = st[k];
            }
        } else if (ref == "373" || ref == "573" || ref == "374" || ref == "574") {
            const bool cerrojo = ref == "373" || ref == "573";
            for (int k = 1; k <= 8; ++k) {
                const std::string K = std::to_string(k);
                if (cerrojo ? v("LE") == 1 : sube("CLK")) st[k] = v(K + "D");
                y[K + "Q"] = oe(st[k]);
            }
        } else if (ref == "595") {
            // st[0..7] el de desplazamiento; st[8..15] el de salida
            if (!v("SRCLR")) for (int k = 0; k < 8; ++k) st[k] = 0;
            else if (sube("SRCLK")) { for (int k = 7; k > 0; --k) st[k] = st[k - 1]; st[0] = v("SER"); }
            if (sube("RCLK")) for (int k = 0; k < 8; ++k) st[8 + k] = st[k];
            for (int k = 0; k < 8; ++k) y[std::string("Q") + char('A' + k)] = oe(st[8 + k]);
            y["QH'"] = st[7];
        } else if (ref == "161" || ref == "163") {
            const bool asin = ref == "161";
            if (asin && !v("CLR")) pon_cuenta(0, 4, 0);
            else if (sube("CLK")) {
                if (!asin && !v("CLR")) pon_cuenta(0, 4, 0);
                else if (!v("LOAD")) pon_cuenta(0, 4, v("A") | v("B") << 1 | v("C") << 2 | v("D") << 3);
                else if (v("ENP") && v("ENT")) { const int c = cuenta(0, 4); pon_cuenta(0, 4, c < 0 ? -1 : (c + 1) & 15); }
            }
            y["QA"] = st[0]; y["QB"] = st[1]; y["QC"] = st[2]; y["QD"] = st[3];
            const int c = cuenta(0, 4);
            y["RCO"] = !v("ENT") ? 0 : c < 0 ? -1 : c == 15;
        } else if (ref == "393") {
            for (int g = 1; g <= 2; ++g) {
                const std::string G = std::to_string(g);
                const int b0 = 4 * g;
                if (v(G + "CLR")) pon_cuenta(b0, 4, 0);
                else if (baja(G + "CLK")) { const int c = cuenta(b0, 4); pon_cuenta(b0, 4, c < 0 ? -1 : (c + 1) & 15); }
                for (int k = 0; k < 4; ++k) y[G + "Q" + char('A' + k)] = st[b0 + k];
            }
        } else if (ref == "4017") {
            const int ca = a.at("CP") & !a.at("CE"), ce = v("CP") & !v("CE");
            int& c = st[0];
            if (v("MR")) c = 0;
            else if (ca == 0 && ce == 1 && c >= 0) c = (c + 1) % 10;
            for (int k = 0; k < 10; ++k) y["Q" + std::to_string(k)] = c < 0 ? -1 : c == k;
            y["TC"] = c < 0 ? -1 : c < 5;
        }
        // --- El nivel D (fase L6): 7 segmentos y contadores BCD ---------
        else if (ref == "4511" || ref == "4543") {
            const bool l4511 = ref == "4511";
            if (l4511 ? !v("LE") : v("LD")) for (int k = 0; k < 4; ++k) st[k] = v("D" + std::to_string(k));
            const int c = cuenta(0, 4);
            for (char sg : std::string("abcdefg")) {
                int q;
                if (l4511) q = !v("LT") ? 1 : !v("BL") ? 0 : c < 0 ? -1 : luce(ref, c, sg);
                else {
                    const int on = v("BI") ? 0 : c < 0 ? -1 : luce(ref, c, sg);
                    q = on < 0 ? -1 : on ^ v("PH");
                }
                y[std::string(1, sg)] = q;
            }
        } else if (ref == "4026" || ref == "4033") {
            const int ca = a.at("CLK") & !a.at("CLKINH"), ce = v("CLK") & !v("CLKINH");
            int& c = st[0];
            if (v("RST")) c = 0;
            else if (ca == 0 && ce == 1 && c >= 0) c = (c + 1) % 10;
            for (char sg : std::string("abcdefg")) {
                int q;
                if (ref == "4026") q = !v("DEI") ? 0 : c < 0 ? -1 : luce(ref, c, sg);
                else q = v("LT") ? 1 : c < 0 ? -1 : (!v("RBI") && c == 0) ? 0 : luce(ref, c, sg);
                y[std::string(1, sg)] = q;
            }
            y["CO"] = c < 0 ? -1 : c < 5;
            if (ref == "4026") { y["DEO"] = v("DEI"); y["UCS"] = c < 0 ? -1 : luce(ref, c, 'c'); }
            else y["RBO"] = v("RBI") ? 1 : c < 0 ? -1 : c != 0;
        } else if (ref == "160" || ref == "162") {
            // La cuenta de la hoja, con los estados invalidos del 160
            static const int sig[16] = {1, 2, 3, 4, 5, 6, 7, 8, 9, 0, 11, 6, 13, 4, 15, 2};
            const bool asin = ref == "160";
            if (asin && !v("CLR")) pon_cuenta(0, 4, 0);
            else if (sube("CLK")) {
                if (!asin && !v("CLR")) pon_cuenta(0, 4, 0);
                else if (!v("LOAD")) pon_cuenta(0, 4, v("A") | v("B") << 1 | v("C") << 2 | v("D") << 3);
                else if (v("ENP") && v("ENT")) { const int c = cuenta(0, 4); pon_cuenta(0, 4, c < 0 ? -1 : sig[c]); }
            }
            y["QA"] = st[0]; y["QB"] = st[1]; y["QC"] = st[2]; y["QD"] = st[3];
            const int c = cuenta(0, 4);
            y["RCO"] = !v("ENT") ? 0 : c < 0 ? -1 : (c & 9) == 9;
        } else if (ref == "4518") {
            static const int sig[16] = {1, 2, 3, 4, 5, 6, 7, 8, 9, 0, 11, 6, 13, 4, 15, 2};
            for (int g = 1; g <= 2; ++g) {
                const std::string G = std::to_string(g);
                const int b0 = 4 * g;
                const int ra = a.at(G + "CP") | !a.at(G + "E"), re = v(G + "CP") | !v(G + "E");
                if (v(G + "MR")) pon_cuenta(b0, 4, 0);
                else if (ra == 0 && re == 1) { const int c = cuenta(b0, 4); pon_cuenta(b0, 4, c < 0 ? -1 : sig[c]); }
                for (int k = 0; k < 4; ++k) y[G + "Q" + std::to_string(k)] = st[b0 + k];
            }
        } else if (ref == "190" || ref == "192") {
            // Los estados invalidos, los de las figuras de las hojas
            static const int up[16] = {1, 2, 3, 4, 5, 6, 7, 8, 9, 0, 9, 4, 9, 0, 9, 0};
            static const int dn[16] = {9, 0, 1, 2, 3, 4, 5, 6, 7, 8, 9, 10, 3, 4, 5, 6};
            const bool l190 = ref == "190";
            if (!l190 && v("MR")) pon_cuenta(0, 4, 0);
            else if (l190 ? !v("LOAD") : !v("PL")) {
                const char* d = l190 ? "ABCD" : nullptr;
                int x = 0;
                for (int k = 0; k < 4; ++k) x |= v(l190 ? std::string(1, d[k]) : "P" + std::to_string(k)) << k;
                pon_cuenta(0, 4, x);
            } else {
                const int c = cuenta(0, 4);
                int sube_ = -1;
                if (l190) { if (sube("CLK") && !v("CTEN")) sube_ = !v("DU"); }
                else if ((a.at("CPU") & a.at("CPD")) == 0 && (v("CPU") & v("CPD")) == 1)
                    sube_ = a.at("CPU") != v("CPU");
                if (sube_ >= 0) pon_cuenta(0, 4, c < 0 ? -1 : sube_ ? up[c] : dn[c]);
            }
            const int c = cuenta(0, 4);
            if (l190) {
                y["QA"] = st[0]; y["QB"] = st[1]; y["QC"] = st[2]; y["QD"] = st[3];
                const int mm = c < 0 ? -1 : v("DU") ? c == 0 : c == 9;
                y["MAXMIN"] = mm;
                y["RCO"] = v("CLK") || v("CTEN") ? 1 : mm < 0 ? -1 : !mm;
            } else {
                for (int k = 0; k < 4; ++k) y["Q" + std::to_string(k)] = st[k];
                y["TCU"] = v("CPU") ? 1 : c < 0 ? -1 : c != 9;
                y["TCD"] = v("CPD") ? 1 : c < 0 ? -1 : c != 0;
            }
        } else if (ref == "4510" || ref == "4029") {
            const bool l4510 = ref == "4510";
            const bool bin = !l4510 && v("BD");
            if (l4510 && v("RST")) pon_cuenta(0, 4, 0);
            else if (v("PE")) {
                int x = 0;
                for (int k = 0; k < 4; ++k) x |= v((l4510 ? "P" : "JAM") + std::to_string(k + 1)) << k;
                pon_cuenta(0, 4, x);
            } else if (sube("CLK") && !v("CI")) {
                const int c = cuenta(0, 4);
                int n = -1;
                if (c >= 0) {
                    if (bin) n = v("UD") ? (c + 1) & 15 : (c + 15) & 15;
                    else n = v("UD") ? (c < 9 ? c + 1 : 0) : (c >= 1 && c <= 9 ? c - 1 : 9);
                }
                pon_cuenta(0, 4, n);
            }
            const int c = cuenta(0, 4);
            for (int k = 0; k < 4; ++k) y["Q" + std::to_string(k + 1)] = st[k];
            const int tope = bin ? 15 : 9;
            y["CO"] = v("CI") ? 1 : c < 0 ? -1 : !(v("UD") ? c == tope : c == 0);
        } else if (ref == "90" || ref == "390") {
            // Un divisor por 2 (QA) y uno por 5 (QB, QC, QD: 0, 1, 2, 3, 4)
            auto div5 = [&](int b0) {
                const int B = st[b0], C = st[b0 + 1], D = st[b0 + 2];
                st[b0] = B < 0 || D < 0 ? -1 : (!B && !D);
                st[b0 + 1] = B < 0 || C < 0 ? -1 : C ^ B;
                st[b0 + 2] = B < 0 || C < 0 ? -1 : (B && C);
            };
            if (ref == "90") {
                const bool r9 = v("R91") && v("R92"), r0 = v("R01") && v("R02");
                if (r9) { st[0] = 1; st[1] = 0; st[2] = 0; st[3] = 1; }
                else if (r0) pon_cuenta(0, 4, 0);
                else {
                    if (baja("CKA")) st[0] = neg(st[0]);
                    if (baja("CKB")) div5(1);
                }
                y["QA"] = st[0]; y["QB"] = st[1]; y["QC"] = st[2]; y["QD"] = st[3];
            } else {
                for (int g = 1; g <= 2; ++g) {
                    const std::string G = std::to_string(g);
                    const int b0 = 4 * g;
                    if (v(G + "CLR")) pon_cuenta(b0, 4, 0);
                    else {
                        if (baja(G + "CLKA")) st[b0] = neg(st[b0]);
                        if (baja(G + "CLKB")) div5(b0 + 1);
                    }
                    for (int k = 0; k < 4; ++k) y[G + "Q" + char('A' + k)] = st[b0 + k];
                }
            }
        }
    }
    // Los relojes de cada función, y lo que vale cada entrada asíncrona sin
    // hacer nada (casi siempre así, para que se vea contar)
    static std::vector<std::string> relojes(const std::string& ref) {
        if (ref == "74" || ref == "112") return {"1CLK", "2CLK"};
        if (ref == "165") return {"CLK", "CLKINH"};
        if (ref == "4017") return {"CP", "CE"};
        if (ref == "373" || ref == "573") return {"LE"};
        if (ref == "595") return {"SRCLK", "RCLK"};
        if (ref == "393") return {"1CLK", "2CLK"};
        if (ref == "4511") return {"LE"};
        if (ref == "4543") return {"LD"};
        if (ref == "4026" || ref == "4033") return {"CLK", "CLKINH"};
        if (ref == "4518") return {"1CP", "1E", "2CP", "2E"};
        if (ref == "192") return {"CPU", "CPD"};
        if (ref == "90") return {"CKA", "CKB"};
        if (ref == "390") return {"1CLKA", "1CLKB", "2CLKA", "2CLKB"};
        return {"CLK"};
    }
    static int quieta(const std::string& ref, const std::string& n) {
        if ((ref == "393" || ref == "390") && (n == "1CLR" || n == "2CLR")) return 0;
        if (n == "MR" || n == "1MR" || n == "2MR" || n == "RST" || n == "PE" || n == "CI" || n == "CTEN") return 0;
        if (n == "R01" || n == "R02" || n == "R91" || n == "R92" || (ref == "4543" && n == "BI")) return 0;
        if (n == "LT" && ref == "4033") return 0;
        if (n == "LT" || n == "BL" || n == "PL" || n == "DEI" || n == "RBI") return 1;
        if (n == "OE") return 0;
        if (n == "CLR" || n == "1CLR" || n == "2CLR" || n == "PRE" || n == "1PRE" || n == "2PRE" ||
            n == "SH_LD" || n == "LOAD" || n == "SRCLR") return 1;
        return -1;
    }

    void nivel_c() {
        grupo("10. El nivel C (L5): cada chip contra un oraculo con estado, 300 pasos al azar");
        unsigned chips = 0, pasos = 0, comparadas = 0;
        unsigned semilla = 12345;
        auto azar = [&]() { semilla = semilla * 1103515245u + 12345u; return (semilla >> 16) & 0x7fff; };
        for (auto& cp : M->tabla) {
            Chip& c = *cp;
            if (!es_c(*c.fun)) continue;
            ++chips;
            const std::string ref = c.fun->ref;
            std::vector<bool> ent, sal;
            pines_logica(*c.fun, ent, sal);
            const std::vector<std::string> rel = relojes(ref);
            Ent a, e;
            for (unsigned p = 1; p <= c.fun->patillas; ++p)
                if (ent[p]) { const std::string n = c.fun->nombre[p]; const int q = quieta(ref, n); e[n] = q < 0 ? 0 : q; }
            for (const auto& x : e) c.pon(patilla(c, x.first), x.second);
            // Lo que tarda en asentarse: seis retardos de la familia -las
            // cuatro etapas de un 393 y la salida; la CD4000B tarda 125 ns en
            // cada una-, y no menos de 300 ns
            const unsigned espera_c = std::max(300u, unsigned(6e9 * c.u->tpd().to_seconds() + 0.5));
            wait(espera_c, SC_NS);
            a = e;
            EstadoC S;
            std::string fallo;
            for (unsigned paso = 0; paso < 300 && fallo.empty(); ++paso) {
                a = e;
                if (paso % 2 == 0) {
                    // Los datos, al azar; las asíncronas, casi siempre quietas
                    for (auto& x : e) {
                        if (std::find(rel.begin(), rel.end(), x.first) != rel.end()) continue;
                        const int q = quieta(ref, x.first);
                        x.second = q >= 0 && azar() % 8 ? q : int(azar() & 1);
                    }
                } else {
                    const std::string& r = rel[azar() % rel.size()];
                    e[r] = 1 - e[r];
                }
                for (const auto& x : e)
                    if (x.second != a[x.first]) c.pon(patilla(c, x.first), x.second);
                wait(espera_c, SC_NS);
                ++pasos;
                std::map<std::string, int> y;
                oraculo_c(ref, a, e, S, y);
                // DEPURA=74HC112: la traza de ese chip, paso a paso (entradas | oraculo/chip)
                if (getenv("DEPURA") && ref_logica(*c.fam, *c.fun) == getenv("DEPURA")) {
                    std::printf("   paso %u:", paso);
                    for (const auto& x : e) std::printf(" %s=%d", x.first.c_str(), x.second);
                    std::printf(" |");
                    for (const auto& o : y) std::printf(" %s=%d/%s", o.first.c_str(), o.second, txt(c.nivel(patilla(c, o.first))));
                    std::printf("\n");
                }
                for (const auto& o : y) {
                    if (o.second < 0) continue;
                    ++comparadas;
                    const unsigned char q = c.nivel(patilla(c, o.first));
                    if (q != o.second && fallo.empty()) {
                        fallo = " (paso " + std::to_string(paso) + ": " + o.first + " = " + txt(q) +
                                ", tenia que ser " + txt((unsigned char)o.second) + ", con";
                        for (const auto& x : e) fallo += " " + x.first + "=" + std::to_string(x.second);
                        fallo += ")";
                    }
                }
            }
            if (!fallo.empty()) comprueba(false, ref_logica(*c.fam, *c.fun) + fallo);
        }
        char m[220];
        std::snprintf(m, sizeof m, "%u chips del nivel C (%u familias), %u pasos, %u salidas comparadas: "
                      "todas como el oraculo", chips, kNFamiliasLogica, pasos, comparadas);
        comprueba(g_mal == 0 && chips == 28 * kNFamiliasLogica, m);

        // Al encender, un biestable no sabe lo que vale: X hasta fijarlo
        Chip& d = *M->c74;
        comprueba(d.nivel(5) == NX && d.nivel(6) == NX, "74HC74 recien encendido, sin PRE ni CLR: 1Q y 1QN, X");
        d.pon(1, 0);
        wait(1, SC_US);
        comprueba(d.nivel(5) == N0 && d.nivel(6) == N1, "con 1CLR a 0, 1Q a 0 y 1QN a 1");
        d.pon(4, 0);
        wait(1, SC_US);
        comprueba(d.nivel(5) == N1 && d.nivel(6) == N1, "y con 1PRE tambien a 0, los dos a 1, como dice la hoja");

        // El 595: su registro de desplazamiento se ve, como casillas
        const Logica& u = *M->c595->u;
        std::string nombres;
        for (unsigned i = 0; i < u.n_observables(); ++i) nombres += std::string(" ") + u.observable(i).nombre;
        comprueba(nombres.find(" SR0 ") != std::string::npos && nombres.find(" SR7 ") != std::string::npos &&
                  nombres.find(" ST0 ") == std::string::npos,
                  "74HC595: SR0 a SR7, el registro de desplazamiento, son observables (las casillas); el de salida, no");

        // Los ESTADOS FALSOS de un contador asíncrono: un 74HC393 con un
        // 74AC138 detrás. De 3 (011) a 4 (100), QA baja, después QB y
        // después sube QC: pasa por 2 (010) y por 0 (000)
        Chip& k = *M->c393;
        Chip& dec = *M->c138;
        dec.pon(6, 1); dec.pon(4, 0); dec.pon(5, 0);
        k.pon(1, 1);
        k.pon(2, 1);
        wait(1, SC_US);
        k.pon(2, 0);
        for (int i = 0; i < 3; ++i) { k.pon(1, 0); wait(1, SC_US); k.pon(1, 1); wait(1, SC_US); }
        const bool en3 = dec.nivel(12) == N0;
        bool y2 = false, y0 = false;
        k.pon(1, 0);
        for (int i = 0; i < 160; ++i) {
            wait(250, sc_core::SC_PS);
            y2 = y2 || dec.nivel(13) == N0;
            y0 = y0 || dec.nivel(15) == N0;
        }
        wait(1, SC_US);
        comprueba(en3 && y2 && y0 && dec.nivel(11) == N0,
                  "74HC393 con un 74AC138 detras: de 3 a 4, Y2 e Y0 bajan un momento -los estados falsos 2 y "
                  "0 de la cascada- y se queda Y4");
    }

    // --- El nivel D (fase L6): con displays y en cascada --------------------
    void nivel_d() {
        grupo("11. El nivel D (L6): displays de 7 segmentos y contadores BCD");
        char m[260];
        // Un 74LS47 con un display de anodo comun: un 7 enciende a, b y c
        Chip& d = *M->d47;
        d.pon(3, 1); d.pon(5, 1);                       // LT y RBI, a 1
        d.pon(7, 1); d.pon(1, 1); d.pon(2, 1); d.pon(6, 0);   // D C B A = 0111
        wait(2, SC_US);
        std::string vistos;
        for (unsigned k = 0; k < 7; ++k) if (M->leds47[k]->on()) vistos += char('a' + k);
        const double i_a = M->leds47[0]->current() * 1e3;
        std::snprintf(m, sizeof m, "74LS47 con un display de anodo comun: el 7 enciende %s, con %.1f mA en la a "
                      "(5 V - 1,8 V - VOL, entre 330 ohm)", vistos.c_str(), i_a);
        comprueba(vistos == "abc" && i_a > 9.0 && i_a < 9.8, m);
        d.pon(3, 0);                                     // LT a 0: todo
        wait(2, SC_US);
        vistos.clear();
        for (unsigned k = 0; k < 7; ++k) if (M->leds47[k]->on()) vistos += char('a' + k);
        comprueba(vistos == "abcdefg", "con LT a 0, la prueba de lamparas: los siete");
        d.pon(3, 1);
        d.f[4]->v(0.0, 1.0);                             // BI a 0 desde fuera
        wait(2, SC_US);
        bool ninguno = true;
        for (auto& l : M->leds47) ninguno = ninguno && !l->on();
        comprueba(ninguno, "con BI/RBO a 0 desde fuera (BI), ninguno");
        d.f[4]->suelta();
        wait(2, SC_US);
        std::snprintf(m, sizeof m, "y suelto, su pull-up lo deja a %.2f V (un 1) y vuelve el 7", d.v(4));
        comprueba(d.v(4) > 4.5 && M->leds47[0]->on() && !M->leds47[3]->on(), m);

        // El apagado de los ceros a la izquierda: decenas y unidades a 0
        Chip& hi = *M->d47_msd;
        Chip& lo = *M->d47_lsd;
        for (Chip* c : {&hi, &lo}) { c->pon(3, 1); c->pon(7, 0); c->pon(1, 0); c->pon(2, 0); c->pon(6, 0); }
        hi.pon(5, 0);                                    // RBI de las decenas a 0
        wait(2, SC_US);
        auto todo_apagado = [](Chip& c) {
            bool r = true;
            for (unsigned p : {13u, 12u, 11u, 10u, 9u, 15u, 14u}) r = r && c.nivel(p) == N1;
            return r;
        };
        comprueba(todo_apagado(hi) && hi.nivel(4) == N0 && todo_apagado(lo),
                  "dos 74LS47 en cascada con 00: las decenas se apagan y bajan RBO, y las unidades tambien");
        lo.pon(7, 1); lo.pon(2, 1);                      // unidades: 5
        wait(2, SC_US);
        comprueba(todo_apagado(hi) && lo.nivel(13) == N0 && lo.nivel(12) == N1,
                  "con 05, las decenas siguen apagadas y las unidades dicen 5");
        hi.pon(7, 1);                                    // decenas: 1
        wait(2, SC_US);
        comprueba(hi.nivel(12) == N0 && hi.nivel(11) == N0 && hi.nivel(13) == N1 && hi.nivel(4) == N1,
                  "con 15, las decenas dicen 1 y sueltan RBO");

        // Las salidas de la CD4511B dan la corriente con bipolares
        for (Chip* c : {M->d4511b.get(), M->d4511hc.get()}) {
            c->pon(3, 1); c->pon(4, 1); c->pon(5, 0);
            c->pon(7, 0); c->pon(1, 0); c->pon(2, 0); c->pon(6, 0);   // 0: la a luce
        }
        wait(3, SC_US);
        const double ib = M->led4511b->current() * 1e3, ih = M->led4511hc->current() * 1e3;
        std::snprintf(m, sizeof m, "la a de una CD4511B con un LED de 330 ohm: %.2f V y %.1f mA (VDD - 1 V, 22,5 "
                      "ohm); la de un 74HC4511, %.1f mA", M->d4511b->v(13), ib, ih);
        comprueba(ib > 6.0 && ib < 6.5 && M->d4511b->v(13) > 3.8 && M->d4511b->v(13) < 4.0 && ih > 6.5, m);
        Chip& c11 = *M->d4511b;
        c11.pon(5, 1);                                   // LE a 1: guarda el 0
        c11.pon(7, 1);                                   // y aunque D0 cambie...
        wait(3, SC_US);
        comprueba(c11.nivel(13) == N1 && c11.nivel(12) == N1 && c11.nivel(14) == N0,
                  "CD4511B con LE a 1: guarda el 0 aunque cambie D0");

        // El 4543 y su fase: con PH a 1, todas las salidas al reves
        Chip& f = *M->d4543;
        f.pon(1, 1); f.pon(7, 0); f.pon(6, 0);
        f.pon(5, 1); f.pon(3, 0); f.pon(2, 0); f.pon(4, 0);   // 1: b y c
        wait(1, SC_US);
        const bool ph0 = f.nivel(9) == N0 && f.nivel(10) == N1 && f.nivel(11) == N1;
        f.pon(6, 1);
        wait(1, SC_US);
        comprueba(ph0 && f.nivel(9) == N1 && f.nivel(10) == N0 && f.nivel(11) == N0,
                  "74HC4543 con un 1: b y c a 1 con PH a 0, y todas al reves con PH a 1 (la contrafase de un LCD)");

        // Dos CD4033B: los ceros a la izquierda, y la prueba de lamparas
        Chip& m3 = *M->d4033_msd;
        Chip& l3 = *M->d4033_lsd;
        for (Chip* c : {&m3, &l3}) { c->pon(14, 0); c->pon(2, 0); c->pon(1, 0); c->pon(15, 1); }
        m3.pon(3, 0);
        wait(2, SC_US);
        for (Chip* c : {&m3, &l3}) c->pon(15, 0);
        wait(2, SC_US);
        comprueba(m3.nivel(10) == N0 && m3.nivel(4) == N0 && l3.nivel(10) == N0 && l3.nivel(13) == N0,
                  "dos CD4033B en 00 con el RBI de las decenas a 0: las dos apagadas, y RBO de las decenas a 0");
        l3.pon(1, 1);                                    // unidades: 1
        wait(2, SC_US);
        comprueba(m3.nivel(10) == N0 && l3.nivel(12) == N1 && l3.nivel(13) == N1 && l3.nivel(10) == N0,
                  "con 01, las decenas apagadas y las unidades dicen 1 (b y c)");
        m3.pon(14, 1);
        wait(2, SC_US);
        comprueba(m3.nivel(10) == N1 && m3.nivel(7) == N1 && m3.nivel(4) == N0,
                  "LT a 1 en las decenas: los siete encendidos");

        // Un 74LS90 con QA a CKB cuenta en BCD
        Chip& n = *M->d90;
        n.pon(2, 1); n.pon(3, 1); n.pon(6, 0); n.pon(7, 0); n.pon(14, 1);
        wait(1, SC_US);
        n.pon(2, 0);
        auto cuenta90 = [&]() {
            const unsigned char q[4] = {n.nivel(12), n.nivel(9), n.nivel(8), n.nivel(11)};
            int x = 0;
            for (int k = 0; k < 4; ++k) { if (q[k] > 1) return -1; x |= q[k] << k; }
            return x;
        };
        std::string seq;
        for (int i = 0; i < 11; ++i) {
            n.pon(14, 0); wait(1, SC_US); n.pon(14, 1); wait(1, SC_US);
            seq += std::to_string(cuenta90());
        }
        std::snprintf(m, sizeof m, "74LS90 con QA a CKB: once flancos de bajada en CKA dan %s", seq.c_str());
        comprueba(seq == "12345678901", m);
        n.pon(6, 1); n.pon(7, 1);
        wait(1, SC_US);
        comprueba(cuenta90() == 9, "y con R9(1) y R9(2) a 1, el 9");
        n.pon(6, 0); n.pon(7, 0);

        // La persistencia del ojo: un LED encendido un cuarto de cada ms
        Led& l = *M->led_mux;
        double i_on = 0.0;
        bool siempre = true;
        for (int k = 0; k < 150; ++k) {
            M->f_mux->v(5.0, 1.0);
            wait(250, SC_US);
            i_on = l.current();
            M->f_mux->v(0.0, 1.0);
            wait(750, SC_US);
            if (k > 20) siempre = siempre && l.valor_observable(0) == 1.f;
        }
        const double visto = l.valor_observable(1) / 1e3;
        std::snprintf(m, sizeof m, "un LED con persistencia de 20 ms, encendido 250 us de cada 1 ms: se ve encendido, "
                      "con %.2f mA de los %.2f de cuando luce (un cuarto)", visto * 1e3, i_on * 1e3);
        comprueba(siempre && i_on > 0.0 && std::fabs(visto / i_on - 0.25) < 0.04, m);
        wait(100, SC_MS);
        comprueba(l.valor_observable(0) == 0.f, "y apagado del todo, a los 100 ms se ve apagado");
    }

    void por_pin() {
        grupo("8. Los <retardo>: por el pin que provoca el cambio");
        Chip& h = *M->r125;                 // 1OE activo a 0
        h.pon(2, 1); h.pon(1, 1);
        wait(1, SC_US);
        ve(mide_en(h, 1, 0, 3, N1), 20.0, "74HC125, 1OE: de Z a 1, tPZH 20 ns");
        ve(mide_en(h, 1, 1, 3, NZ), 12.0, "de 1 a Z, tPHZ 12 ns");
        h.pon(2, 0);
        wait(1, SC_US);
        ve(mide_en(h, 1, 0, 3, N0), 15.0, "de Z a 0, tPZL 15 ns");
        ve(mide_en(h, 1, 1, 3, NZ), 10.0, "de 0 a Z, tPLZ 10 ns");
        h.pon(1, 0);
        wait(1, SC_US);
        ve(mide_en(h, 2, 1, 3, N1), 5.0, "y 1A, con la salida habilitada: tPLH 5 ns");
        ve(mide_en(h, 2, 0, 3, N0), 7.0, "y tPHL 7 ns");
        comprueba(h.u->retardo("1OE", NZ, N1) == sc_core::sc_time(20, SC_NS) &&
                  h.u->retardo("1A", N1, N0) == sc_core::sc_time(7, SC_NS) &&
                  h.u->retardo("1OE", N1, N0) == h.u->tphl(),
                  "retardo(pin, desde, hasta) dice lo mismo; lo que el <retardo> no da, la familia");

        Chip& c = *M->r_comodin;            // 1Y = /(1A 1B)
        c.pon(1, 0); c.pon(2, 1); c.pon(4, 0); c.pon(5, 1);
        wait(1, SC_US);
        ve(mide_en(c, 1, 1, 3, N0), 3.0, "pin=\"*\" tpd=\"3\": 1A baja 1Y en 3 ns");
        ve(mide_en(c, 2, 0, 3, N1), 11.0, "1B con tplh 11: 1Y sube en 11 ns");
        ve(mide_en(c, 2, 1, 3, N0), 3.0, "y lo que 1B no da (tphl), del comodin: 3 ns");
        ve(mide_en(c, 4, 1, 6, N0), 13.0, "pin=\"*\" a=\"2Y\" tpd=\"13\": 2A baja 2Y en 13 ns");

        Chip& x = *M->r_x;
        x.pon(1, 1); x.pon(2, 1);
        wait(1, SC_US);
        ve(mide_en(x, 1, -2, 3, NX), 6.0, "a X, sin tpx: el mayor de los del pin (6 ns)");
        ve(mide_en(x, 1, 1, 3, N0), 6.0, "y desde X, igual");
        ve(mide_en(x, 2, -2, 3, NX), 2.0, "con tpx=\"2\": 2 ns");
        x.pon(2, 1); x.pon(1, 0);
        wait(1, SC_US);
        // El inercial con una causa nueva: 1A sube (1Y baja en 6 ns), y a los
        // 1 ns 1B va a X (tpx 2): manda el nuevo, desde que llega
        const sc_time t0 = sc_core::sc_time_stamp();
        x.pon(1, 1);
        wait(1, SC_NS);
        x.f[2]->v(2.5);
        bool limpio = true;
        while (x.nivel(3) != NX && sc_core::sc_time_stamp() - t0 < sc_time(50, SC_NS)) {
            limpio = limpio && x.nivel(3) == N1;
            wait(10, sc_core::SC_PS);
        }
        ve((sc_core::sc_time_stamp() - t0).to_seconds() * 1e9, 3.0,
           "un cambio pendiente que otra entrada cambia: se reprograma con el retardo nuevo");
        comprueba(limpio, "y el que estaba pendiente (a 0) no llega a salir");
        x.pon(2, 1); x.pon(1, 1);
        wait(1, SC_US);

        Chip& e = *M->r_escala;             // HC a 3 V: 30,6 ns frente a 8,667 a 5 V
        e.pon(2, 1); e.pon(1, 0);
        Chip& f = *M->r_sin_escala;
        f.pon(2, 1); f.pon(1, 0);
        wait(1, SC_US);
        ve(mide_en(e, 1, 1, 3, N0), 10.0 * 30.6 / (8.0 + 2.0 / 3.0),
           "escala_vcc=\"si\": 10 ns a 5 V son 35,3 a 3 V, como la familia");
        ve(mide_en(f, 1, 1, 3, N0), 10.0, "y sin el, 10 ns a cualquier VCC");

        Chip& t = *M->r_pin_tpd;
        t.pon(2, 1); t.pon(1, 0);
        wait(1, SC_US);
        ve(mide_en(t, 1, 1, 3, N0), 2.0, "tpd=\"7\" tphl=\"2\" en un pin: tphl 2 ns");
        ve(mide_en(t, 1, 0, 3, N1), 7.0, "y los demas, 7");
        Chip& q = *M->r_pieza;
        q.pon(2, 1); q.pon(1, 0);
        wait(1, SC_US);
        ve(mide_en(q, 1, 1, 3, N0), 1.0, "lo que el pin no da, el tpd= de la pieza");
        ve(mide_en(q, 2, 0, 3, N1), 1.0, "y un pin sin <retardo>, tambien");

        Chip& d = *M->r_dos;                // 1A tphl 9, 1B tphl 4
        d.pon(1, 0); d.pon(2, 0);
        wait(1, SC_US);
        const sc_time t1 = sc_core::sc_time_stamp();
        d.pon(1, 1); d.pon(2, 1);
        while (d.nivel(3) != N0) wait(10, sc_core::SC_PS);
        ve((sc_core::sc_time_stamp() - t1).to_seconds() * 1e9, 9.0,
           "las dos entradas a la vez: el mayor, 9 ns");
    }

    void retardo() {
        grupo("3. El retardo: tPLH y tPHL, interpolados en VCC, e inercial");
        char m[200];
        struct Caso { Chip* c; const char* que; double lh, hl; };
        const Caso casos[] = {
            {M->ls_t.get(),  "74LS00 a 5 V: tPLH 9 ns y tPHL 10 ns, los de la hoja", 9.0, 10.0},
            {M->ac_t.get(),  "74AC00 a 5 V: tPLH 6 ns y tPHL 4,5 ns", 6.0, 4.5},
            {M->ac_t2.get(), "74AC00 a 4,15 V: a medio camino de las filas de 3,3 y 5 V, 6,5 y 5 ns", 6.5, 5.0},
            {M->hc_t.get(),  "74HC00 a 5 V: entre 9 ns (4,5 V) y 8 ns (6 V), 8,667 ns", 8.0 + 2.0 / 3.0, 8.0 + 2.0 / 3.0},
            {M->hc_t3.get(), "74HC00 a 3 V: entre 45 ns (2 V) y 9 ns (4,5 V), 30,6 ns", 30.6, 30.6},
        };
        for (const Caso& k : casos) {
            Chip& c = *k.c;
            c.pon(2, 1);
            c.pon(1, 0);
            wait(1, SC_US);
            const double hl = mide(c, 1);
            const double lh = mide(c, 0);
            std::snprintf(m, sizeof m, "%s (mide %.3f y %.3f)", k.que, lh, hl);
            comprueba(cerca(lh, k.lh) && cerca(hl, k.hl) &&
                      cerca(c.u->tplh().to_seconds() * 1e9, k.lh) &&
                      cerca(c.u->tphl().to_seconds() * 1e9, k.hl), m);
        }
        comprueba(M->ls_t->u->tpd() == M->ls_t->u->tphl(),
                  "tpd() es el mayor de los dos: el que se usa para ir a Z o a X");

        Chip& c = *M->hc_t;                 // 1Y = /(1A 1B), con 1B a 1 y 1A a 1
        c.pon(1, 1);
        wait(1, SC_US);
        c.pon(1, 0);
        wait(5, SC_NS);
        c.pon(1, 1);                        // un pulso de 5 ns, mas corto que el retardo
        bool quieta = true;
        for (unsigned k = 0; k < 40; ++k) {
            wait(1, SC_NS);
            quieta = quieta && c.nivel(3) == N0 && c.v(3) < 0.1;
        }
        comprueba(quieta, "un pulso de 5 ns en la entrada no llega a la salida: 40 ns a 0");
        c.pon(1, 0);
        wait(12, SC_NS);
        c.pon(1, 1);                        // y uno de 12 ns, que si
        bool paso = false;
        for (unsigned k = 0; k < 40; ++k) {
            wait(1, SC_NS);
            paso = paso || c.nivel(3) == N1;
        }
        comprueba(paso && c.nivel(3) == N0, "y uno de 12 ns, mas largo que el retardo, si: sale un pulso");
    }

    void lazo() {
        grupo("4. Un lazo: el biestable SR de dos NAND (1A = /S, 2A = /R)");
        Chip& c = *M->sr;
        c.pon(1, 1); c.pon(4, 0);           // reset
        wait(1, SC_US);
        c.pon(4, 1);
        wait(1, SC_US);
        comprueba(c.nivel(3) == N0 && c.nivel(6) == N1, "con /R a 0 y suelto: Q = 0, /Q = 1, y se queda");
        c.pon(1, 0);
        wait(1, SC_US);
        c.pon(1, 1);
        wait(1, SC_US);
        comprueba(c.nivel(3) == N1 && c.nivel(6) == N0, "con /S a 0 y suelto: Q = 1, y se queda");
    }

    void alimentacion() {
        grupo("5. La alimentacion");
        Chip& c = *M->hc_pot;
        c.pon(1, 1);
        wait(1, SC_US);
        comprueba(c.nivel(2) == N0, "a 5 V, el inversor invierte");
        c.vcc->v(0.0, 0.1);
        wait(1, SC_US);
        comprueba(!c.u->encendido() && c.nivel(2) == NZ, "sin VCC, la salida es Z");
        c.vcc->v(6.5, 0.1);
        wait(1, SC_US);
        const Logica& u = *c.u;
        const unsigned i_fuera = u.n_observables() - 2;
        comprueba(u.encendido() && u.valor_observable(i_fuera) == 1.f,
                  "a 6,5 V funciona, y fuera_de_rango lo dice");
        c.vcc->v(5.0, 0.1);
        wait(1, SC_US);
        comprueba(u.valor_observable(i_fuera) == 0.f && u.valor_observable(u.n_observables() - 3) == 5.f,
                  "y a 5 V se calla; el observable VCC dice 5 V");
    }

    void observables() {
        grupo("6. Lo que se observa");
        Chip& c = *M->hc_osc;
        const Logica& u = *c.u;
        unsigned i1a = 0, i1y = 0;
        for (unsigned i = 0; i < u.n_observables(); ++i) {
            if (std::string(u.observable(i).nombre) == "1A") i1a = i;
            if (std::string(u.observable(i).nombre) == "1Y") i1y = i;
        }
        comprueba(u.n_observables() == 12 + 3 && std::string(u.observable(i1a).unidad) == "nivel",
                  "un 74HC04: 12 observables de unidad nivel, mas VCC y las dos alarmas");
        for (unsigned k = 0; k < 50; ++k) { c.pon(1, int(k & 1)); wait(500, SC_NS); }
        comprueba(u.valor_observable(i1a) == 4.f && u.valor_observable(i1y) == 4.f,
                  "con un reloj de 1 MHz en 1A, 1A y 1Y dicen 4: conmutando");
        wait(20, SC_MS);
        comprueba(u.valor_observable(i1a) == 1.f && u.valor_observable(i1y) == 0.f,
                  "y 17 ms despues de parar, otra vez su nivel");

        Chip& s = *M->hc14;                 // VIH 3,5 V, VIL 1,5 V a 5 V
        s.f[1]->v(4.0); wait(1, SC_US);
        s.f[1]->v(2.5); wait(1, SC_US);
        const bool arriba = s.nivel(1) == N1 && s.nivel(2) == N0;
        s.f[1]->v(1.0); wait(1, SC_US);
        s.f[1]->v(2.5); wait(1, SC_US);
        comprueba(arriba && s.nivel(1) == N0 && s.nivel(2) == N1,
                  "Schmitt (74HC14): con 2,5 V se queda donde estaba, sin X");

        Chip& o = *M->ls03;                 // 1Y y 2Y en un bus con 4,7 kohm
        o.pon(1, 1); o.pon(2, 1); o.pon(4, 0); o.pon(5, 0);
        wait(1, SC_US);
        comprueba(o.nivel(3) == N0 && M->n_bus->voltage() < 0.5,
                  "colector abierto: una salida a 0 tira del bus aunque la otra este a 1");
        o.pon(1, 0);
        wait(1, SC_US);
        comprueba(o.nivel(3) == N1 && M->n_bus->voltage() > 4.9,
                  "y con las dos a 1, el bus es del pull-up: 5 V");
    }
};

// --- El XML, antes de simular -----------------------------------------------
static std::unique_ptr<Netlist> g_xml;
static NodeMap g_nodos_xml;
static void xml() {
    grupo("7. Desde el XML de una placa");
    const std::string texto =
        "<placa nombre=\"l1\">\n"
        "  <nodo id=\"v5\" externo=\"si\"/> <nodo id=\"masa\" externo=\"si\"/> <nodo id=\"y\" externo=\"si\"/>\n"
        "  <componente tipo=\"Fuente\" id=\"F1\" v=\"5\"><pin nombre=\"pin\" nodo=\"v5\"/></componente>\n"
        "  <componente tipo=\"Gnd\" id=\"G1\"><pin nombre=\"pin\" nodo=\"masa\"/></componente>\n"
        "  <componente tipo=\"Logica\" id=\"U1\" ref=\"74HC04\" tpd=\"0\">\n"
        "    <pin nombre=\"VCC\" nodo=\"v5\"/> <pin nombre=\"7\" nodo=\"masa\"/>\n"
        "    <pin nombre=\"1A\" nodo=\"masa\"/> <pin nombre=\"2\" nodo=\"y\"/>\n"
        "  </componente>\n"
        "  <componente tipo=\"Logica\" id=\"U6\" ref=\"74HC125\">\n"
        "    <pin nombre=\"VCC\" nodo=\"v5\"/> <pin nombre=\"GND\" nodo=\"masa\"/>\n"
        "    <retardo pin=\"1OE 2OE\" tpzh=\"18\" tpzl=\"16\" tphz=\"12\" tplz=\"10\"/>\n"
        "    <retardo pin=\"1OE\" a=\"1Y\" tpzh=\"25\"/>\n"
        "    <retardo pin=\"*\" tpd=\"4\" escala_vcc=\"si\"/>\n"
        "  </componente>\n"
        "</placa>\n";
    XmlLector lx;
    comprueba(lx.parse(texto), "la placa se lee");
    g_xml.reset(new Netlist);
    const std::string e = netlist_desde_xml(*g_xml, lx.raiz());
    comprueba(e.empty(), "y es un netlist" + (e.empty() ? std::string() : ": " + e));
    const std::vector<std::string> v = g_xml->valida(g_nodos_xml);
    std::string todo;
    for (const std::string& s : v) todo += " | " + s;
    comprueba(v.empty(), "que valida sin errores: VCC y 1A por nombre, 7 y 2 por numero" + todo);
    g_xml->construye(g_nodos_xml);
    Logica* u = g_xml->como<Logica>("U1");
    comprueba(u && std::string(u->familia().nombre) == "HC" && std::string(u->funcion().ref) == "04" &&
              u->tpd() == sc_core::SC_ZERO_TIME,
              "y construye un 74HC04 con tpd = 0");
    Logica* u6 = g_xml->como<Logica>("U6");
    comprueba(u6 && u6->retardo("1OE", NZ, N1) == sc_core::sc_time(25, SC_NS) &&
              u6->retardo("1OE", NZ, N0) == sc_core::sc_time(16, SC_NS) &&
              u6->retardo("2OE", N1, NZ) == sc_core::sc_time(12, SC_NS) &&
              u6->retardo("2A", N1, N0) == sc_core::sc_time(4, SC_NS),
              "y un 74HC125 con sus <retardo>: pin y salida, pin, y el comodin");
    // Los errores, por el creador de la ficha
    auto falla = [](const char* comp, const char* que) {
        const std::string t = std::string("<placa nombre=\"m\"><nodo id=\"a\" externo=\"si\"/><nodo id=\"b\" externo=\"si\"/>") + comp + "</placa>";
        XmlLector l;
        l.parse(t);
        Netlist nl;
        NodeMap nm;
        if (!netlist_desde_xml(nl, l.raiz()).empty()) return std::string("(no se lee)");
        try { nl.construye(nm); } catch (const sc_core::sc_report& r) { return std::string(r.what()); }
        (void)que;
        return std::string();
    };
    sc_core::sc_report_handler::set_actions("netlist", sc_core::SC_ERROR, sc_core::SC_THROW);
    const std::string e1 = falla("<componente tipo=\"Logica\" id=\"U2\" ref=\"74HC999\">"
                                 "<pin nombre=\"VCC\" nodo=\"a\"/><pin nombre=\"GND\" nodo=\"b\"/></componente>", "");
    comprueba(e1.find("la funcion de 74HC999 no esta") != std::string::npos, "74HC999: la funcion no esta, y dice las que hay");
    const std::string e2 = falla("<componente tipo=\"Logica\" id=\"U3\" ref=\"74HC00\">"
                                 "<pin nombre=\"VCC\" nodo=\"a\"/><pin nombre=\"9Z\" nodo=\"b\"/></componente>", "");
    comprueba(e2.find("no tiene la patilla '9Z'") != std::string::npos, "una patilla que no tiene");
    const std::string e3 = falla("<componente tipo=\"Logica\" id=\"U4\" ref=\"74HC20\">"
                                 "<pin nombre=\"VCC\" nodo=\"a\"/><pin nombre=\"GND\" nodo=\"b\"/>"
                                 "<pin nombre=\"3\" nodo=\"b\"/></componente>", "");
    comprueba(e3.find("NC") != std::string::npos, "una patilla NC del 7420");
    const std::string e4 = falla("<componente tipo=\"Logica\" id=\"U5\" ref=\"74HC00\">"
                                 "<pin nombre=\"VCC\" nodo=\"a\"/></componente>", "");
    comprueba(e4.find("le faltan VCC y GND") != std::string::npos, "sin GND");
    // Los <retardo> mal escritos
    struct MalR { const char* r; const char* dice; const char* que; };
    const MalR malos[] = {
        {"<retardo pin=\"1A\" tpq=\"3\"/>", "no tiene el atributo 'tpq'", "un atributo que no existe"},
        {"<retardo pin=\"1Y\" tpd=\"3\"/>", "no es una entrada", "pin= que es una salida"},
        {"<retardo pin=\"1A\" a=\"2A\" tpd=\"3\"/>", "no es una salida", "a= que es una entrada"},
        {"<retardo pin=\"1A\" a=\"2Y\" tpd=\"3\"/>", "1A no gobierna 2Y", "a= que el pin no gobierna"},
        {"<retardo pin=\"1A\"/>", "no da ningun retardo", "sin tiempos"},
        {"<retardo tpd=\"3\"/>", "necesita pin=", "sin pin="},
        {"<retardo pin=\"1A\" tplh=\"-1\"/>", "va de 0 a 1000000 ns", "un tiempo negativo"},
        {"<retardo pin=\"1A\" tpd=\"3\" escala_vcc=\"quiza\"/>", "escala_vcc es si o no", "escala_vcc raro"},
        {"<retardo pin=\"1A 1\" tpd=\"3\"/>", "1A sale dos veces", "el mismo pin dos veces (por nombre y numero)"},
    };
    for (const MalR& m : malos) {
        const std::string c = std::string("<componente tipo=\"Logica\" id=\"U7\" ref=\"74HC00\">"
                                          "<pin nombre=\"VCC\" nodo=\"a\"/><pin nombre=\"GND\" nodo=\"b\"/>") +
                              m.r + "</componente>";
        const std::string r = falla(c.c_str(), "");
        comprueba(r.find(m.dice) != std::string::npos, std::string("<retardo>: ") + m.que +
                  (r.find(m.dice) != std::string::npos ? std::string() : " | " + r));
    }
    {
        const std::string r = falla("<componente tipo=\"Logica\" id=\"U8\" ref=\"74HC244\">"
                                    "<pin nombre=\"VCC\" nodo=\"a\"/><pin nombre=\"GND\" nodo=\"b\"/>"
                                    "<retardo pin=\"1OE\" a=\"2Y1\" tpd=\"3\"/></componente>", "");
        const FuncionLogica* f283 = busca_funcion_logica("283");
        comprueba(r.find("1OE no gobierna 2Y1") != std::string::npos && f283 &&
                      gobierna_logica(*f283, 5, 9) && !gobierna_logica(*f283, 12, 4),
                  "<retardo> en el nivel B: 1OE de un 244 no gobierna 2Y1; A0 de un 283 si gobierna "
                  "COUT, a traves de sus acarreos, y A3 no gobierna S0");
    }
    {
        XmlLector l;
        l.parse("<placa nombre=\"m\"><nodo id=\"a\" externo=\"si\"/>"
                "<componente tipo=\"Fuente\" id=\"F9\" v=\"5\"><pin nombre=\"pin\" nodo=\"a\"/>"
                "<retardo pin=\"*\" tpd=\"3\"/></componente></placa>");
        Netlist nl;
        NodeMap nm;
        std::string r = netlist_desde_xml(nl, l.raiz());
        for (const std::string& x : nl.valida(nm)) r += x;
        comprueba(r.find("no admite <retardo>") != std::string::npos,
                  "un <retardo> en una pieza que no es Logica: valida lo rechaza");
    }
}
static void xml_despues() {
    Logica* u = g_xml->como<Logica>("U1");
    comprueba(u && u->nivel("1A") == N0 && u->nivel("1Y") == N1 &&
              g_nodos_xml["y"].voltage() > 4.9,
              "simulando: 1A a masa, 1Y (la patilla 2) a 5 V");
}

int sc_main(int, char*[]) {
    sc_core::sc_report_handler::set_actions("logica", sc_core::SC_WARNING, sc_core::SC_DISPLAY);
    std::printf("prueba_logica: la pieza Logica (doc/analisis_logica_7400.md, L1, L4 y L5)\n");
    monta();
    xml();
    Estimulo est("estimulo");
    sc_core::sc_start();
    grupo("7b. Y el de la placa, simulando");
    xml_despues();
    std::printf("\n%u comprobaciones, %u fallos\n", g_ok + g_mal, g_mal);
    std::fflush(stdout);
    // Las piezas no se destruyen: el kernel de SystemC ya no esta, y lo que
    // queda de la simulacion se va con el proceso
    g_xml.release();
    return g_mal ? 1 : 0;
}
