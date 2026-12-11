# Acoples entre conectores compatibles: `primer_pin`

**Estado:** análisis del 04-12-2026; las decisiones de §8, tomadas como se
proponen, salvo la 6 (la línea desde los pines que toca), que se hizo
también. **Hecho el mismo día** (§9), en `mcu-sim`, la ventana y
`mcu-sim-build`.

## 1. La pregunta

Hoy un `<acopla>` exige dos conectores **del mismo número de pines** (y, en
espejo, de la misma forma): el pin *k* de uno con el *k* del otro
(`doc/analisis_placas_conectadas.md` §8 y §9). La propuesta es relajarlo:

* Basta con que sean **compatibles**: que uno se pueda enchufar físicamente
  sobre el otro. Un IDC20 sobre un IDC40 deja la mitad de los pines del
  segundo al aire.
* Un atributo nuevo, **`primer_pin`**, dice en qué pin del conector grande
  cae el pin 1 del pequeño.
* El caso que lo motiva: la placa de un chip lógico (un 74LS00, en DIP) en
  un **zócalo** igual o más grande, modelado como otro conector.

```xml
<acopla a="Z/ZIF" b="U/J1" primer_pin="1"/>   <!-- un DIP14 en un ZIF de 20 -->
<acopla a="M/P2" b="S/J1" primer_pin="21"/>    <!-- un IDC20 en la segunda mitad de un IDC40 -->
```

## 2. Lo que hay hoy

* **`mcu-sim` es el único que decide qué pin va con cuál.**
  `Netlist::resuelve_alias()` (`src/parts/netlist.h`, paso 2) comprueba los
  acoples —que sean conectores, que cada uno esté en un acople solo, el mismo
  `n()`, la misma forma en espejo, el mismo uso pin a pin si los dos tienen
  `perfil`— y añade un par (nodo de *A*, nodo de *B*) por pin. Del resto se
  encarga la unión-búsqueda: del acople en adelante nadie sabe que lo hubo.
* **`GeomConector` ya sabe de coordenadas**: `fila_col(k)` y `pin(f, c)`,
  con la numeración `zigzag` o `filas`, y `espejo(k)` se escribe con ellas.
  Llevar un pin de un conector a otro por su posición es aritmética que ya
  existe.
* **La ventana y `mcu-sim-build` solo DIBUJAN el acople**: una línea de
  conector a conector, con su color (`ilustracion.cpp`, `lienzo_sistema.cpp`),
  y el panel dice «enchufado a ⇄». Ninguno de los dos empareja pines: los
  nodos de cada pin les llegan ya resueltos de `mcu-sim` en `T_PLACA`.
* **La placa de un chip lógico es un conector de UNA fila**: `J1` de
  `filas="1" columnas="14"` (`dibuja_logica.py`). Su dibujo pone cada
  `J1.n` donde quiere, así que la forma no se ve; pero para un zócalo sí
  importa (§4).
* Lo que ya se puede hacer hoy sin nada nuevo: **un `<hilo>` por pin**. Un
  DIP14 en un zócalo de 20 son 14 hilos. `primer_pin` es eso mismo dicho en
  una línea, y con la comprobación de que físicamente cabe.

## 3. La regla propuesta

Un acople de **dos** conectores *A* y *B*. El **grande** es el de más pines
(con los mismos pines, cualquiera; entonces `primer_pin` solo puede ser 1).
Cada pin tiene su **posición** (fila, columna) en su conector, por
`fila_col`. Son **compatibles** si:

1. **La forma del pequeño cabe en la del grande**, en la misma orientación:
   filas_p ≤ filas_g y columnas_p ≤ columnas_g. Una tira de una fila es la
   misma de lado que de pie: 1×10 y 10×1 se tratan igual (se traspone una).
2. **Colocado en `primer_pin` no se sale**: el pin 1 del pequeño cae en el
   pin `primer_pin` del grande, y los demás con el mismo desplazamiento: si
   el pin 1 del pequeño está en (f₁, c₁) y `primer_pin` en (f₀, c₀), el pin
   (f, c) del pequeño cae en (f + f₀ − f₁, c + c₀ − c₁). Todos tienen que
   caer dentro. Un IDC20 (2×10, zigzag) en un IDC40 solo
   cabe con `primer_pin` impar de 1 a 21: con uno par, su segunda fila se
   saldría por abajo. Una tira de 1×10 en un IDC40 cabe en cualquier fila.
3. **En espejo**, lo mismo con el pequeño volteado (`espejo(k)`) antes de
   colocarlo.
4. **Los perfiles**, si los dos lo tienen, se comparan solo en los pines que
   se tocan: el uso del pin del pequeño contra el del pin del grande que le
   cae encima.
