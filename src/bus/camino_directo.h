// =============================================================================
// camino_directo.h — El núcleo, a la Flash y a la SRAM, sin transacción TLM
//
// Casi todos los accesos del núcleo son buscar una instrucción en la Flash
// o leer y escribir una variable. Por el camino completo, cada uno cruza el
// router del núcleo, un socket, la matriz, otro socket y la memoria, con su
// tlm_generic_payload, para acabar copiando cuatro bytes.
//
// Esto es un ATAJO, NO OTRO MODELO: quien lo implementa -la matriz- anota lo
// mismo que anotaría la transacción. La espera si el puerto está ocupado, la
// fase de dirección, el coste de la Flash por SU caché (el ART se consulta y se
// llena igual) y los contadores. Lo que no sabe hacer lo dice, y va por el
// camino de siempre: el alias de 0x0, el bit-banding, los periféricos, la CCM,
// un acceso que se sale de la memoria, escribir en la Flash y los exclusivos.
//
// El DMA, el depurador y los demás maestros siguen por sus sockets: ven la
// misma memoria, porque es la misma, y las mismas esperas.
// [P-05 y P-29 de doc/todo.md; doc/analisis_mejoras_spi_i2c.md, §5.2]
// =============================================================================
#ifndef STM32_BUS_CAMINO_DIRECTO_H
#define STM32_BUS_CAMINO_DIRECTO_H

#include <systemc>
#include <cstdint>

namespace stm32 {

// Lo que ve el núcleo. `accede` devuelve false, sin haber tocado nada, si ese
// acceso tiene que ir por el bus; si no, lo hace entero: el dato en `d` y en
// `t`, que entra a cero, lo que ha costado.
class camino_directo_if {
public:
    virtual ~camino_directo_if() = default;
    virtual bool accede(bool instr, bool escribe, uint32_t a, unsigned n,
                        uint32_t& d, sc_core::sc_time& t) = 0;
};

// Una memoria que cobra por leer: la Flash, con su ART. La SRAM no cuesta más
// que la fase de dirección, y no lo necesita.
class coste_lectura_if {
public:
    virtual ~coste_lectura_if() = default;
    virtual sc_core::sc_time coste_lectura(uint32_t a, unsigned n, bool instr) = 0;
};

} // namespace stm32
#endif // STM32_BUS_CAMINO_DIRECTO_H
