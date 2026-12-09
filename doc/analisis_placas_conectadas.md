# Varias placas enchufadas entre sí: conectores y `<sistema>`

*Análisis del 2026-10-05, y lo que se decidió e hizo a partir de él (P-15 en
`doc/todo.md`). Ampliado el mismo día con las pilas —un conector que une
varias placas, como en PC/104—, con lo que `mcu-sim` cuenta a la ventana de
cada placa (§13 y §14) y con la unión de los pads de alimentación y arranque
entre chips y entre placas (§15). Y el 09-12-2026, con las placas y los
sistemas por su nombre, buscados en unas carpetas (§18).*

## 1. La pregunta

Se plantearon dos cosas, pensando en montajes como una **NUCLEO-F446RE con una
X-NUCLEO-67W61M1** enchufada encima:

1. **Una pieza nueva, el conector**, puramente pasiva, de `filas` × `columnas`
   pines numerados del 1 al N —un IDC40 como el Samtec TST-120-03-S-D son 2
   filas y 20 columnas, pines `J1.1` a `J1.40`, impares en una fila y pares en
   la otra—, que pueda decir a qué otro conector idéntico está enchufado.
2. **Un diseño jerárquico**: un XML con varias `<placa>`, cada una con su
   nombre e identificador, unidas por esos conectores:

   ```xml
   <placa id="MCU" nombre="nucleo-f446re">
     <componente tipo="conector" id="CN7" filas="2" columnas="20"/>
   </placa>
   <placa id="WiFi" nombre="X-NUCLEO-67W61M1">
     <componente tipo="conector" id="J1" filas="2" columnas="20" conecta_con="MCU-CN7"/>
   </placa>
   ```

Y una alternativa a estudiar: **un fichero base que cite otros XML**, cada uno
con una sola placa, y que diga él cómo se conectan.

## 2. Lo que ya había

Eléctricamente no hacía falta nada nuevo. El modelo ya sabía que varios nombres
pueden ser el mismo punto:

* **`<nodo une="PB9 PD3">`** junta pads en un solo `AnalogNet`. Se resuelve en
  `cableado_desde_netlist()` *antes* de construir el MCU, porque `Pad::net` es
  un `sc_port` que se ata al construir. Un acople de conectores es lo mismo
  entre nombres cualesquiera.
* **Los prefijos de MCU** (`u0.PD12`) y `placas/dos_mcu.xml`: dos chips en un
  mismo nodo ya funcionaban.
* **La validación eléctrica agrupa por nodo eléctrico**, no por cómo se
  escribió: el nombre de cada terminal sale del `AnalogNet` al que está atado
  (`nombre_nodo()`), así que dos alias de un mismo nodo cuentan como uno.

Lo que faltaba era **componer la declaración**: una pasada que junte en clases
los nombres que son el mismo punto y deje la placa escrita con un nombre por
clase, antes de construir nada. El modelo, las piezas y los invariantes no se
tocan.

## 3. Una corrección al ejemplo

