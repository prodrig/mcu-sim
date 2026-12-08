// =============================================================================
// captura.h — Las sondas que pide la ventana: cada cambio, por el protocolo
//
// (Fase B del analizador lógico y osciloscopio, doc/analisis_analizador_logico.md
// §4 y §7.)
//
// La fase A graba las sondas de la línea de órdenes en un VCD (grabador.h). Esto
// es lo mismo para la ventana: T_CAPTURA le dice qué sondas -con la misma
// sintaxis que `--sonda`- y el enlace (enlace_gui.h) le manda en T_CAMBIOS cada
// cambio de cada una, con su instante exacto en picosegundos. El formato y lo
// que se promete, en `common/protocolo.h`.
//
// LA COLA. Cada cambio es un registro {instante, sonda, clase, valor} en una
// cola, en orden de tiempo. Dos reglas la mantienen pequeña:
//
//   * a igual instante vale el último: un cambio de una sonda en el mismo
//     instante que su registro anterior, aún en la cola, lo SOBRESCRIBE (los
//     deltas de SystemC no llegan a la ventana);
//   * lo que no cambia no se apunta: una digital que vuelve a dar lo mismo, o
//     una analógica que se mueve menos que su banda muerta.
//
// SI LA VENTANA NO LEE, el modo de T_CAPTURA:
//
//   * CAP_HUECOS: con la cola en `max_cambios`, lo que llega se tira y empieza
//     un HUECO. Cuando el enlace la ha vaciado hasta la mitad se cierra: un
//     marcador con el hueco y, en ese instante, un registro por sonda con su
//     valor de entonces. El marcador parte el T_CAMBIOS: el que lo sigue lleva
//     el hueco en la cabecera;
//   * CAP_COMPLETA: aquí no se tira nada; es el enlace el que no deja correr
//     la simulación mientras haya cola o la salida esté llena.
//
// LOS TRAMOS (fase B2, §9 del análisis). Las analógicas de observable no van
// a escalones:
//
//   * si la pieza sabe la LEY del observable (`ExtPartBase::ley_observable`:
//     la carga de un condensador), se manda la ley, una EXPONENCIAL, en el
//     instante en que empieza -no en el de la muestra que la ve-; y otra solo
//     cuando la curva cambia: una ley que la pieza reescribe en el mismo punto
//     de la misma curva -el condensador, cada τ/5- no se manda;
//   * si no la sabe, las muestras se juntan en RECTAS con la «puerta
//     giratoria» (swinging door): mientras haya una recta desde el último
//     punto mandado que pase a menos de la banda muerta de todas las muestras,
//     el tramo sigue abierto; cuando no, se cierra en la muestra anterior, por
//     el medio del pasillo que quedaba. Ninguna muestra queda a más de la banda
//     de la recta. El tramo abierto se cierra en cada `saca()`, para que la
//     ventana no se quede atrás.
//
// Las dos ponen registros en un instante ANTERIOR a ahora -el de la ley, el
// de la muestra anterior-: la cola se mantiene en orden de tiempo metiéndolos
// en su sitio, no al final.
//
// LA CONDICIÓN DE PARADA (fase E, T_PARA_SI): un flanco, un nivel o un patrón
// sobre las sondas de la captura, mirado sobre los valores de verdad -cada
// cambio de un nodo en su instante; cada muestra de un observable, con su
// ley si la tiene-, no sobre lo comprimido de la cola. Cuando se cumple,
// `ev_para()` se notifica para el instante de la condición más su retardo,
// y el enlace, que lo espera, se pone en pausa allí (`toca_parar`). De un
// disparo; un T_CAPTURA nuevo la desarma.
//
// SOLO LEE, como el grabador: sin T_CAPTURA no engancha nada y su proceso
// espera un evento que nadie notifica, así que ningún invariante se mueve.
// =============================================================================
#ifndef STM32_PARTS_CAPTURA_H
#define STM32_PARTS_CAPTURA_H

#include <systemc>
#include <algorithm>
#include <cmath>
#include <cstdint>
#include <deque>
#include <limits>
#include <memory>
#include <string>
#include <vector>

