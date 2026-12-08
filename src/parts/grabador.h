// =============================================================================
// grabador.h — Las SONDAS y su grabación en un fichero de ondas VCD
//
// (Fase A del analizador lógico y osciloscopio, doc/analisis_analizador_logico.md
// §7.)
//
// La ventana ve la simulación a instantáneas; esto ve CADA CAMBIO de unas pocas
// señales elegidas, con su instante exacto, y lo escribe en un VCD que abre
// cualquier visor de ondas (GTKWave, Surfer, PulseView):
//
//   ./build/mcu-sim placa.xml 20 --vcd ondas.vcd --sonda PD12 --sonda C1.tension
//
// Dos clases de sonda:
//
//   DE NODO        un nodo eléctrico por su nombre (`PD12`, `N/u0.PA5`, `S/J5.3`,
//                  `vcc`). Se engancha al nodo (`analog_net_if::pon_sonda`): el
//                  nodo la llama en CADA cambio, desde su `update()`, sin que nadie
//                  muestree. Digital por omisión -1 por encima del umbral, 0 por
//                  debajo, z flotando-, o analógica, con la tensión.
//   DE OBSERVABLE  lo que deja ver una pieza (`LD1.encendido`, `C1.tension`): se
//                  calcula al leerlo, así que se MUESTREA cada `periodo` (1 µs por
//                  omisión) y se apunta solo si cambia. Digital si su escala es de
//                  0 a 1; si no, analógica.
//
// Cómo se escribe una sonda: `REF[:tipo[:umbral|banda]]`, con tipo `digital`
// o `analogica`; el tercer campo es el umbral en voltios de una digital (1,65 V
// por omisión; 0,5 en un observable) o la BANDA MUERTA de una analógica: lo que
// se mueve menos desde el último valor escrito no se escribe (0 por omisión:
// todo). El REF se busca primero como nodo y luego como `pieza.observable`. La
// misma sintaxis la usa la ventana en T_CAPTURA (captura.h).
//
// El VCD lleva la escala de tiempo de SystemC (1 ps), cada sonda en su ámbito
// -`N/u0.PA5` es N > u0 > PA5-, los valores iniciales en `$dumpvars` y, a cada
// instante, solo lo que ha cambiado: los cambios de un mismo instante (los
// deltas) se juntan y vale el último. Sin fecha en la cabecera: dos ejecuciones
// iguales dan el mismo fichero.
//
// SOLO LEE: sin sondas, el nodo hace una comprobación más y nada más, así que
// ningún invariante se mueve.
// =============================================================================
#ifndef STM32_PARTS_GRABADOR_H
#define STM32_PARTS_GRABADOR_H

#include <systemc>
#include <algorithm>
#include <cmath>
#include <cstdio>
#include <map>
#include <memory>
#include <string>
#include <vector>

#include "../common/analog_net.h"
#include "netlist.h"

