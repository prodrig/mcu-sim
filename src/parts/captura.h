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
// SOLO LEE, como el grabador: sin T_CAPTURA no engancha nada y su proceso
// espera un evento que nadie notifica, así que ningún invariante se mueve.
// =============================================================================
#ifndef STM32_PARTS_CAPTURA_H
#define STM32_PARTS_CAPTURA_H

#include <systemc>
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
        base_ = 0;
        n_reg_ = 0;
        en_hueco_ = false;
        sondas_ = nuevas;
        id_ = id;
        modo_ = modo;
        max_ = max_cambios ? max_cambios : MAX_OMISION;
        periodo_ns_ = periodo_ns ? double(periodo_ns) : PERIODO_OMISION_NS;
        activa_ = !sondas_.empty();
        const std::size_t n = sondas_.size();
        idx_ult_.assign(n, NINGUNO);
        ult_clase_.assign(n, 0xFF);
        ult_v_.assign(n, 0.f);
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
    bool        hay_algo() const { return !cola_.empty() || (en_hueco_ && puede_cerrar()); }

    // Lo que hay en la cola, en cuerpos de T_CAMBIOS, hasta `max_bytes` (más
    // lo que se pase el último registro). Lo que no cabe se queda en la cola
    std::vector<std::string> saca(std::size_t max_bytes) {
        using namespace mcusim::proto;
        std::vector<std::string> r;
        if (en_hueco_ && puede_cerrar()) cierra_hueco();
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
                pon_cambio(regs, t, Cambio{std::max(g.t_ps, c.t_desde_ps), g.sonda, g.clase, g.v});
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
        base_ = 0;
        n_reg_ = 0;
        en_hueco_ = false;
        sondas_.clear();
        activa_ = false;
    }

    // Para las pruebas y para quien quiera saberlo
    uint64_t registros() const { return n_registros_; }   // apuntados
    uint64_t perdidos() const { return n_perdidos_; }     // tirados en huecos
    uint64_t huecos() const { return n_huecos_; }
    uint64_t mensajes() const { return n_mensajes_; }
    uint64_t capturas() const { return n_capturas_; }

private:
    static constexpr uint32_t MARCA = std::numeric_limits<uint32_t>::max();
    static constexpr uint64_t NINGUNO = std::numeric_limits<uint64_t>::max();
    struct Reg {
        uint64_t t_ps;
        uint32_t sonda;     // MARCA: un hueco, de t_ps a t2
        uint8_t  clase;
        float    v;
        uint64_t t2;
    };
    struct Adaptador : public sonda_nodo_if {
        Adaptador(Captura& c, analog_net_if* n) : c(c), net(n) {}
        void cambia(float v, bool fl) override {
            for (size_t k : sondas) c.apunta(k, c.clase_nodo(c.sondas_[k], v, fl), v);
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
    // El valor de ahora de la sonda k, a la cola sin mirar si ha cambiado
    void apunta_actual(size_t k) {
        const DefSonda& s = sondas_[k];
        float v;
        uint8_t cl;
        if (s.net) { v = s.net->voltage(); cl = clase_nodo(s, v, s.net->floating()); }
        else       { v = s.pieza->valor_observable(s.obs); cl = clase_obs(s, v); }
        mete(k, cl, v);
    }

    void apunta(size_t k, uint8_t clase, float v) {
        using namespace mcusim::proto;
        if (!activa_) return;
        const uint64_t t = ahora_ps();
        // A igual instante, el último: sobre el suyo, si sigue en la cola
        const uint64_t i = idx_ult_[k];
        if (i != NINGUNO && i >= base_ && cola_[std::size_t(i - base_)].t_ps == t) {
            Reg& g = cola_[std::size_t(i - base_)];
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
        cola_.push_back(Reg{ahora_ps(), uint32_t(k), clase, v, 0});
        idx_ult_[k] = base_ + cola_.size() - 1;
        ult_clase_[k] = clase;
        ult_v_[k] = v;
        ++n_reg_;
        ++n_registros_;
    }
    void pop() {
        if (cola_.front().sonda != MARCA) --n_reg_;
        cola_.pop_front();
        ++base_;
    }
    bool puede_cerrar() const { return n_reg_ <= max_ / 2; }
    // El hueco, a la cola: el marcador y lo de ahora de cada sonda
    void cierra_hueco() {
        const uint64_t t = ahora_ps();
        cola_.push_back(Reg{hueco_desde_, MARCA, 0, 0.f, t});
        en_hueco_ = false;
        ++n_huecos_;
        for (size_t k = 0; k < sondas_.size(); ++k) apunta_actual(k);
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
                const float v = s.pieza->valor_observable(s.obs);
                apunta(k, clase_obs(s, v), v);
            }
        }
    }

    const NodeMap*  nodos_ = nullptr;
    const Netlist*  placa_ = nullptr;
    std::vector<DefSonda> sondas_;
    std::vector<std::unique_ptr<Adaptador>> adaptadores_;
    std::deque<Reg> cola_;
    uint64_t        base_ = 0;             // registros sacados desde el principio
    std::size_t     n_reg_ = 0;
    std::vector<uint64_t> idx_ult_;
    std::vector<uint8_t>  ult_clase_;
    std::vector<float>    ult_v_;
    bool            activa_ = false, en_hueco_ = false;
    uint32_t        id_ = 0, modo_ = mcusim::proto::CAP_HUECOS, max_ = MAX_OMISION;
    double          periodo_ns_ = PERIODO_OMISION_NS;
    uint64_t        t_desde_ = 0, hueco_desde_ = 0;
    uint64_t        n_registros_ = 0, n_perdidos_ = 0, n_huecos_ = 0, n_mensajes_ = 0,
                    n_capturas_ = 0;
    sc_core::sc_event ev_;
};

} // namespace stm32
#endif // STM32_PARTS_CAPTURA_H
