// =============================================================================
// part_base.h — Base común de la LIBRERÍA DE COMPONENTES EXTERNOS al MCU
//
// (Paso 1 de la ruta de adopción del esquema XML+SVG de QtSysC; véase
//  doc/stm32f4xx/stm32f407vg_parts_paso1.md.)
//
// Todo lo que se suelda fuera del encapsulado —un LED, un pulsador, un cristal,
// una SRAM, un PHY de Ethernet— comparte en este proyecto un único contrato
// eléctrico: recibe referencias a los nodos analógicos de los pines
// (analog_net_if) y se registra en ellos como driver Thevenin {V, Rout}. Esa
// uniformidad ya existía; lo que faltaba era hacerla EXPLÍCITA, y eso es lo que
// añade esta base:
//
//   1. TERMINALES CON NOMBRE. Cada pieza declara sus patillas por un nombre
//      nominal ("anodo", "sda", "mdio", "d0"...) y no por la posición de un
//      argumento del constructor. Un netlist externo —XML— tiene que poder
//      decir «el pin sda de U3 va al nodo PB9» sin conocer el orden en que el
//      constructor de esa clase recibe sus referencias.
//
//   2. UN INTERRUPTOR ÚNICO: set_enabled(bool). El proyecto ya tenía la idea,
//      pero repartida en cinco nombres distintos (set_enabled, set_attached,
//      set_conectada, conectar, soldar/soltar). Ahora todos son el mismo
//      método virtual, y los nombres antiguos se conservan como alias para no
//      tocar el banco de pruebas. Importa porque AnalogNet NO SABE DESREGISTRAR
//      drivers, solo ponerlos en alta impedancia [TODO I-03]: una pieza que
//      figure en el XML pero no en el SVG no se deja de construir —la
//      elaboración de SystemC es estática y no se puede— sino que se construye
//      DESCONECTADA, que eléctricamente es lo mismo.
//
//   3. UN INVENTARIO. Toda pieza construida se apunta en una lista global, y de
//      ahí sale el volcado del netlist: componentes, terminales y nodos. Es el
//      grafo que el paso 3 tendrá que validar (dos drivers de baja impedancia
//      con tensiones incompatibles sobre el mismo nodo, un pad no bonded con
//      algo colgado, un nodo sin camino a masa) y que el paso 4 dibujará.
//
// Lo que esta base NO hace, y conviene decirlo: no construye nada. La
// elaboración de SystemC es estática, así que la factoría que convierta una
// cadena "Led" del XML en un `new Led(...)` es trabajo del paso 3 y tiene que
// correr ANTES de sc_start().
// =============================================================================
#ifndef STM32_PARTS_PART_BASE_H
#define STM32_PARTS_PART_BASE_H

#include <systemc>
#include <algorithm>
#include <cstdint>
#include <ostream>
#include <string>
#include <vector>
#include "../common/analog_net.h"
#include "../common/nombres_nodo.h"