5. Los pines del grande que no tocan nada **se quedan al aire**, como un pin
   de conector sin acoplar: no es un aviso.

Y lo que la regla NO puede ver, porque el `Conector` no lo describe: **el
paso** (2,54 mm, 2 mm, 1,27 mm) y **la separación entre filas** (un DIP de
300 mil no entra en un zócalo de 600). Hoy dos conectores «2×10» son iguales
para el simulador aunque uno sea de 2 mm. Se puede añadir más tarde (§6).

`primer_pin` admite el número o el NOMBRE del pin del grande (`nombres=`, o
el uso de su perfil), como un `<hilo>`: `primer_pin="D8"` en un morpho. Sin
`primer_pin` y con distinto número de pines, es un error que dice los
valores que caben («el IDC20 cabe en el IDC40 con primer_pin 1, 3, ... 21»).
Así nadie enchufa a medias sin decirlo.

## 4. El caso DIP: falta una numeración

Un DIP no se numera ni en zigzag ni por filas: va **en U**, del 1 al N/2 por
un lado y vuelta por el otro (el N enfrente del 1). Y eso importa en el
zócalo: un DIP14 en un ZIF de 20 con el pin 1 en el 1 lleva su pin 8 al 14
del zócalo, no al 8. Con una posición por pin la aritmética de §3 lo hace
bien **si el conector sabe que es DIP**:

* **`numeracion="dip"`** en `GeomConector`, para `filas="2"`: el pin k ≤ N/2
  en (1, k − 1) y el k > N/2 en (0, N − k). `fila_col`, `pin` y `espejo` con
  un caso más; un perfil sigue en zigzag (no hay perfiles DIP).
* **Las placas de chip pasan a `filas="2" columnas="7" numeracion="dip"`**.
  Los números de pin no cambian (`J1.1` a `J1.14`), así que ni los `<hilo>`
  de los sistemas que ya hay ni los dibujos se tocan: es una línea de
  `dibuja_logica.py` y regenerar las 62 placas. La comprobación C24 de
  `make gui-sistema` no cambia.
* **Un zócalo** es una placa con un `Conector` de 2×(N/2) en DIP y otro con
  los mismos pines hacia el resto (o los nodos con nombre, `nombres=`). Por
  ejemplo, `placas/zocalo_dip20.xml`, y uno ZIF de 40.

Sin `dip`, `primer_pin` sirve para cabeceras (IDC, tiras, morpho), pero el
ejemplo del zócalo daría pines cruzados sin que nada avise.

## 5. Lo que cambia, por programa

### 5.1 `mcu-sim`

| Dónde | Qué | Tamaño |
| :--- | :--- | :--- |
| `parts/netlist_xml.h` (`<acopla>`) | Leer `primer_pin` (atributo conocido), solo con `a=` y `b=` | ~10 líneas |
| `parts/netlist.h`, `Acople` | `std::string primer_pin`; `acopla(a, b, espejo, primer_pin)` | ~5 |
| `parts/netlist.h`, `GeomConector` | `numeracion="dip"`: `fila_col`, `pin`, `espejo`, y que `dip` exija 2 filas | ~20 |
| `parts/netlist.h`, `resuelve_alias` paso 2 | Quién es el grande, la trasposición de una tira, la colocación, que quepa, los mensajes, los perfiles solo en lo que se toca, y los pares con la posición en vez de *k* | ~70-90 |
| `parts/netlist.h`, volcado del sistema | `primer_pin=` en el `<acopla>` de `T_PLACA` (y en el `--netlist`) | ~3 |
| `parts/netlist_parts.h` (Conector), `sim --help` | `numeracion="dip"` | ~5 |
| `biblioteca/herramientas/dibuja_logica.py` | `J1` en DIP; regenerar las placas | ~2, y 62 ficheros |
| `placas/` | Un zócalo DIP y un sistema de ejemplo (un 74HC00 en un ZIF de 20) | 2 ficheros |
| `top/sc_main.cpp` | Junto a las pruebas de acople que ya hay (B14): IDC20 en IDC40 en 1, 21 y 2 (no cabe), sin `primer_pin`, en espejo, perfiles que solo se comparan donde se tocan, 1×10 en 10×1, DIP14 en DIP20 (el 8 en el 14) | ~60, unas 12 comprobaciones |
| `verif/gui/sistema.py` | Los dos «no tienen los mismos pines» que hay (líneas 388 y 456) cambian de texto; uno más con el zócalo | ~20 |
| Documentación | `doc/parts.md` §2.5 (la tabla de `<acopla>`) y el `Conector` (`numeracion`); `doc/analisis_placas_conectadas.md` (una sección más); `src/README.md` (el zócalo); `doc/todo.md` | — |