#include "grabador.h"
#include "../common/protocolo.h"
#include "../common/proto_io.h"

namespace stm32 {

class Captura : public sc_core::sc_module {
public:
    static constexpr uint32_t MAX_OMISION = 262144;
    static constexpr uint32_t MAX_TOPE = 16u * 1024u * 1024u;
    static constexpr double PERIODO_OMISION_NS = 1000.0;
    // Lo que se deja meter en un T_CAMBIOS antes de empezar otro
    static constexpr std::size_t TROZO = 64 * 1024;

    SC_HAS_PROCESS(Captura);
    explicit Captura(sc_core::sc_module_name nm) : sc_core::sc_module(nm) {
        SC_THREAD(muestrea);
    }
    ~Captura() override { quita_sondas(); }

    // Los nodos y las piezas contra los que se resuelven las sondas. Sin esto
    // (una prueba sin placa) T_CAPTURA se rechaza
    void monta(const NodeMap* nodos, const Netlist* placa) { nodos_ = nodos; placa_ = placa; }

    // Cómo va una sonda: a escalones, con su ley o en rectas (para las pruebas)
    enum Forma { ESCALONES, LEY, RECTAS };
    Forma forma(size_t k) const { return forma_.at(k); }

    // Un T_CAPTURA. Si alguna sonda no vale no se aplica ninguna, sigue la
    // anterior y se devuelve el problema. Sin sondas, la apaga. Antes de
    // vaciar la anterior hay que sacar lo suyo: esto la tira
    std::string configura(uint32_t id, uint32_t modo, uint32_t max_cambios, uint64_t periodo_ns,
                          const std::vector<std::string>& lineas) {
        using namespace mcusim::proto;
        if (modo != CAP_HUECOS && modo != CAP_COMPLETA)
            return "el modo " + std::to_string(modo) + " no existe (0, con huecos; 1, completa)";
        if (max_cambios > MAX_TOPE)
            return "max_cambios " + std::to_string(max_cambios) + " pasa del tope, " +
                   std::to_string(MAX_TOPE);
        std::vector<DefSonda> nuevas;
        if (!lineas.empty() && (!nodos_ || !placa_)) return "no hay placa contra la que resolver sondas";
        for (const std::string& l : lineas) {
            DefSonda d;
            const std::string e = resuelve_sonda(l, *nodos_, *placa_, d, "T_CAPTURA");
            if (!e.empty()) return e;
            for (const DefSonda& o : nuevas)
                if (o.ref == d.ref && o.digital == d.digital) return "T_CAPTURA " + d.ref + ": esta dos veces";
            // Una analógica de nodo, 1 mV de banda si no dice otra; una de
            // observable, la milésima de su escala
            if (!d.digital && d.banda == 0 && l.find(':', l.find(':') + 1) == std::string::npos)
                d.banda = d.net ? 1e-3 : std::fabs(double(d.max) - double(d.min)) * 1e-3;
            nuevas.push_back(d);
        }
        if (nuevas.size() > (1u << 20)) return "demasiadas sondas";
        // Fuera la anterior
        quita_sondas();
        cola_.clear();
        n_reg_ = 0;
        en_hueco_ = false;
        sondas_ = nuevas;
        id_ = id;
        modo_ = modo;
        max_ = max_cambios ? max_cambios : MAX_OMISION;
        periodo_ns_ = periodo_ns ? double(periodo_ns) : PERIODO_OMISION_NS;
        activa_ = !sondas_.empty();
        const std::size_t n = sondas_.size();
        ult_clase_.assign(n, 0xFF);
        ult_v_.assign(n, 0.f);
        t_ult_.assign(n, 0);
        ley_.assign(n, LeyMandada{});
        puerta_.assign(n, Puerta{});
        forma_.assign(n, ESCALONES);
        for (size_t k = 0; k < n; ++k) {
            const DefSonda& d = sondas_[k];
            if (d.digital || !d.pieza) continue;
            ExtPartBase::Ley l;
            if (d.pieza->ley_observable(d.obs, l)) forma_[k] = LEY;
            else if (d.banda > 0) forma_[k] = RECTAS;
        }
        if (!activa_) return std::string();
        // Un adaptador por nodo
        for (size_t k = 0; k < n; ++k) {
            if (!sondas_[k].net) continue;
            Adaptador* a = nullptr;
            for (auto& x : adaptadores_) if (x->net == sondas_[k].net) a = x.get();
            if (!a) {
                adaptadores_.emplace_back(new Adaptador(*this, sondas_[k].net));
                a = adaptadores_.back().get();
                a->net->pon_sonda(a);
            }
            a->sondas.push_back(k);
        }
        // Los valores de partida, en este instante
        t_desde_ = ahora_ps();
        for (size_t k = 0; k < n; ++k) apunta_actual(k);
        ev_.notify(sc_core::SC_ZERO_TIME);
        ++n_capturas_;
        return std::string();
    }

