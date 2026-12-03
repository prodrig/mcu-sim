// =============================================================================
// logica.h — La pieza `Logica`: un chip de la serie 7400, TTL o CMOS
//
// Fase L1 de doc/analisis_logica_7400.md. Una pieza es UN CHIP (`U1`, un
// 74HC00), como en un esquema: sus puertas no son piezas aparte, se cablean
// por sus pines. Dos ejes, que no se mezclan:
//
//   LA FAMILIA (LS, HC, AC, LVC...) es la parte ELÉCTRICA: los umbrales de
//   entrada, el Thevenin de la salida a nivel alto y a nivel bajo, la carga
//   de una entrada TTL, si la entrada acepta más que VCC y el retardo. Sale
//   de la hoja del 00 de la familia (L0, `biblioteca/fuentes/ti/logica/`).
//   LA FUNCIÓN (00, 04, 125...) es la parte LÓGICA: qué puertas hay y en qué
//   patillas. Sale de funciones.xml. Las dos llegan aquí ya compiladas, en
//   logica_tabla.h, que escribe biblioteca/herramientas/genera_logica.py.
//
// LO QUE HACE, pin a pin (análisis §5.2):
//
//   * Una SALIDA es un driver: {VCC, R_alta} o {GND, R_baja}, con la R de la
//     familia a la VCC que haya (interpolada entre las filas de la hoja). En
//     TTL el nivel alto no llega a VCC: es VCC - caida. Una salida abierta
//     (03, 05) solo tira a masa; una de tres estados deshabilitada (125, 126)
//     se suelta. Una salida que vale X (porque lo vale su entrada) se pone a
//     VCC/2 con la R de nivel bajo: lo indeterminado se propaga como lo que
//     es, y lo ve quien esté detrás.
//   * Una ENTRADA lee su nodo con los umbrales de la familia: por debajo de
//     VIL es 0, por encima de VIH es 1, y en medio X. Una entrada CMOS al aire
//     es X. Una entrada TTL además CARGA el nodo: un Thevenin a VCC - 0,7 V
//     que da IIL a 0,4 V; eso es el fan-out, y eso es lo que pone a 1 una
//     entrada TTL al aire. Las entradas Schmitt (14, 132) suben en VIH y bajan
//     en VIL, sin X: la histéresis es la de la familia, no la del 14 (§3.1).
//   * Con `umbral="tipico"` conmuta en un punto, sin banda X: VCC/2 en CMOS y
//     1,4 V en TTL y en las familias «T»; las Schmitt, en 0,56 y 0,36 VCC (los
//     típicos del HC14 a 4,5 V).
//   * La ALIMENTACIÓN es la diferencia entre los nodos de VCC y GND. Por
//     debajo de la mitad de la VCC mínima el chip está apagado: todas sus
//     salidas en alta impedancia y las entradas TTL sueltas. Fuera del rango
//     de la hoja, sigue funcionando y lo dice (`fuera_de_rango`).
//   * Una entrada por encima de lo que admite —VCC + 0,5 V, o la tensión fija
//     de las familias que toleran— es la alarma `sobretension`.
//   * EL RETARDO es INERCIAL (§5.4): un cambio de salida se aplica un retardo
//     después de que cambie lo que lo causa, y si la causa vuelve antes, no se
//     aplica. Hay dos, los de la hoja: tPLH para subir (a 1) y tPHL para bajar
//     (a 0); a Z o a X, el mayor de los dos. Los dos se INTERPOLAN EN VCC
//     entre las filas de la hoja (un HC tarda 9 ns a 4,5 V y 45 ns a 2 V), y
//     fuera de ellas se quedan con la más cercana. Con `tpd=` los dos valen lo
//     mismo; con 0 se aplica en el ciclo delta siguiente, y un lazo
//     combinacional (dos NAND cruzadas) necesita más de 0.
//
// LO QUE DEJA VER (§5.3): un observable por patilla con señal —las de VCC y
// GND no— con el nombre de la hoja (`1A`, `1Y`, `1OE`) y la unidad `nivel`:
// 0, 1, X = 2, Z = 3, y 4 si ha cambiado más de una vez en el último 1/60 s
// simulado (la ventana muestrea a 60 Hz y no lo vería). Además `VCC`, en
// voltios, y las alarmas `fuera_de_rango` y `sobretension`.
//
// LAS DEL NIVEL D (fase L6, §18): los decodificadores de 7 segmentos y los
// contadores BCD son ecuaciones de los niveles B y C, y lo que añaden es la
// SALIDA de cada patilla, cuando no es la de la familia (SalidaEspLogica y
// ElectricaLogica, de logica_tabla.h): abierta (las a-g del 47), abierta con
// su pull-up interno (las del 48, el BI/RBO, que se suelta a VCC por su R y
// se lee: es de ida y vuelta) y la fuerza de la hoja en unas familias (las
// salidas bipolares de la CD4511B: VDD - caida con su R). La serie 4000B es
// una familia más (CD4000B, de la hoja de la CD4001B); su ref, como en las
// hojas: CD4511B (parte_ref_logica, ref_logica).
//
// LO QUE NO HACE: el consumo (el chip no carga su VCC), la histéresis propia
// de las Schmitt, la corriente de corto de una salida y la matriz de qué
// función existe en qué familia (se puede pedir un 74LVC132 aunque no exista).
// Lo de los niveles B y C, en la ficha de la pieza (netlist_parts.h).
// =============================================================================
#ifndef STM32_PARTS_LOGICA_H
#define STM32_PARTS_LOGICA_H

#include <systemc>
#include <algorithm>
#include <cctype>
#include <cmath>
#include <cstdio>
#include <cstring>
#include <string>
#include <vector>
#include "../common/analog_net.h"
#include "part_base.h"
#include "logica_tabla.h"

