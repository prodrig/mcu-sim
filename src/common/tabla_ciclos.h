// =============================================================================
// tabla_ciclos.h — De ciclos de reloj a tiempo, sin dividir cada vez
//
// El modelo LT anota el coste de cada acceso en ciclos, y convertirlo a tiempo
// es una división en coma flotante y un redondeo a picosegundos: tres o cuatro
// por instrucción. Aquí se hacen una vez por frecuencia, para los números de
// ciclos pequeños, que son casi todos; los demás se calculan como siempre.
//
// Da EXACTAMENTE lo mismo que la cuenta: cada entrada es esa cuenta, y no la
// de un ciclo sumada n veces, que con 100 MHz es igual y con 168 no.
// [doc/analisis_mejoras_spi_i2c.md, §5.2]
// =============================================================================
#ifndef STM32_COMMON_TABLA_CICLOS_H
#define STM32_COMMON_TABLA_CICLOS_H

#include <systemc>

namespace stm32 {

class TablaCiclos {
public:
    // `sin_reloj`: lo que dura un ciclo con la frecuencia a cero
    explicit TablaCiclos(const sc_core::sc_time& sin_reloj = sc_core::SC_ZERO_TIME)
        : sin_reloj_(sin_reloj) {}

    // `n` ciclos a `hz`
    sc_core::sc_time operator()(double hz, unsigned n) {
        if (n >= N) return cuenta(hz, n);
        if (hz != hz_) {
            hz_ = hz;
            for (unsigned i = 0; i < N; ++i) t_[i] = cuenta(hz, i);
        }
        return t_[n];
    }

private:
    static constexpr unsigned N = 32;
    sc_core::sc_time sin_reloj_;
    double           hz_ = -1.0;          // ninguna frecuencia es negativa
    sc_core::sc_time t_[N];

    sc_core::sc_time cuenta(double hz, unsigned n) const {
        return hz > 0.0 ? sc_core::sc_time(double(n) * 1.0e12 / hz, sc_core::SC_PS)
                        : double(n) * sin_reloj_;
    }
};

} // namespace stm32
#endif // STM32_COMMON_TABLA_CICLOS_H
