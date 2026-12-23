# mcu-sim — modelo SystemC de microcontroladores

Un simulador didáctico, pensado para quien desarrolla en el IDE de su
microcontrolador —STM32CubeIDE, Code Composer Studio, ESP-IDF— y no tiene la
tarjeta delante: se compila el firmware igual que para el chip y se ejecuta
contra este modelo igual que contra una placa. Hoy hay **doce familias, de tres
fabricantes y con tres núcleos (Cortex-M4F, RISC-V y MSP430), y 65
referencias** montables:

| Familia | Referencias | Dónde está |
| :--- | :--- | :--- |
| **STM32F405 / F407** | once, del LQFP64 al UFBGA176 | `src/top/soc_f4.h` + su descriptor |
| **STM32F415 / F417** | diez, las mismas **con el acelerador criptográfico** | el mismo netlist, otro descriptor |
| **STM32F446** | ocho, del WLCSP81 al UFBGA144 | `src/soc/stm32f446.h` + su descriptor |
| **STM32F302 / F303 / F358** | quince, del die 0x422, en LQFP48, LQFP64 y LQFP100 | `src/soc/stm32f3/` — `doc/analisis_stm32f303.md` |
| **MSP432P401R** (Texas Instruments) | una, el LQFP100 de la LaunchPad | `src/soc/msp432p4/` — `doc/analisis_msp432.md`, T0 a T5 |
| **MSP432E401Y** (Texas Instruments) | una, el TQFP128 de la LaunchPad | `src/soc/msp432e4/` — `doc/analisis_msp432.md`, T6 y T7 |
| **ESP32-C3** (Espressif, RISC-V) | cinco: el chip y sus cuatro variantes con la Flash dentro | `src/soc/esp32c3/` sobre `src/rv/` — `doc/analisis_esp32_riscv.md`, E0 a E8 |
| **ESP32-C6** (Espressif, RISC-V) | tres: el chip y sus dos variantes con Flash dentro | `src/soc/esp32c6/` — `doc/analisis_esp32_riscv.md`, E9 a E11 |
| **MSP430G2553** (Texas Instruments, MSP430) | dos: el PDIP20 de la LaunchPad y el TSSOP28 | `src/soc/msp430/g2553/` sobre `src/m430/` — `doc/analisis_msp430.md`, M3 |
| **MSP430F5529** | una, el LQFP80 de la LaunchPad (y el F5528 de la eZ-FET) | `src/soc/msp430/f5529/` y `ezfet/` — M4, M5 y M11 |
| **MSP430FR2433 / FR4133 / FR2311 / FR2355 / FR2476** | cinco | `src/soc/msp430/fr2/` y una carpeta por chip — M6 y M7 |
| **MSP430FR5969 / FR5994 / FR6989** | tres | `src/soc/msp430/fr5969/`, `fr5994/` y `fr6989/` — M8 |

Que las diez del F415/F417 sean «el mismo netlist con otro descriptor» es
exactamente lo que el proyecto quería poder decir: un chip nuevo de una familia
que ya está es una línea en el catálogo. Lo que costó fueron **sus dos bloques**
—el CRYP y el HASH—, y esos sí son código: `periph/cryp.h` y `periph/hash.h`,
con su banco propio en `make test417`.

**La ventana va aparte.** La contraparte de visualización gráfica de este
simulador es **`mcu-sim-gui`**, un programa Qt 6 en su propio repositorio, y la
forma elegida de conectarlos es la de **dos procesos**: `mcu-sim` gana un
argumento, `--gui host:puerto`, que le dice dónde está la ventana, y **sin ese
argumento se comporta exactamente como hoy**. Ni una cabecera de Qt entra aquí:
lo que hace que estas comprobaciones valgan en cualquier máquina es que
este árbol sea C++17 y `<systemc>` y nada más. El análisis previo está en
`doc/analisis_gui.md`, lo que le toca crecer a este lado en el punto **P-12** de
`doc/todo.md`, y el plan por fases y el protocolo en el otro repositorio.

La documentación de cómo se construyó el modelo del F407 —y la comparativa con
el F446— está en `doc/stm32f4xx/`. Los manuales de ST no se versionan; van a
`doc/refs/`, que el `.gitignore` excluye. **Y los informes técnicos internos
tampoco: están ahí al lado, en `doc/refs/stm32f407xx/`**, porque se escribieron
para sustituir al manual y no para comentarlo, lo que los hace obra derivada de
él (§0 del índice de fuentes, e I-50). **Lo que sí se versiona es el índice de
fuentes**, `doc/fuentes.md`: qué documento se leyó, en qué revisión, dónde está
la copia local y de dónde se baja lo que falta.

Estructura generada según `doc/stm32f4xx/smt32f407vg_diseño.md` (plan aprobado, propuestas
P1-P8 aplicadas; bus TLM-2.0 LT preparado para AT). Referencias en comentarios:
[IR, §x] = `doc/refs/stm32f407xx/informe_revisado.md`; [II] = `doc/refs/stm32f407xx/informe_instrucciones.md`.

## Estado por fases

| Fase | Contenido | Estado |
| :--- | :--- | :--- |
| **F0** | Esqueleto completo: 62 módulos instanciados y conectados | completada |
| **F1** | Infraestructura: relojes, resets, matriz LT, Flash/SRAM, cargador | **completada** |
| **F2** | CPU: ISA completa + excepciones + NVIC/SysTick | **completada** |
| **F3** | Pads/pin_mux/GPIO y RCC eléctrico completos | **completada** |
| **F4** | DMA1/2, USART, TIM, EXTI/SYSCFG | **completada** |
| **F5** | Resto de periféricos: SPI/I2S, I2C, ADC, DAC, RTC, watchdogs, SDIO, CRC/RNG y bxCAN | **completada** |
| **F6** | Debug: SWJ-DP/AHB-AP, Core Debug, FPB, DWT, ITM/TPIU, ROM table, DBGMCU y los dos servidores GDB/RSP | **completada** |
| **F7** (bajo consumo) | Sleep/Stop/Standby, PVD, WKUP, LPENR y modelo de consumo IDD | **completada** |
| **F7** (DCMI) | Interfaz de cámara: captura, recorte, sincronismo embebido y DMA | **completada** |
| **F7** (FSMC) | Bus externo: los cuatro bancos, el ciclo asíncrono en los pines, NAND y ECC | **completada** |
| **F7** (OTG) | USB doble rol: transceptor en los pines, endpoints, canales, FIFOs y el DMA del HS | **completada** |
| **F7** (ETH) | Ethernet 10/100: MII/RMII en los pines, MDIO, descriptores, filtrado, MMC y PTP | **completada** |
| F7 (resto) | afinado AT | pendiente |

**Hay DIECIOCHO bancos de chip —dieciséis de chips y dos de núcleo, los
laboratorios de RISC-V y de MSP430—, y son ejecutables distintos a
propósito**: montar un segundo chip dentro de una simulación mueve su tiempo
simulado, así que cada familia corre la suya. **Y dos más**, que van aparte por
la misma razón —lo que prueban, dentro de `test407`, movería su invariante—:
`testserie`, el del puente UART (P-14), y `testgui`, el de la frontera con
`mcu-sim-gui` (P-12). Las cifras de la tabla son las de cuando se escribió
cada fila; las que valen están en `verif/invariantes.txt`, con la historia de
cada cambio.

| Orden | Qué ejecuta | Comprobaciones | Tiempo simulado |
| :--- | :--- | ---: | ---: |
| `make test407` | La suite acumulada de las siete fases, sobre el F407VG | **2225** | `2416514909555 ps` (`resto`: **`2281249034555 ps`**) |
| `make test446` | La del F446RE y sus ocho referencias | **204** | `1033367277932 ps` |
| `make test417` | La del acelerador criptográfico del F415/F417 | **165** | `718988288 ps` |
| `make testserie` | La del puente UART: `PuenteSerie`, un F407 con `vcp_demo` y clientes TCP y RFC 2217 de verdad | **189** | `400677589564 ps` |
| `make testp4` | La del MSP432P401R (P-16, fases T0 a T5): las pruebas de T0 -nombres de pin por chip, catalogo comun, ELF/TI-TXT/HEX, integracion del nucleo-, el chip con `p4_demo` cargado como ELF y CoreMark; T2: el FLCTL, un firmware que reprograma su Flash y una sesion de GDB por los pines y por el DAP; T3: todos los perifericos, el bajo consumo, las piezas de la BOOSTXL-EDUMKII y los ejemplos de DriverLib; T4: la ROM de DriverLib, ejemplos del SDK sin modificar que usan `MAP_`, el TLV de fichero y FreeRTOS; y T5: el BSL con la Flash en blanco y desde una aplicacion | **406** | `22678579139423 ps` (`resto`: **`22456139139423 ps`**) |
| `make teste4` | La del MSP432E401Y (P-17, fase T6): el chip con `e4_demo` (PIOSC, 120 MHz por las dos fuentes del PLL y los avisos de `MEMTIM0`, el GPIO de Tiva, los perros, CoreMark), la Flash y la EEPROM con DriverLib, GDB por los pines y por el DAP con `load`, los periféricos con DriverLib (`e4_t3`) y la ROM R1 con su cargador serie (`e4_rom` con `MAP_`, la Flash en blanco, `ROM_UpdateUART`, `BOOTCFG`); y desde T7, la conectividad y la criptografía: el CCM con todos sus vectores (`e4_t7`), CAN entre dos E4, el EMAC con lwIP, el cargador por Ethernet y el USB como CDC-ACM | **296** | `4702656025235 ps` (`resto`: **`4505148675235 ps`**) |
| `make testf3` | La del STM32F303 (P-18, fases S0 a S9 de `doc/analisis_stm32f303.md`): el chip y la STM32F3DISCOVERY con la rosa; el FPEC y GDB; los periféricos de segunda generación (USART v2, DMA por canales, SPI v3, I2C, TIM v3, RTC); los sensores de la placa; lo analógico (ADC por parejas, DAC, comparadores, amplificadores); el USB y el CAN; el cargador de sistema propio, con el protocolo de AN3155; y las quince referencias del die 0x422 | **428** | `117644316504660 ps` (`resto`: **`116875480154660 ps`**) |
| `make testrv` | El núcleo RISC-V sin ningún chip de Espressif (E1, E2): el SoC de laboratorio, las pruebas de arquitectura (ACT), CoreMark, el Debug Module y GDB por JTAG en los pines; y el núcleo HP del C6 con las mismas pruebas (V11) | **473** | `resto`: **`63207020000 ps`** |
| `make testc3` | El ESP32-C3 (E3 a E8): el arranque desde su ROM, la Flash SPI con la caché y la MMU, ESP-IDF sin modificar, esptool por la UART0, la depuración por JTAG y por el USB-Serial-JTAG, y los periféricos de aula | **313** | `resto`: **`18846968240195 ps`** |
| `make testc6` | El ESP32-C6 (E9 a E11): el núcleo HP, la ROM y ESP-IDF, el núcleo LP como segundo hart y sus periféricos, y los propios del C6 (MCPWM, PCNT, ETM, TWAI1…) | **202** | `resto`: **`53183701458348 ps`** |
| `make test430` | El núcleo MSP430 sin chip (M1, M2): CPU, CPUX y CPUXv2 en el laboratorio, los programas diferenciales contra lo que dice la guía de TI, el TAP con JTAG y Spy-Bi-Wire, el EEM y GDB | **776** | `resto`: **`8295637000000 ps`** |
| `make testg2`, `testf5`, `testfr2`, `testfr4`, `testfr2311`, `testfr2355`, `testfr2476`, `testfr5` | Cada MSP430 con su LaunchPad (M3 a M10): sus periféricos, la sonda por los pines, los ejemplos de TI y sus BSL; el último, el FR5969, el FR5994 y el FR6989 | **51**, **62**, **36**, **31**, **16**, **37**, **25** y **99** | `verif/invariantes.txt` |
| `make testgui` | La de la frontera con `mcu-sim-gui`: lo que cada pieza deja ver y tocar, el catálogo, el muestreador, el aplicador y el enlace que atiende la conexión en marcha —instantáneas, avisos, órdenes con sus ecos, la pausa y los pasos—, sobre una placa mínima sin chip | **145** | `76450000000 ps` |

**En una máquina nueva no hace falta nada más**: los 118 firmwares que
las suites cargan en la Flash **están versionados** (unos 2 MB, muchos de
ellos ejemplos de ST y de TI sin modificar), así que `make test407` funciona en
un árbol recién clonado y **sin compilador cruzado de ARM**. Cuál es la imagen
buena lo dice `verif/fw/huellas.txt`, y el primer grupo de cada suite —`T00`
en el F407, `A0` en el F446 y el F417— lo comprueba antes de simular nada. `make fw407` y compañía siguen ahí para **regenerarlos**,
que es otra cosa y avisa antes: `doc/compilacion.md` §6, y **T-22** para el
motivo.

Las 2225 del primero salen de: 1 de T00 + 143 de F1 + 12 de F2 + 85 de F3 + 345 de F4
(DMA, UART/USART, TIM y EXTI/SYSCFG) + 680 de F5 (SPI/I2S, I2C, ADC, DAC, RTC y
perros guardianes, SDIO, CRC/RNG y bxCAN) + 159 de F6 (depuración y los dos
servidores GDB) + 426 de F7 (116 de bajo consumo, 61 del DCMI, 54 del FSMC,
113 del USB OTG y 82 del Ethernet) + 374 del netlist y las piezas sueltas. Código de salida 0 si
todas pasan, en unos 23 s. Verificado con SystemC 2.3.4 / g++ 13 / C++17
y arm-none-eabi-gcc 13.2.

**El tiempo simulado de cada banco es un invariante del proyecto**, no una
curiosidad. Las cifras de la tabla están escritas una sola vez, en
`verif/invariantes.txt`, y `ci/comprueba_invariante.sh` las contrasta al
picosegundo en las cuatro plataformas de la integración continua. Si un cambio
mueve una, ha cambiado el comportamiento de algo, aunque todas las
comprobaciones sigan pasando.