namespace stm32 {

// Lo que es una sonda, se grabe en un VCD (Grabador) o vaya a la ventana
// (Captura, parts/captura.h)
struct DefSonda {
    std::string    ref;              // como la escribió quien la pidió
    std::string    que;              // "nodo X" u "observable encendido de LD1"
    bool           digital = true;
    double         umbral = 1.65;    // digital: el umbral
    double         banda = 0.0;      // analógica: lo que se mueve menos, no cuenta
    analog_net_if* net = nullptr;    // de nodo
    ExtPartBase*   pieza = nullptr;  // de observable
    unsigned       obs = 0;
    std::string    unidad;
    float          min = 0.f, max = 0.f;   // la escala del observable
};

// `REF[:digital|analogica[:umbral|banda]]`, resuelta contra los nodos y las
// piezas de la placa. `como` es cómo se llama donde se escribió ("--sonda",
// "T_CAPTURA"), para los errores. Devuelve el problema, o "".
inline std::string resuelve_sonda(const std::string& espec, const NodeMap& nodos,
                                  const Netlist& placa, DefSonda& s,
                                  const std::string& como = "--sonda") {
    std::vector<std::string> partes;
    {
        std::string t;
        for (char c : espec) {
            if (c == ':') { partes.push_back(t); t.clear(); }
            else t.push_back(c);
        }
        partes.push_back(t);
    }
    if (partes.size() > 3 || partes[0].empty())
        return como + " '" + espec + "': se escribe REF[:digital|analogica[:umbral]], como en "
               "PA5 o PA5:digital:2.5";
    s = DefSonda();
    s.ref = partes[0];
    // Primero, un nodo
    const Nodo* n = nodos.busca(s.ref);
    if (!n) n = nodos.busca(placa.canonico(s.ref));
    if (n && n->net) {
        s.net = n->net;
        s.que = "nodo " + n->nombre;
        s.digital = true;
        s.umbral = 1.65;
    } else {
        const size_t pto = s.ref.rfind('.');
        ExtPartBase* p = pto == std::string::npos ? nullptr : placa.pieza(s.ref.substr(0, pto));
        if (!p) {
            // En un sistema, sin su placa delante: los que acaban igual
            std::string pista;
            unsigned k = 0;
            nodos.recorre([&](const Nodo& x) {
                const std::string& m = x.nombre;
                const bool acaba = m.size() > s.ref.size() &&
                                   m.compare(m.size() - s.ref.size(), s.ref.size(), s.ref) == 0 &&
                                   (m[m.size() - s.ref.size() - 1] == '/' ||
                                    m[m.size() - s.ref.size() - 1] == '.');
                if (acaba && k++ < 3) pista += (pista.empty() ? "" : ", ") + m;
            });
            return como + " " + s.ref + ": no es un nodo de la placa, ni el observable de una "
                   "pieza (se escribe PIEZA.OBSERVABLE, como LD1.encendido)" +
                   (pista.empty() ? std::string() : ". ¿Querias decir " + pista + "?");
        }
        const std::string nom = s.ref.substr(pto + 1);
        bool ok = false;
        std::string hay;
        for (unsigned i = 0; i < p->n_observables(); ++i) {
            const Observable o = p->observable(i);
            hay += (hay.empty() ? "" : ", ") + std::string(o.nombre);
            if (nom == o.nombre) {
                ok = true;
                s.pieza = p;
                s.obs = i;
                s.unidad = o.unidad ? o.unidad : "";
                s.digital = o.min == 0.f && o.max == 1.f;
                s.umbral = 0.5;
                s.min = o.min;
                s.max = o.max;
            }
        }
        if (!ok)
            return como + " " + s.ref + ": la pieza " + s.ref.substr(0, pto) + " no deja ver '" +
                   nom + "'. Deja ver: " + (hay.empty() ? std::string("nada") : hay);
        s.que = "observable " + nom + " de " + s.ref.substr(0, pto);
    }
    if (partes.size() >= 2) {
        if (partes[1] == "digital") s.digital = true;
        else if (partes[1] == "analogica" || partes[1] == "analógica") s.digital = false;
        else return como + " " + espec + ": el tipo es digital o analogica, no '" + partes[1] + "'";
    }
    if (partes.size() == 3) {
        char* fin = nullptr;
        const double u = std::strtod(partes[2].c_str(), &fin);
        if (partes[2].empty() || !fin || *fin || !std::isfinite(u))
            return como + " " + espec + (s.digital ? ": el umbral es un numero, en voltios"
                                                   : ": la banda muerta es un numero, en las "
                                                     "unidades de la sonda");
        if (s.digital) s.umbral = u;
        else if (u < 0) return como + " " + espec + ": la banda muerta no puede ser negativa";
        else s.banda = u;
    }
    return std::string();
}

// Lo que se dice de una sonda: «PA5: nodo PA5, digital, umbral 1.65 V»
inline std::string describe_sonda(const DefSonda& s) {
    char b[96];
    if (s.digital) std::snprintf(b, sizeof b, "digital, umbral %g%s", s.umbral, s.net ? " V" : "");
    else {
        const std::string u = s.net ? "V" : s.unidad;
        char m[48] = "";
        if (s.banda > 0) std::snprintf(m, sizeof m, ", banda muerta %g", s.banda);
        std::snprintf(b, sizeof b, "analogica%s%s", u.empty() ? "" : (", en " + u).c_str(), m);
    }
    return s.ref + ": " + s.que + ", " + b;
}

class Grabador : public sc_core::sc_module {
public:
    struct Sonda : DefSonda {
        std::string    id_vcd;           // el identificador corto del VCD
        std::string    ultimo;           // el último valor escrito
        double         ultimo_v = 0.0;   // y su número, para la banda muerta
        bool           hay_v = false;
    };

