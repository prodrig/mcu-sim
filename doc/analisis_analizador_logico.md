# Analizador lógico y osciloscopio de la simulación

**Estado:** análisis del 04-12-2026. **Las fases A, B, B2, C, D, E, F y G, hechas** (§10 a §14 y §16 a §18), con el retardo del disparo (§14.1) y el segundo nivel de los decodificadores —Modbus, registros y el ST7735S— (§19); cómo se guardan las sondas y el disparo, en §15 y §18. Compara dos maneras de
ver la simulación como en un analizador lógico o un osciloscopio digital
—cada flanco en su nanosegundo, con zoom, cursores y disparo—, con lo que
cambia en `mcu-sim` y en `mcu-sim-gui` y su coste (§6), y propone un camino
por fases (§7). Lo que hay que decidir, en §8. **Ampliado el mismo día**
con las sondas que no mandan cada valor sino la LEY de la curva —un tramo
lineal, cuadrático o exponencial— para que la ventana la interpole (§9).

## 1. La pregunta

Hoy la ventana ve la simulación a **instantáneas**: `T_INSTANTANEA` lleva el
valor de cada observable suscrito en los múltiplos de `periodo_ns` (unos
16,7 ms simulados a 60 Hz; `doc/protocolo.md` §4.1 de `mcu-sim-gui`). Es lo
que ve el ojo, y basta para un LED o un servo; pero entre dos instantáneas
pueden pasar diez mil flancos de un SPI, y la ventana no ve ninguno. Para
depurar un protocolo, medir un PWM o ver un rebote hace falta otra cosa:
**la historia completa** de unas pocas señales elegidas.

Las dos opciones planteadas:

1. **Como ModelSim**: que la simulación avance según evolucionan los
   componentes, sin instantáneas, y que se pueda ver cada cambio.
2. **Por el protocolo**: que con cada instantánea `mcu-sim` mande también
   la historia de cambios desde la anterior de los observables elegidos
   para captura detallada, y que la ventana la reconstruya.

## 2. Lo que hay hoy

* **`mcu-sim` ya es un simulador de eventos discretos**, como ModelSim: es
  SystemC. El tiempo no avanza a pasos fijos, sino de evento en evento, y
  cada nodo cambia exactamente cuando cambia. Las instantáneas **no son
  cómo simula**: son cómo se lo cuenta a la ventana. Un proceso
  (`EnlaceGui`, `parts/enlace_gui.h`) despierta cada `periodo_ns`, lee los
  observables suscritos y los manda. Lo que pasa entre dos lecturas se
  simula, pero no se cuenta.
* **Cada nodo eléctrico sabe cuándo cambia.** `AnalogNet::update()`
  (`common/analog_net.h`) resuelve el nodo y, si la tensión cambia más de
  0,1 mV o el nodo pasa a flotar o deja de flotar, notifica su evento. Ese es
  el sitio natural de una sonda: un instante exacto por cambio, sin mirar
  nada más. Y el nodo flotante es la «Z» de un analizador.
* **Los observables de una pieza** (`valor_observable(i)`,
  `parts/part_base.h`) se calculan **al leerlos**: no avisan cuando cambian.
  Un LED, un motor, el estado de un 74HC4518 o la persistencia de un
  segmento solo se pueden ver muestreándolos. Son 77 tipos de pieza.
* **El protocolo** ya sabe mandar «lo que ha pasado desde la anterior» sin
  perderlo: `T_SERIE` lleva los bytes de un puerto serie desde la vuelta
  anterior, a trozos, y no tira nada. `T_IMAGEN_RECT`, solo lo que cambió.
  Un tipo nuevo de mensaje **no sube la versión**: el que no lo conoce lo
  salta por su longitud.
* **SystemC trae `sc_trace` y escribe VCD**, pero solo de `sc_signal` y
  tipos simples dados **antes** de arrancar; los nodos (`AnalogNet`) son un
  canal propio, y los pads solo exponen su `PadDrive` (`pins/pad.h`). Una
  traza útil necesita un escritor propio, que es poco código.
* **Lo que el modelo no publica**: curvas continuas. Una tensión cambia a
  saltos, en los eventos. La carga de un condensador se calcula exacta
  entre dos cambios del nodo, pero el nodo solo se pone al día cada τ/5:
  un osciloscopio que mire el nodo verá escalones donde uno de verdad vería
  una curva. La curva exacta sí existe, dentro de la pieza; §9 estudia cómo
  mandarla sin mandar sus puntos.
* **La velocidad**: el modelo va de 55 veces más rápido que el tiempo real
  a más de 800 veces más lento, según la placa y lo que haga el firmware
  (`doc/analisis_gui.md`, `doc/analisis_puente_ethernet.md`). Esto decide
  cuánto tráfico genera una captura por segundo de reloj de pared.

## 3. Opción 1: como ModelSim

### 3.1 Lo que significa aquí

Como `mcu-sim` ya simula por eventos, lo que da ModelSim y aquí falta es:

1. **La grabación** de cada cambio de las señales elegidas, con su
   instante exacto (el `log` de ModelSim y su base de datos de ondas, WLF);
2. **el control del tiempo**: «avanza 200 µs», «para en t = 3 ms», «para
   cuando SCK baje con CS a 0», y ver las ondas hasta ese instante;
3. **un visor de ondas** que lea la grabación.

Lo que NO es: que la ventana reciba **cada evento a medida que ocurre**, en
paso cerrado con la simulación. Una ida y vuelta por TCP local cuesta
decenas de microsegundos; un SPI a 1 MHz son dos millones de flancos por
segundo simulado. En paso cerrado, un segundo simulado tardaría minutos solo
en esperas. Se descarta: el modelo graba en su proceso y manda o guarda la
grabación por lotes.

### 3.2 Cómo se haría

* **Un grabador** en `mcu-sim`: una lista de sondas —un nodo por su nombre
  (`N/u0.PA5`, `S/J5.3`), un pad, o un observable de una pieza— y, por
  cada una, una cola de cambios `(t_ns, valor)`. Las de nodo se enganchan a
  `AnalogNet::update()`: una comprobación de un puntero cuando el nodo no se
  graba, nada más. Las de observable, por muestreo fino (§5.2).
* **Un escritor de ondas**: VCD (texto; `real` para las analógicas, `wire`
  con `z` para las flotantes) o FST (binario, comprimido, el de GTKWave).
  `--ondas fichero.vcd --sonda N/u0.PA5 --sonda S/J5.3 ...`, o una lista en
  el XML de la placa o del sistema (`<sonda>`).
* **El control del tiempo**: órdenes nuevas en el protocolo —`T_AVANZA`
  (hasta un instante o durante un tiempo) y `T_PARA_SI` (una condición
  sobre las sondas)— sobre la pausa que ya existe (`T_PAUSA`).
* **El visor**: el que haya. **GTKWave, Surfer o PulseView** abren un VCD
  sin escribir nada; o el visor propio de la ventana (§4.3) leyendo el
  fichero.

### 3.3 Lo bueno y lo malo

* **Bueno**: la grabación es completa y exacta por construcción —no hay
  cola que se llene, el fichero crece—; sirve sin ventana, en lote y en
  integración continua (un VCD de referencia contra el que comparar); y con
  un visor externo el coste en la ventana es cero.
* **Malo**: no es en vivo, o lo es mal (un visor que relee el fichero). La
  onda no está junto a la ilustración, ni comparte su tiempo, ni se puede
  pulsar un botón y ver el rebote en el mismo sitio. Un VCD de muchas
  señales rápidas crece deprisa (cientos de MB por segundo simulado con un
  bus a varios MHz); FST lo reduce mucho, pero es un formato más que
  escribir.

## 4. Opción 2: la historia, por el protocolo

### 4.1 En `mcu-sim`

* **El mismo grabador** de §3.2, con las sondas que pide la ventana: una
  orden nueva, **`T_CAPTURA`** (como `T_SUSCRIBE`), con los observables y
  nodos elegidos, y para cada uno si es digital (con su umbral) o
  analógico (con una banda muerta, para no mandar cada 0,1 mV).
* **Un mensaje nuevo, `T_CAMBIOS`**, detrás de cada instantánea: los
  cambios de cada sonda desde la anterior, en orden de tiempo. El cuerpo,
  compacto —el tiempo, relativo a la instantánea anterior y en un entero de
  longitud variable; el valor, un bit en una sonda digital (0, 1 o Z) o un
  `float` en una analógica—: unos **3 bytes por flanco digital** y 6 por
  cambio analógico. Si una vuelta trae mucho, va a trozos, como `T_SERIE`.
* **Qué pasa si la ventana no da abasto**, que es la decisión de fondo. Hoy
  las instantáneas se tiran y se cuentan (`perdidas`). Con la historia hay
  dos maneras:
  * **Huecos dichos**: si la cola de cambios pasa de su máximo, se tira lo
    nuevo y el siguiente `T_CAMBIOS` dice «falta de t₁ a t₂». La ventana
    pinta el hueco rayado. La simulación no se frena.
  * **Captura completa**: con la cola llena, **la simulación espera** a que
    la ventana lea. No se pierde nada, y el modelo va al paso de la
    ventana, que es lo que hace ModelSim (que no deja de grabar). Lo elige
    quien captura.