Del F407 se contrasta el **`resto`** y no el total. El total lleva dentro lo que
tardan T96 y T97 en hablar con un GDB de verdad por un socket de verdad, y eso
depende de la máquina (**T-16**); `resto` es el total sin esos dos grupos. El
invariante del F407 valió `2336217899213 ps` de total desde la fase 7 hasta el
2026-09-23, cuando se movió **a propósito** por primera vez: al corregir que el
IWDG reseteaba un tick antes de su plazo (**T-23**), `resto` pasó de
`2239552024213` a `2240553274213 ps`, 1,00125 ms más. Las otras suites no se
movieron. **La segunda, el 2026-10-02**, no la movió un cambio de
comportamiento sino una prueba nueva: el arreglo del SysTick que dejaba de
interrumpir tras reanudar una parada del depurador (**I-53**) da, por sí solo,
las mismas 2118 y el mismo `resto` al picosegundo; lo que suma es **T131**, la
prueba que lo vigila, con sus 4,97 ms propios: `resto` en `2245527784555 ps`.
**La tercera, el 2026-10-03**, igual: los rebotes del pulsador no mueven nada
—un pulsador sin rebote no crea ningún proceso, y los del banco se montan sin
rebote—, y lo que suma es **T132**, su prueba, con 36,3 ms propios: `resto` en
`2281827784555 ps`. **La cuarta, el 2026-11-02**, sí es de comportamiento: el
motor CAN sigue las reglas de error de ISO 11898-1 (**T-24**), y T87, que daba
por bueno que un nodo sin nadie que asienta llegara al bus-off, comprueba ahora
que se queda en error pasivo: 2149 → **2151**, y `resto` 0,57875 ms menos,
`2281249034555 ps`. Las otras suites no se mueven. Después, el 2026-11-24,
**T133** —las fichas de las piezas como dato para `mcu-sim-build`,
`--exporta-piezas`— suma 14 comprobaciones puras, y **T134** —el `<build>`
de `mcu-sim-build` en el XML— otras 14: 2151 → **2179**, sin mover ni un
picosegundo. Y el 2026-11-28, cinco más en el netlist —un `<pin>` con un
nombre que la pieza no tiene es un error—: **2184**. Y el 2026-12-01, doce
de los perfiles de conector (B14): **2196**. Y el 2026-12-04, veinte de los
acoples entre conectores de distinto tamaño (`primer_pin`) y la numeración
`dip`: **2216**. Y nueve del giro de 180 grados de un acople (`giro="180"`):
**2225**.

**Con una precondición que costó una segunda máquina descubrir**: vale siempre
que los **firmwares sean los mismos binarios**. Mientras los `.bin` no se
versionaron, cada máquina compilaba los suyos, y un binario distinto ejecuta un
número distinto de instrucciones; como T17 sondea el final de CoreMark cada
2 ms, eso salía cuantizado a 2 ms. En Windows el total era `2334217899213 ps`
por eso, y no por nada de Windows. **Corregido versionando los `.bin`**: el
primer grupo de cada suite contrasta lo que hay contra `verif/fw/huellas.txt`
antes de simular, y el total sigue publicando la huella de `coremark.bin` por
si alguna vez vuelve a hacer falta. Está en **T-22** de `doc/todo.md`.

`make asan407` corre esa misma suite con AddressSanitizer y UndefinedBehaviorSanitizer,
y hoy sale limpia: **0 fugas y 0 avisos**. No hay que poner `ASAN_OPTIONS` a
mano; el ejecutable trae su propia configuración, porque ASan sin
`detect_stack_use_after_return=0` es incompatible con las corrutinas de SystemC
y revienta antes de la primera comprobación (véase `common/asan_opciones.h`).

**Las suites hay que ejecutarlas desde `src/`**, que es lo que hace `make`. Las
imágenes de firmware se cargan por rutas relativas, y desde otro directorio
fallan diecisiete comprobaciones por un motivo que no tiene nada que ver con lo
que se estaba mirando.

Las pruebas T15-T17, T25, T31, T37, T43, T48, T55, T61, T66, T70, T79, T82, T88, T95 y T103 necesitan los firmwares del repositorio; se
compilan con `make -C verif/fw`, `make -C verif/fw/coremark`,
`make -C verif/fw/blinky`, `make -C verif/fw/dma_demo`,
`make -C verif/fw/uart_demo`, `make -C verif/fw/tim_demo`,
`make -C verif/fw/exti_demo`, `make -C verif/fw/spi_demo` y
`make -C verif/fw/i2c_demo`, `make -C verif/fw/adc_demo`,
`make -C verif/fw/dac_demo`, `make -C verif/fw/sdio_demo`,
`make -C verif/fw/crc_rng_demo`, `make -C verif/fw/can_demo`,
`make -C verif/fw/debug_demo` y `make -C verif/fw/lowpower_demo`
(y `make -C verif/fw/crypto_demo`, que es del banco del F417 y se compila
con `-DSTM32F417xx`)
(requieren `arm-none-eabi-gcc`). Sin ellos, esas pruebas informan de que falta
la imagen. `F2_SKIP_COREMARK=1` omite la ejecución de CoreMark.

```
make -f Makefile.mcu-sim              # el simulador: build/mcu-sim
make -f Makefile.mcu-sim test407      # la suite del F407 (o: cp Makefile.mcu-sim Makefile && make test407)
make -f Makefile.mcu-sim test446      # la del F446
make -f Makefile.mcu-sim test417      # la del acelerador criptografico
make -f Makefile.mcu-sim hash         # los vectores de MD5/SHA-1, sin SystemC
make -f Makefile.mcu-sim cryp         # los de AES/DES/TDES, tampoco
make -f Makefile.mcu-sim serie        # el destino y el formato de un puente UART (P-14), tampoco
make -f Makefile.mcu-sim rfc2217      # el codec de Telnet y RFC 2217 del puente, tampoco
make -f Makefile.mcu-sim gui-proto    # el transporte con mcu-sim-gui, tampoco
make -f Makefile.mcu-sim logica       # los chips logicos de la serie 7400, sin MCU (L1, L4 a L6 de doc/analisis_logica_7400.md)
make -f Makefile.mcu-sim gui-saludo   # el saludo con mcu-sim-gui, con el sim de verdad (Python)
make -f Makefile.mcu-sim gui-marcha   # y con la simulacion en marcha (Python)
make -f Makefile.mcu-sim gui-cnc      # la fresadora CNC por fases: cadena, motores, drivers y controladores (Python)
make -f Makefile.mcu-sim gui-ordenes  # y las ordenes, con sus ecos (Python)
make -f Makefile.mcu-sim gui-control  # y el control: pausa, paso, parar y ritmo (Python)
make -f Makefile.mcu-sim gui-argumentos  # que --argumentos dice lo que acepta sim (Python)
make -f Makefile.mcu-sim gui-sin-mcu  # una placa sin MCU, con su alarma (Python)
make -f Makefile.mcu-sim gui-sistema  # varias placas enchufadas, y sus dibujos (Python)
make -f Makefile.mcu-sim gui-contenido  # la memoria no volatil, de una simulacion a otra (Python)
make -f Makefile.mcu-sim testserie    # el banco del puente UART, que es OTRO ejecutable
make -f Makefile.mcu-sim testgui      # el de la frontera con mcu-sim-gui, OTRO mas
make -f Makefile.mcu-sim testp4       # el del MSP432P401R, y las pruebas de T0
make -f Makefile.mcu-sim teste4       # el del MSP432E401Y (T6 y T7)
make -f Makefile.mcu-sim testf3       # el del STM32F303 (S0 a S9)
make -f Makefile.mcu-sim f3-discovery # la F3DISCOVERY con GPIO_IOToggle de ST, sin tocarlo
make -f Makefile.mcu-sim f3-vcp       # su VCP, y dos Discovery en un sistema (Python)
make -f Makefile.mcu-sim f3-stm32flash  # stm32flash contra el cargador de sistema del F303
make -f Makefile.mcu-sim usb-f3       # el CDC-ACM de TinyUSB por el puente USB (Python)
make -f Makefile.mcu-sim eth-e4       # eco TCP y UDP con lwIP por el puente Ethernet del E4 (Python)
make -f Makefile.mcu-sim usb-e4       # el CDC-ACM del E4 por el puente USB (Python)
make -f Makefile.mcu-sim e4-edumkii   # la EDUMKII sobre la LaunchPad del E4
make -f Makefile.mcu-sim interop      # el puente UART contra pySerial y socat (Python)
make -f Makefile.mcu-sim cmsis-dap xds110 OPENOCD=...  # OpenOCD por CMSIS-DAP y por la sonda XDS110
make -f Makefile.mcu-sim grblhal      # baja y construye grblHAL para la 3020 (GPL-3, no se versiona)
make -f Makefile.mcu-sim sflash-e4    # sflash por RFC 2217 contra el cargador de la ROM del E4 (Python)
make -f Makefile.mcu-sim bsl-p4       # el BSL del P4 por RFC 2217; BSL Scripter si BSL_SCRIPTER=... (Python)
make -f Makefile.mcu-sim asane4       # teste4 con ASan + UBSan
make -f Makefile.mcu-sim openocd OPENOCD=...  # OpenOCD de git programa y depura el P4 y el F407 por sus pines (Python)
make -f Makefile.mcu-sim p4-edumkii   # la LaunchPad con la BOOSTXL-EDUMKII, de punta a punta
make -f Makefile.mcu-sim asanp4       # el mismo con ASan + UBSan
make -f Makefile.mcu-sim asan407      # la misma suite con ASan + UBSan
make -f Makefile.mcu-sim vectores     # los vectores del CRYP/HASH, sin SystemC
make -f Makefile.mcu-sim run IMG=fw.bin # carga una imagen y simula
```

## La segunda familia: STM32F446

Desde la fase 2 del plan de `doc/stm32f4xx/stm32f407vg_vs_446re.md` hay **dos familias**
montables, y `tipo=` en el XML despacha de verdad entre ellas:

```
./build/mcu-sim placas/nucleo_f446re.xml --valida
./build/mcu-sim placas/nucleo_f446re.xml verif/fw/blinky446/blinky446.bin 700
make test446          # la suite del F446, que es un ejecutable APARTE
```

Desde la fase 3 lleva además **su propio árbol de reloj**: el tercer PLL
(PLLSAI), el divisor R del PLL principal, el PLLI2S con M/P/Q propios, los nueve
selectores de `RCC_DCKCFGR` y `RCC_DCKCFGR2` —cada uno cambiando una frecuencia
que se puede consultar, no un bit que se guarda— y el **over-drive** del PWR,
con el que llega a 180 MHz. Un `SystemClock_Config()` como el que genera
STM32CubeIDE para una Nucleo-F446RE recorre las seis etapas de RM0390 §5.1.3 y
llega; y si el modelo no levanta `ODRDY`, se queda esperando, que es lo que
haría en la placa.

**Están las ocho referencias de la familia**, que es a la familia F446 lo que
los once del F405/407 son a la suya: el mismo die con otro plástico y otra
Flash. Ninguna es una clase nueva — las ocho son el mismo modelo con otro
descriptor:

| Referencia | Encapsulado | E/S | Flash | FMC | SAI |
| :--- | :--- | ---: | ---: | :--- | ---: |
| MC / ME | WLCSP81 | 63 | 256 / 512 KB | no | 2 |
| RC / RE | LQFP64 | 50 | 256 / 512 KB | no | **1** |
| VC / VE | LQFP100 | 81 | 256 / 512 KB | sí, banco 1 | 2 |
| ZC / ZE | LQFP144, UFBGA144 | 114 | 256 / 512 KB | sí | 2 |

Y `limitaciones()` dejó de ser una lista fija: lo que le falta a un F446ZE no es
lo mismo que lo que le falta a un F446RE, y decirle al primero que su SAI2 no
tiene pines sería tan falso como callárselo al segundo.

El F446RE es **el die de la familia F4 menos lo que no lleva**: sin Ethernet,
sin RNG, sin CCM, sin los bloques de extensión del I2S, con 512 KB de Flash, con
su propio LQFP64 —50 E/S, que no son las 51 del LQFP64 del F405RG: falta PB11—,
con 97 posiciones de vector, siete maestros en la matriz y otro `DBGMCU_IDCODE`.
Lo que un bloque ausente tiene ahí no es un periférico apagado: es **espacio
reservado**, y tocarlo da error de bus.

Desde la **fase 4** lleva también **los periféricos que el F407 no tiene**: el
**FMPI2C1** (el I2C moderno, modelado a nivel de bit sobre pines de colector
abierto y con su `TIMINGR` contra el reloj que elija `FMPI2C1SEL`), el
**QUADSPI** con sus cuatro modos y su ventana de 256 MB mapeada en memoria, los
dos **SAI** con sus dos bloques cada uno, el **SPI4** y el **I2S1** —que no es
un bloque nuevo: es el SPI1 con la mitad de audio conectada—, y el **SPDIF-RX**
y el **HDMI-CEC** *declarados y sin modelar, diciéndolo*: ocupan su ventana,
leen cero, no guardan lo que se escribe y avisan la primera vez que alguien los
toca.

Tres detalles que son del **encapsulado** y no del chip, sacados de los ficheros
de pines que publica ST: el **SPI4 y el SAI2 no tienen un solo pin** en el
LQFP64 —se pueden programar y no se ve nada—, y el **QUADSPI no tiene IO2**, que
es, literalmente, la nota 3 del datasheet: *«for the LQFP64 package the Quad SPI
is available with limited features»*.

Desde la **fase 5** está además **verificado contra el original**. La suite del
F446 lleva una *prueba cruzada* escrita como una tabla cuyas filas son frases
del documento de comparación, con su sección al lado: si alguien cambia un
descriptor sin pensar en lo que implica, la fila que se rompe dice qué párrafo
ha dejado de ser cierto. Esa tabla encontró el primer día dos cosas en las que
el modelo era **más permisivo que el silicio**: el AF11 del Ethernet seguía
registrado en el mux de un chip sin Ethernet (y eso afectaba también a los dos
F405), y la ventana de la CCM contestaba en un chip sin CCM.

Y se depura: una sonda SWD soldada a PA13/PA14 engancha el SW-DP, lee el AHB-AP
y saca `DBGMCU_IDCODE = 0x1000_0421` **por los dos hilos**, que es por donde lo
lee STM32CubeIDE antes de decidir si sabe con quién habla.

Desde la **fase 6** tiene además **su propio mapa de canales de DMA**, que no es
el del F407: donde aquél tiene los bloques de extensión del I2S, éste tiene el
FMPI2C1; y el SPDIF-RX, los dos SAI, el SPI4 y el QUADSPI ocupan celdas que en el
F407 están reservadas. Sale de la base de datos de STM32CubeMX y está contrastado
celda a celda —las 128— con las Tablas 28 y 29 del RM0390 Rev 9. Es la clase de
dato en que equivocarse no falla, no avisa y no transfiere.

**Está a medias y lo dice.** `sim` imprime, al montar la placa, la lista de lo
que el modelo todavía no hace —el SPDIF-RX y el HDMI-CEC están declarados y no
modelados, el FMPI2C1 no calcula el PEC, los SAI no hacen companding ni
sincronización entre bloques, los escalones de tensión no limitan la
frecuencia—, con la fase del plan en la que le toca a cada cosa. Un modelo
incompleto no es un problema; uno que no lo dice, sí.

**Su suite es otro ejecutable**, y no unas pruebas más en `sc_main.cpp`, porque
construir un segundo chip dentro del banco del F407 **mueve su tiempo simulado**:
un chip no es inerte. Dos chips en la misma simulación son una placa de dos
chips.

## El STM32F303: la segunda generación de periféricos de ST

Desde el plan de `doc/analisis_stm32f303.md` (fases S0 a S9) está el **die
0x422**: el STM32F303xB/C, el F302xB/C y el F358xC, quince referencias que son
el mismo silicio con otra Flash, otro encapsulado y algún bloque de menos
(`soc/stm32f3/f3_desc.h`). La placa de pruebas es la **STM32F3DISCOVERY**
(`placas/stm32f3discovery.xml`), con su dibujo.

