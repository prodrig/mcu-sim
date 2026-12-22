# Acelerar la simulación: SPI, I2C y lo que de verdad cuesta

Sistema de referencia: `ssee_practica2b_sg90.xml` (NUCLEO-F446RE, barra de 8
LEDs, FT232RL, SG90, KY-040 y TFT 128x160 con ST7735S por SPI3) con
`idetest/practica2b/Debug/practica2b.elf`. Código: `090f69ca` más los cambios
locales sin confirmar. Fecha: 22-12-2026.

**Estado: hechas las fases 1 y 2 (rutas A y B)**, en la rama `mejoras_spi_i2c`;
la ruta H, hecha en `idetest/practica2b`; lo demás, sin empezar. Las cifras de «medido» salen de prototipos hechos en una copia
aparte y desechables, salvo las de §5.1 y §5.2, que son del código definitivo.

---

## 1. Resumen

1. **Sí, se puede hacer con SPI e I2C lo mismo que con el USB**: pasar bytes
   entre el periférico y la pieza en vez de mover los pines. En el prototipo,
   la pantalla acaba con la misma imagen y el firmware ejecuta el mismo número
   de instrucciones.
2. **Pero en esta práctica el SPI no es lo que más cuesta.** El 77 % del
   tiempo se va en la CPU simulada, y **el 44 % en un solo punto**: antes de cada
   instrucción, el NVIC recorre dos veces la lista entera de excepciones
   (`Scs::execution_priority` y `Scs::pending_exception`).
3. **Con todo junto, 8 veces más rápido**: los 8 s simulados pasan de 43,0 s a
   unos 5,3 s. De ir 5,4 veces más lento que el **tiempo simulado** a ir 1,5
   veces más rápido. No es lo mismo que la placa: el modelo cuenta ciclos de
   más (P-02, §3.5).
4. **La mayor parte se gana sin perder detalle.** Las mejoras exactas dejan los
   43,0 s en 12,3 s. El SPI por bytes pone el resto.

**Recomendación:** primero las rutas exactas A, B y C (4,5-7,5 jornadas) y después
el SPI por bytes, D (6-9 jornadas). El I2C, E, solo cuando haya una práctica
que lo pida.

| Ruta | Pierde detalle | Efecto | Esfuerzo (jornadas) | Veredicto |
| :--- | :---: | :--- | ---: | :--- |
| **A.** NVIC sin recorrer la lista | no | **43,0 → 20,2 s**, medido | 1-2 | **Hecha** (§5.1) |
| **B.** Accesos a memoria sin el camino TLM completo | no | **20,2 → 12,3 s**, medido | 3-5 | **Hecha** (§5.2) |
| **C.** Compilar con `-O3 -march=native` | no | -20 % en la práctica, nada en `tft_demo`, medido | 0,5 | Hacer, sin `-march` en lo que se publica |
| **D.** SPI por bytes | sí, acotado | **12,3 → 5,3 s**; en `tft_demo`, **2,13 → 0,12 s**, medido (si se acepta que LD2, en SCK, no parpadee: §6.1) | 6-9 | **Hacer después** |
| **E.** I2C por bytes | sí, acotado | como mucho la mitad, estimado | 6-9 | Aplazar |
| **F.** Cadena pad → GPIO → EXTI más barata | no | 10-15 % sobre A+B, estimado | 2-4 | Opcional |
| **G.** Instrucciones ya decodificadas | no | 1,3-2 veces en la CPU, estimado | 8-15 | Más adelante |
| **H.** Firmware: muchos píxeles por llamada, o DMA | no | sobre A+B, **7,6 → 5,4 s**; el menú sale a los 2,4 s simulados y no a los 6,2, medido | 0,5 | **Hecha** en la práctica (§8) |
| Quantum mayor, SPI sin tiempo, PGO, hilos, HAL sustituida | — | §7 | — | **Descartar** |

---

## 2. Cómo se ha medido

* **Dónde.** Las tablas de los §3 a §6, salvo que se diga otra cosa, en la
  máquina de trabajo (i7-1165G7), en una máquina virtual Linux: GCC 11.4, `-O2`,
  SystemC 3.0.1. Las de compilación (§5.3) e I2C (§6.2), en otra máquina, con
  GCC 13.3: compárense solo entre sí.
