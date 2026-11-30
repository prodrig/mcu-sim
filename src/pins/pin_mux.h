// =============================================================================
// pin_mux.h — Multiplexor de funciones alternativas y ruta analógica
//
// Contiene los pads de los 9 puertos GPIO (A..I, 16 pines cada uno; bonded
// según el pinout LQFP100 [IR, §2.1]) y encamina:
//   * GPIO  -> pad          : configuración (MODER/OTYPER/OSPEEDR/PUPDR) y, en
//     modo GPIO de salida, el dato del ODR;
//   * AF    <-> pad         : por REGISTRO en elaboración (connect_af). Cuando
//     el pin está en modo AF y AFRL/AFRH selecciona esa función, el periférico
//     gobierna out/oe y recibe la entrada; en cualquier otro caso recibe su
//     valor de reposo [IR, §3.3.3];
//   * ruta analógica        : ADC/DAC/HSE/LSE reciben el AnalogNet del pin.
//
// Reglas de escritura (SystemC solo admite un escritor por sc_signal):
//   * cada pad tiene UN proceso de salida, que elige entre GPIO y AF;
//   * cada señal de entrada de periférico tiene UN proceso, compartido por
//     todos los pines que puedan encaminarla.
// [plan P5/P7; IR, §3, §15.4]
// =============================================================================
#ifndef STM32_PINS_PIN_MUX_H
#define STM32_PINS_PIN_MUX_H

// `sc_spawn()` (procesos dinámicos) NO forma parte de la API que `<systemc>`
// expone por omisión: hay que pedirla con esta macro ANTES de incluirlo, y por
// eso el Makefile la pasa en la línea de órdenes. La alternativa —incluir
// <sysc/kernel/sc_spawn.h> a mano— funcionaba, pero es meter mano en la
// distribución interna de cabeceras de SystemC, que es justo lo que cambia de
// una versión mayor a la siguiente. Si esto falla, falta -DSC_INCLUDE_DYNAMIC_PROCESSES.
#ifndef SC_INCLUDE_DYNAMIC_PROCESSES
#  error "compila con -DSC_INCLUDE_DYNAMIC_PROCESSES: pin_mux.h usa sc_spawn()"
#endif
#include <systemc>
#include <array>
#include <cstdio>
#include <cstdlib>
#include <map>
#include <string>
#include <vector>
#include "../common/analog_net.h"
#include "../common/nombres_nodo.h"
#include "af_types.h"
#include "encapsulado.h"   // N_PINES_PUERTO_MAX (E0.5)
#include "pad.h"
#include "encapsulado.h"
#include "nomenclatura.h"

