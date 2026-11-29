# Las funciones de los pines que el modelo no simulaba

**Estado:** primera tanda hecha (rama `build`, 30-11-2026). Quedan los ESP32,
lo que falta de TI y lo que pide periféricos o modos nuevos (§4).

## 1. De dónde sale

B3 y B4 (`doc/analisis_build.md`) contrastan cada MCU con su fuente (Open
Pin Data, los datasheets de TI, ESP-IDF) **en una sola dirección**: todo lo
que el modelo registra en un pin tiene que existir en la fuente con el mismo
número (y, en TI y el F3, con el mismo nombre). No comprobaban la contraria:
que lo que la fuente da a un periférico **que el modelo ya tiene** esté
registrado. En `biblioteca/mcus` eso es `simulada="no"`.

Lo destapó un SPI3_MOSI en PB0 de un F446RE (`idetest/practica2b`). El
firmware lo elegía por AF7, el modelo no tenía esa ranura, y el `PinMux`
dejaba el pad en alta impedancia sin decir nada.

Había 1418 funciones distintas sin simular (por familia, sin contar dos
veces las de encapsulados del mismo die). Se clasificaron en tres grupos:

| Clase | Qué es | Al empezar |
| :--- | :--- | ---: |
| A | La señal ya está simulada en otro pin: falta la entrada en el mapa | 196 |
| B | El periférico está en el modelo: falta la señal, su entrada en el mapa, o un nombre | 561 |
| C | El periférico, o el modo, no está modelado | 661 |

El autor eligió A + B para esta tanda (29-11-2026).

## 2. Lo que se ha hecho

### 2.1 STM32F4 y F446

* **El mapa de AF, completo.** Los pares (pad, AF) de Open Pin Data que
  faltaban de USART2/3/6, TIM1/2/5/8/10-14, I2C2/3, SPI2/3, CAN1, SDIO, DCMI
  (con D12 y D13), ETH y ULPI en los puertos E-I. Del F446: I2S2_MCK, SPI2 y
  SPI3 en sus pines nuevos y UART5 en PE7/PE8. Se generaron con
  `af_st.py`/`gen_af.py`, que aprenden de lo ya registrado qué señal del
  modelo es cada nombre de Open Pin Data, y se escribieron a mano en el
  estilo de cada fichero. El F446 los lleva en `engancha_af_446()`.
* **USART6:** CK, CTS y RTS. **UART4/5 del F446:** control de flujo por
  hardware, con `CAPS_UART_FLUJO` [RM0390, tabla 148]. En el F405/407/415/417
  siguen sin él [RM0090].
* **TIM2_ETR**, que entra por el mismo hilo y el mismo AF1 que TIM2_CH1 (PA0,
  PA5, PA15, y PB8 en el F446): `PinMux::entrada_extra`.
* **USB OTG:** el pin SOF es una salida de verdad, con un pulso de 20 HCLK en
  cada SOF si `GCCFG.SOFOUTEN` [RM0390, §31.8]. DP, DM e ID tienen su ranura
  de AF, que solo quita el pad al GPIO porque el PHY va por el nodo
  analógico. VBUS es una adicional (§3).
* **FSMC:** A0-A25 (el controlador conduce las 26 líneas; el encapsulado
  dice cuáles salen), NE2-NE4, NCE3, NCE4_1/2, y NIORD, NIOWR, NREG, CD e
  INTR de la PC Card. Los ciclos de la PC Card son propios: memoria común,
  atributos y E/S, con PMEM4/PATT4/PIO4. La interrupción de cada banco va por
  su línea INT2/INT3/INTR, y ya no por NWAIT [RM0090, «NAND Flash/PC Card controller»]. `CAPS_FSMC_F407_COMPLETO`
  se aplica donde hay puertos F y G. En el F446 (FMC) se registran A0-A25,
  NE2-NE4, INT3 y, en el LQFP144, CLE y ALE con su nombre.
* **PWR:** WKUP2 (PC13) y EWUP2 del F446 [RM0390, PWR_CSR.EWUP2]. Con su EWUPx a
  uno, un pin de despertar queda como entrada con pull-down, esté como esté
  el GPIO (`PinMux::pin_despertar`).
* **EXTI → ADC/DAC:** las líneas 11 y 15 disparan el ADC (EXTSEL/JEXTSEL =
  1111) y la 9 el DAC (TSEL = 110). Llega la **línea** que elige EXTICR, antes
  de RTSR/FTSR y de las máscaras; el flanco lo elige EXTEN. Es lo mismo que
  ya hacía el F303.
* **FMPI2C1_SMBA** con ALERTEN: como anfitrión, ALERT en el flanco de bajada
  (por la interrupción de error); como dispositivo, el pin a cero en drenador
  abierto [RM0390, «SMBus alert» y CR1.ALERTEN]. Lo usa también el F303.
* **I2S_CKIN (PC9, AF5):** el RCC mide la frecuencia del pin. La aplican
  I2SSRC en el F407 e I2S2SRC/I2S1SRC en el F446. El SPI2/3 recibe ahora la
  frecuencia ya seleccionada (`s_i2s23_hz`). Antes, el F446 ignoraba su
  I2S2SRC.