namespace stm32 {

// Los cuatro niveles, y el quinto, que solo es de los observables
typedef unsigned char NivelLogico;
constexpr NivelLogico N0 = 0, N1 = 1, NX = 2, NZ = 3, NConmuta = 4;

inline const FamiliaLogica* busca_familia_logica(const std::string& n) {
    for (unsigned i = 0; i < kNFamiliasLogica; ++i)
        if (n == kFamiliasLogica[i].nombre) return &kFamiliasLogica[i];
    return nullptr;
}
inline const FuncionLogica* busca_funcion_logica(const std::string& r) {
    for (unsigned i = 0; i < kNFuncionesLogica; ++i)
        if (r == kFuncionesLogica[i].ref) return &kFuncionesLogica[i];
    return nullptr;
}
// `74HC00` (o `SN74HC00`, `CD74HC4017`, `74hc00`) -> familia HC y función
// 00. La serie 4000B (fase L6) se escribe como en sus hojas: `CD4511B` (o
// `CD4511BE`, `4511B`) -> familia CD4000B y función 4511. false si no es de
// ninguna, o la familia o la función no están en la tabla.
inline bool parte_ref_logica(const std::string& ref, const FamiliaLogica*& fam,
                             const FuncionLogica*& fun) {
    fam = nullptr; fun = nullptr;
    std::string r;
    for (char ch : ref) r.push_back(char(std::toupper(static_cast<unsigned char>(ch))));
    if (r.rfind("SN", 0) == 0) r = r.substr(2);
    else if (r.rfind("CD", 0) == 0) r = r.substr(2);
    if (r.rfind("74", 0) == 0) {
        r = r.substr(2);
        // La familia más larga que encaje (CD4000B también vale aquí: es
        // como se nombra en las pruebas, «74» + familia + función)
        // (con su función, si la hay; si no, la que encaje, para decir que
        // la función no está)
        size_t mejor = 0;
        bool con_fun = false;
        for (unsigned i = 0; i < kNFamiliasLogica; ++i) {
            const std::string n = kFamiliasLogica[i].nombre;
            if (r.rfind(n, 0) != 0) continue;
            const bool f = busca_funcion_logica(r.substr(n.size())) != nullptr;
            if ((f && !con_fun) || (f == con_fun && n.size() > mejor)) {
                mejor = n.size(); con_fun = f; fam = &kFamiliasLogica[i];
            }
        }
        if (!fam) {
            size_t i = 0;
            while (i < r.size() && std::isalpha(static_cast<unsigned char>(r[i]))) ++i;
            fun = busca_funcion_logica(r.substr(i));
            return false;
        }
        fun = busca_funcion_logica(r.substr(mejor));
        return fam && fun;
    }
    // 4511B, 4511BE: la serie 4000B
    size_t i = 0;
    while (i < r.size() && std::isdigit(static_cast<unsigned char>(r[i]))) ++i;
    if (i < 4 || i >= r.size() || r[i] != 'B' || r[0] != '4') return false;
    fam = busca_familia_logica("CD4000B");
    fun = busca_funcion_logica(r.substr(0, i));
    return fam && fun;
}
// ¿Es abierta la salida p de la función f (solo tira a masa)? En `pullup`,
// el pull-up que lleva por dentro (0: ninguno)
inline bool salida_abierta_logica(const FuncionLogica& f, unsigned p, double* pullup = nullptr) {
    bool ab = f.abierta;
    double pu = 0.0;
    for (unsigned k = 0; k < f.n_especiales; ++k)
        if (f.especiales[k].pin == p) { ab = f.especiales[k].abierta; pu = f.especiales[k].pullup; }
    if (pullup) *pullup = pu;
    return ab;
}
// Al revés: «74HC00», o «CD4511B» en la familia CD4000B
inline std::string ref_logica(const FamiliaLogica& fam, const FuncionLogica& fun) {
    if (std::string(fam.nombre) == "CD4000B") return std::string("CD") + fun.ref + "B";
    return std::string("74") + fam.nombre + fun.ref;
}

// La lista de lo que hay, para la ficha: «LS, ALS, HC...» y «00, 02, 03...»
inline std::string familias_logica_texto() {
    std::string s;
    for (unsigned i = 0; i < kNFamiliasLogica; ++i)
        s += std::string(i ? ", " : "") + kFamiliasLogica[i].nombre;
    return s;
}
inline std::string funciones_logica_texto() {
    std::string s;
    for (unsigned i = 0; i < kNFuncionesLogica; ++i)
        s += std::string(i ? ", " : "") + kFuncionesLogica[i].ref + " (" +
             kFuncionesLogica[i].titulo + ")";
    return s;
}

// --- Las ecuaciones del nivel B (fase L4) ----------------------------------
// Una ecuación en polaca inversa, en tres valores: 0, 1 y X (Z cuenta como X).
// Un 0 en un * manda sobre una X, y un 1 en un +; NO de X es X; ^ con X es X.
inline unsigned char evalua_ecuacion_logica(const unsigned char* c, unsigned n,
                                            const unsigned char* niv) {
    unsigned char pila[64];
    unsigned k = 0;
    auto v01 = [](unsigned char x) -> unsigned char { return x == N0 || x == N1 ? x : NX; };
    for (unsigned i = 0; i < n; ++i) {
        const unsigned char op = c[i];
        if (op < LogOpNo) { if (k < 64) pila[k++] = v01(niv[op]); continue; }
        if (op == LogOp0 || op == LogOp1) { if (k < 64) pila[k++] = op == LogOp1 ? N1 : N0; continue; }
        if (op == LogOpNo) {
            if (k) pila[k - 1] = pila[k - 1] == N0 ? N1 : pila[k - 1] == N1 ? N0 : NX;
            continue;
        }
        if (k < 2) return NX;
        const unsigned char b = pila[--k], a = pila[k - 1];
        unsigned char r = NX;
        if (op == LogOpY)       r = a == N0 || b == N0 ? N0 : a == NX || b == NX ? NX : N1;
        else if (op == LogOpO)  r = a == N1 || b == N1 ? N1 : a == NX || b == NX ? NX : N0;
        else if (op == LogOpXo) r = a == NX || b == NX ? NX : a != b ? N1 : N0;
        pila[k - 1] = r;
    }
    return k == 1 ? pila[0] : NX;
}

// Las patillas que una función lee (`entrada`) y las que gobierna (`salida`),
// de 0 a patillas. Una bidireccional -A1 de un 245- es las dos cosas
inline void pines_logica(const FuncionLogica& f, std::vector<bool>& entrada,
                         std::vector<bool>& salida) {
    entrada.assign(f.patillas + 1, false);
    salida.assign(f.patillas + 1, false);
    for (unsigned g = 0; g < f.n_puertas; ++g) {
        const PuertaLogica& pu = f.puertas[g];
        salida[pu.sal] = true;
        for (unsigned k = 0; k < pu.n_ent; ++k) entrada[pu.ent[k]] = true;
        if (pu.oe) entrada[pu.oe] = true;
    }
    for (unsigned e = 0; e < f.n_ecuaciones; ++e) {
        const EcuacionLogica& ec = f.ecuaciones[e];
        if (ec.destino <= f.patillas) salida[ec.destino] = true;
        if (ec.bidir) entrada[ec.destino] = true;
        const unsigned char* c[5] = {ec.valor, ec.habilita, ec.reloj, ec.borra, ec.pone};
        const unsigned nn[5] = {ec.n_valor, ec.n_habilita, ec.n_reloj, ec.n_borra, ec.n_pone};
        for (unsigned j = 0; j < 5; ++j)
            for (unsigned i = 0; i < nn[j]; ++i)
                if (c[j][i] >= 1 && c[j][i] <= f.patillas) entrada[c[j][i]] = true;
    }
}

// Las patillas de las que depende la ecuación k, también a través de sus
// internas, sin repetir
inline std::vector<unsigned> deps_ecuacion_logica(const FuncionLogica& f, unsigned k) {
    std::vector<unsigned> r;
    std::vector<bool> visto(f.patillas + 1 + f.n_internas, false);
    std::vector<unsigned> pend{k};
    while (!pend.empty()) {
        const EcuacionLogica& ec = f.ecuaciones[pend.back()];
        pend.pop_back();
        const unsigned char* cs[5] = {ec.valor, ec.habilita, ec.reloj, ec.borra, ec.pone};
        const unsigned ns[5] = {ec.n_valor, ec.n_habilita, ec.n_reloj, ec.n_borra, ec.n_pone};
        for (int parte = 0; parte < 5; ++parte) {
            const unsigned char* c = cs[parte];
            const unsigned n = ns[parte];
            for (unsigned i = 0; i < n; ++i) {
                const unsigned x = c[i];
                if (x == 0 || x >= LogOpNo || x >= visto.size() || visto[x]) continue;
                visto[x] = true;
                if (x <= f.patillas) { r.push_back(x); continue; }
                for (unsigned j = 0; j < f.n_ecuaciones; ++j)
                    if (f.ecuaciones[j].destino == x) pend.push_back(j);
            }
        }
    }
    std::sort(r.begin(), r.end());
    return r;
}

// ¿Depende la salida s de la patilla e? (una puerta o una ecuación)
inline bool gobierna_logica(const FuncionLogica& f, unsigned e, unsigned s) {
    for (unsigned g = 0; g < f.n_puertas; ++g) {
        const PuertaLogica& pu = f.puertas[g];
        if (pu.sal != s) continue;
        if (pu.oe == e) return true;
        for (unsigned k = 0; k < pu.n_ent; ++k) if (pu.ent[k] == e) return true;
    }
    for (unsigned k = 0; k < f.n_ecuaciones; ++k) {
        if (f.ecuaciones[k].destino != s) continue;
        const std::vector<unsigned> d = deps_ecuacion_logica(f, k);
        if (std::find(d.begin(), d.end(), e) != d.end()) return true;
    }
    return false;
}

// Los siete retardos de un cambio de salida, por su origen y su destino, con
// los nombres de las hojas. Un <retardo> los da para el pin que PROVOCA el
// cambio (una entrada, o una habilitación)
enum KindRetardo : unsigned { RLH = 0, RHL, RZH, RZL, RHZ, RLZ, RX, NKind };
inline const char* const kNombreKind[NKind] = {"tplh", "tphl", "tpzh", "tpzl", "tphz",
                                               "tplz", "tpx"};

struct RetardosPin {
    double t[NKind];           // s; < 0: sin dato
    bool   escala_vcc = false; // multiplicar por familia(VCC) / familia(VCC nominal)
    RetardosPin() { for (double& x : t) x = -1.0; }
    bool alguno() const { for (double x : t) if (x >= 0.0) return true; return false; }
    double mayor() const { double m = -1.0; for (double x : t) m = std::max(m, x); return m; }
};

// Un <retardo>: los de los cambios que provoca la patilla `pin` (0: `*`, todas)
// en la salida `a` (0: en todas)
struct RetardoPinLogica {
    unsigned    pin = 0;
    unsigned    a   = 0;
    RetardosPin r;
};

struct OpcionesLogica {
    bool   tipico = false;     // umbral="tipico"
    double tpd    = -1.0;      // s, para todo; < 0: los de la familia
    std::vector<RetardoPinLogica> retardos;   // los <retardo>
};

SC_MODULE(Logica), public ExtPartBase {
public:
    // `nets[p]`: el nodo de la patilla p (1..patillas), o nullptr si está al
    // aire. Las de VCC y GND tienen que estar.
    Logica(sc_core::sc_module_name nm, const FamiliaLogica& fam, const FuncionLogica& fun,
           const std::vector<analog_net_if*>& nets, const OpcionesLogica& op = {})
        : sc_core::sc_module(nm), ExtPartBase("Logica", nm), fam_(fam), fun_(fun), op_(op) {
        const unsigned n = fun.patillas;
        net_.assign(n + 1, nullptr);
        for (unsigned p = 1; p <= n && p < nets.size(); ++p) net_[p] = nets[p];
        pines_logica(fun, es_entrada_, es_salida_);
        for (unsigned k = 0; k < fun.n_ecuaciones; ++k) deps_.push_back(deps_ecuacion_logica(fun, k));
        drv_.assign(n + 1, -1);
        schmitt_.assign(n + 1, NX);
        // Lo eléctrico de cada salida (L6): abierta, con pull-up, y la R y la
        // caída de la hoja de la función en esta familia (< 0: la familia)
        abierta_.assign(n + 1, fun.abierta);
        pullup_.assign(n + 1, 0.0);
        rb_.assign(n + 1, -1.0); ra_.assign(n + 1, -1.0); caida_.assign(n + 1, -1.0);
        for (unsigned k = 0; k < fun.n_especiales; ++k) {
            const SalidaEspLogica& x = fun.especiales[k];
            if (x.pin <= n) { abierta_[x.pin] = x.abierta; pullup_[x.pin] = x.pullup; }
        }
        for (unsigned k = 0; k < fun.n_electricas; ++k) {
            const ElectricaLogica& x = fun.electricas[k];
            if (x.pin > n || !familia_en(x.familias, fam.nombre)) continue;
            if (x.r_baja >= 0.f) rb_[x.pin] = x.r_baja;
            if (x.r_alta >= 0.f) ra_[x.pin] = x.r_alta;
            if (x.caida >= 0.f) caida_[x.pin] = x.caida;
        }
        // Las patillas, con el nombre de la hoja. VCC y GND solo se leen; una
        // salida conduce; una entrada TTL conduce también (su carga); una
        // CMOS, solo se lee. Una bidireccional conduce, y se lee: en TTL, sin
        // la carga de una entrada
        for (unsigned p = 1; p <= n; ++p) {
            if (!net_[p]) continue;
            const std::string nom = fun.nombre[p];
            if (p == fun.vcc || p == fun.gnd || (es_entrada_[p] && !es_salida_[p] && !fam.ttl)) {
                add_ref(nom, *net_[p]);
            } else {
                drv_[p] = add_pin(nom, *net_[p], es_salida_[p] ? "logica" : "logica_in");
                net_[p]->set_hiz(drv_[p]);
            }
        }
        // Los observables: las patillas con señal, en orden, y los estados que
        // se ven (nivel C)
        for (unsigned p = 1; p <= n; ++p)
            if (es_salida_[p] || es_entrada_[p]) obs_.push_back(p);
        const unsigned ni = n + 1 + fun.n_internas;
        for (unsigned k = 0; k < fun.n_ecuaciones; ++k)
            if (fun.ecuaciones[k].observable && fun.ecuaciones[k].destino > n)
                obs_.push_back(fun.ecuaciones[k].destino);
        nivel_.assign(ni, NX);
        t1_.assign(ni, -1.0);
        t2_.assign(ni, -1.0);
        // El estado (nivel C): X hasta que algo lo fija. Un biestable cuyo
        // reloj es otra interna -los de un contador asíncrono- cambia con
        // retardo
        estado_.assign(ni, NX);
        ck_ant_.assign(fun.n_ecuaciones, NX);
        reg_pend_.assign(fun.n_ecuaciones, false);
        reg_quiere_.assign(fun.n_ecuaciones, NX);
        reg_vence_.assign(fun.n_ecuaciones, sc_core::SC_ZERO_TIME);
        reloj_interno_.assign(fun.n_ecuaciones, false);
        for (unsigned k = 0; k < fun.n_ecuaciones; ++k)
            for (unsigned i = 0; i < fun.ecuaciones[k].n_reloj; ++i)
                if (fun.ecuaciones[k].reloj[i] > n && fun.ecuaciones[k].reloj[i] < LogOpNo)
                    reloj_interno_[k] = true;
        aplicado_.assign(n + 1, NZ);
        quiere_.assign(n + 1, NZ);
        vence_.assign(n + 1, sc_core::SC_ZERO_TIME);
        pendiente_.assign(n + 1, false);
        niv_ant_.assign(n + 1, NZ);
        // Los <retardo>, del más concreto al más general: patilla y salida,
        // patilla, `*` y salida, `*`
        for (int nivel = 0; nivel < 4; ++nivel)
            for (const RetardoPinLogica& x : op.retardos) {
                const int c = (x.pin ? 0 : 2) + (x.a ? 0 : 1);
                if (c == nivel) ret_.push_back(x);
            }

        SC_HAS_PROCESS(Logica);
        SC_METHOD(evalua);
        for (unsigned p = 1; p <= n; ++p)
            if (net_[p]) sensitive << net_[p]->value_changed_event();
        sensitive << ev_conex_propio_;
        SC_METHOD(aplica);
        sensitive << ev_aplica_;
        dont_initialize();
    }

    // ¿Está la familia f en la lista «LS HC» (o «*»)?
    static bool familia_en(const char* lista, const char* f) {
        const std::string l = std::string(" ") + lista + " ";
        return l.find(" * ") != std::string::npos ||
               l.find(std::string(" ") + f + " ") != std::string::npos;
    }

    // --- Lo que se consulta desde C++ -----------------------------------
    const FamiliaLogica& familia() const { return fam_; }
    const FuncionLogica& funcion() const { return fun_; }
    // El nivel que ve el chip en una patilla, por su nombre («1A», «1Y»)
    NivelLogico nivel(const std::string& pin) const {
        for (unsigned p = 1; p <= fun_.patillas; ++p)
            if (pin == fun_.nombre[p]) return NivelLogico(nivel_[p]);
        return NZ;
    }
    double vcc() const { return vcc_; }
    bool   encendido() const { return encendido_; }
    bool   sobretension() const { return sobretension_; }
    unsigned sobretensiones() const { return n_sobretension_; }
    // Los retardos a la VCC de ahora: de subida (tPLH), de bajada (tPHL), y el
    // mayor de los dos, que es el que se usa para ir a Z o a X
    sc_core::sc_time tplh() const { return retardo_a(N1); }
    sc_core::sc_time tphl() const { return retardo_a(N0); }
    sc_core::sc_time tpd()  const { return retardo_a(NX); }
    // El retardo de un cambio de salida de `desde` a `hasta` provocado por la
    // patilla `pin` (por su nombre en la hoja), con los <retardo> que haya
    // en la salida `salida` (vacía: la primera que gobierna)
    sc_core::sc_time retardo(const std::string& pin, NivelLogico desde, NivelLogico hasta,
                             const std::string& salida = "") const {
        unsigned p = 0, s = 0;
        for (unsigned k = 1; k <= fun_.patillas; ++k) {
            if (pin == fun_.nombre[k]) p = k;
            if (salida == fun_.nombre[k]) s = k;
        }
        if (!p) return retardo_a(hasta);
        for (unsigned k = 1; k <= fun_.patillas && !s; ++k)
            if (es_salida_[k] && gobierna_logica(fun_, p, k)) s = k;
        const std::vector<unsigned> c{p};
        return sc_core::sc_time(retardo_s(desde, hasta, s, c), sc_core::SC_SEC);
    }
    // Los umbrales de entrada a la VCC de ahora (los garantizados o el típico)
    double vih() const { return vih_; }
    double vil() const { return vil_; }

    void set_enabled(bool on) override {
        ExtPartBase::set_enabled(on);
        ev_conex_propio_.notify(sc_core::SC_ZERO_TIME);
    }

    // --- Observables ----------------------------------------------------
    unsigned n_observables() const override { return unsigned(obs_.size()) + 3; }
    Observable observable(unsigned i) const override {
        if (i < obs_.size())
            return {obs_[i] <= fun_.patillas ? fun_.nombre[obs_[i]]
                                             : fun_.internas[obs_[i] - fun_.patillas - 1],
                    "nivel", 0.f, 4.f, true};
        switch (i - obs_.size()) {
            case 0:  return {"VCC", "V", 0.f, fam_.vcc_max, false};
            case 1:  return {"fuera_de_rango", "", 0.f, 1.f, false, true};
            default: return {"sobretension", "", 0.f, 1.f, false, true};
        }
    }
    float valor_observable(unsigned i) const override {
        if (i < obs_.size()) {
            const unsigned p = obs_[i];
            const double ahora = sc_core::sc_time_stamp().to_seconds();
            if (t2_[p] >= 0.0 && ahora - t2_[p] < 1.0 / 60.0) return float(NConmuta);
            return float(nivel_[p]);
        }
        switch (i - obs_.size()) {
            case 0:  return float(vcc_);
            case 1:  return fuera_ ? 1.f : 0.f;
            default: return sobretension_ ? 1.f : 0.f;
        }
    }

private:
    // Los retardos de la familia a la VCC v, interpolados entre las filas de
    // la hoja; fuera de ellas, la más cercana
    void familia_a(double v, double& lh, double& hl) const {
        const RetardoLogica* t = fam_.retardos;
        const unsigned n = fam_.n_retardos;
        lh = t[n - 1].tplh; hl = t[n - 1].tphl;
        if (n == 1 || v <= t[0].vcc) { lh = t[0].tplh; hl = t[0].tphl; return; }
        for (unsigned k = 1; k < n; ++k)
            if (v <= t[k].vcc) {
                const double a = (v - t[k - 1].vcc) / (t[k].vcc - t[k - 1].vcc);
                lh = t[k - 1].tplh + a * (t[k].tplh - t[k - 1].tplh);
                hl = t[k - 1].tphl + a * (t[k].tphl - t[k - 1].tphl);
                return;
            }
    }
    double vcc_retardo() const { return vcc_ > 0.0 ? vcc_ : double(fam_.vcc_nom); }
    // El de la familia para ir a q: tPLH a 1, tPHL a 0, el mayor a Z o a X
    static double de_familia(double lh, double hl, unsigned char q) {
        return q == N1 ? lh : q == N0 ? hl : std::max(lh, hl);
    }
    // Sin causa (un cambio de VCC, o el de encender): `tpd=` de la pieza, o el
    // de la familia
    sc_core::sc_time retardo_a(unsigned char q) const {
        if (op_.tpd >= 0.0) return sc_core::sc_time(op_.tpd, sc_core::SC_SEC);
        double lh, hl;
        familia_a(vcc_retardo(), lh, hl);
        return sc_core::sc_time(de_familia(lh, hl, q), sc_core::SC_SEC);
    }
    static KindRetardo kind(unsigned char a, unsigned char q) {
        if (a == NX || q == NX) return RX;
        if (a == NZ) return q == N1 ? RZH : RZL;
        if (q == NZ) return a == N1 ? RHZ : RLZ;
        return q == N1 ? RLH : RHL;
    }
    // Lo que dice un <retardo> para un cambio de esta clase: el suyo; si es a
    // o desde X y no da tpx, el mayor de los que da; si no, nada (< 0). Con
    // escala_vcc, multiplicado por cuánto ha cambiado el de la familia
    double de_pin(const RetardosPin& r, KindRetardo k, unsigned char q) const {
        double t = r.t[k];
        if (t < 0.0 && k == RX) t = r.mayor();
        if (t < 0.0 || !r.escala_vcc) return t;
        double lh, hl, lh0, hl0;
        familia_a(vcc_retardo(), lh, hl);
        familia_a(fam_.vcc_nom, lh0, hl0);
        const double f0 = de_familia(lh0, hl0, q);
        return f0 > 0.0 ? t * de_familia(lh, hl, q) / f0 : t;
    }
    // El retardo de un cambio de la salida s de `a` a `q` provocado por las
    // patillas `causas`: por cada una, el primer <retardo> que da esa clase
    // de cambio (patilla y salida, patilla, `*` y salida, `*`), y si ninguno,
    // el `tpd=` de la pieza o el de la familia; con varias a la vez, el
    // mayor. Sin causa, el de la pieza o el de la familia
    double retardo_s(unsigned char a, unsigned char q, unsigned s,
                     const std::vector<unsigned>& causas) const {
        const double base = retardo_a(q).to_seconds();
        if (causas.empty()) return base;
        const KindRetardo k = kind(a, q);
        double m = 0.0;
        for (unsigned p : causas) {
            double t = -1.0;
            for (const RetardoPinLogica& x : ret_) {
                if ((x.pin && x.pin != p) || (x.a && x.a != s)) continue;
                t = de_pin(x.r, k, q);
                if (t >= 0.0) break;
            }
            if (t < 0.0) t = base;
            m = std::max(m, t);
        }
        return m;
    }

    static double interpola(const RoutLogica* t, unsigned n, double v) {
        if (n == 1 || v <= t[0].vcc) return t[0].r;
        for (unsigned k = 1; k < n; ++k)
            if (v <= t[k].vcc) {
                const double a = (v - t[k - 1].vcc) / (t[k].vcc - t[k - 1].vcc);
                return t[k - 1].r + a * (t[k].r - t[k - 1].r);
            }
        return t[n - 1].r;
    }
    // VIH y VIL de la hoja a la VCC v. Entre dos filas, en línea recta; fuera
    // de la tabla, la fila más cercana escalada con VCC.
    void umbrales_hoja(double v, double& vih, double& vil) const {
        const UmbralLogica* u = fam_.umbrales;
        const unsigned n = fam_.n_umbrales;
        auto h = [&](const UmbralLogica& x) { return x.vih_abs + x.vih_rel * v; };
        auto l = [&](const UmbralLogica& x) { return x.vil_abs + x.vil_rel * v; };
        if (fam_.umbral_fijo) { vih = h(u[0]); vil = l(u[0]); return; }
        if (v <= u[0].vcc) {
            const double s = u[0].vih_rel != 0.f ? 1.0 : v / u[0].vcc;
            vih = h(u[0]) * s; vil = l(u[0]) * (u[0].vil_rel != 0.f ? 1.0 : v / u[0].vcc);
            return;
        }
        for (unsigned k = 1; k < n; ++k)
            if (v <= u[k].vcc) {
                const double a = (v - u[k - 1].vcc) / (u[k].vcc - u[k - 1].vcc);
                vih = h(u[k - 1]) + a * (h(u[k]) - h(u[k - 1]));
                vil = l(u[k - 1]) + a * (l(u[k]) - l(u[k - 1]));
                return;
            }
        const UmbralLogica& z = u[n - 1];
        vih = h(z) * (z.vih_rel != 0.f ? 1.0 : v / z.vcc);
        vil = l(z) * (z.vil_rel != 0.f ? 1.0 : v / z.vcc);
    }
    void calcula_umbrales(double v) {
        umbrales_hoja(v, vih_, vil_);
        if (!op_.tipico) { st_sube_ = vih_; st_baja_ = vil_; return; }
        // Un punto: VCC/2 en CMOS; 1,4 V en TTL y en las «T» (umbral fijo)
        const double c = (fam_.ttl || fam_.umbral_fijo) ? 1.4 : v / 2.0;
        vih_ = vil_ = c;
        st_sube_ = fam_.ttl || fam_.umbral_fijo ? 1.6 : 0.56 * v;
        st_baja_ = fam_.ttl || fam_.umbral_fijo ? 0.8 : 0.36 * v;
    }

    // El nivel de una entrada
    unsigned char lee_entrada(unsigned p, double vgnd) {
        if (!net_[p]) return fam_.ttl ? N1 : NX;
        if (!fam_.ttl && net_[p]->floating()) return NX;
        const double v = net_[p]->voltage() - vgnd;
        const double vmax = fam_.vi_max < 0.f ? vcc_ + 0.5 : double(fam_.vi_max);
        if (v > vmax && !hay_sobretension_) {
            hay_sobretension_ = true;
            sobre_pin_ = p;
            sobre_v_ = v;
        }
        if (fun_.schmitt) {
            if (v >= st_sube_) schmitt_[p] = N1;
            else if (v <= st_baja_) schmitt_[p] = N0;
            return schmitt_[p];
        }
        if (v >= vih_) return N1;
        if (v <= vil_) return N0;
        return NX;
    }
    // Lo que se ve en el nodo de una salida
    unsigned char lee_salida(unsigned p, double vgnd) const {
        if (!net_[p]) return aplicado_[p];
        const bool suelta = aplicado_[p] == NZ || (abierta_[p] && aplicado_[p] == N1);
        if (suelta && pullup_[p] <= 0.0 && net_[p]->floating()) return NZ;
        // Lo que el chip pone como X (a VCC/2) es X, aunque con los umbrales
        // de una familia «T» se leyera como un 1
        if (aplicado_[p] == NX) return NX;
        const double v = net_[p]->voltage() - vgnd;
        if (v >= vih_) return N1;
        if (v <= vil_) return N0;
        return NX;
    }

    static unsigned char puerta(TipoPuerta t, const unsigned char* e, unsigned n) {
        bool hay0 = false, hay1 = false, hayx = false;
        unsigned unos = 0;
        for (unsigned k = 0; k < n; ++k) {
            if (e[k] == N0) hay0 = true;
            else if (e[k] == N1) { hay1 = true; ++unos; }
            else hayx = true;
        }
        auto no = [](unsigned char v) -> unsigned char { return v == N0 ? N1 : v == N1 ? N0 : NX; };
        switch (t) {
            case LogBuf:  return e[0] == N0 || e[0] == N1 ? e[0] : NX;
            case LogNot:  return no(e[0] == N0 || e[0] == N1 ? e[0] : NX);
            case LogAnd:  return hay0 ? N0 : hayx ? NX : N1;
            case LogNand: return no(hay0 ? N0 : hayx ? NX : N1);
            case LogOr:   return hay1 ? N1 : hayx ? NX : N0;
            case LogNor:  return no(hay1 ? N1 : hayx ? NX : N0);
            case LogXor:  return hayx ? NX : (unos & 1u) ? N1 : N0;
        }
        return NX;
    }

    void evalua() {
        const unsigned n = fun_.patillas;
        analog_net_if* nv = net_[fun_.vcc];
        analog_net_if* ng = net_[fun_.gnd];
        const double vgnd = ng ? ng->voltage() : 0.0;
        vcc_ = (nv && ng && !nv->floating() && !ng->floating()) ? nv->voltage() - vgnd : 0.0;
        encendido_ = conectada_ && vcc_ >= 0.5 * fam_.vcc_min;
        fuera_ = encendido_ && (vcc_ < fam_.vcc_min || vcc_ > fam_.vcc_max);
        calcula_umbrales(vcc_ > 0.0 ? vcc_ : fam_.vcc_nom);
        // Un pull-up por dentro va con la alimentación: se vuelve a poner si
        // cambia, en las patillas que están sueltas
        if (vcc_ != vcc_pull_ || encendido_ != enc_pull_) {
            vcc_pull_ = vcc_; enc_pull_ = encendido_;
            for (unsigned p = 1; p <= n; ++p)
                if (pullup_[p] > 0.0 && (aplicado_[p] == NZ || (abierta_[p] && aplicado_[p] == N1)))
                    conduce(p);
        }

        // La carga de las entradas TTL, que va con la alimentación
        if (fam_.ttl)
            for (unsigned p = 1; p <= n; ++p) {
                if (!es_entrada_[p] || es_salida_[p] || drv_[p] < 0) continue;
                const float v = encendido_ ? float(vgnd + vcc_ - 0.7) : 0.f;
                if (encendido_ != carga_ttl_ || v != v_carga_) {
                    if (encendido_) net_[p]->set_drive(drv_[p], v, fam_.r_entrada);
                    else            net_[p]->set_hiz(drv_[p]);
                }
            }
        carga_ttl_ = encendido_;
        v_carga_ = float(vgnd + vcc_ - 0.7);

        // Las entradas
        hay_sobretension_ = false;
        // (detrás de las patillas, las internas de las ecuaciones del nivel B)
        std::vector<unsigned char> niv(n + 1 + fun_.n_internas, NZ);
        for (unsigned p = 1; p <= n; ++p)
            if (es_entrada_[p]) niv[p] = encendido_ ? lee_entrada(p, vgnd) : NZ;
        if (hay_sobretension_ && !sobretension_ && ++n_sobretension_ == 1) {
            char m[220];
            std::snprintf(m, sizeof m,
                "%s (%s): %.2f V en la entrada %s con VCC = %.2f V; la familia %s "
                "no lo admite (avisa una vez; luego, el observable sobretension)",
                pieza().c_str(), ref_logica(fam_, fun_).c_str(), sobre_v_, fun_.nombre[sobre_pin_],
                vcc_, fam_.nombre);
            SC_REPORT_WARNING("logica", m);
        }
        sobretension_ = hay_sobretension_;

        // Las puertas: lo que quiere cada salida, con su retardo inercial
        const sc_core::sc_time ahora = sc_core::sc_time_stamp();
        for (unsigned g = 0; g < fun_.n_puertas; ++g) {
            const PuertaLogica& pu = fun_.puertas[g];
            unsigned char e[8];
            for (unsigned k = 0; k < pu.n_ent; ++k) e[k] = niv[pu.ent[k]];
            unsigned char q = encendido_ ? puerta(pu.tipo, e, pu.n_ent) : NZ;
            if (encendido_ && pu.oe) {
                const unsigned char o = niv[pu.oe];
                const bool activa = pu.oe_bajo ? o == N0 : o == N1;
                const bool suelta = pu.oe_bajo ? o == N1 : o == N0;
                q = activa ? q : suelta ? NZ : NX;
            }
            std::vector<unsigned> de(pu.ent, pu.ent + pu.n_ent);
            if (pu.oe) de.push_back(pu.oe);
            quiere(pu.sal, q, de, niv, ahora);
        }
        // Las ecuaciones de los niveles B y C. Primero, las internas: las
        // combinacionales en orden, y el estado -biestables y cerrojos- con
        // lo de antes, todos a la vez; si algún estado cambia, otra vuelta,
        // que lo que depende de él lo vea
        if (fun_.n_internas) evalua_estado(niv, ahora);
        // Después, las salidas, como la de una puerta, con su habilitación
        for (unsigned k = 0; k < fun_.n_ecuaciones; ++k) {
            const EcuacionLogica& ec = fun_.ecuaciones[k];
            if (ec.destino > n) continue;
            unsigned char q = encendido_ ? evalua_ecuacion_logica(ec.valor, ec.n_valor, niv.data()) : NZ;
            if (encendido_ && ec.n_habilita) {
                const unsigned char h = evalua_ecuacion_logica(ec.habilita, ec.n_habilita, niv.data());
                q = h == N1 ? q : h == N0 ? NZ : NX;
            }
            quiere(ec.destino, q, deps_[k], niv, ahora);
        }
        programa();
        for (unsigned p = 1; p <= n; ++p)
            if (es_entrada_[p]) niv_ant_[p] = niv[p];

        // Lo que se observa, y cuándo cambió
        const double t = ahora.to_seconds();
        for (unsigned p = 1; p <= n; ++p) {
            unsigned char v;
            // Una bidireccional que el chip no gobierna y nadie gobierna: Z
            if (es_entrada_[p] && es_salida_[p] && aplicado_[p] == NZ && (!net_[p] || net_[p]->floating()))
                v = NZ;
            else if (es_entrada_[p]) v = niv[p];
            else if (es_salida_[p]) v = encendido_ || net_[p] ? lee_salida(p, vgnd) : NZ;
            else continue;
            if (v != nivel_[p]) { nivel_[p] = v; t2_[p] = t1_[p]; t1_[p] = t; }
        }
        for (unsigned p : obs_)
            if (p > n && estado_[p] != nivel_[p]) { nivel_[p] = estado_[p]; t2_[p] = t1_[p]; t1_[p] = t; }
    }

    // --- El estado (nivel C) --------------------------------------------
    unsigned char ev(const unsigned char* c, unsigned n, const std::vector<unsigned char>& niv,
                     unsigned char si_no_hay) const {
        return n ? evalua_ecuacion_logica(c, n, niv.data()) : si_no_hay;
    }
    void evalua_estado(std::vector<unsigned char>& niv, const sc_core::sc_time& ahora) {
        const unsigned n = fun_.patillas;
        const unsigned ni = n + 1 + fun_.n_internas;
        for (unsigned i = n + 1; i < ni; ++i) niv[i] = estado_[i];
        for (int vuelta = 0; vuelta < 16; ++vuelta) {
            for (unsigned k = 0; k < fun_.n_ecuaciones; ++k) {
                const EcuacionLogica& ec = fun_.ecuaciones[k];
                if (ec.destino > n && ec.tipo == 0)
                    niv[ec.destino] = estado_[ec.destino] =
                        encendido_ ? evalua_ecuacion_logica(ec.valor, ec.n_valor, niv.data()) : NZ;
            }
            // Lo que quiere cada estado, con lo de antes de esta vuelta
            struct Nuevo { unsigned k; unsigned char v; bool por_reloj; };
            std::vector<Nuevo> nuevos;
            for (unsigned k = 0; k < fun_.n_ecuaciones; ++k) {
                const EcuacionLogica& ec = fun_.ecuaciones[k];
                if (ec.tipo == 0) continue;
                const unsigned d = ec.destino;
                const unsigned char cur = estado_[d];
                unsigned char obj = cur;
                bool por_reloj = false;
                if (!encendido_) {
                    obj = NX;
                    ck_ant_[k] = NX;
                    reg_pend_[k] = false;
                } else {
                    const unsigned char ck = ev(ec.reloj, ec.n_reloj, niv, NX);
                    const unsigned char bo = ev(ec.borra, ec.n_borra, niv, N0);
                    const unsigned char po = ev(ec.pone, ec.n_pone, niv, N0);
                    const unsigned char v = ev(ec.valor, ec.n_valor, niv, NX);
                    if (po == N1) obj = N1;
                    else if (bo == N1) obj = N0;
                    else {
                        if (ec.tipo == 3) {
                            // Un cerrojo: transparente con su habilitación a 1
                            obj = ck == N1 ? v : ck == N0 ? cur : (v == cur ? cur : NX);
                        } else {
                            // Un biestable: el flanco, seguro o quizá (con X)
                            const unsigned char a = ck_ant_[k];
                            const bool sube = ec.tipo == 1;
                            const bool seguro = sube ? (a == N0 && ck == N1) : (a == N1 && ck == N0);
                            const bool quiza = !seguro && a != ck &&
                                               (sube ? (a != N1 && ck != N0) : (a != N0 && ck != N1));
                            if (seguro) { obj = v; por_reloj = true; }
                            else if (quiza && v != cur) { obj = NX; por_reloj = true; }
                        }
                        if (po == NX && obj != N1) obj = NX;
                        if (bo == NX && obj != N0) obj = NX;
                    }
                    if (po != N0 || bo != N0) reg_pend_[k] = false;   // lo asíncrono manda
                    ck_ant_[k] = ck;
                }
                if (obj != cur) nuevos.push_back({k, obj, por_reloj});
            }
            bool cambia = false;
            for (const Nuevo& x : nuevos) {
                const unsigned d = fun_.ecuaciones[x.k].destino;
                if (x.por_reloj && reloj_interno_[x.k]) {
                    // En cascada: con el retardo de la familia
                    reg_pend_[x.k] = true;
                    reg_quiere_[x.k] = x.v;
                    reg_vence_[x.k] = ahora + retardo_a(x.v);
                    continue;
                }
                estado_[d] = niv[d] = x.v;
                cambia = true;
            }
            if (!cambia) break;
        }
    }

    // Lo que quiere la salida s, con su retardo inercial. La causa: las
    // patillas de `de` -de las que depende- que han cambiado de nivel desde
    // la última vez
    void quiere(unsigned s, unsigned char q, const std::vector<unsigned>& de,
                const std::vector<unsigned char>& niv, const sc_core::sc_time& ahora) {
        if (q == aplicado_[s]) { pendiente_[s] = false; return; }
        if (pendiente_[s] && quiere_[s] == q) return;
        std::vector<unsigned> causas;
        for (unsigned p : de)
            if (niv[p] != niv_ant_[p]) causas.push_back(p);
        quiere_[s] = q;
        pendiente_[s] = true;
        vence_[s] = ahora + (encendido_
            ? sc_core::sc_time(retardo_s(aplicado_[s], q, s, causas), sc_core::SC_SEC)
            : sc_core::SC_ZERO_TIME);
    }

    // El siguiente vencimiento, en un solo suceso
    void programa() {
        bool hay = false;
        sc_core::sc_time prox;
        for (unsigned p = 1; p <= fun_.patillas; ++p)
            if (pendiente_[p] && (!hay || vence_[p] < prox)) { prox = vence_[p]; hay = true; }
        for (unsigned k = 0; k < reg_pend_.size(); ++k)
            if (reg_pend_[k] && (!hay || reg_vence_[k] < prox)) { prox = reg_vence_[k]; hay = true; }
        ev_aplica_.cancel();
        if (!hay) return;
        const sc_core::sc_time ahora = sc_core::sc_time_stamp();
        ev_aplica_.notify(prox > ahora ? prox - ahora : sc_core::SC_ZERO_TIME);
    }

    void aplica() {
        const sc_core::sc_time ahora = sc_core::sc_time_stamp();
        for (unsigned p = 1; p <= fun_.patillas; ++p) {
            if (!pendiente_[p] || vence_[p] > ahora) continue;
            pendiente_[p] = false;
            aplicado_[p] = quiere_[p];
            conduce(p);
        }
        // Los estados en cascada que vencen
        for (unsigned k = 0; k < reg_pend_.size(); ++k) {
            if (!reg_pend_[k] || reg_vence_[k] > ahora) continue;
            reg_pend_[k] = false;
            estado_[fun_.ecuaciones[k].destino] = reg_quiere_[k];
        }
        programa();
        ev_conex_propio_.notify(sc_core::SC_ZERO_TIME);   // vuelve a mirar lo que se ve
    }

    void conduce(unsigned p) {
        if (drv_[p] < 0) return;
        analog_net_if* ng = net_[fun_.gnd];
        const double vgnd = ng ? ng->voltage() : 0.0;
        const double rb = rb_[p] >= 0.0 ? rb_[p] : interpola(fam_.baja, fam_.n_baja, vcc_);
        // Suelta: con pull-up por dentro (el BI/RBO de un 47, las salidas de
        // un 48), a VCC por él, si el chip tiene alimentación
        auto suelta = [&]() {
            if (pullup_[p] > 0.0 && encendido_)
                net_[p]->set_drive(drv_[p], float(vgnd + vcc_), float(pullup_[p]));
            else
                net_[p]->set_hiz(drv_[p]);
        };
        switch (aplicado_[p]) {
            case N0:
                net_[p]->set_drive(drv_[p], float(vgnd), float(rb));
                break;
            case N1: {
                if (abierta_[p]) { suelta(); break; }
                const double ca = caida_[p] >= 0.0 ? caida_[p] : double(fam_.caida);
                const double ra = ra_[p] >= 0.0 ? ra_[p] : interpola(fam_.alta, fam_.n_alta, vcc_);
                net_[p]->set_drive(drv_[p], float(vgnd + vcc_ - ca), float(ra));
                break;
            }
            case NX:
                net_[p]->set_drive(drv_[p], float(vgnd + vcc_ / 2.0), float(rb));
                break;
            default:
                suelta();
        }
    }

    const FamiliaLogica& fam_;
    const FuncionLogica& fun_;
    OpcionesLogica op_;
    std::vector<analog_net_if*> net_;
    std::vector<bool> es_salida_, es_entrada_, pendiente_;
    std::vector<int>  drv_;
    std::vector<bool> abierta_;                      // por patilla (L6)
    std::vector<double> pullup_, rb_, ra_, caida_;  // por patilla (L6); < 0 / 0: no
    std::vector<unsigned> obs_;
    std::vector<unsigned char> nivel_, aplicado_, quiere_, schmitt_, niv_ant_;
    std::vector<RetardoPinLogica> ret_;       // los <retardo>, ordenados
    std::vector<std::vector<unsigned>> deps_; // de cada ecuación, las patillas de las que depende
    // El estado del nivel C: el valor de cada interna, el nivel de su reloj
    // la última vez, y lo que espera para cambiar si es en cascada
    std::vector<unsigned char> estado_, ck_ant_, reg_quiere_;
    std::vector<bool> reg_pend_, reloj_interno_;
    std::vector<sc_core::sc_time> reg_vence_;
    std::vector<double> t1_, t2_;
    std::vector<sc_core::sc_time> vence_;
    double vcc_ = 0.0, vih_ = 0.0, vil_ = 0.0, st_sube_ = 0.0, st_baja_ = 0.0;
    bool encendido_ = false, fuera_ = false, sobretension_ = false, hay_sobretension_ = false;
    bool carga_ttl_ = false, enc_pull_ = false;
    double vcc_pull_ = -1.0;
    float v_carga_ = 0.f;
    unsigned n_sobretension_ = 0, sobre_pin_ = 0;
    double sobre_v_ = 0.0;
    sc_core::sc_event ev_aplica_, ev_conex_propio_;
};

} // namespace stm32
#endif // STM32_PARTS_LOGICA_H