    bool     activa() const { return activa_; }
    uint32_t id() const { return id_; }
    uint32_t modo() const { return modo_; }
    const std::vector<DefSonda>& sondas() const { return sondas_; }
    // Registros en la cola, sin los marcadores de hueco
    std::size_t pendientes() const { return n_reg_; }
    bool        hay_algo() const {
        if (!cola_.empty() || (en_hueco_ && puede_cerrar())) return true;
        for (const Puerta& g : puerta_) if (g.n) return true;
        return false;
    }

    // Lo que hay en la cola, en cuerpos de T_CAMBIOS, hasta `max_bytes` (más
    // lo que se pase el último registro). Lo que no cabe se queda en la cola
    std::vector<std::string> saca(std::size_t max_bytes) {
        using namespace mcusim::proto;
        std::vector<std::string> r;
        if (en_hueco_ && puede_cerrar()) cierra_hueco();
        // Las rectas abiertas, cerradas en su última muestra
        for (size_t k = 0; k < sondas_.size(); ++k)
            if (forma_[k] == RECTAS) cierra_recta(k);
        std::size_t hecho = 0;
        while (!cola_.empty() && hecho < max_bytes) {
            CabCambios c{};
            c.captura = id_;
            c.t_desde_ps = t_desde_;
            // Un marcador delante: este T_CAMBIOS lleva el hueco
            if (cola_.front().sonda == MARCA) {
                c.hueco_desde_ps = cola_.front().t_ps;
                c.hueco_hasta_ps = cola_.front().t2;
                c.t_desde_ps = std::max(t_desde_, c.hueco_desde_ps);
                pop();
            }
            std::string regs;
            uint64_t t = c.t_desde_ps;
            uint32_t n = 0;
            while (!cola_.empty() && cola_.front().sonda != MARCA && regs.size() < TROZO) {
                const Reg& g = cola_.front();
                Cambio x{std::max(g.t_ps, c.t_desde_ps), g.sonda, g.clase, g.v};
                x.v_inf = g.v_inf;
                x.tau_s = g.tau_s;
                pon_cambio(regs, t, x);
                ++n;
                pop();
            }
            // Lo que cubre: hasta ahora si se ha vaciado; si no, hasta el
            // último registro (el siguiente empieza ahí, y no se ha visto
            // nada en medio)
            c.t_hasta_ps = cola_.empty() ? std::max(ahora_ps(), t) : t;
            c.n = n;
            t_desde_ = c.t_hasta_ps;
            std::string b(reinterpret_cast<const char*>(&c), sizeof c);
            b += regs;
            hecho += b.size();
            r.push_back(std::move(b));
            ++n_mensajes_;
            if (cola_.empty() && en_hueco_ && puede_cerrar()) cierra_hueco();
        }
        return r;
    }

    // Se acabó la ventana: fuera las sondas, y lo que quedase
    void para() {
        quita_sondas();
        cola_.clear();
        n_reg_ = 0;
        en_hueco_ = false;
        sondas_.clear();
        activa_ = false;
    }