namespace stm32 {

// ---------------------------------------------------------------------------
// Un terminal: el nombre nominal de una patilla, el nodo al que va soldada y
// los drivers que la pieza ha registrado sobre ese nodo.
//
// `ids` puede estar VACÍO: es una patilla que solo escucha (la entrada NOE de
// una SRAM, el MDC de un PHY, el origen de una pista unidireccional). Para el
// netlist sigue siendo una conexión de pleno derecho —hay un hilo ahí—, aunque
// eléctricamente no aporte conductancia.
// ---------------------------------------------------------------------------
struct Terminal {
    std::string      nombre;      // "anodo", "sda", "d0"...
    analog_net_if*   net = nullptr;
    std::string      nodo;        // nombre del nodo: "PA5", "vdd", "can_bus"
    std::vector<int> ids;         // drivers de esta pieza sobre ese nodo
    bool             pasivo = false;   // true: solo escucha, no conduce
    // true: es la salida de una FUENTE (Fuente, Gnd). Un nodo con una fuente
    // y varias cargas no es un cortocircuito sino un raíl, y la validación
    // eléctrica lo distingue por esto; dos fuentes en el mismo nodo, sí lo son.
    bool             riel = false;
    // true: es una patilla de CONECTOR. No conduce ni escucha: solo dice que
    // ahí hay un hilo que sale de la placa. Un pin de conector al aire no es un
    // nodo flotante que avisar -es lo normal: casi ningún montaje usa los 38
    // pines de un morpho-, y la validación eléctrica lo sabe por esto.
    bool             paso = false;
};

// ---------------------------------------------------------------------------
// LO QUE UNA PIEZA DEJA VER Y TOCAR desde fuera del modelo (mcu-sim-gui, plan
// de dos procesos, fase 1).
//
// Un OBSERVABLE es una magnitud que la pieza publica por su cuenta: el estado
// de un LED, la corriente que lo atraviesa, si un pulsador está pulsado. Un
// MANDO es algo que se le puede hacer: pulsar el pulsador. Lo que NO es ni lo
// uno ni lo otro es la tensión de un pin cualquiera o un registro del MCU: la
// pantalla ve lo que cada pieza DECLARA, y nada más (`doc/analisis_gui.md`
// §2.3). Por eso esto vive en la pieza y no en un mapa aparte: un mapa aparte
// se queda viejo el día que alguien añade una pieza y no se acuerda de él.
//
// Las cadenas son literales con la vida del programa: el catálogo las copia a
// un XML y no guarda punteros a nada que se pueda ir.
//
// `min` y `max` son la ESCALA que la pieza sugiere para pintarlo; iguales
// quieren decir «sin escala». En un mando, en cambio, son el RANGO VÁLIDO: un
// valor de fuera se recorta y se avisa (`RES_RANGO`).
//
// `interesante` es lo que la pieza sugiere pintar, no una orden: un LED sugiere
// `encendido` y no `corriente`. Quien decide es la pantalla.
//
// `alarma` dice que el observable, de 0 a 1, es un AVISO: cuando vale 1 algo va
// mal -la sobrecorriente de una fuente- y la pantalla debe hacerlo notar, no
// pintarlo como un LED más. Va al catálogo como `alarma="si"` solo cuando es
// cierto, así que los observables de siempre salen exactamente igual.
//
// `color` es el color de la LUZ que dice el observable -"#ff0000"- en una pieza
// que mezcla varias: los tres de un `RGBLed`. Un 0/1 con color y el numérico
// con unidad del mismo color son un CANAL, y la pantalla suma los canales
// encendidos -rojo, verde y azul, blanco-. Va al catálogo como `color="..."`
// solo si lo tiene, como la alarma.
// ---------------------------------------------------------------------------
struct Observable {
    const char* nombre;      // "encendido", "corriente", "pulsado"
    const char* unidad;      // "", "mA"
    float       min, max;    // escala para pintar; iguales = sin escala
    bool        interesante; // lo que la pieza SUGIERE pintar
    bool        alarma = false;  // 0/1 que, a 1, es un aviso
    const char* color = nullptr; // "#rrggbb": la luz de un canal (RGBLed)
};
// Los tipos dicen a la pantalla QUÉ CONTROL poner, sin que sepa de qué pieza
// es: un botón (el máximo mientras está hundido), una casilla (máximo o
// mínimo), un deslizador (cualquier valor del rango) o, para `Discreto`, una
// lista con los ENTEROS del rango -un desplegable-. Un valor de un mando
// discreto que no sea entero lo redondea la pieza.
struct Mando {
    const char* nombre;      // "pulsar"
    enum Tipo { Boton, Interruptor, Continuo, Discreto } tipo;
    float       min, max;    // rango VÁLIDO del valor
};
inline const char* nombre_tipo_mando(Mando::Tipo t) {
    switch (t) {
        case Mando::Boton:       return "boton";
        case Mando::Interruptor: return "interruptor";
        case Mando::Continuo:    return "continuo";
        case Mando::Discreto:    return "discreto";
    }
    return "?";
}

// LO QUE UNA PIEZA ENSEÑA: una IMAGEN entera -la pantalla de un TFT-, que no
// cabe en un número. La declara como un observable, y el catálogo le da un
// `id_obs` del mismo espacio, detrás de todos los observables; la pantalla la
// pide en la misma suscripción, y le llega en su propio mensaje, T_IMAGEN,
// solo cuando cambia (`doc/protocolo.md` §4.1, en mcu-sim-gui).
struct Imagen {
    const char* nombre;      // "pantalla"
    uint16_t    ancho, alto; // en píxeles, como la ve quien la mira
};

// ---------------------------------------------------------------------------
// Base de toda pieza externa. No es un sc_module: hay piezas que lo son
// (necesitan procesos) y piezas que no (una resistencia no tiene proceso), y
// obligar a las segundas a serlo solo añadiría objetos a la jerarquía.
// ---------------------------------------------------------------------------
class memoria_nv_if;   // common/memoria_nv.h

class ExtPartBase {
public:
    // `nombre` es el identificador de INSTANCIA, el que usará el netlist para
    // decir «el pin sda de U3». Las piezas que son sc_module lo tienen gratis
    // —su nombre de módulo—; las que no lo son (una resistencia, un LED) pasan
    // nullptr y se les numera por tipo, porque un netlist con dos componentes
    // llamados igual no es un netlist.
    ExtPartBase(const char* tipo, const char* nombre)
        : tipo_(tipo ? tipo : "?") {
        if (nombre && *nombre) pieza_ = nombre;
        else                   pieza_ = tipo_ + "_" + std::to_string(++secuencia());
        inventario_mut().push_back(this);
    }
    virtual ~ExtPartBase() {
        std::vector<ExtPartBase*>& v = inventario_mut();
        v.erase(std::remove(v.begin(), v.end(), this), v.end());
    }
    ExtPartBase(const ExtPartBase&)            = delete;
    ExtPartBase& operator=(const ExtPartBase&) = delete;