* **RTC en sus pines:** RTC_AF1 (PC13) con TS, TAMP1 y RTC_OUT, y RTC_AF2
  (PI8 en el F407, PA0 en el F446) con TAMP2, y con TAMP1/TS si
  TAMP1INSEL/TSINSEL. RTC_OUT es una salida forzada (`PinMux::salida_forzada`):
  alarma en drenador abierto o push-pull (ALARMOUTTYPE), o calibración a
  512 Hz o 1 Hz (COE, COSEL). RTC_REFIN (PB15, AF0) se describe en §5.
  La prueba T73 de `test407` mueve ahora el pad PC13, como en la placa, en vez
  de escribir la señal del RTC.

### 2.2 STM32F3

* **Un hilo, dos nombres.** `conecta_pines_s3` pisaba la ranura cuando Open
  Pin Data daba dos señales en el mismo (pad, AF). Ocurría con I2S2_CK y
  SPI2_SCK, con USART1_DE y USART1_RTS, y con TIM2_CH1 y TIM2_ETR, donde el
  TIM2 **perdía su CH1 en PA0**. Ahora la segunda es otro nombre de la misma
  función, o una entrada extra (`PinMux::otro_nombre`, `entrada_extra`).
* I2C1/2_SMBA, I2S_CKIN (RccF3 mide el pin; I2SSRC ya no da cero), USB_DM/DP
  por AF14, WKUP2 y WKUP3 (EWUP2/3 con pull-down y vivos en Standby), los
  disparos por EXTI del ADC (EXTI11/15/2) y del DAC (EXTI9).
* El RTC en PC13 (TAMP1, TS, OUT_ALARM, OUT_CALIB), PA0 (TAMP2) y PE6
  (TAMP3), y REFIN en PA1 y PB15.

### 2.3 TI (una parte)

* **FR2/FR4/FR5/FR6:** un canal de Timer en los dos sentidos (`dir = 2`)
  se inventaría también como su captura TAx.CCInA. El JTAG (TCK, TMS,
  TDI/TCLK, TDO) y la VeREF+ del ADC de las FR2 se inventarían por nombre.
* **MSP432P401R:** SIMO/SOMI de la eUSCI son también TXD/RXD (A) y SDA/SCL
  (B), porque el modelo lleva los modos por las mismas señales. La función
  que el datasheet da a un pin mapeable es la del valor de reset del PMAP:
  se da por simulada si el modelo acepta ese mnemónico (`por="pmap"`). La
  captura TAx.CCInA va con PM_TAx.n.

### 2.4 Lo que no se movió

`test407` (sin contar los 1,2-2,4 ms que varía el socket de GDB de T96/T97),
`test417`, `test446` y `testf3` dan el mismo tiempo simulado, al
picosegundo. `biblioteca-comprueba` también pasa.

## 3. Las funciones ADICIONALES

Hay funciones que el periférico toma sin número de AF: el pin WKUP, los
osciladores, el VBUS del USB, las líneas EXTI que disparan el ADC y el
RTC_AF1/AF2. El modelo las engancha leyendo `pad_din` o el nodo analógico,
y el mux no las veía. `PinMux::adicional(puerto, pin, nombre, señal)` las
anota. `--exporta-mcu` las escribe sin `modo` y con `nombre`, y
`genera_mcus.py` las contrasta **por nombre** (`por="periferico"`), tenga la
fuente número o no. Por ejemplo, el F417 da a RCC_OSC_IN el AF0.

## 4. Lo que queda

Situación al terminar esta tanda, en funciones distintas por familia:

| Familia | Antes | Ahora |
| :--- | ---: | ---: |
| STM32F4 | 208 | 6 |
| STM32F446 | 216 | 39 |
| STM32F3 | 116 | 42 |
| MSP432P4 | 76 | 14 |
| MSP430FR2 | 170 | 47 |
| MSP430F5 | 50 | 50 |
| MSP430G2 | 53 | 53 |
| MSP432E4 | 158 | 158 |
| ESP32-C3 | 152 | 152 |
| ESP32-C6 | 219 | 219 |
| **Total** | **1418** | **780** |

### 4.1 Periféricos o modos sin modelar (clase C, y lo que se ha reclasificado)

