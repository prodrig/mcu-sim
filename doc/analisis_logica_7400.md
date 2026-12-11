# Los chips lógicos de la serie 7400, TTL y CMOS

**Estado:** las decisiones de §9, tomadas con las recomendaciones
(03-12-2026); se trabaja en la rama `logica`. **L0 hecha** (§3.1): la
ficha eléctrica de ocho familias, transcrita de los datasheets de TI y
contrastada con sus PDF (`doc/fuentes.md` §5). **L1 hecha** (§10): la pieza
`Logica` con las 16 funciones del nivel A en las 8 familias, y su prueba,
`make logica`. **L2 hecha** (§11): una placa por chip en `placas/logica/`,
con el dibujo de su función, y su comprobación en `make gui-sistema` (C24).
**L3 hecha** (§15), en la rama `logica` de `mcu-sim-gui`: el efecto `nivel`.
**L4 hecha** (§16): el nivel B, 13 funciones combinacionales con su ecuación
por salida, su bloque en el dibujo y sus tablas de verdad exhaustivas.
**L5 hecha** (§17): el nivel C, 15 funciones secuenciales con biestables y
cerrojos en la misma ficha, contra un oráculo con estado, y los estados
falsos de un contador asíncrono. **L6 hecha** (§18 el análisis, §19 lo
hecho): los displays de 7 segmentos y los contadores BCD, 18 funciones más
(62), la familia CD4000B (la novena), las salidas abiertas y de pull-up de
cada patilla, el display de 7 segmentos como placa de ocho LED y la
persistencia del LED para el multiplexado. Desde §12, los retardos son dos —tPLH y
tPHL— e interpolados en VCC; desde §14, cada pin de entrada puede llevar
los suyos, con `<retardo>`. La muestra del análisis sigue en
`doc/logica_7400/` (§6); el generador de verdad es
`src/biblioteca/herramientas/dibuja_logica.py`.

## 1. La pregunta

¿Cuánto cuesta modelar **los chips lógicos discretos de la serie 7400** —las
puertas, los decodificadores, los registros, los contadores—, en todas sus
familias (74, LS, ALS, F, HC, HCT, AC, LVC, AUC…), **de forma paramétrica**, y
generar para cada uno un **SVG que dibuje su función, no su encapsulado**? Los
observables de cada chip serían los bits de sus entradas y salidas, pintados
sobre los hilos.

La respuesta, en una línea: **la familia y la función son dos ejes
independientes**. La familia es una ficha de parámetros eléctricos (unas veinte
filas). La función es donde está el trabajo, y crece por niveles: las puertas
son casi gratis, lo combinacional MSI es un evaluador de expresiones, lo
secuencial es el grueso, y hay una cola de chips raros que conviene dejar
fuera. Los dibujos son lo más barato: salen de la misma ficha que la pieza.

## 2. Lo que ya hay

* **El modelo eléctrico sirve tal cual.** Cada nodo es un `AnalogNet`
  (`common/analog_net.h`) que resuelve un divisor de drivers Thevenin
  {V, Rout}. Una salida lógica es un driver; una entrada es alguien que lee
  `voltage()` y, si consume, un driver más. Tiene `value_changed_event()` para
  despertar a quien escucha, `floating()` para un nodo al aire y
  `voltage_excluding()` para leer el nodo sin contarse a uno mismo.
* **Ya hay quien digitaliza con histéresis.** El `Pad` del MCU da 0, 1 o X; el
  `SignalLink` (`netlist_parts.h`) lee un nodo, lo digitaliza con el umbral de
  un pad (sube a 0,55·VDD, baja a 0,45·VDD) y lo reproduce en otro con 50 Ω:
  **es un buffer no inversor**, sin familia ni retardo. El `Driver` es una
  salida que nace en alta impedancia.
* **Los buses de colector abierto ya se declaran**: `nodo_bus` en el netlist
  (`netlist.h`), para que la validación eléctrica no los tome por un corto.
* **La pieza nueva entra como las demás**: `ExtPartBase` con terminales con
  nombre (`part_base.h`), `REGISTRA_PARTE` con su `Ayuda` (que es lo que sale
  en `doc/parts.md` y en `--ayuda`), observables y mandos.
* **Los dibujos ya se generan con guiones**: `placas/dibuja_ti.py`,
  `dibuja_st.py`, `dibuja_motores.py`… con el perfil de autor de
  `mcu-sim-gui` (SVG 1.2 Tiny, milímetros, un id por pieza viva y por pin de
  conector).
* **No hay ni una puerta lógica** en el catálogo de piezas.

## 3. Las familias: una ficha de parámetros

La página de Electronics Notes da, para unas veinte familias, la tecnología,
la alimentación, el retardo y la corriente de salida. Resumida:

| Familia | Tecnología | VCC (V) | tpd (ns) | Niveles de entrada | IOL / IOH (mA) |
| :--- | :--- | :--- | ---: | :--- | :--- |
| 74 | TTL | 5 ±5 % | 22 | TTL | 16 / −0,4 |
| 74H | TTL | 5 ±5 % | 10 | TTL | 20 / −0,5 |
| 74L | TTL | 5 ±5 % | 60 | TTL | 3,6 / −0,2 |
| 74S | TTL Schottky | 5 ±5 % | 5 | TTL | 20 / −1 |
| 74LS | TTL Schottky | 5 ±5 % | 15 | TTL | 8 / −0,4 |
| 74F | TTL | 5 ±5 % | 3,9 | TTL | 20 / −1 |
| 74AS | TTL Schottky | 5 ±10 % | 4,5 | TTL | 20 / −2 |
| 74ALS | TTL Schottky | 5 ±10 % | 4,5 | TTL | 20 / −2 |
| 74C | CMOS | 3–15 | 60 | CMOS | 0,36 / −0,36 |
| 74HC | CMOS | 2–6 | 15 | CMOS | 4 / −4 |
| 74HCT | CMOS | 5 ±10 % | 15 | TTL | 8 / −4 |
| 74AHC | CMOS | 2–5,5 | 5,5 | TTL | 8 / −8 |
| 74AC | CMOS | 2–6 | 8 | CMOS | 24 / −24 |
| 74ACT | CMOS | 5 ±10 % | 8 | TTL | 24 / −24 |
| 74LVT | BiCMOS | 2,7–3,6 | 4,1 | TTL | 32 / −20 |
| 74LV | CMOS | 2,7–3,6 | 18 | TTL | 6 / −6 |
| 74LVC | CMOS | 2–3,6 | 6 | TTL | 24 / −24 |
| 74ALVC | CMOS | 1,65–3,6 | 3 | — | 24 / −24 |
| 74LVX | CMOS | 2–3,6 | 9,7 | TTL | 4 / −4 |
| 74AUC | CMOS | 0,8–2,7 | 2 | — | 9 / −9 |

**No basta para simular.** La página no da los umbrales (VIL/VIH), ni
VOL/VOH, ni la corriente de entrada, ni qué entradas toleran 5 V más allá de
una nota; y da a la 74AS y a la 74ALS **las mismas cifras**. Contrastada con
los datasheets de TI (§3.1), la fila de la ALS no es la suya (su IOL es de
8 mA, no de 20, y su tpd máximo de 11 ns), la HCT tiene una IOL de 4 mA y no
de 8, y los niveles de la AHC son CMOS, no TTL (los TTL son los de la AHCT). La ficha de verdad sale de las
hojas de datos (fase L0), con estas columnas:

| Campo | Para qué | De dónde |
| :--- | :--- | :--- |
| `vcc_min`, `vcc_max` | Fuera de rango: alarma, y las salidas sin garantía | Hoja de datos |
| `vil`, `vih` | El umbral de entrada: fijo (familias TTL y las «T» CMOS: 0,8 y 2,0 V) o proporcional a VCC (HC, AC: 30 % y 70 %) | Hoja de datos, por VCC |
| `histeresis` | Solo en las entradas Schmitt (7414, 74132), que son de la FUNCIÓN | Hoja de datos de la función |
| `vol`/`iol`, `voh`/`ioh` | La Rout de la salida, a nivel bajo y a nivel alto por separado: el tótem TTL es **asimétrico** (fuerte abajo, débil arriba); el CMOS, casi simétrico | Hoja de datos |
| `iil`, `iih` | La corriente de entrada. En TTL es lo que hace el fan-out y lo que pone a 1 una entrada al aire; en CMOS, despreciable | Hoja de datos |
| `tolera_5v` | Si una entrada por encima de VCC es normal (LVC, LVX, LVT) o mete corriente por el diodo de protección (alarma) | Hoja de datos |
| `tpd` | El retardo, para el modelo de §5.4 | Hoja de datos, a la VCC y la carga típicas |

Con esto **salen solos** los casos que interesan en un laboratorio: una salida
LS no llega al VIH de un HC a 5 V (de ahí que existan las HCT), una entrada
HC al aire queda indeterminada y una LS lee un 1, un LVC acepta 5 V en la
entrada y un HC a 3,3 V no.

**Lo que es de la función y no de la familia**: colector abierto (7401, 7403,
7405, 7406…), tres estados (74125, 74126, 74244…), entradas Schmitt (7414,
74132), buffers de alta corriente (7406, 7407). Van en la ficha de la función,
no aquí.

### 3.1 La ficha de L0

**Hecha el 03-12-2026** para las ocho familias de un laboratorio. Dos clases
de fichero, como el resto de la biblioteca:

* **La transcripción**, `src/biblioteca/fuentes/ti/logica/SN74xx00.datos`: las
  características eléctricas del datasheet de TI del **00 de cada familia**
  (el 00 es el que existe en todas, y la parte eléctrica es de la familia,
  no de la función), fila a fila, con su condición de prueba y el documento
  y la revisión. **Transcrita a mano**, no extraída, y **contrastada fila a
  fila** con los PDF de `doc/refs/logica/`
  (`biblioteca/herramientas/descarga_logica.py` los baja). Los PDF traen
  erratas —una unidad equivocada en el HC00, un VIH por debajo del VIL en el
  AC00, filas con el nombre cambiado—: cada `.datos` dice en su cabecera cuál
  y qué se toma, y `doc/fuentes.md` §5 las reúne.
* **La ficha de modelo**, `fuentes/ti/logica/familias.modelo`, que **no se
  edita a mano**: la escribe `biblioteca/herramientas/deriva_familias.py` a
  partir de los `.datos` (`--comprueba` dice si está al día). Es lo que leerá
  la pieza `Logica` en L1, convertido en una tabla C++ como
  `perfiles_conector.h`.

**Las reglas de la derivación.** Todo es el **peor caso garantizado** en el
rango de temperatura del SN74, salvo el retardo:

| Qué | Regla |
| :--- | :--- |
| Umbrales | VIL y VIH de la tabla, tal cual; entre los dos, X. Fijos en las familias TTL, HCT y ACT (0,8 y 2,0 V); por filas de VCC en HC, AC, AHC y LVC, interpolando en línea recta |
| Salida CMOS | Thevenin {VCC, R_alta} y {0, R_baja}, de la fila de **más** corriente de cada VCC: R_baja = VOL/IOL, R_alta = (VCC − VOH)/\|IOH\| |
| Salida TTL, baja | Como la CMOS |
| Salida TTL, alta | Un seguidor de emisor, que no llega a VCC: {VCC − caída, R}. LS: caída = 5 − VOH típica (3,4 V), R = (VCC máx − caída)/\|IOS mín\|. ALS (sin VOH típica): caída = 2 (VOH mín = VCC − 2), R de la fila de IO a VO = 2,25 V |
| Entrada TTL | {VCC − 0,7, R}, con R = (VCC − 0,7 − 0,4)/\|IIL\|: da IIL a 0,4 V. Reproduce el fan-out y deja a 1 una entrada al aire. A nivel alto saca corriente cuando la de verdad mete IIH (20 µA): el error cae del lado del 1 y no cambia el nivel |
| Entrada CMOS | Sin carga (II, de microamperios) |
| Tolera | Si el máximo de VI es una tensión fija y no «VCC»: AHC y LVC (5,5 V), LS y ALS (7 V) |
| Retardo | tPLH y tPHL por separado, una fila por cada VCC de la hoja, con CL = 50 pF si la hoja la da (o la carga más cercana); el típico de cada uno, y sin típico (solo la ALS), el máximo, y se dice. La pieza interpola en VCC entre las filas (§12) |

**El resultado**, a la VCC nominal:

| Familia | Doc. TI | VCC | VIH / VIL | R_baja | Salida alta | Entrada | Tolera | tPLH / tPHL |
| :--- | :--- | :--- | :--- | ---: | :--- | :--- | :---: | ---: |
| LS | SDLS025D | 4,75–5,25 | 2,0 / 0,8 | 62,5 Ω | VCC − 1,6 V, 182 Ω | 9,75 kΩ | sí | 9 / 10 ns (15 pF) |
| ALS | SDAS187A | 4,5–5,5 | 2,0 / 0,8 | 62,5 Ω | VCC − 2 V, 41,7 Ω | 39 kΩ | sí | 11 / 8 ns (máx.) |
| HC | SCLS181H | 2–6 | 3,50 / 1,50 | 76 Ω | VCC, 152 Ω | — | no | 9 / 9 ns (4,5 V) |
| HCT | SCLS062F | 4,5–5,5 | 2,0 / 0,8 | 82,5 Ω | VCC, 165 Ω | — | no | 11 / 11 ns (4,5 V) |
| AC | SCAS524G | 2–6 | 3,50 / 1,50 | 18,3 Ω | VCC, 30,8 Ω | — | no | 6 / 4,5 ns |
| ACT | SCAS523F | 4,5–5,5 | 2,0 / 0,8 | 18,3 Ω | VCC, 30,8 Ω | — | no | 5,5 / 4 ns |
| AHC | SCLS227M | 2–5,5 | 3,50 / 1,50 | 55 Ω (4,5 V) | VCC, 87,5 Ω (4,5 V) | — | sí | 5,2 / 5,2 ns |
| LVC | SCAS279U | 1,65–3,6 | 2,0 / 0,8 (3,3 V) | 22,9 Ω (3 V) | VCC, 33,3 Ω (3 V) | — | sí | 3,5 / 3,5 ns |

(En HC, las R a 5 V son interpolaciones entre las filas de 4,5 y 6 V; las
demás, las de la fila. `familias.modelo` lleva todas las filas.)

**Lo que dice ya, hecho a mano con estos números** —serán pruebas de L1—:

| Caso | Con la ficha | En la práctica |
| :--- | :--- | :--- |
| LS → HC a 5 V | El 1 de la LS es 3,4 V; el VIH del HC a 5 V, 3,5 V: **X** | Por eso existe HCT |
| LS → HCT | 3,4 V > 2,0 V: 1 | Funciona |
| Una LS a nivel bajo con 10 y con 20 entradas LS | 0,26 V y 0,49 V: 0 | El fan-out de 20 de la hoja (8 mA / 0,4 mA) |
| Una LS a nivel alto con 10 entradas LS | 3,54 V: las entradas tiran hacia arriba | Real: algo por debajo de 3,4 V. El error de la entrada TTL, del lado del 1 |
| Un HC a 5 V, a nivel bajo, con 10 entradas LS | 0,31 V: 0 | Funciona |
| Un LVC a 3,3 V → HC a 5 V | 3,3 V < 3,5 V: **X** | El problema clásico al bajar de 5 a 3,3 V |
| 5 V → entrada LVC o AHC a 3,3 V | Tolera | Para eso están |
| 5 V → entrada HC a 3,3 V | **Alarma**: VI > VCC sin tolerancia | Corriente por el diodo de protección |
| Entrada HC al aire / entrada LS al aire | X / 1 | Lo esperado |

**Una salvedad de modelo.** Con los umbrales garantizados, una mezcla que en
la mesa suele funcionar (LS → HC, con un HC concreto que conmuta a 2,5 V) aquí
da X. Es lo que se quiere enseñar, pero puede sorprender: L1 añade un atributo
`umbral="tipico"` en la pieza, que conmuta en VCC/2 (CMOS) o en 1,4 V (TTL),
para quien quiera ver el comportamiento de un chip medio en vez del peor.

## 4. Las funciones, por niveles

### 4.1 Los cuatro niveles

| Nivel | Qué | Ejemplos | Cómo se describe | Referencias | Coste |
| :--- | :--- | :--- | :--- | ---: | :--- |
| **A** | Puertas | 00, 02, 04, 08, 10, 11, 20, 21, 27, 30, 32, 86, 266, 14, 132, y sus colector abierto (01, 03, 05, 06, 07, 09, 12…); buffers tri-estado 125, 126 | (función, n.º de entradas, negada, tipo de salida, Schmitt) × puertas por chip, más la patilla de cada pin. **Una sola clase y una tabla** | ~50 | Bajo |
| **B** | Combinacional MSI | 42, 85, 138, 139, 147, 148, 151, 153, 157, 158, 181, 244, 245, 280, 283, 541 | Una ecuación por salida sobre las entradas, con sus *enable* y su tipo de salida. **Un evaluador de expresiones** | ~30 | Medio |
| **C** | Secuencial | 74, 75, 107, 109, 112, 164, 165, 173, 174, 175, 273, 299, 373, 374, 573, 574, 595, 161, 163, 191, 193, 393, 4017, 4040 | Estado, flancos, clear y preset asíncronos, carga paralela. Un motor de primitivas (biestable D y JK, latch, desplazamiento, contador) y **una clase fina por chip** que las cablea | ~40 | Medio-alto |
| **D** | Los raros | 121, 123 (monoestables RC), 4046 (PLL), 4051–4053 y 4066 (conmutadores analógicos), 47, 247, 4511 (7 segmentos), 189 (RAM) | Uno a uno | — | Alto, pieza a pieza |

**A, B y lo común de C son unas 120 referencias** y cubren casi todo lo que
se monta en unas prácticas de electrónica digital. «Todos los chips de todas
las familias» no es un objetivo: la serie tiene cientos de números, cada
familia tiene **su propio subconjunto** (en AUC o LVT hay pocas funciones; las
de una y dos puertas, `1G` y `2G`, son otro catálogo), y no hay un catálogo
legible por máquina de qué combinación existe. Hace falta una **matriz curada**
—qué familias tiene cada función—, sacada de las guías de selección de los
fabricantes. Una combinación que no existe es un aviso, no un error: sirve
para un «¿y si…?».

Los conmutadores analógicos del nivel D merecen nota: no son «leo una entrada,
pongo una salida», sino **una resistencia entre dos nodos**, en los dos
sentidos. El `AnalogNet` no tiene ese elemento; se puede aproximar con dos
drivers que se miran con `voltage_excluding()`, pero converge a pasos y hay
que estudiarlo aparte.

### 4.2 La ficha de una función