    // --- Identidad ----------------------------------------------------------
    const std::string& tipo()  const { return tipo_; }
    const std::string& pieza() const { return pieza_; }
    // El identificador que le dio la PLACA. Lo pone el netlist al construir la
    // pieza desde el XML (`Netlist::construye`), porque una pieza que no es
    // sc_module no recibe nombre en el constructor y se quedaba con el
    // numerado -`Crystal_1`- mientras el XML la llamaba `X2`. Nadie lo notaba
    // hasta que hubo dos cosas que casar: el XML de la placa y el catálogo de
    // observables que recibe mcu-sim-gui (fase 3 de su plan).
    void pon_id(const std::string& id) { if (!id.empty()) pieza_ = id; }

    // La memoria NO VOLÁTIL de la pieza, si la tiene: la de una 24Cxx, una
    // tarjeta SD o una NAND. Es lo que carga y guarda el atributo `contenido`
    // (common/memoria_nv.h). nullptr: no tiene.
    virtual memoria_nv_if* memoria_nv() { return nullptr; }

    // --- Terminales ---------------------------------------------------------
    const std::vector<Terminal>& terminales() const { return term_; }
    const Terminal* terminal(const std::string& n) const {
        for (const Terminal& t : term_) if (t.nombre == n) return &t;
        return nullptr;
    }
    analog_net_if* nodo_de(const std::string& n) const {
        const Terminal* t = terminal(n);
        return t ? t->net : nullptr;
    }

    // --- Conexión -----------------------------------------------------------
    // Desconectar una pieza es DESOLDARLA: todos sus drivers quedan en alta
    // impedancia y el nodo se comporta como si no estuviera. Las piezas con
    // proceso propio deben además dejar de conducir en su bucle; para eso
    // pueden esperar sobre evento_conexion().
    bool conectada() const { return conectada_; }
    virtual void set_enabled(bool on) {
        conectada_ = on;
        if (!on) hiz_todo();
        ev_conex_.notify(sc_core::SC_ZERO_TIME);
    }
    const sc_core::sc_event& evento_conexion() const { return ev_conex_; }

    // --- Observables y mandos (véase `Observable` y `Mando` arriba) --------
    // Con estos valores por omisión una pieza no declara nada, y por eso las
    // que no los sobrescriben compilan sin tocarlas: la fase 1 del plan de
    // dos procesos implementa tres (`Led`, `Button`, `Crystal`) y deja las
    // demás como estaban.
    //
    // Contrato, que es el que el catálogo y el aplicador dan por supuesto:
    //
    //   * n_observables() y n_mandos() son CONSTANTES para una instancia: no
    //     dependen del estado ni de si la pieza está soldada;
    //   * observable(i) y mando(i) solo se llaman con i < n_...();
    //   * valor_observable(i) es una CONSULTA: no mueve nada del modelo, no
    //     espera y no gasta tiempo simulado. Se puede llamar desde cualquier
    //     proceso y desde fuera de la simulación;
    //   * valor_mando(i) es lo que vale el mando AHORA, tambien una consulta:
    //     el catalogo lo manda para que la pantalla nazca donde esta el
    //     modelo -un deslizador en su sitio, no en el minimo-. Por omision,
    //     el minimo, que es lo que vale un boton suelto;
    //   * acciona(i, v) recibe un valor ya recortado a [min, max] del mando.
    //     Es la ÚNICA puerta por la que la pantalla cambia el modelo, y hace
    //     exactamente lo mismo que el método que ya tuviera la pieza
    //     (`Button::press()`, por ejemplo): no hay un segundo camino que se
    //     pueda separar del primero.
    virtual unsigned   n_observables() const { return 0; }
    virtual Observable observable(unsigned) const { return {"", "", 0.f, 0.f, false}; }
    virtual float      valor_observable(unsigned) const { return 0.f; }
    // LA LEY del observable i, si la pieza la sabe (fase B2 del analizador
    // lógico, doc/analisis_analizador_logico.md §9): desde `t0_s`, en
    // segundos simulados, v = v_inf + (v0 - v_inf)·e^(-(t - t0_s)/tau_s),
    // mientras no cambie lo de fuera. El condensador la tiene: su carga. La
    // captura de la ventana la manda una vez en vez de muestrearla. false: no
    // la sabe, y se muestrea
    struct Ley { double t0_s, v0, v_inf, tau_s; };
    virtual bool       ley_observable(unsigned, Ley&) const { return false; }
    virtual unsigned   n_mandos() const { return 0; }
    virtual Mando      mando(unsigned) const { return {"", Mando::Boton, 0.f, 0.f}; }
    virtual float      valor_mando(unsigned i) const { return mando(i).min; }
    virtual void       acciona(unsigned, float) {}

