# Fuentes: qué se ha leído, de dónde y qué revisión

Este proyecto tiene una **regla de dos fuentes**: los datos de registro, pin,
DMA y vector no se copian a mano de un PDF, sino que se extraen de un fichero
**legible por máquina del propio fabricante** y se contrastan contra el manual.
De ahí que aquí haya dos clases de documento y no una: los PDF de ST, que
explican, y los XML y las cabeceras de ST, que se pueden comparar por programa.

Los ficheros **no se versionan**: son 72 MB, cambian de revisión sin avisar y
`.gitignore` excluye `doc/refs/`. Lo que sí se versiona es **este índice**: qué
documento se usó, en qué revisión, dónde está la copia local y —para lo que
falta— de dónde se baja. Un informe que cita una sección sin decir de qué
revisión envejece mintiendo.

**La carpeta se llamaba `doc/pdf/`** y se renombró a `doc/refs/` cuando dejó de
tener solo PDF: ahora guarda también los informes internos del proyecto, por lo
que dice la sección 0.

---

## 0. Los informes internos del proyecto, en `doc/refs/stm32f407xx/`

Tres ficheros que **este proyecto escribió y que sin embargo no están en el
repositorio**:

| Etiqueta | Fichero | Qué es |
| :--- | :--- | :--- |
| `[IR]` | `informe_revisado.md` | El informe técnico de bajo nivel. La fuente del modelo: se cita 1 083 veces en `src/` |
| `[II]` | `informe_instrucciones.md` | La codificación de todas las instrucciones del Cortex-M4F |
| — | `informe.md` | La primera versión del informe, anterior a la revisión |

**Por qué no se versionan, que no es lo mismo que por qué no se publican.** Se
escribieron con una regla explícita, la que está en
`doc/stm32f4xx/informe_reglas.md`:

> *Prohibido remitir a otro documento: nunca escribas «véase el manual de
> referencia»… Reproduce el dato en el propio informe.* … *No resumas ni
> selecciones «lo más importante».*

Esa regla es exactamente la que los convierte en **obra derivada**: se pidieron
para **sustituir** al manual, no para comentarlo. El equipo destinatario «NO
tendrá acceso a los manuales originales», decía el encargo. Los **hechos** —una
dirección base, una máscara, un canal de DMA— no son de nadie; la **expresión**
sí, y un documento que sigue la estructura del manual y reproduce sus tablas
puede ser derivado de él. **Solo se puede licenciar lo que es propio**, y el
repositorio es público. Véase **I-50** en `doc/todo.md`.

**Dónde está la raya.** Se va lo que se escribió para *reemplazar* el manual; se
queda lo que se escribió para *razonar sobre* él. Por eso siguen versionados los
planes de fase de `doc/stm32f4xx/`, las dos comparativas entre piezas y los
cuatro ficheros de prompts —`informe_general.md`, `informe_reglas.md`,
`informe_capitulos.md`, `informe_genera_capitulo.txt`—, que son el **método** y
no el contenido.

**Qué implica para quien clone el repositorio.** Las 1 083 citas `[IR, §x]` y
`[II, §y]` de los comentarios del modelo **apuntan a un documento que no viene
con él**. No dejan el código sin justificar —cada una dice qué sección lo
respalda— pero para leer esa sección hace falta el manual de ST, que es de
dónde salió. La tabla de la sección 1 dice cuál y en qué revisión.

**Tampoco están en el historial.** Estuvieron versionados hasta el 23 de
septiembre de 2026; sacarlos del pasado exigió reescribir la historia pública
con `git filter-repo`, así que los commits son los mismos pero **sus hashes no**.
Lo cuenta el `README`, y el porqué entero está en **I-50** de `doc/todo.md`.

---

## 1. Manuales y hojas técnicas de ST, en `doc/refs/`