La ficha de los niveles A y B es **datos**; la del C, datos para los pines y
código para el comportamiento. Una forma posible, en la biblioteca:

```xml
<funcion ref="00" titulo="4 × NAND de 2 entradas" patillas="14" vcc="14" gnd="7"
         familias="74 LS ALS S F HC HCT AC ACT AHC LV LVC">
  <puerta tipo="nand" entradas="1A:1 1B:2" salida="1Y:3"/>
  <puerta tipo="nand" entradas="2A:4 2B:5" salida="2Y:6"/>
  <puerta tipo="nand" entradas="3A:9 3B:10" salida="3Y:8"/>
  <puerta tipo="nand" entradas="4A:12 4B:13" salida="4Y:11"/>
</funcion>

<funcion ref="138" titulo="Decodificador de 3 a 8" patillas="16" vcc="16" gnd="8" ...>
  <entrada nombre="A" patilla="1"/> ...  <entrada nombre="G2A" patilla="4" activa="baja"/> ...
  <salida nombre="Y0" patilla="15" activa="baja" si="G1 & !G2A & !G2B & !C & !B & !A"/> ...
</funcion>

<funcion ref="595" titulo="Registro de desplazamiento de 8 bits con latch" patillas="16"
         vcc="16" gnd="8" modelo="Hc595" ...>
  <entrada nombre="SER" patilla="14"/> <reloj nombre="SRCLK" patilla="11"/> ...
  <salida nombre="QA" patilla="15" tres_estados="OE"/> ...
  <interno nombre="SR" bits="8" titulo="desplazamiento"/>
  <interno nombre="ST" bits="8" titulo="almacen"/>
</funcion>
```

La misma ficha da la pieza (§5), su ayuda (`doc/parts.md`) y su dibujo (§6).
**Los nombres de los pines, los de TI** (`SRCLK`, `RCLK`, `SRCLR`), con los de
Nexperia como alias (`SHCP`, `STCP`, `MR`): los dos aparecen en los tutoriales.

## 5. Cómo encaja en `mcu-sim`

### 5.1 La pieza: el chip entero

```xml
<componente tipo="Logica" id="U1" ref="74HC00">
  <pin nombre="vcc" nodo="5V"/> <pin nombre="gnd" nodo="GND"/>
  <pin nombre="1A" nodo="PA0"/> <pin nombre="1B" nodo="PA1"/> <pin nombre="1Y" nodo="n1"/>
  ...
</componente>
```

* **Un chip, una pieza** (`U1`), como en un esquema. Las puertas de un 7400
  no son piezas aparte: se cablean por sus pines. Un pin sin `<pin>` es un
  pin al aire, que es justo el caso que hay que poder ver (§5.3).
* `ref="74HC00"` se parte en familia (`HC`) y función (`00`); se puede dar
  por separado (`familia="HC" funcion="00"`) para un «¿y si fuera LS?».
* **La alimentación cuenta**: VCC sale del nodo de `vcc`, no de un atributo.
  Un chip sin tensión tiene las salidas en alta impedancia, y uno fuera de su
  rango lo dice con una alarma.
* Una clase `Logica` cubre A y B; las del C, una clase por chip sobre las
  primitivas. Todas comparten la parte eléctrica de la familia.

### 5.2 El modelo eléctrico de un pin

* **Salida**: un driver con {VCC, Rout_alta} o {0, Rout_baja}, de la ficha de
  la familia; tres estados es `set_hiz()`; colector abierto, solo el bajo.
* **Entrada CMOS**: lee el nodo y no lo carga. VIL < V < VIH, o el nodo al
  aire, es **X**.
* **Entrada TTL**: lee el nodo y **lo carga** con un driver que reproduce IIL
  (la corriente que la entrada saca a nivel bajo). Es lo que hace que diez
  entradas LS carguen una salida, y que una al aire lea 1; el valor es «1 con
  aviso», porque en una placa de verdad eso es ruido esperando a pasar.
* **Validaciones**, con las alarmas que ya conoce la ventana: VCC fuera de
  rango, una entrada por encima de VCC en una familia que no lo tolera, dos
  salidas push-pull en el mismo nodo (la validación del netlist ya lo ve), una
  salida de colector abierto sin pull-up ni `nodo_bus`.

### 5.3 Los observables: un nivel por pin

**Uno por terminal**, con el nombre del pin (`1A`, `1Y`, `SER`), y **uno por
bit interno** que valga la pena ver (`SR0`…`SR7` y `ST0`…`ST7` en un 595,
`Q0`…`Q3` en un contador). Un 0/1 se queda corto en tres casos, y los tres son
los que se quiere enseñar:

| Valor | Qué es | Cuándo |
| :---: | :--- | :--- |
| 0, 1 | El nivel | Lo normal |
| X | Indeterminado | Entre VIL y VIH; una entrada CMOS al aire; dos salidas en conflicto; una salida cuya entrada es X |
| Z | Alta impedancia | Una salida tri-estado deshabilitada; un chip sin tensión |
| ≈ | Conmutando | Ha cambiado más de una vez en el último 1/60 s simulado |

**El último hace falta por la frecuencia de muestreo.** La ventana recibe
muestras a 60 Hz simulados: un reloj de 1 MHz en un 74393 se vería como bits
congelados o aleatorios. Con «≈» se ve que hay actividad. Para que la
consulta siga siendo pura (`part_base.h`: `valor_observable` no mueve el
modelo), la pieza guarda el instante de sus dos últimos cambios por pin y
decide al consultar.

**La codificación**: un observable de 0 a 4, entero, con la unidad
`nivel` (0, 1, X = 2, Z = 3, ≈ = 4). La ventana sigue sin saber qué es un
7400: sabe pintar un observable de unidad `nivel`, igual que sabe pintar uno
en mA. Es una decisión de §9.

### 5.4 El retardo

Cada puerta (o cada salida de un bloque) es un proceso sensible al
`value_changed_event()` de sus entradas, que calcula y programa la salida a
**t + tpd** con un `sc_event` notificado con retardo. El retardo es
**inercial**: si la entrada vuelve antes de que venza, se cancela, que es lo
que filtra un pico más corto que tpd en una puerta de verdad.

* **Importa poco** en la mayoría de los montajes y **mucho** en tres: los
  contadores asíncronos (7493, 74393), donde los bits se ponen uno detrás de
  otro y un decodificador detrás ve estados falsos; los pulsos sacados de un
  retardo (la XOR con su propia entrada retrasada); y los lazos.
* **Los lazos necesitan tpd > 0.** Un biestable SR de dos NAND cruzadas es
  estable, pero con retardo cero el kernel lo resolvería en ciclos delta sin
  fin al cambiarlo. Con el retardo, funciona.
* **Riesgo de coste**: un anillo de tres inversores de un 74AC04 oscila a
  1/(6·tpd), decenas de MHz: decenas de millones de sucesos por segundo
  simulado. No es un error —el circuito oscila—, pero la simulación se
  arrastra. Hace falta un aviso y, quizá, un tpd mínimo configurable.

### 5.5 Lo que cuesta en `mcu-sim`

| Qué | Dónde |
| :--- | :--- |
| La ficha de las familias | `biblioteca/fuentes/ti/logica/` (L0, hecha: §3.1), y la tabla C++ que sale de ella, `parts/logica_tabla.h` (L1) |
| Las fichas de las funciones y la matriz de qué existe | `biblioteca/fuentes/ti/logica/funciones.xml` (L1: las del nivel A; la matriz, pendiente) |
| La parte eléctrica de un pin de familia; la pieza `Logica` (A y B); el evaluador de expresiones | `parts/logica.h` (L1: A; el evaluador es L4) |
| Las primitivas secuenciales y un chip por clase (C) | `parts/logica_sec.h` |
| `REGISTRA_PARTE(Logica, …)`, con la ayuda generada de la ficha | `parts/netlist_parts.h` |
| Pruebas: tablas de verdad exhaustivas de cada función del nivel A y B, en dos familias; los casos de §3 (LS → HC, HCT, LVC con 5 V, entrada al aire); colector abierto con pull-up; el SR de dos NAND; el 595 contra su cronograma | `verif/prueba_logica.cpp`, `make logica` (L1: las del nivel A, en las ocho familias) |
| La documentación | `doc/parts.md` (la pieza), `doc/todo.md` (lo que no hace) |

## 6. Los dibujos

### 6.1 Dos generadores

Los dibujos salen **de la misma ficha** que la pieza, con un guion como los
de `placas/`. La muestra es `doc/logica_7400/dibuja_logica.py`:

1. **Las puertas, con su símbolo de forma distintiva** (ANSI/IEEE 91): AND,
   OR, XOR y buffer, la burbuja de la negación, el glifo de Schmitt y el rombo
   del colector abierto. El número de entradas es un parámetro: con más de
   tres, el cuerpo crece. Un chip de cuatro puertas sale en una rejilla de
   dos por dos.
2. **Un bloque rectangular genérico** para todo lo demás (al estilo de IEC
   60617-12): los pines a la izquierda y a la derecha con su nombre dentro,
   el triángulo de reloj, la burbuja de lo activo a nivel bajo, el triángulo
   de las salidas de tres estados y, dentro, **las casillas de los bits
   internos**. Con esto, cualquier chip de la biblioteca tiene dibujo desde el
   primer día, aunque luego se le haga uno a mano.

La familia no cambia el dibujo; solo el rótulo. La misma función en LS y en
HC es el mismo SVG.