    SC_HAS_PROCESS(Grabador);
    explicit Grabador(sc_core::sc_module_name nm) : sc_core::sc_module(nm) {
        SC_THREAD(muestrea);
    }
    ~Grabador() override { cierra(); }

    // Una sonda de la línea de órdenes, resuelta contra los nodos y las piezas
    // de la placa. Devuelve el problema, o "".
    std::string anade(const std::string& espec, const NodeMap& nodos, const Netlist& placa) {
        Sonda s;
        const std::string e = resuelve_sonda(espec, nodos, placa, s);
        if (!e.empty()) return e;
        for (const Sonda& o : sondas_)
            if (o.ref == s.ref && o.digital == s.digital)
                return "--sonda " + s.ref + ": esta dos veces";
        sondas_.push_back(s);
        return std::string();
    }

    const std::vector<Sonda>& sondas() const { return sondas_; }
    void periodo(double ns) { periodo_ns_ = ns; }
    double periodo_ns() const { return periodo_ns_; }

    // Lo que se dice al montar la placa: una línea por sonda
    std::string describe(const Sonda& s) const {
        std::string r = describe_sonda(s);
        if (s.pieza) {
            char m[48];
            std::snprintf(m, sizeof m, ", muestreado cada %g ns", periodo_ns_);
            r += m;
        }
        return r;
    }

    // Abre el VCD y escribe la cabecera. Antes de sc_start(): después ya no
    // se pueden enganchar las sondas
    std::string abre(const std::string& ruta, const std::string& placa) {
        f_ = std::fopen(ruta.c_str(), "w");
        if (!f_) return "--vcd " + ruta + ": no se puede escribir";
        std::setvbuf(f_, nullptr, _IOFBF, 1 << 20);
        ruta_ = ruta;
        std::string ts = sc_core::sc_get_time_resolution().to_string();   // "1 ps"
        ts.erase(std::remove(ts.begin(), ts.end(), ' '), ts.end());
        std::fprintf(f_, "$comment\n  mcu-sim: las sondas de %s\n", placa.c_str());
        for (const Sonda& s : sondas_) std::fprintf(f_, "  %s\n", describe(s).c_str());
        std::fprintf(f_, "$end\n$version mcu-sim $end\n$timescale %s $end\n", ts.c_str());
        // Los ámbitos: cada sonda partida por '/' y '.', y la última parte es
        // su nombre. Se escriben en árbol, cada ámbito una vez
        Ambito raiz;
        for (size_t k = 0; k < sondas_.size(); ++k) {
            Sonda& s = sondas_[k];
            s.id_vcd = id_vcd(k);
            std::vector<std::string> trozos = trocea(s.ref);
            std::string hoja = trozos.back();
            trozos.pop_back();
            // Una sonda pedida a la vez digital y analógica: la analógica, con _v
            for (const Sonda& o : sondas_)
                if (&o != &s && o.ref == s.ref && !s.digital) { hoja += "_v"; break; }
            Ambito* a = &raiz;
            for (const std::string& t : trozos) {
                auto it = a->hijos.find(t);
                if (it == a->hijos.end()) {
                    a->orden.push_back(t);
                    it = a->hijos.emplace(t, std::unique_ptr<Ambito>(new Ambito())).first;
                }
                a = it->second.get();
            }
            a->vars.emplace_back(hoja, k);
        }
        std::fprintf(f_, "$scope module %s $end\n", limpia(placa.empty() ? "placa" : placa).c_str());
        escribe_ambito(raiz);
        std::fprintf(f_, "$upscope $end\n$enddefinitions $end\n");
        for (size_t k = 0; k < sondas_.size(); ++k)
            if (sondas_[k].net) {
                adaptadores_.emplace_back(new Adaptador(*this, sondas_[k].net));
                for (size_t j = 0; j < sondas_.size(); ++j)
                    if (sondas_[j].net == sondas_[k].net) adaptadores_.back()->sondas.push_back(j);
                // Un nodo, un adaptador: si ya lo tenía, este sobra
                bool repetido = false;
                for (size_t a = 0; a + 1 < adaptadores_.size(); ++a)
                    if (adaptadores_[a]->net == sondas_[k].net) repetido = true;
                if (repetido) adaptadores_.pop_back();
                else sondas_[k].net->pon_sonda(adaptadores_.back().get());
            }
        return std::string();
    }
    bool abierto() const { return f_ != nullptr; }
    const std::string& ruta() const { return ruta_; }
    unsigned long long cambios() const { return n_cambios_; }