    // Para las pruebas y para quien quiera saberlo
    uint64_t registros() const { return n_registros_; }   // apuntados
    // --- La condición de parada (fase E, T_PARA_SI) ---------------------------
    // Arma la condición -o la desarma con PS_NADA-. "" si vale; si no, por qué
    std::string para_si(const mcusim::proto::CabParaSi& c,
                        const std::vector<mcusim::proto::PatronParaSi>& pat) {
        using namespace mcusim::proto;
        ps_ = ParaSi{};
        if (c.tipo == PS_NADA) return "";
        if (c.tipo > PS_PATRON) return "el tipo " + std::to_string(c.tipo) + " no existe";
        if (!activa_ || sondas_.empty()) return "no hay captura: primero, T_CAPTURA";
        const std::size_t n = sondas_.size();
        if (c.tipo != PS_PATRON) {
            if (c.sonda >= n)
                return "la sonda " + std::to_string(c.sonda) + " no esta; hay " + std::to_string(n);
            if (c.sentido > PS_AMBOS) return "el sentido " + std::to_string(c.sentido) + " no existe";
            if (!std::isfinite(c.nivel)) return "el nivel no es un numero";
        } else {
            if (pat.empty()) return "un patron sin sondas";
            for (const PatronParaSi& x : pat) {
                if (x.sonda >= n)
                    return "la sonda " + std::to_string(x.sonda) + " no esta; hay " + std::to_string(n);
                if (x.valor > 1) return "en un patron, cada sonda a 0 o a 1";
                if (!sondas_[x.sonda].digital)
                    return "el patron es de digitales, y la sonda " + std::to_string(x.sonda) + " es analogica";
            }
        }
        ps_.c = c;
        ps_.pat = pat;
        ps_.v.assign(n, std::numeric_limits<double>::quiet_NaN());
        ps_.t.assign(n, 0);
        ps_.armado = true;
        const uint64_t ahora = ahora_ps();
        for (std::size_t k = 0; k < n; ++k) {
            ps_.v[k] = valor_ahora(k);
            ps_.t[k] = ahora;
        }
        ps_.cumple = cumple_patron();
        // Un nivel que ya se cumple: ahora
        if (c.tipo == PS_NIVEL && se_cumple_nivel(ps_.v[c.sonda])) dispara(ahora);
        return "";
    }
    // true si estaba armada: la desarma (un T_CAPTURA nuevo)
    bool desarma_para() {
        const bool a = ps_.armado;
        ps_ = ParaSi{};
        return a;
    }
    bool para_armada() const { return ps_.armado; }
    const sc_core::sc_event& ev_para() const { return ev_para_; }
    // ¿Toca parar ya? Entonces dice cuándo se cumplió y desarma
    bool toca_parar(mcusim::proto::Disparado& d) {
        if (!ps_.disparado || ahora_ps() < ps_.t_para) return false;
        d = mcusim::proto::Disparado{ps_.c.id, 0, ps_.t_cond, ahora_ps()};
        ps_.disparado = false;
        ++n_paradas_;
        return true;
    }
    uint64_t paradas() const { return n_paradas_; }

    uint64_t perdidos() const { return n_perdidos_; }     // tirados en huecos
    uint64_t huecos() const { return n_huecos_; }
    uint64_t mensajes() const { return n_mensajes_; }
    uint64_t capturas() const { return n_capturas_; }

private:
    static constexpr uint32_t MARCA = std::numeric_limits<uint32_t>::max();
    struct Reg {
        uint64_t t_ps;
        uint32_t sonda;     // MARCA: un hueco, de t_ps a t2
        uint8_t  clase;
        float    v;
        uint64_t t2;
        float    v_inf, tau_s;   // CC_EXPONENCIAL
    };
    // La última ley mandada de una sonda
    struct LeyMandada { bool hay = false; double t0_ps = 0, v0 = 0, v_inf = 0, tau_s = 1; };
    // La puerta giratoria de una sonda en RECTAS: el último punto mandado
    // (ta, va), el pasillo de pendientes [lo, hi] en V/ps que pasa a menos de
    // la banda de todas las muestras desde entonces, y la última muestra
    struct Puerta {
        bool   ancla = false;
        double ta = 0, va = 0, lo = 0, hi = 0, tl = 0, vl = 0;
        unsigned n = 0;     // muestras desde el ancla
    };
    struct Adaptador : public sonda_nodo_if {
        Adaptador(Captura& c, analog_net_if* n) : c(c), net(n) {}
        void cambia(float v, bool fl) override {
            for (size_t k : sondas) {
                const uint8_t cl = c.clase_nodo(c.sondas_[k], v, fl);
                c.mira_para(k, c.numero(k, cl, v));
                c.apunta(k, cl, v);
            }
        }
        Captura& c;
        analog_net_if* net;
        std::vector<size_t> sondas;
    };

