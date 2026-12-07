// =============================================================================
// potencia.h — Los interruptores de potencia de una máquina: un MOSFET de
//              canal N con su diodo de libre circulación, y el medio puente
//              BTS7960 de los módulos IBT-2
//
// (Fase F1b de doc/analisis_cnc.md, §5.3.)
//
//   Mosfet       un N-MOSFET de lado bajo, como el IRLZ44N de los módulos que
//                gobiernan el cabezal de una fresadora con el PWM de GRBL: un
//                canal entre drenador y fuente que conduce con la tensión de
//                la puerta, y, si el módulo lo lleva, el DIODO DE LIBRE
//                CIRCULACIÓN entre el drenador y el +: sin él, la inductancia
//                del motor se lleva por delante el MOSFET, y se avisa
//   MedioPuente  un medio puente integrado, el BTS7960 de Infineon: IN elige
//                el transistor de arriba o el de abajo, INH lo habilita, y IS
//                saca una corriente proporcional a la de la salida. Dos son
//                un puente en H, el módulo IBT-2 de 43 A
//   PuenteTrifasico  tres medios puentes en un chip, el L6230 de ST (fase
//                F7): el de la X-NUCLEO-IHM07M1, para un BLDC que conmuta el
//                MCU. INx y ENx por medio puente, y DIAG-EN, que los apaga
//                todos y por el que el chip dice una sobrecorriente; con
//                `sense1` a `sense3`, las fuentes de los de abajo, a sus
//                shunts: tres, o uno para los tres
//   Amplificador la etapa de un operacional que lleva la caída en un shunt
//                al ADC, con su ganancia y su polarización: los tres TSV994
//                de la IHM07M1
//
// LOS DOS SON COMO EL L298 (parts/puente_h.h), con otras cifras: lo que
// conducen es una resistencia -RDS(on), de miliohmios- y no una caída de
// Darlington, y la corriente de la bobina de un motor que se suelta sigue por
// un diodo hasta acabarse: el del módulo, en el Mosfet; los de sus propios
// transistores, en el BTS7960. El L298 no se toca: así M9 y M10 no se mueven.
// =============================================================================
#ifndef STM32_PARTS_POTENCIA_H
#define STM32_PARTS_POTENCIA_H

#include <systemc>
#include <algorithm>
#include <cmath>
#include <cstdio>
#include <memory>
#include <set>
#include <string>
#include "ext_parts.h"