    // Al acabar: lo pendiente, el instante final y cerrar
    void cierra() {
        if (!f_) return;
        vuelca();
        // El instante final, si no es ya el del último cambio escrito
        const unsigned long long t = sc_core::sc_time_stamp().value();
        if (!iniciado_ || t != t_escrito_) std::fprintf(f_, "#%llu\n", t);
        std::fclose(f_);
        f_ = nullptr;
        for (auto& a : adaptadores_) a->net->quita_sonda(a.get());
    }

private:
    struct Ambito {
        std::vector<std::string> orden;
        std::map<std::string, std::unique_ptr<Ambito>> hijos;
        std::vector<std::pair<std::string, size_t>> vars;
    };
    struct Adaptador : public sonda_nodo_if {
        Adaptador(Grabador& g, analog_net_if* n) : g(g), net(n) {}
        void cambia(float v, bool fl) override {
            for (size_t k : sondas)
                if (fl || !g.dentro_de_banda(g.sondas_[k], v))
                    g.apunta(k, g.valor_nodo(g.sondas_[k], v, fl));
        }
        Grabador& g;
        analog_net_if* net;
        std::vector<size_t> sondas;
    };

    static std::vector<std::string> trocea(const std::string& r) {
        std::vector<std::string> v;
        std::string t;
        for (char c : r) {
            if (c == '/' || c == '.') { if (!t.empty()) v.push_back(t); t.clear(); }
            else t.push_back(c);
        }
        v.push_back(t.empty() ? std::string("_") : t);
        return v;
    }
    static std::string limpia(const std::string& s) {
        std::string r;
        for (char c : s) r.push_back((c <= ' ' || c > '~') ? '_' : c);
        return r.empty() ? std::string("_") : r;
    }
    // Del 0 en adelante: !, ", #... y luego de dos caracteres
    static std::string id_vcd(size_t k) {
        std::string r;
        do {
            r.push_back(char(33 + k % 94));
            k /= 94;
        } while (k);
        return r;
    }
    void escribe_ambito(const Ambito& a) {
        for (const auto& v : a.vars) {
            const Sonda& s = sondas_[v.second];
            if (s.digital) std::fprintf(f_, "$var wire 1 %s %s $end\n", s.id_vcd.c_str(), limpia(v.first).c_str());
            else           std::fprintf(f_, "$var real 64 %s %s $end\n", s.id_vcd.c_str(), limpia(v.first).c_str());
        }
        for (const std::string& n : a.orden) {
            std::fprintf(f_, "$scope module %s $end\n", limpia(n).c_str());
            escribe_ambito(*a.hijos.at(n));
            std::fprintf(f_, "$upscope $end\n");
        }
    }