* **El volumen**: las cuatro líneas de un SPI a 1 MHz transmitiendo sin
  parar son unos 4 millones de flancos por segundo SIMULADO (2 de SCK, hasta
  1 de MOSI y 1 de MISO), unos 12 MB. Con el modelo 100 veces más lento que
  el tiempo real, 120 kB/s de pared: nada. Con el modelo más
  rápido que el tiempo real y un bus a decenas de MHz, MB/s: ahí entra la
  captura completa o los huecos. Las sondas de una señal lenta (un botón, un
  LED, un PWM de 1 kHz) no cuestan nada.

### 4.2 En la ventana

* **Lo que guarda**: por sonda, los cambios en orden en un búfer circular
  con un presupuesto de memoria (64 MB, configurable); el valor en un
  instante es una búsqueda binaria. Los observables que no se capturan
  siguen como hoy.
* **Elegir qué se captura**: con el botón derecho sobre una pieza o un pin
  de la ilustración (hecho, §13.1), o desde el panel: «capturar». Se guarda con la
  disposición, como lo demás.

### 4.3 El visor (en las dos opciones)

Es lo que más cuesta, sea cual sea la opción, si se hace en la ventana:

* un eje de tiempo con zoom de nanosegundos a segundos y desplazamiento;
* las **digitales** como en un analizador (alto, bajo, Z, X), con el umbral;
  las **analógicas** como en un osciloscopio, dibujando por columna de
  píxeles el mínimo y el máximo de lo que cae en ella (sin eso, un millón
  de puntos no se pinta);
* **cursores** y medidas: periodo, frecuencia, ciclo de trabajo, el tiempo
  entre dos flancos;
* **disparo**: flanco, nivel o patrón de varias señales, con antes y
  después del disparo; modos único, normal y automático; «en marcha» y
  «parado»;
* y después, **decodificadores** de UART, SPI e I²C sobre las digitales.

Hecho a mano con `QPainter`, sin QtCharts: un `QWidget` en un panel
acoplable, junto a la ilustración, con el mismo tiempo.

### 4.4 Lo bueno y lo malo

* **Bueno**: en vivo, junto a la ilustración —se pulsa un botón y se ve el
  rebote—, con el mismo tiempo; aprovecha el protocolo y su manera de
  crecer sin cambiar de versión; la ventana elige qué sondas mientras
  corre.
* **Malo**: hay que decidir qué hacer cuando la ventana no da abasto (los
  huecos o frenar la simulación); y sin la opción 1, la captura vive solo
  en la ventana: para guardarla, la ventana exporta un VCD.

## 5. Lo que comparten

### 5.1 El grabador es el mismo

En las dos opciones el trabajo de `mcu-sim` es el mismo grabador; cambia
dónde va lo grabado —a un fichero o al protocolo—. Por eso no son
excluyentes: lo razonable es hacer el grabador una vez y darle las dos
salidas.

### 5.2 Los observables de las piezas

Los nodos avisan de cada cambio; las piezas no. Tres caminos, de menos a
más trabajo:

1. **Muestreo fino**: el grabador lee los observables de captura cada
   `periodo_captura` (1 µs, configurable) y apunta solo los que cambian.
   Cero cambios en las piezas; la resolución es la del periodo, y el coste,
   un despertar por periodo.
2. **Que la pieza avise**: un `notifica_cambio(i)` opcional en
   `ExtPartBase`, que llaman las piezas con estado propio cuando les cambia
   —la `Logica` al cambiar su estado, un motor al dar un paso—. Exacto, y
   pieza a pieza.
3. **Derivarlo del nodo**: casi todo lo que interesa en un analizador está
   en un nodo (la salida de un chip, el pin de un MCU, un segmento). Para
   esos, la sonda es el nodo y no hace falta la pieza.

Para empezar basta el 3 y el 1; el 2, para las piezas que lo pidan.

### 5.3 Lo que no cambia

La simulación: el grabador solo lee. Sin sondas, `AnalogNet::update()`
hace una comprobación más y nada más, así que **ningún invariante se mueve**
(`test407` y los demás, con el mismo resto). Las instantáneas siguen para
la ilustración.

## 6. Coste

| | Opción 1 (ondas a fichero, visor externo) | Opción 2 (historia por el protocolo y visor en la ventana) |
| :--- | :--- | :--- |
| `mcu-sim`: grabador, sondas en `AnalogNet` y muestreo fino | 3-4 días | 3-4 días (el mismo) |
| `mcu-sim`: salida | VCD (y FST): 1-2 días | `T_CAPTURA` y `T_CAMBIOS`, huecos y captura completa: 2-3 días |
| `mcu-sim`: control del tiempo (`T_AVANZA`, `T_PARA_SI`) | 2-3 días | Opcional (§7, fase E) |
| Ventana: búfer y selección de sondas | — | 2-3 días |
| Ventana: visor (eje, digitales, analógicas, cursores, medidas) | — (GTKWave) | 6-8 días |
| Ventana: disparo | — | 2-3 días |
| Decodificadores UART, SPI, I²C | Los del visor externo | 3-5 días (aparte) |
| Pruebas y documentación | 2 días | 4-5 días |
| **Total** | **unas 2 semanas** | **unas 4 semanas** (sin decodificadores) |

**Riesgos.** En las dos: el rendimiento del grabador con muchas sondas
rápidas, que se mide antes de seguir (fase A). En la 2: la cola y su
política, y pintar millones de puntos sin que la ventana se arrastre (el
mínimo y máximo por columna lo resuelve). En la 1: el tamaño de los
ficheros, y que un visor externo no sabe nada de la placa (los nombres son
los de los nodos).

## 7. Propuesta: por fases

| Fase | Qué | Para qué |
| :--- | :--- | :--- |
| **A** | El grabador en `mcu-sim`: sondas de nodo en `AnalogNet::update()`, muestreo fino de observables, y salida a **VCD** (`--ondas`, `--sonda`) | Lo de la opción 1, con GTKWave como visor. Valida el grabador contra un visor que ya existe y mide su coste. Sirve en lote y en pruebas: un VCD de referencia |
| **B** | `T_CAPTURA` y `T_CAMBIOS`, con huecos dichos y la captura completa como opción | La opción 2 en el modelo |
| **B2** | Los tramos (§9): recta y exponencial en `T_CAMBIOS`, el compresor de tramos rectos y la ley en las piezas que la conocen | Curvas exactas con pocos registros |
| **C** | En la ventana, el búfer, la selección de sondas y un visor **digital**: eje, zoom, cursores, medidas, exportar a VCD | El analizador lógico |
| **D** | Las analógicas (mínimo y máximo por columna) y el **disparo** | El osciloscopio |
| **E** | `T_AVANZA` y `T_PARA_SI`: avanzar un tiempo, y parar la simulación en el disparo (hecha, §16) | Lo que falta de ModelSim: parar donde pasa |
| **F** | Decodificadores UART, SPI e I²C (hecha, §17) | Leer el protocolo en las ondas |
| **G** | Las sondas y el disparo en el XML de la placa (`<sonda>`, `<disparo>`), conservados por `mcu-sim-build` (§15; añadida el 08-12-2026; hecha, §18) | Que un ejemplo venga con sus sondas y su disparo |

Así la opción 1 sale casi gratis al principio (fase A) y la 2 se construye
encima, sin hacer dos veces el trabajo del modelo.

## 8. Lo que hay que decidir

1. **¿Las dos opciones, por fases (§7), o solo una?** Propuesta: las dos,
   por fases, empezando por A.
2. **¿Huecos o captura completa cuando la ventana no da abasto?**
   Propuesta: huecos dichos por omisión, y captura completa a elección.
3. **¿VCD o FST?** Propuesta: VCD primero (texto, lo lee todo el mundo); FST
   si el tamaño molesta.
4. **¿Las sondas en la placa (`<sonda>`) o solo en la línea de órdenes y en
   la ventana?** Propuesta: las tres; en la placa, para que un ejemplo venga
   con sus sondas puestas.
5. **¿Muestreo fino de observables, o que avisen las piezas?** Propuesta:
   muestreo fino para todas, y `notifica_cambio` solo en las que lo pidan
   (la `Logica`, los motores).
6. **¿El visor en un panel acoplable de la ventana o en otra ventana?**
   Propuesta: panel acoplable, con el mismo tiempo que la ilustración.
7. **¿Qué tramos?** (§9.2) Propuesta: escalón, lineal y exponencial; la
   cuadrática, no (§9.4).
8. **¿Con qué error por omisión comprime una sonda analógica?** (§9.3)
   Propuesta: 1 mV, o el 0,1 % de la escala del observable si es mayor.
9. **¿La ley en el nodo, o solo en la pieza?** (§9.5) Propuesta: en la
   pieza primero; en el nodo, si hace falta, en una fase aparte.

## 9. Sondas que mandan la ley, no los puntos

*Ampliación del 04-12-2026.* Una sonda analógica no tiene por qué mandar
cada valor: le basta mandar lo necesario para que la ventana **interpole**
la curva entre dos registros. Con un tramo lineal —{valor inicial, valor
final, tiempo}— o uno más rico, la carga de un condensador se manda con
unos pocos números en vez de un punto por cada 0,1 mV.

### 9.1 Cuántos puntos hay, de verdad

El ejemplo: un condensador que se carga a 3,3 V con τ = 1 ms, durante 5τ.

| Cómo se manda | Registros | Error máximo |
| :--- | ---: | :--- |
| Un punto por cada 0,1 mV de cambio (el umbral de `AnalogNet`) | 32 777 | 0,1 mV |
| Lo que hace hoy el modelo: el nodo se pone al día cada τ/5 | 25 | **0,6 V** (el primer escalón) |
| Tramos lineales con un error de 1 mV | 38 | 1 mV |
| Tramos cuadráticos con un error de 1 mV | 8 | 1 mV |
| **Un tramo exponencial** {t₀, v₀, v∞, τ} | **1** | **0** (la ley del modelo) |