| Etiqueta | Documento | Revisión | Fichero |
| :--- | :--- | :--- | :--- |
| `[RM0090]` | Reference manual F405/415/407/417/427/437/429/439 | **Rev 22**, mayo de 2026 | `stm32f407xx/rm0090-...-stmicroelectronics.pdf` |
| `[DS8626]` | Datasheet STM32F405xx/F407xx | **Rev 12** | `stm32f407xx/stm32f405xx stm32f407xx datasheet.pdf` |
| `[DS8597]` | Datasheet STM32F415xx/F417xx | **Rev 9**, septiembre de 2020 | `stm32f407xx/stm32f415rxx stm32f417xx datasheet.pdf` |
| `[RM0390]` | Reference manual F446xx | **Rev 9**, febrero de 2026 | `stm32f446xx/rm0390-...-stmicroelectronics.pdf` |
| `[DS10693]` | Datasheet STM32F446xC/E | **Rev 11** | `stm32f446xx/DS_stm32f446mc.pdf` |
| `[RM0316]` | Reference manual STM32F303xB/C/D/E, F303x6/8, F328x8, F358xC, F398xE (P-18) | **Rev 10**, enero de 2024 | `stm32f303/rm0316-stm32f303xbcde-...-stmicroelectronics.pdf` |
| `[DS9118]` | Datasheet STM32F303xB/C (P-18) | la de `st.com` en octubre de 2026 | `stm32f303/ds9118-DS_stm32f303vc.pdf` |
| `[UM1570]` | Discovery kit with STM32F303VC MCU | **Rev 7**, septiembre de 2023 | `stm32f303/um1570-discovery-kit-with-stm32f303vc-mcu-stmicroelectronics.pdf` |
| `[MB1035]` | Esquemático de la STM32F3DISCOVERY | **rev. D.1** (PCB.SCH), 8 de junio de 2016 | `stm32f303/mb1035-f303c-d01_schematic.pdf` |

Cada PDF tiene al lado su extracción a texto con `pdftotext -layout`, que es
como se leen las tablas largas sin abrir el visor: `rm0090.txt`,
`ds_f405_f407.txt`, `ds_f415_f417.txt`, `rm0390-...txt` y `ds_f446.txt`.

Del F303 están los cuatro: el código cita RM0316 y DS9118 por sección y por
tabla. El análisis de octubre se escribió con **UM1570 Rev 3**; la placa y su
dibujo están ya contrastados con la Rev 7 y el esquemático (§«Estado» de
`doc/analisis_stm32f303.md`). Falta **AN2606** (los cargadores de sistema),
que es de S7.

**Dos avisos de revisión que importan.** El primero: el informe del F415/F417 es
**el primero del proyecto escrito contra el RM0090 Rev 22**; los anteriores
leyeron la **Rev 18**, y el resto del proyecto sigue anclado a ella. El segundo:
los informes más antiguos —`doc/refs/stm32f407xx/informe.md`— citan los documentos por
su identificador interno de ST, `en.DM00031020.pdf` y `en.DM00037051.pdf`, que
son **el RM0090 y el DS8626**, los mismos dos de la tabla.

## 2. Fuentes legibles por máquina, en `doc/refs/`

| Carpeta | Qué hay | Para qué se usó |
| :--- | :--- | :--- |
| `cmsis_v1.28.3/` | Las seis cabeceras de dispositivo de **STM32Cube_FW_F4 V1.28.3**: `stm32f405xx.h`, `stm32f407xx.h`, `stm32f415xx.h`, `stm32f417xx.h`, `stm32f446xx.h` y `stm32f4xx.h` | Las veinte máscaras de `RCC_xxxENR`/`RSTR`/`LPENR` (I-44), las posiciones de vector, y la comparación símbolo a símbolo entre familias del plan del F415/F417 |
| `cubemx/mcu/` | Los **22 descriptores** de CubeMX de las referencias del F405/F407, F415/F417 y F446 | Las ocho comparaciones de pines y las dos de tabla AF del plan del F415/F417 (§3.2), y el reparto de pines del F446 (`STM32F446R(C-E)Tx.xml`) |
| `cubemx/IP/` | `DMA-STM32F417_dma_v2_0_Modes.xml`, `DMA-STM32F446_dma_v2_0_Modes.xml`, `GPIO-STM32F417_gpio_v1_0_Modes.xml`, `GPIO-STM32F446_gpio_v1_0_Modes.xml` | Las 128 celdas del mapa de canales de DMA (I-47) y las cinco de los I2SxEXT (I-48); la tabla de funciones alternativas |

Las tres salen de la instalación local de CubeMX (`db/mcu` y `db/mcu/IP`) y del
repositorio de Cube: `STM32CubeRepository/STM32Cube_FW_F4_V1.28.3`. El
repositorio público `STM32_open_pin_data` —el `[PINDATA]` de los informes— es el
subconjunto de pines de esa misma base de datos.

### 2.1 Las cabeceras vendidas en `src/verif/fw/cmsis/` NO son las mismas copias

Y conviene saberlo, porque es la trampa que destapó la §12.1 del informe del
F415/F417: **comparar cabeceras de versiones distintas mezcla diferencias de
chip con diferencias de edición**. Comparados los ficheros:

| Cabecera vendida | contra `cmsis_v1.28.3/` |
| :--- | :--- |
| `stm32f417xx.h` | **idéntica** |
| `stm32f4xx.h` | **idéntica** |
| `stm32f407xx.h` | distinta |
| `stm32f446xx.h` | distinta |