    // --- Imágenes (véase `Imagen` arriba) ----------------------------------
    // El mismo contrato de consulta pura que los observables, y además:
    //
    //   * version_imagen(i) cambia cada vez que cambia lo que pinta
    //     pinta_imagen(i): es lo que el muestreador mira para no mandar dos
    //     veces la misma imagen. No tiene que contar de uno en uno;
    //   * pinta_imagen(i, rgb) deja en `rgb` ancho x alto píxeles RGB888, por
    //     filas, de arriba abajo: lo que se ve, SIN la luz;
    //   * la luz va aparte, de 0 a 1: brillo_imagen(i) es la de ahora, y
    //     luz_acumulada(i) su integral en el tiempo simulado, en segundos,
    //     desde el principio. Con ella el muestreador saca la luz MEDIA entre
    //     dos muestras, que es la que ve el ojo cuando la luz va con PWM.
    virtual unsigned n_imagenes() const { return 0; }
    virtual Imagen   imagen(unsigned) const { return {"", 0, 0}; }
    virtual uint64_t version_imagen(unsigned) const { return 0; }
    virtual void     pinta_imagen(unsigned, std::string& rgb) const { rgb.clear(); }
    virtual float    brillo_imagen(unsigned) const { return 1.f; }
    virtual double   luz_acumulada(unsigned) const { return 0.0; }

    // --- Un terminal serie para la ventana ---------------------------------
    // Lo ofrece el PuenteSerie cuyo destino es `memoria`, que no abre ningún
    // puerto: la ventana hace de terminal, en su propia pestaña (T_SERIE y
    // T_SERIE_ENVIA, `doc/protocolo.md` §4 en mcu-sim-gui). Lo demás no.
    //
    //   * serie_salida() es TODO lo que ha mandado el MCU desde el principio,
    //     o nullptr si la pieza no lo ofrece. El enlace recuerda hasta dónde
    //     lo ha mandado; si alguien lo borra (un banco de pruebas), vuelve a
    //     empezar desde el principio de lo que haya;
    //   * serie_entrada(b) mete bytes hacia el MCU y devuelve cuántos han
    //     cabido en la cola del puente;
    //   * serie_formato() dice los baudios y la trama, para la pestaña.
    virtual const std::string* serie_salida() const { return nullptr; }
    virtual std::size_t        serie_entrada(const std::string&) { return 0; }
    virtual std::string        serie_formato() const { return std::string(); }

    // --- Inventario y volcado del netlist -----------------------------------
    static const std::vector<ExtPartBase*>& inventario() { return inventario_mut(); }