(Contados con una segmentación voraz sobre la curva exacta.)

Dos conclusiones. La primera: el problema de hoy no son los demasiados
puntos, sino **los pocos**. El `Condensador` (`parts/bus_potencia.h`) se pone
al día en cada cambio del nodo y, mientras le queda camino, cada τ/5 (entre
1 µs y 1 ms); entre medias, el nodo no cambia. La segunda: **la curva exacta
ya está en la pieza**, y es exponencial: `vc = vx + (vc₀ − vx)·e^{−(t−t₀)/τ}`,
válida mientras no cambie lo de fuera. Mandar esa ley es mandar la verdad
del modelo, con cuatro números, una vez.

No es un caso aislado. La misma ley la usan el RC del reinicio automático
del ESP32 (`parts/auto_reset_esp.h`), la persistencia de un LED
(`parts/ext_parts.h`), los modelos térmicos y las corrientes medias de los
drivers (`parts/driver_pap.h`, `parts/controlador_motor.h`,
`parts/potencia.h`, `parts/puente_h.h`, `parts/motor_cc.h`). Las rampas
—la posición de un servo, un motor a par constante— son lineales.

### 9.2 Los tramos

| Tramo | Lo que se manda | Para qué |
| :--- | :--- | :--- |
| **Escalón** | {t, v} | Lo digital, y lo de hoy: el valor se queda hasta el siguiente |
| **Lineal** | {t₁, v₁}: del final del tramo anterior a este punto en recta | Rampas, y cualquier curva aproximada (§9.3) |
| **Exponencial** | {t₀, v₀, v∞, τ} | La carga y descarga de un RC, las medias, lo térmico: **exacto** |
| Cuadrático | {t₁, v₁, curvatura}, o Hermite cúbico con las pendientes | Curvas sin ley conocida, aproximadas con menos tramos que la recta |

Cada tramo vale **hasta el siguiente registro de su sonda**, y no hace falta
cerrarlo: un exponencial que empezó hace un rato y sigue sigue valiendo, y la
ventana lo evalúa hasta el instante de la última instantánea. La curva se
dibuja en cada fotograma sin que llegue nada nuevo.

En `T_CAMBIOS` (§4.1) cada registro lleva un tipo de tramo: el escalón, como
estaba (3 a 6 bytes); el lineal, unos 8; el exponencial, unos 12 (el tiempo
en un entero de longitud variable, v∞ y τ en `float`; v₀ es el final del
tramo anterior, y si no lo es va también). Pintarlo cuesta lo mismo: el
mínimo y el máximo de una exponencial o una recta en una columna de
píxeles están en sus extremos.

### 9.3 De dónde salen los tramos

**a) La pieza dice su ley (exacto).** Una función opcional en
`ExtPartBase`, `tramo_observable(i, Tramo&)`, que devuelve la ley vigente
del observable *i* —escalón, recta o exponencial, con sus números—, y un
aviso cuando cambia, el `notifica_cambio(i)` de §5.2. El `Condensador` ya
calcula `vx_` y `tau_` en `mira_fuera()`: avisa ahí si cambian, y en sus
pasos de τ/5 no manda nada, porque siguen la misma ley. Las piezas sin ley
siguen como estaban. Es pieza a pieza: el condensador, el RC del ESP32, la
persistencia del LED y las medias, unas pocas familias.

**b) La sonda comprime (aproximado, para todo).** El grabador recibe los
valores como hoy —cada cambio de un nodo, o el muestreo fino de un
observable— y solo manda los extremos de los tramos rectos que caben en
un error ε: el algoritmo de la «puerta giratoria» (*swinging door*) de los
historiadores de proceso, que va punto a punto, sin memoria de los
anteriores, y cierra un tramo cuando el siguiente punto se sale. No toca
ninguna pieza, sirve para cualquier sonda analógica, y el error es el que
se elige (§8.8). Lo que no puede es inventar lo que no hay: de los
escalones de τ/5 de hoy saca escalones bien comprimidos, no la curva.

Se complementan: (a) da la curva exacta donde la pieza la conoce; (b) quita
el exceso de puntos donde no la conoce —un observable muestreado cada 1 µs,
una señal filtrada—. Las sondas digitales no usan ninguna de las dos: un
flanco ya es un registro.

### 9.4 ¿Y la cuadrática?

Aproxima la exponencial con muchos menos tramos que la recta (8 frente a
38 en el ejemplo de §9.1), pero **la exponencial es exacta con uno**, y las
curvas del modelo son casi todas exponenciales o rectas. Donde no hay ley,
un compresor cuadrático gana a la recta, pero es más difícil de hacer en
línea y bien —ajustar una parábola a una ventana que crece, decidir cuándo
cortar— y su error es menos fácil de garantizar. Propuesta: escalón, recta y
exponencial ahora; la cuadrática (o un Hermite cúbico, que empalma sin
picos) solo si aparece una curva que lo pida.

### 9.5 La ley en el nodo

Lo de §9.3a da la ley de un **observable** de la pieza —la `tension` del
condensador—, no la del **nodo** que lo une a lo demás. Que el nodo también
la tenga es posible: un nodo es la superposición de los Thévenin de sus
drivers, y si uno solo sigue una exponencial y los demás están quietos, el
nodo sigue una exponencial con la misma τ. Habría que llevar la ley en
`AnalogDrive` y combinarla en `AnalogNet::update()`; con dos exponenciales
de distinta τ en el mismo nodo ya no es una sola, y se vuelve a los puntos.
Es más delicado y toca el corazón eléctrico: mejor aparte, si hace falta.

Mientras tanto hay una diferencia que conviene enseñar, no esconder: la
curva de la pieza es la verdad del condensador, pero **lo que ven las demás
piezas** es el nodo, a escalones de τ/5. Un comparador conectado al
condensador conmuta cuando el escalón cruza su umbral, no cuando lo cruza la
curva. El visor puede pintar las dos —la curva y, en tenue, los escalones
del nodo—: es un aviso honesto de la precisión del modelo.

### 9.6 En la opción 1

Un VCD no sabe de leyes: solo de valores en instantes. Al escribirlo, el
grabador **muestrea cada ley** con el error ε (o la convierte en tramos
rectos, que el visor externo une). La ventaja de mandar leyes es sobre todo
de la opción 2, o de un formato propio.

### 9.7 Coste

| | Días |
| :--- | ---: |
| `mcu-sim`: los tipos de tramo en el grabador y en `T_CAMBIOS` | 1-2 |
| `mcu-sim`: el compresor de tramos rectos (puerta giratoria), con su ε por sonda | 1-2 |
| `mcu-sim`: `tramo_observable` y `notifica_cambio` en `ExtPartBase`, y la ley en el condensador, el RC del ESP32, la persistencia del LED y las medias | 2-3 |
| Ventana: evaluar y pintar rectas y exponenciales hasta la última instantánea; las medidas sobre la ley | 1-2 |
| Pruebas: la carga del ejemplo de §9.1 llega en un registro y la ventana la evalúa con error cero; el compresor respeta ε | 1-2 |
| **Total** | **6-11 días**, sobre los de §6 |
| (Aparte) la ley en el nodo (§9.5) | 3-5, con más riesgo |
| (Aparte) el compresor cuadrático | 2-3 |

En las fases de §7 entra como **B2**, detrás de `T_CAMBIOS` (B) y antes de
las analógicas en la ventana (D): sin tramos, la fase D pintaría los
escalones de hoy.

## 10. Lo hecho: la fase A

*04-12-2026.* El grabador y su salida a VCD, en `mcu-sim`:

* **`parts/grabador.h`**, el `Grabador`: las sondas, resueltas contra los
  nodos y las piezas ya montados, y el VCD. Una sonda de nodo se engancha
  con `analog_net_if::pon_sonda` (`common/analog_net.h`): `AnalogNet::update()`
  la llama cuando su tensión cambia más de 0,1 mV o pasa a flotar o deja de
  flotar, lo mismo que despierta a quien espera su evento. Sin sondas, un
  puntero nulo que mirar; **ningún invariante se mueve** (`test407`, 2225
  con el mismo resto). Una sonda de observable se muestrea cada
  `--sonda-periodo` ns en un proceso propio, que no existe si no hay ninguna.
* **La línea de órdenes**: `--vcd FICHERO`, `--sonda REF[:digital|analogica[:umbral]]`
  (desde la fase B, `[:umbral|banda]`: el tercer campo de una analógica es su
  banda muerta, §11)
  (repetible) y `--sonda-periodo NS`. Se llama `--vcd` y no `--ondas`, como
  decía §3.2, porque `--ondas` ya existía: es la onda cuadrada de los relojes
  internos. Una sonda sin `--vcd`, un `--vcd` sin sondas, un nombre que no
  existe —en un sistema, con la pista del cualificado: «¿Querias decir
  N/u0.PA5?»—, un observable que la pieza no tiene —con los que tiene—, un
  tipo o un umbral que no valen y una sonda repetida son errores que dicen
  qué hacer.
* **El VCD**: la escala de SystemC (1 ps); cada sonda en su ámbito, partida
  por `/` y `.`; `wire` las digitales (0, 1, `z`) y `real` las analógicas; la
  misma pedida digital y analógica, la analógica con `_v`; los valores
  iniciales en `$dumpvars`; y a cada instante, solo lo que ha cambiado (los
  deltas de un mismo instante se juntan y vale el último). Sin fecha: dos
  ejecuciones dan el mismo fichero. Se cierra al acabar, también con Ctrl-C.