### 6.2 La muestra

El 74HC00, con unos valores de ejemplo pintados como los pintaría la ventana
—1 en verde, 0 en azul, X en rojo—. La cuarta puerta tiene la entrada 4A al
aire: en CMOS, X; y una NAND con una entrada X y la otra a 1 da X:

![74HC00 con valores de ejemplo](logica_7400/74hc00_muestra.svg)

El 74HC595, con los dos registros por dentro. Las salidas QA…QH son el
almacén; QH' es el último bit del registro de desplazamiento:

![74HC595 con valores de ejemplo](logica_7400/74hc595_muestra.svg)

Sin valores —lo que viajaría con la placa— están `74hc00.svg` y `74hc595.svg`.
Y, para ver que el mismo código hace las otras puertas: `74hc02.svg` (NOR),
`74ls03.svg` (NAND de colector abierto), `74hct86.svg` (XOR) y `74hc132.svg`
(NAND Schmitt).

### 6.3 Los ids

| id | Qué es | Qué hace la ventana |
| :--- | :--- | :--- |
| `U1` | El marco del chip: la pieza | Nada (`ninguno`); el menú contextual de la pieza |
| `U1.1A`, `U1.SER` | El **hilo** de un terminal: un rectángulo fino | Lo colorea con su nivel y escribe el valor **encima** |
| `U1.SR0`…`U1.SR7` | Un **bit interno**: una casilla | Escribe el valor **dentro**, con el fondo del color |
| `J1.1`…`J1.14` | La punta del hilo: la patilla del DIP, como pin de conector | Engancha las líneas de un `<sistema>` |

La regla es **`<pieza>.<observable>`**: el mismo id para un pin que para un
bit interno, y la ventana decide si escribe encima o dentro por la forma de
la caja. Dos detalles: el nombre del pin sigue a la pieza, así que `1A`, que
no vale como id, sí vale como `U1.1A`; y lo que tampoco vale en un id se
cambia (`QH'` es `U1.QHp`).

### 6.4 Dónde vive el dibujo

Hoy un dibujo es **de una placa**. Para un chip suelto hay dos caminos, y no
se excluyen:

* **Una placa por chip** (`placas/logica/74hc00.xml` y su SVG): un `Conector`
  `J1` con las patillas del DIP y la pieza `Logica` cableada a él. Se monta en
  un `<sistema>` como cualquier módulo, y **las líneas entre placas que ya
  pinta la ventana** unen los hilos de los símbolos: un esquema lógico de
  varios chips sale sin nada nuevo. Es el que se ve en la muestra (los
  cuadraditos dorados son `J1.n`).
* **Fragmentos** (un `<g>` por chip) que el guion de una placa más grande
  —un entrenador digital con varios chips— coloca en su dibujo. Va después.

## 7. Lo que cuesta en `mcu-sim-gui`

Si el nivel se declara como un observable normal (§5.3), **la ventana sigue
sin conocer ningún chip**. Lo nuevo es **un efecto**, `nivel`, que se aplica
por la regla de §6.3 sin tabla de enlaces: a cada observable de unidad
`nivel` de una pieza, el elemento `<pieza>.<observable>` del dibujo. Colorea
la caja y escribe 0, 1, X, Z o ≈, encima si es un hilo y dentro si es una
casilla, con una leyenda de los colores en la pestaña. Solo necesita la caja
del elemento (`boundsOnElement()`), como el `display`. La entrada de un pin
se puede dejar para más adelante: un clic que la fuerce a 0 o a 1 sería un
mando nuevo, y no hace falta para empezar.

En `mcu-sim-gui` habría que documentarlo en su `doc/analisis-uso-ilustraciones.md`
(el efecto) y en la guía de usuario.

## 8. Por fases

| | Qué | Se comprueba con |
| :--- | :--- | :--- |
| L0 | La ficha de las familias contra las hojas de datos (umbrales, VOL/VOH, IIL, tolerancia a 5 V, tpd), empezando por las ocho de un laboratorio: LS, ALS, HC, HCT, AC, ACT, AHC y LVC. Las fuentes, en `doc/fuentes.md` | Una tabla revisada. **Hecha** (§3.1), transcrita a mano y contrastada con los PDF |
| L1 | La pieza `Logica` con el nivel A: puertas, colector abierto, Schmitt y tri-estado (125, 126); la parte eléctrica de la familia; el retardo inercial; el observable `nivel` | Las tablas de verdad, exhaustivas; LS → HC falla y LS → HCT no; LVC con 5 V; entrada al aire; el SR de dos NAND. **Hecha** (§10) |
| L2 | `dibuja_logica.py` en la biblioteca, desde las fichas; una placa por chip; el grupo de `make gui-sistema` que comprueba que cada terminal y cada bit interno tienen su elemento | Los dibujos del nivel A, completos. **Hecha** (§11) |
| L3 | En `mcu-sim-gui`: el efecto `nivel` y el «≈» | Píxeles, con muestras falsas; la prueba cruzada con un 7400 en un `<sistema>`. **Hecha** (§15) |
| L4 | El nivel B: el evaluador de expresiones y sus fichas | Tablas de verdad, exhaustivas. **Hecha** (§16) |
| L5 | El nivel C: las primitivas y los chips | Cada chip contra el cronograma de su hoja de datos; el 393 con un decodificador detrás, para ver los estados falsos. **Hecha** (§17), con las primitivas en la ficha y no en una clase por chip |
| L6 | Del nivel D, lo que se pida: el 7447 o el 4511 con un display de 7 segmentos, el 123 con su R y su C | Pieza a pieza. Para los displays de 7 segmentos y los contadores BCD, analizada en §18 y **hecha** (§19), salvo el LCD estático del 4543 |

L1 a L3 ya dan algo que enseñar: puertas de cualquier familia, mezcladas, en
un sistema con un MCU, con los bits sobre los hilos.

## 9. Lo que hay que decidir

**Decidido el 03-12-2026: todo como se recomienda aquí.**

* **Pieza = chip**, con un dibujo por chip en su propia placa (§6.4).
  Recomiendo esto, y los fragmentos para después.
* **Cómo se codifica el nivel**: un observable de 0 a 4 con unidad `nivel`
  (§5.3), o dos observables por pin (el bit y un «válido»). Recomiendo lo
  primero: un observable por pin, y la ventana sin casos especiales.
* **Las fichas, en XML en la biblioteca o en C++.** Recomiendo XML para A y B
  —son datos, y de ellos salen la ayuda y el dibujo— y C++ para el
  comportamiento del nivel C.
* **Qué familias primero.** Recomiendo las ocho de L0.
* **El retardo, siempre o a petición.** Recomiendo siempre, con el tpd de la
  familia, y un `tpd="0"` para quien quiera la lógica ideal (con aviso si hay
  lazos).
* **Los nombres de los pines**: los de TI, con los de Nexperia como alias.

## 10. Lo hecho en L1

**03-12-2026.** La pieza `Logica` del nivel A, tal como la describen §5.1 a
§5.4, con las decisiones de §9. La referencia de uso está en `doc/parts.md`
§4.27; aquí, lo que se decidió al hacerla y no estaba escrito.

**Dónde está cada cosa.**

| Qué | Dónde |
| :--- | :--- |
| Las funciones del nivel A, con su patillaje | `src/biblioteca/fuentes/ti/logica/funciones.xml`: 00, 02, 03, 04, 05, 08, 10, 11, 14, 20, 27, 32, 86, 125, 126 y 132. El patillaje, de la hoja HC de TI de cada una, leída el 03-12-2026 (`doc/fuentes.md` §5) |
| La tabla de C++ | `src/parts/logica_tabla.h`, **generada** por `biblioteca/herramientas/genera_logica.py` desde los `.datos` y `funciones.xml`, con las reglas de `deriva_familias.py` (se importan, no se copian). `make biblioteca-logica` la regenera; `make biblioteca-comprueba` mira que esté al día |
| La pieza | `src/parts/logica.h`, y su ficha y su creador en `parts/netlist_parts.h` |
| La prueba | `src/verif/prueba_logica.cpp`, `make logica`: 40 comprobaciones (44 desde §12), entre ellas 2272 combinaciones de entradas (las 16 funciones en las 8 familias). En el CI, en el trabajo `linux` |
| La biblioteca de `mcu-sim-build` | `Logica.pieza.xml` y `Logica.forma.xml`, con el generador `logica`: su dibujo depende de `ref`, como el de un `Conector` de sus filas |

**Las patillas, por número o por nombre.** La ficha las declara como las de
un conector, `1..N o su nombre`: `<pin nombre="3">` y `<pin nombre="1Y">` son
la misma, con el nombre de la hoja de TI, en mayúsculas. Es lo que deja que
el XML de una placa por chip (L2) suelde las patillas del DIP por número.

**Las decisiones pequeñas**, que el análisis no fijaba:

* **Una salida X se pone a VCC/2** con la R de nivel bajo. Una salida real
  con la entrada en la banda prohibida está en algún sitio de en medio; así
  la X llega a quien esté detrás y se ve.
* **Apagado** es VCC por debajo de la mitad de la mínima de la hoja: las
  salidas en Z y las entradas TTL sin carga. Por encima, funciona aunque
  esté fuera de rango, y lo dice.
* **Las Schmitt** suben en VIH y bajan en VIL de la familia, y entre los dos
  conservan el nivel: sin X. La histéresis propia del 14 y del 132 (en el
  HC14 a 4,5 V, VT+ hasta 3,13 V y VT− desde 0,9 V) es más ancha por abajo;
  queda para cuando se transcriban sus hojas.