Lo que lo hace distinto de un F4 no es el fabricante sino la **generación de
los periféricos**: el F303 es el primer chip del proyecto con la de las
familias F0, F3, L4 y G4. Hay una USART v2, un DMA por canales, un SPI v3, el
I2C de `TIMINGR`, los TIM v3, un ADC por parejas con su calibración,
comparadores y amplificadores, el USB de dispositivo FSDEV y el bxCAN. Y en la
memoria de sistema, un **cargador propio** con el protocolo de AN3155 —el de ST
no se puede distribuir—, que `stm32flash` programa como el de verdad.

Los sensores de la placa —el giróscopo y el acelerómetro-magnetómetro, de las
revisiones D y E— se mueven con una `Postura` que se inclina desde
`mcu-sim-gui`. Y lo escrito para él vale, más adelante, para media docena de
familias: `doc/analisis_f303xD-E_f303x6_8_F334.md` analiza dos de los otros
dies de la familia, el 0x446 y el 0x438. Lo que está y lo que no, en
`doc/parts.md` §2.0.

```
./build/mcu-sim placas/stm32f3discovery.xml verif/fw/stm32f3/gpio_iotoggle/GPIO_IOToggle.bin 900
make testf3           # su suite, otro ejecutable
```

## Los MSP432 de Texas Instruments

Desde el plan de `doc/analisis_msp432.md` hay **otro fabricante** con el mismo
núcleo Cortex-M4F: lo que era de ST dentro de lo que es de ARM se separó sin
mover un picosegundo (T0), y encima van dos chips.

* **El MSP432P401R** (T1 a T5), con la LaunchPad **MSP-EXP432P401R** y la
  BoosterPack **BOOSTXL-EDUMKII**. Lleva sus periféricos —eUSCI, Timer_A,
  Timer32, ADC14, comparadores, RTC, DMA, AES256 y CRC32—, el bajo consumo,
  el FLCTL, la ROM de DriverLib —una sustituta propia, la R1, o la de TI de un
  fichero— y el BSL. Se carga el `.out` de Code Composer Studio tal cual, y los
  ejemplos del SDK que usan `MAP_` corren sin tocarlos.
* **El MSP432E401Y** (T6 y T7), con la **MSP-EXP432E401Y**. Lleva el SYSCTL
  con su PLL, el GPIO de Tiva, la Flash y la EEPROM, UART, SSI, I²C, GPTM, ADC,
  uDMA, hibernación y la ROM con un cargador serie propio. Y su conectividad:
  el CCM —CRC, SHA/MD5, AES, DES—, dos C_CAN, el EMAC con su PHY interno, el
  cargador por Ethernet de la ROM y el USB.

Su Ethernet y su USB salen al ordenador por dos puentes, `--eth` y `--usb`
(`doc/analisis_puente_ethernet.md` y `doc/analisis_puente_usb.md`). La sonda
XDS110 de las LaunchPad, con su traza SWO, es una pieza más (`Xds110`,
`doc/analisis_xds110.md`).

```
./build/mcu-sim placas/msp_exp432p401r.xml verif/fw/msp432p4/p4_demo/p4_demo.out --ms=60
make testp4 teste4    # sus dos suites
```

## Los ESP32-C3 y C6: el núcleo RISC-V

Desde el plan de `doc/analisis_esp32_riscv.md` hay **un segundo núcleo**, y la
condición que ordenó todo fue que quedara **separado del chip**: `rv/` es un
RISC-V genérico —el hart RV32IMC/IMAC con sus CSR (`rv/hart/`), el Debug
Module, los *triggers* y el DTM por JTAG (`rv/debug/`), el servidor GDB
(`rv/gdb/`), un CLINT (`rv/irq/`) y un SoC de laboratorio (`rv/lab/`)—, que
`testrv` verifica sin ningún chip de Espressif. Encima van dos:

* **El ESP32-C3** (E3 a E8), en la ESP32-C3-DevKitM-1, la DevKitC-02 y una
  SuperMini. Arranca de **su ROM** —reconstruida de la de Espressif—, lee la
  Flash SPI por la MSPI con su caché y su MMU, y ejecuta **ESP-IDF sin
  modificar**. Se carga con **esptool** por la UART0 o por el
  **USB-Serial-JTAG**, y se depura por ese mismo USB o por JTAG en los
  pines, con el OpenOCD de Espressif. Los periféricos de aula —GPIO, UART,
  SPI, I²C, I²S, LEDC, RMT, TWAI, GDMA, temporizadores, SAR ADC y la
  criptografía— están en `periph/esp/`.
* **El ESP32-C6** (E9 a E11), en la ESP32-C6-DevKitC-1: el núcleo HP, el
  **núcleo LP como segundo hart** con su SRAM y sus periféricos, y lo propio
  del C6 —MCPWM, PCNT, ETM, el segundo TWAI—. Lo que no hay es **radio**: el
  Wi-Fi y el Bluetooth están analizados (`doc/analisis_wifi_bl.md`), y E12
  depende de ese análisis.

```
./build/mcu-sim placas/esp32c3_devkitc02.xml build/idf/v5.5/hello_world/flash_args --serie UART=memoria --ms=500
make testrv testc3 testc6      # sus tres suites
make esptool-c3 usb-c3         # esptool de verdad contra el C3
```

## Los MSP430 de Texas Instruments: el tercer núcleo

Desde el plan de `doc/analisis_msp430.md` hay **un tercer núcleo**, el MSP430
de 16 bits, también separado del chip: `m430/` tiene la CPU, la CPUX y la
CPUXv2 con sus ciclos y sus erratas (`m430/cpu/`), el TAP con JTAG y
**Spy-Bi-Wire**, el EEM y la protección (`m430/debug/`), el servidor GDB
(`m430/gdb/`), la sonda de bancada que habla las macros de la HAL de TI
(`m430/sonda/`) y un SoC de laboratorio (`m430/lab/`), que `test430` verifica
contra la guía de TI. Encima van **diez chips de cuatro familias**, cada uno
con su LaunchPad (`soc/msp430/`; los periféricos de TI, en `periph/ti/`):

* el **MSP430G2553** (F2xx/G2xx), en la MSP-EXP430G2ET;
* el **MSP430F5529** (F5xx/F6xx), con su **USB**, en la MSP-EXP430F5529LP;
* el **FR2433**, el **FR4133** —con su LCD—, el **FR2311** y el **FR2355** —con
  sus analógicos— y el **FR2476** (FR2xx/FR4xx), con la FRAM;
* el **FR5969**, el **FR5994** —con el LEA— y el **FR6989** —con el ESI y el
  LCD— (FR5xx/FR6xx), con la FRAM y su MPU.

Se carga el `.out` de CCS o el `.elf` de `msp430-elf-gcc` tal cual, cada chip
lleva **el BSL de TI** de su familia (`make g2-bsl-python` y compañía), y se
depura con `--gdb-dap` o con `--gdb` por los pines. Y la sonda de las LaunchPad,
la **eZ-FET**, corre **emulada**: un F5528 —el modelo del F5529— que ejecuta el
firmware de TI de la MSP Debug Stack y habla Spy-Bi-Wire con el chip, contra la
que `libmsp430` y `mspdebug tilib` funcionan como contra la de verdad
(`make testezfet`, `ezfet-tilib`; las imágenes no se versionan).

```
./build/mcu-sim placas/msp_exp430g2et.xml verif/g2553/elf/ej_blink.elf --ms=500
make test430 testg2 testf5 testfr2 testfr5     # el núcleo y algunos chips
```

## Las tres plataformas

**Un solo Makefile.** La plataforma se detecta sola —por `OS=Windows_NT` o por
`uname`— y se puede forzar con una variable, que es lo único que hay que
ajustar:

```
make                                  # Linux o macOS, nativo
make PLATAFORMA=windows               # Windows con MinGW-w64 (MSYS2 o Git Bash)
make PLATAFORMA=windows CXX=x86_64-w64-mingw32-g++   # cruzado desde Linux
make plataforma                       # qué ha decidido: compilador, rutas, bibliotecas
```

Las tres variables que deciden todo son `PLATAFORMA` (`linux` | `macos` |
`windows`), `SYSTEMC_HOME` y `CXX`. `make plataforma` las imprime, y es lo
primero que hay que mirar cuando la compilación falla en una máquina nueva.

**Dónde se compila** lo decide una cuarta, `B`: por omisión `build/`, dentro
de `src/`, que es la que usan todos los ejemplos de este fichero. Con el
repositorio en una carpeta sincronizada conviene llevarlo fuera —`make
B=/c/build/mcu-sim mcu-sim`, y entonces el ejecutable es
`/c/build/mcu-sim/mcu-sim.exe`—. `make mcu-sim` copia allí las placas, sus
dibujos y los firmwares con el mismo árbol que aquí, así que se puede usar
desde esa carpeta igual que desde `src/` (`doc/compilacion.md` §2).

**Todo el modelo es C++17 y `<systemc>` salvo un fichero.** La única parte que
sabe en qué sistema operativo corre es `common/red.h`, que traduce entre los
sockets de Berkeley y Winsock: el descriptor es `int` y −1 en POSIX pero un
`SOCKET` **sin signo** en Windows —así que `if (s < 0)` allí es *siempre falso*
y el error se traga en silencio—, se cierra con `close` o con `closesocket`, y
el «ahora mismo no hay datos» se llama `EAGAIN` o `WSAEWOULDBLOCK`. Y una
tercera diferencia que no es de Windows sino de macOS: sin `MSG_NOSIGNAL`,
escribir en un socket que el otro extremo cerró manda un `SIGPIPE` que mataría
el proceso; allí se evita con `SO_NOSIGPIPE` al crear el socket.

Los dos usuarios de esa capa son los servidores de GDB (`common/gdb_rsp.h`) y el
cliente de RSP con el que la suite se prueba a sí misma
(`verif/gdb_client.h`). Ningún otro fichero de `src/` incluye una cabecera del
sistema.

```
make red        # compila y ejecuta 13 comprobaciones de la capa de red
make red PLATAFORMA=windows CXX=x86_64-w64-mingw32-g++    # solo compila y enlaza
```

`make red` no necesita SystemC, así que corre en cualquier sitio y sirve para
validar una plataforma nueva antes de pelearse con la biblioteca.

| Plataforma | Estado | Comprobado |
| :--- | :--- | :--- |
| Linux, g++ 11 a 15 | **verificado** | Las veinte suites, con las cifras de `verif/invariantes.txt`; `make red` 13/13; ASan + UBSan limpio (`make asan407`, `asan446`, `asan417`, `asanp4`, `asane4`, `asanserie`; con `asanc6`, D10-D11 fallan sin explicar, V-12). En el CI, Ubuntu 22.04, 24.04 y 26.04, con las SystemC 2.3.3, 2.3.4 y 3.0.2 de sus paquetes: las mismas cifras en las tres |
| Linux, clang | **verificado** | mismo resultado y mismo tiempo simulado al picosegundo |
| Windows, MSYS2 UCRT64 / MinGW-w64 | **verificado** | **Los tres invariantes son los mismos que en Linux, al picosegundo**: 2118/2118 con `resto` en `2240553274213 ps` antes de I-53 (huella `0x644FCE21`; antes de T-23, `2336217899213 ps` de total, igual que en Linux), 204/204 en `1033367277932 ps` y 165/165 en `718988288 ps`. Antes el del F407 salía 2 ms por debajo, y era el binario y nada más (**T-22**). Para que el ejecutable corra FUERA de MSYS2 hace falta el `-static` del Makefile: `doc/compilacion.md` §5.6 |
| macOS, clang, Apple Silicon e Intel | **verificado** | Por la integración continua, con la SystemC 3.0.2 de Homebrew: las mismas cifras que en Linux, al picosegundo |

**Desde el 2026-09-23 las cuatro plataformas las verifica la integración
continua en cada cambio**: todas las suites y sus invariantes al picosegundo
(`doc/integracion_continua.md`). Las cifras de la fila de Windows son las de
cuando se verificó a mano.

En Windows, además, MinGW usa por omisión el `printf` de msvcrt, que **no
entiende `%llu`**, y el modelo lo usa veintiocho veces; el Makefile pasa
`-D__USE_MINGW_ANSI_STDIO=1` para arreglarlo. Y enlaza con
`-static-libgcc -static-libstdc++`, de modo que el `.exe` no necesita las DLL de
MinGW instaladas: para repartirlo, eso no es un lujo.

**Cuando la compilación falla**, `doc/compilacion.md` es la guía completa: qué se
puede ajustar sin tocar el `Makefile` (`SYSTEMC_HOME`, `CXXSTD`, `EXTRA`,
`EXTRA_LD`) y un catálogo de errores ordenado **por síntoma**, empezando por el
más común de todos —el `undefined reference` a `sc_api_version_…`, que no
significa que falte la biblioteca sino que se compiló con otras opciones que las
tuyas.

**El netlist de la placa.** Todo lo que se suelda fuera del encapsulado vive en
`parts/` y se DECLARA: nodos, instancias y conexiones nominales. No queda ni un
`new` de pieza externa en `sc_main.cpp`. Volcarlo no simula nada.

```
./build/test407 --netlist            # la placa DECLARADA: nodos, instancias,
                                         # parámetros, referencias y conexiones
./build/test407 --inventario         # la placa CONSTRUIDA, vista desde el modelo
./build/test407 --valida             # comprueba la placa sin simular
```

Los dos dan los mismos 43 componentes, y la suite (T121) comprueba en las dos
direcciones que dicen lo mismo. Son distintos porque el primero es lo que se
pidió construir —con sus parámetros y sus referencias entre componentes— y el
segundo lo que hay.

**El modelo con la placa en un fichero.** Los MCUs, la placa que diga el XML y el
firmware que se les pase. Para cambiar de placa no hay que recompilar.

```
make mcu-sim
./build/mcu-sim placa.xml [firmware.bin] [ms]   # simula
./build/mcu-sim placa.xml --ms=2                # el tiempo, sin firmware por delante
./build/mcu-sim placa.xml --valida              # solo comprueba la placa
./build/mcu-sim placa.xml --gdb --port=3333     # stub de GDB por los pines SWD
./build/mcu-sim placa.xml --gdb-dap             # o el stub interno contra el DAP
./build/mcu-sim placa.xml --openocd             # o una sonda remote_bitbang para OpenOCD (3335)
./build/mcu-sim placa.xml --mcu TIPO            # el MCU, si la placa no lo dice
./build/mcu-sim sistema.xml --firmware N/u0=x.bin  # el firmware de ese chip
./build/mcu-sim sistema.xml --sin-firmware      # ninguno, aunque el XML lo diga
./build/mcu-sim sistema.xml --mcus              # sus MCUs, en XML
./build/mcu-sim placa.xml --contenido u0=f.hex  # la Flash, de f.hex y a f.hex al acabar
./build/mcu-sim placa.xml --contenido u0=f.hex --restore-rdp  # y su RDP, al de fabrica
./build/mcu-sim placa.xml --contenido u0=f.hex --restore-otp  # y la OTP de un F4, a 0xFF
./build/mcu-sim sistema.xml --memorias          # sus memorias no volatiles, en XML
./build/mcu-sim p4.xml --rom ninguna            # MSP432P4: sin ROM de DriverLib (o r1,
                                                #   o la de TI: un volcado o el .out de CCS)
./build/mcu-sim p4.xml --tlv tlv.bin            # MSP432P4: el TLV de una placa
./build/mcu-sim --help                          # y los tipos que sabe construir
```