    static uint64_t ahora_ps() {
        return uint64_t(sc_core::sc_time_stamp().value() /
                        sc_core::sc_time(1, sc_core::SC_PS).value());
    }
    static uint8_t clase_nodo(const DefSonda& s, float v, bool fl) {
        using namespace mcusim::proto;
        if (fl) return CC_Z;
        if (!s.digital) return CC_ANALOGICA;
        return double(v) >= s.umbral ? CC_1 : CC_0;
    }
    static uint8_t clase_obs(const DefSonda& s, float v) {
        using namespace mcusim::proto;
        if (!s.digital) return CC_ANALOGICA;
        return double(v) >= s.umbral ? CC_1 : CC_0;
    }
    // El valor de ahora de la sonda k, a la cola sin mirar si ha cambiado. El
    // de partida, y el del final de un hueco: con su ley, si la tiene, y la
    // puerta de una en rectas empieza aquí
    void apunta_actual(size_t k) {
        const DefSonda& s = sondas_[k];
        if (forma_[k] == LEY) {
            ley_[k].hay = false;
            mira_ley(k, true);
            return;
        }
        float v;
        uint8_t cl;
        if (s.net) { v = s.net->voltage(); cl = clase_nodo(s, v, s.net->floating()); }
        else       { v = s.pieza->valor_observable(s.obs); cl = clase_obs(s, v); }
        mete(k, cl, v);
        if (forma_[k] == RECTAS) {
            Puerta& g = puerta_[k];
            g = Puerta{};
            g.ancla = true;
            g.ta = double(ahora_ps());
            g.va = v;
        }
    }

    // --- La ley (fase B2) ---------------------------------------------------
    static double evalua(double t0_ps, double v0, double v_inf, double tau_s, double t_ps) {
        if (tau_s <= 0) return v_inf;
        return v_inf + (v0 - v_inf) * std::exp(-(t_ps - t0_ps) * 1e-12 / tau_s);
    }
    // La ley de la sonda k: si es otra curva que la mandada -a más de su banda
    // en el punto de la nueva, o con otra v_inf o τ-, una EXPONENCIAL en el
    // instante en que empieza. `siempre`: aunque sea la misma
    void mira_ley(size_t k, bool siempre) {
        const DefSonda& s = sondas_[k];
        ExtPartBase::Ley l;
        if (!s.pieza->ley_observable(s.obs, l)) return;
        const double t0 = l.t0_s * 1e12;
        LeyMandada& m = ley_[k];
        const double eps = std::max(s.banda, 1e-9);
        if (!siempre && m.hay && std::fabs(l.v_inf - m.v_inf) <= eps &&
            std::fabs(l.tau_s - m.tau_s) <= 1e-6 * std::max(m.tau_s, 1e-12) &&
            std::fabs(evalua(m.t0_ps, m.v0, m.v_inf, m.tau_s, t0) - l.v0) <= eps)
            return;
        // Donde empieza, sin ir antes de lo ya mandado ni de su registro anterior
        const uint64_t ahora = ahora_ps();
        uint64_t t = t0 < 0 ? 0 : uint64_t(t0 + 0.5);
        t = std::min(std::max({t, t_desde_, t_ult_[k]}), ahora);
        m.hay = true;
        m.t0_ps = double(t);
        m.v0 = evalua(t0, l.v0, l.v_inf, l.tau_s, double(t));
        m.v_inf = l.v_inf;
        m.tau_s = l.tau_s;
        if (en_hueco_) { ++n_perdidos_; return; }
        Reg g{t, uint32_t(k), mcusim::proto::CC_EXPONENCIAL, float(m.v0), 0, float(m.v_inf),
              float(m.tau_s)};
        inserta(g);
    }