* **`placas/sondas_demo.xml`**: un reloj de 100 kHz, un 74HC393, un
  condensador de reset y un LED, con la orden en la cabecera.
* **`make ondas`** (`verif/ondas.py`, 39 comprobaciones, también en la
  integración continua): `--valida`, la cabecera y los tipos, el reloj cada
  5 µs exactos, cada salida del contador tras la bajada de la anterior con
  el mismo retardo y la mitad de flancos, el condensador a escalones (el
  primero, 3,3/e tras un τ), el LED muestreado siguiendo a su nodo con el
  periodo de retraso como mucho, el umbral y el tipo, el mismo fichero dos
  veces, un sistema con el blinky en `N/u0.PA5` cada 200 ms, y once errores.

**Lo que se vio al hacerlo**, y no es del grabador:

* **Un reset lento deja el contador en X.** Con τ = 100 µs, el `CLR` del
  393 pasa entre VIL y VIH con el reloj en marcha y la cuenta se queda en X
  (1,65 V en una sonda analógica), como en un chip de verdad. En la demo el
  condensador suelta el reset en 1 µs, antes del primer flanco.
* **Un condensador tras una resistencia no se entera de un cambio pequeño.**
  Con una `Resistencia` de 10 kΩ desde un reloj, el `Condensador` no se carga:
  su ESR (0,1 Ω) sujeta el nodo, el cambio que deja la resistencia es de
  33 µV, por debajo de los 0,1 mV con que el nodo avisa, y el condensador, que
  solo despierta con el evento del nodo, no vuelve a mirar. Con una fuente
  fija desde el principio sí se carga. Le pasa también al reset de un
  pulsador al soltarlo, y al banco `placas/logica_contador7.xml`, que se
  queda en 0 después de pulsar SR: explicado, con las medidas, en
  `doc/todo.md` (P-25). Arreglado el 07-12-2026: el condensador se despierta
  también cuando cambian los drivers de su nodo. Revisadas con las sondas
  las demás piezas que sujetan un nodo con poca resistencia: tenían
  lo mismo —la `Fuente` con límite o con media, el `Regulador` y el
  `Mosfet`—: arregladas igual (`make ondas`, O11). La `Resistencia` pequeña
  también: arreglada con un error del `Amplificador` que salió al hacerlo
  (`doc/todo.md`, P-26; `make ondas`, O12).
* **Lo que deja ver un condensador también va a escalones**: su `tension` es
  la del último paso, no la de ahora. La curva, en la fase B2 (§9).

**Lo que queda para otras fases**: las sondas en el XML de la placa
(`<sonda>`; §8.4) van con la fase C, porque `mcu-sim-build` tiene que saber
conservarlas; FST (§8.3), si el tamaño molesta.

## 11. Lo hecho: la fase B

*08-12-2026.* La opción 2 en el modelo (§4.1): la ventana pide unas sondas y
recibe **cada cambio** por el protocolo. En `mcu-sim` y en `mcu-sim-gui`:

* **El protocolo** (`common/protocolo.h`, el mismo fichero en los dos
  repositorios; sin subir la versión): **`T_CAPTURA`** (`0x800A`) pide las
  sondas —una por línea, con la sintaxis de `--sonda`—, con un `id` que vuelve
  en cada respuesta, el modo y el periodo de las de observable; **`T_CAMBIOS`**
  (`0x0018`) trae los cambios. Cada registro: el tiempo desde el anterior en
  **picosegundos**, como un `varint`; la sonda y su clase —0, 1, Z o
  analógica— en otro; y el valor, un `float`, solo si es analógica. Un flanco,
  **3 a 5 bytes** (4,6 de media en la demo, con los instantes de un reloj de
  100 kHz). El código que los escribe y los lee, `pon_cambio()` y
  `lee_cambios()`, está en `common/proto_io.h`, que también es el mismo en los
  dos. Lo que se promete, en `doc/protocolo.md` §4.1 y §4.2 de `mcu-sim-gui`.
* **La captura** (`parts/captura.h`): las sondas se resuelven igual que las de
  `--sonda` (`resuelve_sonda()`, sacada del grabador), se enganchan a sus nodos
  y las de observable se miran cada `periodo_ns`. Cada cambio va a una cola;
  **a igual instante vale el último** —sobrescribe el suyo si sigue en la
  cola: los deltas no llegan a la ventana— y **lo que no cambia no se apunta**.
  El primer `T_CAMBIOS` de una captura trae los valores de partida.
* **Varias sondas en un nodo**: `analog_net_if::pon_sonda` ahora añade y
  `quita_sonda` quita, para que el VCD de `--vcd` y la captura de la ventana
  miren el mismo nodo a la vez.
* **La banda muerta** (§4.1, «con una banda muerta, para no mandar cada
  0,1 mV»): el tercer campo de una sonda analógica —`clr:analogica:0.01`—.
  En la captura vale **1 mV** en un nodo y **la milésima de su escala** en un
  observable si no se dice; en el VCD, 0, como antes. Antes ese campo era un
  error («una sonda analógica no tiene umbral»).
* **Si la ventana no lee** (§8.2, lo propuesto): **huecos dichos** por
  omisión —`CAP_HUECOS`: la cola no pasa de `max_cambios`, lo que llega con
  ella llena se tira, y cuando baja a la mitad el siguiente `T_CAMBIOS` lleva
  el hueco y, en su final, un registro por sonda con su valor de entonces— y
  la **captura completa** a elección —`CAP_COMPLETA`: el enlace no cede el
  hilo mientras la captura tenga algo o la salida esté llena; la simulación va
  al paso de la ventana, y entre tanto se atienden `T_PING`, `T_PARA`,
  `T_PAUSA` y otro `T_CAPTURA`—.
* **El enlace** (`parts/enlace_gui.h`) saca los cambios en cada vuelta, cada
  100 µs simulados, detrás de las instantáneas y a trozos de 64 kB; lo que
  queda de una captura sale antes de la siguiente; si la ventana se va, se
  apaga. Un `T_CAPTURA` que no vale se contesta con un `T_AVISO` y sigue el
  anterior; uno que vale, con un `T_AVISO` de `N_INFO` que dice qué es cada
  sonda. El que llega antes de `T_ARRANCA` se guarda (`gui_cliente.h`) y graba
  desde t = 0.
* **En la ventana**, `Sesion::captura()` manda `T_CAPTURA` y `cambios()`
  entrega cada `T_CAMBIOS` leído, con su hueco; lo que no mide lo que dice va a
  `problema()`. Guardarlo y pintarlo es la fase C.
* **Las pruebas**: **`make gui-captura`** (`verif/gui/captura.py`, 31
  comprobaciones, en la integración continua) hace de ventana contra
  `placas/sondas_demo.xml` y graba **las mismas sondas en un VCD en la misma
  ejecución**: los nodos dan exactamente los mismos cambios, en el mismo
  picosegundo; los observables, con un periodo de muestreo de diferencia como
  mucho —el VCD y la captura los miran en el mismo instante desde dos
  procesos, y el orden de los deltas decide si ven ya el valor nuevo—. Y en
  marcha, el reemplazo y el apagado, lo que no vale (desde el 11-12-2026, C3
  lo manda a 0,5 ms de una simulación de 6, no a 1 de 3: en Ubuntu 26.04, con
  la máquina cargada, el `T_ESTADO` que lo dispara se leyó tarde y tres de los
  cuatro llegaron con la simulación ya acabada, cuando ya no se aplica nada;
  reproducido aquí con la CPU ocupada), los huecos con una cola
  de 4 registros y la captura completa con la misma cola, sin que falte un
  flanco. `make ondas` (49) prueba la banda muerta en el VCD; en
  `mcu-sim-gui`, `prueba_sesion` G7 (los mensajes contra un modelo falso) y
  `prueba_cruzada` G13 (contra el `mcu-sim` de verdad: el reloj de la demo,
  un cambio cada 5 µs exactos). **Ningún invariante se mueve** (`test407`,
  2225, el mismo resto).

## 12. Lo hecho: la fase B2

*08-12-2026.* Los tramos de §9, en `T_CAMBIOS`:

* **El formato**: la clase pasa a 3 bits —`sonda·8 + clase`—, con dos nuevas:
  **RECTA** (4: un `float`, el valor aquí, al que se ha llegado en línea recta
  desde el punto del registro anterior de la sonda) y **EXPONENCIAL** (5: tres
  `float`, v0, v_inf y τ en segundos, desde aquí hasta el registro siguiente).
  Sin subir la versión: no hubo un `mcu-sim` publicado con la de 2 bits. La
  cuadrática, no (§9.4, lo propuesto).
* **La ley en la pieza** (§9.3a): `ExtPartBase::ley_observable(i, Ley&)`,
  virtual, `{t0_s, v0, v_inf, tau_s}`. El **condensador** la tiene para su
  `tension` y su `corriente`. La captura la mira en cada muestra y manda una
  EXPONENCIAL en el instante en que la ley empieza —el de un flanco, en su
  picosegundo, aunque la muestra llegue un microsegundo después— solo si es
  otra curva: más lejos que su banda muerta en el punto de la nueva, u otra
  v_inf u otra τ. Hace falta así, y no «una por flanco» como se suponía en
  §9.1: la resistencia y el condensador se resuelven por relajación, y el
  modelo ve en cada paso de τ/5 una asíntota algo distinta (3,14 V, 3,17,
  3,19… hacia 3,3). Con la banda de omisión (19 mV en la `tension`) son
  38 leyes en 30 ms de un RC de 1 ms cargado y descargado a 100 Hz, frente a
  30 000 muestras; con una de 1 µV, una por paso del modelo (128), y cada
  escalón que escribe el VCD es la ley en su paso con 5 nV de diferencia.
  Las demás familias de §9.1 (el RC del ESP32, la persistencia del LED, las
  medias) pueden añadir su ley igual, cuando haga falta.
