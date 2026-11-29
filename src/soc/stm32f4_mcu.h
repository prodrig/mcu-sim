// =============================================================================
// stm32f4_mcu.h — El ADAPTADOR de un die F4 a `mcu_if`
//
// Una clase fina que envuelve al `SocF4` que ya existía —o a cualquier clase
// derivada suya, como el `Stm32F446`— y le pone la cara que `mcu_if` pide. No
// modela nada: traduce.
//
// POR QUÉ UN ADAPTADOR Y NO HACER QUE `SocF4` HEREDE DE `mcu_if`.
// Porque `SocF4` es un `sc_module` con ciento y pico submódulos, y meterle una
// herencia virtual más para que `sim` pueda llamarle por una interfaz sería
// pagar en el sitio equivocado. El adaptador se construye una vez por chip
// durante la elaboración, vive lo que vive la simulación y no interviene en
// ninguna transacción: su coste es exactamente cero.
//
// Y hay una segunda razón, que es la que de verdad manda: **el adaptador es el
// sitio donde se guarda lo que `sim` necesita y el modelo no tiene por qué
// saber**. Los cuatro índices de driver de alimentación (`d_vdd`, `d_vdda`,
// `d_nrst`, `d_bt0`) eran cuatro campos sueltos en una `struct` de `sim_main`;
// aquí son estado del adaptador, y `alimenta(true)` los usa sin que quien llama
// tenga que acordarse de ellos ni del orden.
//
// EL ORDEN DEL ARRANQUE, que es lo que esos cuatro índices esconden y conviene
// dejar escrito: primero todo a cero con NRST abajo, luego VDD y VDDA a 3,3 V,
// y **solo después** se suelta el reset. Es el orden de una placa de verdad, y
// hacerlo al revés deja al chip arrancando con la alimentación a medias.
//
// ES UNA PLANTILLA desde la fase 2, y por una razón concreta: el F446 es otra
// CLASE —`Stm32F446`, derivada de `SocF4`— y necesita el mismo adaptador. Lo
// que cambia entre los dos no es nada de lo que hay aquí: es qué se construye.
// `McuF4` existe para que `sim` pueda pedir el objeto concreto sin saber cuál
// de los dos es, que es lo que necesita para el informe final de los LEDs.
// =============================================================================
#ifndef STM32_SOC_STM32F4_MCU_H
#define STM32_SOC_STM32F4_MCU_H

#include "mcu_if.h"
#include "../top/mcu_caps.h"
#include "../top/soc_f4.h"
#include "../parts/netlist.h"
#include "../verif/image_loader.h"
#include "../common/memoria_nv.h"
#include "herramientas.h"

namespace stm32 {

// La parte de la interfaz que es común a todo lo que sea un die F4: poder
// entregar el objeto concreto. `sim` hace `dynamic_cast<McuF4*>` y, si sale,
// tiene delante un `SocF4` con todos sus submódulos.
class McuF4 : public mcu_if {
public:
    virtual SocF4& chip() = 0;
    // El descriptor de la familia STM32F4, entero. Desde T0 no es de `mcu_if`
    // -un chip de otra familia no tiene uno de estos- sino de los que lo son.
    virtual const McuCaps& caps() const = 0;
};

template <class Chip>
class AdaptadorF4 : public McuF4, public memoria_nv_if {
public:
    AdaptadorF4(const char* nm, DebugCaps dbg, const Cableado& cab,
                const McuCaps& c)
        : dut_(new Chip(nm, dbg, cab, c)), caps_(c), desc_(desc_de(c)) {
        // Los drivers con los que `sim` hace de fuente de alimentación. Se
        // registran aquí, en la elaboración, porque un `AnalogNet` no admite
        // altas con la simulación en marcha.
        //
        // VSS TAMBIÉN: la masa de la placa a 0 V, sujeta. Hasta que hubo una
        // pieza que se alimenta ENTRE dos nodos -la pantalla TFT, con su VCC
        // y su GND a los pines de la Nucleo- nadie lo echó de menos: las demás
        // tienen su masa por dentro. Sin sujetar, el GND de esa pieza se iba
        // a donde lo llevara ella misma, y no había tensión entre sus patas.
        d_vdd_  = dut_->pwr_pads.vdd.register_driver("sim_vdd");
        d_vss_  = dut_->pwr_pads.vss.register_driver("sim_vss");
        d_vdda_ = dut_->pwr_pads.vdda.register_driver("sim_vdda");
        d_nrst_ = dut_->pwr_pads.nrst.register_driver("sim_nrst");
        d_bt0_  = dut_->pwr_pads.boot0.register_driver("sim_boot0");
    }
    ~AdaptadorF4() override { delete dut_; }

