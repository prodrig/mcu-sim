// =============================================================================
// ahb_matrix.h — Matriz de interconexión AHB multicapa (8 maestros x 7 esclavos)
//
// Fase F1 (LT con anotación de tiempo, decisión D2-a del plan):
//   * decodificación global de direcciones [IR, §5.1, §6.5];
//   * máscara de conectividad maestro-esclavo [IR, §6.2] — un camino inexistente
//     responde ERROR, igual que un acceso a rango reservado [IR, §6.5-nota];
//   * la CCM RAM NO cuelga de la matriz: cualquier acceso a 0x1000 0000 desde
//     la matriz es un error (solo el D-bus del núcleo la alcanza) [IR, §5.3];
//   * arbitraje por puerto de esclavo: cada esclavo lleva su "ocupado hasta",
//     de modo que dos maestros que coinciden en el mismo esclavo se serializan y
//     el perdedor recibe la penalización en su anotación de tiempo [IR, §6.7];
//     los pares maestro-esclavo disjuntos siguen siendo concurrentes (coste 0).
//   * fase de dirección de 1 ciclo HCLK por transacción [IR, §6.3]; la fase de
//     datos la anota cada esclavo.
// La topología queda preparada para elevar a AT (nb_transport) sin cambios.
// [IR, §6; plan P7/D2]
// =============================================================================
#ifndef STM32_BUS_AHB_MATRIX_H
#define STM32_BUS_AHB_MATRIX_H

#include <systemc>
#include <tlm>
#include <tlm_utils/simple_target_socket.h>
#include <tlm_utils/simple_initiator_socket.h>
#include <initializer_list>
#include "../common/ahb_types.h"
#include "../common/tabla_ciclos.h"
#include "camino_directo.h"
#include "../mem/mem_caps.h"
#include "conectividad.h"   // la tabla de conectividad, que es un DATO del chip