* **Las rectas** (§9.3b): una analógica de observable sin ley se junta en
  tramos con la **puerta giratoria**: mientras haya una recta desde el último
  punto mandado que pase a menos de la banda de todas las muestras, sigue; si
  no, se cierra en la muestra anterior por el medio del pasillo. Ninguna
  muestra queda a más de la banda; el tramo abierto se cierra en cada
  `T_CAMBIOS`. Con banda 0, a escalones, como en la fase B. Las de **nodo**
  siguen a escalones: un nodo cambia a saltos, en sus eventos, y unir dos
  saltos con una recta sería inventar.
* **La cola** se mantiene en orden de tiempo metiendo en su sitio lo que
  llega con un instante anterior a ahora —el de una ley, el de la muestra que
  cierra una recta—, nunca antes de lo ya mandado.
* **Las pruebas**: `make gui-captura` (39): C7, la ley del condensador
  —una en el picosegundo de cada flanco, τ = 1,0001 ms, cada escalón del VCD
  en su ley, menos leyes con la banda de omisión y a menos de ella, y la
  corriente igual— y C8, la energía del mismo condensador en rectas, con
  ninguna de 12 000 muestras a más de la banda y 159 registros. En
  `mcu-sim-gui`, `prueba_sesion` G7 lee una RECTA, una EXPONENCIAL y una clase
  que no existe.

## 13. Lo hecho: la fase C

*08-12-2026.* El analizador lógico en la ventana (§4.2 y §4.3), en
`mcu-sim-gui`; aquí no cambia nada:

* **Lo guardado** (`src/historia_ondas.h`, en la biblioteca `sesion`, sin Qt
  Widgets): por sonda, los registros de `T_CAMBIOS` en orden —a igual
  instante, el último—, y los huecos. El valor en un instante es una búsqueda
  binaria con sus tramos de la fase B2: un escalón se queda, una exponencial
  sigue su ley y una recta une dos puntos. Con un **presupuesto** de 64 MB
  (`analizador.mb`): pasado, se olvida el primer cuarto del tiempo guardado, y
  cada sonda se queda con su valor en el corte —una exponencial, movida allí
  con su valor; lo de después sigue igual—.
* **Las medidas** de una digital entre dos instantes: flancos, periodo (la
  media entre subidas), frecuencia, ciclo de trabajo en los periodos enteros y
  los pulsos a 1 más corto y más largo.
* **Exportar a VCD**, como el de `--vcd`: 1 ps, ámbitos por `/` y `.`, `wire`
  y `real`; las leyes y las rectas, muestreadas cada microsegundo.
* **El visor** (`src/visor_ondas.h`), con QPainter: el eje con marcas de 1, 2 o
  5 por potencia de diez; una digital alta, baja o Z (amarilla, en medio), y
  una **barra** donde hay más de un cambio por píxel —una búsqueda binaria por
  columna: un millón de flancos cuestan lo que mil—; una analógica con su
  valor en cada columna y la escala de lo que se ve (el mínimo y el máximo por
  columna, con el disparo, son la fase D); los huecos, rayados; la rueda acerca
  alrededor del ratón, arrastrar desplaza, «Ajustar» y «Seguir»; y dos
  **cursores**, que se pegan a un flanco a menos de 6 píxeles.
* **La pestaña «Analizador»** (`src/analizador.h`): las sondas con la sintaxis
  de `--sonda` y un autocompletado de los nodos y los observables de la placa;
  se recuerdan por placa en la configuración y **se piden solas con T_LISTO**,
  antes de arrancar; en marcha, con «Capturar». El modo, con huecos o
  completa. Abajo, Δt y 1/Δt entre los cursores y las medidas de la sonda
  elegida. La guía de usuario de la ventana lo cuenta, con una imagen (§4.5).
* **Las pruebas**: `prueba_analizador` (37: lo guardado, las medidas, los
  huecos y el presupuesto, el VCD, el visor pintado píxel a píxel con la
  rueda, los cursores y el arrastre, la pestaña, la ventana con un modelo
  falso, y —con `MCU_SIM`— la ventana entera contra `placas/sondas_demo.xml`);
  y `prueba_cruzada` G14, contra `mcu-sim`: ck mide 100 kHz al 50 %, y el VCD
  que exporta la ventana tiene los mismos cambios que el `--vcd` de la misma
  ejecución.

**Lo que no entra**: las sondas en el XML
de la placa (`<sonda>`, §8.4), que piden que `mcu-sim-build` las conserve:
por ahora se recuerdan en la configuración de la ventana.

### 13.1 Las sondas con el botón derecho en la ilustración (hecho)

El botón derecho sobre la ilustración trae, en una sección «Sondas del
analizador» detrás de los mandos de la pieza si los tiene, **las sondas de
ese punto**: lo que dejan ver las piezas que hay debajo (`pieza.observable`)
y el **nodo** de cada patilla dibujada (un elemento `pieza.patilla` del SVG)
cuya caja —con medio milímetro de margen— contiene el puntero; en un sistema,
calificado (`N/u0.PA5`) si hace falta. Cada una es una acción con casilla: un
clic la elige y le pone el **tick** a la izquierda; otro, la quita y el tick
se va. El menú (`MenuSondas`, un `QMenu` que no se cierra al pulsar una sonda)
sigue abierto para que se vea, y se cierra con Esc o fuera. `VistaPlaca` emite
`alterna_sonda(sonda, elegida)`; la ventana lo pasa a la pestaña
(`Analizador::anade`/`quita`) y le devuelve la lista con `pon_sondas`, para que
el tick diga lo elegido también desde la pestaña. Las pruebas:
`prueba_ilustracion` I30 (las sondas de cada punto, el tick que va y viene con
el menú abierto, los mandos delante) y `prueba_analizador` A7 (la ilustración y
la pestaña, en los dos sentidos).

**Lo que queda**, en las fases de §7: D (hecha, §14); E, avanzar y parar
donde pasa; F, los decodificadores; y, de §9, la ley en el nodo (§9.5).

## 14. Lo hecho: la fase D

Toda en `mcu-sim-gui`; el modelo no cambia —el disparo mira lo que ya llega
en `T_CAMBIOS`—, y parar la simulación en él es la fase E.

* **Las analógicas como en un osciloscopio** (`src/visor_ondas.cpp`): en cada
  columna de píxeles, una barra del mínimo al máximo de lo que cae en ella
  (`HistoriaOndas::extremos` entre los dos bordes de la columna: los
  escalones, con su valor de antes y el de después; una exponencial o una
  recta, monótonas, por sus extremos). Las columnas vecinas comparten el
  borde, así que la traza sale seguida; y lo que oscila más deprisa que un
  píxel se ve como una banda, no como el valor suelto en un instante.
* **El disparo** (`src/disparo.h`, en la biblioteca `sesion`, sin widgets).
  `busca_disparo(h, d, desde, hasta)` da el primer instante que lo cumple:
  * **flanco**: una digital que sube (0→1), baja o cualquiera; una
    analógica, que cruza el nivel. Entre dos registros el valor es monótono
    —quieto, exponencial o recta—: si los extremos del tramo lo cruzan, el
    instante se busca partiéndolo en dos hasta el picosegundo; en un
    escalón, el del registro. La Z no cruza nada;
  * **nivel**: que la sonda esté por encima o por debajo (una digital, del
    0,5): si ya lo está, `desde`;
  * **patrón**: varias digitales a 0, 1 o X; recorre los registros de todas en
    orden y dispara donde empieza a cumplirse.

  Las sondas se nombran como se pidieron o por su nombre (`qd`,
  `CR.tension`); una que no se captura no dispara.
* **El disparador** (`Disparador`): **único** —el primero después de
  armarlo, y se para—; **normal** —la última adquisición completa, el
  disparo con lo de después hasta llenar la vista; uno al que le falta lo de
  después espera a la siguiente llegada, y la siguiente se busca donde acaba
  la anterior (como poco una centésima de vista después, para que un nivel
  que se sigue cumpliendo no dispare en cada picosegundo)—; y **automático**
  —como el normal, y si pasa una vista entera de tiempo simulado sin
  disparo, lo último—. La **posición**, la parte de la vista antes del
  disparo, 50 % por omisión; el ancho es el de la vista. Lo ya mirado no se
  vuelve a recorrer: cada llegada cuesta lo que trae.
* **En la pestaña**: una fila «Disparo» —tipo, sonda, sentido, nivel,
  patrón, modo, «% antes» y «En marcha»/«Parado»— y a la derecha dónde
  disparó y cuántos van. Con disparo, «Seguir» se apaga; sin él, vuelve.
  Cambiar algo lo arma otra vez desde lo último que llegó; una captura nueva,
  desde su principio. En el visor, una línea naranja con una T en el eje, y
  el nivel de una analógica, punteado.
