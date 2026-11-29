// =============================================================================
// stm32f3_mcu.h — El ADAPTADOR del STM32F303 a `mcu_if`, y su alta en la
// factoría (fase S1)
//
// Lo que cambia frente al de los F4 es solo lo que el chip es: los nodos son
// los de siempre de un STM32 (`PinMux` y `PowerPads`: PA0..PF10, VDD, NRST,
// BOOT0...), y la sonda va a PA14/PA13 como en el F4; el firmware va a la
// Flash en 0x0800_0000, en los formatos que el cargador sabe leer (ELF, Intel
// HEX y binario, éste a la base de la Flash).
//
// La familia que despacha la factoría es "STM32F3". [soc/mcu_if.h]
// =============================================================================
#ifndef STM32_SOC_STM32F3_STM32F3_MCU_H
#define STM32_SOC_STM32F3_STM32F3_MCU_H

#include <cstdio>
#include "../mcu_if.h"
#include "stm32f303.h"
#include "../../parts/netlist.h"
#include "../../common/imagen_fw.h"
#include "../../common/memoria_nv.h"
#include "../../parts/puente_usb.h"
#include "../herramientas.h"
#include <memory>

namespace stm32 {

class McuF3 : public mcu_if, public memoria_nv_if {
public:
    McuF3(const char* nm, DebugCaps dbg, const Cableado& cab, const McuDesc& d)
        : chip_(new SocF3(nm, dbg, cab, *static_cast<const F3Caps*>(d.propio))), desc_(d) {
        d_vdd_  = chip_->pwr_pads.vdd.register_driver("sim_vdd");
        d_vss_  = chip_->pwr_pads.vss.register_driver("sim_vss");
        d_vdda_ = chip_->pwr_pads.vdda.register_driver("sim_vdda");
        d_nrst_ = chip_->pwr_pads.nrst.register_driver("sim_nrst");
        d_bt0_  = chip_->pwr_pads.boot0.register_driver("sim_boot0");
    }
    ~McuF3() override { puente_usb_.reset(); delete chip_; }

    SocF3& chip() { return *chip_; }

    // La Flash principal y los bytes de opción, para `contenido`
    // (common/memoria_nv.h). Los bytes de opción van en su bloque de
    // 0x1FFF_F800, con su complemento, como los vuelca STM32CubeProgrammer; su
    // referencia es la de fábrica, y no salen si nadie los ha programado. La
    // memoria de sistema es ROM: no se guarda
    memoria_nv_if* memoria_nv() override { return this; }
    std::vector<RegionNv> regiones_nv() const override {
        return {RegionNv::borrada("Flash", chip_->flash.mem_base(), chip_->flash.size()),
                RegionNv::con_referencia("bytes de opcion", chip_->flash.ob_base(),
                                         FlashF1::ob_de_fabrica())};
    }
    bool es_ob(uint32_t a) const {
        return a >= chip_->flash.ob_base() && a - chip_->flash.ob_base() < FlashF1::OB_BYTES;
    }
    bool lee_nv(uint32_t a, uint8_t& v) override {
        if (es_ob(a)) return chip_->flash.lee_ob(a - chip_->flash.ob_base(), v);
        if (!chip_->flash.es_flash(a)) return false;
        v = uint8_t(chip_->flash.peek32(a));
        return true;
    }
    bool escribe_nv(uint32_t a, uint8_t v) override {
        if (es_ob(a)) return chip_->flash.escribe_ob(a - chip_->flash.ob_base(), v);
        return chip_->flash.poke8(a, v);
    }
    // El fichero llega con NRST abajo, después del reset de alimentación que
    // habría cargado los bytes de opción: se cargan ahora, como lo haría él
    std::vector<std::string> tras_cargar_nv(std::string&) override {
        recarga_opciones();
        return avisos_rdp();
    }
    bool tiene_rdp() const override { return true; }
    std::string restablece_rdp() override {
        const unsigned n = nivel();
        if (chip_->flash.ob_half(0) == 0x55AAu) return std::string();
        chip_->flash.restablece_rdp();
        recarga_opciones();
        return "RDP del nivel " + std::to_string(n) + " al de fabrica (0xAA, nivel 0), sin borrar "
               "la Flash: es --restore-rdp, no lo que haria el chip";
    }
    const McuDesc& desc() const override { return desc_; }
    std::vector<congela::Nucleo> nucleos() override {
        return {chip_->core.nucleo_congelable(std::string(chip_->name()) + ".core")};
    }
    std::vector<std::string> limitaciones() const override { return chip_->limitaciones(); }
    // B2: la tabla AF del PinMux, con el nombre de cada función: la tabla del
    // F3 sale de Open Pin Data (gen_pines.py)
    InventarioPines inventario_pines() override {
        InventarioPines inv;
        inv.hay = true;
        const std::string chip = chip_->name();
        chip_->pinmux.recorre_af([&](unsigned p, unsigned i, uint8_t af, const AfEndpoint& ep) {
            FuncionDePin f;
            f.puerto = p; f.pin = i; f.modo = af;
            if (ep.nombre) f.nombre = ep.nombre;
            f.senal = senal_de(ep, chip);
            inv.fijas.push_back(f);
        });
        // Los otros nombres de lo que ya hay en una ranura
        chip_->pinmux.recorre_otros_nombres([&](const PinMux::OtroNombre& o) {
            FuncionDePin f;
            f.puerto = o.port; f.pin = o.pin; f.modo = o.af;
            f.nombre = o.nombre;
            f.senal = senal_sin_chip(o.senal, chip);
            inv.fijas.push_back(f);
        });
        // Las adicionales: las que el periférico toma sin número de AF
        chip_->pinmux.recorre_adicionales([&](const PinMux::Adicional& a) {
            FuncionDePin f;
            f.puerto = a.port; f.pin = a.pin;
            f.nombre = a.nombre;
            f.senal = senal_sin_chip(a.senal, chip);
            inv.fijas.push_back(f);
        });
        return inv;
    }