* **`umbral="tipico"`**: un punto, VCC/2 en CMOS y 1,4 V en TTL y en las
  «T»; las Schmitt, a 0,56 y 0,36 VCC (los típicos del HC14 a 4,5 V a 25 °C).
* **El retardo** era uno por familia, el mayor de tPLH y tPHL, sin escalar
  con VCC. Desde el 03-12-2026 son dos e interpolados en VCC: §12.
* **La sobretensión** avisa una vez por chip (SC_REPORT_WARNING), y el
  observable sigue el estado.

**Lo que queda del nivel A**, para cuando haga falta: la matriz de qué
función existe en qué familia (hoy se puede pedir un 74LVC132), el 01, 07,
09, 12, 21, 30 y 266 (no se transcribieron sus hojas) y el consumo del chip
en su VCC.

## 11. Lo hecho en L2

**03-12-2026.** Una placa por chip, con el dibujo de su función, como
proponían §6.3 y §6.4.

| Qué | Dónde |
| :--- | :--- |
| El generador | `src/biblioteca/herramientas/dibuja_logica.py`: lee `funciones.xml` y escribe, por función y familia, la placa y su dibujo. Por omisión, la familia HC; `--familias HC,LS` para otras. `--comprueba` dice si lo versionado está al día |
| Las placas | `src/placas/logica/74hc00.xml` … `74hc132.xml`, 16, cada una con su `.svg`. **Generadas**, y versionadas: `make biblioteca-logica` las rehace y `make biblioteca-comprueba` las mira |
| Un ejemplo | `src/placas/logica_banco.xml`: el 74HC00 en un `<sistema>` con una fuente de 5 V, dos pulsadores en 1A y 1B, un LED en 1Y y las otras entradas a masa |
| La comprobación | C24 de `make gui-sistema`: al día con `funciones.xml`, una placa por función, cada una valida sin un aviso y con su dibujo, cada dibujo con `U1`, `J1`, las 14 `J1.n` y el `U1.<patilla>` de cada señal; el banco valida, enciende su LED, y el catálogo de la ventana da los 15 observables del chip |

**La placa** es un `Conector` `J1` de 14 patillas —por su número: un nombre
de pin de conector tiene que empezar por letra, y `1A` no— y la `Logica`
`U1` soldada a sus nodos, `J1.1` … `J1.14`. Las NC no se sueldan, pero sí
salen en el conector y en el dibujo. No lleva alimentación: un chip suelto no
la tiene, y quien lo monte la pone, como en `logica_banco.xml`.

**El dibujo** es el de la muestra de §6, con lo que le faltaba: la entrada
de habilitación de los 125 y 126, por arriba, con su burbuja si es activa a
nivel bajo; las patillas NC y las de alimentación, abajo, para que el
conector esté entero; y el conector como grupo, `J1`, con sus patillas
dentro. Lo que la ventana pintará sobre `U1.<patilla>` es la fase L3.

**Lo que no hace:** las placas de otras familias no se versionan (se generan
con `--familias`, o cambiando el `ref=`; el dibujo solo cambia de rótulo); el
dibujo de bloque para los niveles B y C (el del 595 de la muestra de §6) llega
con L4 y L5.

## 12. tPLH y tPHL, interpolados en VCC

**03-12-2026**, tras L2. Hasta aquí la pieza tenía un retardo por familia, el
mayor de los dos sentidos a la VCC nominal. Ahora:

* **Los `.datos` guardan los dos sentidos** en cada fila de la tabla de
  conmutación: `tpd VCC CL tPLH_tip tPLH_max tPHL_tip tPHL_max`, contrastados
  otra vez con los PDF. Donde la hoja da un solo `tpd` —HC y HCT lo definen
  como «el mayor de tPLH y tPHL», y la LVC da uno— se toma para los dos.
* **`familias.modelo` y `logica_tabla.h` llevan una fila por VCC**: el típico
  de cada sentido con la carga más cercana a 50 pF (en la LVC, 30 pF a 1,8 y
  2,5 V, que es la que da la hoja), y en la ALS, sin típico, el máximo.
* **La pieza elige por el sentido** del cambio que programa: tPLH al ir a 1,
  tPHL al ir a 0, y el mayor de los dos al ir a Z o a X. **Interpola en
  VCC** entre las filas, con la VCC del momento en que programa el cambio, y
  fuera de ellas se queda con la más cercana. `tpd=` sigue valiendo para los
  dos; `tplh()`, `tphl()` y `tpd()` (el mayor) los dicen desde C++.
* **Lo que se mueve**: el HC a 5 V tarda 8,67 ns (entre 9 a 4,5 V y 8 a 6 V),
  no 9; a 3 V, 30,6 ns. La LS sube en 9 ns y baja en 10; la AC a 5 V, 6 y
  4,5; la ACT, 5,5 y 4; la ALS, 11 y 8.
* **La prueba**: el grupo 3 de `make logica` mide los dos sentidos en LS, AC
  a 5 y a 4,15 V (a medio camino de sus filas) y HC a 5 y a 3 V, contra la
  tabla, con un sondeo de 10 ps. 44 comprobaciones.

## 13. Lo que haría falta para dos ampliaciones

> La primera se ha resuelto de otra manera, sin datos de función: con los
> `<retardo>` por pin de §14, que el usuario escribe. Lo de aquí queda para
> cuando se transcriban las hojas de las funciones de tres estados.

**Los tiempos de habilitación** (tPZH, tPZL, tPHZ, tPLZ) de los 125 y 126, o
de cualquier salida de tres estados:

1. **Los datos son de la función, no de la familia**: el 00 no tiene
   habilitación. Haría falta una hoja por función y familia (el SN74HC125, el
   SN74LS125...) y, con ella, un `.datos` de función —`SN74HC125.datos`— con
   una línea nueva, `hab VCC CL tPZH tPZL tPHZ tPLZ` (típico y máximo de
   cada uno), y, si se quiere, sus propios tPLH y tPHL de datos. La pieza
   seguiría con los del 00 cuando no haya hoja de la función.
2. **La tabla** llevaría una lista de (familia, función) con sus filas de
   habilitación (y de retardo propio); `genera_logica.py` la escribiría como
   las demás.
3. **En `logica.h`, el retardo dependería de dónde viene la salida y a dónde
   va**: de Z a 1, tPZH; de Z a 0, tPZL; de 1 a Z, tPHZ; de 0 a Z, tPLZ; entre
   0 y 1, tPLH o tPHL; con X por medio, el mayor. Hoy `retardo_a()` solo mira
   a dónde va; pasaría a mirar también `aplicado_`, que ya está. El retardo
   inercial no cambia.
4. **La prueba** mediría los cuatro en un 74HC125 contra su hoja.

Es poco código; lo que cuesta es transcribir y contrastar las hojas de cada
función de tres estados en cada familia.

**Una familia del usuario**, con sus umbrales, corrientes y retardos. Dos
maneras, que se pueden tener las dos:

* **Por pieza, con atributos que pisan la familia**: `vih=`, `vil=`,
  `r_alta=`, `r_baja=`, `caida=`, `r_entrada=` (o `iil=`), `tplh=`, `tphl=`,
  `vcc_min=`, `vcc_max=`, `vi_max=`... Cada uno, un valor, sin depender de
  VCC. Cambia la ficha y el creador (`netlist_parts.h`), `OpcionesLogica` y
  los sitios de `logica.h` que leen la familia, con sus errores (VIH por
  encima de VIL, R mayores que 0...). Es lo más barato, y sirve para un «¿y
  si esta salida fuera más débil?».
* **Una familia entera, con el formato de la biblioteca**: un `.datos` del
  usuario junto a su placa, `familia="mi_familia.datos"` (o un
  `<familia_logica>` dentro del XML, con las mismas líneas). Tiene filas por
  VCC, como las de TI, y se interpola igual. Hace falta: (1) leer el `.datos`
  en C++ —hoy solo lo lee Python— y pasar a C++ las reglas de
  `deriva_familias.py` (umbrales, Thevenin de salida, entrada TTL, retardos;
  unas 150 líneas); (2) que la familia deje de ser solo una tabla estática:
  `Logica` guarda hoy una referencia a una `FamiliaLogica` de
  `logica_tabla.h`, y tendría que poder ser dueña de una construida al leer
  la placa, con sus vectores; (3) validarla con mensajes que digan qué línea
  y por qué; (4) la ficha, `doc/parts.md` y una prueba con una familia
  inventada que reproduzca la HC.

Recomiendo empezar por los atributos y dejar el `.datos` del usuario para
cuando alguien necesite una familia que no esté en la biblioteca.

## 14. Los retardos por pin: `<retardo>`

**03-12-2026.** En vez de atributos de tiempo por pieza, **por pin**: cada
`<retardo>` dentro del `<componente>` da los retardos de los cambios de
salida que provoca ese pin de entrada. Con eso salen, sin tocar la lógica del
modelo, los tiempos de habilitación (los de un `1OE`), y un usuario puede dar
a todos los pines (`pin="*"`) unos tiempos distintos de los de la familia:
una familia nueva, solo en tiempos.

```xml
<retardo pin="1OE 2OE" tpzh="18" tpzl="18" tphz="12" tplz="12"/>
<retardo pin="1OE" a="1Y" tpzh="25"/>
<retardo pin="*" tpd="6" escala_vcc="si"/>
```

