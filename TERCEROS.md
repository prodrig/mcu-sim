# Software de terceros en mcu-sim

*Qué software ajeno lleva dentro este proyecto, bajo qué licencia, y qué de
todo eso viaja con el ejecutable que se reparte. Está aquí porque algunas de
esas licencias obligan a que sus avisos acompañen al programa, también cuando
lo que se entrega es un binario.*

> **mcu-sim en sí es AGPLv3** (`LICENSE`). Este documento cubre **lo que no es
> nuestro**, que conserva su propia licencia. Todas las de abajo son
> permisivas y compatibles con la AGPLv3 en esta dirección —código Apache-2.0
> puede formar parte de una obra AGPLv3, no al revés—. Con la GPLv2 no lo
> habrían sido, y por eso esa versión quedó descartada desde el principio.

---

## 1. SystemC — Apache License 2.0

El simulador **es** un modelo SystemC: sin esta biblioteca no hay programa.

| | |
| :--- | :--- |
| Autor | Accellera Systems Initiative Inc. |
| Licencia | Apache License, Version 2.0 |
| Versiones usadas | 2.3.4 (Linux, Windows) y 3.0.2 (macOS, vía Homebrew) |
| Dónde | https://github.com/accellera-official/systemc |

El fichero `NOTICE` de SystemC atribuye código, además de a Accellera, a **Arm,
Cadence, Circuitsutra, COSEDA, Doulos, Ericsson, Fraunhofer, GreenSocs, Intel,
Mentor Graphics, NXP, OFFIS, STMicroelectronics y Synopsys**. No se reproduce
aquí a mano: el fichero original va en los paquetes que lo necesitan, con su
texto íntegro.

**Y aquí está la distinción que importa**, porque cambia según la plataforma:

| Paquete | ¿SystemC va dentro? | Qué se incluye |
| :--- | :--- | :--- |
| **Windows** | **Sí**, enlazada estáticamente | `LICENSE-SystemC.txt` y `NOTICE-SystemC.txt` |
| **Linux** | **Sí**, enlazada estáticamente | `LICENSE-SystemC.txt` y `NOTICE-SystemC.txt` |
| **macOS, Apple Silicon** | **No**: el alumno la instala con `brew install systemc` | Nada: no se redistribuye |
| **macOS, Intel** (desde la 0.8.0) | **Sí**, enlazada estáticamente: Homebrew ya no da paquetes hechos para Intel | `LICENSE-SystemC.txt` y `NOTICE-SystemC.txt` |

La sección 4 de la Apache-2.0 se aplica a distribuir «in Source **or Object**
form», así que un ejecutable con la biblioteca dentro tiene que llevar copia de
la licencia y trasladar las atribuciones del `NOTICE`. En macOS no hay nada que
trasladar: la biblioteca la obtiene el usuario de Accellera, por Homebrew, con
su licencia al lado.

## 2. Biblioteca de ejecución de GCC — GPLv3 **con la GCC Runtime Library Exception**

Los paquetes de Windows y de Linux enlazan `libstdc++` y `libgcc` de forma
estática. Eso **no** convierte el ejecutable en GPL, y no por una
interpretación: la GCC Runtime Library Exception existe exactamente para este
caso, y se aplica porque el modelo se compila con GCC de la manera normal —lo
que la excepción llama un *Eligible Compilation Process*—.

Conviene que esté escrito, porque es la duda que aparece siempre al ver un
`-static-libstdc++`.

## 3. Runtime de MinGW-w64 (solo Windows)

`-static` mete también `libwinpthread` y el runtime de MinGW-w64, con licencias
permisivas —**Zope Public License 2.1** para winpthreads y las de MinGW-w64 para
el resto—. Su aviso es el que acompaña a la distribución de MSYS2 con la que se
construye.

## 4. Lo que va en los firmwares, no en el ejecutable

Esto está en el árbol de fuentes, con su licencia propia al lado, y se compila
dentro de los **firmwares** de ejemplo y de las suites, no del simulador. Los
firmwares (`.bin`) **sí viajan en los paquetes** desde el 2026-10-06, en
`verif/fw/` como en el repositorio, y por eso van con ellos estas licencias, en
las mismas carpetas: es lo que piden al redistribuir en forma objeto.