* **Qué.** El tiempo de anfitrión que dice `mcu-sim`, sin ventana y con los
  puertos serie en memoria. En las ventanas de 1500 y 600 ms, el mejor de tres;
  en las de 8 s, una ejecución (dos en la última fila: 5,7 y 4,9 s).
* **Perfil.** Una muestra por milisegundo de CPU, con la función y el proceso
  de SystemC en curso.
* **Qué se comprobó.** Un resumen (FNV-1a) de la imagen final, los píxeles, las
  instrucciones ejecutadas y los deltas. El original no imprime el resumen ni
  las instrucciones: con él se comparan píxeles, órdenes y deltas, y el
  prototipo con todo apagado hace de referencia de lo demás.
* **Ruido.** El tiempo varía un 10-20 % entre ejecuciones. Los deltas también
  varían en unas unidades de 37 millones con el mismo binario y la misma carga.
* **En Windows.** El original, los mismos 8 s sin ventana: **23,1 s** (37 499 117
  deltas), 2,9 veces más lento que el tiempo simulado. Es casi la mitad que en
  la máquina virtual: **valen las proporciones entre variantes, no los segundos**.
  **Con `mcu-sim-gui`, a ritmo libre, básicamente lo mismo**: la ventana no es
  el cuello.

**Lo que no se ha medido:** los prototipos en Windows, ni las suites de
verificación con los de las rutas B y D. En Windows,
SystemC cambia de hilo con *fibers*, así que las proporciones también pueden
ser otras; la fase 0 lo mide.

---

## 3. Dónde se va el tiempo

Perfil de 2,5 s simulados, casi todo dibujo, con el código original:

| Quién | Parte |
| :--- | ---: |
| **La CPU** (`core.cpu.exec_proc`) | **76,7 %** |
| — de ella, recorrer las excepciones | *44,4 %* |
| El planificador de SystemC | 9,4 % |
| Pads, `PinMux`, GPIO y EXTI | ~11 % |
| El SPI3 | ~1,8 % |
| La pantalla (`Tft128x160.entradas`) | 0,5 % |

La pantalla en sí no cuesta nada. Lo que cuesta del SPI es lo que
**despierta** cada flanco.

### 3.1 La CPU: dos recorridos por instrucción

`Cpu::exec_proc` llama a `check_exceptions()` antes de cada instrucción
(`core/cpu.h`). Esta llama a `execution_priority()`, que recorre todas las
excepciones buscando las activas, y a `pending_exception()`, que las recorre
otra vez buscando las pendientes. Son unas cien posiciones de `std::vector<bool>`
por vuelta, y casi siempre la respuesta es «nada».

Es la misma familia de fallo que encontró `coste_simulacion.md`: preguntar todo
el tiempo en vez de enterarse. Allí estaba en el sueño del núcleo; aquí, en el
núcleo despierto.

### 3.2 El firmware pide mucha CPU por píxel

`ST7735_FillRectangle` llama a `HAL_SPI_Transmit` **una vez por píxel**, en un
binario Debug. En 8 s simulados son 99 872 píxeles y 38,4 millones de
instrucciones: unas **380 por píxel**.

Un píxel son 16 bits a 3,125 MHz, 5,1 µs de cable, pero tarda unos 50 µs. **El
cable es la décima parte**; el resto es la HAL. Por eso acelerar solo el SPI no
arregla esta práctica.

### 3.3 Un byte por el SPI: 160 deltas

Cada flanco de SCK recorre esta cadena:

```text
SpiBase → pub_proc → PinMux → Pad (con su retardo) → AnalogNet
   ├→ Tft128x160.entradas
   └→ el propio Pad → GpioPort (16 pines) → Exti (23 líneas) → ...
                    → PinMux → sck_in → los esclavos SPI e I2S
```

La rama de abajo es real —un pad en función alternativa sigue leyéndose por el
IDR— pero nadie la mira. Medido: **160 deltas y unos 35 µs de anfitrión por
byte**.

### 3.4 El caso contrario: `tft_demo`

`placas/nucleo_f446re_tft.xml` escribe en los registros del SPI1 a 8 MHz, sin
HAL. En 600 ms son 62 277 bytes y solo 0,69 millones de instrucciones. **Ahí
manda el SPI**, y las prioridades se invierten:

| `tft_demo`, 600 ms simulados | Anfitrión | Deltas |
| :--- | ---: | ---: |
| Original | 2,40 s | 9 526 638 |
| A | 2,13 s | 9 526 638 |
| A + B | 2,13 s | 9 526 638 |
| Solo D | 0,29 s | 427 534 |
| **A + B + D** | **0,12 s** | 427 534 |

**Hacen falta las dos cosas**: la CPU para el firmware con HAL y el SPI por
bytes para el firmware directo o con DMA.

### 3.5 Tiempo simulado no es tiempo de placa (P-02)

«Tiempo real» en este informe es un segundo simulado por segundo de reloj. **La
placa probablemente dibuja más deprisa que eso**, porque el modelo cuenta
ciclos de más: según **P-02** de `todo.md`, unos 4,7 por instrucción en CoreMark
frente a 1,5 en el Cortex-M4 real. Los 50 µs por píxel del §3.2, casi todos de
CPU, y el segundo que tarda un `ST7735_FillScreen` son del modelo. Cuánto tarda
la placa no se ha medido, y la proporción de CoreMark no se puede aplicar sin
más: aquí hay muchos accesos a periféricos.

Dos consecuencias:

* **Ninguna ruta de este informe lo corrige.** A, B, C, F y G conservan los
  ciclos, y D, la duración de cada byte.
* **Corregir P-02 no acortaría la espera mientras la simulación vaya por detrás
  del reloj**: habría que ejecutar las mismas instrucciones, con el mismo
  trabajo, en menos tiempo simulado. Se notaría después de A, B y D, cuando la
  ventana ya frena para ir a tiempo real: entonces la pantalla se dibujaría al
  ritmo del modelo, más lento que la placa.

---

## 4. Lo medido en la práctica

8 s simulados, el dibujo entero hasta el menú:

| Variante | Anfitrión | Respecto al tiempo real | Deltas |
| :--- | ---: | ---: | ---: |
| Original | 43,0 s | 0,19× | 37 499 124 |
| Máscaras en vez de `vector<bool>` | 29,0 s | 0,28× | 37 499 117 |
| **A** completa | 20,2 s | 0,40× | 37 499 117 |
| **A + B** | 12,3 s | 0,65× | 37 499 117 |
| **A + B + D** | **~5,3 s** | **1,5×** | 5 408 015 |

Todas acaban con **99 872 píxeles**. Las cuatro del prototipo dan además la
misma imagen (`2bc8efc1788c0f00`) y las mismas 38 383 603 instrucciones.

Las piezas sueltas, en 1500 ms:

| Variante | Anfitrión |
| :--- | ---: |
| Original | 4,03 s |
| Prototipo con todo apagado (solo las máscaras) | 2,83 s |
| Solo D | 2,08 s |
| A | 1,99 s |
| A + D | 1,23 s |
| A + B | 1,36 s |
| A + B + D | 0,58 s |

---

## 5. Rutas que no pierden detalle

### 5.1 Ruta A: el NVIC sin recorrer la lista

**Qué.** `pending_` y `active_` pasan de `std::vector<bool>` a palabras de 64
bits. Si no hay ningún bit pendiente, `check_exceptions()` vuelve enseguida; si
lo hay, se recorren solo los bits a uno, en el mismo orden.

**Viabilidad: alta.** El resultado es el mismo por construcción: sin pendientes
no hay nada que tomar. El tamaño tiene que salir de `caps.n_excepciones()`: el
prototipo usa 320 posiciones fijas.

**Hecha.** Al escribirla se ha preferido un tamaño fijo de 256, el máximo de
ARMv7-M (16 del sistema y 240 líneas), a uno por chip: son cuatro palabras y no
hay que reservar nada. `Scs` da un error si un chip pide más.

* `core/mascara_exc.h`, nuevo: el conjunto de excepciones, que se usa como un
  `std::vector<bool>` y además dice si hay alguna y cuáles.
* `core/scs.h`: `pending_` y `active_` son de ese tipo, y los recorridos de
  `execution_priority`, `pending_exception`, `any_pending` e `ICSR` van solo por
  los bits a uno.