**Pero la diferencia no toca un solo dato**: puestas las dos listas de `#define`
una al lado de otra —nombres y valores—, **no difiere ninguna línea** en
ninguna de las dos. Lo que cambia son comentarios y espaciado. O sea: el aviso
de método sigue en pie y hay que seguir comparando dentro de una misma versión,
pero esta vez la mezcla **no causó daño**, y eso ahora está **medido** en vez de
supuesto.

## 2 bis. Las del MSP432 (P-16), y la etiqueta con la que las cita el código

El código del MSP432P4 (`soc/msp432p4/`, `periph/msp432p4/`) cita así; lo que
solo tiene una fuente lleva **[1F]** y su subpunto de P-16 en `doc/todo.md`.

| Etiqueta | Qué | Dónde |
| :--- | :--- | :--- |
| `[H]` | `msp432p401r.h`, la cabecera CMSIS de TI (2017-12-06, versión 3230 de la cabecera) | **Versionada**, `src/verif/fw/msp432p4/ti/`. Tomada del port de mbed de Andreas Terstegge (`github.com/Terstegge/mbed-os-MSP432`), que la incluye sin tocar |
| `[SA]` | SLAA668A, «Getting Started with MSP432P4xx» (TI, marzo 2017): VCORE y estados de espera, tabla 2 | `ti.com/lit/an/slaa668a` |
| `[SYS]` | `system_msp432p401r.c` (del mismo port; derivado del de TI): VLO, REFO, MODOSC, SYSOSC y la fórmula del DCO | No versionado |
| `[OO]` | OpenOCD, `src/flash/nor/msp432.c` (GPL-2.0, solo como referencia: no se copia código) | `openocd.org/doc/doxygen/html/msp432_8c_source.html` |
| — | **OpenOCD como herramienta de prueba (T5)**: hace falta uno de git posterior al 2024-04-07 (`79b51fe`, las órdenes de espera Z/z), porque el SWD de `remote_bitbang` (`0f70c6c`, 2023-12-03) no está en ninguna versión publicada: la 0.12.0 es de enero de 2023. Probado con `2075427` (master, 2026-10-13), la que fija `ci/construye_openocd.sh`. No se copia nada de él | `github.com/openocd-org/openocd` |
| — | DriverLib del SDK SimpleLink MSP432P4 3.40: `rom.h` (`ROM_APITABLE`), `sysctl.h` (etiquetas del TLV), `reset.h` | `software-dl.ti.com/simplelink/esd/simplelink_msp432_sdk/3.40.00.05/docs/` |
| `[ROM]` | La imagen de la ROM de DriverLib del P401R rev. C, con símbolos, que instala CCS para depurar dentro de ella (`ccs_base/emulation/gel/images/msp432p401r/revC/msp432_driverlib_rom_image.out`). Segunda opinión de las tablas de la R1 y la R2 de `--rom` (T4) | **No versionada**: es de TI. Se usó la copia que lleva el TICloudAgent del port de mbed de Terstegge (`1d1bf66`) |

El BSL del P4 (T5, D4: `soc/msp432p4/bsl_p4.h`, `verif/fw/msp432p4/bsl_b1`)
tiene dos fuentes, en `doc/refs/` y **sin versionar**: el paquete
**MSP432BSL_1_01_00_00** de TI (el código del BSL a medida, «TI Text File
License», y su imagen; de ahí el sector de 0x0020_2000, la palabra de entrada,
la versión de 0x0020_2010, los parámetros de r0 y la etiqueta 15 del TLV) y
**BSL Scripter 3.4** (código BSD y ejecutables: el lado del PC del protocolo,
y la herramienta con la que se prueba). Del primero no se copia código: el B1
está escrito desde la descripción del protocolo.

El del MSP432E4 (`soc/msp432e4/`, `periph/msp432e4/`, T6) cita además así; lo
que solo tiene una fuente lleva **[1F]** y su subpunto de **P-17**:

| Etiqueta | Qué | Dónde |
| :--- | :--- | :--- |
| `[H]` | `msp432e401y.h`, la cabecera CMSIS del E4, y los `hw_*.h` de DriverLib | **Versionadas**, `src/verif/fw/msp432e4/sdk/`: el SDK SimpleLink MSP432E4 que lleva `msp432e-core` de Energia (`be5c1c2`), BSD-3 |
| `[DL]` | DriverLib del E4: `sysctl.c` (PIOSC, la tabla de `MEMTIM0`, `SysCtlClockFreqSet`), `flash.c`, `eeprom.c`, `gpio.c`, `pin_map.h` (las funciones de cada pin), `rom.h` y `rom_map.h` (las 34 tablas de la ROM en `0x0100_0010`) | La misma copia, versionada |
| `[EN]` | Energia, `variants/MSP_EXP432E401Y`: los LED, los pulsadores y la UART0 de la LaunchPad | `github.com/energia/msp432e-core` |
| `[OO]` | OpenOCD: `DID0`/`DID1` del E401Y y el algoritmo de Flash del E4 (`contrib/loaders/flash/msp432`), como segunda opinión del controlador. No se copia código | `github.com/openocd-org/openocd` |
| `[SPMU301]` | «TivaWare Boot Loader User's Guide»: el protocolo serie del cargador (paquetes, ACK/NAK, órdenes y estados), que el cargador de la ROM R1 implementa **sin** copiar el `boot_loader` de TivaWare | `ti.com/lit/ug/spmu301` (no versionado) |
| `[DS]` | Datasheet del MSP432E401Y (SLASEN5): 120 MHz, 90 E/S en el TQFP de 128, la ROM | `ti.com/lit/ds/slasen5` (no versionado; de ahí, de memoria, buena parte de los **[1F]**) |

