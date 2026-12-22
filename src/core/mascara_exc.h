// =============================================================================
// mascara_exc.h — Un conjunto de excepciones, en palabras de 64 bits
//
// Lo que guarda el NVIC de cada excepción que es un sí o un no: pendiente y
// activa. Se usa como un `std::vector<bool>` (`m[e]`, `m[e] = true`), y además
// responde sin recorrerlo a las dos preguntas que el núcleo hace ANTES DE CADA
// INSTRUCCIÓN: si hay alguna (`alguna`), y cuáles (`cada`, de menor a mayor
// número, que es el orden en que las compara el arbitraje).
//
// Con `std::vector<bool>` eran dos vueltas a las 98-150 excepciones por
// instrucción, casi siempre para contestar «ninguna»: el 44 % del tiempo de
// anfitrión de la práctica de la pantalla TFT.
// [doc/analisis_mejoras_spi_i2c.md, §3.1 y §5.1]
//
// El tamaño es el máximo de la arquitectura y no el del chip: 16 del sistema y
// 240 líneas externas [ARMv7-M, B1.5.2], que son cuatro palabras justas.
// =============================================================================
#ifndef STM32_CORE_MASCARA_EXC_H
#define STM32_CORE_MASCARA_EXC_H

#include <cstdint>

namespace stm32 {

class MascaraExc {
public:
    static constexpr unsigned MAX = 256;       // 16 + 240

    // Lo que devuelve `m[e]` para poder escribirlo, como el de vector<bool>
    class Ref {
    public:
        Ref(uint64_t& p, uint64_t b) : p_(p), b_(b) {}
        Ref(const Ref&) = default;
        operator bool() const { return (p_ & b_) != 0; }
        Ref& operator=(bool v) { if (v) p_ |= b_; else p_ &= ~b_; return *this; }
        Ref& operator=(const Ref& o) { return *this = bool(o); }
    private:
        uint64_t& p_;
        uint64_t  b_;
    };

    Ref  operator[](unsigned e)       { return Ref(w_[e >> 6], uint64_t(1) << (e & 63u)); }
    bool operator[](unsigned e) const { return (w_[e >> 6] >> (e & 63u)) & 1u; }

    bool alguna() const { return (w_[0] | w_[1] | w_[2] | w_[3]) != 0; }
    unsigned cuantas() const {
        unsigned n = 0;
        cada([&n](unsigned) { ++n; });
        return n;
    }
    // f(e) con cada una que está, de menor a mayor. `f` no debe tocar la máscara
    template <class F> void cada(F f) const {
        for (unsigned k = 0; k < PALABRAS; ++k)
            for (uint64_t x = w_[k]; x; x &= x - 1)
                f(64u * k + unsigned(__builtin_ctzll(x)));
    }
    void vacia() { for (uint64_t& x : w_) x = 0; }

private:
    static constexpr unsigned PALABRAS = MAX / 64;
    uint64_t w_[PALABRAS] = {};
};

} // namespace stm32
#endif // STM32_CORE_MASCARA_EXC_H