    // --- Las rectas (fase B2) -----------------------------------------------
    // Una muestra de la sonda k: ¿cabe en el pasillo? Si no, el tramo se
    // cierra en la anterior y empieza otro desde allí
    void muestra_recta(size_t k, double v) {
        Puerta& g = puerta_[k];
        const double t = double(ahora_ps());
        const double e = sondas_[k].banda;
        if (!g.ancla) { g = Puerta{}; g.ancla = true; g.ta = t; g.va = v; return; }
        if (t <= g.ta) return;
        const double hi = (v + e - g.va) / (t - g.ta), lo = (v - e - g.va) / (t - g.ta);
        if (g.n == 0) { g.hi = hi; g.lo = lo; }
        else {
            const double nhi = std::min(g.hi, hi), nlo = std::max(g.lo, lo);
            if (nlo > nhi) {
                cierra_recta(k);
                // Desde el nuevo ancla, esta muestra es la primera
                const double h2 = (v + e - g.va) / (t - g.ta), l2 = (v - e - g.va) / (t - g.ta);
                g.hi = h2; g.lo = l2; g.n = 1; g.tl = t; g.vl = v;
                return;
            }
            g.hi = nhi; g.lo = nlo;
        }
        ++g.n;
        g.tl = t;
        g.vl = v;
    }
    // El tramo abierto, a la cola: una RECTA hasta la última muestra, por el
    // medio del pasillo; y el ancla, allí
    void cierra_recta(size_t k) {
        Puerta& g = puerta_[k];
        if (!g.ancla || g.n == 0) return;
        const double v = g.va + 0.5 * (g.hi + g.lo) * (g.tl - g.ta);
        const uint64_t t = uint64_t(g.tl);
        g.ta = g.tl;
        g.va = v;
        g.n = 0;
        if (en_hueco_) { ++n_perdidos_; return; }
        if (modo_ == mcusim::proto::CAP_HUECOS && n_reg_ >= max_) {
            en_hueco_ = true;
            hueco_desde_ = t;
            ++n_perdidos_;
            return;
        }
        inserta(Reg{std::max({t, t_desde_, t_ult_[k]}), uint32_t(k), mcusim::proto::CC_RECTA,
                    float(v), 0, 0.f, 0.f});
    }

    // Un registro en su sitio de la cola, por tiempo (los de antes de ahora)
    void inserta(const Reg& g) {
        std::size_t i = cola_.size();
        while (i > 0 && cola_[i - 1].t_ps > g.t_ps) --i;
        cola_.insert(cola_.begin() + std::ptrdiff_t(i), g);
        t_ult_[g.sonda] = std::max(t_ult_[g.sonda], g.t_ps);
        ++n_reg_;
        ++n_registros_;
    }

    void apunta(size_t k, uint8_t clase, float v) {
        using namespace mcusim::proto;
        if (!activa_) return;
        const uint64_t t = ahora_ps();
        // A igual instante, el último: sobre el suyo, si sigue en la cola
        for (std::size_t i = cola_.size(); i > 0 && cola_[i - 1].t_ps == t; --i) {
            Reg& g = cola_[i - 1];
            if (g.sonda != k) continue;
            g.clase = clase;
            g.v = v;
            ult_clase_[k] = clase;
            ult_v_[k] = v;
            return;
        }
        // Lo que no cambia no se apunta
        if (clase == ult_clase_[k] &&
            (clase != CC_ANALOGICA || std::fabs(double(v) - double(ult_v_[k])) <= sondas_[k].banda))
            return;
        if (en_hueco_) { ++n_perdidos_; return; }
        if (modo_ == CAP_HUECOS && n_reg_ >= max_) {
            en_hueco_ = true;
            hueco_desde_ = t;
            ++n_perdidos_;
            return;
        }
        mete(k, clase, v);
    }
    void mete(size_t k, uint8_t clase, float v) {
        const uint64_t t = ahora_ps();
        cola_.push_back(Reg{t, uint32_t(k), clase, v, 0, 0.f, 0.f});
        t_ult_[k] = std::max(t_ult_[k], t);
        ult_clase_[k] = clase;
        ult_v_[k] = v;
        ++n_reg_;
        ++n_registros_;
    }
    void pop() {
        if (cola_.front().sonda != MARCA) --n_reg_;
        cola_.pop_front();
    }
    bool puede_cerrar() const { return n_reg_ <= max_ / 2; }
    // El hueco, a la cola: el marcador y lo de ahora de cada sonda
    void cierra_hueco() {
        const uint64_t t = ahora_ps();
        cola_.push_back(Reg{hueco_desde_, MARCA, 0, 0.f, t, 0.f, 0.f});
        en_hueco_ = false;
        ++n_huecos_;
        for (size_t k = 0; k < sondas_.size(); ++k) apunta_actual(k);
    }