* **Siete clases de cambio**, por el nivel de la salida antes (`aplicado_`)
  y después: `tplh` (0→1), `tphl` (1→0), `tpzh` (Z→1), `tpzl` (Z→0), `tphz`
  (1→Z), `tplz` (0→Z) y `tpx` (a o desde X; sin él, el mayor de los que dé
  ese `<retardo>`). `tpd` da los siete iguales, y los demás del mismo
  `<retardo>` lo pisan. Todo en ns, de 0 a 10⁶.
* **La causa** es el pin de entrada (o de habilitación) de esa puerta cuyo
  nivel ha cambiado desde la evaluación anterior: la pieza guarda el nivel de
  cada entrada (`niv_ant_`).
* **La precedencia**, por clase de cambio: pin y salida (`a=`), pin, `*` y
  salida, `*`; después, el `tpd=` de la pieza, y si no, la familia
  interpolada en VCC.
* **Las decisiones**: (1) varias entradas a la vez, el mayor de sus
  retardos; (2) un cambio sin causa —la VCC, encender— usa el de la pieza o
  la familia; (3) inercial: si llega otra causa con el cambio pendiente y la
  salida quiere otro nivel, se reprograma con el retardo de la causa nueva;
  si quiere el mismo, sigue el que estaba; si vuelve al aplicado, se anula;
  (4) **`escala_vcc="si"`**: los tiempos se toman como medidos a la VCC
  nominal de la familia y se multiplican por la familia a la VCC del momento
  entre la familia a la nominal, para el mismo destino (tPLH, tPHL o el
  mayor); (5) `a="1Y"` limita un `<retardo>` a una salida, que es lo que
  harán falta en los niveles B y C, donde una entrada gobierna varias.
* **Lo que se valida**: atributos que no existen, `pin=` que no es una
  entrada, `a=` que no es una salida o que el pin no gobierna, ningún
  tiempo, un tiempo fuera de rango, `escala_vcc` que no es `si` ni `no`, el
  mismo pin (y salida) dos veces —por nombre y por número cuenta—. Son
  errores del creador. Y un `<retardo>` en una pieza que no lo admite es un
  error de `valida()`.
* **El mecanismo, general**: la ficha (`Ayuda::hijo`) declara qué otros
  elementos admite una pieza dentro de su `<componente>`; el lector de XML
  los guarda en `Instancia::hijos` y `valida()` rechaza los que la ficha no
  declara. `--exporta-piezas` los vuelca como `<hijo nombre="retardo">` en el
  `.pieza.xml`.
* **La prueba**: el grupo 8 de `make logica` mide los cuatro tiempos de
  habilitación y los dos de datos en un 74HC125, el comodín con y sin `a=`,
  la X con y sin `tpx`, la reprogramación inercial por una causa nueva, la
  escala con la VCC (10 ns a 5 V son 35,3 a 3 V en un HC), `tpd` por pin con
  un `tphl` que lo pisa, el `tpd=` de la pieza como respaldo y dos entradas a
  la vez; el grupo 7, un 74HC125 con `<retardo>` desde el XML y diez errores.
  78 comprobaciones.
* **En `mcu-sim-build`** (rama `logica` de `mcu-sim-gui`): los `<retardo>`
  se conservan al reabrir y reconstruir, se exportan tal cual y se editan en
  el panel de propiedades. Con ellos, también las `<ref>` (con el **tipo** de
  lo referido en la ficha: `Ayuda::ref(nombre, texto, "Carro")` y
  `<referencia tipo>`), las `<transmision>`, la `<ilustracion>` y la
  `<vista3d>`, para poder editar la `fresadora_3020`
  (`doc/analisis_build.md` §3.6).

## 15. Lo hecho en L3

**03-12-2026**, en la rama `logica` de `mcu-sim-gui`: el efecto `nivel` de
§7, sin que la ventana sepa qué es un 7400.

* **La regla**: cada observable de unidad `nivel` de una pieza dibujada se
  pinta en el elemento `<pieza>.<observable>` del dibujo (`U1.1A`), sin tabla
  de enlaces; con tabla, primero el del elemento de la tabla. Lo que no vale
  en un id se cambia: `QH'` es `QHp` (§6.3).
* **Lo que se ve**: un rectángulo del color del nivel encima del elemento
  —verde 1, azul 0, rojo X, gris Z, ámbar ≈— y el valor ENCIMA si es un hilo
  (cuatro veces más largo que ancho), del mismo color, o DENTRO si es una
  casilla, en blanco. Hasta la primera muestra, nada. Esos observables no
  llevan etiqueta debajo; `VCC`, sí. La pestaña lleva la leyenda de los
  colores solo si el dibujo tiene niveles.
* **Dónde**: `VistaPlaca::prepara` y `pinta_nivel` (`src/ilustracion.cpp`),
  y `VistaIlustracion::actualiza_leyenda`. Documentado en su
  `doc/analisis-uso-ilustraciones.md` §8 y en la guía de usuario §4.3.
* **Las pruebas**: I29 de `prueba_ilustracion` —píxeles con muestras falsas:
  un hilo, una casilla y `QH'`, los cinco colores, el texto encima o dentro,
  sin etiqueta, la leyenda— y G12 de `prueba_cruzada` —el banco
  `placas/logica_banco.xml` con este `mcu-sim`: los 12 niveles del 74HC00, un
  hilo en su dibujo por cada uno, y la NAND en las muestras—.
* **Lo que se ve en las muestras**: un nivel que acaba de cambiar vale ≈
  durante 1/60 s si cambió otra vez en ese tiempo —también el primero tras
  encender—: con un pulsador, un parpadeo ámbar al pulsar. Es lo que dice
  §5.3, y se deja.
* **Lo que no hace**: forzar una entrada con un clic (§7: un mando nuevo,
  para después).

## 16. Lo hecho en L4

**03-12-2026.** El nivel B de §4.1: lo combinacional MSI, con una ecuación
por salida en vez de puertas (§4.2).

* **Las funciones**: 42 (BCD a decimal), 85 (comparador de 4 bits, con su
  cascada), 138 y 139 (decodificadores), 151 (multiplexor de 8 a 1 con Y y
  W), 153 (2 x 4 a 1), 157 y 158 (4 x 2 a 1, el 158 invertido), 244 (2 x 4
  buffers de tres estados), 245 (transceptor de 8 bits), 280 (paridad de 9
  bits), 283 (sumador de 4 bits) y 541 (8 buffers, dos OE). Quedan fuera el
  147 y el 148 (sus entradas se llaman con cifras, que son números de
  patilla) y el 181 (la ALU), para cuando hagan falta.
* **La ficha** (`funciones.xml`, `nivel="B"`): `<entrada>`, `<interna>` (una
  señal de dentro: el acarreo de un sumador, la igualdad de un bit) y
  `<salida valor habilita bidir>`. Las expresiones —`!`, `*`, `^`, `+`, de
  más a menos fuerte, con paréntesis y las constantes 0 y 1— las compila
  `genera_logica.py` a **polaca inversa**, con los errores de una
  expresión que no se entiende, de un nombre que no está o de leer una
  salida que no es `bidir`. `activa="baja"` y `lado` son del dibujo.
* **El patillaje**: el de la hoja de TI de la versión HC donde su texto sale
  limpio y, si no, el de la «Pin description» de la de Nexperia, con los
  nombres de TI (`doc/fuentes.md` §5). El del **283**, que ninguna lectura
  dio, se puso del 74LS283 y se **contrastó** después con el PDF del
  CD74HC283: es ese, y lleva los nombres de esa hoja (`A0`-`A3`, `S0`-`S3`,
  `CIN`, `COUT`). Después se **contrastó el de las 13 con los PDF de TI**
  (`descarga_logica.py --solo-L4`): coincide en todas; el 85 y el 158 citan
  ahora su hoja de TI (CD74HC85, SN74HC158) y las entradas del 280 pasan a
  los nombres de la suya, `I0`-`I8`. Los nombres que no valen se cambian, y
  lo dice cada función: `Y0`-`Y9` (42), `IAltB`... (85), `S` (157, 158),
  `EVEN`/`ODD` (280).
* **En `logica.h`**: `evalua_ecuacion_logica` en tres valores —0, 1 y X; un
  0 en un `*` manda sobre una X, y un 1 en un `+`—; `pines_logica`,
  `deps_ecuacion_logica` (las patillas de las que depende una salida, a
  través de sus internas) y `gobierna_logica`, que usan la pieza, sus
  `<retardo>` (§14: `a=` y la causa de un cambio) y el creador. Las internas
  valen al momento; las salidas, con el mismo retardo inercial que una
  puerta —el del 00 de la familia—. Una patilla **bidireccional** (las A y
  B del 245) conduce cuando su habilitación está a 1 y se lee siempre; sin
  nadie que la conduzca, se ve Z.
* **El dibujo**: un **bloque** (§6.1), con las entradas a la izquierda y las
  salidas a la derecha, el nombre dentro, la burbuja de las activas a nivel
  bajo y el triángulo de las de tres estados; las A del 245, a la
  izquierda. Los ids, los de §6.3: `U1.<patilla>` y `J1.<n>`, y con ellos
  la ventana pinta los niveles (L3) sin nada nuevo. 13 placas más en
  `placas/logica/` (29), con C24 de `make gui-sistema` mirando cada una.