namespace stm32 {

// La corriente que mete un driver en su nodo, sin el umbral con el que el nodo
// decide si ha cambiado: con una salida de miliohmios, 0,1 mV de umbral son
// 14 mA de error, y lo que se pide a la alimentación con esa corriente
// volvería a mover el nodo, en bucle
inline double corriente_de(const analog_net_if* n, int id) {
    return n->corriente_exacta(id);
}

// ---------------------------------------------------------------------------
// UN N-MOSFET DE LADO BAJO. El canal entre `drenador` y `fuente` conduce con
// Vgs = V(puerta) - V(fuente) por encima del umbral, con una resistencia que
// baja con la tensión de la puerta:
//
//     RDS = rds_on · (vgs_ref - vth) / (Vgs - vth)
//
// -la de la hoja de datos a vgs_ref, y más cuanto más cerca del umbral: un
// MOSFET que no es de nivel lógico, a 3,3 V, apenas conduce-. La puerta no
// gasta nada (su carga, y con ella los tiempos de conmutación, no se
// modelan).
//
// EL DIODO DE LIBRE CIRCULACIÓN, del drenador (ánodo) a `libre` (cátodo, el +
// del motor), si `diodo` lo dice: cuando el canal se abre llevando la
// corriente de la bobina de un motor, el drenador sube hasta V(libre) + vd y la
// corriente sigue por el diodo, contra la tensión del motor, hasta acabarse.
// Sin él, la bobina sube el drenador hasta la avalancha del MOSFET, y en una
// placa de verdad lo rompe: aquí la corriente se corta, y se avisa.
//
// Lo que disipa es I²·RDS (las pérdidas de conmutación no se cuentan), y pasar
// de `i_max` se avisa. Con menos de `vgs_plena` en la puerta, conduciendo más
// de un amperio, también: no se abre del todo.
// ---------------------------------------------------------------------------
struct ConfigMosfet {
    std::string modelo = "IRLZ44N";
    double vth = 1.5;          // V: el umbral
    double rds_on = 0.025;     // ohm, a vgs_ref
    double vgs_ref = 5.0;      // V
    double vgs_plena = 4.0;    // V: la que garantiza la hoja de datos para rds_on
    double i_max = 47.0;       // A
    bool   diodo = true;       // el de libre circulación del módulo
    double vd = 0.9, rd = 0.05;    // V y ohm: el diodo (un SS54, o un 1N5822)
};

// Los de la hoja de datos [IRLZ44N de Infineon/IR: RDS(on) 22 mohm a 10 V y
// 25 a 5 V, VGS(th) de 1 a 2 V; IRF520 de Vishay: 0,27 ohm a 10 V, VGS(th) de
// 2 a 4 V, el de los módulos azules que no se abren con 5 V]
inline bool modelo_mosfet(const std::string& n, ConfigMosfet& c) {
    if (n == "IRLZ44N") { c.vth = 1.5; c.rds_on = 0.025; c.vgs_ref = 5.0; c.vgs_plena = 4.0; c.i_max = 47.0; return true; }
    if (n == "IRF520")  { c.vth = 3.0; c.rds_on = 0.27;  c.vgs_ref = 10.0; c.vgs_plena = 10.0; c.i_max = 9.2; return true; }
    return false;
}

SC_MODULE(Mosfet), public ExtPartBase {
    Mosfet(sc_core::sc_module_name nm, analog_net_if& drenador, analog_net_if& fuente,
           analog_net_if& puerta, analog_net_if* libre, const ConfigMosfet& c = ConfigMosfet())
        : sc_core::sc_module(nm), ExtPartBase("Mosfet", nm), d_(&drenador), s_(&fuente),
          g_(&puerta), k_(libre), c_(c) {
        // El canal, como una salida del L298: el drenador va a la tensión de
        // la fuente con RDS (o, por el diodo, a la de `libre` más vd). La
        // fuente es la masa del módulo, y no se carga: lo que vuelve por ella
        // lo pone quien la sujeta
        id_ = add_pin("drenador", drenador, "mosfet");
        add_ref("fuente", fuente);
        add_ref("puerta", puerta);
        if (k_) add_ref("libre", *k_);
        SC_HAS_PROCESS(Mosfet);
        SC_THREAD(conmuta);
    }
    ~Mosfet() override { d_->set_hiz(id_); }

    double vgs() const { return double(g_->voltage()) - double(s_->voltage()); }
    bool   conduce() const { return on_; }
    bool   por_el_diodo() const { return libre_; }
    double rds() const { return r_; }
    double corriente() const { return on_ ? i_ : 0.0; }       // A, del drenador a la fuente
    double corriente_diodo() const { return libre_ ? i_ : 0.0; }
    double disipacion() const { return media(med_[1], p_); }
    double corriente_media() const { return media(med_[0], corriente()); }
    const ConfigMosfet& config() const { return c_; }

    unsigned n_observables() const override { return 4; }
    Observable observable(unsigned i) const override {
        switch (i) {
            case 0: return {"conduce", "", 0.f, 1.f, true};
            case 1: return {"corriente", "mA", 0.f, float(c_.i_max * 1000.0), false};
            case 2: return {"disipacion", "W", 0.f, 10.f, false};
            default: return {"vgs", "V", 0.f, 12.f, false};
        }
    }
    float valor_observable(unsigned i) const override {
        switch (i) {
            case 0: return on_ ? 1.f : 0.f;
            case 1: return float(corriente_media() * 1e3);
            case 2: return float(disipacion());
            default: return float(vgs());
        }
    }

private:
    static double ahora() { return sc_core::sc_time_stamp().to_seconds(); }
    static constexpr double MEDIA_S = 5e-3;
    double media(double med, double x) const {
        return x + (med - x) * std::exp(-(ahora() - t_med_) / MEDIA_S);
    }
    void conmuta() {
        for (;;) {
            med_[0] = media(med_[0], corriente());
            med_[1] = media(med_[1], p_);
            t_med_ = ahora();
            // Lo que pasaba hasta ahora: por el canal o por el diodo, lo que
            // SALE del drenador por esta pieza
            i_ = (on_ || libre_) ? -corriente_de(d_, id_) : 0.0;
            const double v = vgs();
            const bool on = conectada_ && v > c_.vth;
            // El diodo se apaga cuando su corriente se acaba; se enciende al
            // abrirse el canal con corriente que entraba por el drenador
            if (libre_ && i_ < 0.0) { libre_ = false; i_ = 0.0; }
            if (on_ && !on && i_ > 0.05) {
                if (c_.diodo && k_) {
                    libre_ = true;
                } else {
                    char b[260];
                    std::snprintf(b, sizeof b, "%s: se abre con %.2f A en el drenador y sin "
                                  "diodo de libre circulacion: la bobina del motor lo sube hasta "
                                  "la avalancha del MOSFET, y en una placa de verdad lo rompe",
                                  pieza().c_str(), i_);
                    avisa("sin_diodo", b);
                }
            }
            if (on) libre_ = false;
            on_ = on;
            r_ = on ? std::max(c_.rds_on * 0.5, c_.rds_on * (c_.vgs_ref - c_.vth) / (v - c_.vth))
                    : 0.0;
            float vd = 0.f, rd = R_HIZ;
            if (on)          { vd = float(s_->voltage()); rd = float(r_); }
            else if (libre_) { vd = float(double(k_->voltage()) + c_.vd); rd = float(c_.rd); }
            if (rd != r_drv_ || std::fabs(vd - v_drv_) > 2e-4f) {
                v_drv_ = vd; r_drv_ = rd;
                if (rd == R_HIZ) d_->set_hiz(id_);
                else d_->set_drive(id_, vd, rd);
            }
            p_ = on ? i_ * i_ * r_ : 0.0;
            if (on && v < c_.vgs_plena && i_ > 1.0 && !dichos_.count("puerta")) {
                char b[240];
                std::snprintf(b, sizeof b, "%s: %.2f V en la puerta, y el %s pide %.1f para abrirse "
                              "del todo: conduce con %.0f mohm y se calienta", pieza().c_str(), v,
                              c_.modelo.c_str(), c_.vgs_plena, r_ * 1e3);
                avisa("puerta", b);
            }
            if (i_ > c_.i_max) {
                char b[200];
                std::snprintf(b, sizeof b, "%s: %.1f A por el drenador, y el %s aguanta %.0f",
                              pieza().c_str(), i_, c_.modelo.c_str(), c_.i_max);
                avisa("sobrecorriente", b);
            }
            // El drenador, también por sus drivers: conduciendo lo sujeta con
            // RDS (0,1 ohm como poco en el nodo), y una carga de menos de 1 mA
            // que cambia no lo mueve lo bastante (doc/todo.md, P-25)
            if (k_) wait(d_->value_changed_event() | d_->drivers_changed_event() | s_->value_changed_event() |
                         g_->value_changed_event() | k_->value_changed_event() | evento_conexion());
            else    wait(d_->value_changed_event() | d_->drivers_changed_event() | s_->value_changed_event() |
                         g_->value_changed_event() | evento_conexion());
        }
    }
    void avisa(const std::string& que, const std::string& t) {
        if (!dichos_.insert(que).second) return;
        SC_REPORT_WARNING("mosfet", t.c_str());
    }

    analog_net_if *d_, *s_, *g_, *k_;
    ConfigMosfet c_;
    int id_ = -1;
    bool on_ = false, libre_ = false;
    float v_drv_ = 0.f, r_drv_ = R_HIZ;
    double r_ = 0.0, i_ = 0.0, p_ = 0.0;
    double med_[2] = {0.0, 0.0}, t_med_ = 0.0;
    std::set<std::string> dichos_;
};

// ---------------------------------------------------------------------------
// UN MEDIO PUENTE INTEGRADO: el BTS7960 de Infineon [BTS7960, «High Current
// PN Half Bridge», rev. 1.1]. Con INH alto, IN alto pone la salida en VS por
// el transistor de arriba (7 mohm típicos) e IN bajo, en masa por el de abajo
// (9 mohm); con INH bajo, duerme y la salida se queda al aire. La corriente
// de la bobina de un motor que se suelta sigue por los diodos de sus propios
// transistores -hacia VS o desde masa- hasta acabarse.
//
// IS: una FUENTE DE CORRIENTE de la corriente que sale por el transistor de
// arriba entre `k_is` (8500 típicos), hacia lo que tenga colgado -la
// resistencia que se le pone, que la convierte en tensión-. Al aire, IS se
// queda a VS.
//
// LAS ENTRADAS: las del chip cortan hacia 1,6 V (alto desde 2,1); en el módulo
// IBT-2 pasan antes por un 74HC244 alimentado del VCC del módulo, y con
// `vdd` cortan en la mitad de VCC y piden 0,7·VCC para un alto: con 5 V, los
// 3,3 V de un STM32 quedan por debajo, y se avisa.
//
// Lo que pide a VS es lo que sale por el transistor de arriba, más su reposo;
// lo que disipa, I²·RDS. Pasar de 43 A se avisa (el chip limita hacia ahí).
// ---------------------------------------------------------------------------
struct ConfigMedioPuente {
    double r_alto = 0.007, r_bajo = 0.009;   // ohm
    double k_is = 8500.0;                    // la relación de IS
    double vd = 0.9, rd = 0.02;              // los diodos de sus transistores
    double i_max = 43.0;                     // A
    double iq = 2e-3;                        // A, despierto
};

SC_MODULE(MedioPuente), public ExtPartBase {
    MedioPuente(sc_core::sc_module_name nm, analog_net_if& vs, analog_net_if& gnd,
                analog_net_if& in, analog_net_if& inh, analog_net_if& out, analog_net_if* is,
                analog_net_if* vdd, const ConfigMedioPuente& c = ConfigMedioPuente())
        : sc_core::sc_module(nm), ExtPartBase("MedioPuente", nm), vs_(&vs), gnd_(&gnd),
          in_(&in), inh_(&inh), out_(&out), is_(is), vdd_(vdd), c_(c) {
        const int ivs = add_pin("vs", vs, "bts7960");
        const int ig = add_pin("gnd", gnd, "bts7960");
        carga_.reset(new RamaDosNodos(vs, ivs, gnd, ig));
        add_ref("in", in);
        add_ref("inh", inh);
        id_out_ = add_pin("out", out, "bts7960_out");
        if (is_) id_is_ = add_pin("is", *is_, "bts7960_is");
        if (vdd_) add_ref("vdd", *vdd_);
        SC_HAS_PROCESS(MedioPuente);
        SC_THREAD(puente);
    }
    ~MedioPuente() override {
        carga_->suelta();
        out_->set_hiz(id_out_);
        if (is_) is_->set_hiz(id_is_);
    }

    // "alto", "bajo" o "dormido"
    const char* estado() const { return !despierto_ ? "dormido" : (alto_ ? "alto" : "bajo"); }
    double corriente() const { return conduce_ ? i_ : 0.0; }        // A, la que sale
    double corriente_media() const { return media(med_[0], corriente()); }
    double corriente_is() const { return i_is_; }
    double disipacion() const { return media(med_[1], p_); }

    unsigned n_observables() const override { return 3; }
    Observable observable(unsigned i) const override {
        if (i == 0) return {"corriente", "mA", -43000.f, 43000.f, false};
        if (i == 1) return {"disipacion", "W", 0.f, 20.f, false};
        return {"despierto", "", 0.f, 1.f, false};
    }
    float valor_observable(unsigned i) const override {
        if (i == 0) return float(corriente_media() * 1e3);
        if (i == 1) return float(disipacion());
        return despierto_ ? 1.f : 0.f;
    }

private:
    static double ahora() { return sc_core::sc_time_stamp().to_seconds(); }
    static constexpr double MEDIA_S = 5e-3;
    double media(double med, double x) const {
        return x + (med - x) * std::exp(-(ahora() - t_med_) / MEDIA_S);
    }
    double v(const analog_net_if* n) const { return double(n->voltage()) - double(gnd_->voltage()); }
    bool nivel(analog_net_if* n, const char* nombre) {
        const double x = v(n);
        double bajo = 1.0, alto = 2.1, corte = 1.6;
        if (vdd_) {
            const double vl = v(vdd_);
            bajo = 0.3 * vl; alto = 0.7 * vl; corte = 0.5 * vl;
        }
        if (x > bajo && x < alto && ahora() > 0.0 && !dichos_.count(std::string("dudoso_") + nombre)) {
            char b[260];
            std::snprintf(b, sizeof b, "%s: %.2f V en %s, y %s pide %.2f V para un alto y %.2f para "
                          "un bajo: fuera de especificacion (lo lee %s)", pieza().c_str(), x, nombre,
                          vdd_ ? "el 74HC244 del modulo, con su VCC," : "el BTS7960", alto, bajo,
                          x >= corte ? "alto" : "bajo");
            avisa(std::string("dudoso_") + nombre, b);
        }
        return x >= corte;
    }
    void puente() {
        for (;;) {
            med_[0] = media(med_[0], corriente());
            med_[1] = media(med_[1], p_);
            t_med_ = ahora();
            const double vg = double(gnd_->voltage());
            const double vs = v(vs_);
            const bool logica = conectada_ && vs > 5.5 && (!vdd_ || v(vdd_) > 2.0);
            despierto_ = logica && nivel(inh_, "INH");
            alto_ = despierto_ && nivel(in_, "IN");
            // Lo que sale ahora, con lo de antes
            i_ = conduce_ ? corriente_de(out_, id_out_) : 0.0;
            // Los diodos: la salida que se suelta llevando corriente
            if (diodo_ != 0 && ((diodo_ < 0 && i_ < 0) || (diodo_ > 0 && i_ > 0))) diodo_ = 0;
            if (despierto_) diodo_ = 0;
            else if (diodo_ == 0 && conduce_ && std::fabs(i_) > 1e-3) diodo_ = i_ > 0 ? -1 : 1;
            conduce_ = despierto_ || diodo_ != 0;
            float vd = 0.f, rd = R_HIZ;
            if (despierto_ && alto_)   { vd = float(vg + vs); rd = float(c_.r_alto); }
            else if (despierto_)       { vd = float(vg);      rd = float(c_.r_bajo); }
            else if (diodo_ > 0)       { vd = float(vg + vs + c_.vd); rd = float(c_.rd); }
            else if (diodo_ < 0)       { vd = float(vg - c_.vd);      rd = float(c_.rd); }
            // Solo si cambia de verdad: VS se mueve un poco con lo que se le
            // pide, y sin el umbral se volvería a poner en bucle
            if (rd != r_drv_ || std::fabs(vd - v_drv_) > 2e-4f) {
                v_drv_ = vd; r_drv_ = rd;
                if (!conduce_) out_->set_hiz(id_out_);
                else out_->set_drive(id_out_, vd, rd);
                ev_.notify(sc_core::SC_ZERO_TIME);
                wait(despierta());
                continue;
            }
            // Lo que pide a VS, lo que disipa, y la corriente de IS
            const double i_alto = (despierto_ && alto_ && i_ > 0.0) ? i_ : 0.0;
            p_ = i_ * i_ * (despierto_ ? (alto_ ? c_.r_alto : c_.r_bajo) : 0.0);
            pide(i_alto + (despierto_ ? c_.iq : 0.0), vs);
            i_is_ = i_alto / c_.k_is;
            pon_is(vs);
            if (std::fabs(i_) > c_.i_max) {
                char b[160];
                std::snprintf(b, sizeof b, "%s: %.1f A por la salida, y el BTS7960 limita hacia los "
                              "%.0f", pieza().c_str(), std::fabs(i_), c_.i_max);
                avisa("sobrecorriente", b);
            }
            wait(despierta());
        }
    }
    // IS es una fuente de corriente: lo que tiene colgado, visto como
    // Thevenin, y la tensión que hace pasar por ahí exactamente i_is_
    void pon_is(double vs) {
        if (!is_) return;
        bool solo = false;
        const double vx = double(is_->voltage_excluding(id_is_, solo));
        const double gx = is_->conductance() - 1.0 / double(r_is_);
        double vv = 0.0;
        float rr = 1e6f;
        if (!conectada_) { is_->set_hiz(id_is_); r_is_ = R_HIZ; return; }
        if (solo || gx <= G_FLOAT) { vv = double(gnd_->voltage()) + vs; rr = 1e6f; }
        else { vv = vx + i_is_ / gx; rr = 1.0f; }
        if (std::fabs(vv - v_is_) < 1e-4 && rr == r_is_) return;
        v_is_ = vv; r_is_ = rr;
        is_->set_drive(id_is_, float(vv), rr);
    }
    // Lo que pide a VS, como una resistencia: solo si cambia en más de un
    // miliamperio o de un 0,1 %, o se reajustaría en bucle con su propia caída
    void pide(double i, double vs) {
        if (!conectada_ || vs < 0.05 || i <= 1e-6) {
            if (r_vs_ != 0.0) { carga_->suelta(); r_vs_ = 0.0; i_vs_ = 0.0; }
            return;
        }
        if (r_vs_ != 0.0 && std::fabs(i - i_vs_) < std::max(1e-3, 1e-3 * i)) return;
        r_vs_ = vs / i;
        i_vs_ = i;
        carga_->resuelve(true, r_vs_);
    }
    const sc_core::sc_event_or_list& despierta() {
        if (!despierta_) {
            despierta_.reset(new sc_core::sc_event_or_list());
            *despierta_ |= vs_->value_changed_event();
            *despierta_ |= gnd_->value_changed_event();
            *despierta_ |= in_->value_changed_event();
            *despierta_ |= inh_->value_changed_event();
            *despierta_ |= out_->value_changed_event();
            *despierta_ |= out_->drivers_changed_event();   // P-25
            if (is_) *despierta_ |= is_->value_changed_event();
            if (vdd_) *despierta_ |= vdd_->value_changed_event();
            *despierta_ |= evento_conexion();
            *despierta_ |= ev_;
        }
        return *despierta_;
    }
    void avisa(const std::string& que, const std::string& t) {
        if (!dichos_.insert(que).second) return;
        SC_REPORT_WARNING("bts7960", t.c_str());
    }

    analog_net_if *vs_, *gnd_, *in_, *inh_, *out_, *is_, *vdd_;
    ConfigMedioPuente c_;
    std::unique_ptr<RamaDosNodos> carga_;
    int id_out_ = -1, id_is_ = -1;
    bool despierto_ = false, alto_ = false, conduce_ = false;
    int diodo_ = 0;
    float v_drv_ = 0.f, r_drv_ = R_HIZ, r_is_ = R_HIZ;
    double v_is_ = -1.0;
    double i_ = 0.0, i_is_ = 0.0, p_ = 0.0, r_vs_ = 0.0, i_vs_ = 0.0;
    double med_[2] = {0.0, 0.0}, t_med_ = 0.0;
    sc_core::sc_event ev_;
    std::unique_ptr<sc_core::sc_event_or_list> despierta_;
    std::set<std::string> dichos_;
};

// ---------------------------------------------------------------------------
// UN PUENTE TRIFÁSICO INTEGRADO: el L6230 de ST [L6230, DocID18094 Rev 3], el
// de la X-NUCLEO-IHM07M1 (fase F7 de doc/analisis_cnc.md, §5.4). Tres medios
// puentes de DMOS, de 8 a 52 V y 2,8 A de pico:
//
//   ENx  habilita su medio puente; bajo, sus dos transistores abiertos
//   INx  con ENx alto, alto pone OUTx en VS por el de arriba y bajo, en masa
//        por el de abajo: 0,73 ohm cada uno
//   DIAG-EN  entrada y salida a la vez: baja, abre los seis transistores; y el
//        chip la baja él mismo -drenador abierto- si detecta una SOBRECORRIENTE
//        (2,8 A típicos en cualquiera de ellos) o se calienta, durante
//        `t_bloqueo_us`, lo que tarda en cargarse el RC de REN y CEN de la
//        placa (200 us con 100 kohm y 5,6 nF). Quien la lea -la entrada de
//        freno de un temporizador- se entera
//
// Como el BTS7960: la corriente de una fase que se suelta sigue por los diodos
// de sus transistores (1,15 V) hasta acabarse. Por debajo de 5,5 V en VS -su
// UVLO, que vuelve a 6,3- no hace nada. Las entradas cortan en 1,8 V al subir
// y en 1,3 al bajar: valen 3,3 V.
//
// LOS SHUNTS (`sense1` a `sense3`, la IHM07M1): el chip saca la fuente de
// cada transistor de abajo a su SENSEx, y la placa pone ahí su shunt a masa:
// uno por fase, o -con J5 y J6 de la IHM07M1 en 2-3- los tres SENSx unidos y
// un solo shunt. Por SENSEx sale hacia el shunt lo que pasa por el transistor
// de abajo -o por su diodo-: -i, con i la corriente que sale por OUTx, y nada
// mientras conduce el de arriba o nadie. La pieza la METE en el nodo, como una
// fuente de corriente: si varias fases comparten nodo -un shunt-, la suma, por
// un solo pin. La tensión del nodo la pone el shunt, que es de la placa.
//
// Lo que entra en masa por los shunts vuelve a la fuente por su negativo, y
// la fuente de este modelo tiene su vuelta en el cero absoluto: la pieza lo
// saca del nodo de masa por su `gnd`, o subiría la masa de todo -por las
// 0,1 ohm de sus uniones al cero- y lo vería el ADC, que mide contra el cero.
// Por lo mismo, lo que pide a VS no cuenta lo que vuelve por un shunt.
//
// Hacia su fase, el de abajo se ve como r_on más la resistencia que hay en su
// SENSEx hacia masa -lo que mide de fuera, el shunt-. Con un shunt para las
// tres no ve lo que pasa por él de las otras dos: una aproximación de
// milivoltios, la caída en 0,33 ohm, contra los 24 V del bus. Sin pines
// `sense`, las fuentes van a masa.
//
// Lo que NO hace: el tiempo muerto de 1 us que pone el chip entre un
// transistor y otro de una misma fase (la corriente pasa por el diodo en vez de
// por el de enfrente ese microsegundo), los tiempos de conmutación, la
// temperatura y la protección térmica.
// ---------------------------------------------------------------------------
struct ConfigPuenteTrifasico {
    std::string modelo = "L6230";
    double r_on = 0.73;                // ohm, cada transistor
    double vd = 1.15, rd = 0.1;        // los diodos
    double i_ocp = 2.8;                // A: la sobrecorriente
    double t_bloqueo_us = 200.0;       // lo que DIAG-EN se queda bajo tras ella
    double vs_on = 6.3, vs_off = 5.5;  // V: el UVLO
    double v_alto = 1.8, v_bajo = 1.3; // V: las entradas
    double iq = 5e-3;                  // A: lo que gasta
    double vs_max = 52.0;              // V
};

SC_MODULE(PuenteTrifasico), public ExtPartBase {
    PuenteTrifasico(sc_core::sc_module_name nm, analog_net_if& vs, analog_net_if& gnd,
                    analog_net_if* in[3], analog_net_if* en[3], analog_net_if* out[3],
                    analog_net_if* diag, const ConfigPuenteTrifasico& c = ConfigPuenteTrifasico(),
                    analog_net_if* sense[3] = nullptr)
        : sc_core::sc_module(nm), ExtPartBase("PuenteTrifasico", nm), vs_(&vs), gnd_(&gnd),
          diag_(diag), c_(c) {
        const int ivs = add_pin("vs", vs, "l6230");
        const int ig = add_pin("gnd", gnd, "l6230");
        carga_.reset(new RamaDosNodos(vs, ivs, gnd, ig));
        id_vuelta_ = add_drv("gnd", "l6230_vuelta");
        static const char* ni[3] = {"in1", "in2", "in3"};
        static const char* ne[3] = {"en1", "en2", "en3"};
        static const char* no[3] = {"out1", "out2", "out3"};
        for (int k = 0; k < 3; ++k) {
            m_[k].in = in[k];
            m_[k].en = en[k];
            m_[k].out = out[k];
            add_ref(ni[k], *in[k]);
            add_ref(ne[k], *en[k]);
            m_[k].id = add_pin(no[k], *out[k], "l6230_out");
            if (sense && sense[k]) {
                static const char* ns[3] = {"sense1", "sense2", "sense3"};
                m_[k].sense = sense[k];
                m_[k].id_s = add_pin(ns[k], *sense[k], "l6230_sense");
                // El primero de los que comparten nodo es el que mete la suma
                m_[k].lider = true;
                for (int j = 0; j < k; ++j)
                    if (m_[j].sense == sense[k]) m_[k].lider = false;
            }
        }
        if (diag_) id_diag_ = add_pin("diag", *diag_, "l6230_diag");
        SC_HAS_PROCESS(PuenteTrifasico);
        SC_THREAD(puente);
    }
    ~PuenteTrifasico() override {
        carga_->suelta();
        for (Medio& m : m_) {
            m.out->set_hiz(m.id);
            if (m.sense) m.sense->set_hiz(m.id_s);
        }
        gnd_->set_hiz(id_vuelta_);
        if (diag_) diag_->set_hiz(id_diag_);
    }

    // De cada medio puente: "alto", "bajo", "diodo" o "abierto"
    const char* estado(int k) const {
        const Medio& m = m_[k];
        if (m.activo) return m.alto ? "alto" : "bajo";
        return m.diodo != 0 ? "diodo" : "abierto";
    }
    double corriente(int k) const { return m_[k].conduce ? m_[k].i : 0.0; }   // A, la que sale
    // Lo que pasa por el shunt de k hacia masa (A): la de abajo, cambiada de signo
    double corriente_shunt(int k) const { return baja(m_[k]) ? -m_[k].i : 0.0; }
    bool   con_shunts() const { return m_[0].sense || m_[1].sense || m_[2].sense; }
    // Cuántos shunts distintos: 3, o 1 si las tres fuentes van al mismo nodo
    int    shunts() const { return int(m_[0].lider) + int(m_[1].lider) + int(m_[2].lider); }
    bool   en_fallo() const { return fallo_; }
    unsigned sobrecorrientes() const { return n_ocp_; }
    bool   vivo() const { return vivo_; }
    double disipacion() const { return media(med_p_, p_); }
    const ConfigPuenteTrifasico& config() const { return c_; }

    unsigned n_observables() const override { return 6; }
    Observable observable(unsigned i) const override {
        static const char* nc[3] = {"corriente_1", "corriente_2", "corriente_3"};
        if (i < 3) return {nc[i], "A", -3.f, 3.f, false};
        if (i == 3) return {"disipacion", "W", 0.f, 5.f, false};
        if (i == 4) return {"sobrecorrientes", "", 0.f, 1e6f, false};
        return {"fallo", "", 0.f, 1.f, true, true};
    }
    float valor_observable(unsigned i) const override {
        if (i < 3) return float(corriente(int(i)));
        if (i == 3) return float(disipacion());
        if (i == 4) return float(n_ocp_);
        return fallo_ ? 1.f : 0.f;
    }

private:
    struct Medio {
        analog_net_if *in = nullptr, *en = nullptr, *out = nullptr, *sense = nullptr;
        int id = -1, id_s = -1;
        bool lider = false, inyecta = false;   // el que mete la corriente de su nodo
        double rs = 0.0;                       // lo que hay de SENSEx a masa
        double i_s = 0.0, vx_s = 0.0, g_s = 0.0;   // con lo que se puso
        bool niv_in = false, niv_en = false;
        bool activo = false, alto = false, conduce = false;
        int diodo = 0;                 // +1: hacia VS; -1: desde masa
        double i = 0.0;
        float v_drv = 0.f, r_drv = R_HIZ;
    };
    static double ahora() { return sc_core::sc_time_stamp().to_seconds(); }
    static constexpr double MEDIA_S = 5e-3;
    double media(double med, double x) const {
        return x + (med - x) * std::exp(-(ahora() - t_med_) / MEDIA_S);
    }
    double v(const analog_net_if* n) const { return double(n->voltage()) - double(gnd_->voltage()); }
    // Conduce por abajo: el transistor de abajo, o el diodo de abajo
    static bool baja(const Medio& m) { return (m.activo && !m.alto) || m.diodo < 0; }
    double rs(const Medio& m) const { return m.sense ? m.rs : 0.0; }
    static constexpr double RI = 1.0;          // la de la fuente de corriente
    static constexpr double RV = 100.0;        // la de la vuelta: la masa no la nota
    bool nivel(analog_net_if* n, bool antes) const {
        const double x = v(n);
        return antes ? x > c_.v_bajo : x >= c_.v_alto;
    }

    void puente() {
        for (;;) {
            const double t = ahora();
            med_p_ = media(med_p_, p_);
            t_med_ = t;
            const double vg = double(gnd_->voltage());
            const double vs = v(vs_);
            vivo_ = conectada_ && (vivo_ ? vs > c_.vs_off : vs >= c_.vs_on);
            if (conectada_ && vs > c_.vs_max * 1.05) {
                char b[160];
                std::snprintf(b, sizeof b, "%s: %.1f V en VS, y el %s aguanta %.0f", pieza().c_str(),
                              vs, c_.modelo.c_str(), c_.vs_max);
                avisa("vs_alto", b);
            }
            // El fallo: DIAG-EN bajo mientras dura el bloqueo
            if (fallo_ && t >= t_fin_fallo_ - 1e-12) fallo_ = false;
            pon_diag();
            const bool diag_bajo = diag_ ? !nivel(diag_, diag_alto_) : false;
            diag_alto_ = !diag_bajo;
            const bool habilita = vivo_ && !fallo_ && !diag_bajo;
            bool cambio = false;
            double i_vs = 0.0;
            p_ = 0.0;
            for (Medio& m : m_) {
                m.niv_en = nivel(m.en, m.niv_en);
                m.niv_in = nivel(m.in, m.niv_in);
                m.activo = habilita && m.niv_en;
                m.alto = m.activo && m.niv_in;
                m.i = m.conduce ? corriente_de(m.out, m.id) : 0.0;
                // Los diodos: la salida que se suelta llevando corriente
                if (m.diodo != 0 && ((m.diodo < 0 && m.i < 0) || (m.diodo > 0 && m.i > 0))) m.diodo = 0;
                if (m.activo) m.diodo = 0;
                else if (m.diodo == 0 && m.conduce && std::fabs(m.i) > 1e-3) m.diodo = m.i > 0 ? -1 : 1;
                m.conduce = m.activo || m.diodo != 0;
                float vd = 0.f, rd = R_HIZ;
                if (m.activo && m.alto)  { vd = float(vg + vs); rd = float(c_.r_on); }
                else if (m.activo)       { vd = float(vg);      rd = float(c_.r_on + rs(m)); }
                else if (m.diodo > 0)    { vd = float(vg + vs + c_.vd); rd = float(c_.rd); }
                else if (m.diodo < 0)    { vd = float(vg - c_.vd);      rd = float(c_.rd + rs(m)); }
                if (std::fabs(rd - m.r_drv) > 1e-4f * rd || std::fabs(vd - m.v_drv) > 2e-4f) {
                    m.v_drv = vd; m.r_drv = rd;
                    if (!m.conduce) m.out->set_hiz(m.id);
                    else m.out->set_drive(m.id, vd, rd);
                    cambio = true;
                }
                if (m.activo) p_ += m.i * m.i * c_.r_on;
                if (m.alto && m.i > 0.0) i_vs += m.i;
                // Lo que vuelve por un shunt ya llega a masa por el: no se pide dos veces
                if (m.sense && baja(m)) i_vs += m.i;
                // LA SOBRECORRIENTE, en un transistor que conduce
                if (m.activo && std::fabs(m.i) > c_.i_ocp && !fallo_) {
                    fallo_ = true;
                    ++n_ocp_;
                    t_fin_fallo_ = t + c_.t_bloqueo_us * 1e-6;
                    char b[260];
                    std::snprintf(b, sizeof b, "%s: SOBRECORRIENTE, %.2f A por un transistor (salta a "
                                  "%.1f): abre los seis y baja DIAG-EN %.0f us", pieza().c_str(),
                                  std::fabs(m.i), c_.i_ocp, c_.t_bloqueo_us);
                    avisa("ocp", b);
                    cambio = true;
                }
            }
            pon_senses();
            if (cambio) {
                ev_.notify(sc_core::SC_ZERO_TIME);
                espera();
                continue;
            }
            pide(std::max(0.0, i_vs) + (vivo_ ? c_.iq : 0.0), vs);
            espera();
        }
    }
    void espera() {
        if (fallo_) wait(sc_core::sc_time(std::max(1e-9, t_fin_fallo_ - ahora()), sc_core::SC_SEC),
                         despierta());
        else wait(despierta());
    }
    // SENSEx: cada nodo, lo que va por los de abajo de sus fases, hacia el
    // shunt. Una fuente de corriente: lo de fuera, visto como Thevenin, y la
    // tensión que hace pasar por ahí exactamente esa corriente
    void pon_senses() {
        double vuelta = 0.0;                   // lo que entra en masa por los shunts
        for (Medio& m : m_) {
            if (!m.sense || !m.lider) continue;
            double i = 0.0;
            for (const Medio& o : m_)
                if (o.sense == m.sense && baja(o)) i -= o.i;
            bool solo = false;
            const double vx = double(m.sense->voltage_excluding(m.id_s, solo));
            const double g = m.sense->conductance() - (m.inyecta ? 1.0 / RI : 0.0);
            if (!conectada_ || solo || g <= G_FLOAT) {
                if (m.inyecta) { m.sense->set_hiz(m.id_s); m.inyecta = false; }
                m.rs = 0.0;
                if (conectada_ && std::fabs(i) > 1e-3) {
                    char b[200];
                    std::snprintf(b, sizeof b, "%s: SENSE%d no tiene nada hacia masa -el shunt-, y "
                                  "por el pasan %.2f A", pieza().c_str(), int(&m - m_) + 1, i);
                    avisa("sin_shunt", b);
                }
            } else {
                vuelta += i;
                // Solo si cambia de verdad: lo de fuera se mueve un poco con
                // lo que mete la propia pieza -por el shunt, la masa-, y sin
                // los umbrales se volvería a poner en bucle
                if (!m.inyecta || std::fabs(i - m.i_s) > 1e-4 || std::fabs(vx - m.vx_s) > 1e-3 ||
                    std::fabs(g - m.g_s) > 1e-3 * g) {
                    m.i_s = i; m.vx_s = vx; m.g_s = g;
                    m.rs = 1.0 / g;                    // solo con el, o bailaria en el ultimo bit
                    m.inyecta = true;
                    m.sense->set_drive(m.id_s, float(vx + i * (m.rs + RI)), float(RI));
                }
            }
            for (Medio& o : m_)
                if (o.sense == m.sense && &o != &m) o.rs = m.rs;
        }
        // Y eso mismo, fuera de la masa: vuelve a la fuente
        if (!con_shunts()) return;
        bool solo = false;
        const double vx = double(gnd_->voltage_excluding(id_vuelta_, solo));
        const double g = gnd_->conductance() - (vuelta_puesta_ ? 1.0 / RV : 0.0);
        if (!conectada_ || solo || g <= G_FLOAT || std::fabs(vuelta) < 1e-6) {
            if (vuelta_puesta_) { gnd_->set_hiz(id_vuelta_); vuelta_puesta_ = false; }
            return;
        }
        if (!vuelta_puesta_ || std::fabs(vuelta - i_vuelta_) > 1e-4 ||
            std::fabs(vx - vx_vuelta_) > 1e-3 || std::fabs(g - g_vuelta_) > 1e-3 * g) {
            i_vuelta_ = vuelta; vx_vuelta_ = vx; g_vuelta_ = g;
            vuelta_puesta_ = true;
            gnd_->set_drive(id_vuelta_, float(vx - vuelta * (1.0 / g + RV)), float(RV));
        }
    }
    // DIAG-EN: a masa mientras dura el fallo; si no, al aire (el pull-up es de la placa)
    void pon_diag() {
        if (!diag_) return;
        const int q = (fallo_ && conectada_) ? 1 : 0;
        if (q == diag_puesto_) return;
        diag_puesto_ = q;
        if (q) diag_->set_drive(id_diag_, gnd_->voltage(), 100.0f);
        else diag_->set_hiz(id_diag_);
    }
    void pide(double i, double vs) {
        if (!conectada_ || vs < 0.05 || i <= 1e-6) {
            if (r_vs_ != 0.0) { carga_->suelta(); r_vs_ = 0.0; i_vs_ = 0.0; }
            return;
        }
        if (r_vs_ != 0.0 && std::fabs(i - i_vs_) < std::max(1e-3, 1e-3 * i)) return;
        r_vs_ = vs / i;
        i_vs_ = i;
        carga_->resuelve(true, r_vs_);
    }
    const sc_core::sc_event_or_list& despierta() {
        if (!despierta_) {
            despierta_.reset(new sc_core::sc_event_or_list());
            *despierta_ |= vs_->value_changed_event();
            *despierta_ |= gnd_->value_changed_event();
            for (Medio& m : m_) {
                *despierta_ |= m.in->value_changed_event();
                *despierta_ |= m.en->value_changed_event();
                *despierta_ |= m.out->value_changed_event();
                *despierta_ |= m.out->drivers_changed_event();   // P-25
            }
            if (diag_) *despierta_ |= diag_->value_changed_event();
            *despierta_ |= evento_conexion();
            *despierta_ |= ev_;
        }
        return *despierta_;
    }
    void avisa(const std::string& que, const std::string& t) {
        if (!dichos_.insert(que).second) return;
        SC_REPORT_WARNING("l6230", t.c_str());
    }

    analog_net_if *vs_, *gnd_, *diag_;
    ConfigPuenteTrifasico c_;
    Medio m_[3];
    std::unique_ptr<RamaDosNodos> carga_;
    int id_diag_ = -1, diag_puesto_ = -1, id_vuelta_ = -1;
    bool vuelta_puesta_ = false;
    double i_vuelta_ = 0.0, vx_vuelta_ = 0.0, g_vuelta_ = 0.0;
    bool vivo_ = false, fallo_ = false, diag_alto_ = true;
    double t_fin_fallo_ = 0.0;
    unsigned n_ocp_ = 0;
    double p_ = 0.0, med_p_ = 0.0, t_med_ = 0.0, r_vs_ = 0.0, i_vs_ = 0.0;
    sc_core::sc_event ev_;
    std::unique_ptr<sc_core::sc_event_or_list> despierta_;
    std::set<std::string> dichos_;
};

// ---------------------------------------------------------------------------
// UN AMPLIFICADOR DE MEDIDA: la etapa de un operacional que lleva la caída en
// un shunt al ADC. La salida es `offset + ganancia·(entrada - gnd)`, entre gnd
// y vcc -rail to rail-, tras `r_salida`; la entrada no carga. Los tres de la
// X-NUCLEO-IHM07M1, un TSV994 por fase: 1,528 de ganancia y 1,56 V de
// polarización, para que el ADC vea la corriente en los dos sentidos.
//
// Lo que NO hace: el ancho de banda, el ruido y la deriva del offset. El
// filtro RC de la placa, tampoco: la salida sigue a la entrada en el acto.
// ---------------------------------------------------------------------------
SC_MODULE(Amplificador), public ExtPartBase {
    Amplificador(sc_core::sc_module_name nm, analog_net_if& ent, analog_net_if& sal,
                 analog_net_if& vcc, analog_net_if& gnd, double ganancia, double offset,
                 double r_salida)
        : sc_core::sc_module(nm), ExtPartBase("Amplificador", nm), ent_(&ent), sal_(&sal),
          vcc_(&vcc), gnd_(&gnd), g_(ganancia), off_(offset), r_(std::max(1e-3, r_salida)) {
        add_ref("entrada", ent);
        id_ = add_pin("salida", sal, "amplificador");
        add_ref("vcc", vcc);
        add_ref("gnd", gnd);
        SC_HAS_PROCESS(Amplificador);
        SC_THREAD(sigue);
    }
    ~Amplificador() override { sal_->set_hiz(id_); }
    double salida() const { return v_; }

    unsigned n_observables() const override { return 1; }
    Observable observable(unsigned) const override { return {"salida", "V", 0.f, 5.f, false}; }
    float valor_observable(unsigned) const override { return float(v_); }

private:
    void sigue() {
        sc_core::sc_event_or_list l;
        l |= ent_->value_changed_event();
        l |= vcc_->value_changed_event();
        l |= gnd_->value_changed_event();
        l |= evento_conexion();
        for (;;) {
            const double vg = double(gnd_->voltage());
            const double vc = double(vcc_->voltage()) - vg;
            if (!conectada_ || vc < 0.5) {
                if (puesto_) { sal_->set_hiz(id_); puesto_ = false; }
                v_ = 0.0;
            } else {
                double x = off_ + g_ * (double(ent_->voltage()) - vg);
                x = std::min(std::max(x, 0.0), vc);
                // Lo que se compara es la salida de verdad, vg + x: con la
                // entrada y la masa moviéndose juntas -la masa de una placa de
                // potencia que se asienta- x no cambia, pero la salida sí, y
                // antes se quedaba en la masa de entonces (P-26)
                if (!puesto_ || std::fabs(vg + x - v_sal_) > 1e-5) {
                    v_ = x;
                    v_sal_ = vg + x;
                    puesto_ = true;
                    sal_->set_drive(id_, float(v_sal_), float(r_));
                } else v_ = x;
            }
            wait(l);
        }
    }
    analog_net_if *ent_, *sal_, *vcc_, *gnd_;
    double g_, off_, r_;
    int id_ = -1;
    double v_ = 0.0, v_sal_ = 0.0;
    bool puesto_ = false;
};

} // namespace stm32

#endif // STM32_PARTS_POTENCIA_H