    // --- La condición de parada --------------------------------------------
    struct ParaSi {
        bool armado = false, disparado = false, cumple = false;
        mcusim::proto::CabParaSi c{};
        std::vector<mcusim::proto::PatronParaSi> pat;
        std::vector<double> v;       // el último valor visto de cada sonda, como número
        std::vector<uint64_t> t;     // y cuándo
        uint64_t t_cond = 0, t_para = 0;
    };
    // El valor como número: una digital, 0 o 1; una analógica, el suyo; Z, NaN
    double numero(size_t k, uint8_t clase, double v) const {
        using namespace mcusim::proto;
        if (clase == CC_Z) return std::numeric_limits<double>::quiet_NaN();
        if (sondas_[k].digital) return clase == CC_1 ? 1.0 : 0.0;
        return v;
    }
    // El de ahora de la sonda k: el del nodo, o el del observable -con su
    // ley, si la tiene: la curva de ahora, no el escalón del último paso-
    double valor_ahora(size_t k) const {
        const DefSonda& s = sondas_[k];
        if (s.net) {
            const float v = s.net->voltage();
            return numero(k, clase_nodo(s, v, s.net->floating()), v);
        }
        ExtPartBase::Ley l;
        if (!s.digital && s.pieza->ley_observable(s.obs, l))
            return evalua(l.t0_s * 1e12, l.v0, l.v_inf, l.tau_s, double(ahora_ps()));
        const float v = s.pieza->valor_observable(s.obs);
        return numero(k, clase_obs(s, v), v);
    }
    double nivel_para() const {
        return sondas_[ps_.c.sonda].digital ? 0.5 : double(ps_.c.nivel);
    }
    bool cruza(double a, double b, uint32_t sentido) const {
        using namespace mcusim::proto;
        if (std::isnan(a) || std::isnan(b)) return false;
        const double n = nivel_para();
        const bool sube = a < n && b >= n, baja = a > n && b <= n;
        return sentido == PS_SUBE ? sube : sentido == PS_BAJA ? baja : (sube || baja);
    }
    bool se_cumple_nivel(double v) const {
        if (std::isnan(v)) return false;
        return ps_.c.sentido == mcusim::proto::PS_BAJA ? v <= nivel_para() : v >= nivel_para();
    }
    bool cumple_patron() const {
        if (ps_.c.tipo != mcusim::proto::PS_PATRON) return false;
        for (const auto& x : ps_.pat) {
            const double v = ps_.v[x.sonda];
            if (std::isnan(v) || (v >= 0.5 ? 1u : 0u) != x.valor) return false;
        }
        return true;
    }
    // El instante del cruce de `nivel` entre (ta, va) y ahora (vb): un nodo
    // cambia a saltos, ahora; un observable con ley, el de su exponencial; sin
    // ella, en recta entre las dos muestras
    uint64_t instante_cruce(size_t k, uint64_t ta, double va, double vb) const {
        const uint64_t t = ahora_ps();
        const DefSonda& s = sondas_[k];
        if (s.net || s.digital || t <= ta) return t;
        const double n = nivel_para();
        ExtPartBase::Ley l;
        double tx = -1;
        if (s.pieza->ley_observable(s.obs, l) && l.tau_s > 0 && l.v0 != l.v_inf) {
            const double r = (n - l.v_inf) / (l.v0 - l.v_inf);
            if (r > 0 && r <= 1) tx = l.t0_s * 1e12 - l.tau_s * 1e12 * std::log(r);
        }
        if (tx < 0 && vb != va) tx = double(ta) + (n - va) / (vb - va) * double(t - ta);
        if (tx < double(ta)) tx = double(ta);
        if (tx > double(t)) tx = double(t);
        return uint64_t(std::ceil(tx));
    }
    // Un valor nuevo de la sonda k, ahora
    void mira_para(size_t k, double v) {
        using namespace mcusim::proto;
        if (!ps_.armado || k >= ps_.v.size()) return;
        const double va = ps_.v[k];
        const uint64_t ta = ps_.t[k];
        ps_.v[k] = v;
        ps_.t[k] = ahora_ps();
        switch (ps_.c.tipo) {
        case PS_FLANCO:
            if (k == ps_.c.sonda && cruza(va, v, ps_.c.sentido)) dispara(instante_cruce(k, ta, va, v));
            break;
        case PS_NIVEL:
            if (k == ps_.c.sonda && se_cumple_nivel(v))
                dispara(cruza(va, v, ps_.c.sentido == PS_BAJA ? PS_BAJA : PS_SUBE)
                            ? instante_cruce(k, ta, va, v) : ahora_ps());
            break;
        case PS_PATRON: {
            const bool c = cumple_patron();
            if (c && !ps_.cumple) dispara(ahora_ps());
            ps_.cumple = c;
            break;
        }
        }
    }
    // Se cumplió en `tc`: la pausa, su retardo después (o ahora, si ya pasó)
    void dispara(uint64_t tc) {
        const uint64_t ahora = ahora_ps();
        ps_.armado = false;
        ps_.disparado = true;
        ps_.t_cond = tc;
        ps_.t_para = std::max(tc + ps_.c.retardo_ps, ahora);
        ev_para_.cancel();
        ev_para_.notify(sc_core::sc_time(double(ps_.t_para - ahora), sc_core::SC_PS));
    }