* `core/cpu.h`: `check_exceptions()` vuelve enseguida sin ninguna pendiente.

Vale para todos los Cortex-M4F: F407, F415/F417, F446, F303, MSP432P4 y
MSP432E4. **La práctica pasa de 24,4 a 11,6 s** (2,1 veces) y CoreMark en el F407,
de 0,145 a 0,048 s (3 veces), con los mismos deltas. Son medidas en Linux; en
Windows queda por medir.

**Comprobado:** `test407`, `test446`, `test417`, `testp4`, `teste4`, `testf3`,
`testserie` y `testgui`, y las de RISC-V `testrv`, `testc3` y `testc6`: todas sin
fallos y con el tiempo simulado de `verif/invariantes.txt`, **al picosegundo**.

#### 5.1.1 Los núcleos que no son Cortex-M

Todos preguntan por las interrupciones antes de cada instrucción. Lo que cambia
es lo que cuesta la respuesta:

| Núcleo | Qué hacía | Decisión |
| :--- | :--- | :--- |
| **ESP32-C3** (RISC-V) | `MatrizIntEspV1::eip()` recorría las 31 líneas: del 8 al 21 % del tiempo | **Corregido** (`soc/esp/intc_esp.h`): solo las pendientes y habilitadas. Alrededor de un 20 % menos de tiempo |
| **ESP32-C6** (RISC-V) | `IntPriEsp::eip()` ya recorría solo las pendientes, y el CLINT no calcula `mtime` sin un comparador encendido | Nada que hacer |
| Núcleo LP del C6 y CLINT de laboratorio | Dos o tres comparaciones | Nada que hacer |
| **MSP430** (los diez chips) | `fuentes()` mira las 16-20 fuentes una a una, y solo con GIE a 1 | **No se toca** |

**Por qué no en los MSP430.** No es el mismo caso: no hay una lista de
pendientes que resumir. Cada bandera vive en su periférico (`pide()`), y
guardar un resumen obligaría a avisar en cada sitio que cambia un IFG o un IE.
Un aviso olvidado sería una interrupción perdida, y hoy el modelo se protege de
eso mirando siempre. Y hay poco que ganar: `fuentes()` es el 5,4 % en `testf5`,
el 5,1 % en `testfr2355`, y no aparece entre las doce primeras funciones en
`testg2` ni en `testfr5`. El peor caso visto es el 20 % en `fr235_basico`, un
programa que ya se simula cuatro veces más rápido que el tiempo real.

**Esfuerzo: 1-2 jornadas**, estimadas.

### 5.2 Ruta B: accesos a memoria más cortos

Tres cambios independientes:

1. **Reutilizar la transacción.** Cada acceso construye y destruye un
   `tlm_generic_payload`. Basta con uno en la CPU.
2. **No dividir por instrucción.** `cycles_time()`, `AhbMatrix::cycle()` y
   `FlashIf::cycles()` calculan `n · 10¹² / f` en coma flotante cada vez. Una
   tabla por frecuencia da los mismos picosegundos.
3. **Un camino directo a Flash y SRAM1** para el núcleo, con el mismo coste: la
   espera de `busy_until_`, el ciclo de dirección y el ART.

Es **P-05** de `todo.md`, descartado porque «el rendimiento actual ya es
suficiente» y porque complicaba el ART. Con esta práctica lo primero ya no se
cumple, y lo segundo se evita: el camino directo **llama al ART**, no lo salta.

**Viabilidad: alta.** Medido: mismos deltas y mismas instrucciones.

**Lo que el prototipo no hace y la versión buena sí tiene que hacer:**

* mantener `n_xfer` y las demás estadísticas de la matriz;
* volver al camino largo con el alias de 0x0, el bit-banding, los accesos
  exclusivos y cualquier protección de lectura;
* usar un puntero por chip, no variables globales: hay sistemas con varios MCU;
* decidir qué pasa con SRAM2, la CCM y los otros fabricantes.

**Hecha**, en tres *commits*:

1. `core/cpu.h`: una transacción y su extensión, para siempre. Vale para todos
   los Cortex-M4F.
2. `common/tabla_ciclos.h`: el núcleo, la matriz, los puentes APB, la Flash del
   F4 y todos los esclavos de bus, que son la base de los periféricos de **todas**
   las familias.