Antes de simular valida dos veces y sin simular: la DECLARACIÓN (nodo
inexistente, pad que este encapsulado no saca, identificador repetido,
referencia hacia delante, tipo desconocido) y lo ELÉCTRICO (dos piezas
conduciendo el mismo nodo, un nodo externo que nadie gobierna). Véase
`doc/stm32f4xx/stm32f407vg_parts_paso3.md`, y `doc/parts.md` para el catálogo de
componentes con sus parámetros.

### Que no termine hasta que tú lo digas

Por omisión `sim` simula **100 ms y para**. Eso está bien para mirar una placa,
y no para trabajar con ella: lo normal es querer el simulador encendido mientras
tú programas, depuras o pulsas cosas, y que se apague cuando lo digas tú.

**La forma de hacerlo es pedir un stub de GDB.** Cualquiera de las tres opciones
sirve, porque lo que hace que no termine es que haya un puerto escuchando:

```
./build/mcu-sim placa.xml --gdb                 # sonda SWD por PA13/PA14, puerto 3333
./build/mcu-sim placa.xml --gdb-dap             # el stub interno contra el DAP
./build/mcu-sim placa.xml --port=3333           # implica --gdb
./build/mcu-sim placa.xml fw.bin --gdb          # lo normal: con firmware dentro
```

Y lo dice al arrancar:

```
[gdb] escuchando en localhost:3333
esperando a GDB; la simulacion no se detiene sola (Ctrl-C para salir)
```

A partir de ahí el tiempo simulado avanza indefinidamente y **se sale con
Ctrl-C**. No hace falta que GDB llegue a conectarse: el puerto se abre y la
simulación corre igual, así que `--gdb` vale también como «déjalo andando». Es
justo el modo de uso al que apunta el objetivo del proyecto —tener el simulador
esperando mientras STM32CubeIDE compila y se engancha—, y es el mismo modo en el
que dos chips se depuran a la vez, cada uno en su puerto.

**Tres consecuencias que conviene saber antes de dejarlo encendido:**

**1. Se salta el informe final.** El resumen de los LEDs se imprime cuando
termina la ventana de `--ms`, y en este modo no termina nunca. Con un stub, lo
que se ve por dentro se ve por GDB.

**2. Sin freno, corre tan deprisa como pueda y se come un núcleo.** Para eso
está `--tiempo-real`, que ata el avance simulado al reloj de pared:

```
./build/mcu-sim placa.xml --gdb --tiempo-real      # un segundo por segundo
./build/mcu-sim placa.xml --tiempo-real=4          # cuatro veces más rápido
./build/mcu-sim placa.xml --tiempo-real=0.5        # a la mitad, para mirar despacio
```

Medido: 2000 ms simulados salen en **0,033 s** sin freno, **2,000 s** con
`--tiempo-real` y **0,500 s** con `=4`; y esperando a GDB la CPU baja de
**99,6 % a 5,3 %**, porque dormir es dormir. Sin él, un LED que parpadea a 1 Hz
parpadea doscientas veces por segundo y no hay nada que mirar. El freno **solo
frena**: si el modelo va más lento que el tiempo real, sigue sin dormir y sin
acumular deuda.

**3. Redirigido a un fichero, los mensajes se pierden al matarlo.** En un
terminal la salida es línea a línea y se ve todo; con `> log.txt` es por bloques,
y un Ctrl-C se lleva lo que quedara en el buffer.

**Lo que NO es una forma de conseguirlo:** poner un `--ms` enorme. Termina igual,
solo que más tarde, no atiende a nada mientras tanto y —con el núcleo dormido o
en un bucle— llega al final en un suspiro: `--ms=10000` cuesta lo mismo que
`--ms=1` porque el coste va con los sucesos, no con el tiempo.

### Conectar un IDE: qué tipo de sonda elegir

**Esto no es un ST-LINK, es un servidor de GDB.** El stub habla el protocolo
remoto de GDB (RSP) por TCP, que es lo que habla `arm-none-eabi-gdb`; no habla
USB, ni el protocolo propietario de la sonda ST-LINK, ni el de su servidor.
Cualquier IDE que sepa «conéctate a un GDB remoto en este puerto» funciona.

**En STM32CubeIDE hay que usar `GDB Hardware Debugging`, no `ST-LINK`.**
Elegir `ST-LINK (ST-LINK GDB server)` y apuntarlo a `localhost:3333` falla con
un mensaje que despista mucho:

```
Could not verify ST device! Please verify that the latest version of
the GDB-server is used for the connection
```

No lo dice GDB: lo dice la capa de ST, que da por hecho que al otro lado está
*su* servidor hablando con una sonda ST-LINK de verdad y comprueba que así sea.
No lo está, así que corta. En el simulador se ve exactamente eso —`cliente
conectado` seguido de `cliente desconectado`— y **no es un fallo del stub**:
respondiendo desde un cliente RSP crudo, `qSupported`, `?`, `g`, `m` y
`qXfer:features:read:target.xml` contestan bien, y `m e0042000,4` devuelve
`13640110`, o sea el `DBGMCU_IDCODE` correcto `0x10016413` —DEV_ID `0x413`
(STM32F405/407/415/417), REV_ID `0x1001`—. El identificador está bien; lo que no
encaja es el tipo de sonda.

La configuración que sí vale, en **Run → Debug Configurations → GDB Hardware
Debugging**:

| Pestaña | Campo | Valor |
| :--- | :--- | :--- |
| Main | C/C++ Application | el `.elf` del proyecto |
| Debugger | GDB Command | el `arm-none-eabi-gdb` que trae CubeIDE |
| Debugger | Use remote target | ✔ |
| Debugger | JTAG Device | `Generic TCP/IP` |
| Debugger | Host / Port | `localhost` / `3333` |
| Startup | Reset and Delay, Halt | desmarcados (los hace `monitor reset` / `monitor halt`) |
| Startup | Load image, Load symbols | ✔ — el stub implementa `vFlashErase` / `vFlashWrite` |

**Compruébalo antes por la línea de órdenes**, que separa los dos problemas en
diez segundos: si esto funciona, el stub está bien y lo que falta es ajustar el
IDE.

```
arm-none-eabi-gdb tu_programa.elf
(gdb) target remote localhost:3333
(gdb) monitor reset
(gdb) load
(gdb) break main
(gdb) continue
```

**Más corto todavía: `cubeide/simulador.launch`.** Es esa misma configuración ya
hecha, para importar con *File → Import… → Run/Debug → Launch Configurations*;
solo hay que sustituir `TU_PROYECTO` por el nombre del proyecto y la ruta de su
`.elf`. Véase `cubeide/README.md`.

**Qué es exactamente lo que rechaza la sonda de ST.** Con la traza puesta se ve
que la sesión no muere por nada de GDB: `qSupported`, `target.xml`, `?`, `g` y
las lecturas de memoria se responden bien, y el último paquete antes del adiós
(`D`) es una orden `monitor` propia de ST:

```
monitor ReadAPEx 0x0 0xF8
```

—leer el registro `BASE` del AP 0, el puntero a la ROM table—. **El stub la
responde** desde ahora, y también `WriteAPEx`, con el valor en texto
(`0xE00FF003`); pero **el formato exacto que ST espera no está publicado**, así
que eso es una conjetura razonada y no un hecho verificado. Si el IDE arrancara
con la sonda de ST, mejor; mientras no se confirme, la configuración de arriba
es la que se sabe que funciona.

**Y si aun así se desconecta, la traza dice por qué:**

```
./build/mcu-sim placa.xml --gdb --traza-gdb
```

imprime cada paquete RSP que llega, y **el último antes de `cliente
desconectado` es el que no le gustó al otro extremo**. Un `+$#00` —respuesta
vacía— a un paquete que el cliente considere obligatorio es la forma habitual de
que una sesión se caiga sin más explicación.

**Los avisos, solo con `--verbose`.** Por omisión `mcu-sim` saca por stderr
solo los **errores**. Los **avisos** —lo declarado y no modelado de cada MCU
(`[ojo]`), las erratas que se disparan, un registro sin módulo, un conflicto
eléctrico que no para la simulación (`[elec]`), un dibujo que no se encuentra,
un puente por TCP sin `--tiempo-real`...— se callan, porque `mcu-sim-gui` pinta
en rojo todo lo que llega por stderr y entre tantos avisos los errores no se
veían. Con `--verbose` salen todos, como antes:

```
./build/mcu-sim placa.xml --verbose
```

La ventana recibe sus `T_AVISO` igual, con o sin `--verbose`: el interruptor es
solo de la consola.

**Las sondas y el fichero de ondas** (fase A del analizador lógico,
`doc/analisis_analizador_logico.md`). La ventana ve la simulación a
instantáneas; con `--vcd` y `--sonda`, `mcu-sim` graba **cada cambio** de las
señales elegidas, en su instante exacto, en un fichero VCD que abre cualquier
visor de ondas (GTKWave, Surfer, PulseView):

```
./build/mcu-sim placas/sondas_demo.xml --ms=1 --vcd ondas.vcd \
    --sonda ck --sonda qa --sonda qd --sonda clr:analogica --sonda LD1.encendido
```

* **Una sonda de nodo** es un nodo por su nombre (`PA5`, `qa`; en un
  sistema, `N/u0.PA5`, `S/J5.3`). Se engancha al nodo, que la llama en cada
  cambio: no muestrea. **Digital** por omisión —1 por encima de 1,65 V, 0
  por debajo, `z` flotando—, con otro umbral (`qa:digital:2.5`) o
  **analógica**, en voltios (`clr:analogica`).
* **Una sonda de observable** es lo que deja ver una pieza
  (`LD1.encendido`, `CR.tension`): se calcula al leerlo, así que se
  **muestrea** cada `--sonda-periodo` ns (1000 por omisión) y se apunta solo
  si cambia. Digital si su escala es de 0 a 1.
* **El VCD**: la escala de SystemC (1 ps), cada sonda en su ámbito
  (`N/u0.PA5` es N > u0 > PA5), los valores iniciales y luego solo lo que
  cambia; sin fecha, así que dos ejecuciones iguales dan el mismo fichero.
  `--valida` dice las sondas sin grabar; Ctrl-C cierra el fichero bien.
* **El coste**: una sonda de nodo, nada aparte del cambio que graba; sin
  sondas, ni eso. Las de observable despiertan cada periodo: dos segundos
  del blinky con una cada microsegundo tardan 0,85 s en vez de 0,05.
* **Lo que se ve de lo analógico** son los escalones del modelo: un
  condensador pone su nodo al día cada τ/5 (§9 del análisis, fase B2).

`placas/sondas_demo.xml` es el ejemplo, y `make ondas` lo vigila.

**Varios MCUs.** Una placa puede declarar los chips que lleva, cada uno con su
firmware, su modo de depuración y su puerto de GDB:

```xml
<mcu tipo="STM32F407VG" id="u0" depuracion="dap"   puerto_gdb="3333"/>
<mcu tipo="STM32F407VG" id="u1" depuracion="pines" puerto_gdb="3334"/>
```

**El MCU no se supone: se declara.** Con un `<mcu tipo="STM32F407VG" id="u0"/>`
en el XML, o con `--mcu TIPO` en la línea de órdenes —en mayúsculas o
minúsculas—. Si están **los dos, gana `--mcu`**, que sustituye el tipo del
`<mcu>` y lo dice (`[mcu] u0: --mcu STM32F417VG sustituye al STM32F407VG que
declara la placa`): es la manera de probar la misma placa con otro chip sin
tocar el fichero. Con dos o más `<mcu>`, `--mcu` no dice a cuál cambiar y es
un error.

Con un tipo que el programa no modele, el error lo dice y lista los que hay:

```
mcu u0: no se sabe construir un 'STM32F103C8'.
Los tipos que este programa modela son:
  STM32F405RG, ..., STM32F358CC
Un MCU de OTRA FAMILIA no es un parametro: es otro modelo, con su arbol de reloj y sus perifericos.
```

**Sin `<mcu>` ni `--mcu`, la placa va sin MCU.** Es lo que se quiere para
montar un circuito que solo es electricidad —una `Fuente`, una `Gnd`, LEDs y
pulsadores; `placas/fuente_y_masa.xml` es el ejemplo— y mirarlo en
`mcu-sim-gui`. Sin chip no hay pines implícitos: cada nodo se declara con
`<nodo id="..."/>` (y todos son externos sin decirlo), y un nodo llamado como
un pin de MCU —`PD12`, `VDD`, `u0.PA0`— es un error que da la pista de
declarar el chip, porque casi siempre es un `<mcu>` olvidado. Tampoco tienen
sentido, y se rechazan diciendo por qué, un firmware, `--gdb`, `--gdb-dap`,
`--port`, `--traza-gdb` ni `--ondas`.

Con un solo MCU valen los dos nombres, `PD12` y `u0.PD12`. **Con dos o más solo vale el cualificado**, y cada
chip lleva lo suyo en el XML: un firmware o un puerto sueltos en la línea de
órdenes ya no dicen a cuál y se rechazan nombrando los MCUs.

Con algún stub escuchando, `sim` no se detiene solo: se pueden abrir dos
sesiones de GDB a la vez, una por chip y cada una en su puerto. `placas/dos_mcu.xml`
es esa placa —dos F407 hablando por I2C—; la comparación entre los dos modos de
depuración y el resto está en `doc/multi_mcu.md`, §5.

**Varias placas enchufadas.** Un fichero `<sistema>` nombra placas —de su
fichero o escritas dentro— y dice cómo se enchufan: `<acopla>` dos `Conector`
pin a pin (o en espejo, cara a cara), o varios en pila como en PC/104, y
`<hilo>` dos nodos sueltos. Las placas
no cambian: el fichero de una Nucleo es el mismo que se simula sola. Todo lo
de la placa `A` se llama `A/...` (`A/LD2`, `A/u0.PA5`), y dentro de su fichero
`PA5` sigue siendo el pin de SU chip:

```
./build/mcu-sim placas/nucleo_y_shield.xml --ms=400
sistema 'nucleo-y-shield': 2 placas: N (nucleo-f446re), S (shield-leds)
  [acopla] N/CN5 con S/J5
  ...
  LED N/LD2 en N/u0.PA5: encendido  (3.02 V, 2.00 mA)
  LED S/LD_D13 en N/u0.PA5: encendido  (3.02 V, 3.09 mA)
```

El formato está en `doc/parts.md` §2.5, y el porqué en
`doc/analisis_placas_conectadas.md`.

**Puentes entre pines.** Dos pines pueden ser el MISMO punto eléctrico, no dos
puntos parecidos:

```xml
<nodo id="n_puente" externo="si" une="PB9 PD3"/>
```