* **Las pruebas**, en `prueba_analizador`: A9 (el flanco de una digital, el
  cruce de 1,65 V de una exponencial en τ·ln 2 —6,931 µs con τ = 10 µs— al
  picosegundo, el de una recta y el de un escalón, el nivel que ya se cumple,
  el patrón de dos digitales), A10 (los tres modos, con lo capturado
  llegando a trozos de 100 µs), A11 (una analógica con diez cambios por
  píxel llena su columna de 0 a 3,3 V; la línea del disparo), A12 (la
  pestaña: único que se para con la vista alrededor, otra vez en marcha, sin
  disparo) y A8 contra `mcu-sim` con `placas/sondas_demo.xml`: un disparo
  normal en `qd` armado antes de arrancar deja la vista en su última subida
  completa, y `CR.tension`, al descargarse, cruza 3 V en 95,3 ns —1 µs ·
  ln(3,3/3)—. La guía de usuario de la ventana lo cuenta, con una imagen
  (§4.5).

**Lo que no entra**: el disparo no se guarda (§15); no hay retención
(*holdoff*) aparte de la vista, ni disparo por anchura de pulso o por
secuencia. Parar la simulación en él es la fase E (§16).

### 14.1 El retardo del disparo, `dly` (hecho)

Un disparo puede llevar un **retardo**: se hace efectivo ese tiempo después
de cumplirse su condición. `rst=1 dly=1ms` dispara 1 ms después de que `rst`
llegue a 1. En `Disparo`, `retardo_ps`; `Disparo::lee_tiempo` lee `1ms`,
`2.5 us`, `250µs`, `40ns`, `100ps` o `1s` (sin unidad, solo el 0), y
`lee_patron` acepta `dly=` entre las sondas del patrón, también con la unidad
aparte (`dly=250 us`). En la pestaña, un campo «dly» al lado del patrón, para
los tres tipos; el `dly=` escrito en el patrón manda sobre él.

El `Disparador` guarda la condición cumplida como **pendiente** hasta que lo
capturado llega a su instante más el retardo (y, en los modos normal y
automático, a lo de después hasta llenar la vista): solo entonces dispara,
con la vista alrededor del instante **efectivo**. `t_condicion()` dice el de
la condición. La siguiente adquisición se busca detrás de la efectiva, así
que lo que se cumple durante el retardo no cuenta como otra condición
—como la retención de un osciloscopio—. En el visor, la condición es una
línea naranja a trazos, unida abajo al disparo con lo que dura el retardo.

Las pruebas, `prueba_analizador` A13: los tiempos que se leen y los que no
(sin unidad, negativos, en horas), el `dly` dentro del patrón y uno que no es
un tiempo, el modo único con `rst=1 dly=95us` que espera hasta tener
capturado el instante efectivo (10 + 95 µs), el normal con `dly=3us` en el que
la subida de en medio no cuenta, la pestaña con `rst=1 dly=1ms` (la condición
en 2 ms, el disparo en 3 ms) y la condición a trazos en el visor.

## 15. Guardar las sondas y el disparo: lo que hay y lo previsto

**Hoy**:

* **Las sondas** se guardan en la **configuración de la ventana**
  (`mcu-sim-gui`), no en la placa: en `analizador.sondas`, un objeto cuya
  clave es la de la disposición de la ilustración —`placa NOMBRE`, o la de un
  sistema con sus placas— y su valor, la lista de sondas con la sintaxis de
  `--sonda`. Se escribe en cuanto cambia la lista (desde la pestaña o con el
  botón derecho en la ilustración), junto con `analizador.completa`, el modo
  de captura; al abrir la misma placa, vuelven, y se piden solas con
  `T_LISTO`. Valen en ese ordenador y con esa configuración: no viajan con la
  placa.
* **El disparo** —tipo, sonda, sentido, nivel, patrón, `dly`, modo, «% antes»—
  **no se guarda en ningún sitio**: se pierde al cerrar la ventana.
* En la línea de órdenes de `mcu-sim`, `--sonda` (y `--vcd`) valen para una
  ejecución. La condición de parada de la fase E (§16) la manda la ventana
  en cada ejecución (`T_PARA_SI`); `mcu-sim` no la guarda.

*Así estaba el 08-12-2026; desde la fase G (§18), las sondas, los
decodificadores y el disparo también van en el XML de la placa, y la ventana
guarda el disparo.*

**Lo previsto** (§8.4, «las tres»; hecho como fase G, §18, con
`<analizador>` agrupándolo todo):

1. **`<sonda>` en el XML de la placa o del sistema**, para que un ejemplo
   venga con sus sondas puestas: `<sonda ref="qd"/>`,
   `<sonda ref="CR.tension" tipo="analogica" banda="0.01"/>`. Lo leerían
   `mcu-sim` (como si fueran `--sonda` cuando hay `--vcd`, y como las de
   partida de la ventana) y la ventana (las de la placa, cuando no tiene
   las suyas en la configuración). Requisito: que `mcu-sim-build` las
   conserve al reescribir el XML —por eso no entró en la fase C—, con su
   prueba de ida y vuelta.
2. **`<disparo>` en el mismo sitio**, con los mismos campos que la fila de la
   pestaña: `<disparo tipo="patron" patron="rst=1" dly="1ms" modo="unico"
   antes="50" para="si"/>`; uno por placa. Y en la configuración de la
   ventana, `analizador.disparo` por la misma clave que las sondas, para el
   último usado.
3. **El orden**: lo de la configuración de la ventana manda sobre lo de la
   placa —es lo que la persona ha cambiado—, con un «Volver a las de la
   placa» en la pestaña.

Se propone hacerlo como **fase G**, detrás de la E y antes o junto a la F
(los decodificadores también querrán guardarse por placa): 2-3 días, la mayor
parte en `mcu-sim-build` y sus pruebas.

**Lo que queda**: E (hecha, §16), F, guardar las sondas y el disparo (§15) y
la ley en el nodo (§9.5).

## 16. Lo hecho: la fase E

*08-12-2026.* Lo que le faltaba a la ventana de ModelSim (§3.1): **avanzar un
tiempo y parar donde pasa algo**. En `mcu-sim` y en `mcu-sim-gui`, con tres
mensajes nuevos sin subir la versión (`common/protocolo.h`, el mismo en los
dos; `doc/protocolo.md` §4.1 y §4.2 de `mcu-sim-gui`):

* **`T_AVANZA`** (`0x800B`): avanza `ps` picosegundos (`AV_DURANTE`) o hasta
  un instante absoluto (`AV_HASTA`) y se pone en pausa **exactamente** allí,
  con cualquier ritmo, en pausa o en marcha. `T_PASO` era solo a demanda y en
  nanosegundos; el objetivo del enlace (`parts/enlace_gui.h`), de un paso o de
  un avance, va ahora en picosegundos, y su espera se acorta para despertar
  justo en él. Uno hasta un instante pasado se queda donde está, con un aviso;
  antes de `T_ARRANCA` se guarda y vale desde t = 0.
* **`T_PARA_SI`** (`0x800C`): una condición sobre las sondas de la captura en
  curso, por su número —un flanco, un nivel o un patrón, con su retardo
  (`dly`, §14.1)—, como el disparo de la pestaña (§14). Se arma en la
  **captura** (`parts/captura.h`) y se mira sobre los valores de verdad, no
  sobre lo comprimido de la cola: cada cambio de un nodo, en su instante
  (`Adaptador::cambia`, desde `AnalogNet::update()`); cada muestra de un
  observable, con su **ley** si la tiene —el cruce de la exponencial del
  condensador, al picosegundo (`instante_cruce`)— o en recta entre dos
  muestras. Cuando se cumple, la captura notifica `ev_para()` para el instante
  de la condición más el retardo; el enlace, que espera ese evento además de
  su sondeo de 100 µs, despierta allí —en el mismo picosegundo, un delta
  después del cambio que la cumplió—, saca lo capturado hasta ese instante,
  manda **`T_DISPARO`** (`0x0019`: la condición y la pausa) y se pone en pausa.
  Un nivel que ya se cumple al armarla dispara allí mismo, también en pausa.
  Es de un disparo; un `T_CAPTURA` nuevo la desarma, con un aviso; antes de
  `T_ARRANCA` se guarda y se arma con la captura inicial.
* **Lo que no cambia**: sin `T_PARA_SI` la captura no mira nada más, y sin
  `--gui` nada de esto existe: **ningún invariante se mueve** (`test407`,
  2225, el mismo resto: 2 281 249 034 555 ps).
* **En la ventana**: `Sesion::avanza()`, `para_si()` y la señal `disparo()`.
  «Paso» de la barra vale ahora con cualquier ritmo —a demanda, `T_PASO`; con
  los demás, `T_AVANZA`—. En la pestaña, **«Parar la simulación»**: cada vez
  que el disparo se arma, `para_si_de()` (`src/disparo.h`) lo escribe como un
  `T_PARA_SI` con las sondas por su número en lo capturado y la pestaña lo
  pide; al quitarlo o sin disparo, lo desarma. Cuando llega `T_DISPARO`, la
  línea del disparo dice «simulación parada en …», con la condición si hay
  retardo; y como lo capturado acaba justo en la pausa, la pestaña encuentra
  el mismo disparo con sus propios datos.