3. `bus/camino_directo.h`: la matriz ofrece el atajo, y el SoC dice qué memorias
   lo tienen. En los STM32F4 son la Flash principal, la SRAM1 y la SRAM2, también
   para ejecutar desde RAM.

De la lista de arriba: los contadores (`n_xfer`, `n_contention`) y el árbitro
son el mismo código por los dos caminos; el alias de 0x0, el bit-banding, los
exclusivos, escribir en la Flash, la CCM y los periféricos van por el largo; y
cada núcleo tiene su puntero, a la matriz de su chip.

**El camino directo no está en el F303 ni en los MSP432**: no usan `AhbMatrix`,
sino un router propio, con sus protecciones. Se quedan con los dos primeros
cambios.

**Medido** en Linux: la práctica pasa de 10,7 a **6,9 s**, ya por debajo de los
8 s simulados, y va **unas 3,5 veces más rápida que al empezar** (24,4 s).
CoreMark en el F407, de 0,052 a 0,023 s. En Windows queda por medir.

**Comprobado:**

* **las 20 suites** de `ci/pasa_suites.sh`, sin fallos y con el tiempo simulado de
  `verif/invariantes.txt` al picosegundo;
* seis firmwares del F407 (CoreMark, `dma_demo`, `blinky`, `fp_anidado`,
  `sdio_demo` y `canopen`) con el atajo y sin él: **los mismos** deltas,
  instrucciones, transacciones de cada maestro a cada esclavo, esperas, y
  aciertos y fallos del ART.

**Riesgo: medio.** Toca el camino que usa todo. **Esfuerzo: 3-5 jornadas**,
estimadas.

### 5.3 Ruta C: opciones de compilación

Medido en la otra máquina, tres vueltas:

| | `-O2` | `-O3 -march=native` | PGO sobre `-O2` |
| :--- | ---: | ---: | ---: |
| Práctica, 1500 ms | 3,24 s | **2,60 s** | 3,72 s |
| `tft_demo`, 600 ms | 1,93 s | 1,91 s | 2,10 s |

`-O3 -march=native` da un 20 % en la práctica. **El PGO salió más lento**, y no
se ha investigado por qué: no merece la pena seguir. No se ha separado cuánto
pone `-O3` y cuánto `-march=native`; lo segundo no vale para los ejecutables
que se publican, porque no arrancarían en otra CPU. Tampoco se sabe cuánto
queda después de A y B.

**Esfuerzo: 0,5 jornadas**, con la comprobación de invariantes en la CI.

### 5.4 Ruta F: la cadena pad → GPIO → EXTI

Sirve para todo lo que mueve pines: PWM, *bit-banging*, UART, y el SPI e I2C
cuando no puedan ir por bytes. Tras A + B, `Exti::line_proc` es el 7 % y
`GpioPort::pin_in_proc` el 4 %. Lo que se puede hacer:

* que el EXTI atienda solo la línea que cambia, no las 23;
* que el GPIO escriba solo el pin que cambia, no los 16;
* convertir `Pad::pad_proc` de `SC_THREAD` a `SC_METHOD`, sin cambio de pila.
  Puede notarse más en Windows, por los *fibers*.

**Riesgo: medio**; cambia el orden de los deltas y hay que vigilar los
invariantes. **Esfuerzo: 2-4 jornadas.** Estimado: 10-15 % sobre A + B. Con D
casi no se nota en la pantalla.

### 5.5 Ruta G: instrucciones ya decodificadas

Con todo lo anterior, **el 85 % del tiempo vuelve a ser la CPU**. El paso
siguiente es guardar cada instrucción ya decodificada por dirección, y después
ejecutar bloques seguidos sin volver al bucle principal.

**Problemas:** invalidar al programar la Flash, con los puntos de ruptura del
FPB y con código en RAM; y no retrasar las interrupciones. Un traductor a
código nativo daría más, pero es otro proyecto y rompería la portabilidad.

**Riesgo: alto. Esfuerzo: 8-15 jornadas**, por 1,3-2 veces en la CPU,
estimado. Solo si tras A, B y D sigue faltando velocidad.

---

## 6. Rutas que pierden detalle: los buses por bytes

### 6.1 Ruta D: SPI por bytes