| Qué | Dónde | Lo que haría falta |
| :--- | :--- | :--- |
| Puerto de traza paralelo (TRACECLK, TRACED0-3) | F4, F446, F3 | El modo síncrono de la TPIU (SPPR = 0), el formateador de CoreSight (tramas de 16 bytes, sincronismos) y TRACE_IOEN/TRACE_MODE de DBGMCU_CR. Hoy solo hay SWO. **Es un modo nuevo de la TPIU, no una señal**: se reclasifica de B a C |
| FSMC_CLK / FMC_CLK | F4, F446 | La ráfaga síncrona (BURSTEN, CLKDIV, DATLAT): el modelo solo hace ciclos asíncronos. Se reclasifica a C |
| SDRAM del FMC (SDCLK, SDCKE, SDNE, SDNRAS/CAS/WE, BA) | F446 | Un controlador de SDRAM: SDCR/SDTR/SDCMR/SDRTR, órdenes de modo y refresco |
| QUADSPI banco 2 (BK2_IO0-3) | F446 | El modo de doble Flash (DFM), con ocho líneas |
| HDMI-CEC, SPDIF-RX | F446 | Son `BloqueDeclarado` |
| TSC | F3 | El controlador de pantalla táctil capacitiva |
| I2S2ext/I2S3ext | F3 | Están declarados (`declara`) |
| PinOsc | G2553 | El oscilador de las entradas capacitivas |
| LCD (COM4-7, LCDCAP, R13/R23/R33) | FR4133/FR2 | Las líneas y la bomba del LCD_E que faltan |
| EPI, PWM (M0PWM, M0FAULT), QEI (PhA, PhB, IDX), PHY Ethernet (EN0LED, EN0PPS) | MSP432E4 | Periféricos enteros |
| La radio (BLE, BT, MODEM, ANT_SEL...), PARL_IO, SDIO esclavo, USB Serial/JTAG, el SPI0/1 de la Flash | ESP32-C3/C6 | Periféricos enteros |

### 4.2 Clase B que queda (el periférico está; falta la señal o el nombre)

* **MSP430F5529 y G2553:** las capturas TAx.CCInA y TBx.CCInA, que sus
  tablas (`f5529::FN`, `g2553::FN`) no ponen en todos los pines donde está
  la salida; las salidas de reloj (ACLK, MCLK, SMCLK, RTCCLK, ADC10CLK); el
  JTAG por nombre; VREF±/VeREF±; el modo SPI de la USCI_A0 del G2553
  (UCA0CLK, SIMO, SOMI, STE); y TB0CLK/TB0OUTH. En el F5529, el PMAP: PM_
  que el modelo no acepta (ADC12CLK, CBOUT, DMAE0, MCLK, SVMOUT, TB0CLK,
  TB0OUTH).
* **FR2/FR4/FR5/FR6:** salidas de Timer que alguna tabla de `ChipFr2::fn`
  no lleva en todos sus pines (TA0.0, TA1.0, TB0.x...), TB3.CCI2B, UCA1 en
  P4.2/P4.3 del FR2476, Veref- y VREF+, y BSLRX/TX/SDA/SCL (el BSL de ROM
  usa esos pines; habría que inventariarlos con su nombre).
* **MSP432P401R:** las salidas de reloj (ACLK, MCLK, HSMCLK, SMCLK, RTCCLK)
  y SVMHOUT; DMAE0; PM_SMCLK/PM_DMAE0 (valor 30); PM_ANALOG; y TDI/DVcc en
  PJ.4.
* **MSP432E4:** el control de módem de las UART (CTS, RTS, DCD, DSR, DTR,
  RI), el SSI cuádruple (XDAT2/3), las salidas de los comparadores (Cno),
  NMI, DIVSCLK, RTCCLK, TRD/TRCLK y el ULPI del USB.
* **ESP32-C3/C6:** el GPSPI2 (FSPI*) por la matriz y por la función 2 del
  IO_MUX, RMT_SIG_IN0/1, los TWAI_CLKOUT/BUS_OFF_ON/STANDBY, el control de
  flujo de las UART (U0RTS, U0CTS, DSR, DTR) y el JTAG (MTCK, MTDI, MTDO,
  MTMS).

### 4.3 La otra dirección del contraste, como prueba

Ahora `genera_mcus.py` solo informa de lo que no se simula. Para que esto no
vuelva a pasar en silencio, la siguiente tanda debería hacer dos cosas:

* un aviso del `PinMux` cuando el firmware elige una AF sin registrar
  (`find_af` devuelve nullptr). Es lo que habría delatado el PB0 desde la
  primera ejecución;
* una lista de lo que se deja sin simular a propósito (§4.1), con su motivo,
  y que el generador falle si aparece un `simulada="no"` que no esté en ella.

## 5. Decisiones de modelo que conviene saber

* **El disparo del ADC por EXTI es la línea, no el flanco del EXTI.** El
  manual no lo deja claro. Los ejemplos de ST programan la línea en el EXTI
  y aquí funcionan igual. Un firmware que no la programe dispara también aquí,
  y quizá no en el silicio.
* **RTC_REFIN** alinea el flanco del segundo con el último flanco de subida
  del reloj de red si cae a menos de siete periodos de ck_apre antes. Si cae
  después, no lo adelanta. Es una aproximación del «se desplaza un poco el
  reloj de 1 Hz» de [RM0090, «RTC reference clock detection»], cuya ventana exacta el manual no da.
* **FSMC_CD** entra y el controlador no la usa: es para el firmware.
* **El pin WKUP habilitado** fuerza pull-down también en PA0 del F407, como
  dice el bit EWUP [RM0090, PWR_CSR.EWUP]. Antes no lo hacía.
