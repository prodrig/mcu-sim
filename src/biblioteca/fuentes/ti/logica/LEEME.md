# `fuentes/ti/logica/`: la parte eléctrica de las familias lógicas 7400

Fase L0 de `doc/analisis_logica_7400.md` (§3.1).

| Fichero | Familia | Datasheet de TI |
| :--- | :--- | :--- |
| `SN74LS00.datos` | LS | SDLS025D |
| `SN74ALS00A.datos` | ALS | SDAS187A |
| `SN74HC00.datos` | HC | SCLS181H |
| `SN74HCT00.datos` | HCT | SCLS062F |
| `SN74AC00.datos` | AC | SCAS524G |
| `SN74ACT00.datos` | ACT | SCAS523F |
| `SN74AHC00.datos` | AHC | SCLS227M |
| `SN74LVC00A.datos` | LVC | SCAS279U |
| `CD4001B.datos` | CD4000B (la serie 4000B, fase L6) | SCHS015C |
| `familias.modelo` | todas | lo escribe `herramientas/deriva_familias.py`: **no se edita a mano** |
| `funciones.xml` | — | las funciones del nivel A (L1): sus puertas y su patillaje, de la hoja HC de cada una; y las del nivel B (L4) y C (L5): una ecuación por salida, con biestables y cerrojos en el C; y las del nivel D (L6): las mismas, con la salida de cada patilla cuando no es la de la familia (`abierta=`, `pullup=`, `<electrica>`) y la familia de su placa (`familia_placa=`), con el patillaje de la hoja de TI o, donde su texto no lo da limpio, de la de Nexperia (`doc/fuentes.md` §5). Se edita a mano |

De los `.datos` y `funciones.xml` sale `src/parts/logica_tabla.h`, la tabla
de la pieza `Logica`: la escribe `herramientas/genera_logica.py` (`make
biblioteca-logica`) y **no se edita a mano**.

Los `.datos` son una **transcripción a mano**, fila a fila, de las tablas
eléctricas, con su condición de prueba. Una línea por dato:

    vcc MIN NOM MAX                  recomendada
    umbral VCC|* VIH VIL             * = el mismo con cualquier VCC; admite 0.65*VCC
    vi MIN|- MAX|VCC                 la tensión de entrada recomendada (TTL: - y el máximo absoluto)
    baja VCC IOL VOL_max             alta VCC IOH VOH_min   (VOH admite VCC-2)
    alta_tipica VCC IOH VOH_tip      corto VCC IOS_min IOS_max     (TTL)
    salida VCC VO IO_min             (TTL sin VOH típica)
    iil VI I    iih VI I    ii VI I  dicc I    icc ICCH ICCL
    tpd VCC CL tPLH_TIP tPLH_MAX tPHL_TIP tPHL_MAX   (- si la hoja no lo da; CL ? = no la dice)

Unidades SI con sufijo (`p n u m k`). Se transcribieron primero sin el PDF
(la red rechazaba `ti.com`) y el 03-12-2026 se **contrastaron fila a fila**
con las copias de `doc/refs/logica/`. La cabecera de cada uno dice de qué
tablas sale y cómo se resolvió cada errata del PDF (`doc/fuentes.md` §5).
Si cambia un dato, se corrige el `.datos`, citando la tabla, y se regenera
`familias.modelo`.