Lo que **no** cambia: la unión-búsqueda, los nombres que quedan, la
validación eléctrica, el catálogo y `test407` (ninguna placa de los
invariantes tiene acoples). Las pilas (`conectores=`) siguen exigiendo los
mismos pines (§8).

### 5.2 La ventana (`mcu-sim-gui`)

| Dónde | Qué | Tamaño |
| :--- | :--- | :--- |
| `src/placa.h/.cpp` (`AcopleGui`, lectura de `T_PLACA`) | `primer_pin`. Un `mcu-sim` sin él no lo manda, y una ventana vieja lo ignora: es compatible en los dos sentidos | ~5 |
| `src/panel.cpp` | «enchufado a ⇄ M/P2, desde su pin 21» | ~3 |
| `src/ilustracion.cpp` | El texto de la línea, igual; opcional: que la línea del acople salga del pin `primer_pin` y no del centro del conector, para que se vea qué mitad | 0 a ~30 |
| `src/generado.cpp` | El dibujo generado de un conector `dip` (placas sin SVG): la U | ~10 |
| `tests/` (`prueba_cruzada`, `prueba_ilustracion`) | El panel y la lectura | ~20 |

### 5.3 `mcu-sim-build`

| Dónde | Qué | Tamaño |
| :--- | :--- | :--- |
| `construccion/sistema.h/.cpp` (`AcopleSis`) | `primer_pin`: leerlo, compararlo (`operator==`) y escribirlo, con el mismo cambio en el sitio que ya hace `espejo` (`pon_atributo`), para no perder el resto del fichero | ~15 |
| `construccion/panel_sistema.cpp` | Un campo «Primer pin» junto a «En espejo», solo con dos conectores de distinto tamaño | ~20 |
| `construccion/lienzo_sistema.cpp` (`acopla`, Ctrl+K) | Hoy se eligen con Ctrl+clic **un pin de cada conector**: esos dos pines ya dicen dónde va el pequeño. Si el elegido del pequeño es su pin 1, el del grande es `primer_pin`; si es otro, se calcula. Y avisar antes, como con el perfil, si no cabe | ~30 |
| `construccion/ficha.cpp` | La U del `dip` en el dibujo de la tarjeta | ~10 |
| `construccion/valida.cpp` | Nada: los errores de compatibilidad llegan de `mcu-sim` al validar | 0 |
| `tests/prueba_build.cpp` | Acoplar con Ctrl+K dos conectores distintos, el `primer_pin` que sale, guardar y releer | ~30 |

### 5.4 Documentación en `mcu-sim-gui`

`doc/` del build (el sistema, Ctrl+K) y el README: una línea cada uno.

## 6. Ampliaciones que no hacen falta para empezar

* **El paso y la separación de filas** (`paso="2.54"`, `separacion="7.62"`
  en mm, o perfiles `dip300` y `dip600`): con los dos dichos, se comparan;
  con uno solo, nada. Evita un DIP estrecho en un zócalo ancho.
* **La llave de polaridad** de un IDC hembra de cable: en un conector de
  cabecera con caja no entra un IDC más corto. Hoy el simulador no sabe si un
  conector es macho, hembra o con caja; si hiciera falta, un atributo
  `caja="si"` que exija el mismo tamaño.
* **Pilas de tamaños distintos** (§8).
* ~~**Girado 180°**~~ **Hecho** (04-12-2026): `giro="180"` en el acople,
  una placa vista desde abajo; el mismo en todos los acoples entre dos placas
  (`doc/analisis_placas_conectadas.md` §17).

## 7. Coste e impacto

| | Coste | Riesgo |
| :--- | :--- | :--- |
| `mcu-sim`, la regla y `primer_pin` | Medio día | Bajo: un paso de `resuelve_alias` y su prueba; lo de siempre (mismo tamaño, sin `primer_pin`) da los mismos pares |
| `mcu-sim`, `numeracion="dip"` y las placas de chip | Unas horas | Bajo: los números de pin no cambian. Hay que mirar que nada más suponga zigzag en dos filas (los perfiles lo suponen, y un perfil no puede ser `dip`) |
| Zócalo y sistema de ejemplo | Una hora | Ninguno |
| La ventana | Una o dos horas (sin la línea desde el pin) | Ninguno: `T_PLACA` crece un atributo |
| `mcu-sim-build` | Medio día | Bajo; lo más delicado es que el guardado conserve el atributo en el sitio |
| Documentación | Una o dos horas | — |

En total, **unos dos días** en los tres programas, en dos parches (uno por
repositorio). **Impacto en lo que hay: ninguno** mientras nadie escriba
`primer_pin` ni `numeracion="dip"`: los acoples de siempre dan los mismos
pares, y el único texto que cambia es el del error de dos conectores de
distinto tamaño, que pasa a decir dónde cabría.

## 8. Lo que hay que decidir