Los pads que `une` nombra dejan de crear su propio `AnalogNet` y comparten este,
así que la superposición los resuelve juntos: bidireccional, sin retardo, y si
los dos conducen a la vez el conflicto sale —media tensión y sobrecorriente en
los dos pads—. Hay que declararlo porque el pad ata su nodo a un `sc_port` en el
constructor del MCU y un `sc_port` no se reata; por eso el fichero se lee ANTES
de construir el MCU. Un puente es permanente: para un enlace unidireccional que
haya que soldar y despegar entre pruebas está `SignalLink`. El banco lleva el
puente PB9–PD3 y lo comprueba T122; la comparación entre las dos formas está en
`doc/multi_mcu.md`, §4.5.

Algunas de las de `placas/`:

| Fichero | Qué es |
| :--- | :--- |
| `discovery_min.xml` | La **STM32F4DISCOVERY** entera: HSE de 8 MHz, LSE **declarado y desoldado** (como el zócalo vacío de la tarjeta), los cuatro LEDs, el pulsador azul (a VDD) y el negro de reset (a NRST), BOOT0/BOOT1 y los pines de depuración. Con su **dibujo**, `discovery_min.svg`, donde los dos pulsadores se tocan: el negro resetea el MCU mientras se mantiene, y al soltarlo arranca otra vez |
| `led_azul_5v.xml` | Un LED azul de 3,0 V colgado de 5 V con el cátodo al pin |
| `banco.xml` | La placa entera de la suite: 43 componentes de 20 tipos |
| `dos_mcu.xml` | Dos STM32F407 hablando por I2C, cada uno con su puerto de GDB |
| `nucleo_f446re.xml` | La **NUCLEO-F446RE**: LD2, B1 (USER, con el pull-up de 4K7 de la placa), **B2 (RESET, en NRST)**, el **VCP del ST-LINK** —un `PuenteSerie` en la USART2 (PA2 y PA3) por RFC 2217 en el 3355; D0 y D1 se quedan al aire, como con los puentes de fábrica—, sus cuatro conectores Arduino (CN5, CN6, CN8, CN9) y sus dos **morpho**, CN7 a la izquierda y CN10 a la derecha, con cada pin en el pad de la tarjeta, y el **+5V del USB** —una `Fuente` de 5 V con los 500 mA del ST-LINK, en CN6.5, CN7.18 y CN10.8—. Con su **dibujo**, `nucleo_f446re.svg`, que `mcu-sim-gui` enseña sin que nadie diga nada porque se llama como ella (`doc/parts.md` §2.6): cada pin de los seis conectores con su rótulo, como en los pinouts de ST, y en el rótulo su número de pin, en el grupo `numeros_pines` que la ventana enseña o esconde (`numera_rotulos.py`) |
| `shield_leds.xml` | Un shield Arduino de prueba, **sin MCU**: dos LEDs y un pulsador en sus conectores J5..J9 |
| `nucleo_y_shield.xml` | **Un `<sistema>`**: la Nucleo con el shield enchufado; el blinky enciende a la vez el LD2 de una placa y el LED de la otra |
| `pila_pc104.xml` | **Una pila PC/104**: un módulo CPU (`pc104_cpu.xml`) y dos de LEDs (`pc104_leds.xml`, el mismo fichero dos veces) con un solo `<acopla>` de tres conectores |
| `barra8_anodo_comun_rojo.xml` y las otras tres `barra8_*` | **Una barra de 8 LEDs**, como los módulos DM41A08: ánodo o cátodo común, roja o azul, cada LED con su resistencia de 2 kΩ y un conector de 9 pines, `P1`, con **nombre** en cada pin: el común, `P1.COM`, a la izquierda, y `P1.D1`..`P1.D8`. **El común no va por dentro a ningún sitio**: cada LED lleva las dos patillas a la vista (`doc/parts.md`, `Led`). Con su dibujo, `barra8_rojo.svg` o `barra8_azul.svg` |
| `barra8_en_nucleo.xml` | **Un `<sistema>`**: la barra de ánodo común cableada a la Nucleo con nueve hilos —D1..D8 a D9..D2, el común al pin D10—, y `verif/fw/barra8_demo`, una luz que corre con el común a 1 (se ve en una barra de ánodo común) y luego a 0 (en una de cátodo común) |
| `nucleo_f446re_barra8ac_azul.xml` | **Un `<sistema>`**: la barra azul de ánodo común cableada a los **morpho** de la Nucleo —`P1.D1`..`P1.D8` a PC0..PC3 y PB12..PB15 por CN7 y CN10, `P1.COM` a VDD por CN7.5— y el **FT232RL** en la USART1 (RX, TX y GND a CN10.21, CN10.33 y CN10.20), y `verif/fw/barra8_morpho`, una luz que corre con cada pin a cero y que habla por los dos puertos serie: el VCP (3355) y el adaptador (3356) |
| `ftdi_ft232rl.xml` | **Un adaptador USB-serie FT232RL, sin MCU**: el conector de 6 pines `P1` (DTR, RX, TX, VCC, CTS, GND), el **jumper** `JP1` (5V, VCC, 3.3V) que elige la tensión de VCC con su `puente=`, y un `PuenteSerie` cuyas patillas siguen a VCC (`vccio`). Con su dibujo, `ftdi_ft232rl.svg`, que enseña el puente donde está |
| `ky040.xml` | **Un módulo KY-040, sin MCU**: un `Encoder` de 30 clics por vuelta en código Gray y su pulsador del eje, con el conector acodado de 5 pines `P1` (CLK, DT, SW, VCC —serigrafiado `+`— y GND), los pull-ups de 10 kΩ de CLK y DT a VCC (dos `Resistencia`) y SW sin pull-up, como en el módulo. Con su dibujo, `ky040.svg`, con un mando en el centro que gira el encoder con la rueda del ratón y lo aprieta con un clic |
| `ky040_24ppr.xml` | **El KY-040 de 24 pulsos por vuelta, sin MCU**: el mismo módulo, conector, pull-ups, pulsador y dibujo que `ky040.xml`, con un `Encoder` de 24 clics y **un ciclo entero por clic** (`pulsos="24"`, 24 PPR): en el reposo CLK y DT altos, y en cada clic los cuatro estados del código Gray, con un solo flanco de bajada de CLK |
| `tft_128x160.xml` | **Una pantalla TFT de 1,8" y 128x160 con su ST7735S, sin MCU**: un `Tft128x160` por SPI de cuatro hilos y su conector acodado de 8 pines `P1` a la derecha (VCC, GND, CS, RESET, AD —serigrafiado `A/D`—, SDA, SCK y LED). Lo que se ve es lo que enseñaría la de verdad: blanca hasta que la despiertan, ruido al encenderla sin borrarla, su memoria con MADCTL, desplazamiento, modo parcial, ocho colores e inversión, y negra sin luz. Con su dibujo, `tft_128x160.svg`, sobre cuyo vidrio la ventana pinta la imagen; montada en otra postura, `giro="90"`, `"180"` o `"270"` en el sistema gira el dibujo y la imagen con él |
| `nucleo_f446re_tft.xml` | **Un `<sistema>`**: la pantalla cableada con ocho hilos a los conectores Arduino de la Nucleo —SCK y SDA al SPI1 (D13, D11), CS, A/D y RESET a D10, D9 y D8, VCC y LED a 3,3 V— y `verif/fw/tft_demo`, que lee su ID por SDA (7C89F0, por el VCP), la despierta y dibuja: el título, ocho barras de color y un cuadrado que va y viene. `verif/fw/tft_prueba` prueba el chip cosa a cosa con el mismo cableado (`make gui-marcha` M7) |
| `servo_sg90.xml` | **Un servo SG90 sin MCU**: un `Servo` a 5 V, de −90 a +90 grados con pulsos de 1 a 2 ms cada 20 ms y 0,12 s por cada 60 grados, con su conector acodado de 3 pines `P1` debajo (VCC, GND y PWM). Al arrancar, el eje está en un ángulo al azar, como el de verdad. Con su dibujo, `servo_sg90.svg`: el cuerpo azul o negro y el aspa —una, dos, cuatro o seis palas, o un disco, con una marca roja— son variantes que elige el servo, y el aspa gira con el ángulo |
| `servo_hs422.xml` | **Un servo Hitec HS-422 sin MCU**: el mismo `Servo` con las cifras de Hitec —de 4,8 a 6 V, de −60 a +60 grados con pulsos de 0,9 a 2,1 ms cada 20 ms, 0,21 s por cada 60 grados a 4,8 V y 0,16 a 6 V, banda muerta de 8 µs, 8, 155 y 625 mA en reposo, en marcha y bloqueado— y el mismo conector `P1` (VCC, GND y PWM). Con su dibujo, `servo_hs422.svg`: el cuerpo negro a su tamaño (40,6 × 19,8 mm, orejas de 53,4 mm) y las cinco aspas, que giran con el ángulo |
| `nucleo_f446re_servo.xml` | **Un `<sistema>`**: la Nucleo con el servo —su señal en D5, PB4, el TIM3; su VCC en el `+5V`—, un KY-040 en D2, D3 y D4 y la pantalla TFT de pie (`giro="90"`), con `verif/fw/servo_demo`: cada clic del encoder mueve el servo 5 grados, apretar el eje lo centra, y la pantalla —MADCTL 0x00— enseña un cuadrante con la aguja, el ángulo y el pulso. `verif/fw/servo_prueba` prueba el servo con una secuencia de pulsos (`make gui-marcha` M8). Cada placa lleva su sitio en la ventana, `x=` e `y=` en su `<placa id>` (`doc/parts.md` §2.6) |
| `nucleo_f446re_encoder_tft_servo.xml` | **Un `<sistema>`**: la Nucleo con el servo SG90 de aspa en cruz en D5 (PB4, el TIM3) y el `+5V`, el **KY-040 de 24 PPR** en D2, D3 y D4, la pantalla TFT de pie —con su RESET en D6, para dejar D7 y D8 al TIM1 del sistema ampliado— y el **FT232RL** en la USART3 por el morpho (PC10 y PC11, CN7.1 y CN7.2, con su jumper en 3.3V), con `verif/fw/encoder_tft_servo`: cada clic mueve el servo 7,5 grados —una vuelta del mando, de punta a punta—, apretar el eje lo centra, la pantalla enseña la aguja, y el FTDI cuenta cada cambio y escucha `+`, `-` y `0` (`make gui-ordenes` O9) |
| `l298n.xml` | **Un módulo L298N, sin MCU**: el doble puente en H `L298` (`U1`), el 78M05 que saca los 5 V de la lógica de la alimentación (`Regulador`, `U2`), sus diodos de libre circulación (`diodos="si"`) con su puente **5V-EN** (`JP5`), el LED de los 5 V, las bornas de los dos motores (`MA`, `MB`) y la de la alimentación (`X1`: +12V, GND, +5V), y la tira de abajo con los **puentes de ENA y ENB** puestos de fábrica (`JA`, `JB`), que un sistema quita con `<jumper ref>` para darles PWM. Con su dibujo, `l298n.svg`, generado por `dibuja_motores.py` |
| `motor_tt_encoder.xml` | **Un motorreductor TT de 1:48 con un encoder de 24 PPR, sin MCU**: un `MotorCC` con las cifras del de verdad —250 rpm y 160 mA en vacío, 1,5 A bloqueado, a 6 V— con 1,5 mH de inductancia, y un disco de 24 ventanas de través en el eje de salida, con su plaquita de dos sensores en cuadratura; los terminales `M.ROJO` y `M.NEGRO` y la tira `P1` (VCC, GND, A, B). Con su dibujo, `motor_tt_encoder.svg`, cuyo disco gira con el eje |
| `fuente_laboratorio.xml` | **Una fuente de laboratorio, sin MCU**: una `Fuente` de 7,5 V con el límite en 3 A y `media_ms="100"` —su display enseña la corriente y la tensión de media, como el de verdad: la ventana las escribe dentro, con el efecto `display` de la tabla de enlaces; y se rodea de rojo al limitar—, con sus bornas `P1.ROJO` y `P1.NEGRO`. Con su dibujo, de `dibuja_motores.py` |
| `fuente_laboratorio_7v.xml` | **La misma fuente, ajustada a 7 V**, con el mismo límite de 3 A y el mismo dibujo (`ilustracion="fuente_laboratorio.svg"`). Un `<sistema>` no cambia los atributos de las piezas de sus placas, así que la tensión ajustada es otra placa. Con 7 V en la borna VS de un L298N, a un motor TT de 6 V le llegan de 5 a 5,5 V a toda marcha |
| `nucleo_f446re_encoder_lcd_servo_2xmcc.xml` | **Un `<sistema>`**: `nucleo_f446re_encoder_tft_servo.xml` con el mismo cableado, más el L298N —ENA y ENB al TIM4 en D15 y D14, IN1..IN4 a A2..A5—, dos motorreductores con su encoder —el del A al TIM2 por A0 y A1, el del B al TIM1 por D7 y D8, los dos en modo encoder— y la fuente de laboratorio, que enseña en su display lo que gastan —la lógica del L298N va al +5V de la Nucleo, sin el 5V-EN—, con `verif/fw/encoder_lcd_servo_2xmcc`: el mando pide el PWM, un 10 % por clic; la pantalla enseña las rpm de los dos con una barra, el servo hace de aguja de las del A, y el FTDI lo cuenta (`make gui-ordenes` O10; las piezas, `make gui-marcha` M9) |
| `nema17_3018.xml` | **El NEMA 17 de la fresadora 3018, sin MCU** (fase F1a de `doc/analisis_cnc.md`): un `MotorPaP` de 200 pasos, 0,25 N·m y 1,3 A —2,4 Ω, 2,8 mH y 34 g·cm², estimados: VEVOR no publica sus cifras— con sus cuatro hilos `M.A1`, `M.A2`, `M.B1` y `M.B2`. En su dibujo, el eje gira con el rotor |
| `st5918l3008.xml` | **El Nanotec ST5918L3008-A (NEMA 23), sin MCU**: un `MotorPaP` de 1,87 N·m con las cifras de la ficha —3 A, 1 Ω y 1,9 mH de media bobina, 480 g·cm²—, un motor de ocho hilos montado **en paralelo** (`conexion="paralelo"`: 4,2 A, 0,5 Ω y 1,9 mH); los mismos cuatro terminales. Tras un driver de 4,2 A, su par máximo cae al 70 % hacia las 650 rpm a 24 V y hacia las 1300 a 48 V (`make gui-cnc`, C2) |
| `pololu_a4988.xml` | **El módulo Pololu del A4988, sin MCU**: un `DriverPaP` con `modelo="A4988"` y Vref a 0,6 V (1,1 A), R1 de SLEEP a la lógica, y sus dos tiras: `J1` (EN, MS1, MS2, MS3, RST, SLP, STEP, DIR) y `J2` (VMOT, GND1, 2B, 2A, 1A, 1B, VLOG —el VDD del serigrafiado—, GND2). RST va al aire, como en el de verdad: se une a SLP |
| `motor_775.xml` | **El motor 775 del cabezal, sin MCU** (fase F1b de `doc/analisis_cnc.md`): un `MotorCC` de 24 V y 10 000 rpm en vacío, sin reductora —la corriente de bloqueo, la constante de tiempo y sus 0,15 mH son estimaciones—, con sus terminales `M.ROJO` y `M.NEGRO`. Sus mandos, `bloquear` y `carga`, son la fresa clavada y el par del corte |
| `modulo_mosfet.xml` | **El módulo MOSFET del cabezal, sin MCU**: un `Mosfet` IRLZ44N de lado bajo con su diodo de libre circulación y 10 kΩ de la puerta a masa; sus bornas `X1` (VIN, GNDP), `X2` (MAS, MENOS) y `P1` (SIG, GND). Sin el diodo, se avisa en el primer hueco del PWM |
| `ibt2.xml` | **El módulo IBT-2, sin MCU**: dos `MedioPuente` BTS7960, uno por borna del motor, con sus entradas por el 74HC244 del módulo; `P1` (RPWM, LPWM, R_EN, L_EN, R_IS, L_IS, VCC, GND), `X1` (BMAS, BMENOS) y `X2` (MMAS, MMENOS). R_IS y L_IS son fuentes de corriente |
| `motor_jgb37_encoder.xml` | **Un motorreductor de 37 mm con encoder Hall (JGB37-520), sin MCU**: un `MotorCC` de 12 V y 333 rpm en el eje de salida, de 1:30, con 11 pulsos por vuelta del motor —330 del eje de salida, 1320 cuentas—; `M.ROJO`, `M.BLANCO` y la tira `P1` (VCC, GND, A, B) |
| `nucleo_f446re_ibt2_jgb37.xml` | **Un `<sistema>`**: un eje servo de continua —la Nucleo, el IBT-2 con RPWM y LPWM en el TIM4 (D15 y D14), R_EN y L_EN en A2 y A3, el motorreductor de 37 mm con su encoder en el TIM2 (A0 y A1) y la fuente de laboratorio— con `verif/fw/cnc_pid`, un PID de posición: una vuelta del eje de salida y media atrás, con LD2 encendido cuando el error es de 4 cuentas o menos (`make gui-cnc`, C3) |
| `db59l024035_a.xml` | **El BLDC Nanotec DB59L024035-A (NEMA 23), sin MCU** (fase F1c de `doc/analisis_cnc.md`): un `MotorBLDC` de 24 V, 3500 rpm y 0,47 N·m a 9,4 A —5 N·cm/A, 0,22 Ω y 0,29 mH entre fases, 119 g·cm², tres pares de polos—, con sus fases `M.U`, `M.V` y `M.W` y el cable de los Hall `P1` (VCC, GND, H1, H2, H3). En su dibujo, el eje gira con el rotor |
| `controlador_tipo_c5e.xml` | **Un controlador de motor tipo C5-E, sin MCU**: un `ControladorMotor` de reloj y dirección en lazo cerrado, de 12 a 48 V y 10 A, a 2000 pasos por vuelta, con salida de freno y de error; sus bornas `X1` (VCC, GND), `X2` (U, V, W), `X3` (5V, GND, H1, H2, H3), `X4` (5V, GND, A, B) y `X5` (STEP, DIR, EN, BRK, ERR, GND). Si el motor no puede seguir, se para y lo dice (`make gui-cnc`, C4) |
| `eje_z_tr8.xml` | **Un eje Z completo de una fresadora de sobremesa, sin MCU** (fase F2 de `doc/analisis_cnc.md`): el NEMA 17 con su eje de 5 mm, un `Acople` de espiral de 5 a 8, un `Husillo` Tr8x2 de 200 mm con 0,03 mm de holgura —se sujeta solo: sin corriente, el cabezal no se cae— y el `Carro` Z de 1,2 kg y 72 mm de recorrido, vertical, en una `<transmision>`; los cuatro hilos del motor en `M`. En su dibujo, de lado y a 1:2, el carro sube y baja con su posicion y un display ensena su cota (`make gui-cnc`, C5) |
| `eje_z_48v.xml` | **El eje Z de la versión de 48 V, sin MCU** (fase F5 de `doc/analisis_cnc.md`): el BLDC con su controlador en lazo cerrado y encoder, un `Freno`, una reductora planetaria 3:1, un husillo de bolas 1605 y un cabezal de 12 kg; una fuente CONMUTADA de 48 V (`absorbe="no"`), el `Condensador` del bus y la resistencia de frenado (`ChopperFrenado`); el final de Z, un inductivo de 24 V, por un `Optoacoplador`. Al frenar, la energía vuelve al bus; sin la resistencia, salta la protección del controlador (`make gui-cnc`, C9) |
| `cnc_shield_v3.xml` | **La CNC Shield V3 de Protoneer, sin MCU** (fase F3 de `doc/analisis_cnc.md`): los conectores Arduino, los zócalos Pololu `SX1`/`SX2`, `SY1`/`SY2` y `SZ1`/`SZ2` con los nombres de `pololu_a4988.xml`, las tiras de los motores `MX`, `MY` y `MZ`, los jumpers de micropasos (de fábrica, 1/8), los finales `FIN` (D9, D10, D11), `SPN` (D12, D13), `COOL` (A3), `CTL` (ABORT, HOLD, RESUME, ESTOP, SDA, SCL) y `PWR` |
| `fresadora_3020.xml` | **La mecánica de una fresadora 3020, sin MCU**: X e Y con Tr8x8 y Z con Tr8x2, sus finales, la sonda de herramienta, la seta de emergencia de dos contactos, la fuente de 24 V, las cotas y **la pieza** (fase F4): un bloque de MDF de 100 x 60 x 12 mm con su mapa de alturas, que la fresa va comiendo (`Pieza`). En el dibujo, planta y alzado, con la herramienta, un display con las tres cotas y lo mecanizado sobre la mesa (`make gui-cnc`, C8). Y su **vista 3D** (`<vista3d>`, fase F8): la máquina en cajas y cilindros que se mueven con los carros, los husillos que giran y la pieza como una superficie, con sus alturas en una segunda imagen, `alturas` (`make gui-cnc`, C14) |
| `cnc_3020.xml` | **Un `<sistema>`: la 3020 entera**, con la Nucleo-F446RE, la shield, tres A4988, la mecánica y el cabezal 775 con su módulo MOSFET, y `verif/fw/cnc`, un control propio que habla como GRBL: `G0`–`G3`, `$H`, `G38.2`, `M3`/`M5` y la seta que corta los drivers (`make gui-cnc`, C6). Un `<ref>` de sistema lleva el corte de la pieza al motor del cabezal, que lo frena (C8) |
| `cnc_3020_grblhal.xml` | **La misma 3020 con grblHAL sin modificar** (`verif/fw/grblhal`, GPL-3: no se versiona, lo baja y lo construye `make grblhal`) y el cableado de su mapa para la shield: el final de Z en `FIN.ZMAX` (D11) y el PWM del cabezal en `SPN.DIR` (D13, también LD2); sin sonda, que ese mapa no tiene. Sus entradas son NC: con los finales y la seta de esta máquina, `$5=7` y `$14=70` (`make gui-cnc`, C7) |
| `sn65hvd230.xml` | **Un módulo transceptor CAN SN65HVD230, sin MCU** (fase F6 de `doc/analisis_cnc.md`): el `CanTransceiver` de 3,3 V y los 120 Ω del final del bus (`CanWire`) |
| `eje_x_canopen.xml` | **Un eje X con su controlador por CANopen, sin MCU** (fase F6): un `ControladorMotor` con `mando="canopen"` —nodo 1, 500 kbit/s, CiA 402 con el perfil de posición, el de velocidad y el homing—, un BLDC con encoder, un husillo de bolas 1605, un carro de 10 kg, su final de abajo y un `AnalizadorCan` que apunta lo que pasa por el bus |
| `eje_canopen.xml` | **Un `<sistema>`: un eje por el bus de campo**, la Nucleo con el transceptor en su CAN1 y `verif/fw/canopen`, un maestro CANopen: boot-up, SDO, NMT, SYNC, la máquina de estados del accionamiento, el homing, `G mm` y `V mm/s` por el VCP (`make gui-cnc`, C10) |
| `db42s01.xml` | **El BLDC Nanotec DB42S01 (NEMA 17, 48 V, 31 W), por fases, sin MCU** (fase F7): un `MotorBLDC fases="si"` —tres fases en estrella con la f.e.m. trapezoidal— y sus Hall |
| `x_nucleo_ihm07m1.xml` | **La X-NUCLEO-IHM07M1, sin MCU** (fase F7): el L6230 (`PuenteTrifasico`) en los morpho de la Nucleo —IN en PA8 a PA10, EN en PC10 a PC12, DIAG-EN en PA6—, los Hall en PA15, PB3 y PB10, y los shunts con sus amplificadores (`Amplificador`) en PA0, PC1 y PC0: uno o tres, con J5 y J6, como en la placa (de fábrica, uno) |
| `fuente_24v.xml` | **Una fuente conmutada de 24 V y 5 A, sin MCU** (fase F7) |
| `nucleo_ihm07m1_db42.xml` | **Un `<sistema>`: el BLDC conmutado por el MCU**, la Nucleo con la IHM07M1, el DB42S01 y la fuente de 24 V, con `verif/fw/bldc6`: seis pasos por los Hall en el TIM2, el lazo de velocidad, la sobrecorriente por el freno del TIM1, la conmutación senoidal y la FOC con los tres shunts (J5 y J6 en 1-2); `R rpm`, `D %`, `I A`, `M 0\|1\|2`, `S`, `C` y `?` por el VCP (`make gui-cnc`, C11 a C13) |
| `cripto_f417.xml` | Una placa mínima con un **STM32F417VG**, el del acelerador criptográfico: lo que cambia no se ve en los pines, sino en el mapa de memoria (el CRYP y el HASH) |
| `nucleo_f446re_vcp.xml` | La Nucleo con su **VCP del ST-LINK** por RFC 2217, aparte de `nucleo_f446re.xml` para no mover el invariante de `test446`; con `verif/fw/vcp_demo` (`doc/puente_serie.md`) |
| `vcp_memoria.xml`, `vcp_tcp.xml` y `vcp_rfc2217.xml` | Un F407 con un **puente UART** en la USART2, a la memoria, por TCP y por RFC 2217: las fases D2, D3 y D5 de `doc/analisis_puente_serie.md` |
| `stm32f3discovery.xml` | La **STM32F3DISCOVERY** (revisión E) [UM1570]: la rosa de ocho LED (PE8 a PE15), B1 y B2, los 8 MHz del MCO del ST-LINK, el **VCP** en la USART1, los sensores —el giróscopo `U5` y la brújula `U3`, con su `Postura` `MOV`— y sus dos tiras de 50 pines. Con su **dibujo**, `stm32f3discovery.svg` (`make f3-discovery`) |
| `stm32f3discovery_d.xml` | La misma, de la **revisión D**: un L3GD20 y un LSM303DLHC en lugar del I3G4250D y el LSM303AGR |
| `dos_f3discovery.xml` | **Un `<sistema>`**: dos Discovery cableadas por UART, SPI3 e I2C1, para los ejemplos *TwoBoards* de STM32CubeF3, con `pullup_i2c.xml` en el bus (`make f3-vcp`) |
| `pullup_i2c.xml` | **Dos pull-up de 4,7 kΩ para un bus I2C, sin MCU**, en una tira de cuatro pines |
| `stm32f3discovery_boot0.xml` | **Un `<sistema>`**: la Discovery con BOOT0 a VDD —arranca el **cargador de sistema**— y un FT232RL en la USART1, para `stm32flash` (`make f3-stm32flash`) |
| `msp_exp432p401r.xml` | La **MSP-EXP432P401R** [SLAU597F]: LED1 y el RGB tras sus jumpers JP8-JP11, S1, S2 y S3 (RESET), los dos cristales, el **bloque J101** del XDS110 con sus diez puentes, el backchannel en el 3356, las cuatro tiras **BoosterPack** J1-J4, el conector del borde J5 (2x19) y las tiras de 3V3 y 5V. Con su **dibujo**, `msp_exp432p401r.svg` |
| `msp_exp432e401y.xml` | La **MSP-EXP432E401Y** [SLAU748B]: D1-D4, USR_SW1/2, RESET y WAKE, los dos cristales, J101, **JP1** (de dónde salen los 5 V), **JP4 y JP5** (la UART0 al XDS110 o el CAN0 a la BoosterPack 2), las **dos BoosterPack XL** (J1-J4 y J5-J8), los 98 agujeros de J10 y J12/J13. Con su **dibujo**, `msp_exp432e401y.svg` |
| `boostxl_edumkii.xml` | La **BOOSTXL-EDUMKII**, sin MCU [SLAU599B]: joystick, acelerómetro, micrófono, pulsadores con sus pull-ups, RGB, zumbador, pantalla, OPT3001 y TMP006, el conector del servo, las pinzas, y el **jumper J5** que lleva J4.39 al rojo del RGB (de fábrica) o a la luz de la pantalla. Con su **dibujo**, `boostxl_edumkii.svg` |
| `msp_exp432p401r_edumkii.xml` y `msp_exp432e401y_edumkii.xml` | **Dos `<sistema>`**: la EDUMKII en cada LaunchPad por J1-J4, con `edumkii_demo` y `e4_edumkii`; en la del E4, el J5 en la luz de la pantalla con `<jumper ref>` (`make p4-edumkii` y `make e4-edumkii`) |
| `fuente_y_masa.xml` | **Sin MCU**: una `Fuente` de 3,3 V y una `Gnd`, cada una con su límite de corriente, LEDs y dos pulsadores que las cortocircuitan para ver la sobrecorriente en `mcu-sim-gui` |
| `logica/74hc00.xml` … `logica/cd4510b.xml` | **Un chip de la serie 7400 por placa, sin MCU** (fases L2, L4 a L6 de `doc/analisis_logica_7400.md`): las 16 funciones de puertas, las 13 combinacionales, las 15 secuenciales y las 18 del nivel D (displays de 7 segmentos y contadores BCD), cada una en la familia en que se fabrica —HC; LS el 47, 48, 49, 247, 248 y 90 (`74ls47.xml`); la serie 4000B el 4026, 4033, 4510 y 4029 (`cd4026b.xml`)—, cada una un `Conector` `J1` con las patillas del DIP por su número y la pieza `Logica` `U1` soldada a ellas, sin alimentación. Su dibujo es el de la **función** —las puertas con su símbolo, o un bloque con las entradas a un lado y las salidas al otro; el hilo `U1.<patilla>` de cada señal y la punta `J1.<n>`—. **Generadas** por `biblioteca/herramientas/dibuja_logica.py` desde `funciones.xml` (`make biblioteca-logica`); otra familia es la misma placa con otro `ref=` |
| `logica_banco.xml` | **Un `<sistema>` sin MCU**: el 74HC00 de `logica/74hc00.xml` con un banco —una `Fuente` de 5 V, dos pulsadores con pull-down en 1A y 1B y un LED en 1Y— y las entradas de las otras tres puertas a masa. El LED se apaga solo con los dos pulsados. Lo vigila C24 de `make gui-sistema` |
| `display7_catodo_comun_rojo.xml`, `display7_anodo_comun_rojo.xml` | **Un display de 7 segmentos** (fase L6): ocho `Led` de dos patillas —`A`-`G` y `DP`, los ids de sus segmentos en `display7_rojo.svg`, que la ventana enciende con el efecto `brillo`— de 330 Ω y 20 ms de persistencia (multiplexado, se ve la media), con el común en `P1.COM`. Las escribe `dibuja_display7.py` |
| `sondas_demo.xml` | **Una placa para mirar con sondas** (fase A del analizador lógico): un reloj de 100 kHz que cuenta un 74HC393, con el reset al encender de un condensador y un LED en la última salida. Su cabecera trae la orden con `--vcd` y las `--sonda`. Lo vigila `make ondas` |
| `protocolos_f407.xml` | **Un F407 con sus tres buses serie a la vista**, para los decodificadores del analizador lógico (fase F): la USART2 a un puente en memoria, el SPI1 maestro y el SPI2 esclavo unidos por tres pistas, y el I2C1 con una EEPROM 24Cxx. El firmware dice cuál se usa: `vcp_demo`, `spi_demo` o `i2c_demo`. Lo vigila `make ondas` (O13) |
| `zocalo_dip20.xml` | **Un zócalo DIP de 20 patillas**: un `Conector` `ZIF` de 2×10 en U (`numeracion="dip"`) y una tira `TIRA` de 20 con cada pin soldado a la patilla de su número. Un chip de 20 o menos entra con `<acopla primer_pin>` |
| `logica_zocalo.xml` | **Un `<sistema>` sin MCU**: el 74HC00 (DIP14) en el zócalo de 20 con `primer_pin="1"`, y el banco de `logica_banco.xml` cableado al zócalo: la VCC del chip (su 14) es la 20 del zócalo. Lo vigila C25 de `make gui-sistema` (`doc/analisis_acople_compatible.md`) |
| `logica_contador7.xml` | **Un `<sistema>` sin MCU**: un 74HC4518 que cuenta las pulsaciones de SC, un 74HC4511 y el display de cátodo común; SR pone la cuenta a 0, y un condensador lo hace al encender (el estado de un chip arranca en X). Lo vigila C24 de `make gui-sistema` |