Y en la T7 (CCM, C_CAN, EMAC con su PHY, el cargador por Ethernet y el USB):

| Etiqueta | Qué | Dónde |
| :--- | :--- | :--- |
| `[H]`, `[DL]` | `hw_ccm.h`, `hw_shamd5.h`, `hw_aes.h`, `hw_des.h`, `hw_can.h`, `hw_emac.h`, `hw_usb.h` y sus `.c` de DriverLib (`crc.c`, `shamd5.c`, `aes.c`, `des.c`, `can.c`, `emac.c`, `usb.c`): mapas, bits y secuencias. Cada bloque se contrasta además con una de las de abajo | La misma copia, versionada |
| `[TRM]` | SLAU723A, el TRM del MSP432E4: el PHY interno (`EPHY_*`, `EMACPC`), la ventana del USB y del EMAC | Leído en el visor de documentos de `ti.com` (no versionado, no bajado entero) |
| — | Bosch, «C_CAN User's Manual» rev. 1.2: la prioridad entre objetos, las FIFOs, bus-off e INIT | Segunda fuente de `can.c`; de memoria, sin versionar |
| — | El controlador `omap-sham` de Linux (`drivers/crypto/omap-sham.c`, la misma IP que el SHA/MD5 del CCM): el orden de los bytes del resumen | `git.kernel.org` (GPL-2.0, solo como referencia: no se copia código) |
| — | QEMU, `-netdev stream` (y gvproxy, passt): cada trama con su longitud delante en 32 bits big-endian | `qemu.org/docs`, y el código de gvproxy |
| — | lwIP 2.2.1, versionado en `e4_eth/lwip/` (BSD-3, TERCEROS.md) | `github.com/lwip-tcpip/lwip` |
| — | USB 2.0 (cap. 7 y 9: la conexión, el reset y las peticiones estándar) y CDC PSTN 1.2 (`SET_LINE_CODING`, `SET_CONTROL_LINE_STATE`, `SEND_BREAK`) | `usb.org`, de memoria; sin versionar |
| — | RFC 951 (BOOTP) y RFC 1350 (TFTP), para el cargador por Ethernet | `rfc-editor.org`, de memoria |

Las placas (`placas/msp_exp432p401r.xml`, `msp_exp432e401y.xml`,
`boostxl_edumkii.xml` y sus dibujos) salen de sus guías, **en `doc/refs/` sin
versionar**: SLAU597F (MSP-EXP432P401R, rev. de marzo de 2018, con los
esquemáticos de la placa rev. 2.1), SLAU748B (MSP-EXP432E401Y, septiembre de
2018, esquemáticos rev. 1.1; el fichero se llama «MSP432P401Y» por error) y
SLAU599B (BOOSTXL-EDUMKII, julio de 2021, esquemáticos rev. 1.1). Lo que el
dibujo no saca de ellas -las medidas de la P401R y de la EDUMKII- es
aproximado (P-17 u).

**Pendientes de bajar a `doc/refs/`, sin versionar:** SLAU356 (TRM del
MSP432P4), SLAS826 (datasheet del P401R), SLAU622 (BSL), SLAU723 (TRM del
E4). La red de este entorno pide permiso para `ti.com` y no se pudo leer el
datasheet completo: de ahí buena parte de los **[1F]**.

## 3. Lo que se ha citado y NO está aquí