1. **¿Quién es el grande?** Propuesta: el de más pines, deducido, y
   `primer_pin` siempre cuenta en él. Alternativa: que `primer_pin` cuente
   siempre en `a=`; es más explícito, pero obliga a escribir el grande en
   `a=`.
2. **¿Número o también nombre?** Propuesta: los dos, como en un `<hilo>`.
3. **¿Sin `primer_pin` y de distinto tamaño?** Propuesta: error que dice los
   que caben. Alternativa: 1 por omisión, más cómodo y más fácil de
   equivocarse (un IDC20 en la primera mitad sin querer).
4. **¿`numeracion="dip"` en esta fase?** Propuesta: sí; sin ella el zócalo,
   que es el caso que lo motiva, cruza pines en silencio.
5. **¿Pilas de tamaños distintos?** Propuesta: no de momento; si hiciera
   falta, `primer_pin` por conector: `conectores="A/J1 B/J1@21"`.
6. **¿La línea del acople desde `primer_pin` en la ventana?** Propuesta: sí,
   pero en un segundo paso; es lo único visible que dice qué mitad se usa.

**Decidido el 04-12-2026**: todo como se propone, y la 6 en este mismo paso.

## 9. Lo hecho

* **`mcu-sim`**: `GeomConector` con `numeracion="dip"` (solo con dos filas)
  y `busca_pin` (número, nombre o uso de su perfil); `Netlist::coloca`, la
  regla de §3, con el pequeño volteado en espejo y la tira de pie o de
  lado; en `resuelve_alias`, un acople de dos de distinto tamaño (o con
  `primer_pin`) va por ahí, y los de siempre por el camino de siempre. Sin
  `primer_pin`, el error dice dónde cabe («cabe con primer_pin 1, 3, 5...»).
  `<acopla primer_pin>` se lee del XML (no en una pila) y sale en
  `--netlist`, en la línea `[acopla] ..., desde el pin 1` y en `T_PLACA`,
  con dos atributos que el análisis no tenía: **`grande` y `ocupados`**, los
  pines del grande que toca el pequeño. Así la ventana engancha la línea a
  ellos sin repetir la cuenta.
* **Las placas de chip** (`dibuja_logica.py`), `J1` de 2×(N/2) en U; los
  números de pin no cambian. **`placas/zocalo_dip20.xml`**: el zócalo, `ZIF`
  en U y una tira `TIRA` de 20 soldada pin a pin (una placa sin redes no
  pasa la ida y vuelta de `mcu-sim-build`, `prueba_exporta`). Y
  **`placas/logica_zocalo.xml`**: el 74HC00 en el zócalo con
  `primer_pin="1"` y el banco de siempre cableado al zócalo.
* **La ventana**: `primer_pin`, `grande` y `ocupados` en `AcopleGui`; la
  línea del acople sale de la caja de los pines que toca; el panel y la
  ayuda de la línea dicen «desde el pin 3 de N/CN5»; el dibujo generado de
  un conector `dip`, en U (plan §54 de `mcu-sim-gui`).
* **`mcu-sim-build`**: `AcopleSis::primer_pin`, leído y escrito en su sitio;
  `GeomCon` y `coloca_acople`, la misma cuenta para avisar antes; Ctrl+K
  calcula `primer_pin` de los dos pines elegidos —el 14 del chip sobre el 17
  del zócalo da `primer_pin="4"`— y no acopla si se sale; las propiedades del
  acople lo enseñan y lo cambian; la línea del lienzo, desde los pines que
  toca; `ficha.cpp`, el conector `dip` en U (`doc/analisis_build.md`, B15).
* **Las pruebas**: `test407`, en T-netlist, veinte más (2196 → 2216; el
  tiempo simulado, igual): un IDC20 en un IDC40 en 1 y en 21, escrito al
  revés, uno que se sale, uno que no existe, sin `primer_pin`, en espejo, una
  tira de pie en una de lado, por nombre, uno que no cabe, el DIP14 en el
  DIP20 (el 8 en el 14, el 14 en el 20), con desplazamiento y saliéndose,
  `dip` de una fila, los perfiles solo donde se tocan, lo de siempre igual y
  `primer_pin` en una pila. C25 de `make gui-sistema`: el zócalo valida, en
  U, simula, y `T_PLACA` trae `primer_pin`, `grande`, `ocupados` y `dip`; y
  cinco acoples escritos a mano. En `mcu-sim-gui`, `prueba_ilustracion`
  (I11b), `prueba_ventana` (G7b) y `prueba_build`.
* **Lo que queda** (§6): el paso y la separación de filas, la llave de un
  IDC con caja y las pilas de distinto tamaño. El giro de 180°, hecho después
  (`doc/analisis_placas_conectadas.md` §17).