* **La prueba**: el grupo 9 de `make logica` recorre, en las 8 familias,
  **todas** las combinaciones de entrada de las 13 funciones —132 224, el
  245 en sus dos direcciones y suelto— contra un **oráculo** escrito en C++
  aparte de las ecuaciones (la tabla de la hoja, fila a fila, en el 85);
  además, la X de un 138 (solo la salida elegida), la Z de un 244 y el
  `<retardo a=>` a través de los acarreos de un 283. 85 comprobaciones.
* **Lo que no hace**: el retardo propio de cada función (el del 00; con
  `<retardo>` se puede dar), la carga TTL de una patilla bidireccional, y una
  X pesimista en los multiplexores: con la selección en X y los dos datos
  iguales, la salida es X (un chip daría el dato; faltaría el término de
  consenso en la ecuación).

## 17. Lo hecho en L5

**03-12-2026.** El nivel C de §4.1: lo secuencial.

* **Una decisión distinta de §4.1**: no hay «una clase fina por chip». Las
  primitivas —el biestable por flanco y el cerrojo— entran en la misma
  ficha que el nivel B, como internas con ESTADO, y cada chip es datos:
  `<biestable nombre reloj flanco valor borra pone observable>` y `<cerrojo
  nombre habilita valor ...>`. Un registro de desplazamiento es `SR1 = SR0`;
  un contador síncrono, un biestable por bit con su acarreo en internas; un
  JK, `J * !K + J * !Q + !K * Q`. Así el nivel C no tiene código propio por
  chip, y sale con sus tablas, su dibujo y sus pruebas como el B.
* **Las funciones**: 74 (2 x D con PRE y CLR), 112 (2 x JK por flanco de
  bajada), 164 (serie a paralelo), 165 (paralelo a serie, carga asíncrona),
  174 y 273 (6 y 8 x D con borrado), 373 y 573 (8 cerrojos de tres estados),
  374 y 574 (8 x D de tres estados), 595 (desplazamiento y registro de
  salida), 161 y 163 (contadores síncronos, borrado asíncrono y síncrono),
  393 (2 x contador asíncrono de 4 bits) y 4017 (Johnson de décadas, 10
  salidas). Fuera quedan el 75, el 107, el 109, el 175, el 191, el 193, el
  194, el 299 y el 4040, para cuando hagan falta: son más filas de la ficha.
* **La semántica** (`logica.h`, `evalua_estado`): todos los estados de un
  chip muestrean A LA VEZ con lo de antes del flanco; `pone` manda sobre
  `borra`, y los dos sobre el reloj; un flanco con X por medio deja X si el
  valor iba a cambiar; al encender, el estado es **X** hasta que algo lo
  fija, y al apagar se pierde. Un biestable cuyo reloj es OTRO estado -las
  etapas de un 393- cambia con el retardo de la familia, una tras otra: entre
  medias se ven los **estados falsos**. Una X del chip se ve como X aunque una
  familia «T» la leyera como 1 (`lee_salida`).
* **Lo que se ve**: además de las patillas, los estados con
  `observable="si"`: SR0-SR7 del 595 (y del 165), las casillas `U1.SR0`...
  de su dibujo, que la ventana pinta con el efecto `nivel` de L3 (§6.2).
* **El dibujo**: el bloque de L4 con el triángulo del reloj (y la burbuja si
  es por flanco de bajada) y, abajo, las casillas. 15 placas más (44).
* **El patillaje**: la «Pin description» de Nexperia, con los nombres de TI,
  **contrastado después con los PDF de TI** de las 15 (la del 573 es la
  SN74HC573A): coincide en todas (`doc/fuentes.md` §5). Nombres
  cambiados: Q negada, `QN`; `SH/LD` y `CLK INH` del 165, `SH_LD` y
  `CLKINH`; las salidas 0-9 del 4017, `Q0`-`Q9`. El contraste cambió los
  nombres del 393 (`1CLK`, `2CLK`) y del 4017 (`CP`, `CE`, `TC`, los de la
  CD74HC4017). `QH'` del 595 se queda: en el dibujo es `U1.QHp`. Los PDF:
  `descarga_logica.py --solo-L5` (y `--solo-L4`, las del nivel B).
* **La prueba**: el grupo 10 de `make logica` lleva cada una de las 15
  funciones, en las 8 familias, por 300 pasos al azar -los datos y las
  asíncronas en uno, un reloj en el siguiente- contra un **oráculo** con
  estado escrito aparte (36 000 pasos y unas 235 000 salidas comparadas); la
  X al encender y PRE y CLR a la vez en un 74; las casillas del 595; y un
  **74HC393 con un 74AC138 detrás**: de 3 a 4, Y2 e Y0 bajan un momento. 91
  comprobaciones. `DEPURA=74HC112 build/prueba_logica` saca la traza de un
  chip.
* **Lo que la prueba encontró**: el JK con Q en X daba X con J a 1 y K a 0
  (faltaba el término de consenso `J * !K`), y una X a VCC/2 se leía 1 con
  los umbrales de una HCT.
* **Lo que no hace**: los tiempos de preparación y de mantenimiento (setup,
  hold), la anchura mínima de un pulso, el retardo propio de cada función
  (el del 00) y la lógica que corrige un estado inválido del 4017.

## 18. L6: los displays de 7 segmentos y los contadores BCD

**03-12-2026. El análisis; lo hecho, en §19**, que cambia dos decisiones
de §18.2: el display es una placa y no una pieza, y las salidas nuevas son
atributos de cada patilla. Lo que más se monta en unas
prácticas después de las puertas y los contadores es **contar y ver la
cuenta en un display**. Casi toda la lógica que hace falta ya existe: un
decodificador de 7 segmentos es una ecuación por segmento (el nivel B), y
un contador BCD es una fila más del nivel C. Lo que no existe es lo que
está **fuera de la lógica**: el display, unas salidas que la ficha
eléctrica no tiene y una familia nueva.

### 18.1 Los chips

**Decodificadores y excitadores de 7 segmentos**

| Chip | Hoja de TI | Qué hace | Lo nuevo para el simulador |
| :--- | :--- | :--- | :--- |
| 47 (y 46) | SN74LS47 (con el 48 y el 49) | BCD a 7 segmentos, salidas activas a nivel bajo, para ánodo común | Salida de **colector abierto** que aguanta más de VCC (15 V el 47, 30 V el 46) y absorbe la corriente de un segmento. LT (prueba), RBI y BI/RBO: el **apagado de los ceros a la izquierda** en cascada, una ecuación más. BI sirve además para regular el brillo con impulsos |
| 48 | la misma | Para cátodo común | Salidas activas a nivel alto con un **pull-up interno** de unos kΩ: otro tipo de salida |
| 49 | la misma | Colector abierto, con BI directo | |
| 247, 248 | SN74LS247 | Iguales que el 47 y el 48 | El 6 y el 9 llevan **cola**: otra tabla |
| 4511 | CD74HC4511 (y CD4511B) | Cerrojo y decodificador BCD a 7 segmentos | LE (cerrojo: el nivel C), BL, LT; del 10 al 15, apagado. Las salidas **dan** la corriente del segmento (cátodo común): en HC unos 10 mA; en la CD4511B, con bipolares, bastante más. Es el de las prácticas de hoy |
| 4543 | CD74HC4543 (y CD4543B) | Cerrojo y decodificador para **LCD** | PH (fase): con la onda cuadrada del común en PH, cada segmento sale en fase o en contrafase, y el LCD ve alterna. Se prueba con el LCD de segmentos que ya hay (`lcd_fh1138p.h`), que mira tensiones |

**Contadores BCD y de décadas**

| Chip | Hoja de TI | Qué hace | Encaje |
| :--- | :--- | :--- | :--- |
| 90 | SN74LS90 (con el 92 y el 93) | Década asíncrona: un ÷2 y un ÷5 sueltos, R0 y R9 | Nivel C tal cual, en LS. QA a CKB cuenta en BCD; al revés, bi-quinario. Estados falsos, como el 393 |
| 390 | CD74HC390 | Dos 90, por flanco de bajada | Nivel C. TI cambió los nombres en la revisión de 2022 (`2CLK A`, `2CLK B`, `2CLR`...): se toman los nuevos |
| 160, 162 | La de los 160 a 163 en LS (SDLS060, la del SN74LS161A): el SN74HC160 y el HC162 ya no tienen hoja en TI | BCD síncronos, como el 161 y el 163 | Nivel C: el 161 y el 163 con la cuenta hasta 9; el patillaje en HC, el del 161 y el 163, ya contrastado |
| 190 | CD74HC190 | BCD arriba/abajo, un reloj, D/U, CTEN, carga asíncrona, RCO y MAX/MIN | Nivel C |
| 192 | CD74HC192 | BCD arriba/abajo, dos relojes (UP, DOWN), carga asíncrona y MR; TCU y TCD bajan medio ciclo antes | Nivel C. Las salidas TCU y TCD dependen del reloj: una ecuación con la entrada de reloj, que el motor ya admite |
| 4518 | CD74HC4518 o CD4518B | Doble BCD síncrono, con habilitación que sirve de reloj de bajada | Nivel C |
| 4510, 4029 | CD4510B, CD4029B | BCD arriba/abajo con carga; el 4029, también binario | Nivel C, en la familia CD4000B |
| 4026, 4033 | CD4026B (una hoja para los dos) | **Contador de décadas (Johnson, como el 4017) y su decodificador de 7 segmentos** en un chip; el 4026 con habilitación del display y la salida «c» sin puerta, el 4033 con RBI, LT y RBO | Nivel C (el Johnson del 4017) más las ecuaciones de los segmentos, en la familia CD4000B |