Los **números de pin** de los rótulos de los dibujos de las placas con MCU —la
NUCLEO-F446RE, la STM32F3DISCOVERY, las LaunchPad de TI y las ESP32— van en su
grupo `numeros_pines`, que `mcu-sim-gui` enseña o esconde con su botón de
números de pin; cada uno con el id `REF.k#numero`, para que la ventana numere
ella los pines sin rótulo. Los pone `placas/numera_rotulos.py`, al que llaman
`dibuja_st.py`, `dibuja_esp.py` y `dibuja_ti.py`; los dibujos que no salen de
ellos (la Nucleo, la MSP-EXP430FR2433) se numeran a mano con él (`doc/parts.md`
§2.6).

`banco.xml` está **generado** por el propio modelo y versionado a propósito. Se
regenera con

```
./build/test407 --netlist > placas/banco.xml
```

No declara `<mcu>` —el chip del banco lo construye el código, no el XML—, así
que para montarla con `mcu-sim` hay que decírselo:

```
./build/mcu-sim placas/banco.xml --mcu STM32F407VG --valida
```

Y como el volcado es determinista, `git diff --exit-code placas/banco.xml`
después de regenerarlo dice si la placa del banco ha cambiado sin querer. Es la
única forma de ver ese cambio: en `sc_main.cpp` está repartido por el bloque de
elaboración, y aquí sale en una línea de diff.