    void registra_nodos(const std::string& prefijo, NodeMap& n) override {
        n.registra_mcu(prefijo, chip_->pinmux, chip_->pwr_pads);
    }
    analog_net_if& nodo_analogico(unsigned puerto, unsigned pin) override {
        return chip_->pinmux.analog(puerto, pin);
    }

    void alimentacion_externa(bool si) override { externa_ = si; }
    void alimenta(bool on) override {
        if (externa_) chip_->pwr_pads.vdd.set_hiz(d_vdd_);
        if (on) {
            if (!externa_) chip_->pwr_pads.vdd.set_drive(d_vdd_, 3.3f, 0.1f);
            chip_->pwr_pads.vdda.set_drive(d_vdda_, 3.3f, 0.1f);
            chip_->pwr_pads.vss.set_drive(d_vss_, 0.0f, 0.1f);
        } else {
            if (!externa_) chip_->pwr_pads.vdd.set_drive(d_vdd_, 0.0f, 1.0f);
            chip_->pwr_pads.vdda.set_drive(d_vdda_, 0.0f, 1.0f);
            // BOOT0 abajo por resistencia: arranque desde la Flash. Una placa
            // que lo quiera alto (la Discovery con SB19 abierto) lo pone ella.
            chip_->pwr_pads.boot0.set_drive(d_bt0_, 0.0f, 10e3f);
            reset_pin(true);
        }
    }
    // La tension de VDD (y VDDA) desde el banco: para el PVD (S3)
    void tension(double v) {
        if (!externa_) chip_->pwr_pads.vdd.set_drive(d_vdd_, float(v), 0.1f);
        chip_->pwr_pads.vdda.set_drive(d_vdda_, float(v), 0.1f);
    }
    void reset_pin(bool activo) override {
        if (activo) chip_->pwr_pads.nrst.set_drive(d_nrst_, 0.0f, 100.0f);
        else        chip_->pwr_pads.nrst.set_hiz(d_nrst_);
    }
    // BOOT0 desde el banco: alto con poca resistencia, o suelto (vuelve a la
    // resistencia a masa del adaptador)
    void boot0(bool alto) {
        if (alto) chip_->pwr_pads.boot0.set_drive(d_bt0_, 3.3f, 100.0f);
        else      chip_->pwr_pads.boot0.set_drive(d_bt0_, 0.0f, 10e3f);
    }