    // El objeto concreto, para lo que la interfaz no cubre a propósito: el
    // informe final de los LEDs, las pruebas del banco, lo que sea que necesite
    // saber que esto es un F4 y no otra cosa.
    SocF4& chip() override { return *dut_; }

    const McuCaps& caps() const override { return caps_; }
    const McuDesc& desc() const override { return desc_; }
    std::vector<congela::Nucleo> nucleos() override {
        return {dut_->core.nucleo_congelable(std::string(dut_->name()) + ".core")};
    }
    // B2: la tabla AF del PinMux. Sin nombres: el F4 registra señales, y la
    // clave para contrastar con Open Pin Data es el número de AF
    InventarioPines inventario_pines() override {
        InventarioPines inv;
        inv.hay = true;
        const std::string chip = dut_->name();
        dut_->pinmux.recorre_af([&](unsigned p, unsigned i, uint8_t af, const AfEndpoint& ep) {
            FuncionDePin f;
            f.puerto = p; f.pin = i; f.modo = af;
            if (ep.nombre) f.nombre = ep.nombre;
            f.senal = senal_de(ep, chip);
            inv.fijas.push_back(f);
        });
        // Las adicionales: las que el periférico toma sin número de AF
        dut_->pinmux.recorre_adicionales([&](const PinMux::Adicional& a) {
            FuncionDePin f;
            f.puerto = a.port; f.pin = a.pin;
            f.nombre = a.nombre;
            f.senal = senal_sin_chip(a.senal, chip);
            inv.fijas.push_back(f);
        });
        return inv;
    }
    std::vector<std::string> limitaciones() const override {
        return dut_->limitaciones();
    }

    void registra_nodos(const std::string& prefijo, NodeMap& n) override {
        n.registra_mcu(prefijo, dut_->pinmux, dut_->pwr_pads);
    }
    analog_net_if& nodo_analogico(unsigned puerto, unsigned pin) override {
        return dut_->pinmux.analog(puerto, pin);
    }

    // El apagado deja NRST a masa: un chip sin alimentación no está «en reset»,
    // está sin alimentación, y el pin lo refleja.
    void alimenta(bool encendido) override {
        if (encendido) {
            dut_->pwr_pads.vdd.set_drive(d_vdd_,  3.3f, 0.1f);
            dut_->pwr_pads.vdda.set_drive(d_vdda_, 3.3f, 0.1f);
            dut_->pwr_pads.vss.set_drive(d_vss_, 0.0f, 0.1f);
        } else {
            dut_->pwr_pads.vdd.set_drive(d_vdd_,  0.0f, 1.0f);
            dut_->pwr_pads.vdda.set_drive(d_vdda_, 0.0f, 1.0f);
            // BOOT0 abajo por resistencia: arranque desde la Flash de usuario.
            dut_->pwr_pads.boot0.set_drive(d_bt0_, 0.0f, 10e3f);
            reset_pin(true);
        }
    }
    void reset_pin(bool activo) override {
        if (activo) dut_->pwr_pads.nrst.set_drive(d_nrst_, 0.0f, 100.0f);
        else        dut_->pwr_pads.nrst.set_hiz(d_nrst_);
    }