**Depuración interactiva desde un IDE.** El modelo lleva DOS servidores
GDB/RSP, con el mismo protocolo y las mismas respuestas, que se diferencian
solo en cómo llegan al DAP:

```
./build/test407 --gdb     [--port=3333] [imagen.bin]   # por los pines SWD
./build/test407 --gdb-dap [--port=3333] [imagen.bin]   # por dentro, al DAP
```

Ninguno de los dos ejecuta la suite: levantan el modelo y abren el puerto.
Desde Eclipse CDT, STM32CubeIDE o un `arm-none-eabi-gdb` a pelo, `target
extended-remote localhost:3333` da una sesión completa —descarga a Flash
incluida— igual que contra una placa con un ST-LINK.

- `--gdb` es la SONDA (`verif/gdb_stub.h`): se suelda a PA13/PA14 y habla SWD
  bit a bit, con su reset de línea, sus ACK y su paridad. Es el modo fiel, y el
  único que verifica el propio protocolo de transporte.
  Véase `doc/stm32f4xx/stm32f407vg_fase6_gdb.md`.
- `--gdb-dap` es el stub INTERNO (`core/gdb_stub_dap.h`): el núcleo reserva los
  cinco pines de depuración (PA13/14/15, PB3-SWO y PB4) sin usarlos y crea
  dentro de sí un stub pegado al AHB-AP. Un acceso pasa de ~100 flancos de
  SWCLK a una transacción TLM: **x390** en tiempo simulado (medido en T97).
  El criterio para elegir uno u otro está en
  `doc/stm32f4xx/stm32f407vg_fase6_gdb2.md`.

La elección es un parámetro del núcleo, no una opción del banco:
`CortexM4F core{"core", DBG_PINES}` o `DBG_INTERNO`, con los alias
`CortexM4F_Pines` y `CortexM4F_GdbDap` para fijarlo en tiempo de compilación.

## Estructura