**El precedente es el USB.** `usb_dev_if::transaccion()` (`periph/otg.h`) pasa
paquetes, sin NRZI ni relleno de bits, y **conserva el tiempo de cable** y lo
eléctrico que importa: la conexión y el reset van por tensiones en D+ y D−. El
SPI debe hacer lo mismo:

```cpp
// La frontera de bytes del SPI. La implementa la pieza esclava.
struct spi_esclavo_if {
    struct Trama { uint16_t mosi; unsigned bits; bool cpol, cpha, lsb;
                   sc_core::sc_time periodo; };
    virtual bool     seleccionado() const = 0;     // su CS, leido de su nodo
    virtual void     empieza(const Trama&) = 0;    // para detectar un CS a medias
    virtual uint16_t acaba(const Trama&) = 0;      // devuelve MISO
};
```

El maestro espera **lo que dura la trama** de una vez, en lugar de medio
periodo por flanco, y entrega el byte. CS, D/C y RESET siguen por sus nodos.

**Lo que se conserva:** el tiempo del byte, TXE, RXNE, BSY, OVR, el CRC, las
interrupciones, el DMA, el orden respecto a CS y D/C y el consumo de la
retroiluminación.

**Lo que se pierde:** los flancos de SCK, MOSI y MISO. No hay onda en esos
nodos, ni choque entre salidas, ni efecto de una resistencia o un nivel malo
a mitad de byte.

#### Cuándo se puede usar: decidirlo solo

Es lo más delicado. **Un cableado mal hecho tiene que seguir fallando.** El
caso de `idetest/practica2b/analisis_tft.md` (SDA en PA4 en vez de PB0) es un
error de alumno típico; un atajo que uniera el SPI3 con la pantalla sin mirar
el cable lo taparía. El prototipo hace justo eso, y por eso no sirve como
solución.

El enlace por bytes se activa si se cumple **todo** esto, y si no, se va por
los pines:

* el `PinMux` lleva SCK y los datos del SPI a esos pads, en función
  alternativa y con la salida activa;
* los nodos de esos pads son los de los terminales `sck` y `sda`/`mosi` de la
  pieza;
* en ellos no hay nada más que piezas que sepan ir por bytes, o que no
  influyan (una resistencia de *pull*);
* **no hay ninguna sonda**: ni `--vcd`, ni `T_CAPTURA`, ni un `<analizador>`;
* no hay nada que se vea en esas líneas. En `nucleo_f446re_tft.xml`, SCK es
  también LD2, que hoy parpadea con el reloj: por omisión iría por los pines.

Se vuelve a mirar cuando cambia algo de eso, y se cambia **entre bytes**.
En esta práctica se cumple todo: PC10 y PB0 solo llegan a la pantalla.

#### Los errores que hay que seguir viendo

| Error del firmware | Cómo se mantiene |
| :--- | :--- |
| Subir CS sin esperar a BSY | La pieza sabe que hay una trama en curso (`empieza`) y la descarta |
| CPOL o CPHA equivocados | Van en la trama: si no casan con la pieza, se pasa a los pines |
| Reloj demasiado rápido | Va el periodo: la pantalla da el mismo aviso de 66 ns |
| D/C cambiado a medias | Se lee al acabar la trama. El instante exacto difiere en medio periodo |

Las lecturas del ST7735S por la SDA de tres hilos se hacen moviendo los pines a
mano o con el SPI bidireccional: se quedan por los pines.

**Viabilidad: alta. Riesgo: medio**, casi todo en decidir bien cuándo.
**Esfuerzo: 6-9 jornadas** para el SPI de los STM32 y la TFT. Después:

* **otros maestros**, 1-1,5 jornadas cada uno: la SSI del MSP432E4, las eUSCI
  de TI y el GP-SPI de los ESP32;
* **otras piezas**, 0,5-1 jornada cada una: `SdSpi`, la Flash SPI, los
  sensores;
* **QUADSPI y SPI0/1 de los ESP32**: aparte, solo si se mide que cuestan.

### 6.2 Ruta E: I2C por bytes

Se puede hacer con la misma idea, pero **es más difícil y se gana menos**.