    bool carga_firmware(const std::string& ruta) override {
        std::vector<TrozoFw> t;
        std::string e;
        switch (formato_fw(ruta)) {
            case FormatoFw::Elf:      e = lee_elf(ruta, t);  break;
            case FormatoFw::IntelHex: e = lee_ihex(ruta, t); break;
            case FormatoFw::TiTxt:    e = "el formato TI-TXT es de los MSP432"; break;
            case FormatoFw::Bin: {
                std::FILE* f = std::fopen(ruta.c_str(), "rb");
                if (!f) { e = "no se puede leer " + ruta; break; }
                TrozoFw tr; tr.dir = f3::FLASH_B;
                int c;
                while ((c = std::fgetc(f)) != EOF) tr.datos.push_back(uint8_t(c));
                std::fclose(f);
                t.push_back(std::move(tr));
                break;
            }
        }
        if (!e.empty()) { std::fprintf(stderr, "  [fw] %s\n", e.c_str()); return false; }
        for (const TrozoFw& x : t)
            for (size_t i = 0; i < x.datos.size(); ++i)
                if (!chip_->poke8(uint32_t(x.dir + i), x.datos[i])) {
                    std::fprintf(stderr, "  [fw] %s: 0x%08X no es ni Flash, ni SRAM ni CCM del "
                                 "%s\n", ruta.c_str(), unsigned(x.dir + i), desc_.nombre);
                    return false;
                }
        return true;
    }
    // Sin firmware: un vector de reset que apunta a un `wfe` en bucle
    void aparca_en_wfe() override {
        auto w32 = [&](uint32_t a, uint32_t v) {
            for (unsigned i = 0; i < 4; ++i) chip_->poke8(a + i, uint8_t(v >> (8 * i)));
        };
        w32(f3::FLASH_B + 0, f3::SRAM_B + chip_->mcu.sram_size);
        w32(f3::FLASH_B + 4, (f3::FLASH_B + 0x200u) | 1u);
        w32(f3::FLASH_B + 0x200u, 0xE7FDBF20u);
    }
    void set_ondas_reloj(bool on) override { chip_->set_ondas(on); }
    // La secuencia del FPEC para el `load` de GDB por los pines (S2)
    programador_nv_if* programador() override { return &ProgramadorF3::el(); }
    // El USB de usuario (S6): un PC en D+ (PA12) y D- (PA11) que enumera el
    // CDC-ACM del firmware y lo lleva a un canal serie (parts/puente_usb.h),
    // como `--usb` en el MSP432E4
    bool admite_opcion(const std::string& clave) const override {
        return clave == "usb" && chip_->mcu.tiene(F3A_USB);
    }
    std::string opcion(const std::string& clave, const std::string& valor) override {
        if (clave == "usb") {
            if (!chip_->mcu.tiene(F3A_USB)) return std::string(chip_->mcu.nombre) + " no tiene USB";
            const serie::Destino d = serie::parsea(valor);
            if (!d.valido) return d.error;
            if (puente_usb_) return "el USB ya tiene su puente";
            puente_usb_.reset(new PuenteUsbCdc(chip_->pinmux.analog(0, 12), chip_->pinmux.analog(0, 11),
                                               &chip_->usb, d));
            puente_usb_->controlador().pausa_control_us = PAUSA_CONTROL_US;
            return puente_usb_->error();
        }
        return mcu_if::opcion(clave, valor);
    }
    std::string describe_opcion(const std::string& clave) const override {
        if (clave == "usb") return puente_usb_ ? puente_usb_->describir() : "";
        return "";
    }
    PuenteUsbCdc* puente_usb() { return puente_usb_.get(); }
    // Lo que el PC de `--usb` deja entre dos transferencias de control: una
    // microtrama (parts/puente_usb.h, ControladorUsb::pausa_control_us)
    static constexpr double PAUSA_CONTROL_US = 125.0;
    herramienta_if* herramienta() override { return &HerramientaStm32::f3(); }
    void herramienta_interno(herramienta_if* h) override { if (chip_->core.gdb) chip_->core.gdb->pon_herramienta(h); }
    bool tiene_gdb_interno() const override { return chip_->core.gdb != nullptr; }
    void gdb_interno(bool activo, bool traza) override {
        if (!chip_->core.gdb) return;
        chip_->core.gdb->set_verbose(traza);
        chip_->core.gdb->set_enabled(activo);
    }

private:
    void recarga_opciones() {
        if (chip_->rcc.al_cargar_opciones) chip_->rcc.al_cargar_opciones();
        else chip_->flash.recarga_opciones();
    }
    unsigned nivel() const { const unsigned n = chip_->flash.nivel_rdp(); return n == 3 ? 2 : n; }
    std::vector<std::string> avisos_rdp() const {
        const unsigned n = nivel();
        if (n == 1)
            return {"RDP en el nivel 1: el cargador de sistema contesta NACK. Volver al 0 borra "
                    "la Flash, como en el chip; --restore-rdp lo devuelve al de fabrica sin borrarla"};
        if (n == 2)
            return {"RDP en el NIVEL 2: el chip no deja borrar los bytes de opcion ni bajarlo, "
                    "nunca. --restore-rdp lo devuelve al de fabrica (salida de emergencia del "
                    "simulador)"};
        return {};
    }
    SocF3*  chip_;
    std::unique_ptr<PuenteUsbCdc> puente_usb_;
    McuDesc desc_;
    int d_vdd_ = -1, d_vss_ = -1, d_vdda_ = -1, d_nrst_ = -1, d_bt0_ = -1;
    bool externa_ = false;
};

REGISTRA_MCU(STM32F3, [](const char* nm, DebugCaps d, const Cableado& c,
                         const McuDesc& desc) -> mcu_if* {
    return new McuF3(nm, d, c, desc);
});

} // namespace stm32
#endif // STM32_SOC_STM32F3_STM32F3_MCU_H