| Etiqueta | Documento | Por qué falta | De dónde se baja |
| :--- | :--- | :--- | :--- |
| `[PM0214]` | Cortex-M4 programming manual, **rev. 10** | La red de este entorno rechaza `www.st.com` | [st.com](https://www.st.com/resource/en/programming_manual/pm0214-stm32-cortexm4-mcus-and-mpus-programming-manual-stmicroelectronics.pdf) |
| `[AN4658]` | Migración F429/439 → F446 | Igual | [st.com](https://www.st.com/resource/en/application_note/an4658-migration-of-applications-from-stm32f429439-lines-to-stm32f446-line-stmicroelectronics.pdf) |
| FIPS 197 | AES | La red rechaza `nvlpubs.nist.gov` | `https://nvlpubs.nist.gov/nistpubs/FIPS/NIST.FIPS.197-upd1.pdf` |
| NIST SP 800-38A | Modos de operación (ECB, CBC, CTR) | Igual | `https://nvlpubs.nist.gov/nistpubs/Legacy/SP/nistspecialpublication800-38a.pdf` |
| RFC 1321 | MD5 | La red rechaza `www.rfc-editor.org` | `https://www.rfc-editor.org/rfc/rfc1321.txt` |
| RFC 3174 | SHA-1 | Igual | `https://www.rfc-editor.org/rfc/rfc3174.txt` |
| RFC 2202 | Vectores de HMAC-MD5 y HMAC-SHA-1 | Igual | `https://www.rfc-editor.org/rfc/rfc2202.txt` |
| ARMv7-M ARM | DDI 0403, citado una vez (§B3.2.10, la máscara de `SHPR3`) | Exige registro en `developer.arm.com` | `developer.arm.com` |

Las cinco especificaciones de cripto son **el origen de los 39 vectores** de
`make hash` y `make cryp`, y de los 54 de `make vectores`. Que el documento no
esté en disco no deja el dato sin contrastar: cada vector se recalcula con **dos
motores independientes** —OpenSSL y pycryptodome, más `hashlib`— y
`src/verif/vectores/comprueba_vectores.py` falla si algún caso se apoya en uno
solo. El PDF serviría para leer el porqué, no para saber si el número es bueno.

## 4. Cómo volver a llenar `doc/refs/` en otra máquina

1. Los cinco PDF de ST se bajan de `st.com` buscando su etiqueta (`RM0090`,
   `DS8626`, `DS8597`, `RM0390`, `DS10693`) y se extraen con
   `pdftotext -layout <fichero>.pdf <fichero>.txt`.
2. Las seis cabeceras salen de `STM32Cube_FW_F4_V1.28.3`, en
   `Drivers/CMSIS/Device/ST/STM32F4xx/Include`.
3. Los 22 descriptores y los cuatro XML de modos salen de la instalación de
   **STM32CubeMX**, en `db/mcu` y `db/mcu/IP`. Sin CubeMX instalado, el
   repositorio público `STM32_open_pin_data` cubre la parte de pines.

La regla de colocación, para no volver a desparramarlo: **las carpetas de
familia —`stm32f407xx/` y `stm32f446xx/`— llevan solo PDF y su extracción a
texto**, y las fuentes legibles por máquina van cada una a la suya
(`cmsis_v1.28.3/`, `cubemx/`). Las cuatro cabeceras que estuvieron sueltas en
`stm32f407xx/` eran copias byte a byte de las de `cmsis_v1.28.3/` y se han
quitado.

`doc/refs/src_snapshot.tgz` no es documentación de ST: es una instantánea del
árbol `src/` que se dejó ahí como copia de seguridad de trabajo.

---

## 5. Los chips lógicos de la serie 7400, en `doc/refs/logica/`

La fase L0 de `doc/analisis_logica_7400.md`: la parte eléctrica de cada
familia sale del datasheet de TI de **su 00**. De ahí se transcribieron los
`src/biblioteca/fuentes/ti/logica/*.datos`.

| Familia | Documento | Revisión | Fichero | De dónde se baja |
| :--- | :--- | :--- | :--- | :--- |
| LS | SDLS025D, SN74LS00 | D, mayo de 2017 | `sn74ls00.pdf` | [ti.com](https://www.ti.com/lit/ds/symlink/sn74ls00.pdf) |
| ALS | SDAS187A, SN74ALS00A | A, diciembre de 1994 | `sn74als00a.pdf` | [ti.com](https://www.ti.com/lit/ds/symlink/sn74als00a.pdf) |
| HC | SCLS181H, SN74HC00 | H, agosto de 2021 | `sn74hc00.pdf` | [ti.com](https://www.ti.com/lit/ds/symlink/sn74hc00.pdf) |
| HCT | SCLS062F, SN74HCT00 | F, octubre de 2022 | `sn74hct00.pdf` | [ti.com](https://www.ti.com/lit/ds/symlink/sn74hct00.pdf) |
| AC | SCAS524G, SN74AC00 | G, abril de 2025 | `sn74ac00.pdf` | [ti.com](https://www.ti.com/lit/ds/symlink/sn74ac00.pdf) |
| ACT | SCAS523F, SN74ACT00 | F, abril de 2025 | `sn74act00.pdf` | [ti.com](https://www.ti.com/lit/ds/symlink/sn74act00.pdf) |
| AHC | SCLS227M, SN74AHC00 | M, mayo de 2024 | `sn74ahc00.pdf` | [ti.com](https://www.ti.com/lit/ds/symlink/sn74ahc00.pdf) |
| LVC | SCAS279U, SN74LVC00A | U, julio de 2024 | `sn74lvc00a.pdf` | [ti.com](https://www.ti.com/lit/ds/symlink/sn74lvc00a.pdf) |
| — | Electronics Notes, *7400 Series Logic Families: Technologies Summary* | la de diciembre de 2026 | `electronics-notes_7400-families.html` | [electronics-notes.com](https://www.electronics-notes.com/articles/electronic_components/logic-ic-families-technologies/7400-series-families-technologies-summary.php) |

**Las copias están en disco desde el 03-12-2026.** La red de donde se hizo
L0 rechaza `ti.com` y `electronics-notes.com` (como `st.com` en §3); se bajan
con

    python3 src/biblioteca/herramientas/descarga_logica.py

Los `.datos` se transcribieron primero de una lectura de cada PDF y después
se **contrastaron fila a fila con las copias**. Cambiaron cinco datos —el
tpd típico del AC a 3,3 V, el VOL del AHC, los tpd típicos del LVC, la VCC de
la fila de VOL del HCT y la CL de cuatro tablas de retardo— y las dudas se
resolvieron así:

| Documento | Duda | Lo que dice el PDF | Se toma |
| :--- | :--- | :--- | :--- |
| SDLS025D (LS) | «SN7LS400» en las filas de VIL e IOL | Errata del PDF | La fila es del SN74LS00 |
| SDAS187A (ALS) | VIK e IO sin columna | −1,2 V y −20 mA son del SN54; −1,5 V y −30 mA, del SN74 | Lo del SN74. Sin tpd típico: el máximo |
| SCLS181H (HC) | Unidad de II | La tabla 6.5 dice «±0.1 ±100 ±1000 µA» | **nA**: con VI = 0 esa corriente sale de VCC, y la ICC máxima de la misma tabla es 20 µA. El HCT00 da nA |
| SCLS181H (HC) | CL del retardo | Ni la tabla ni la figura 7-1 la dan; la sección de aplicación garantiza la hoja con 50 pF o menos | 50 pF |
| SCLS062F (HCT) | — | VOL se da a VCC = 5,5 V, no a 4,5 V | Se transcribe a 5,5 V |
| SCAS524G (AC) | VIH desordenado | La columna del SN74 da 1,15 y 1,85 V a 4,5 y 5,5 V, por debajo del VIL: errata | 3,15 y 3,85 V, los de la columna del SN54 |
| SCAS524G (AC) | ¿Tolera 6 V? | «Inputs accept voltages to 6V» es la VCC máxima; VI recomendada, 0..VCC | No tolera |
| SCAS524G (AC) | tpd típico a 3,3 V | tPLH 7 ns y tPHL 5,5 ns; la lectura había dado el segundo | 7 ns, el mayor. CL = 50 pF (figura 5-1) |
| SCAS523F (ACT) | «IOH» en las filas de VOL; CL | Errata del PDF; CL = 50 pF en la figura 5-1 | IOL; 50 pF |
| SCLS227M (AHC) | Unidad de IOH/IOL a 2 V; «IOH» en VOL | −50 y 50 en una tabla en mA: son µA, como las filas de VOH y VOL | µA. VOL, de la columna de −40 a 85 °C (0,44 V; la lectura había dado la de 125 °C) |
| SCAS279U (LVC) | Columnas de temperatura; tpd típico | Las columnas estaban bien asignadas; la tabla 5.9 **sí** da típicos | Los típicos (3,5 ns a 3,3 V). CL: 30 pF a 1,8 y 2,5 V, 50 pF a 2,7 y 3,3 V |
| Electronics Notes | Las cifras de la ALS | Las mismas que las de la AS, y no las de su datasheet: la ALS de TI tiene IOL de 8 mA, IOH de −0,4 mA y tpd máximo de 11 ns | Las del datasheet. La página también da a la HCT una IOL de 8 mA (TI: 4 mA) y llama «TTL» a los niveles de la AHC, que son CMOS (los de la AHCT sí son TTL) |

`doc/refs/logica/lecturas.md` guarda lo que se leyó antes de tener las copias.

**Las funciones (L1).** El patillaje de `src/biblioteca/fuentes/ti/logica/
funciones.xml` sale de la tabla «Pin Configuration and Functions» (encapsulado
D/N de 14 patillas) de la hoja HC de TI de cada función, leída con la
herramienta de lectura web el 03-12-2026: SN74HC02, HC03, HC04, HC05, HC08,
HC10, HC11, HC14, HC20, HC27, HC32, HC86, HC125, HC126 y HC132; el del 00, de
la del HC00 de arriba. Las del 03 y el 05 dicen además que la salida es de
drenador abierto; las del 125 y el 126, que OE es activo a nivel bajo y alto,
y que deshabilitada la salida es Z. La del SN74HC30 no se pudo leer (el sitio
falló) y la del SN74LS30 que da TI no trae el patillaje: el 30 se dejó fuera.
`descarga_logica.py` baja también estas hojas, a `doc/refs/logica/funciones_L1/`.

**Las funciones del nivel B (L4).** Leídas con la herramienta de lectura web
el 03-12-2026. Las hojas de TI de la versión HC dieron los NOMBRES, y su
patillaje donde el texto salía limpio (138, 244, 245, 541, 42). Donde no
—la figura del patillaje no se extrae, o se extrae revuelta— se tomó la
tabla «Pin description» de la hoja de Nexperia de la misma función; los
nombres de TI se le aplicaron por su función (las entradas de datos I0-I7 de
Nexperia son D0-D7 de TI, etc.). El mismo día se **contrastó el patillaje
de las 13 con los PDF de TI** (`descarga_logica.py --solo-L4`, en
`doc/refs/logica/funciones_L4/`), con la tabla «Pin Functions» o la figura
del encapsulado DIP: **coincide en todas**.

| Función | Hoja de TI | Nota |
| :--- | :--- | :--- |
| 42 | SN74HC42, SCLS091D (2003) | Las salidas 0-9 se llaman Y0-Y9 |
| 85 | CD74HC85, SCHS136F (2022); no hay SN74HC85 | Las de cascada, (A<B) IN... (A<B) OUT: IAltB... QAltB, sin signos |
| 138 | SN74HC138, SCLS107G (2021) | |
| 139 | SN74HC139, SCLS108E (2022) | |
| 151 | SN74HC151, SCLS110F (2022) | La primera lectura de la de TI daba D4 en la 1: era la extracción; el PDF dice D3 en la 1 y D0 en la 4 |
| 153 | SN74HC153, SCLS112E (2022) | |
| 157 | SN74HC157, SCLS113F (2025) | La selección, A/B, aquí S |
| 158 | SN74HC158, SCLS296D (2003) | Se creyó que TI no lo hacía en HC y se tomó del 74HC158 de Nexperia; el mismo patillaje que el 157 |
| 244 | SN74HC244, SCLS130I (2026) | |
| 245 | SN74HC245, SCLS131F (2022) | |
| 280 | CD74HC280, SCHS175D (2003) | Las entradas pasan a los nombres de la hoja, I0-I8 (eran A-I, las del SN74LS280); las salidas ΣE y ΣO, EVEN y ODD |
| 283 | CD74HC283, SCHS176E (2022) | Ni la lectura de la de TI ni la de Nexperia lo dieron, y se puso el del 74LS283; el PDF lo confirma. Los nombres, los de la hoja: los bits de 0 a 3 (`S0` en la 4, `S1` en la 1), `CIN` en la 7 y `COUT` en la 9; el LS283 los numera de 1 a 4, con Σ |
| 541 | SN74HC541, SCLS305E (2022) | |

Las tablas de función de Nexperia (85, 151, 158, 245, 280, 541) son las que
reproduce el oráculo de `make logica` (grupo 9). El 147 y el 148 (nombres de
solo cifras en las entradas) y el 181 (la ALU) quedan para después.

**Las del nivel D (L6, análisis §18 y §19).** `descarga_logica.py
--solo-L6` baja a `doc/refs/logica/funciones_L6/` las hojas de TI; el
SN74HC160 y el HC162 ya no tienen hoja en TI, y el LS160A y el LS162A no
tienen página propia: la de los 160 a 163 se baja como `sn74ls161a.pdf`.
Cuando una tiene alternativa, el guion se queda con la primera que baja. El
03-12-2026 se escribió **el patillaje y la tabla de cada función desde el
PDF** —de la imagen de la página donde está escaneado—, sin pasar por las
lecturas web.

| Función | Hoja de TI | Nota |
| :--- | :--- | :--- |
| 47, 48, 49 | SN74LS47, SDLS111 (1988), escaneada | `BI/RBO` es `BIRBO`. El 49, de 14 patillas, con BI directo. VOL de las a-g a 24 mA (47), 6 mA (48) y 8 mA (49): la `r_baja` de cada uno en LS; el pull-up del 48, 2 kΩ nominal (3,19 kΩ de su IOH) |
| 247, 248 | SN74LS247, SDLS083 (1988), escaneada | El patillaje del 47 y el 48; el 6 y el 9 con cola |
| 4511 | CD74HC4511, SCHS279E (2022); CD4511B, SCHS072B (2003) | El mismo patillaje. La CD4511B, salidas bipolares: VOH 3,55 V a 20 mA y 5 V (−40 °C), de donde VDD − 1 V con 22,5 Ω |
| 4543 | CD74HC4543, SCHS217B (2003); CD4543B, SCHS086D (2004) | `PH`, `BI`, `LD`; el LCD estático que lo mira queda pendiente |
| 90 | SN74LS90, SDLS940A (1988) | `R0(1)`, `R0(2)`, `R9(1)`, `R9(2)` son `R01`, `R02`, `R91`, `R92`; VCC en la 5 y GND en la 10 |
| 390 | CD74HC390, SCHS185E (2022) | Los nombres de la revisión de 2022: `1CLKA`, `1CLR`... |
| 160, 162 | SN74LS161A, SDLS060 (1988), la de los 160 a 163 | El patillaje del 161, ya contrastado en HC |
| 190 | CD74HC190, SCHS275E (2003) | `D/U` es `DU`; `MAX/MIN`, `MAXMIN` |
| 192 | CD74HC192, SCHS163F (2003) | `CPU`, `CPD`, `PL`, `MR`, `TCU`, `TCD`, `P0`-`P3`, `Q0`-`Q3` |
| 4518 | CD74HC4518, SCHS216D (2003) | `1CP`, `1E`, `1MR`, `1Q0`-`1Q3` |
| 4510 | CD4510B, SCHS071B (2003) | `PE`, `CI`, `CO`, `UD`, `RST` |
| 4029 | CD4029B, SCHS034C (2003) | Las «JAM» son `JAM1`-`JAM4`; `BD` (binario/década) |
| 4026, 4033 | CD4026B, SCHS031B (2003), la de los dos | `CLOCK INHIBIT` es `CLKINH`; `DISPLAY ENABLE IN/OUT`, `DEI`/`DEO`; `UNGATED C-SEGMENT`, `UCS` |
| CD4000B | CD4001B, SCHS015C (2003) | La ficha de la familia, `CD4001B.datos`: VDD 3-18 V; VIL/VIH 1,5/3,5 V a 5 V, 3/7 a 10 y 4/11 a 15; IOL 0,42 mA a 0,4 V y IOH −0,42 mA a 4,6 V (5 V); tpd típico 125 ns a 5 V, 60 a 10 y 45 a 15 |

**Las funciones del nivel C (L5).** Se escribieron el 03-12-2026 con la
«Pin description» de Nexperia de cada una, leída con la herramienta de
lectura web, y sus tablas de función, que reproduce el oráculo del grupo 10
de `make logica`. El mismo día se **contrastó el patillaje con los PDF de
TI** (`descarga_logica.py --solo-L5`, en `doc/refs/logica/funciones_L5/`): la
tabla «Pin Functions» o la figura del encapsulado DIP de cada uno. Coincide
en las 15.

| Función | Hoja de TI | Resultado |
| :--- | :--- | :--- |
| 74 | SN74HC74, SCLS094F (2021) | Coincide |
| 112 | SN74HC112, SCLS099I (2024) | Coincide |
| 164 | SN74HC164, SCLS115G (2015) | Coincide |
| 165 | SN74HC165, SCLS116H (2015) | Coincide; `SH/LD`, `CLK INH` y QH negada son `SH_LD`, `CLKINH` y `QHN` |
| 174 | SN74HC174, SCLS119E (2022) | Coincide |
| 273 | SN74HC273, SCLS136F (2022) | Coincide |
| 373 | SN74HC373, SCLS140G (2025) | Coincide |
| 374 | SN74HC374, SCLS141G (2022) | Coincide |
| 573 | SN74HC573A, SCLS147G (2022); no hay SN74HC573 | Coincide |
| 574 | SN74HC574, SCLS148H (2022) | Coincide |
| 595 | SN74HC595, SCLS041J (2021) | Coincide |
| 161 | SN74HC161, SCLS297D (2003) | Coincide |
| 163 | SN74HC163, SCLS298D (2003) | Coincide |
| 393 | SN74HC393, SCLS143E (2024) | Coincide; los relojes son 1CLK y 2CLK (no 1A, como tenía) |
| 4017 | CD74HC4017, SCHS200D (2003) | Coincide; los nombres pasan a los de la hoja: `CP`, `CE` (activa a nivel bajo; su flanco de bajada con CP a 1 también cuenta, como en su tabla de verdad) y `TC` (eran `CLK`, `CLKINH` y `CO`, de la CD4017B) |

Las hojas de Nexperia ya no las baja el guion: su servidor contesta 403 a
quien no es un navegador.