    // La Flash principal, la OTP y los bytes de opción, para `contenido`
    // (common/memoria_nv.h). La OTP, en 0x1FFF_7800 con sus bytes de bloqueo,
    // sin lo que esté a 0xFF. Los bytes de opción, en su bloque de 0x1FFF_C000
    // (mem/flash_if.h: bloque_de_optcr), con la referencia de fábrica: no
    // salen si nadie los ha programado
    memoria_nv_if* memoria_nv() override { return this; }
    std::vector<RegionNv> regiones_nv() const override {
        const MapaFlash& m = dut_->flash.mapa;
        std::vector<RegionNv> r{RegionNv::borrada("Flash", caps_.memoria.flash.base,
                                                  caps_.memoria.flash.size)};
        if (m.otp_size) r.push_back(RegionNv::borrada("OTP", m.otp_base, m.otp_size));
        r.push_back(RegionNv::con_referencia("bytes de opcion", m.opt_base, dut_->flash.ob_de_fabrica()));
        return r;
    }
    bool en_flash(uint32_t a) const {
        return a >= caps_.memoria.flash.base && a - caps_.memoria.flash.base < caps_.memoria.flash.size;
    }
    bool en_ob(uint32_t a) const {
        const MapaFlash& m = dut_->flash.mapa;
        return a >= m.opt_base && a - m.opt_base < m.opt_size;
    }
    bool en_otp(uint32_t a) const {
        const MapaFlash& m = dut_->flash.mapa;
        return a >= m.otp_base && a - m.otp_base < m.otp_size;
    }
    bool lee_nv(uint32_t a, uint8_t& v) override {
        return (en_flash(a) || en_otp(a) || en_ob(a)) && dut_->flash.peek_byte(a, v);
    }
    bool escribe_nv(uint32_t a, uint8_t v) override {
        return (en_flash(a) || en_otp(a) || en_ob(a)) && dut_->flash.poke_byte(a, v);
    }
    // El fichero llega con NRST abajo, después del reset de alimentación que
    // habría cargado los bytes de opción en OPTCR: se cargan ahora
    std::vector<std::string> tras_cargar_nv(std::string&) override {
        dut_->flash.recarga_opciones();
        const uint8_t r = dut_->flash.rdp();
        if (r == 0xAA) return {};
        return {std::string("RDP en el nivel ") + (r == 0xCC ? "2" : "1") +
                ": el modelo del F4 no lo aplica -ni cierra la Flash al depurador ni lo "
                "apaga-, pero se guarda. --restore-rdp lo devuelve al de fabrica"};
    }
    bool tiene_otp() const override { return dut_->flash.mapa.otp_size != 0; }
    std::string restablece_otp() override {
        const auto n = dut_->flash.restablece_otp();
        if (n.first == 0 && n.second == 0) return std::string();
        return "la OTP a la de fabrica (todo a 0xFF): " + std::to_string(n.first) +
               " bytes programados y " + std::to_string(n.second) + " bloques bloqueados. Es "
               "--restore-otp: el chip no la borra nunca";
    }
    bool tiene_rdp() const override { return true; }
    std::string restablece_rdp() override {
        const uint8_t r = dut_->flash.rdp();
        if (r == 0xAA) return std::string();
        dut_->flash.restablece_rdp();
        dut_->flash.recarga_opciones();
        return std::string("RDP del nivel ") + (r == 0xCC ? "2" : "1") +
               " al de fabrica (0xAA, nivel 0), sin borrar la Flash: es --restore-rdp, no lo "
               "que haria el chip";
    }

    bool carga_firmware(const std::string& ruta) override {
        ImageLoader ld(*dut_);
        return ld.load_file(ruta.c_str(), caps_.memoria.flash.base) > 0;
    }

    // Sin firmware: un vector de reset que apunta a un `wfe` en bucle. Las dos
    // direcciones salen del DESCRIPTOR y no de constantes globales, que es lo
    // que hace que esto valga igual para un chip con otra Flash u otra SRAM.
    //   0xE7FD BF20 = `wfe` seguido de `b .-2`, en Thumb.
    void aparca_en_wfe() override {
        ImageLoader ld(*dut_);
        const MapaRam& r = caps_.memoria.ram;
        ld.write_reset_vector(r.sram1_base + r.sram1_size,
                              caps_.memoria.flash.base + 0x100u);
        ld.poke32(caps_.memoria.flash.base + 0x100u, 0xE7FDBF20u);
    }

    void set_ondas_reloj(bool on) override { dut_->rcc.set_internal_waveforms(on); }

    herramienta_if* herramienta() override { return &HerramientaStm32::f4(); }
    void herramienta_interno(herramienta_if* h) override { if (dut_->core.gdb) dut_->core.gdb->pon_herramienta(h); }
    bool tiene_gdb_interno() const override { return dut_->core.gdb != nullptr; }
    void gdb_interno(bool activo, bool traza) override {
        if (!dut_->core.gdb) return;          // en modo `pines` no hay: no-op
        dut_->core.gdb->set_verbose(traza);
        dut_->core.gdb->set_enabled(activo);
    }

private:
    Chip*   dut_;
    McuCaps caps_;
    McuDesc desc_;
    int d_vdd_ = -1, d_vdda_ = -1, d_vss_ = -1, d_nrst_ = -1, d_bt0_ = -1;
};

// El die desnudo es lo que montan los once del F405/407.
using Stm32F4Mcu = AdaptadorF4<SocF4>;

// La familia entera, con un solo creador: los once miembros son la MISMA clase
// con distintos descriptores. El F446 es otro `REGISTRA_MCU` con otra clase,
// y está en `soc/stm32f446.h`.
REGISTRA_MCU(STM32F4, [](const char* nm, DebugCaps d, const Cableado& c,
                         const McuDesc& desc) -> mcu_if* {
    return new Stm32F4Mcu(nm, d, c, *static_cast<const McuCaps*>(desc.propio));
});

} // namespace stm32
#endif // STM32_SOC_STM32F4_MCU_H