    void quita_sondas() {
        for (auto& a : adaptadores_) a->net->quita_sonda(a.get());
        adaptadores_.clear();
    }

    // Las de observable, cada periodo
    void muestrea() {
        for (;;) {
            bool hay = false;
            for (const DefSonda& s : sondas_) hay = hay || s.pieza;
            if (!activa_ || !hay) { wait(ev_); continue; }
            wait(sc_core::sc_time(periodo_ns_, sc_core::SC_NS), ev_);
            for (size_t k = 0; k < sondas_.size() && activa_; ++k) {
                const DefSonda& s = sondas_[k];
                if (!s.pieza) continue;
                if (ps_.armado) mira_para(k, valor_ahora(k));
                if (forma_[k] == LEY) { mira_ley(k, false); continue; }
                const float v = s.pieza->valor_observable(s.obs);
                if (forma_[k] == RECTAS) {
                    if (!en_hueco_) muestra_recta(k, v);
                    continue;
                }
                apunta(k, clase_obs(s, v), v);
            }
        }
    }

    const NodeMap*  nodos_ = nullptr;
    const Netlist*  placa_ = nullptr;
    std::vector<DefSonda> sondas_;
    std::vector<std::unique_ptr<Adaptador>> adaptadores_;
    std::deque<Reg> cola_;
    std::size_t     n_reg_ = 0;
    std::vector<uint64_t> t_ult_;          // el instante del último registro de cada sonda
    std::vector<LeyMandada> ley_;
    std::vector<Puerta> puerta_;
    std::vector<Forma> forma_;
    std::vector<uint8_t>  ult_clase_;
    std::vector<float>    ult_v_;
    bool            activa_ = false, en_hueco_ = false;
    uint32_t        id_ = 0, modo_ = mcusim::proto::CAP_HUECOS, max_ = MAX_OMISION;
    double          periodo_ns_ = PERIODO_OMISION_NS;
    uint64_t        t_desde_ = 0, hueco_desde_ = 0;
    uint64_t        n_registros_ = 0, n_perdidos_ = 0, n_huecos_ = 0, n_mensajes_ = 0,
                    n_capturas_ = 0;
    sc_core::sc_event ev_;
    ParaSi          ps_;
    uint64_t        n_paradas_ = 0;
    sc_core::sc_event ev_para_;
};

} // namespace stm32
#endif // STM32_PARTS_CAPTURA_H