namespace stm32 {

constexpr unsigned N_GPIO_PORTS = 9;   // A..I (el silicio; el encapsulado decide cuanto se ve)
constexpr unsigned N_PORT_PINS  = 16;

// ---------------------------------------------------------------------------
// EL CABLEADO: qué pads NO crean su propio nodo.
//
// Por omisión cada pad crea su `AnalogNet` y lo ata a su `sc_port`. Eso vale
// mientras el pad sea el único dueño del punto eléctrico, que es el caso de
// casi todo: un LED, un pulsador o un cristal se cuelgan del nodo del pad y ya
// está. Deja de valer en cuanto DOS pads son el mismo punto —un puente de placa
// entre dos pines, o el mismo hilo compartido por dos MCUs—, porque entonces el
// nodo no pertenece a ninguno de los dos: pertenece al circuito.
//
// Y no se puede arreglar después. `Pad::net` es un `sc_port` y un `sc_port` no
// se reata, así que la elección tiene que estar tomada CUANDO SE CONSTRUYE el
// MCU. De ahí este objeto: la placa lo rellena leyendo su fichero —leer no
// construye, que es lo que lo hace posible— y se lo pasa al constructor.
//
// Un `Cableado` vacío deja el modelo exactamente como estaba: el bucle del
// constructor no encuentra nada y cada pad crea su nodo. El coste para una
// placa sin puentes es cero.
// [doc/multi_mcu.md, §4.3 y §4.5]
// ---------------------------------------------------------------------------
//
// Y LO MISMO PARA LOS PADS DE ALIMENTACIÓN Y ARRANQUE -VDD, VSS, NRST,
// BOOT0...-, que son de `PowerPads` y no del mux: `une_alim("NRST", n)` hace
// que el NRST del chip sea el nodo `n` de la placa, compartido con el de otro
// chip o con un pin de conector. Es lo que permite que un reset de placa
// resetee los dos chips, o que dos placas compartan masa.
class Cableado {
public:
    void une(unsigned port, unsigned pin, analog_net_if& n) {
        m_[clave(port, pin)] = &n;
    }
    analog_net_if* busca(unsigned port, unsigned pin) const {
        const auto it = m_.find(clave(port, pin));
        return it == m_.end() ? nullptr : it->second;
    }
    // `nombre` es el del pad tal y como lo registra el chip: "VDD", "NRST"...
    void une_alim(const std::string& nombre, analog_net_if& n) { alim_[nombre] = &n; }
    analog_net_if* busca_alim(const std::string& nombre) const {
        const auto it = alim_.find(nombre);
        return it == alim_.end() ? nullptr : it->second;
    }
    bool     vacio() const { return m_.empty() && alim_.empty(); }
    unsigned size()  const { return unsigned(m_.size() + alim_.size()); }

private:
    // La clave del mapa, no el índice de ningún vector: por eso puede dejar
    // sitio para los 32 pines por puerto de un Encapsulado (E0.5) sin que
    // cambie nada en un STM32, cuyos pines siguen siendo 0..15.
    static unsigned clave(unsigned p, unsigned i) { return p * N_PINES_PUERTO_MAX + i; }
    std::map<unsigned, analog_net_if*> m_;
    std::map<std::string, analog_net_if*> alim_;
};

// -----------------------------------------------------------------------------
// El nombre de un pad, en las tres formas que usan los fabricantes.
//
//   PD12      letra de puerto, sin punto      (STM32, y la forma CANONICA aqui)
//   PD.12     letra de puerto, con punto      (muchos esquematicos)
//   P3.12     numero de puerto, con punto     (LPC, MSP430, 8051...)
//   P312      numero de puerto, sin punto     (la misma, escrita deprisa)
//
// y cualquiera de ellas con el prefijo del MCU delante: `u0.PD12`, `u0.P3.12`.
//
// EL PUNTO ESTA SOBRECARGADO, y ese es todo el problema: en `u0.PD12` separa el
// chip del pad, y en `P3.12` separa el puerto del pin. Se distinguen mirando lo
// que hay DESPUES del ultimo punto: si son solo digitos, ese punto es el del
// pin -y lo de delante tiene que terminar en algo con forma de puerto-; si no,
// es el del MCU.
//
// EL NUMERO DE PUERTO ES EL INDICE, contado como las letras: P0 = PA, P1 = PB,
// ... P8 = PI. No es una eleccion arbitraria: es la unica que hace que las dos
// formas nombren lo mismo, y `nombre_nodo()` sigue devolviendo siempre la
// forma canonica con letra, para que en los volcados no haya dos nombres para
// un mismo pin.
//
// LA AMBIGUEDAD DE LA FORMA SIN PUNTO. `P111` puede leerse P1.11 o P11.1, y se
// elige SIEMPRE EL PUERTO MAS PEQUENO: P1.11. La regla no es un desempate
// caprichoso sino la mas util -los puertos bajos son los que existen en todos
// los chips- y ademas es estable: al crecer el numero de puertos de un modelo
// futuro, lo que hoy se lee P1.11 se seguira leyendo P1.11.
//
// Es la traduccion inversa de `nombre_nodo()`, y la necesita quien lee la
// placa: el XML habla de `PD12` y el constructor del MCU de (puerto, pin).
// -----------------------------------------------------------------------------
namespace detalle_pad {

inline bool todo_digitos(const std::string& s) {
    if (s.empty()) return false;
    for (char c : s) if (c < '0' || c > '9') return false;
    return true;
}
// Un numero escrito sin ceros a la izquierda: "0" vale, "07" no. Se rechaza
// por lo mismo que el modelo rechaza "PA05": un nombre, una escritura.
inline bool numero_limpio(const std::string& s, unsigned& v) {
    if (!todo_digitos(s)) return false;
    if (s.size() > 1 && s[0] == '0') return false;
    v = unsigned(std::atoi(s.c_str()));
    return true;
}
// El trozo que designa un PUERTO: "PD" o "P3". Devuelve el indice.
inline bool puerto_desde(const std::string& s, unsigned& port) {
    if (s.size() < 2 || s[0] != 'P') return false;
    if (s.size() == 2 && s[1] >= 'A' && s[1] < char('A' + N_GPIO_PORTS)) {
        port = unsigned(s[1] - 'A');
        return true;
    }
    unsigned v = 0;
    if (!numero_limpio(s.substr(1), v) || v >= N_GPIO_PORTS) return false;
    port = v;
    return true;
}
// "PD12" o "P312", sin punto. Con letra no hay nada que decidir; con numeros
// se prueba el puerto mas corto primero, que es el mas pequeno.
inline bool pad_sin_punto(const std::string& t, unsigned& port, unsigned& pin) {
    if (t.size() < 3 || t[0] != 'P') return false;
    if (t[1] >= 'A' && t[1] <= 'Z') {                 // forma con letra
        if (t[1] >= char('A' + N_GPIO_PORTS)) return false;
        unsigned v = 0;
        if (!numero_limpio(t.substr(2), v) || v >= N_PORT_PINS) return false;
        port = unsigned(t[1] - 'A');
        pin  = v;
        return true;
    }
    const std::string d = t.substr(1);                // forma con numeros
    if (!todo_digitos(d)) return false;
    for (size_t k = 1; k < d.size(); ++k) {           // k = digitos del puerto
        unsigned pu = 0, pi = 0;
        if (!numero_limpio(d.substr(0, k), pu) || pu >= N_GPIO_PORTS) continue;
        if (!numero_limpio(d.substr(k), pi)    || pi >= N_PORT_PINS) continue;
        port = pu; pin = pi;                          // el primero que cuadra
        return true;                                  // es el de puerto menor
    }
    return false;
}

} // namespace detalle_pad

// LA REGLA DE ST, la de siempre. Desde T0 tiene nombre propio porque ya no es
// la unica: la usan los STM32 y, mientras ningun chip de la placa tenga
// nomenclatura propia, es lo que hace `pad_desde_nombre` sin mas.
inline bool pad_desde_nombre_st(const std::string& s, std::string& mcu,
                                unsigned& port, unsigned& pin) {
    using namespace detalle_pad;
    const size_t p = s.rfind('.');

    // ¿Es el punto del PIN? Lo es si detras solo hay digitos y delante hay algo
    // con forma de puerto.
    if (p != std::string::npos && p + 1 < s.size() && todo_digitos(s.substr(p + 1))) {
        const std::string izq = s.substr(0, p);
        const size_t q = izq.rfind('.');              // por si lleva MCU delante
        const std::string seg = (q == std::string::npos) ? izq : izq.substr(q + 1);
        unsigned pu = 0, pi = 0;
        if (puerto_desde(seg, pu) && numero_limpio(s.substr(p + 1), pi) &&
            pi < N_PORT_PINS) {
            if (q == std::string::npos) mcu.clear();
            else {
                if (q == 0) return false;             // ".PA.0" no es un nombre
                mcu = izq.substr(0, q);
            }
            port = pu; pin = pi;
            return true;
        }
        // Con forma de pin pero sin puerto delante: no es un pad. Cae abajo, y
        // alli fallara, que es lo correcto.
    }

    // El punto, si lo hay, separa el MCU del pad.
    if (p == std::string::npos) {
        mcu.clear();
    } else {
        if (p == 0 || p + 1 >= s.size()) return false;
        mcu = s.substr(0, p);
    }
    const std::string t = (p == std::string::npos) ? s : s.substr(p + 1);
    return pad_sin_punto(t, port, pin);
}

// El nombre CANONICO de lo que sea: si es un pad, `[<mcu>.]P<letra><pin>`; si
// no lo es -"n_scl", "NRST"-, el mismo que entro. Es lo que permite que las
// cuatro formas nombren de verdad el mismo punto: quien declara `<nodo
// id="P3.12"/>` y quien conecta `nodo="PD.12"` acaban en la MISMA clave, y los
// volcados hablan siempre con una sola voz. Canonizar a la ENTRADA y no en cada
// comparacion es lo que evita tener que acordarse en veinte sitios.
inline std::string nombre_canonico_pad_st(const std::string& s) {
    std::string mcu;
    unsigned port = 0, pin = 0;
    if (!pad_desde_nombre_st(s, mcu, port, pin)) return s;
    char b[8];
    std::snprintf(b, sizeof b, "P%c%u", char('A' + port), pin);
    return mcu.empty() ? std::string(b) : mcu + "." + b;
}

// -----------------------------------------------------------------------------
// LOS NOMBRES CON NOMENCLATURA POR CHIP (T0) [pins/nomenclatura.h]
//
// Con el contexto INACTIVO -ningun chip de la placa tiene nomenclatura propia-
// las dos funciones publicas son literalmente las de ST de aqui arriba. Con el
// contexto activo, cada nombre se interpreta con la nomenclatura de SU chip:
//
//   1. sin prefijo, con la de los nombres desnudos (la del unico chip, o la de
//      `--mcu`); si no hay, con la de ST;
//   2. con prefijo, probando cada punto de izquierda a derecha como separador
//      MCU/pad: el primero cuyo prefijo y resto cuadran es el bueno. `u0.P1.0`
//      se parte en `u0` + `P1.0`, y `A/u0.PJ.4` en `A/u0` + `PJ.4`.
// -----------------------------------------------------------------------------
namespace detalle_pad {
// Devuelve la nomenclatura con la que se ha leido (nullptr = la de ST).
inline bool pad_con_contexto(const std::string& s, std::string& mcu,
                             unsigned& port, unsigned& pin,
                             const Nomenclatura*& usada) {
    const ContextoNomenclatura& c = ContextoNomenclatura::g();
    usada = nullptr;
    if (const Nomenclatura* n = c.para(std::string())) {
        if (n->pad(s, port, pin)) { mcu.clear(); usada = n; return true; }
    } else {
        std::string m;
        if (pad_desde_nombre_st(s, m, port, pin) && m.empty()) {
            mcu.clear();
            return true;
        }
    }
    for (size_t p = s.find('.'); p != std::string::npos; p = s.find('.', p + 1)) {
        if (p == 0 || p + 1 >= s.size()) return false;
        const std::string pre = s.substr(0, p), loc = s.substr(p + 1);
        if (const Nomenclatura* n = c.para(pre)) {
            if (n->pad(loc, port, pin)) { mcu = pre; usada = n; return true; }
        } else {
            std::string m;
            if (pad_desde_nombre_st(loc, m, port, pin) && m.empty()) {
                mcu = pre;
                return true;
            }
        }
    }
    return false;
}
} // namespace detalle_pad

inline bool pad_desde_nombre(const std::string& s, std::string& mcu,
                             unsigned& port, unsigned& pin) {
    if (!ContextoNomenclatura::g().activo())
        return pad_desde_nombre_st(s, mcu, port, pin);
    const Nomenclatura* n = nullptr;
    return detalle_pad::pad_con_contexto(s, mcu, port, pin, n);
}

inline std::string nombre_canonico_pad(const std::string& s) {
    if (!ContextoNomenclatura::g().activo()) return nombre_canonico_pad_st(s);
    std::string mcu;
    unsigned port = 0, pin = 0;
    const Nomenclatura* n = nullptr;
    if (!detalle_pad::pad_con_contexto(s, mcu, port, pin, n)) return s;
    std::string b;
    if (n) b = n->canonico(port, pin);
    else {
        char t[8];
        std::snprintf(t, sizeof t, "P%c%u", char('A' + port), pin);
        b = t;
    }
    return mcu.empty() ? b : mcu + "." + b;
}

// La misma, para quien no admite prefijo de MCU: "PD12" si, "u0.PD12" no.
inline bool pad_desde_nombre(const std::string& s, unsigned& port, unsigned& pin) {
    std::string mcu;
    return pad_desde_nombre(s, mcu, port, pin) && mcu.empty();
}

SC_MODULE(PinMux), public af_sel_if {
    // Nodos analógicos y pads de todos los pines de puerto.
    //
    // `net` son los que este mux POSEE y destruirá; vale nullptr en los pines
    // cuyo nodo pone la placa (véase Cableado). `nodo` es el que usa el pad, y
    // ese está siempre: es el que hay que mirar para todo lo demás.
    std::array<std::array<AnalogNet*,     N_PORT_PINS>, N_GPIO_PORTS> net{};
    std::array<std::array<analog_net_if*, N_PORT_PINS>, N_GPIO_PORTS> nodo{};
    std::array<std::array<Pad*,           N_PORT_PINS>, N_GPIO_PORTS> pad{};

    // Bundles hacia los puertos GPIO (los conecta el top).
    // El encapsulado de ESTE chip, lo primero que se construye: que pads
    // salen de verdad al plastico. Por omision el LQFP100, que es el que
    // este modelo lleva desde el principio. [pins/encapsulado.h]
    const Encapsulado enc;

    sc_core::sc_vector<sc_core::sc_signal<PadDrive>> gpio_drive;  // GPIO -> mux
    sc_core::sc_vector<sc_core::sc_signal<PadDrive>> pad_drive;   // mux  -> pad
    sc_core::sc_vector<sc_core::sc_signal<bool>>     pad_din;     // pad  -> GPIO
    sc_core::sc_vector<sc_core::sc_signal<bool>>     pad_din_ok;
    sc_core::sc_vector<sc_core::sc_signal<bool>>     pad_oor;

    // -----------------------------------------------------------------------
    // Modo Standby: TODOS los pines de puerto pasan a alta impedancia, sin
    // pull-up ni pull-down y con el buffer de entrada desconectado, porque el
    // dominio de 1,2 V que los gobierna está apagado [IR, §14.5.2]. Se salvan
    // los que no dependen de él: NRST (que no es un pin de puerto), el pin
    // WKUP cuando está habilitado -su circuito vive en el dominio VDD- y los
    // de depuración si DBGMCU manda mantenerlos.
    // -----------------------------------------------------------------------
    sc_core::sc_in<bool> standby{"standby"};
    sc_core::sc_in<bool> wkup_en{"wkup_en"};      // PWR_CSR.EWUP
    sc_core::sc_in<bool> dbg_pins{"dbg_pins"};    // DBGMCU_CR.DBG_STANDBY

    // `cab` dice qué pines reciben su nodo de la placa en vez de crearlo. Vacío
    // —que es lo normal— deja el comportamiento de siempre.
    explicit PinMux(sc_core::sc_module_name nm_mod,
                    const Cableado& cab = Cableado(),
                    Encapsulado e = ENC_LQFP100)
        : sc_core::sc_module(nm_mod), enc(e),
          gpio_drive("gpio_drive", N_GPIO_PORTS * N_PORT_PINS),
          pad_drive("pad_drive",   N_GPIO_PORTS * N_PORT_PINS),
          pad_din("pad_din",       N_GPIO_PORTS * N_PORT_PINS),
          pad_din_ok("pad_din_ok", N_GPIO_PORTS * N_PORT_PINS),
          pad_oor("pad_oor",       N_GPIO_PORTS * N_PORT_PINS) {
        char nm[16];
        for (unsigned p = 0; p < N_GPIO_PORTS; ++p)
            for (unsigned i = 0; i < N_PORT_PINS; ++i) {
                const unsigned k = idx(p, i);
                af_sel_[p][i] = AF_NONE;
                // El nodo: el que ponga la placa si este pin va a un punto
                // compartido, y si no uno propio. Es la única decisión que hay
                // que tomar aquí y no se puede tomar después.
                if (analog_net_if* compartido = cab.busca(p, i)) {
                    nodo[p][i] = compartido;
                } else {
                    std::snprintf(nm, sizeof nm, "net_%c%u", 'A' + p, i);
                    net[p][i]  = new AnalogNet(nm);
                    nodo[p][i] = net[p][i];
                }
                std::snprintf(nm, sizeof nm, "pad_%c%u", 'A' + p, i);
                pad[p][i] = new Pad(nm);
                pad[p][i]->drive(pad_drive[k]);
                pad[p][i]->din(pad_din[k]);
                pad[p][i]->din_valid(pad_din_ok[k]);
                pad[p][i]->out_of_range(pad_oor[k]);
                pad[p][i]->net(*nodo[p][i]);
                pad[p][i]->bonded = enc.bonded(p, i);
                // PC13/PC14/PC15 pasan por el conmutador de potencia del dominio
                // de backup: 3 mA máximos y 2 MHz [IR, §2.1 nota 2].
                if (p == 2 && i >= 13) pad[p][i]->i_max = 3e-3;
            }
    }

    ~PinMux() override {
        // Los nodos compartidos NO son de este mux: los destruye quien los creó,
        // y tiene que hacerlo después. `delete nullptr` es válido y aquí es
        // justo lo que hace falta.
        for (unsigned p = 0; p < N_GPIO_PORTS; ++p)
            for (unsigned i = 0; i < N_PORT_PINS; ++i) { delete pad[p][i]; delete net[p][i]; }
    }

    // --- API de registro (elaboración, la llama el top) ---------------------
    // Función alternativa digital: (puerto, pin, af) -> señales del periférico.
    void connect_af(unsigned port, unsigned pin, uint8_t af, const AfEndpoint& ep) {
        af_tab_[key(port, pin, af)] = ep;
        if (ep.in) in_users_[ep.in].push_back(Src{port, pin, af, ep.idle_in});
    }
    // UNA SEGUNDA ENTRADA en la misma ranura. Hay pines cuya AF lleva a la vez
    // dos entradas de un periférico: el TIM2_CH1 y el TIM2_ETR de PA0, PA5 y
    // PA15 por AF1 son el mismo hilo, y el silicio lo lleva a los dos
    // [Open Pin Data; RM0090, TIMx_SMCR: ETR]. La ranura conserva el endpoint que ya
    // tenía -el que conduce el pad-; esto solo añade quién más escucha.
    void entrada_extra(unsigned port, unsigned pin, uint8_t af,
                       sc_core::sc_signal<bool>* in, bool idle) {
        in_users_[in].push_back(Src{port, pin, af, idle});
    }
    // Lo registrado en una ranura, o nullptr
    const AfEndpoint* registrada(unsigned port, unsigned pin, uint8_t af) const {
        auto it = af_tab_.find(key(port, pin, af));
        return it == af_tab_.end() ? nullptr : &it->second;
    }
    // OTRO NOMBRE para lo que ya hay en una ranura: el I2S2_CK que es el
    // SPI2_SCK, el USART1_DE que es el USART1_RTS, el TIM2_ETR que entra por
    // el mismo hilo que el TIM2_CH1. Solo cuenta para --exporta-mcu, que
    // contrasta por nombre en las familias que lo saben.
    struct OtroNombre { unsigned port, pin; uint8_t af; const char* nombre;
                        const sc_core::sc_object* senal; };
    void otro_nombre(unsigned port, unsigned pin, uint8_t af, const char* nombre,
                     const sc_core::sc_object* senal) {
        otros_nombres_.push_back(OtroNombre{port, pin, af, nombre, senal});
    }
    template <class F> void recorre_otros_nombres(F f) const {
        for (const OtroNombre& o : otros_nombres_) f(o);
    }
    // Registra la misma AF en todos los pines de todos los puertos (EVENTOUT).
    void connect_af_all(uint8_t af, const AfEndpoint& ep) {
        for (unsigned p = 0; p < N_GPIO_PORTS; ++p)
            for (unsigned i = 0; i < N_PORT_PINS; ++i) connect_af(p, i, af, ep);
    }
    // ¿Hay algo registrado en esta ranura? Lo pregunta la verificación, que
    // necesita distinguir dos cosas que se confunden con facilidad: un
    // periférico que el chip NO lleva, y uno que sí lleva y al que ESTE
    // encapsulado no le saca pines. La segunda es la del SPI4 y el SAI2 en un
    // F446RE [vs_446re, §8.3].
    bool tiene_af(unsigned port, unsigned pin, uint8_t af) const {
        return af_tab_.find(key(port, pin, af)) != af_tab_.end();
    }
    // LAS FUNCIONES ADICIONALES: las que no se eligen con un número de AF
    // porque el periférico toma el pad por su cuenta -el pin WKUP, los
    // osciladores, el VBUS del USB, las entradas EXTI que disparan el ADC- y
    // que este mux por eso no enruta. Se anotan aquí solo para poder decir
    // que se simulan (`--exporta-mcu`, B2 y B3 de doc/analisis_build.md): el
    // enganche de verdad lo hace quien las registra, con `analog()` o
    // `pad_din`. `nombre` es el de Open Pin Data.
    struct Adicional { unsigned port, pin; const char* nombre; const sc_core::sc_object* senal; };
    void adicional(unsigned port, unsigned pin, const char* nombre,
                   const sc_core::sc_object* senal) {
        adicionales_.push_back(Adicional{port, pin, nombre, senal});
    }
    template <class F> void recorre_adicionales(F f) const {
        for (const Adicional& a : adicionales_) f(a);
    }
    // LOS PINES DE DESPERTAR además de PA0 (el F446 tiene dos, el F303
    // tres). Con su EWUPx a uno, el pin queda forzado como entrada con
    // pull-down, sea cual sea su configuración de GPIO, y sigue vivo en
    // Standby [RM0090, RM0390 y RM0316: PWR_CSR.EWUPx]. El
    // PA0 de siempre entra por `wkup_en`.
    void pin_despertar(unsigned port, unsigned pin, const sc_core::sc_signal<bool>* en) {
        despertar_[idx(port, pin)] = en;
    }
    // UNA SALIDA FORZADA: un periférico que, cuando `oe` vale uno, conduce el
    // pad sin pasar por el GPIO ni por su AF. Es el RTC_OUT de PC13 [RM0090,
    // capítulo del RTC: «RTC alternate functions»]. `od`, si está y vale uno, lo hace en drenador
    // abierto: baja el pad con un cero y lo suelta con un uno.
    struct Forzada { const sc_core::sc_signal<bool> *oe, *val, *od; };
    void salida_forzada(unsigned port, unsigned pin, const sc_core::sc_signal<bool>* oe,
                        const sc_core::sc_signal<bool>* val,
                        const sc_core::sc_signal<bool>* od = nullptr) {
        forzadas_[idx(port, pin)] = Forzada{oe, val, od};
    }
    // Todo lo registrado, en orden (puerto, pin, AF): f(puerto, pin, af, ep).
    // Lo usa `--exporta-mcu` para decir qué funciones alternativas SIMULA el
    // modelo en cada pin (soc/inventario_pines.h, B2 de doc/analisis_build.md)
    template <class F> void recorre_af(F f) const {
        for (const auto& kv : af_tab_)
            f(kv.first >> 12, (kv.first >> 4) & 0xFFu, uint8_t(kv.first & 0xFu), kv.second);
    }
    // Ruta analógica (ADC/DAC/HSE/LSE): devuelve el nodo del pin, sea propio o
    // compartido con otro pad.
    analog_net_if& analog(unsigned port, unsigned pin) { return *nodo[port][pin]; }
    // ¿Este pin comparte su nodo con otro? Lo pregunta la validación, que
    // necesita saber que no es el dueño de lo que hay al otro lado.
    bool comparte_nodo(unsigned port, unsigned pin) const {
        return net[port][pin] == nullptr;
    }

    // --- Selección de AF (la publica el puerto GPIO) ------------------------
    void set_af(unsigned port, unsigned pin, uint8_t af) override {
        if (af_sel_[port][pin] == af) return;
        af_sel_[port][pin] = af;
        af_ev_[idx(port, pin)].notify(sc_core::SC_ZERO_TIME);
    }
    uint8_t af_of(unsigned port, unsigned pin) const { return af_sel_[port][pin]; }

    // Corriente total absorbida/entregada por el encapsulado a través de los
    // pines de puerto. El límite acumulado en VDD/VSS es 240 mA [IR, §2.4].
    double total_pin_current() const {
        double s = 0.0;
        for (unsigned p = 0; p < N_GPIO_PORTS; ++p)
            for (unsigned i = 0; i < N_PORT_PINS; ++i)
                if (pad[p][i]->bonded) s += std::fabs(double(pad[p][i]->current()));
        return s;
    }

    // El encapsulado de este chip, para quien tenga el mux y no los rasgos:
    // el netlist lo consulta para decir «ese pad no sale al encapsulado».
    const Encapsulado& encapsulado() const { return enc; }

    // Compatibilidad: el LQFP100 de siempre, ahora como consulta al descriptor.
    // Sigue existiendo porque hay codigo que pregunta por el encapsulado del
    // F407VG sin tener delante un mux; lo que YA NO hace nadie es usarla como
    // «el encapsulado», que era el problema.
    static bool is_bonded_lqfp100(unsigned port, unsigned pin) {
        return ENC_LQFP100.bonded(port, pin);
    }

    static unsigned idx(unsigned p, unsigned i) { return p * N_PORT_PINS + i; }

    // -----------------------------------------------------------------------
    // Elaboración de los procesos del mux: uno por pad (salida) y uno por
    // señal de entrada de periférico. Se crean aquí porque las AF se registran
    // durante el enlazado del top, después del constructor.
    // -----------------------------------------------------------------------
    void end_of_elaboration() override {
        for (unsigned p = 0; p < N_GPIO_PORTS; ++p)
            for (unsigned i = 0; i < N_PORT_PINS; ++i) spawn_out_proc(p, i);
        for (const auto& kv : in_users_) spawn_in_proc(kv.first, kv.second);
    }

private:
    struct Src { unsigned port, pin; uint8_t af; bool idle; };

    static unsigned key(unsigned p, unsigned i, uint8_t af) {
        return (p << 12) | (i << 4) | af;
    }

    const AfEndpoint* find_af(unsigned p, unsigned i, uint8_t af) const {
        if (af == AF_NONE) return nullptr;
        auto it = af_tab_.find(key(p, i, af));
        return (it == af_tab_.end()) ? nullptr : &it->second;
    }

    // ---- Salida: GPIO o periférico, según MODER/AFRx ----------------------
    void spawn_out_proc(unsigned p, unsigned i) {
        const unsigned k = idx(p, i);
        sc_core::sc_spawn_options o;
        o.spawn_method();
        o.dont_initialize();
        o.set_sensitivity(&gpio_drive[k].value_changed_event());
        o.set_sensitivity(&af_ev_[k]);
        for (uint8_t a = 0; a < 16; ++a) {
            const AfEndpoint* ep = find_af(p, i, a);
            if (!ep) continue;
            if (ep->out) o.set_sensitivity(&ep->out->value_changed_event());
            if (ep->oe)  o.set_sensitivity(&ep->oe->value_changed_event());
        }
        o.set_sensitivity(&standby.value_changed_event());
        o.set_sensitivity(&wkup_en.value_changed_event());
        {
            auto it = despertar_.find(k);
            if (it != despertar_.end() && it->second)
                o.set_sensitivity(&it->second->value_changed_event());
            auto f = forzadas_.find(k);
            if (f != forzadas_.end()) {
                for (auto* x : {f->second.oe, f->second.val, f->second.od})
                    if (x) o.set_sensitivity(&x->value_changed_event());
            }
        }
        o.set_sensitivity(&dbg_pins.value_changed_event());
        sc_core::sc_spawn([this, p, i, k] { drive_pad(p, i, k); },
                          ("mux_out_" + std::to_string(k)).c_str(), &o);
        drive_pad(p, i, k);           // valor inicial coherente con el reset
    }

    // ¿Sobrevive este pin al apagado del dominio de 1,2 V? [IR, §14.5.2]
    // ¿Es un pin de despertar con su EWUP a uno?
    bool despertar_activo(unsigned p, unsigned i) const {
        if (p == 0 && i == 0 && wkup_en.read()) return true;      // PA0-WKUP
        auto it = despertar_.find(idx(p, i));
        return it != despertar_.end() && it->second && it->second->read();
    }
    bool pin_de_standby(unsigned p, unsigned i) const {
        if (despertar_activo(p, i)) return true;
        if (!dbg_pins.read()) return false;
        if (p == 0 && (i == 13 || i == 14 || i == 15)) return true;  // SWDIO/CLK/JTDI
        if (p == 1 && (i == 3 || i == 4)) return true;               // SWO/NJTRST
        return false;
    }

    void drive_pad(unsigned p, unsigned i, unsigned k) {
        if (standby.read() && !pin_de_standby(p, i)) {
            PadDrive z;                          // oe=0, sin pull, buffer fuera
            z.analog = true;
            pad_drive[k].write(z);
            return;
        }
        PadDrive d = gpio_drive[k].read();       // configuración del puerto
        {
            auto it = forzadas_.find(k);
            if (it != forzadas_.end() && it->second.oe && it->second.oe->read()) {
                const Forzada& f = it->second;
                const bool v = f.val && f.val->read();
                const bool od = f.od && f.od->read();
                PadDrive w = gpio_drive[k].read();
                w.analog = false;
                w.od = false;
                w.out = v;
                w.oe = od ? !v : true;
                pad_drive[k].write(w);
                return;
            }
        }
        if (despertar_activo(p, i)) {            // entrada con pull-down, forzada
            PadDrive w;
            w.pupd = 2;
            pad_drive[k].write(w);
            return;
        }
        const uint8_t a = af_sel_[p][i];
        if (a != AF_NONE) {
            const AfEndpoint* ep = find_af(p, i, a);
            if (ep) {                            // el periférico manda
                d.out = ep->out ? ep->out->read() : false;
                d.oe  = ep->oe  ? ep->oe->read()  : false;
            } else {                             // AF no modelada: alta impedancia
                d.out = false;
                d.oe  = false;
            }
        }
        pad_drive[k].write(d);
    }

    // ---- Entrada: un proceso por señal de periférico ----------------------
    void spawn_in_proc(sc_core::sc_signal<bool>* sig, const std::vector<Src>& src) {
        sc_core::sc_spawn_options o;
        o.spawn_method();
        o.dont_initialize();
        for (const Src& s : src) {
            o.set_sensitivity(&pad_din[idx(s.port, s.pin)].value_changed_event());
            o.set_sensitivity(&af_ev_[idx(s.port, s.pin)]);
        }
        sc_core::sc_spawn([this, sig, src] { feed_in(sig, src); },
                          sc_core::sc_gen_unique_name("mux_in"), &o);
        feed_in(sig, src);
    }

    void feed_in(sc_core::sc_signal<bool>* sig, const std::vector<Src>& src) {
        for (const Src& s : src)
            if (af_sel_[s.port][s.pin] == s.af) {
                sig->write(pad_din[idx(s.port, s.pin)].read());
                return;
            }
        sig->write(src.empty() ? true : src.front().idle);
    }

    std::map<unsigned, AfEndpoint> af_tab_;
    std::vector<Adicional> adicionales_;
    std::vector<OtroNombre> otros_nombres_;
    std::map<unsigned, const sc_core::sc_signal<bool>*> despertar_;
    std::map<unsigned, Forzada> forzadas_;
    std::map<sc_core::sc_signal<bool>*, std::vector<Src>> in_users_;
    std::array<std::array<uint8_t, N_PORT_PINS>, N_GPIO_PORTS> af_sel_{};
    sc_core::sc_event af_ev_[N_GPIO_PORTS * N_PORT_PINS];
};

} // namespace stm32
#endif // STM32_PINS_PIN_MUX_H