**Más difícil:** las líneas son compartidas y bidireccionales. Hay que llevar
START, START repetido, STOP y ACK/NACK, y mantener el estiramiento del reloj,
el arbitraje entre maestros y los *pull-ups*. Sin *pull-up* el bus no tiene que
funcionar: es otro error de alumno que no se puede tapar.

```cpp
struct i2c_esclavo_if {
    virtual bool    direccion(uint8_t dir7, bool lee) = 0;  // ACK o NACK
    virtual bool    escribe(uint8_t dato) = 0;              // ACK o NACK
    virtual uint8_t lee(bool ack) = 0;
    virtual void    para() = 0;                             // STOP
    virtual sc_core::sc_time estira() const = 0;            // reloj retenido
};
```

Se usaría solo con un maestro activo, todos los esclavos preparados, *pull-up*
presente y sin sondas. Con dos maestros o un `I2cExtMaster`, por los pines.

**Se gana menos:** con `i2c_demo` en `protocolos_f407.xml` salen unos 360
deltas por byte, contando los de la CPU, que espera la bandera. Pero un byte a
100 kHz dura 90 µs, y un bus lleno son 11 000 bytes por segundo, contra los
390 000 de un SPI a 3,125 MHz. Con esas cifras, mover los pines cuesta más o
menos lo mismo que simular la CPU que espera. **Como mucho se iría la mitad del
tiempo**, y solo con el bus siempre ocupado. Un sensor leído diez veces por
segundo no se nota.

**Esfuerzo: 6-9 jornadas** para `I2cBase`, `I2cEeprom` e `I2cReg16`; luego
`FMPI2C`, el I2C del F303, los de TI y ESP32, y el BH1750 y el LSM303.
**Aplazar** hasta tener un sistema que lo necesite, por ejemplo un OLED SSD1306
por I2C.

---

## 7. Lo que se ha descartado, y por qué

| Idea | Por qué no |
| :--- | :--- |
| **Un quantum mayor** en la CPU | Medido con 10 µs: 2,83 → 1,15 s, pero **el firmware va más lento**: 5474 píxeles en vez de 15 290 en el mismo tiempo simulado. La CPU no ve la bandera del SPI hasta acabar su quantum. Se simula menos, no más deprisa |
| **SPI sin tiempo** (el byte llega al instante) | Medido: 0,58 → 0,57 s. No gana nada sobre D y falsea los tiempos |
| **PGO** | Medido: más lento (§5.3) |
| **Simular en varios hilos** | El planificador de SystemC es de un solo hilo. Repartir chips en procesos no ayuda aquí: hay un MCU |
| **Sustituir `HAL_SPI_Transmit`** por una función del anfitrión | Sería lo más rápido, pero deja de ejecutar el firmware del alumno, depende de los símbolos y de la versión de la HAL, y rompe la depuración paso a paso |
| **Arrancar de una instantánea** tras el dibujo | SystemC no sabe guardar las pilas de sus hilos |
| **Saltarse bucles de espera** | Los de la HAL llaman a `HAL_GetTick` y cuentan plazos. Aquí esperar es poco del total |

---

## 8. Ruta H: el firmware

**Hecha** en `idetest/practica2b/Core/Src/pantalla/st7735.c`, sin tocar ningún
otro fichero del firmware. `ST7735_FillRectangle` y `ST7735_WriteChar` preparan
los píxeles en un búfer de 512 bytes y lo mandan entero: 256 píxeles, o un
carácter, por llamada a `HAL_SPI_Transmit`, en vez de uno. `idetest/` no está en
git: el parche se entrega aparte.

Medido con las fases 1 y 2, los dos firmwares compilados igual (`-O0`):

| | Antes | Después |
| :--- | ---: | ---: |
| Instrucciones en 8 s simulados | 38,4 millones | 8,0 millones |
| Llenar la pantalla, tiempo simulado | ~1 s | ~0,2 s |
| Menú completo, tiempo simulado | 6,2 s | 2,4 s |
| 8 s simulados, tiempo de anfitrión | 7,6 s | 5,4 s |

La imagen final es la misma. **El anfitrión gana menos que el tiempo simulado**
porque los flancos del SPI son los mismos: con este firmware **lo que manda es
mover los pines**, y mientras dibuja la simulación va más lenta que el tiempo
real. Eso ya solo lo arregla la ruta D.