| Qué | Dónde | Licencia |
| :--- | :--- | :--- |
| Cabeceras CMSIS-Core y de dispositivo de ST (`stm32f4xx.h` y familia) | `src/verif/fw/cmsis/` | `LICENSE-CMSIS-Core.md` y `LICENSE-cmsis_device_f4.md`, en la misma carpeta |
| CoreMark (EEMBC) | `src/verif/fw/coremark/` | `LICENSE.md`, en la misma carpeta |
| Cabeceras de dispositivo de Texas Instruments (`msp432p401r.h`, `msp_compatibility.h`) | `src/verif/fw/msp432p4/ti/` | BSD de tres cláusulas: `LICENSE-TI.md`, en la misma carpeta. Compatible con la AGPLv3 en esta dirección, como el Apache-2.0 de ST |
| DriverLib de Texas Instruments (entera, desde T4) y las cabeceras de su SDK | `src/verif/fw/msp432p4/sdk/` | BSD de tres cláusulas: `LICENSE-TI.md`, en esa carpeta, **salvo `rom.h` y `rom_map.h`**, que en esta copia llevan la nota antigua «TI Information - Selective Disclosure» (vease `LICENSE-TI.md`). Va compilada dentro de `driverlib_t3`, de los ejemplos del SDK y de la **ROM sustituta**, `rom_r1.bin`, que el simulador lleva dentro (`src/soc/msp432p4/rom_r1.inc`): con la del E4, las únicas piezas de terceros que van en el ejecutable y no solo en un firmware |
| DriverLib del MSP432E4 (entera) y las cabeceras, el arranque y el guion de enlazado de su SDK (desde T6) | `src/verif/fw/msp432e4/sdk/` | BSD de tres cláusulas, en todos los ficheros, también `rom.h` y `rom_map.h`: `LICENSE-TI.md`, en esa carpeta. Va compilada dentro de `e4_nv`, `e4_t3`, `e4_rom` y, desde T7, `e4_t7`, `e4_eth`, `e4_bootp` y `e4_usb`, y de la **ROM sustituta del E4**, `rom_r1.bin`, que el simulador también lleva dentro (`src/soc/msp432e4/rom_r1.inc`). El cargador serie de esa ROM (`src/verif/fw/msp432e4/rom_r1/cargador.c`) es del proyecto, AGPLv3: **no** lleva el `boot_loader` de TivaWare, cuya licencia no lo permitiría |
| lwIP 2.2.1 (un subconjunto: `src/core` sin IPv6, `src/include` y `src/netif/ethernet.c`, sin tocar), desde T7 | `src/verif/fw/msp432e4/e4_eth/lwip/` | BSD de tres cláusulas: `lwip/COPYING` y la cabecera de cada fichero; procedencia (etiqueta `STABLE-2_2_1_RELEASE`, commit `77dcd25a`) en `e4_eth/LEEME.md`. Va compilada solo dentro del firmware `e4_eth`, no en el simulador |
| El BSL sustituto del MSP432P4 (B1) | `src/verif/fw/msp432p4/bsl_b1/`, y dentro del simulador (`src/soc/msp432p4/bsl_b1.inc`) | Del proyecto, AGPLv3. **No** lleva el BSL de TI (paquete MSP432BSL): su «TI Text File License» solo permite usarlo con dispositivos de TI y prohíbe desensamblarlo, así que ni se versiona ni va dentro; quien lo tenga lo carga con `--bsl`. BSL Scripter (BSD) tampoco se versiona: se usa como herramienta de prueba |
| Ejemplos de DriverLib del SDK SimpleLink MSP432P4, con su arranque, su `system_msp432p401r.c` y su guion de enlazado para GCC | `src/verif/fw/msp432p4/sdk_ejemplos/` | BSD de tres cláusulas, en la cabecera de cada fichero; procedencia en `LEEME.md`, en esa carpeta |
| FreeRTOS: el núcleo V11.3.1 y la demo para la MSP432 LaunchPad | `src/verif/fw/msp432p4/freertos_blinky/` | MIT: `kernel/LICENSE.md` y la cabecera de cada fichero; procedencia en `LEEME.md`, en esa carpeta |
| STM32CubeF3 (desde S0 del F303): las cabeceras CMSIS del F3 (`cmsis_device_f3` v2.3.9), la HAL (v1.5.9), el BSP de la STM32F3DISCOVERY (v2.1.7, con los controladores de sus sensores) y 33 ejemplos (`GPIO_IOToggle`, `GPIO_EXTI`, `FLASH_EraseProgram`; desde S3, los 29 de UART, SPI, I2C, TIM, IWDG, WWDG, RTC, HAL_TimeBase y PWR, y desde S4 `BSP`, que lista su `LEEME.md`), con `gyro.h` y `accelero.h` de `stm32-bsp-common` v4.0.1 (S4), sin tocar. La demostración de la placa y el middleware USB (SLA0044) NO: se compilan desde una copia de STM32CubeF3 de quien la tenga (`make f3-demo`) | `src/verif/fw/stm32f3/sdk/` | Las cabeceras CMSIS, Apache-2.0 (`cmsis_device_f3/LICENSE.md`); la HAL, el BSP y los ejemplos, BSD de tres cláusulas (`LICENSE.md` en `hal/`, `bsp/` y `ejemplos/`). Procedencia en `LEEME.md`, en esa carpeta. Va compilada solo dentro de los firmwares de `src/verif/fw/stm32f3/` |
| TinyUSB 0.18.0 (desde S6 del F303; `hathach/tinyusb`, commit `86ad6e5`): el núcleo, `device/`, las clases CDC y HID y el controlador `portable/st/stm32_fsdev`, sin tocar | `src/verif/fw/stm32f3/sdk/tinyusb/` | MIT (`LICENSE`, en esa carpeta). Va compilada solo dentro de `src/verif/fw/stm32f3/f3_usb/` |
| riscv-tests (desde E1 del plan de los ESP32; `riscv-software-src/riscv-tests`, commit `3df703cd`): 77 programas compilados de `rv32ui`, `rv32um`, `rv32ua`, `rv32uc` y `rv32mi`, entorno `-p` | `src/verif/rv/elf/riscv-tests.tar.xz` | BSD de tres cláusulas: `LICENSE-riscv-tests.md`, en esa carpeta. Los ejecuta el banco `testrv`; no van en el simulador |
| riscv-arch-test (ACT4, desde E1 del plan de los ESP32; `riscv/riscv-arch-test`, rama `act4`, commit `bad8b12`): 220 programas compilados con las firmas de Sail 0.16 (I, M, Zmmul, Zaamo, Zalrsc, Zca, Zicsr, Zicntr, Zihpm, Zifencei, Zihintpause, Sm, U, PMP, Exceptions, InterruptsSm) | `src/verif/rv/elf/act.tar.xz` | BSD de tres cláusulas (el entorno de pruebas y las pruebas generadas): `LICENSE-riscv-arch-test.md`, en esa carpeta. Los ejecuta el banco `testrv`; no van en el simulador |
| La configuración del DUT para riscv-arch-test, derivada de la de Hazard3 de ese repositorio | `src/verif/rv/act/mcusim-lab-rv32imac/` | Apache-2.0 (`src/verif/rv/act/LICENSE-APACHE-2.0.txt`); `rvmodel_macros.h`, BSD-3-Clause, como el de Spike del que sale. `udb_sin_ruby.py` reproduce la salida de `udb-gen` de riscv-unified-db (BSD-3-Clause-Clear) |
| CoreMark para RISC-V (`coremark_rv.elf`, desde E1): las mismas fuentes de `src/verif/fw/coremark/` con otro `core_portme` (`src/verif/rv/coremark/`) | `src/verif/rv/elf/` | El `LICENSE.md` de `src/verif/fw/coremark/` |
| CoreMark para el ESP32-C3 (`coremark_c3.elf`, desde E3): las mismas fuentes con otro `core_portme` (`src/verif/fw/esp32c3/coremark/`) | `src/verif/fw/esp32c3/` | El `LICENSE.md` de `src/verif/fw/coremark/` |
| La ROM del ESP32-C3, revisiones 3 (v0.3/v0.4) y 101 (v1.1), desde E4: los segmentos cargables de `esp32c3_rev3_rom.elf` y `esp32c3_rev101_rom.elf` de `espressif/esp-rom-elfs` (etiqueta 20260528), con la imagen de sus datos iniciales y sus tablas `.rodata.interface` reconstruidas del mismo ELF (`gen_rom_c3.py`) | `src/soc/esp32c3/rom/rom_c3_rev3.inc`, `rom_c3_rev101.inc` | Apache-2.0 (esp-rom-elfs). Va DENTRO del simulador, como `rom_r1.inc` del MSP432 |
| La ROM del ESP32-C6, revisión 0 (la de todos los C6: v0.0-v0.2), desde E9: los segmentos cargables de `esp32c6_rev0_rom.elf` de `espressif/esp-rom-elfs` (etiqueta 20241011), con la imagen de sus datos iniciales reconstruida del mismo ELF (`gen_rom_c6.py`; sale igual que la del QEMU de Espressif) | `src/soc/esp32c6/rom/rom_c6_rev0.inc` | Apache-2.0 (esp-rom-elfs). Va DENTRO del simulador, como la del C3 |
| Los registros del ESP32-C3 y sus valores de reset, generados de las cabeceras `components/soc/esp32c3/register/soc/*_reg.h` de ESP-IDF v5.5 (`gen_regs_esp.py`) | `src/soc/esp32c3/regs_c3.inc` | Apache-2.0 (ESP-IDF) |
| Los registros del ESP32-C6 y sus valores de reset, generados de las cabeceras `components/soc/esp32c6/register/soc/*_reg.h` de ESP-IDF v5.5 (`gen_regs_esp.py`) | `src/soc/esp32c6/regs_c6.inc` | Apache-2.0 (ESP-IDF) |
| Ejemplos de ESP-IDF v5.5.6 y v6.0.3 compilados para el ESP32-C3 (`hello_world`, `blink` y `uart_echo`: el bootloader, la tabla de particiones y la aplicación, con lo que enlazan de ESP-IDF, FreeRTOS y newlib) | `src/verif/fw/esp32c3/idf/idf-v5.5.tar.xz`, `idf-v6.0.tar.xz` | Apache-2.0 (ESP-IDF; FreeRTOS, MIT; newlib, sus licencias BSD): `LICENSE-esp-idf.md`, en esa carpeta. Los ejemplos son de dominio público o CC0. Los ejecuta `testc3`; no van en el simulador |
| El ejemplo `hello_world` de ESP-IDF v5.5.6 y nuestra `perifericos` (con los controladores de ESP-IDF y mbedTLS) compilados para el ESP32-C6 (el bootloader, la tabla de particiones y la aplicación, con lo que enlazan de ESP-IDF, FreeRTOS, mbedTLS y newlib), desde E9; los once ejemplos del núcleo LP de `examples/system/ulp/lp_core` (E10, con el prefijo `lp_`, con su programa del LP dentro), cinco de `examples/peripherals` -pcnt/rotary_encoder, mcpwm_servo_control, mcpwm_capture_hc_sr04, mcpwm_sync y timer_group/gptimer_capture_hc_sr04- (E11, prefijo `e11_`) y nuestra `motor`, sin tocar los de ESP-IDF | `src/verif/fw/esp32c6/idf/idf-v5.5.tar.xz` | Apache-2.0 (ESP-IDF y mbedTLS; FreeRTOS, MIT; newlib, sus licencias BSD): `LICENSE-esp-idf.md`, en esa carpeta. Los ejemplos de ESP-IDF (`hello_world` y los de `lp_core` y `peripherals`) son de dominio público o CC0. Los ejecuta `testc6`; no van en el simulador |
| La base de pines de ST para el die 0x422 —F302, F303 y F358 en LQFP48/64/100— (`STM32_open_pin_data`) | `src/soc/stm32f3/pindata/` | BSD de tres cláusulas: `LICENSE`, en esa carpeta. De ella **genera** `src/soc/stm32f3/gen_pines.py` las tablas de los encapsulados, de las funciones alternativas y de lo que falta en cada línea (`f3_patillas_*.inc`, `f3_pines.inc`, `f3_lineas.inc`), que **sí van dentro del ejecutable**: es un dato, no código, y su aviso es esa licencia |
| La MSP DSP Library (DSPLib) de Texas Instruments, compilada dentro de los programas de prueba del LEA del FR5994 (`fr5994_lea.elf` y `fr5994_lea_cpu.elf`, desde M8) | `src/verif/fr5994/elf/` (solo los binarios; las fuentes no se versionan: `DSPLIB=` en `Makefile.fr5994`) | BSD de tres cláusulas (Copyright (c) 2016-2017, Texas Instruments Incorporated): el aviso va en la cabecera de cada fuente de DSPLib, y aquí. La copia usada es la de `EMCLab-Sinica/DSPLib` en GitHub |
| El BSL USB del MSP430F5529 (B1, desde M9): `ThirdParty/BSL430_Firmware` de la MSP Debug Stack 3.15.1.1 (el intérprete de órdenes, la API de Flash, la interfaz USB HID y la pila USB de TI), pasado de IAR a `msp430-elf-gcc` por `portar.py` (los cambios van marcados en cada fichero) | `src/verif/fw/f5529/bsl_b1/ti/`, y compilado dentro del simulador (`src/soc/msp430/f5529/bsl_f5529.inc`) | BSD de tres cláusulas (Copyright (c) Texas Instruments Incorporated): el aviso va en la cabecera de cada fichero. El arranque, el guion de enlazado y `portar.py` son del proyecto, AGPLv3. **No** van ni se versionan las imágenes publicadas del BSL (licencia «TI Text File»): quien las tenga las carga con `--bsl` (B2) |
| La eZ-FET emulada (M11): el parche de `libmsp430` de la MSP Debug Stack 3.15.1.1 (`UsbCdcIoChannel.cpp`, `HalExecBuffered.cpp`, `DLL430_capi.cpp` y el Makefile), versionado como parche, y el cliente de prueba `prueba_ezfet.cpp` sobre su API | `herramientas/libmsp430/` | El parche toca ficheros BSD de tres cláusulas (Copyright (c) Texas Instruments Incorporated); el parche y el cliente son del proyecto, AGPLv3. **No** van ni se versionan la copia de la MSP Debug Stack ni las imágenes del firmware de la eZ-FET (`Bios/include/eZ_Fet*.h`, licencia «TI Text File»): el simulador las lee de la copia del usuario (`--ezfet-imagenes DIR`) y `compila.sh` compila `libmsp430` a partir de ella |
| Los BSL B1 del MSP430G2553, de las FR5xx/FR6xx (desde M9) y de las FR2xx/FR4xx (desde M10) | `src/verif/fw/g2553/bsl_b1/`, `src/verif/fw/fr5/bsl_b1/`, `src/verif/fw/fr2/bsl_b1/`, y dentro del simulador (`bsl_g2.inc`, `bsl_fr5.inc`, `bsl_fr2.inc`, `bsl_fr4.inc`) | Del proyecto, AGPLv3, escritos con el protocolo de las guías del BSL (SLAU319, SLAU550, SLAU550AB). **No** llevan código de MSPBSL 1.02.00.01: aunque su manifiesto dice BSD-3, las cabeceras de su intérprete, de sus interfaces y de su API de FRAM llevan la «Limited License» de TI (solo con dispositivos de TI) |
| El BSL «de usuario» de la G2xx de MSPBSL 1.02.00.01 (`MSP430G2xxxBSL_CCS.asm`), pasado a GNU as, como firmware de prueba (desde M9) | `src/verif/g2553/g2_bsl_usuario.S` y `elf/g2_bsl_usuario.elf` | BSD de tres cláusulas (Copyright (C) 2011 Texas Instruments Incorporated): el aviso va en la cabecera del fichero. Es la única pieza de MSPBSL con BSD en su propia cabecera |
| `python-msp430-tools` 0.10 (Chris Liechti), que no se versiona: la usan `make fr5-bsl-python` y `g2-bsl-python`; `herramientas/bsl5_uart_py3.py` le pone lo que le falta para Python 3 a `msp430.bsl5.uart` | `herramientas/bsl5_uart_py3.py` (solo el arreglo, del proyecto) | BSD de tres cláusulas la herramienta; el arreglo, AGPLv3 |

De CoreMark hay que saber una cosa más: **sus reglas prohíben publicar una
puntuación como «CoreMark» sin seguir su procedimiento de comunicación**. Aquí
no se publica ninguna: `coremark.bin` se usa como carga de trabajo para que el
tiempo simulado sea comparable entre máquinas (T-22 en `doc/todo.md`), y la
cifra que el proyecto vigila es el reloj del simulador, no una marca de
rendimiento del silicio.

## 5. Los manuales de ST, de TI y de ARM

No están en el repositorio, y no por tamaño. Están en `doc/refs/`, excluida por
`.gitignore`, junto con los informes técnicos internos que se escribieron
reproduciéndolos —lo que los hace obra derivada de ellos—. El porqué entero está
en la **§0 de `doc/fuentes.md`** y en **I-50** de `doc/todo.md`.

---

*Este fichero no es un dictamen legal; es el inventario de lo que hay y de dónde
está cada licencia, hecho leyendo los ficheros que acompañan a cada pieza.*