* **Las pruebas**: **`make gui-disparo`** (`verif/gui/disparo.py`, 21
  comprobaciones, en la integración continua) contra `placas/sondas_demo.xml`:
  E1, `T_AVANZA` hasta 1 ms antes de arrancar y luego durante 123 456 789 ps,
  al picosegundo, y uno a un instante pasado; E2, la primera subida de `qd`,
  armada antes de arrancar: la pausa en el picosegundo de la subida que traen
  los `T_CAMBIOS` (80 105 120 ps), y al seguir no vuelve a parar; E3, el
  patrón `qa=1 qd=1` con 7 µs + 3 ps de retardo; E4, un nivel que ya se
  cumple; E5, `CR.tension` cruzando 3 V al descargarse en 95 312 ps —1 µs ·
  ln(3,3/3) = 95 310,2 ps, su exponencial, no la muestra de 1 µs—, con la
  pausa en la muestra que lo ve; y E6, lo que no vale y el `T_CAPTURA` que la
  desarma. (Desde el 10-12-2026, tras seguir o avanzar, la prueba espera
una pausa en otro instante: en pausa el modelo repite su `T_ESTADO` cada
250 ms, y uno de esos, llegado antes del efecto de `T_SIGUE` o `T_AVANZA`,
se tomaba por la pausa nueva y E1 o E2 fallaban a veces, también en la
integración continua.) En `mcu-sim-gui`, `prueba_analizador` A14 (la conversión, la
  pestaña que la pide, la desarma y dice dónde se paró) y A8 contra `mcu-sim`:
  con «Parar la simulación» en `qa=1 qd=1 dly=7us`, el modelo se para en
  97,026 µs —la condición en 90,026—, la pestaña encuentra ese mismo disparo
  con lo capturado justo hasta allí, y «Paso» con ritmo libre avanza 1 ms
  exacto. La guía de usuario de la ventana lo cuenta, con una imagen (§4.5).

**Lo que no entra**: parar en **modo normal o automático** —el modelo se para
una vez por arme; para la siguiente, «En marcha»—; una condición sobre algo
que no se captura; y **retroceder**: lo pasado se mira en lo capturado, no se
vuelve a simular.

**Lo que queda**: F (hecha, §17); G, guardar las sondas y el disparo (§15); y
la ley en el nodo (§9.5).

## 17. Lo hecho: la fase F

*08-12-2026.* Leer el protocolo en las ondas (§4.3): **UART, SPI e I²C**,
decodificados en la ventana sobre las sondas digitales ya capturadas. En
`mcu-sim-gui` casi todo; aquí, una placa para verlos y su prueba.

* **Los decodificadores** (`src/decodificadores.h`, en la biblioteca
  `sesion`, sin widgets). Cada uno saca sus **tramas** —un byte con su
  instante de principio y de fin, y lo que se vio raro—:
  * **UART**: el arranque en el flanco de bajada, cada bit leído en su mitad
    con los baudios dichos, como la USART; de 5 a 9 bits, paridad N/E/O, 1 o
    2 de parada, línea invertida (`inv`) y MSB primero (`msb`). Un pico más
    corto que medio bit no es un arranque; una paridad que no cuadra o un bit
    de parada a 0 se marcan, y el siguiente arranque se busca después del
    último bit de parada (si estaba a 0, lo que baja ahí no es otro). Con
    errores, «¿baud=…?» con los baudios estándar más cercanos a su pulso más
    corto (`sugiere_baudios`);
  * **SPI**: el reloj y MOSI y/o MISO, cada uno en su fila, con un CS
    opcional (activo bajo, o `csalto`). El modo, de 0 a 3, dice el flanco de
    lectura —subida si CPOL = CPHA—; palabras de 1 a 32 bits, MSB primero (o
    `lsb`). Con CS, una palabra a medias cuando se suelta se tira;
  * **I²C**: START, START repetido y STOP como marcas; cada byte leído en las
    subidas de SCL, con el noveno bit como ACK o NACK; el primero tras un
    START, la dirección de 7 bits con su R/W.

  Se escriben en una línea, como las sondas: `uart rx=PA2 baud=115200 8N1`,
  `spi sclk=PA5 mosi=PA7 miso=PA6 cs=PA4 modo=0`, `i2c scl=PB6 sda=PB7`, y
  `ver=hex|ascii|dec|bin`.
* **Incrementales** (`Decodificacion`): cada uno guarda sus tramas y el
  instante desde el que se puede volver a empezar sin equivocarse —el
  arranque de una trama UART que aún no ha llegado entera, la primera lectura
  de una palabra SPI sin acabar, el START de una transacción I²C abierta—.
  Con cada `T_CAMBIOS` se tira lo que empieza desde ahí y se decodifica hasta
  el final: lo mismo que de una vez, llegue como llegue, y cada llegada cuesta
  lo que trae. Con el presupuesto (§13), lo olvidado se va también de aquí.
* **En el visor**, una fila por cada fila de un decodificador, debajo de las
  sondas: cada byte una caja con su valor si cabe —entero, corto o nada—,
  morada la dirección de I²C, **roja** con un error o un NACK; START y STOP,
  marcas verde y roja; y donde hay más tramas que píxeles, una barra. Los
  cursores se pegan al principio y al final de una trama.
* **En la pestaña**, la línea «Decodificar»: las sondas que use y no estén se
  añaden a la lista; «Quitar», con su fila elegida, lo quita; las medidas de
  abajo dicen sus tramas en lo que se ve o entre los cursores, y «Exportar
  tramas…» las guarda en CSV. Se recuerdan por placa en la configuración de
  la ventana, como las sondas (`analizador.decodificadores`; §15).
* **`placas/protocolos_f407.xml`**, aquí: un F407 con los tres buses a la
  vista, el firmware se elige al lanzarlo —`vcp_demo` (la USART2 en PA2, a
  un puente serie en memoria), `spi_demo` (el SPI1 maestro en PA5, PA7 y PA6
  y el SPI2 esclavo, unidos por tres pistas) o `i2c_demo` (el I2C1 en PB6 y
  PB7 con sus pull-up y una EEPROM 24Cxx en 0x50)—, lo mismo que montan los
  bancos de `test407` para esos firmwares.
* **Las pruebas**: `make ondas` O13 (53 en total) valida la placa, lee del VCD
  la USART2 de `vcp_demo` con un UART en Python —es lo que saca el puente por
  la consola— y cuenta las 64 lecturas de reloj de `spi_demo` y el bus de
  `i2c_demo`. En `mcu-sim-gui`, **`prueba_decodificadores`** (39): lo que se
  escribe; el UART con «Hola!», 7E1 con la paridad mal, 8N2 con un error de
  trama, invertido, MSB primero, un pico, los baudios sugeridos y los
  baudios mal; los tres a trozos que cortan los bytes por la mitad, igual que
  de una vez; el SPI en los cuatro modos, de 12 bits LSB primero, y con un CS
  que se suelta a medias; el I²C con START repetido y un NACK; el visor
  pintado; la pestaña; y, contra este `mcu-sim` con la placa nueva y los
  tres firmwares de verdad: lo decodificado en PA2 es byte a byte lo que el
  puente manda en `T_SERIE`; MOSI dice «SPI-CMSI» y MISO cada byte negado; y
  el I²C, la escritura de «I2C!» en la posición 0x28 y la relectura con START
  repetido, con el NACK del último byte. La guía de usuario de la ventana lo
  cuenta, con tres imágenes (§4.5).

**Lo que no entra**: decodificar en el modelo —para un VCD sin la ventana,
los visores externos ya traen los suyos—; CAN, 1-Wire, I²S o USB; buscar o
disparar por un valor decodificado; y los huecos: una trama que cae en uno
sale como salga.

**Lo que queda**: G (hecha, §18); y la ley en el nodo (§9.5).

## 18. Lo hecho: la fase G

*09-12-2026.* Lo de §15: que una placa **traiga puesto** su analizador.

* **`<analizador>`**, hijo de `<placa>` o de `<sistema>` (`doc/parts.md` §2.9),
  agrupa lo que antes §15 proponía suelto: `<sonda ref tipo umbral|banda>`,
  `<decodificador def="uart rx=PA2 …">` y un `<disparo tipo sonda sentido
  nivel patron dly modo antes para>`, con `completa=` para el modo de captura.
  Todo en atributos (el lector de XML de `mcu-sim` no guarda texto).
* **En `mcu-sim`** (`lee_analizador` en `parts/netlist_xml.h`): se comprueba al
  leer la placa —los elementos y los atributos que van, `tipo`, `umbral` o
  `banda` (no los dos, ni el que no toca), una sonda repetida, el principio
  de un `def`, cada parte de un `patron`, `dly` como un tiempo, `modo`,
  `antes` de 0 a 100, un solo disparo— y, con la placa montada, que cada sonda
  existe (`resuelve_sonda`, en `prepara_sondas`). El `Netlist` lo guarda
  (`AnalizadorPlaca`) y lo vuelve a escribir en `T_PLACA`. Las sondas son las
  de **`--vcd` si no se pide ninguna `--sonda`** —con una, solo las pedidas—, y
  `--valida` las dice como «`[sonda de la placa]`»; sin `--vcd` no se graba
  nada. En una placa de un sistema se comprueba y no se usa: vale el del
  sistema, con los nombres cualificados.
* **En la ventana**: `junta_placa` lee el `<analizador>` de `T_PLACA`
  (`AnalizadorGui`). Al abrir una placa, por cada cosa —las sondas, los
  decodificadores, el disparo—, lo guardado en la configuración para esa
  placa, y si no hay, lo de la placa; el modo de captura, el de la placa si
  trae `completa=` y no hay sondas guardadas. El disparo se guarda en cuanto
  cambia (`analizador.disparos`, con los mismos atributos que `<disparo>`:
  `ConfigDisparo`, `lee_config_disparo` y `atributos_disparo` en
  `src/disparo.h`). **«Los de la placa»** olvida lo guardado para ella, vuelve
  a lo de la placa y, con el modelo ya conectado, vuelve a pedir las sondas.