* **La X-NUCLEO-67W61M1 no va por el CN7.** Va por los conectores **Arduino
  Uno V3** y lleva además una cabecera de 40 pines tipo Raspberry Pi
  ([data brief de ST](https://www.st.com/resource/en/data_brief/x-nucleo-67w61m1.pdf)).
* **En una Nucleo-64 los Arduino son cuatro conectores de una fila**: CN5 (10
  pines), CN6 (8), CN8 (6) y CN9 (8). Los morpho CN7 y CN10 son de **2×19**, no
  de 2×20 ([UM1724](https://www.farnell.com/datasheets/1948962.pdf)).
* Consecuencias para el diseño: hace falta `filas="1"`, y **dos placas se unen
  por varios pares de conectores**, no por uno.

La X-NUCLEO-67W61M1 sirve aquí solo como ejemplo de cómo se enchufan dos
placas; lo que lleva encima queda fuera de este análisis.

## 4. Estrategia 1: el conector

Encaja bien como pieza, con matices:

* **Sus pines se sueldan como los de cualquier pieza**:
  `<pin nombre="17" nodo="PA13"/>`. Un pin sin soldar es un nodo propio,
  `J1.17`, del que se puede colgar otra pieza directamente.
* **No conduce ni crea procesos**: no mueve ningún invariante.
* **La numeración necesita un parámetro.** Un IDC, una cabecera de Raspberry
  Pi o un morpho numeran en *zigzag* (el 1 y el 2 enfrentados); otros, fila a
  fila. `numeracion="zigzag|filas"`, zigzag por omisión. Solo importa al
  acoplar en espejo.
* **No todo acople es 1↔1.** Dos placas cara a cara quedan en espejo (en un
  2×N, el 1 cae sobre el 2), y un cable puede cruzar líneas (TX↔RX). Hace falta
  `espejo` y unir pin a pin.
* **Validación**: mismo número de pines, cada conector acoplado una sola vez,
  no consigo mismo, que el otro extremo sea un conector.
* **Un límite que hubo que quitar**: `une` solo sabía unir **pads de
  puerto**, y el conector Arduino lleva NRST, VDD y masa. Unir los NRST o las
  masas de dos chips necesitó que `PowerPads` aceptara nodos de la placa
  (§15).
* **Las masas son en gran parte simbólicas**: cada pieza resuelve su masa por
  dentro (`a_vss`, `vdd`), así que unir GND entre placas es casi siempre
  documental. Solo pesa con `Fuente`/`Gnd` en los dos lados, y entonces salta
  «dos fuentes en un nodo», que es lo correcto.

## 5. Estrategia 2: varias `<placa>` en un fichero

Aquí está el grueso del impacto: todo lo que tiene que ser único en una placa
pasa a serlo en el sistema.

| Área | Qué cambia |
| :--- | :--- |
| **Identificadores** | `R1`, `LD1` o `CN7` se repiten entre placas: hacen falta nombres cualificados. Afecta a la fábrica, a SystemC, al catálogo de la ventana y a los mensajes |
| **Separador** | El `.` ya lo usan `u0.PD12` y `J1.40`. El `-` de `conecta_con="MCU-CN7"` es ambiguo, porque los nombres llevan guiones (`nucleo-f446re`) |
| **Nombres en SystemC** | El `.` es el separador de jerarquía (SystemC lo cambia por `_` con un aviso); la `/` es legal |
| **MCUs** | Ids únicos en el sistema, puertos de GDB, el `mcu=` de `T_HOLA`, el firmware de cada chip. `--mcu` vale solo con un MCU en todo el sistema |
| **Nodos** | Cada placa tiene su espacio de nombres: `PA5` en una no es el `PA5` de la otra |
| **Volcado** | El de la placa y su comprobación de ida y vuelta pasan a ser jerárquicos |
| **Ventana** | `T_PLACA` deja de tener `<placa>` como raíz: una ventana actual lo rechaza. Hay que subir la versión del protocolo |

## 6. ¿Mejor un fichero base que cite placas?

Sí, y la razón principal es **dónde vive el acoplamiento**:

| | Varias `<placa>` con `conecta_con` | Fichero base que cita placas |
| :--- | :--- | :--- |
| Dónde se dice qué se enchufa | Dentro de una de las placas | En el montaje |
| La placa sola | Lleva dentro un enchufe a otra concreta | **Se simula sola**, igual que siempre |
| La misma placa en otro montaje | Hay que editarla, o copiarla | Se cita tal cual |
| La misma placa dos veces | Copiar y renombrar | Dos `<placa>` con ids distintos y el mismo fichero |
| Compatibilidad | — | Un fichero con raíz `<placa>` es exactamente lo de antes |

**Una placa no sabe dónde la van a enchufar.** Un `conecta_con="MCU/CN7"` dentro
de la X-NUCLEO la ata a un montaje: con otra Nucleo o con una Discovery habría
que editarla. Por eso el fichero base, con los acoples en él.

## 7. Lo que se decidió

* **Un fichero `<sistema>`** que nombra placas —de su fichero o escritas
  dentro— y dice cómo se enchufan.
* **El separador es `/`**: todo lo de la placa `A` se llama `A/...`.
* **`espejo`** en los acoples, y **`<hilo>`** para unir pin a pin.
* **`T_PLACA` sube de versión**: el protocolo pasa a la 2.

## 8. El formato

```xml
<sistema nombre="nucleo-y-shield">
  <placa id="N" fichero="nucleo_f446re.xml"/>     <!-- de su fichero -->
  <placa id="S" nombre="shield"> ... </placa>     <!-- o escrita aquí -->
  <acopla a="N/CN5" b="S/J5"/>                     <!-- pin a pin -->
  <acopla a="N/CN6" b="S/J6" espejo="si"/>         <!-- cara a cara -->
  <hilo a="N/CN9.2" b="S/J9.1"/>                   <!-- un cable -->
  <mcu ref="N/u0" firmware="demo.bin"/>            <!-- lo que decide el montaje -->
</sistema>
```

**`<placa id>`**: letras, cifras, `_` o `-` (ni `/` ni `.`). Con `fichero=`, la
ruta es **relativa a la carpeta del sistema**; sin él, la placa va escrita
dentro, con su `nombre`. Un sistema dentro de otro, todavía no. *(Desde el
09-12-2026, un `fichero=` que no está junto al sistema se busca además en las
carpetas de búsqueda —`--buscar CARPETA`, `MCU_SIM_BUSCAR`—, en su orden, y
puede ir solo el nombre: §18 y `doc/parts.md` §2.5.)*

**Los nombres.** Dentro de una placa se escribe como siempre, y al leerla se
cualifica:

| Dentro de la placa `A` | Pasa a ser |
| :--- | :--- |
| `LD2`, `vcc`, `CN7.17` | `A/LD2`, `A/vcc`, `A/CN7.17` |
| `u0` (su chip) | `A/u0` |
| `PA5`, `NRST` con un solo MCU en *esa* placa | `A/u0.PA5`, `A/u0.NRST` |
| `PA5` con dos MCUs en la placa | error: «es ambiguo… escribe u0.PA5 o u1.PA5» |
| `PA5` en una placa sin MCU | error: «es una patilla de MCU, y la placa A no lleva ninguno» |
| cualquier cosa con `/` | error: los nombres de otra placa solo se usan en el sistema |

Así `PA5` en la placa `B` es el de **su** chip aunque el sistema lleve varios.
En una placa sin MCU, cada `<nodo>` es externo sin decirlo, igual que en una
placa suelta sin MCU.

**`<acopla a b [espejo]>`**: dos `Conector` del mismo número de pines; el pin
*k* de uno queda unido al *k* del otro. En espejo, la misma forma en los dos
(filas, columnas y numeración) y se da la vuelta a las filas —o, si solo hay
una, a las columnas: el 1 cae sobre el último—.

**`<acopla conectores="A/J1 B/J1 C/J1"/>`**: una **pila**, dos o más
conectores con el pin *k* de todos unido (§13). En espejo no: tres placas no
pueden estar cara a cara. Un conector va en un acople solo, de dos o de
muchos.

**`<hilo a b>`**: dos nodos cualesquiera, cada uno `placa/nombre` con las
reglas de la tabla: `A/CN9.2`, `B/PA2`, `A/vcc`. Tienen que existir.

**`<mcu ref="A/u0">`**: firmware, depuración y puerto de GDB de un chip de una
placa, sin tocar el fichero de la placa. El tipo lo dice la placa (o `--mcu`).
Las rutas de firmware, como siempre, respecto a la carpeta desde la que se
lanza `mcu-sim`.

## 9. Cómo se resuelve

1. **Leer aplana.** El lector del sistema lee cada placa con su contexto y
   deja un único `Netlist` con todo cualificado, más los acoples y los hilos
   apuntados. Del lector en adelante **nadie sabe que hay placas**: validación,
   construcción, catálogo y ventana ven un netlist plano con nombres únicos.
2. **`Netlist::resuelve_alias()`**, antes de construir los MCUs (lo mismo que
   `une`). Junta en clases, con unión-búsqueda, cada pin de conector con su
   nodo, cada pin con el de enfrente, cada hilo y los `une` de siempre. Por
   clase deja **un nombre**:

   | Pads distintos en la clase | El nombre que queda |
   | :--- | :--- |
   | ninguno | el `<nodo>` declarado, o el primer pin de conector; nodo externo |
   | uno | ese pad (`A/u0.PA5`): todo lo demás pasa a llamarse así |
   | dos o más | un nodo compartido, como un `<nodo une>`: de pads de puerto o de alimentación y arranque (§15) |

   Reescribe las patillas de todas las piezas, los externos, los de bus y los
   compartidos. **Sin conectores, hilos ni acoples no hace nada**: las placas
   de siempre salen idénticas.
3. **Construir y validar** como siempre. Un pin de conector se marca `paso`
   en la pieza, y la validación eléctrica no lo cuenta como nodo flotante: un
   pin al aire es lo normal.

## 10. La ventana: `T_PLACA` en la versión 2

Desde la versión 2 del protocolo, `T_PLACA` puede traer un `<sistema>`:

```xml
<sistema nombre="nucleo-y-shield">
  <placa id="N" nombre="nucleo-f446re" fichero="nucleo_f446re.xml"/>
  <placa id="S" nombre="shield-leds" fichero="shield_leds.xml"/>
  <mcu tipo="STM32F446RE" id="N/u0" firmware="..."/>
  <componente tipo="Led" id="S/LD_D13" ...><pin nombre="anodo" nodo="N/u0.PA5"/></componente>
  ...
  <acopla a="N/CN5" b="S/J5"/>
</sistema>
```

Es el sistema **aplanado y resuelto**: las placas delante, luego todo con su
nombre cualificado y los conectores ya convertidos en nodos, y los acoples e
hilos al final, para que la ventana sepa qué se enchufó con qué. No es un
fichero para releer.

**Con una ventana de la versión 1** —que solo sabe leer `<placa>`—, `mcu-sim`
manda el mismo contenido con la raíz `<placa>` y sin lo que solo tiene un
sistema. Una ventana vieja lo pinta, sin agrupar. Una placa suelta se manda
igual en las dos versiones.

En `mcu-sim-gui` (plan §19): las piezas se agrupan en un recuadro por placa,
con su id local (`LD2`, no `N/LD2`), y el resumen dice las placas y los
acoples. Una pieza con muchas patillas —un conector— las pliega.

## 11. Cómo se comprueba

* **`make gui-sistema`** (`verif/gui/sistema.py`, 61 comprobaciones) contra el
  `mcu-sim` de verdad: un conector en una placa; `placas/nucleo_y_shield.xml`
  con el blinky de la Nucleo encendiendo **a la vez** su LD2 y el LED del
  shield, que está en otra placa; el espejo en 2×3 y en 1×4, y un hilo
  cruzado; dos Nucleo con un MCU cada una y la UART cruzada; `T_PLACA` en las
  versiones 1 y 2; doce errores de sistema, cada uno con lo que hay que
  hacer; la pila `placas/pila_pc104.xml` y sus seis errores; y lo que
  `T_PLACA` cuenta de cada placa (§14); y los NRST, VDD, VSS y BOOT0 de dos
  chips unidos (§15).
* **`make gui-proto`**: la versión que no se ofreció es ahora la 3.
* **T-suites**: la comprobación de la versión del protocolo dice 2; ningún
  invariante se mueve.
* En `mcu-sim-gui`, `prueba_sesion`, `prueba_ventana` y `prueba_cruzada`.

## 12. Lo que queda

* **Alimentación real entre placas**: hoy un rail que cruza un conector es un
  alias; una placa que alimente a otra necesita `Fuente` en una y cargas en la
  otra, y las piezas siguen resolviendo su `vdd` por dentro.
* **Un sistema dentro de otro**, y **cambiar parámetros de las piezas desde
  el montaje** (puentes de soldadura, jumpers): el formato lo admite sin
  romper nada; no ha hecho falta todavía.
* **Dibujar el sistema** en la ventana. La información ya llega (§14) y la
  ventana ya la tiene en su modelo; falta el dibujo. Y para un dibujo fiel
  harán falta datos que hoy no hay: el tamaño de cada placa y dónde está cada
  conector en ella.

## 13. Pilas: un conector que une varias placas

En una pila **PC/104** cada placa lleva el conector de bus **pasante**: los
pines atraviesan la placa y la siguiente se enchufa encima con el mismo
conector, así que el pin *k* es el mismo hilo en todas. Lo mismo hacen las
cabeceras apilables de Arduino.

**Cómo se dice.** Un solo `<acopla>` con todos los conectores de la pila:

```xml
<sistema nombre="pila-pc104">
  <placa id="CPU" fichero="pc104_cpu.xml"/>
  <placa id="L1"  fichero="pc104_leds.xml"/>
  <placa id="L2"  fichero="pc104_leds.xml"/>
  <acopla conectores="CPU/J1 L1/J1 L2/J1"/>
</sistema>
```

**Por qué no una cadena de acoples de dos** (`CPU/J1-L1/J1` y `L1/J1-L2/J1`).
Eléctricamente sería lo mismo, pero obliga a dejar que un conector esté en
dos acoples, y entonces el error más frecuente —un conector enchufado dos
veces por una errata— deja de poder detectarse. Con la pila en un acople, la
regla «un conector, un acople» se mantiene y el error dice cómo escribir la
pila. Además, el acople de la pila conserva el **orden**, que es el de abajo
arriba y el que hace falta para dibujarla.

**Qué se comprueba**: al menos dos conectores, ninguno repetido, todos del
mismo número de pines, ninguno en otro acople, y nada de espejo con más de
dos. `placas/pila_pc104.xml` es el ejemplo: un módulo CPU con un F407 y dos
módulos de LEDs —el mismo fichero dos veces—; el blinky enciende a la vez el
LD1 de los dos módulos. Los módulos declaran `bus="si"` en los pines con LED:
con dos iguales en la pila, dos LEDs conducen el mismo pin a propósito.

**Lo que no es PC/104 de verdad**: la forma del J1 (2×32, en zigzag) sí; la
asignación de señales del bus ISA, no. En el ejemplo cada pin es lo que dice
su placa.

## 14. Lo que la ventana sabe de cada placa

Para que algún día `mcu-sim-gui` pueda **dibujar** el sistema —un rectángulo
por placa, sus conectores, líneas entre ellos—, `T_PLACA` describe cada placa
entera, sin que la ventana tenga que deducir nada de los prefijos:

```xml
<placa id="CPU" nombre="pc104-cpu" fichero="pc104_cpu.xml" piezas="2">
  <mcu ref="CPU/u0" tipo="STM32F407VG"/>
  <conector ref="CPU/J1" filas="2" columnas="32" numeracion="zigzag" acople="0"/>
</placa>
...
<acopla n="0" conectores="CPU/J1 L1/J1 L2/J1" placas="CPU L1 L2"/>
<hilo a="CPU/u0.PA2" b="L2/J9.1" placas="CPU L2"/>
```

* **cada placa**: cuántas piezas lleva, sus chips con su tipo, y sus
  conectores con su forma y el acople en que están (sin `acople`, al aire);
* **cada acople**: su número, sus conectores **en orden** y la placa de cada
  uno. Con dos lleva además `a=` y `b=`, como en la primera versión de los
  sistemas, para que una ventana de entonces lo siga leyendo;
* **cada hilo**: las dos placas que une.

Todo es **añadido** a la versión 2 del protocolo, que ya llevaba el
`<sistema>`: una ventana que no lo conoce lo ignora, y por eso no sube de
versión. En `mcu-sim-gui` (plan §20) esto llena su modelo —cada placa con lo
suyo, y un **grafo de placas**: una arista por cada par de placas vecinas en
un acople, en el orden de la pila, y una por cada hilo entre placas—; hoy lo
usa para que el recuadro de cada placa diga a cuáles está unida y por dónde,
y cada conector de una pila nombre a los demás.

## 15. VDD, masa, NRST y BOOT0 entre chips y entre placas

Los diez pads de alimentación y arranque de un chip —`VDD`, `VSS`, `VDDA`,
`VSSA`, `VREF+`, `VBAT`, `VCAP1`, `VCAP2`, `NRST` y `BOOT0`— se pueden unir
ahora igual que los de puerto: con un `<hilo>`, con un pin de conector
acoplado, o con un `<nodo une>`. La masa del chip es `VSS`: un pin `GND` de un
conector se suelda a `VSS`.

```xml
<!-- Un reset de placa que resetea los dos chips -->
<hilo a="A/NRST" b="B/NRST"/>
<!-- En la Nucleo: el +3V3 y las masas de los conectores Arduino -->
<componente tipo="Conector" id="CN6" filas="1" columnas="8">
  <pin nombre="3" nodo="NRST"/>  <pin nombre="4" nodo="VDD"/>
  <pin nombre="6" nodo="VSS"/>   <pin nombre="7" nodo="VSS"/>
</componente>
```

**Cómo.** Lo mismo que hizo falta para los pads de puerto: los nodos de esos
pads son de `PowerPads` y se crean al construir el chip, y no se pueden
cambiar después. Ahora `PowerPads` recibe el `Cableado` —`une_alim("NRST",
n)`— y, para cada pad que la placa une, usa el nodo de la placa en vez del
suyo. Los suyos se siguen creando siempre, así que un chip sin uniones se
construye exactamente igual que antes y **ningún invariante se mueve**.

**Qué pasa eléctricamente**, que es lo que se quería:

* **NRST compartido**: los dos pull-ups internos de 40 kΩ quedan en
  paralelo, y cualquiera que lo lleve a masa —un pulsador, el watchdog de uno
  de los chips— resetea a los dos, como en una placa real;
* **VDD o VSS compartidos**: las dos alimentaciones que `mcu-sim` pone en
  cada chip quedan en paralelo, y la carga de los dos chips cae sobre el
  mismo nodo;
* **BOOT0 compartido**: los dos arrancan del mismo sitio;
* **un pin de alimentación de un conector**: el `+3V3` de la Nucleo es su VDD,
  así que un LED del shield colgado de ese pin luce con la alimentación de la
  Nucleo.

La Nucleo lleva ahora soldados a su chip el RESET, el `+3V3`, el `IOREF` y
las masas de sus conectores Arduino; `+5V`, `VIN` y `AREF` siguen al aire,
porque el modelo no tiene esos rieles. El shield de ejemplo lleva un LED de
alimentación en su `+3V3`. (Después llegó el `+5V`: una `Fuente` de 5 V con
el límite de 500 mA del USB del ST-LINK, para alimentar un servo; `VIN` y
`AREF` siguen al aire. Véase `doc/parts.md`, `Fuente` y `Gnd`.)

**Cómo se comprueba**: `make gui-sistema` monta dos chips con el NRST unido
por un hilo y un pulsador normalmente cerrado en una de las placas: el reset
sujeto en una para también a la otra, y sin el hilo la otra arranca. También
el VDD, el VSS y el BOOT0 de dos chips unidos, el LED de alimentación del
shield, y una masa de conector unida a `VSS`.

## 16. Conectores de distinto tamaño: `primer_pin`

*04-12-2026* (`doc/analisis_acople_compatible.md`). Un `<acopla>` de dos
conectores admite que sean de distinto tamaño si el pequeño cabe en el
grande —un IDC20 en un IDC40, un DIP14 en un zócalo de 20—, con
`primer_pin`: el pin del grande donde cae el 1 del pequeño. El emparejado es
por la POSICIÓN de cada pin (`GeomConector::fila_col` y `pin`), con el
pequeño volteado si va en espejo; los pines del grande que no tocan nada
quedan al aire, como cualquier pin de conector sin acoplar. Para el zócalo
hizo falta una numeración más, `dip` (en U), y las placas de chip de
`placas/logica/` pasaron a ella sin cambiar los números de sus pines. Lo de
§9 no cambia: el acople sigue siendo una lista de pares para la
unión-búsqueda. Las pilas siguen exigiendo los mismos pines.

## 17. Una placa vista desde abajo: `giro="180"`

*04-12-2026.* Dos placas se superponen viéndose las dos desde arriba
(top-view), o una se ve desde abajo (bottom-view) y la unión entre pines va
**girada 180 grados**: `<acopla a="A/J1" b="B/J1" giro="180"/>`. El pin en
(fila, columna) cae sobre el de (filas − 1 − fila, columnas − 1 − columna)
del otro (`GeomConector::gira`): en una tira, el 1 sobre el último; en un
2×N, el 1 sobre el N; en un DIP, el 1 sobre la otra punta de la U. Se
combina con `espejo` (primero el espejo, luego el giro) y con `primer_pin`
(el pequeño, girado antes de colocarlo).

El giro es de las **dos placas**, no de un conector: todos los acoples entre
las mismas dos placas llevan el mismo, y una pila cuenta como sin girar.
`resuelve_alias` lo mira después de los acoples (paso 2b) y dice los dos que
no casan. En `T_PLACA` y en `--netlist`, `giro="180"`; en `--valida`,
«girado 180». `mcu-sim-build` lo comprueba también: un acople nuevo toma el
giro de los que ya hay entre esas placas, la casilla «Girado 180°» de sus
propiedades cambia todos a la vez (y no deja si hay una pila entre ellas), y
un fichero que no casa lo avisa en el panel.

No es el `giro` de una `<placa>` (fase de los dibujos girados), que gira su
dibujo y no toca los pines.

## 18. Placas y sistemas por su nombre: las carpetas de búsqueda

*09-12-2026.* Para tener un **catálogo propio** de placas y sistemas que use
los de `mcu-sim` —o los de otro catálogo— **sin rutas en el XML**. Un
`fichero=` relativo de una `<placa>` de un sistema se busca:

1. **junto al sistema**, como siempre (así lo que ya funcionaba sigue igual);
2. y si no está, en cada **carpeta de búsqueda, en su orden**: con dos
   ficheros del mismo nombre, vale el de la primera carpeta que lo tiene.

Sin `.xml` al final se prueba también con él (`fichero="nucleo_f446re"`). Lo
mismo vale para la placa o el sistema que se le da a `mcu-sim` en la línea de
órdenes si no está donde se dice. Una ruta absoluta va tal cual.

* **En `mcu-sim`** (`CarpetasBusqueda` y `busca_placa` en
  `parts/netlist_xml.h`): `--buscar CARPETA`, repetible, y detrás las de la
  variable de entorno `MCU_SIM_BUSCAR` (separadas por `:`; `;` en Windows).
  Si no está en ninguna, el error dice dónde se ha buscado. `--buscar` es de
  las que la ventana pone sola (`con_gui="no"` en `--argumentos`).
* **En `mcu-sim-gui`**: *Simulación ▸ Carpetas de búsqueda…* edita la lista
  —añadir, modificar, subir, bajar (o arrastrar) y quitar— y enseña el
  **catálogo** que resulta, con los tapados por otro del mismo nombre en
  gris; *Catálogo…*, junto a la placa en el diálogo de lanzamiento, elige una
  y escribe solo su nombre si así se encuentra. Va en la configuración
  (`busqueda.carpetas`; sin ella, `placas/` de `mcu-sim` si está junto a su
  ejecutable) y a `mcu-sim` como `--buscar`, también al preguntarle los MCUs
  y las memorias de la placa.
* **En `mcu-sim-build`**: *Archivo ▸ Carpetas de búsqueda…*, el mismo
  diálogo, y *Abrir del catálogo…*; su lista va en `mcu-sim-build.json`
  (`carpetas_busqueda`, con la misma omisión). Vale para leer los sistemas
  (`lee_sistema`), para validarlos (`--buscar` a `mcu-sim`) y para
  escribirlos: una placa nueva va **solo por su nombre** si por él se llega a
  ese mismo fichero (`nombre_si_se_encuentra`); si no —otra del mismo nombre
  la tapa, o su carpeta no está en la lista—, con su ruta relativa, como
  antes. Lo que no se cambia se escribe como estaba.
* **Lo que no se busca**: el firmware, los contenidos de las memorias y los
  dibujos siguen siendo rutas; y la lista de la ventana y la de
  `mcu-sim-build` son dos (cada una en su configuración): conviene que sean
  la misma.
* **Las pruebas**: `make gui-sistema` C27 (un sistema de un catálogo con las
  placas de `placas/` por su nombre, el sistema también por el suyo,
  `MCU_SIM_BUSCAR`, el orden con dos del mismo nombre, junto al sistema
  antes, lo que no está) y `make gui-argumentos`; en `mcu-sim-gui`,
  `prueba_carpetas` (K1–K8: la búsqueda, el catálogo, el diálogo, las dos
  configuraciones, leer y escribir sistemas, el diálogo de lanzamiento y,
  contra `mcu-sim`, que los dos eligen el mismo fichero) y `prueba_build`
  (un sistema del repositorio guardado en otra carpeta con sus placas por su
  nombre, validado y reabierto).