Fuera, de momento: el 74C925/926 (cuatro décadas con display
multiplexado: TI no los tiene), el TIL311 (display con decodificador) y los
excitadores de LCD de varios dígitos.

### 18.2 Lo que hay que hacer

1. **Una pieza display de 7 segmentos LED** (`Display7`): siete segmentos y
   el punto, cada uno un LED (la caída y la corriente del LED que ya hay),
   en **ánodo común** o **cátodo común**, con un dibujo cuyo segmento se
   enciende con la corriente que pasa (`efecto` de brillo, como el LED). Un
   dígito por pieza; varios en una placa.
2. **Tres salidas nuevas** en la ficha de una función: `salida="oc_alta"`
   (colector abierto que tolera una tensión mayor que VCC, con su VOL a la
   corriente de un segmento), `pullup="2k"` (la del 48) y `fuente="bipolar"`
   (la del CD4511B: una salida a nivel alto que da decenas de mA con una
   caída casi fija). Son de la función, como el colector abierto del 03.
3. **La familia CD4000B**, de 3 a 18 V, con su ficha de L0 sacada de la
   hoja del CD4001B: umbrales proporcionales a VDD (30 % y 70 %), salidas
   mucho más débiles que HC, retardos de decenas a cientos de ns que bajan
   con VDD. Es una fila más de `familias.modelo`, pero hay que transcribirla
   y contrastarla como las ocho de L0.
4. **El multiplexado** (un MCU que barre dígitos): el display tiene que
   **integrar** la corriente de cada segmento en el tiempo (la persistencia
   del ojo, unos 20 ms) para que la ventana pinte el brillo medio, y no lo
   que haya en el instante de la muestra. El «≈» del efecto `nivel` no
   sirve aquí.

### 18.3 Por pasos

| Paso | Qué | Se comprueba con |
| :--- | :--- | :--- |
| L6a | Los contadores que solo son fichas: 90 (LS), 390, 160, 162, 190, 192 y 4518 en HC | El oráculo del grupo 10, ampliado; un 390 con un decodificador detrás, como el 393 |
| L6b | `Display7`, las salidas `oc_alta` y `pullup`, el 47, 48, 49, 247 y 248 (LS) y el 4511 (HC); una placa banco: 4518 → 4511 → display | Los 16 códigos en cada decodificador contra su tabla; LT, BI y el apagado de ceros en una cascada de cuatro dígitos; la corriente de cada segmento con su resistencia |
| L6c | El 4543 con el LCD, en alterna | La tensión eficaz de cada segmento del LCD, encendido y apagado |
| L6d | La familia CD4000B (L0 del CD4001B) y el 4026, 4033, 4510, 4029, 4511B y 4543B; `fuente="bipolar"`; el display multiplexado | Lo de L0 con la nueva familia; un contador de 4 dígitos con 4026; un MCU que multiplexa 4 dígitos y la ventana que los ve todos encendidos |

**Los PDF**: `descarga_logica.py --solo-L6` baja las hojas de TI de §18.1 a
`doc/refs/logica/funciones_L6/`; donde TI puede no tener la HC (el 4518),
prueba después la alternativa (`doc/fuentes.md` §5). El
patillaje se transcribe del PDF desde el principio, sin pasar por las
lecturas web.

## 19. Lo hecho en L6

**03-12-2026.** Los cuatro pasos de §18.3 en uno, con dos cambios de §18.2.

* **Las funciones**, 18 (62 en total), con el patillaje y la tabla de
  cada PDF de `doc/refs/logica/funciones_L6/` (los escaneados, por la
  imagen): los decodificadores **47, 247, 48, 248 y 49** (LS), **4511** y
  **4543** (HC y CD4000B); los contadores **90** (LS), **390, 160, 162, 190,
  192 y 4518** (HC); y en la serie 4000B, **4026, 4033, 4510 y 4029**. El 6
  y el 9 sin cola en los 47/48/49 y el 4511, con cola en los 247/248; del
  10 al 15, los símbolos raros de la hoja del 47 y apagado en el 4511. El
  BI/RBO de los 47 y 48 es de ida y vuelta: se lee (BI) o tira a masa (RBO,
  con LT a 1, RBI a 0 y la cuenta a 0). El 192 guarda la dirección de la
  cuenta en un cerrojo (`DIR`): sus dos relojes son uno, `CPU * CPD`. El
  4026 y el 4033 son el Johnson del 4017 con su decodificador.
* **Un nivel D sin código propio**: es el B y el C. Lo que añade es la
  SALIDA de cada patilla, en `funciones.xml`: `<salida abierta="si">` (las
  a-g del 47, que absorben la corriente del segmento),
  `<salida pullup="3190">` (abierta con su pull-up interno: las del 48, el
  BI/RBO) y `<electrica familias="CD4000B" salidas="a b .." caida="1.0"
  r_alta="22.5"/>`, lo de la hoja de ESA función en esas familias: la
  fuerza de las salidas de un 47 en LS (`r_baja`, de su VOL a 24 mA) o las
  bipolares de la CD4511B (VDD − 1 V con 22,5 Ω). Es lo que §18.2 llamaba
  `oc_alta`, `pullup` y `fuente="bipolar"`, pero por patilla y no por
  función. Lo que no se modela del 47: que la salida aguante 15 V (la
  sobretensión se mira en las entradas).
* **La familia CD4000B**, la novena, de la hoja de la CD4001B (SCHS015C):
  de 3 a 18 V, umbrales del 30 y el 70 % de VDD, salidas de casi 1 kΩ a
  nivel bajo y 2 kΩ a nivel alto a 5 V, y 125 ns de retardo a 5 V. Sus
  refs, como en las hojas: `CD4511B` (o `4511B`, o `74CD4000B4511`). Una
  función de la serie 4000B puede pedirse en otra familia, como todas.
* **La placa de cada chip**, en la familia en la que se fabrica
  (`familia_placa=` de la función; por omisión HC): `74ls47.xml` y
  `cd4026b.xml` junto a `74hc4511.xml`. El dibujo, el bloque de L4 con el
  rombo de las salidas abiertas y de pull-up.
* **El display de 7 segmentos, una PLACA y no una pieza** (otra decisión
  que §18.2): ocho `Led` de dos patillas, como las barras de ocho LED, en
  `placas/display7_catodo_comun_rojo.xml` y `display7_anodo_comun_rojo.xml`,
  con un dibujo (`display7_rojo.svg`) cuyos segmentos tienen el id de su
  LED: la ventana los enciende con el efecto `brillo` que ya tenía, sin
  saber que es un display. Cada segmento lleva su resistencia de 330 Ω. Los
  escribe `placas/dibuja_display7.py`.
* **La persistencia**, en el `Led` y no en el display: `persistencia="20"`
  (ms) hace que lo que se VE sea la media de lo que luce, una media móvil
  exponencial del tiempo encendido: se ve encendido si luce más del 2 %, y
  la corriente que se ve es la de cuando luce por la fracción del tiempo.
  Un display multiplexado se ve con todos los dígitos encendidos, con un
  cuarto del brillo si son cuatro.
* **El banco**: `placas/logica_contador7.xml`, un 74HC4518 que cuenta las
  pulsaciones, un 74HC4511 y el display. Con un condensador que da el reset
  al encender: la cuenta arranca en X, como en un chip de verdad.
* **La prueba**: el grupo 9 de `make logica` lleva los decodificadores
  nuevos por sus tablas exhaustivas (162 chips, 151 344 combinaciones), y el
  10 los contadores contra su oráculo (252 chips). El grupo 11, nuevo: un
  74LS47 con un display de ánodo común (la corriente de la a, LT, BI, el
  pull-up de BI/RBO), dos 47 en cascada apagando los ceros, la a de una
  CD4511B y de un 74HC4511 con su LED, el cerrojo del 4511, la contrafase
  del 4543, dos CD4033B en cascada, un 74LS90 contando en BCD y con R9, y un
  LED con persistencia multiplexado. 108 comprobaciones. En `make
  gui-sistema` (C24): las placas en su familia, el display y el banco, que
  arranca diciendo 0.
* **Lo que queda**: el **LCD estático** que el 4543 excitaría en alterna
  (§18.3, L6c). El LCD que hay (`lcd_fh1138p.h`) es de cuatro comunes
  multiplexados y no sirve; el 4543 está y su contrafase se prueba, pero el
  display que la mira, no. Tampoco el 46 ni el 74C925.

## Fuentes

* [7400 Series Logic Families: Technologies Summary](https://www.electronics-notes.com/articles/electronic_components/logic-ic-families-technologies/7400-series-families-technologies-summary.php),
  Electronics Notes: la tabla de §3. No da umbrales ni VOL/VOH, y repite las
  cifras de la AS en la ALS.
* Los datasheets de TI del 00 de cada familia, para la ficha de L0: SDLS025D
  (LS), SDAS187A (ALS), SCLS181H (HC), SCLS062F (HCT), SCAS524G (AC),
  SCAS523F (ACT), SCLS227M (AHC) y SCAS279U (LVC). Con su revisión y su
  enlace en `doc/fuentes.md` §5.
* IEEE Std 91 e IEC 60617-12, para los símbolos.
* `mcu-sim-gui`, `doc/analisis-uso-ilustraciones.md` §11: el perfil de autor
  de los SVG. `doc/parts.md` §2.6: los efectos que ya hay.