* **En `mcu-sim-build`**: el `<analizador>` se conserva **tal cual**, con sus
  comentarios y el de encima, como la `<vista3d>` (`Documento::analizador`),
  y se edita como XML en el panel de la placa. En un sistema, el texto que no
  es suyo ya se quedaba sin tocar.
* **Las placas**: `placas/sondas_demo.xml` trae cinco sondas y un disparo en
  la subida de `qd`, único y con un cuarto de vista antes; y
  `placas/protocolos_f407.xml`, sus seis sondas y los tres decodificadores.
* **Las pruebas**: `make ondas` O14 (71 en total): `--valida` con las sondas
  de la placa, `--vcd` sin `--sonda` que las graba, una `--sonda` que las
  deja, sin `--vcd` nada, un sistema con sus nombres cualificados y trece
  errores, cada uno diciendo qué hacer. En `mcu-sim-gui`,
  `prueba_analizador` A15 (el `<analizador>` leído de `T_PLACA`, el disparo
  como atributos de ida y vuelta, lo que no vale, la pestaña que avisa de cada
  cambio del disparo y «Los de la placa») y A8 contra `mcu-sim` (sondas_demo
  sin nada guardado: sus sondas y su disparo; lo que se cambia, guardado;
  «Los de la placa», olvidado); y `prueba_reabre`: `protocolos_f407.xml`
  importada y exportada con el `<analizador>` tal cual, reabierta con los
  mismos bytes y validada por `mcu-sim` con sus sondas. **Ningún invariante
  se mueve** (`test407`, 2225, el mismo resto).

**Lo que no entra**: que `mcu-sim-build` siga una pieza renombrada o borrada
dentro del `<analizador>` (lo dice `mcu-sim` al validar); guardar en la
placa desde la ventana —la ventana guarda en su configuración; la placa se
escribe a mano o en `mcu-sim-build`—; y que `mcu-sim` use el disparo o los
decodificadores por su cuenta.

**Lo que queda**, de todo el análisis: la ley en el nodo (§9.5), si hace
falta; FST (§8.3), si el tamaño molesta; y lo que no entró en cada fase.
Las dos primeras, para más adelante en `doc/todo.md`, **P-27**.

## 19. Lo hecho: el segundo nivel de los decodificadores

*09-12-2026.* Sobre los bytes de un decodificador, **otra lectura**: lo que
dicen como protocolo. Un decodificador puede leer las tramas de otro —o los
mensajes de otro de segundo nivel— en vez de las sondas, y saca **mensajes**:
cada uno con su principio y su fin, un título corto, un detalle entero y sus
**campos**, cada uno en el trozo de tiempo de sus bytes.

* **Cómo se nombran**: cada decodificador tiene un **`id=`** —lo pone la
  ventana al añadirlo si no se escribe: `uart1`, `spi1`, `registros1`,
  `st7735_1`— y el de segundo nivel dice de cuál lee con **`de=`**. El de
  abajo va antes en la lista; quitarlo quita los que leen de él. El nombre
  de la fila lleva el id (`uart1 PA2`, `tft ← reg1`).
* **`modbus de=uart1 [gap=2.5]`**: Modbus RTU sobre los bytes de un UART. Las
  tramas se parten por el **silencio** (2,5 caracteres por omisión, contados
  con el formato y los baudios del UART; la norma pide 3,5 entre tramas y
  como mucho 1,5 dentro). Cada trama: el **esclavo**, la **función** con su
  nombre (01 a 06, 15 y 16, y las de diagnóstico con su número), los
  **parámetros** —petición o respuesta, por la longitud y el contador de
  bytes: «@1 03 Leer registros: 0x006B ×3» y «@1 03 Leer registros: → 022B
  0000 0064»—, las **excepciones** (función | 0x80, con su código: «dirección
  ilegal»…) y el **CRC-16** (polinomio 0xA001 desde 0xFFFF, byte bajo
  primero), comprobado: si no cuadra, el campo y el mensaje en rojo con el
  que debería ser. La última trama está **abierta** —discontinua— hasta que
  llega su silencio.
* **`registros de=…`**: accesos a registros.
  * Sobre un **SPI con `dc=SONDA`** (D/C, como en los controladores de
    pantalla): cada byte con D/C a 0 es una **orden** y los que siguen a 1,
    sus datos; acaba con la orden siguiente o al soltar CS: «W 0x2A ← 00 02
    00 7F».
  * Sobre un **SPI sin D/C**, con su `cs`: cada selección es un acceso; el
    primer byte es el **registro** y, con **`rw=bit7`** (lo de omisión, como
    en tantos sensores), el bit 7 dice si se lee; los valores, por MOSI al
    escribir y por MISO al leer: «R 0x0F → 33». `inc=bit6` quita el bit de
    autoincremento; `rw=no`, todo escritura.
  * Sobre un **I²C**: la dirección, el registro y los datos de cada
    transacción, escritos o leídos tras el START repetido: «@0x3C R 0x75 →
    9A»; un NACK, en rojo.
  * `valor=16` junta los bytes de dos en dos (big-endian; `le`, al revés).
* **`st7735 de=reg1`** (también `st7735s`): el controlador de TFT **ST7735S**
  sobre esos registros. Cada orden con su **nombre** —las 47 de la hoja:
  SWRESET, SLPOUT, NORON, INVON, DISPON, CASET, RASET, RAMWR, MADCTL, COLMOD,
  FRMCTR1-3, PWCTR1-6, VMCTR1, GMCTRP1/N1, RDID1-3…—, sus **parámetros**
  leídos (CASET «x 0–127», MADCTL «0x60: MX MV RGB», COLMOD «16 bits por
  pixel») y el número de parámetros comprobado. Sigue el **estado del chip**
  —el formato del color, la ventana de CASET y RASET, MADCTL, dormido o
  despierto, tras cada orden, empezando por el del reset—, y con él dice lo
  que hace cada **RAMWR**: cuántos píxeles, si llenan la ventana, y el color
  («RAMWR 20 px, la ventana entera (10×2), todos #F800 rojo»), avisando si se
  escribe dormido. Las **lecturas** por la SDA de 3 hilos (RDDID, RDDST,
  RDDPM, RDDCOLMOD, RDID1-3…), con D/C a 0, llegan como «órdenes» corridas un
  bit por el ciclo vacío: se juntan y se enderezan («RDDID → 0x7C89F0
  (fabricante 0x7C, version 0x89, modulo 0xF0)»; el último bit no llega a
  ser un byte, y se dice). Una orden que no existe o un formato que no hay,
  en rojo.
* **Incremental**, como los de abajo: con cada `T_CAMBIOS`, cada uno vuelve
  a leer desde el principio de su primer mensaje abierto; el estado del
  ST7735S se guarda en cada mensaje, así que a trozos sale lo mismo que de
  una vez. Se actualizan en orden: el de abajo antes.
* **En la ventana**: una fila por cada uno, debajo de la de su fuente; cada
  mensaje es una caja —azul la petición, ámbar la respuesta, verde lo demás;
  roja con un error, discontinua si está abierta— con sus campos dentro si
  caben (con líneas de puntos entre ellos) y si no, su título. Los cursores
  se pegan a los bordes de los mensajes y de los campos. Las medidas de la
  fila elegida dicen los títulos de lo que se ve, o el detalle entero si hay
  uno solo; «Exportar tramas…» pone una línea por mensaje (`mensaje`, el
  registro, el detalle).
* **En `mcu-sim`**: `lee_analizador` acepta `modbus`, `registros` y `st7735`
  en `def`, y comprueba que cada `de=` nombra un `id=` de un decodificador
  anterior, que no se repite un `id=` y que `de=` no va en un uart, spi o
  i2c. **`placas/nucleo_f446re_tft.xml`** trae un `<analizador>` con las cuatro
  líneas de la pantalla y los tres niveles: `spi id=spi1`, `registros id=reg1
  de=spi1 dc=N/u0.PC7` y `st7735 id=tft de=reg1`.
* **Las pruebas**: `make ondas` O14 (77 en total): cuatro errores nuevos y
  las dos placas buenas. En `mcu-sim-gui`, **`prueba_superiores`** (S1–S9):
  lo que se escribe; Modbus a 19200 baudios con petición, respuesta,
  escritura, excepción y un CRC mal, y a trozos; registros sobre SPI con D/C,
  con CS y el bit 7, en 16 bits, y sobre I²C; el ST7735S con lo que dibuja y
  una RDDID con su ciclo vacío, de una vez y a trozos; el visor y la pestaña;
  y contra `mcu-sim` con `tft_demo`: la RDDID da 7C89F0 —lo mismo que el
  firmware saca por el VCP—, y salen SLPOUT, COLMOD de 16 bits, MADCTL 0x60,
  NORON, DISPON, CASET, RASET y RAMWR del fondo.

**Lo que no entra**: Modbus ASCII y TCP; lecturas de registros de más de un
dispositivo SPI por la misma línea sin CS propio; otros controladores (el
ILI9341 o el SSD1306 se harían como el ST7735S, con su tabla de órdenes); y
decodificar los píxeles a una imagen. Modbus ASCII y TCP, CAN, USB, el ILI9341 y el
SSD1306 quedan pendientes en `doc/todo.md`, **P-28**.