namespace stm32 {

// ---------------------------------------------------------------------------
// Decodificación global -> esclavo de la matriz [IR, §5.1, §6.5]
//   -1 : rango reservado / no decodificado (ERROR)
//   -2 : rango de la CCM (no conectada a la matriz)
//
// Va FUERA del módulo, y como función pura, por dos razones que resultaron ser
// la misma: depende solo de dos datos —el mapa de RAM del chip y si lleva bus
// externo—, y así se puede comprobar la decodificación de un chip que no está
// montado sin construir una matriz entera con sus dieciséis sockets. Es lo que
// hace T128 para el LQFP64, que no lleva FSMC.
// ---------------------------------------------------------------------------
inline int decodifica_mapa(const MapaRam& ram, bool hay_fsmc, uint64_t a,
                           bool hay_qspi = false) {
    using S = BusSlaveId;
    if (a < ram.ccm_base)                                     // 0x0000_0000-0x0FFF_FFFF
        return int(S::FLASH_ICODE);                           //   alias 0x0 + Flash
    // LA VENTANA DE LA CCM, EN UN CHIP QUE NO LA TIENE. No es Flash: es
    // espacio reservado, y decodificarla hacia el esclavo de la Flash seria
    // decir en el netlist que ahi contesta una memoria. En el F446 la ventana
    // existe en el mapa de la ARQUITECTURA y no tiene nada detras.
    //
    // Lo encontro la prueba cruzada de la fase 5 [vs_446re, §20.2]: el
    // descriptor decia `ccm_size = 0` y la matriz seguia mandando 0x1000_0000
    // al mismo sitio que 0x0800_0000.
    //
    // Lo que NO se toca, y conviene saberlo: el RESTO de la region de codigo
    // por encima de la CCM y por debajo de la memoria de sistema tambien esta
    // reservado en las dos piezas, y el modelo lo sigue mandando al esclavo de
    // la Flash, que lo rechaza por estar fuera de su ventana. El efecto visto
    // desde el firmware es el correcto -error de bus- y la etiqueta del
    // netlist no lo es; queda anotado en vez de arreglado, porque cambiarlo es
    // recortar la region de codigo entera y eso es otra tarea.
    if (ram.hay_ccm()) {
        if (a < uint64_t(ram.ccm_base) + ram.ccm_size) return -2;
    } else if (a < uint64_t(ram.ccm_base) + addr::CCM_SIZE) {
        return -1;
    }
    if (a <= addr::CODE_END)                                  // sysmem/OTP/opt bytes
        return int(S::FLASH_ICODE);
    if (a >= ram.sram1_base && a < uint64_t(ram.sram1_base) + ram.sram1_size)
        return int(S::SRAM1);
    if (ram.hay_sram2() &&
        a >= ram.sram2_base && a < uint64_t(ram.sram2_base) + ram.sram2_size)
        return int(S::SRAM2);
    if (a >= addr::SRAM_RGN && a <= addr::SRAM_RGN_END) return -1;  // resto: reservado
    if (a >= 0x40000000ull && a < 0x50000000ull) return int(S::AHB1_SEG);
    if (a >= 0x50000000ull && a < 0x60000000ull) return int(S::AHB2_SEG);
    // Un chip sin bus externo no tiene ahi un periferico apagado: tiene ESPACIO
    // RESERVADO, y tocarlo es un error de bus. Es la diferencia entre modelar
    // la ausencia y esconderla.
    if (hay_fsmc) {
        if (a >= addr::FSMC_MEM && a <= addr::FSMC_MEM_END) return int(S::FSMC_EXT);
        if (a >= addr::FSMC_REGS &&
            a < uint64_t(addr::FSMC_REGS) + addr::FSMC_REGS_SIZE)
            return int(S::FSMC_EXT);
    }
    // EL QUADSPI COMPARTE ESTE PUERTO, y no es una comodidad del modelo: en el
    // F446 el séptimo esclavo de la matriz es literalmente «FMC / QUADSPI»
    // [RM0390, §2.1]. Son dos ventanas: la memoria mapeada -0x9000_0000, donde
    // aparece la Flash serie- y sus registros -0xA000_1000, justo detrás de los
    // del FMC-.
    if (hay_qspi) {
        if (a >= 0x90000000ull && a <= 0x9FFFFFFFull) return int(S::FSMC_EXT);
        if (a >= 0xA0001000ull && a <  0xA0002000ull) return int(S::FSMC_EXT);
    }
    return -1;
}

SC_MODULE(AhbMatrix), public camino_directo_if {
    static constexpr unsigned NM = unsigned(BusMaster::N_MASTERS);   // 8
    static constexpr unsigned NS = unsigned(BusSlaveId::N_SLAVES);   // 7

    // El mapa de las RAM de ESTE chip, lo primero que se construye: de él salen
    // los rangos que la matriz decodifica hacia la SRAM1, la SRAM2 y la CCM.
    // Por omisión el del F407. [mem/mem_caps.h]
    const MapaRam ram;
    // ¿Este miembro de la familia lleva bus externo? En el LQFP64 no hay dónde
    // sacarlo, y entonces los 0x6000_0000-0x9FFF_FFFF y la ventana de registros
    // del FSMC son espacio RESERVADO: tocarlos da error de bus, no un acceso
    // silencioso a un controlador que el chip no tiene.
    const bool hay_fsmc;
    // ¿Y el QUADSPI, que en el F446 comparte ese mismo puerto de esclavo?
    const bool hay_qspi;
    // Qué maestro alcanza a qué esclavo. Por omisión, la del F407.
    const Conectividad conn;

    sc_core::sc_vector<tlm_utils::simple_target_socket_tagged<AhbMatrix>>
        from_master;                       // [BusMaster]
    sc_core::sc_vector<tlm_utils::simple_initiator_socket_tagged<AhbMatrix>>
        to_slave;                          // [BusSlaveId]
    // Puerto de verificación (fase F1): permite a un banco de pruebas inyectar
    // transacciones impersonando cualquier maestro (el id se toma de AhbExt).
    // No corresponde a hardware: queda sin bindear en un uso normal.
    tlm_utils::simple_target_socket_optional<AhbMatrix> from_tb{"from_tb"};

    sc_core::sc_in<bool>   hclk{"hclk"};
    sc_core::sc_in<double> hclk_hz{"hclk_hz"};
    sc_core::sc_in<bool>   rst_n{"rst_n"};

    // --- Estadísticas (observabilidad y verificación) -----------------------
    uint64_t n_xfer[NM][NS] = {};        // transacciones concedidas
    uint64_t n_err_conn     = 0;         // rechazos por máscara de conectividad
    uint64_t n_err_decode   = 0;         // rechazos por rango reservado
    uint64_t n_err_ccm      = 0;         // intentos de alcanzar la CCM
    uint64_t n_contention   = 0;         // transacciones que esperaron a otra

    explicit AhbMatrix(sc_core::sc_module_name nm, MapaRam r = RAM_STM32F407VG,
                       bool fsmc = true, Conectividad c = CONN_STM32F407VG,
                       bool qspi = false)
        : sc_core::sc_module(nm), ram(r), hay_fsmc(fsmc), hay_qspi(qspi), conn(c),
          from_master("from_master", NM), to_slave("to_slave", NS) {
        SC_HAS_PROCESS(AhbMatrix);
        for (unsigned m = 0; m < NM; ++m) {
            from_master[m].register_b_transport(this, &AhbMatrix::bt_tagged, m);
            from_master[m].register_transport_dbg(this, &AhbMatrix::dbg_tagged, m);
        }
        from_tb.register_b_transport(this, &AhbMatrix::bt_tb);
        from_tb.register_transport_dbg(this, &AhbMatrix::dbg_tb);
        for (unsigned s = 0; s < NS; ++s) busy_until_[s] = sc_core::SC_ZERO_TIME;
    }

    // Consulta de la máscara (la usa el banco de pruebas para comprobarla).
    bool connected(BusMaster m, BusSlaveId s) const { return conn.puede(m, s); }
    // Decodificación pública (verificación y trazas).
    int decode_addr(uint64_t a) const { return decode(a); }

    // -----------------------------------------------------------------------
    // EL CAMINO DIRECTO del núcleo (bus/camino_directo.h). El SoC declara qué
    // memorias tienen atajo; `coste` es nulo si leer no cuesta más que la fase
    // de dirección. Una ventana que esta matriz no conecte con el núcleo, o que
    // no decodifique a ese esclavo, no se pone: iría por un camino que el chip
    // no tiene.
    // -----------------------------------------------------------------------
    void pon_directo_flash(uint32_t base, uint32_t size, const uint8_t* p, coste_lectura_if& coste) {
        if (!size || decode(base) != int(BusSlaveId::FLASH_ICODE) ||
            decode(uint64_t(base) + size - 1) != int(BusSlaveId::FLASH_ICODE)) return;
        if (!conn.puede(BusMaster::CORE_IBUS, BusSlaveId::FLASH_ICODE) ||
            !conn.puede(BusMaster::CORE_DBUS, BusSlaveId::FLASH_DCODE)) return;
        d_flash_ = p; d_flash_b_ = base; d_flash_n_ = size; d_coste_ = &coste;
    }
    void pon_directo_sram(BusSlaveId s, uint32_t base, uint32_t size, uint8_t* p) {
        if (!size || (s != BusSlaveId::SRAM1 && s != BusSlaveId::SRAM2)) return;
        if (decode(base) != int(s) || decode(uint64_t(base) + size - 1) != int(s)) return;
        if (!conn.puede(BusMaster::CORE_SBUS, s)) return;
        VentanaRam& v = d_ram_[s == BusSlaveId::SRAM2 ? 1 : 0];
        v.p = p; v.base = base; v.size = size; v.s = s;
    }

    bool accede(bool instr, bool escribe, uint32_t a, unsigned n,
                uint32_t& d, sc_core::sc_time& t) override {
        // La Flash: por ICode las instrucciones y por DCode los datos
        if (dentro(a, n, d_flash_b_, d_flash_n_)) {
            if (escribe) return false;            // programarla es del controlador
            const unsigned s = unsigned(instr ? BusSlaveId::FLASH_ICODE : BusSlaveId::FLASH_DCODE);
            const unsigned m = unsigned(instr ? BusMaster::CORE_IBUS : BusMaster::CORE_DBUS);
            concede(s, m, sc_core::sc_time_stamp(), t);
            d = junta(d_flash_ + (a - d_flash_b_), n);
            t += d_coste_->coste_lectura(a, n, instr);
            busy_until_[s] = sc_core::sc_time_stamp() + t;
            ++n_xfer[m][s];
            return true;
        }
        // Las SRAM: por el bus System, también las instrucciones [IR, §5.1]
        for (const VentanaRam& v : d_ram_) {
            if (!dentro(a, n, v.base, v.size)) continue;
            const unsigned s = unsigned(v.s), m = unsigned(BusMaster::CORE_SBUS);
            concede(s, m, sc_core::sc_time_stamp(), t);
            uint8_t* p = v.p + (a - v.base);
            if (escribe) for (unsigned i = 0; i < n; ++i) p[i] = uint8_t(d >> (8 * i));
            else         d = junta(p, n);
            busy_until_[s] = sc_core::sc_time_stamp() + t;
            ++n_xfer[m][s];
            return true;
        }
        return false;
    }

private:
    // La decodificación, que vive fuera del módulo (véase `decodifica_mapa`).
    int decode(uint64_t a) const {
        return decodifica_mapa(ram, hay_fsmc, a, hay_qspi);
    }

    // -----------------------------------------------------------------------
    // Transporte
    // -----------------------------------------------------------------------
    void bt_tagged(int m, tlm::tlm_generic_payload& gp, sc_core::sc_time& t) {
        route(BusMaster(m), gp, t);
    }
    void bt_tb(tlm::tlm_generic_payload& gp, sc_core::sc_time& t) {
        route(ahb_ext(gp).master, gp, t);      // el maestro lo declara el TB
    }

    void route(BusMaster mid, tlm::tlm_generic_payload& gp, sc_core::sc_time& t) {
        const unsigned m = unsigned(mid);
        AhbExt* ext = gp.get_extension<AhbExt>();
        int s = decode(gp.get_address());

        if (s == -2) {                                    // CCM desde la matriz
            ++n_err_ccm;
            gp.set_response_status(tlm::TLM_ADDRESS_ERROR_RESPONSE);
            return;
        }
        if (s < 0) {                                      // rango reservado
            ++n_err_decode;
            gp.set_response_status(tlm::TLM_ADDRESS_ERROR_RESPONSE);
            return;
        }
        // Región Code: el I-bus va a Flash-ICode, cualquier acceso de dato va a
        // Flash-DCode [IR, §5.1, §7.6].
        if (s == int(BusSlaveId::FLASH_ICODE) && mid != BusMaster::CORE_IBUS)
            s = int(BusSlaveId::FLASH_DCODE);
        if (s == int(BusSlaveId::FLASH_ICODE) && ext && !ext->instr)
            s = int(BusSlaveId::FLASH_DCODE);

        if (!conn.puede(BusMaster(m), BusSlaveId(s))) {                               // camino inexistente
            ++n_err_conn;
            gp.set_response_status(tlm::TLM_ADDRESS_ERROR_RESPONSE);
            return;
        }
        if (ext) { ext->slave = uint8_t(s); ext->wait_cycles = 0; }

        const sc_core::sc_time pen = concede(unsigned(s), m, sc_core::sc_time_stamp(), t);
        if (ext && pen > sc_core::SC_ZERO_TIME) ext->wait_cycles = uint32_t(pen / cycle());

        to_slave[unsigned(s)]->b_transport(gp, t);        // fase de datos

        busy_until_[s] = sc_core::sc_time_stamp() + t;
        ++n_xfer[m][s];
    }

    // El arbitraje del puerto de esclavo y la fase de dirección, los mismos por
    // los dos caminos. Devuelve lo que ha habido que esperar
    sc_core::sc_time concede(unsigned s, unsigned m, const sc_core::sc_time& ahora,
                             sc_core::sc_time& t) {
        sc_core::sc_time pen = sc_core::SC_ZERO_TIME;
        const sc_core::sc_time t_req = ahora + t;
        if (busy_until_[s] > t_req) {                     // colisión: esperar
            pen = busy_until_[s] - t_req;
            t += pen;
            ++n_contention;
        }
        last_granted_[s] = uint8_t(m);                    // puntero round-robin
        t += cycle();                                     // fase de dirección
        return pen;
    }

    // --- Las ventanas del camino directo ------------------------------------
    struct VentanaRam { uint8_t* p = nullptr; uint32_t base = 0, size = 0; BusSlaveId s = BusSlaveId::SRAM1; };
    VentanaRam        d_ram_[2];                          // SRAM1 y SRAM2
    const uint8_t*    d_flash_ = nullptr;
    uint32_t          d_flash_b_ = 0, d_flash_n_ = 0;     // tamaño 0: no hay atajo
    coste_lectura_if* d_coste_ = nullptr;
    // ¿Caen los `n` bytes desde `a`, todos, en la ventana?
    static bool dentro(uint32_t a, unsigned n, uint32_t base, uint32_t size) {
        const uint32_t o = a - base;                      // por debajo: enorme
        return o < size && size - o >= n;
    }
    static uint32_t junta(const uint8_t* p, unsigned n) {
        uint32_t v = 0;
        for (unsigned i = 0; i < n; ++i) v |= uint32_t(p[i]) << (8 * i);
        return v;
    }

    unsigned dbg_tagged(int m, tlm::tlm_generic_payload& gp) {
        return dbg_route(BusMaster(m), gp);
    }
    unsigned dbg_tb(tlm::tlm_generic_payload& gp) {
        return dbg_route(ahb_ext(gp).master, gp);
    }
    unsigned dbg_route(BusMaster mid, tlm::tlm_generic_payload& gp) {
        int s = decode(gp.get_address());
        if (s < 0) return 0;
        if (s == int(BusSlaveId::FLASH_ICODE) && mid != BusMaster::CORE_IBUS)
            s = int(BusSlaveId::FLASH_DCODE);
        if (!conn.puede(mid, BusSlaveId(s))) return 0;
        return to_slave[unsigned(s)]->transport_dbg(gp);
    }

    sc_core::sc_time cycle() const {
        return tabla_(hclk_hz.read(), 1);
    }

    sc_core::sc_time busy_until_[NS];
    mutable TablaCiclos tabla_;
    uint8_t          last_granted_[NS] = {};
};

} // namespace stm32
#endif // STM32_BUS_AHB_MATRIX_H
