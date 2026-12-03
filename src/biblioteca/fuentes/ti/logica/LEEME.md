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
| `familias.modelo` | todas | lo escribe `herramientas/deriva_familias.py`: **no se edita a mano** |

Los `.datos` son una **transcripción a mano**, fila a fila, de las tablas
eléctricas, con su condición de prueba. Una línea por dato:

    vcc MIN NOM MAX                  recomendada
    umbral VCC|* VIH VIL             * = el mismo con cualquier VCC; admite 0.65*VCC
    vi MIN MAX|VCC                   la tensión de entrada recomendada
    baja VCC IOL VOL_max             alta VCC IOH VOH_min   (VOH admite VCC-2)
    alta_tipica VCC IOH VOH_tip      corto VCC IOS_min IOS_max     (TTL)
    salida VCC VO IO_min             (TTL sin VOH típica)
    iil VI I    iih VI I    ii VI I  dicc I    icc ICCH ICCL
    tpd VCC CL TIP|- MAX             CL ? = la tabla no la dice

Unidades SI con sufijo (`p n u m k`). Se transcribieron sin el PDF en
`doc/refs/logica/` (la red rechazaba `ti.com`): cada cabecera dice qué está
**pendiente de contrastar** y qué fue dudoso en la lectura. Al contrastar, se
corrige el `.datos`, se quita la nota y se regenera `familias.modelo`.