    // Vuelca el grafo componente–terminal–nodo en el XML que propone el
    // esquema de QtSysC. Es la semilla del paso 2: el formato lo define lo que
    // el modelo realmente tiene, no la especulación.
    static void volcar_netlist(std::ostream& os) {
        os << "<placa>\n";
        for (const ExtPartBase* p : inventario()) {
            os << "  <componente tipo=\"" << p->tipo_ << "\" id=\"" << p->pieza_
               << "\" conectada=\"" << (p->conectada_ ? "si" : "no") << "\">\n";
            for (const Terminal& t : p->term_) {
                os << "    <pin nombre=\"" << t.nombre << "\" nodo=\"" << t.nodo
                   << "\"";
                if (t.pasivo) os << " pasivo=\"si\"";
                os << "/>\n";
            }
            os << "  </componente>\n";
        }
        os << "</placa>\n";
    }

protected:
    // Declara una patilla que CONDUCE: registra un driver sobre el nodo y
    // devuelve su identificador, para que el cuerpo de la pieza siga usándolo
    // exactamente igual que antes.
    int add_pin(const std::string& nombre, analog_net_if& n, const char* drv) {
        Terminal* t = busca_o_crea(nombre, n);
        const int id = n.register_driver(drv);
        t->ids.push_back(id);
        t->pasivo = false;
        return id;
    }
    // Un driver ADICIONAL sobre una patilla ya declarada: el pull-up de la
    // placa junto al driver de la pieza, por ejemplo.
    int add_drv(const std::string& nombre, const char* drv) {
        Terminal* t = busca(nombre);
        if (!t) return -1;
        const int id = t->net->register_driver(drv);
        t->ids.push_back(id);
        return id;
    }
    // Declara una patilla que SOLO ESCUCHA: no registra driver ninguno.
    void add_ref(const std::string& nombre, analog_net_if& n) {
        Terminal* t = busca_o_crea(nombre, n);
        if (t->ids.empty()) t->pasivo = true;
    }
    // Igual, pero admite nullptr: una patilla que este encapsulado no saca.
    void add_ref_opt(const std::string& nombre, analog_net_if* n) {
        if (n) add_ref(nombre, *n);
    }

    // UNA PIEZA HECHA DE PIEZAS: el `RGBLed` son tres `Led`. Las de dentro no
    // son piezas de la placa -no van al catálogo ni al netlist-, pero sus
    // drivers sí son de la de fuera: `adopta` le pasa a esta la patilla `suya`
    // de la hija con el nombre `mio` (si ya la tiene, junta los drivers: el
    // común de los tres), y `retira` saca a la hija del inventario.
    void adopta(ExtPartBase& hija, const std::string& suya, const std::string& mio) {
        for (size_t k = 0; k < hija.term_.size(); ++k) {
            if (hija.term_[k].nombre != suya) continue;
            Terminal x = hija.term_[k];
            hija.term_.erase(hija.term_.begin() + long(k));
            if (Terminal* m = busca(mio)) {
                m->ids.insert(m->ids.end(), x.ids.begin(), x.ids.end());
                m->pasivo = m->pasivo && x.pasivo;
            } else {
                x.nombre = mio;
                term_.push_back(x);
            }
            return;
        }
    }
    static void retira(ExtPartBase* hija) {
        std::vector<ExtPartBase*>& v = inventario_mut();
        v.erase(std::remove(v.begin(), v.end(), hija), v.end());
    }

    // Marca una patilla como pin de conector (vease Terminal::paso)
    void marca_paso(const std::string& nombre) {
        if (Terminal* t = busca(nombre)) t->paso = true;
    }

    // Marca una patilla como salida de una fuente (vease Terminal::riel)
    void marca_riel(const std::string& nombre) {
        if (Terminal* t = busca(nombre)) t->riel = true;
    }

    // Alta impedancia en todos los drivers de la pieza.
    void hiz_todo() {
        for (Terminal& t : term_)
            for (int id : t.ids) if (id >= 0) t.net->set_hiz(id);
    }

    // El nombre del nodo, tal y como lo verá el XML. Los nodos de pin se llaman
    // net_A5 dentro del modelo; fuera son PA5, que es como los llama el
    // esquemático y como los llamará el netlist.
    //
    // La traducción vive en common/nombres_nodo.h porque la necesitan también
    // los pines, y porque tiene una trampa que costó verla: hay que partir del
    // nombre JERÁRQUICO. Con `basename()` el pad PA5 de un MCU y el de otro se
    // vuelcan los dos como `PA5`.
    static std::string nombre_nodo(const analog_net_if& n) {
        return ::stm32::nombre_nodo(n);
    }

    bool conectada_ = true;

private:
    Terminal* busca(const std::string& nombre) {
        for (Terminal& t : term_) if (t.nombre == nombre) return &t;
        return nullptr;
    }
    Terminal* busca_o_crea(const std::string& nombre, analog_net_if& n) {
        Terminal* t = busca(nombre);
        if (t) return t;
        Terminal nuevo;
        nuevo.nombre = nombre;
        nuevo.net    = &n;
        nuevo.nodo   = nombre_nodo(n);
        term_.push_back(nuevo);
        return &term_.back();
    }
    static std::vector<ExtPartBase*>& inventario_mut() {
        static std::vector<ExtPartBase*> v;
        return v;
    }
    static unsigned& secuencia() { static unsigned n = 0; return n; }

    std::string           tipo_, pieza_;
    std::vector<Terminal> term_;
    sc_core::sc_event     ev_conex_;
};

} // namespace stm32
#endif // STM32_PARTS_PART_BASE_H