| Carpeta | Contenido |
| :--- | :--- |
| `common/` | `tabla_ciclos.h` (de ciclos de reloj a tiempo, por tabla y no con una división en cada acceso). Tipos de bus y extensión AHB, las regiones de la ARQUITECTURA ARMv7-M (código, SRAM, periférico, bit-banding, PPB) y los cuatro modos de energía (`ahb_types.h`, que desde la fase 1 del plan del F446 **ya no contiene nada del F407**: las bases de los periféricos, la tabla de sectores y los topes de frecuencia viven en `soc/f4_mapa_perif.h`, que se incluye desde allí para que ningún fichero tuviera que cambiar su `#include`); nodo analógico de pin (`analog_net.h`); generador de reloj reprogramable (`clock_gen.h`); clase base de esclavo con byte enables y respuestas AHB (`periph_base.h`); el motor del Remote Serial Protocol de GDB, compartido por los dos stubs y con el transporte como interfaz virtual (`gdb_rsp.h`) |
| `pins/` | `encapsulado.h` (EL ENCAPSULADO COMO DATO: una máscara de 16 bits por puerto que dice pin a pin qué sale al plástico, con los seis de la familia —LQFP64, WLCSP90, LQFP100, LQFP144, LQFP176 y UFBGA176— y el recuento de E/S del datasheet como contraste; era una función estática y era el obstáculo que impedía describir los otros diez miembros), `pad.h` (frontera V/I float <-> digital, Schmitt con histéresis, open-drain, pulls, rango y corriente), `pin_mux.h` (pads + mux AF + ruta analógica), `af_types.h` (tipos del mux), `power_pads.h` (VDD/NRST/BOOT0, POR/PDR/BOR y la CARGA que el MCU presenta sobre VDD y VBAT según su modo de energía, medible en float con su caída de tensión) |
| `bus/` | `camino_directo.h` (el atajo del núcleo de los STM32F4 a la Flash y la SRAM, con el mismo coste que la matriz y sin transacción TLM), `conectividad.h` (QUÉ MAESTRO ALCANZA A QUÉ ESCLAVO, en su propio fichero porque es un rasgo del chip y lo lleva el descriptor: `CONN_STM32F407VG` con ocho maestros y `CONN_STM32F446` con siete, que es la misma tabla con la fila del DMA del Ethernet a cero), `ahb_matrix.h` (8x7 con la CONECTIVIDAD COMO DATO —`Conectividad`, una fila de máscara por maestro, que se pasa al constructor igual que el `Encapsulado` o el `MapaRam`: una fila a cero es un maestro que ese chip no tiene, y el F446, con siete maestros, es el mismo módulo con otra tabla— y arbitraje; decodifica los rangos de RAM del `MapaRam` con el que se construye), `ahb_decoder.h` (decodificadores de segmento + puente AHB-APB), `bitband.h` (alias de bit-banding) |
| `mem/` | `mem_caps.h` (los RASGOS de las memorias —tamaños, tabla de sectores de la Flash y curva de estados de espera— como DATO y no como constante global: es lo que permite montar el mismo controlador con 256 KB y seis sectores; véase `doc/reutilizacion.md`), `flash_if.h` (Flash + ART + registros FLASH + option bytes + cargador, dimensionada por su `MapaFlash`), `sram.h` (SRAM1/2, BKPSRAM, CCM, todas con base y tamaño por constructor) |
| `rcc/` | `reloj_caps.h` (los RASGOS del árbol —cuántos PLL, si el principal saca R, si hay registros de selección dedicados, si hay over-drive— y los TOPES por dominio, que en el F446 **dependen del estado**: 168/42/84 sin over-drive y 180/45/90 con él), `rcc.h` (banco de registros, árbol de reloj, los nueve selectores de relojes dedicados, gating, controlador de reset), `osc_pll.h` (HSI/HSE/LSI/LSE y los tres PLL, con sus salidas P, Q y R) |
| `core/` | `core_caps.h` (los RASGOS del núcleo: cuántas líneas de interrupción, cuántos bits de prioridad, cuántas regiones de MPU y qué FPU. Es lo que ST decide al integrar un Cortex-M4F con licencia, y lo que distingue a un F407 de otro chip del mismo núcleo; `Scs`, `Mpu` y `CortexM4F` lo toman por constructor con el F407 por omisión), `cortex_m4f.h` (router I/D/S/CCM/PPB con alias de 0x0 y bit-banding), `cpu.h` (bucle fetch/decode/execute, excepciones, prebúsqueda), `cpu_state.h` (RegFile y utilidades arquitectónicas), `cpu_exec16.h` / `cpu_exec32.h` (ISA completa [II]), `fpu.h` (FPv4-SP), `scs.h` (SCB + NVIC + SysTick + MPU), `mascara_exc.h` (las excepciones pendientes y activas, en palabras de 64 bits: se miran antes de cada instrucción sin recorrerlas), `debug_if.h` (el contrato por el que la CPU llama al depurador en cada búsqueda, cada acceso y cada excepción) y `debug.h` (el subsistema CoreSight completo: SWJ-DP con el protocolo SWD a nivel de bit, AHB-AP, Core Debug, FPB, DWT, ITM/TPIU con salida por SWO, ROM table y DBGMCU; véase `doc/stm32f4xx/stm32f407vg_fase6_debug.md`) y `gdb_stub_dap.h` (el segundo servidor GDB, el que se engancha al DAP por dentro cuando el núcleo se construye con `DBG_INTERNO`; véase `doc/stm32f4xx/stm32f407vg_fase6_gdb2.md`) |
| `periph/` | un fichero por familia de periférico, todos derivados de `BusSlave`. `usart.h` es un único modelo parametrizado del que salen los tipos `Usart` y `Uart` (véase `doc/stm32f4xx/stm32f407vg_fase4_uart.md`), `timers.h` uno del que salen los seis tipos de temporizador del F407 (véase `doc/stm32f4xx/stm32f407vg_fase4_tim.md`), `spi.h` uno del que salen las cinco instancias de SPI/I2S, incluidos los bloques de extensión I2SxEXT (véase `doc/stm32f4xx/stm32f407vg_fase5_spi.md`), `i2c.h` uno del que salen los tres I2C/SMBus, que en el F407 resultan ser idénticos (véase `doc/stm32f4xx/stm32f407vg_fase5_i2c.md`), `adc.h` uno del que salen los tres convertidores, que en cambio SÍ se diferencian —entradas internas, papel de maestro y canales disponibles— (véase `doc/stm32f4xx/stm32f407vg_fase5_adc.md`), `dac.h` uno del que salen las variantes de uno y dos canales (véase `doc/stm32f4xx/stm32f407vg_fase5_dac.md`), `rtc.h` y `watchdog.h` los periféricos de sistema que sobreviven al reset o al fallo del reloj (véase `doc/stm32f4xx/stm32f407vg_fase5_rtc_wdog.md`), `sdio.h` el bloque de tarjetas SD/SD I/O/MMC, modelado a nivel de bit sobre los nueve pines del bus (véase `doc/stm32f4xx/stm32f407vg_fase5_sdio.md`), `crc.h` la unidad de cálculo CRC y `rng.h` el generador de números aleatorios, con su fuente de ruido y sus dos condiciones de error (dos ficheros desde la fase 1 del plan del F446, porque no son un periférico con dos mitades sino dos periféricos que la documentación agrupó: el F446 lleva el primero y no el segundo. `crc_rng.h` sigue existiendo como inclusión de los dos, para que nada que lo usara tuviera que cambiar; véase `doc/stm32f4xx/stm32f407vg_fase5_crc_rng.md`), `can.h` uno del que salen los dos bxCAN, que se diferencian en algo esencial —CAN1 es el dueño de los 28 bancos de filtros y CAN2 no tiene ventana de filtros propia— (véase `doc/stm32f4xx/stm32f407vg_fase5_can.md`), `dcmi.h` uno del que salen las cuatro variantes del interfaz de cámara, cuyo eje principal no es un bit del registro sino cuántos de los catorce hilos de datos tiene cableados el encapsulado (véase `doc/stm32f4xx/stm32f407vg_fase7_dcmi.md`), `fsmc.h` el controlador del bus externo, que es el primer periférico cuyos rasgos son POR BANCO y no del bloque entero —los cuatro bancos del FSMC no comparten ni el mapa de registros: BCR/BTR/BWTR el 1, PCR/SR/PMEM/PATT/ECCR los NAND y PIO4 el de PC Card— y cuyo eje decisivo vuelve a ser el encapsulado: sin A0-A15 ni NE2-NE4, este chip solo puede usar el bus multiplexado (véase `doc/stm32f4xx/stm32f407vg_fase7_fsmc.md`), `otg.h` los dos controladores USB On-The-Go, que son el caso mas extremo de rasgos por instancia del proyecto —el FS y el HS se diferencian en el bus, en el transceptor, en el tamaño de la RAM de FIFOs, en cuantos endpoints y canales gobiernan, en si son MAESTROS de la matriz y hasta en cuantas IRQ sacan— y donde ademas la palabra «canal» significa tres cosas distintas: las dos instancias (que no son copias), los canales de anfitrion (que si lo son) y los endpoints de dispositivo (donde el EP0 tiene otra forma de registro) (véase `doc/stm32f4xx/stm32f407vg_fase7_otg.md`), `eth_mac.h` el Ethernet MAC 10/100, donde «canal» vuelve a significar tres cosas distintas —las dos interfaces fisicas MII y RMII, que no son dos modos sino dos CAMINOS con distinto numero de hilos y de relojes; los dos anillos del DMA, cuyos descriptores comparten los nombres de los campos y ninguno de sus significados; y los cuatro filtros de direccion, donde el 0 no tiene ni habilitacion ni mascara de bytes— (véase `doc/stm32f4xx/stm32f407vg_fase7_eth.md`), `fmpi2c.h` el I2C moderno del F446, que **es otro IP** y no el de siempre con una velocidad más: TIMINGR en vez de CCR, ISR/ICR en vez de la pareja SR1/SR2 leída en el orden correcto, y NBYTES/RELOAD/AUTOEND en vez de contar bytes a mano, `quadspi.h` la memoria externa serie con sus cuatro `CCR.FMODE` y su ventana de 256 MB mapeada en memoria, `sai.h` el interfaz de audio, cuya unidad de verdad no es el periférico sino el BLOQUE —dos por SAI, cada uno con su dirección, su reloj y su FIFO—, `bloque_declarado.h` la tercera manera de tratar un bloque que el silicio tiene y el modelo no: ni dejar su ventana sin decodificar (eso es para lo que el chip NO lleva) ni contestar como si estuviera (eso es un modelo que funciona y miente), sino **contestar y decirlo**, con un aviso la primera vez que alguien lo toca, y `pwr.h`, que no es un periférico más sino el ÁRBITRO DE LA ENERGÍA: decide en cuál de los cuatro modos está el MCU, ordena al RCC parar los relojes o apagar el dominio de 1,2 V, vigila VDD con el PVD y calcula la corriente que el chip pide por sus pines (véase `doc/stm32f4xx/stm32f407vg_fase7_lowpower.md`) |
| `parts/` | LIBRERÍA DE COMPONENTES EXTERNOS al MCU. `part_factory.h` (el registro `cadena → creador y AYUDA`, con macro de auto-registro: el único sitio donde un nombre escrito por una persona se convierte en un objeto), `part_help.h` (la ficha de una pieza —qué hace, terminales, atributos del XML con su valor por omisión, notas y ejemplo— que imprime `sim --help COMPONENTE`; va PEGADA AL REGISTRO y no en una tabla aparte, porque una tabla aparte se queda vieja y una ayuda que miente es peor que ninguna, y la macro la EXIGE, de modo que una pieza nueva no se puede dar de alta sin explicarse), `xml_min.h` (lector de XML mínimo y ESTRICTO, sin dependencias: lo que no entiende es un error con línea y columna, nunca una suposición), `netlist_xml.h` (del árbol XML al netlist), `netlist.h` (el netlist en memoria: NODOS con nombre de esquemático —`PA5`, `VDD`, o creados para lo que no es un pin—, INSTANCIAS con tipo, identificador, parámetros y REFERENCIAS a otras instancias, y CONEXIONES nominales terminal→nodo; construye antes de `sc_start` porque la elaboración de SystemC es estática, valida la declaración sin simular y vuelca a XML), `netlist_parts.h` (el catálogo: una entrada de factoría por tipo —creador Y ficha de ayuda en la misma llamada—, más los ayudantes tipados con los que se monta una placa desde C++), `part_base.h` (`ExtPartBase`: terminales con NOMBRE —no por posición del constructor—, un único `set_enabled(bool)` para soldar y desoldar, inventario global de piezas y volcado del netlist en XML; véase `doc/stm32f4xx/stm32f407vg_parts_paso1.md`), `ext_parts.h` (circuitería externa de placa: cristal, reloj, LED, pulsador, resistencia, driver, pista entre pines, hilo de bus I2C con pull-up, EEPROM 24Cxx, maestro I2C externo, tarjeta SD a nivel de pin, el bus CAN completo —hilo cableado en Y con su terminador, transceptores y un nodo CAN externo que habla el protocolo—, una sonda SWD que habla el protocolo bit a bit por PA13/PA14, un analizador de traza SWO colgado de PB3 y un sensor de imagen CMOS que genera cuadros enteros sobre PIXCLK/HSYNC/VSYNC y doce hilos de datos, con sincronismo por hardware o embebido, una SRAM asíncrona de 64 K que se suelda al bus externo del FSMC —engancha la dirección baja de los propios hilos de datos con NL y guarda en el flanco de subida de NWE, byte a byte según NBL0/NBL1— y una NAND de 16 páginas que entiende mandatos, direcciones y datos por CLE/ALE, y los dos extremos de un cable USB —un PC que da los 5 V de VBUS, pone los dos 15 kohm a masa y hace el reset con un SE0 largo, y un aparato que declara su existencia con el 1,5 kohm de D+ y se entera del reset porque lo VE— y el PHY de Ethernet, que pone los relojes del camino de datos, habla MDIO bit a bit con sus registros de la norma y hace de buzon de tramas con su CRC-32) |
| `soc/` | LO QUE ES «DE ESTE CHIP» Y NO «DE ESTA ARQUITECTURA», separado en la fase 1 del plan del F446. `f446_mapa_perif.h` (las siete direcciones y las trece posiciones de vector que solo tiene el F446, verificadas contra `stm32f446xx.h` y no contra la tabla de fronteras del RM, que se deja el FMPI2C1 sin nombrar), `stm32f446.h` (la clase **`Stm32F446`**, que la fase 2 añadió: el die de la familia con el descriptor del F446RE —512 KB, sin CCM, sin Ethernet, sin RNG, sin los bloques de extensión del I2S, LQFP64 propio, 97 posiciones de vector, siete maestros de matriz e IDCODE `0x1000 0421`— —y que desde la fase 4 declara y engancha sus siete periféricos propios, incluido el decodificador del puerto que el FMC y el QUADSPI COMPARTEN— y con un `limitaciones()` que enumera en voz alta lo que el modelo todavía NO hace, que `sim` imprime al montar la placa), `mcu_if.h` (la INTERFAZ de un MCU vista desde `sim` —registrar sus nodos, entregar el nodo de un pad, alimentarse, cargar firmware y los dos interruptores de traza— y `FabricaMcu`, el registro `familia → creador` que convierte el `tipo=` del XML en un objeto de verdad en vez de comprobarlo contra una lista. Se busca por FAMILIA y no por nombre de pieza, porque los once miembros del F405/407 son la misma clase con descriptores distintos; una familia sin modelo enlazado devuelve `nullptr` y `sim` lo dice con nombre, nunca monta otro chip en su lugar), `stm32f4_mcu.h` (el adaptador de la familia F405/407 a esa interfaz, que además guarda los cuatro índices de driver de la alimentación y el orden de arranque de una placa real), `f4_mapa_perif.h` (las bases de los periféricos, la tabla de sectores de la Flash, `N_IRQ`, `N_EXTI` y los topes de frecuencia) y `f4_mapa_af.h` (las 169 conexiones de la tabla de funciones alternativas, sacadas del cuerpo del top; el F446 resultó tener la MISMA tabla salvo los huecos del AF11 de Ethernet). Y una carpeta por cada familia que no es F4, con su clase, su descriptor, sus pines generados de la base de datos del fabricante y su programador de la Flash para el `load` de GDB: `stm32f3/` (el `Stm32F303` del die 0x422, sus quince descriptores y el cargador de sistema propio, `cargador/`), `msp432p4/` (el MSP432P401R, su ROM R1 y su BSL B1) y `msp432e4/` (el MSP432E401Y y su ROM R1 con el cargador serie) |
| `verif/` | `bus_test_master.h` (maestro de bus de verificación), `image_loader.h` (carga de .bin/.hex y tabla de vectores), `decoder_vectors.h` (254 vectores generados desde `doc/stm32f4xx/valida_instrucciones.py` por `gen_decoder_vectors.py`), `swd_port.h` (el maestro SWD a nivel de bit, con el tratamiento de WAIT/FAULT y demás peculiaridades de ADIv5), `gdb_stub.h` (el servidor GDB/RSP de los pines: solo el transporte, porque el protocolo vive en `common/gdb_rsp.h`) y `gdb_client.h` (un GDB de mentira para verificarlo), `fw/` (firmware de autocomprobación, *port* bare-metal de CoreMark, CMSIS oficial, blinky de referencia y demostraciones del DMA, de los puertos serie, de los temporizadores, del EXTI, del SPI, del I2C, del ADC, del DAC, del SDIO, del CRC/RNG, del bxCAN y de la traza ITM/DWT) |
| `rv/` | EL NÚCLEO RISC-V, separado del chip (E1, E2 de `doc/analisis_esp32_riscv.md`): `hart/` (el hart RV32IMC/IMAC, su decodificador, sus rasgos como dato y su bucle con el *quantum*), `debug/` (el Debug Module de la especificación 0.13, los *triggers*, el DTM y el JTAG en los pines), `gdb/` (el servidor GDB de RISC-V), `irq/` (el CLINT) y `lab/` (el SoC de laboratorio de `testrv`) |
| `m430/` | EL NÚCLEO MSP430, separado del chip (M1, M2 de `doc/analisis_msp430.md`): `cpu/` (CPU, CPUX y CPUXv2: decodificador, ejecución, ciclos por instrucción, interrupciones y las erratas de CPU), `debug/` (el TAP con JTAG y Spy-Bi-Wire, el EEM y los pines de depuración), `gdb/` (su servidor GDB), `sonda/` (la sonda de bancada, con las *funclets* de TI para la Flash y la FRAM) y `lab/` (el SoC de laboratorio de `test430`) |
| `periph/esp/`, `periph/ti/` | Los periféricos de Espressif (GPIO con su matriz, UART, SPI, I²C, I²S, LEDC, RMT, TWAI, GDMA, SYSTIMER, TIMG, SAR ADC, MCPWM, PCNT, ETM, USB-Serial-JTAG y la criptografía) y los de TI para MSP430 (UCS y CS, Timer_A, USCI y eUSCI, los ADC, los comparadores, REF_A, RTC, DMA, MPY32, LCD_E, LEA, ESI, AES256, CRC32 y el USB del F5529) |
| `soc/esp/`, `soc/esp32c3/`, `soc/esp32c6/`, `soc/msp430/` | Lo común de Espressif (los controladores de interrupciones, la caché y la MMU, la ROM, el programador de la Flash) y cada ESP32 con su ROM reconstruida; y una carpeta por MSP430 —más `desc/` con los descriptores generados de las fuentes de TI y `ezfet/`, la sonda emulada— |
| `top/` | `soc_f4.h` + `soc_f4_bind2.h` (el netlist de integración del DIE de la familia F4: se llamaba `stm32f407vg.h` y `Stm32F407VG`, y la fase 2 lo renombró porque nunca fue «del F407VG» —los once miembros del F405/407 y el F446 son este mismo netlist con otro descriptor—; `using Stm32F407VG = SocF4;` deja valer lo escrito), `sc_main_f446.cpp` (**la suite del F446**, un ejecutable APARTE: construir un segundo chip dentro del banco del F407 mueve su tiempo simulado, así que dos chips son dos simulaciones; `make test446`), `mcu_caps.h` (el DESCRIPTOR de un microcontrolador: junta los rasgos del núcleo, el mapa de memoria y los topes de reloj; su campo `familia` marca la frontera de lo recombinable —dos chips de la misma familia se distinguen con un descriptor, dos familias distintas necesitan modelo nuevo—), `sc_main.cpp` (suite de verificación acumulada del F407), y las suites de los demás, cada una su ejecutable: `sc_main_f417.cpp`, `sc_main_f3.cpp`, `sc_main_p4.cpp` (con sus partes de T3 a T5 en `sc_main_p4_t*.h`), `sc_main_e4.cpp`, `sc_main_rv.cpp`, `sc_main_c3.cpp`, `sc_main_c6.cpp`, `sc_main_430.cpp`, `sc_main_g2.cpp`, `sc_main_f5.cpp`, `sc_main_fr2.cpp`, `sc_main_fr4.cpp`, `sc_main_fr2311.cpp`, `sc_main_fr2355.cpp`, `sc_main_fr2476.cpp`, `sc_main_fr5.cpp`, `sc_main_ezfet.cpp`, `sc_main_serie.cpp` y `sc_main_gui.cpp`; y `sim_main.cpp`, el programa `mcu-sim` |

## Convenciones

* **Pines:** el exterior del MCU son los `AnalogNet` (uno por pin). Cualquier
  circuito externo se registra como driver Thevenin `{V, Rout}`; el canal
  resuelve tensión y corriente en `float`. La digitalización (0/1/X) ocurre
  solo en `Pad` (Schmitt VIH/VIL con histéresis y detección de fuera de rango).
* **Relojes:** ondas cuadradas `bool` generadas por `ClockGen` (frecuencia
  reprogramable en caliente) + señal `double` con la frecuencia para anotación.
* **Bus:** TLM-2.0 `b_transport` con extensión `AhbExt` (maestro, HPROT,
  ráfaga, exclusivos). La elevación a AT (arbitraje por ciclo) está prevista
  en `AhbMatrix` sin cambiar la topología.
* **Escritura de puertos:** cuando el estado de un módulo lo actualizan tanto
  sus procesos internos como el `b_transport` de su banco de registros (que
  corre en el proceso del maestro), un único proceso `publish_proc` escribe los
  puertos de salida. SystemC no admite dos escritores sobre un `sc_signal`.
* **IRQ/DMA:** vectores de señales con la numeración exacta de los informes
  (IRQ0-81; celdas DMA `stream*8+canal` según RM0090 tablas 42/43).
* **Núcleo:** el estado arquitectónico vive en una `struct` C++ (`RegFile`) y
  el SCS se ofrece a la CPU por una interfaz C++ (`core_sys_if`), no por TLM:
  el núcleo lo consulta varias veces por instrucción. El acceso del *software*
  a esos mismos registros sí pasa por el bus PPB.
* **Velocidad de simulación:** `ClockGen::set_waveform(false)` (y
  `Rcc::set_internal_waveforms(false)`, que incluye osciladores, PLLs y MCO)
  mantiene la frecuencia publicada pero deja de conmutar la señal; es lo que
  permite ejecutar firmware largo. Los consumidores dirigidos por eventos
  (SysTick, muestreo del IDR) usan `freq_hz`, no los flancos.
* **Gating de reloj:** el bit de `RCC_xxxENR` habilita la puerta de forma
  combinacional (`BusSlave::clk_en_live` apunta al estado interno del RCC). El
  puerto `clk_en` sigue existiendo para los procesos internos del periférico.
* **Familias de periférico parametrizadas:** cuando varias instancias salen del
  mismo bloque de diseño con recursos distintos (USART/UART, los seis tipos de
  TIM), el modelo es único: una `struct` de rasgos `constexpr` describe la
  variante, una clase base la recibe por el constructor (selección en tiempo de
  ejecución) y una plantilla `X<const Caps&>` la fija en el tipo (selección en
  tiempo de compilación). Los rasgos gobiernan las máscaras de escritura de los
  registros, de modo que lo que la variante no tiene lee cero como en el silicio.
* **Contadores dirigidos por sucesos:** los temporizadores no se evalúan flanco
  a flanco de TIMCLK; saltan al siguiente suceso (comparación o desbordamiento)
  calculando el tiempo a partir de la frecuencia, e interpolan `CNT` en las
  lecturas intermedias. El coste de simulación depende del número de sucesos y
  no de la frecuencia del reloj.
* **Detección asíncrona:** el EXTI no muestrea sus entradas con un reloj: su
  detector de flanco es un `SC_METHOD` sensible a las señales de pin, de modo
  que —como en el silicio— reconoce pulsos más cortos que un ciclo y sigue
  funcionando con los relojes parados.
* **Frontera del MCU:** el modelo termina en los `AnalogNet` de los pines.
  Cualquier componente de placa (cristal, LED, pulsador) es del banco de
  pruebas y vive en `parts/ext_parts.h`.