De paso se ha corregido el reset: el firmware mandaba SWRESET nada más soltar
RESET y el ST7735S lo perdía. Ahora espera 120 ms, no solo los 5 en los que el
chip no oye, porque es lo que pide la hoja [§9.17] si estaba despierto, que es
lo que pasa al resetear solo el MCU.

No sustituye a las demás rutas: el simulador tiene que ir bien con el código que
traiga el alumno.

---

## 9. Plan por fases

Cada fase acaba en un *commit* con sus pruebas en verde y se puede quedar ahí.

| Fase | Qué | Jornadas | Se da por hecha cuando |
| :--- | :--- | ---: | :--- |
| **0** | **Medir de verdad.** Un banco repetible con la práctica y `tft_demo`, y las mismas cifras en Windows. El original, sin y con ventana, ya medido | 1 | Hay tabla de partida en `coste_simulacion.md` |
| **1** ✔ | **Hecha.** **Ruta A.** Máscaras y salida rápida en `Scs`. RISC-V y MSP430, mirados (§5.1.1) | 1-2 | Suites de Cortex-M en verde, invariantes al picosegundo, práctica ≥ 1,8 veces más rápida |
| **2** ✔ | **Hecha.** **Ruta B**, en tres *commits*: transacción, tablas, camino directo (este, solo en los STM32F4) | 3-5 | Lo mismo, estadísticas de la matriz iguales y ≥ 3 veces |
| **3** | **Ruta C.** `-O3`; `-march=native` solo como opción | 0,5 | Invariantes en las cuatro plataformas |
| **4** | **Ruta D, la frontera.** `spi_esclavo_if`, quién decide el camino y la opción. Todavía sin uso | 2-3 | Todo igual que antes con la opción en `pines` |
| **5** | **Ruta D, el uso.** `SpiBase` y `Tft128x160`, con los errores del §6.1 | 3-4 | La misma imagen e instrucciones por los dos caminos. SDA mal cableada sigue en blanco. Con una sonda se va por los pines. Práctica más rápida que el tiempo real |
| **6** | **La ventana y la documentación** | 1-2 | Se elige al lanzar y se ve qué camino usa cada bus |
| **7** | *Según se necesite:* otros SPI, I2C (E), F o G | — | — |

**Fases 0 a 3: 5,5-8,5 jornadas**, sin perder nada. **Fases 4 a 6: 6-9 más.**
Tras la fase 3 conviene medir otra vez y decidir si seguir.

### La opción

`--buses=pines|auto`:

* **`pines`**, por omisión en la línea de órdenes: lo de hoy. Las suites y sus
  invariantes no se mueven.
* **`auto`**, lo propuesto por omisión en la ventana: por bytes donde se pueda.
  Si se pone una sonda en SCK, ese bus pasa a los pines y la onda es la real.

`mcu-sim` debe decir al arrancar qué hace: «SPI3 → T/TFT: por bytes», o
«SPI1 → T/TFT: por los pines (LED N/LD2 en SCK)». Como la ventana saca su
diálogo de `--argumentos`, la opción aparecería sola.

---

## 10. Riesgos

| Riesgo | Cómo se acota |
| :--- | :--- |
| Un cableado malo funciona en `auto` | Las reglas del §6.1 y una prueba con el sistema mal cableado |
| Los dos caminos se separan con el tiempo | Una prueba que ejecuta `tft_demo` por los dos y compara imagen e instrucciones |
| Se mueven los invariantes con A o B | No deberían. Si se mueven, es un fallo, no un valor nuevo que apuntar |
| En Windows se gana menos | Fase 0, antes de comprometer D |
| La pantalla se sigue viendo más lenta que en la placa | Es P-02 (§3.5), aparte de este plan. Compararlo con una placa real |
| Con la ventana hay otro cuello | Descartado: con `mcu-sim-gui` tarda básicamente lo mismo (§2) |

---

## 11. Decisiones pendientes

1. ¿`auto` por omisión en la ventana, o que lo elija el alumno?
2. ¿Una línea SPI que comparte pin con un LED (LD2 y PA5) va por los pines, o
   se acepta un LED quieto a cambio de velocidad?
3. ¿Hay prácticas previstas con I2C que muevan muchos datos? Decide la ruta E.