    // Una analógica con banda muerta: lo que se mueve menos que ella desde lo
    // último que contó no cuenta. Si cuenta, pasa a ser lo último
    bool dentro_de_banda(Sonda& s, double v) {
        if (s.digital || s.banda <= 0) return false;
        if (s.hay_v && std::fabs(v - s.ultimo_v) < s.banda) return true;
        s.ultimo_v = v;
        s.hay_v = true;
        return false;
    }
    std::string valor_nodo(const Sonda& s, float v, bool fl) const {
        if (s.digital) return fl ? "z" : (double(v) >= s.umbral ? "1" : "0");
        return real(v);
    }
    std::string valor_obs(const Sonda& s) const {
        const float v = s.pieza->valor_observable(s.obs);
        if (s.digital) return double(v) >= s.umbral ? "1" : "0";
        return real(v);
    }
    static std::string real(double v) {
        char b[40];
        std::snprintf(b, sizeof b, "r%.9g", v);
        return b;
    }

    // Un cambio de la sonda k, ahora. Se juntan los de un mismo instante y vale
    // el último; al pasar el tiempo se escriben los que difieren de lo escrito
    void apunta(size_t k, const std::string& v) {
        if (!f_) return;
        const unsigned long long t = sc_core::sc_time_stamp().value();
        if (t != t_pend_) vuelca();
        t_pend_ = t;
        pend_[k] = v;
    }
    void vuelca() {
        if (!f_) return;
        if (!iniciado_) {
            // Los iniciales, con lo que haya cambiado en el instante 0
            std::fprintf(f_, "#0\n$dumpvars\n");
            for (size_t k = 0; k < sondas_.size(); ++k) {
                Sonda& s = sondas_[k];
                const auto it = pend_.find(k);
                if (it != pend_.end()) s.ultimo = it->second;
                escribe(s);
            }
            std::fprintf(f_, "$end\n");
            iniciado_ = true;
            pend_.clear();
            return;
        }
        bool cab = false;
        for (const auto& kv : pend_) {
            Sonda& s = sondas_[kv.first];
            if (kv.second == s.ultimo) continue;
            if (!cab) { std::fprintf(f_, "#%llu\n", t_pend_); cab = true; t_escrito_ = t_pend_; }
            s.ultimo = kv.second;
            escribe(s);
            ++n_cambios_;
        }
        pend_.clear();
    }
    void escribe(const Sonda& s) {
        if (s.ultimo.empty()) return;
        if (s.digital) std::fprintf(f_, "%s%s\n", s.ultimo.c_str(), s.id_vcd.c_str());
        else           std::fprintf(f_, "%s %s\n", s.ultimo.c_str(), s.id_vcd.c_str());
    }

    // Antes del primer instante: los valores iniciales de todas
    void start_of_simulation() override {
        if (!f_) return;
        t_pend_ = 0;
        for (size_t k = 0; k < sondas_.size(); ++k) {
            const Sonda& s = sondas_[k];
            pend_[k] = s.net ? valor_nodo(s, s.net->voltage(), s.net->floating()) : valor_obs(s);
        }
    }
    // Los observables, cada periodo
    void muestrea() {
        bool hay = false;
        for (const Sonda& s : sondas_) hay = hay || s.pieza;
        if (!f_ || !hay) return;
        const sc_core::sc_time p(periodo_ns_, sc_core::SC_NS);
        for (;;) {
            wait(p);
            for (size_t k = 0; k < sondas_.size(); ++k)
                if (sondas_[k].pieza &&
                    !dentro_de_banda(sondas_[k], sondas_[k].pieza->valor_observable(sondas_[k].obs)))
                    apunta(k, valor_obs(sondas_[k]));
        }
    }

    std::vector<Sonda> sondas_;
    std::vector<std::unique_ptr<Adaptador>> adaptadores_;
    std::map<size_t, std::string> pend_;
    unsigned long long t_pend_ = 0;
    unsigned long long t_escrito_ = 0;   // el último #instante escrito
    unsigned long long n_cambios_ = 0;
    bool iniciado_ = false;
    double periodo_ns_ = 1000.0;
    std::FILE* f_ = nullptr;
    std::string ruta_;
};

} // namespace stm32
#endif // STM32_PARTS_GRABADOR_H
