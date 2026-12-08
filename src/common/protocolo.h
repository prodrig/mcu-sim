// =============================================================================
// protocolo.h — El contrato entre mcu-sim y mcu-sim-gui
//
// ESTE FICHERO VIVE EN DOS REPOSITORIOS Y TIENE QUE SER EL MISMO EN LOS DOS.
// La copia de referencia es la de `mcu-sim-gui/src/protocolo.h`; la de
// `mcu-sim/src/common/protocolo.h` es una copia vendida, y la comprobación T-GUI
// de la suite de mcu-sim falla si dejan de coincidir byte a byte. No es
// burocracia: un protocolo cuyos dos extremos discrepan en un `uint16_t` no
// falla al compilar, falla en marcha y sin decir por qué.
//
// QUÉ ES. Un marco binario sobre UNA conexión TCP. Cabecera de tamaño fijo con
// la longitud del cuerpo, de modo que un extremo puede SALTARSE un mensaje que
// no entiende en vez de morirse: esa es la propiedad que hace que las dos
// partes se puedan versionar por separado, y es toda la razón de que la
// longitud esté en la cabecera y no implícita en el tipo.
//
// QUÉ NO ES. No es un formato de fichero ni un formato de red: es little-endian
// a secas porque los dos extremos son x86 o ARM en modo little-endian y se
// declara aquí en vez de fingir que se ha pensado. Si algún día hay un extremo
// big-endian, esto hay que arreglarlo, y arreglarlo son los seis `htole*` que
// hoy no están.
//
// Lo que NO cruza este socket, dicho aquí para que no haya dudas luego, y es lo
// mismo que dice `doc/analisis_gui.md` §2.3:
//
//   * punteros a objetos del modelo. Ni uno;
//   * tensiones y corrientes de pin, salvo como observable DECLARADO de una
//     pieza a la que tenga sentido mirárselo (la corriente de un LED, sí; la de
//     PA7, no);
//   * registros del MCU. Para eso están los dos servidores de GDB, que ya
//     existen y hablan un protocolo que los IDE entienden.
//
// UNA REGLA QUE ESTE FICHERO APRENDIÓ A GOLPES, y que vale para cualquier
// cabecera que tenga que compilar en Windows:
//
//   **UN `namespace` NO PROTEGE DE UNA MACRO.** El preprocesador corre antes
//   que el compilador y no sabe qué es un espacio de nombres. Un enumerador
//   llamado `R_OK` dentro de `mcusim::proto` se convierte igual en `4 = 0` en
//   cuanto alguien arrastra `<sys/stat.h>`, y el error que sale —«expected
//   identifier before numeric constant»— no menciona la macro por ningún lado.
//
// Pasó de verdad: el primero de estos se llamaba `R_OK`, compilaba en Linux sin un aviso, y en
// MSYS2 reventaba porque `<systemc>` incluye `<string>`, que incluye
// `<cwchar>`, que incluye `<wchar.h>`, que incluye `<sys/stat.h>`, que incluye
// `<io.h>`, donde `R_OK` vale 4. Cinco niveles de distancia entre la causa y
// el síntoma. De ahí que los enumerados de aquí lleven prefijos largos y feos:
// son feos a propósito.
// =============================================================================
#ifndef MCU_SIM_PROTOCOLO_H
#define MCU_SIM_PROTOCOLO_H

#include <cstdint>
#include <cstddef>

// La lápida de aquel fallo. Si alguien vuelve a introducir un nombre que ya es
// macro, que se entere aquí y no cinco cabeceras más abajo.
#ifdef R_OK
#  if R_OK != 4
#    error "R_OK es una macro con un valor inesperado"
#  endif
// Es la de `access()`: la esperamos. Lo que NO puede haber es un enumerador
// nuestro que se llame igual.
#endif

namespace mcusim {
namespace proto {

// ---------------------------------------------------------------------------
// Identidad y versión
// ---------------------------------------------------------------------------

// 'M','S','G','1' leídos en little-endian. Sirve para dos cosas: cerrar de
// inmediato una conexión que no es de esto (alguien apuntó su navegador al
// puerto) y resincronizar una traza a mano.
inline constexpr uint32_t MAGIA = 0x3147534Du;

// La versión del PROTOCOLO, no la del programa. Se llama `VERSION_PROTO` y no
// `VERSION` por la regla de arriba: `VERSION` es de los nombres que media
// docena de sistemas de construcción definen como macro. Sube cuando cambia el
// significado o la disposición de algo que ya existía; NO sube por añadir un
// tipo de mensaje nuevo, porque para eso está el salto por longitud.
//
//   1  la primera.
//   2  (2026-10) T_PLACA puede traer un <sistema> -varias placas, con los
//      nombres cualificados `A/LD2` y sus <placa id=...> delante- en vez de
//      una <placa>. Con una ventana que solo habla la 1, `mcu-sim` le manda
//      el mismo contenido con la raíz <placa> de siempre. Lo demás, igual.
inline constexpr uint16_t VERSION_PROTO = 2;

// El puerto por omisión. Vecino del 3333 de los dos servidores de GDB, para que
// los puertos del proyecto se recuerden juntos, y fuera del rango bien
// conocido. Se cambia con `--gui host:puerto`.
inline constexpr uint16_t PUERTO_OMISION = 3344;

// Tope de cuerpo que un extremo acepta sin cerrar la conexión. El mensaje más
// grande de verdad es el XML de la placa (`banco.xml` son ~40 kB) y el
// catálogo; ocho megas es holgura de sobra y a la vez un techo que impide que
// una longitud corrupta pida un `malloc` de dos gigas.
inline constexpr uint32_t CUERPO_MAX = 8u * 1024u * 1024u;

// ---------------------------------------------------------------------------
// La cabecera: 16 bytes, sin relleno, todos los campos alineados naturalmente
// ---------------------------------------------------------------------------
struct Cabecera {
    uint32_t magia;        // MAGIA
    uint16_t version;      // la versión EN USO en esta conexión
    uint16_t tipo;         // Tipo, abajo
    uint32_t longitud;     // bytes del cuerpo que siguen a esta cabecera
    uint32_t secuencia;    // contador propio de cada sentido, desde 0
};
static_assert(sizeof(Cabecera) == 16, "la cabecera son 16 bytes exactos");

// ---------------------------------------------------------------------------
// Los tipos de mensaje
//
// El rango dice el sentido y eso es deliberado: un extremo que recibe un tipo
// de su propio rango sabe que algo está mal conectado sin tener que mirar el
// contenido.
//
//   0x0000-0x7FFF   del MODELO a la PANTALLA   (mcu-sim  -> mcu-sim-gui)
//   0x8000-0xFFFF   de la PANTALLA al MODELO   (mcu-sim-gui -> mcu-sim)
// ---------------------------------------------------------------------------
enum Tipo : uint16_t {
    // --- Saludo, antes de que la simulación exista -------------------------
    T_HOLA        = 0x0001,  // quién soy y qué versión hablo
    T_PLACA       = 0x0002,  // la placa (o, desde la v2, el sistema) en XML, UTF-8
    T_CATALOGO    = 0x0003,  // observables y mandos de cada pieza
    T_LISTO       = 0x0004,  // elaborado y ESPERANDO. `sc_start()` no se ha llamado
    T_ILUSTRACION = 0x0005,  // el dibujo SVG de una o varias placas (véase abajo)

    // --- En marcha ---------------------------------------------------------
    T_INSTANTANEA = 0x0010,  // t_sim_ns + n muestras de los observables suscritos
    T_AVISO       = 0x0011,  // texto para la persona: info, aviso, error
    T_ESTADO      = 0x0012,  // corriendo/pausado/terminado + los dos relojes
    T_ORDEN_HECHA = 0x0013,  // eco de una orden con el instante REAL en que se aplicó
    T_PONG        = 0x0014,
    T_IMAGEN      = 0x0015,  // lo que enseña una pantalla: una imagen entera (véase abajo)
    T_IMAGEN_RECT = 0x0016,  // un trozo de una imagen: solo lo que cambió (véase abajo)
    T_SERIE       = 0x0017,  // lo que ha mandado el MCU a un puente serie en memoria
    T_CAMBIOS     = 0x0018,  // cada cambio de las sondas de T_CAPTURA (véase abajo)
    T_DISPARO     = 0x0019,  // la simulación se ha parado por T_PARA_SI (véase abajo)
    T_FIN         = 0x001F,  // se acabó: motivo y código de salida

    // --- De la pantalla al modelo ------------------------------------------
    T_VERSION     = 0x8000,  // la versión que la GUI elige hablar. SIEMPRE el primero
    T_SUSCRIBE    = 0x8001,  // qué observables quiere ver, y cada cuánto
    T_ARRANCA     = 0x8002,  // ¡ahora! política de ritmo y ventana de tiempo
    T_PAUSA       = 0x8003,
    T_SIGUE       = 0x8004,
    T_PASO        = 0x8005,  // avanza N ns simulados y vuelve a pausa
    T_ORDENES     = 0x8006,  // n x Orden, con la semántica de deltas de abajo
    T_PARA        = 0x8007,  // final ordenado: sc_stop()
    T_PING        = 0x8008,
    T_SERIE_ENVIA = 0x8009,  // lo que se teclea en la ventana para un puente en memoria
    T_CAPTURA     = 0x800A,  // qué sondas grabar con cada cambio (véase abajo)
    T_AVANZA      = 0x800B,  // avanza un tiempo, o hasta un instante, y a la pausa (véase abajo)
    T_PARA_SI     = 0x800C   // para la simulación cuando las sondas cumplan algo (véase abajo)
};

inline bool es_del_modelo(uint16_t t)  { return (t & 0x8000u) == 0; }
inline bool es_de_pantalla(uint16_t t) { return (t & 0x8000u) != 0; }

// ---------------------------------------------------------------------------
// Los cuerpos que son POD. Los demás son texto UTF-8 sin terminador: la
// longitud de la cabecera es la que manda, y NO se supone un '\0' al final.
// ---------------------------------------------------------------------------

// Lo que el modelo publica: un identificador plano y un valor. El
// identificador lo asigna T_CATALOGO y vale para toda la ejecución, porque la
// elaboración de SystemC es estática y el inventario de piezas no cambia
// después de ella. Por eso no hace falta renegociarlo nunca.
struct Muestra {
    uint16_t id;           // id_obs global, el que dio el catálogo
    uint16_t relleno;      // a cero. Está para que la struct mida 8 y no 6
    float    valor;
};
static_assert(sizeof(Muestra) == 8, "Muestra son 8 bytes");

// Cabecera de T_INSTANTANEA; detrás van `n` Muestra seguidas.
struct CabInstantanea {
    uint64_t t_sim_ns;
    uint32_t n;
    uint32_t perdidas;     // instantáneas descartadas desde la anterior (véase abajo)
};
static_assert(sizeof(CabInstantanea) == 16, "CabInstantanea son 16 bytes");

// T_IMAGEN (2026-10, sin subir la versión: una ventana que no lo conoce lo
// salta, y no lo recibe nunca, porque no se suscribe a imágenes que no sabe
// pedir): lo que ENSEÑA una pieza con pantalla -un TFT-, entero. Cabecera y
// detrás `ancho` x `alto` píxeles en `formato`, por filas, de arriba abajo.
//
// Las imágenes que una pieza declara van en T_CATALOGO como <imagen>, con un
// `id_obs` del mismo espacio que los observables -detrás de todos ellos, así
// que los de siempre no cambian-, y se piden en T_SUSCRIBE como cualquier
// observable. No van en T_INSTANTANEA: el muestreador, en cada instante de
// la rejilla, manda un T_IMAGEN de cada imagen suscrita SOLO SI HA CAMBIADO
// desde la última -su contenido o su brillo-, y siempre la primera vez. Si la
// salida está atascada no se toma: la siguiente muestra mandará la que haya.
//
// `brillo` es la luz con que se ve, de 0 (apagada: negro) a 1: la
// retroiluminación, media desde la imagen anterior -una retroiluminación con
// PWM se ve con la luz media, como la ve el ojo-. Los píxeles van sin él.
enum FormatoImagen : uint16_t {
    FMT_RGB888 = 1         // tres bytes por píxel: rojo, verde, azul
};
struct CabImagen {
    uint64_t t_sim_ns;
    uint16_t id;           // el id_obs de la imagen, el del catálogo
    uint16_t formato;      // FormatoImagen
    uint16_t ancho, alto;  // en píxeles
    float    brillo;       // 0..1
    uint32_t relleno;      // a cero
};
static_assert(sizeof(CabImagen) == 24, "CabImagen son 24 bytes");

// T_SERIE y T_SERIE_ENVIA (2026-10, sin subir la versión: quien no los
// conoce los salta): los bytes de un PuenteSerie cuyo destino es `memoria`,
// que es el que no abre ningún puerto. La ventana hace de terminal.
//
// Los puentes que valen salen en T_CATALOGO, dentro de su <pieza>, como
// `<serie destino="memoria" formato="115200 8N1"/>`; `pieza` es el índice de
// esa pieza. Detrás de la cabecera van `n` bytes, tal cual: no son
// texto, y pueden traer cualquier valor, el cero incluido.
//
//   * T_SERIE: lo que el MCU ha mandado desde el anterior, en el orden en que
//     salió de la línea. `t_sim_ns` es el instante en que el modelo lo
//     recoge, no el de cada byte. Con la salida atascada no se tira nada: se
//     espera en el puente, y sale cuando haya sitio;
//   * T_SERIE_ENVIA: lo que la ventana manda al MCU, `t_sim_ns` a cero. Entra
//     en la cola del puente hacia el MCU cuando el modelo lo lee, y de ahí a
//     la línea a sus baudios. Lo que no cabe en esa cola se tira y un T_AVISO
//     lo dice. Antes de T_ARRANCA no vale: se salta, como lo desconocido.
struct CabSerie {
    uint64_t t_sim_ns;
    uint16_t pieza;        // índice de pieza que dio el catálogo
    uint16_t relleno;      // a cero
    uint32_t n;            // bytes que siguen
};
static_assert(sizeof(CabSerie) == 16, "CabSerie son 16 bytes");
// T_IMAGEN_RECT (2026-10, sin subir la versión): UN TROZO de una imagen, el
// rectángulo que ha cambiado desde la anterior que salió de ella -entera o a
// trozos-. Cabecera y detrás `w` x `h` píxeles en `formato`, por filas, de
// arriba abajo; `ancho` y `alto` son los de la imagen entera, para que quien
// la recibe compruebe que es la que tiene. Un rectángulo vacío (w = h = 0)
// cambia solo la luz.
//
// SOLO SI SE PIDE: la GUI pone `imagen_parcial=1` en T_VERSION, y sin eso no
// llega nunca -una ventana que no lo conoce sigue recibiendo T_IMAGEN
// enteras-. Aun pidiéndolo, la primera imagen tras una suscripción va entera,
// y también la que cambia en más de media imagen: el trozo ya no ahorra nada.
// Se manda en el orden en que se tomó, así que aplicar los trozos uno detrás
// de otro sobre la última entera da siempre la imagen de ahora.
//
// Es lo que hace barata la pieza mecanizada de una fresadora (parts/pieza.h):
// cada instantánea cambia unas pocas celdas de una imagen de cientos de kB.
struct CabImagenRect {
    uint64_t t_sim_ns;
    uint16_t id;           // el id_obs de la imagen, el del catálogo
    uint16_t formato;      // FormatoImagen
    uint16_t ancho, alto;  // los de la imagen ENTERA
    uint16_t x, y;         // la esquina de arriba a la izquierda del trozo
    uint16_t w, h;         // y su tamaño; 0 x 0, solo la luz
    float    brillo;       // 0..1, la de la imagen entera
    uint32_t relleno;      // a cero
};
static_assert(sizeof(CabImagenRect) == 32, "CabImagenRect son 32 bytes");

// T_CAPTURA y T_CAMBIOS (2026-12, sin subir la versión: quien no los conoce
// los salta, y T_CAMBIOS no llega nunca sin un T_CAPTURA que lo pida). El
// ANALIZADOR LÓGICO: la ventana pide unas sondas y el modelo le manda CADA
// CAMBIO de cada una, con su instante exacto, no una muestra por fotograma
// (doc/analisis_analizador_logico.md de mcu-sim, fase B).
//
//   * T_CAPTURA: CabCaptura y detrás texto UTF-8, una sonda por línea, como
//     la `--sonda` de mcu-sim: `REF[:digital|analogica[:umbral|banda]]`. REF es
//     un nodo (`PA5`, `N/u0.PA5`) o lo que deja ver una pieza
//     (`LD1.encendido`); el tercer campo es el umbral en voltios de una
//     digital, o la banda muerta de una analógica -lo que se mueve menos no se
//     manda-. La sonda k es la de la línea k, desde 0. Reemplaza a la
//     anterior; sin líneas, la apaga. Si una sonda no vale, no se aplica
//     NINGUNA, sigue la anterior y un T_AVISO dice por qué; si vale, un T_AVISO
//     de N_INFO dice qué es cada una. Antes de T_ARRANCA se guarda la última,
//     como T_SUSCRIBE, y graba desde t = 0;
//   * T_CAMBIOS: CabCambios y detrás `n` registros en orden de tiempo, cada
//     uno así:
//
//       varint  dt         picosegundos desde el registro anterior; el primero,
//                          desde `t_desde_ps`
//       varint  sonda*8 + clase
//                          clase 0 = 0, 1 = 1, 2 = Z (el nodo flota), y las
//                          analógicas, con lo que va detrás:
//                          3 = ESCALÓN: un float, el valor, que se queda así
//                              hasta el registro siguiente de la sonda;
//                          4 = RECTA: un float, el valor AQUÍ, al que se ha
//                              llegado en línea recta desde el PUNTO del
//                              registro anterior de la sonda -su instante y su
//                              valor en él- (fase B2);
//                          5 = EXPONENCIAL: tres float, v0, v_inf y tau en
//                              segundos: desde aquí, v = v_inf + (v0 - v_inf)·
//                              e^(-(t - aquí)/tau), hasta el registro siguiente
//                              de la sonda (fase B2). Es la ley de la pieza
//                              -la carga de un condensador-, exacta;
//                          6 y 7, sin usar
//
//     (varint: LEB128 sin signo, 7 bits por byte, el bajo primero; un flanco
//     digital son unos 3 bytes). El PRIMERO de una captura lleva un registro
//     por sonda, en el instante en que empieza: los valores de partida. A igual
//     instante vale el último. Cubren [t_desde_ps, t_hasta_ps], y el siguiente
//     empieza donde acabó este: entre medias, ninguna sonda ha cambiado (o
//     sigue la recta o la exponencial que dijo).
//
//     LOS TRAMOS (fase B2). Una analógica de observable que la pieza sabe
//     escribir con una ley -el condensador, la de su carga- manda la LEY, una
//     vez, y otra cuando cambia: una exponencial que se reescribe en el mismo
//     punto de la misma curva no se manda. Una analógica de observable sin ley
//     se manda en RECTAS: el modelo junta las muestras en tramos rectos con
//     un error que no pasa de su banda muerta (la «puerta giratoria»), y cierra
//     el tramo abierto en cada T_CAMBIOS. Las de nodo, a escalones, como antes.
//
// SI LA VENTANA NO LEE, lo dice `modo`:
//
//   * CAP_HUECOS (el de omisión): la cola de cambios no pasa de `max_cambios`;
//     lo que llega con ella llena SE TIRA, y la simulación no espera. Cuando
//     hay sitio, el siguiente T_CAMBIOS lleva el HUECO -de `hueco_desde_ps` a
//     `hueco_hasta_ps` no se sabe qué pasó- y, en `hueco_hasta_ps`, un registro
//     por sonda con su valor de entonces;
//   * CAP_COMPLETA: no se tira nada. La simulación ESPERA a que la ventana se
//     lleve lo que hay -el modelo va al paso de la ventana-; en esa espera se
//     atienden T_PING, T_PARA, T_PAUSA y otro T_CAPTURA.
enum ModoCaptura : uint32_t { CAP_HUECOS = 0, CAP_COMPLETA = 1 };
struct CabCaptura {
    uint32_t id;           // lo elige la ventana; vuelve en cada T_CAMBIOS
    uint32_t modo;         // ModoCaptura
    uint32_t max_cambios;  // con CAP_HUECOS, la cola; 0 = la de omisión (262144)
    uint32_t relleno;      // a cero
    uint64_t periodo_ns;   // cada cuánto se miran las sondas de observable; 0 = 1000
};
static_assert(sizeof(CabCaptura) == 24, "CabCaptura son 24 bytes");
enum ClaseCambio : uint8_t {
    CC_0 = 0, CC_1 = 1, CC_Z = 2,
    CC_ANALOGICA = 3,   // escalón
    CC_RECTA = 4,       // fase B2
    CC_EXPONENCIAL = 5  // fase B2
};
struct CabCambios {
    uint64_t t_desde_ps, t_hasta_ps;          // lo que cubre, los dos incluidos
    uint64_t hueco_desde_ps, hueco_hasta_ps;  // iguales: no hay hueco
    uint32_t captura;      // el `id` del T_CAPTURA
    uint32_t n;            // registros que siguen
};
static_assert(sizeof(CabCambios) == 40, "CabCambios son 40 bytes");

// T_AVANZA, T_PARA_SI y T_DISPARO (2026-12, fase E del analizador lógico, sin
// subir la versión: el modelo que no los conoce los salta, y T_DISPARO no
// llega nunca sin un T_PARA_SI que lo pida). Lo que le faltaba a la ventana
// de ModelSim: avanzar un tiempo y PARAR DONDE PASA ALGO.
//
//   * T_AVANZA: `Avanza`. Con AV_DURANTE, avanza `ps` picosegundos desde
//     ahora -o desde el final del avance en curso, si lo hay- y se pone en
//     pausa EXACTAMENTE allí; con AV_HASTA, hasta el instante absoluto `ps`.
//     Con cualquier ritmo (T_PASO, en ns, solo con RIT_DEMANDA), en pausa o
//     en marcha. Un instante que ya ha pasado deja la simulación en pausa
//     donde está, con un T_AVISO. T_PAUSA cancela el avance. Antes de
//     T_ARRANCA se guarda el último y vale desde t = 0;
//   * T_PARA_SI: `CabParaSi` y detrás `n` x `PatronParaSi`. Una condición
//     sobre las sondas de la captura en curso (por su número, el de su línea
//     en T_CAPTURA), como el disparo de la ventana:
//       - PS_FLANCO: la sonda `sonda` sube (PS_SUBE), baja (PS_BAJA) o
//         cualquiera de las dos; una digital, de 0 a 1 o de 1 a 0; una
//         analógica, cruzando `nivel`;
//       - PS_NIVEL: la sonda está por encima (PS_SUBE) o por debajo (PS_BAJA)
//         de `nivel` -una digital, a 1 o a 0-; si ya lo está al armarla,
//         ahora;
//       - PS_PATRON: las `n` digitales del patrón a la vez a su valor (0 o 1),
//         cuando empieza a cumplirse;
//       - PS_NADA: la desarma.
//     El modelo se pone en PAUSA `retardo_ps` después del instante en que se
//     cumple -en ese mismo picosegundo, si es 0- y lo dice con T_DISPARO y un
//     T_ESTADO con F_PAUSADA. Es de UN disparo: para otro, otro T_PARA_SI. La
//     reemplaza otro T_PARA_SI, y la desarma un T_CAPTURA nuevo (las sondas
//     son otras), con un T_AVISO. Si no vale -sin captura, una sonda que no
//     está, un patrón con una analógica-, un T_AVISO dice por qué y no se arma
//     nada. Antes de T_ARRANCA se guarda la última y se arma con la captura.
//     El instante: el del cambio en un nodo; en un observable, entre dos
//     muestras -el de su ley, si la tiene, o en recta-: si con el retardo ya
//     ha pasado, se para en cuanto se ve, y T_DISPARO lo dice;
//   * T_DISPARO: `Disparado`, el instante de la condición y el de la pausa.
enum ModoAvanza : uint32_t { AV_DURANTE = 0, AV_HASTA = 1 };
struct Avanza {
    uint64_t ps;           // lo que se avanza, o el instante absoluto
    uint32_t modo;         // ModoAvanza
    uint32_t relleno;      // a cero
};
static_assert(sizeof(Avanza) == 16, "Avanza son 16 bytes");
enum TipoParaSi : uint32_t { PS_NADA = 0, PS_FLANCO = 1, PS_NIVEL = 2, PS_PATRON = 3 };
enum SentidoParaSi : uint32_t { PS_SUBE = 0, PS_BAJA = 1, PS_AMBOS = 2 };
struct CabParaSi {
    uint32_t id;           // lo elige la ventana; vuelve en T_DISPARO
    uint32_t tipo;         // TipoParaSi
    uint32_t sentido;      // SentidoParaSi
    uint32_t sonda;        // la de un flanco o un nivel
    float    nivel;        // en voltios (o en lo que mida el observable)
    uint32_t n;            // PatronParaSi que siguen
    uint64_t retardo_ps;   // de la condición a la pausa
};
static_assert(sizeof(CabParaSi) == 32, "CabParaSi son 32 bytes");
struct PatronParaSi {
    uint32_t sonda;
    uint32_t valor;        // 0 o 1
};
static_assert(sizeof(PatronParaSi) == 8, "PatronParaSi son 8 bytes");
struct Disparado {
    uint32_t id;           // el de T_PARA_SI
    uint32_t relleno;
    uint64_t t_condicion_ps, t_parada_ps;
};
static_assert(sizeof(Disparado) == 24, "Disparado son 24 bytes");

// Lo que la pantalla manda: tocar un mando de una pieza.
//
// LA SEMÁNTICA DEL TIEMPO, que es lo único no obvio de todo el protocolo:
// dentro de UN mensaje T_ORDENES con n órdenes,
//
//   * la PRIMERA lleva un tiempo ABSOLUTO desde el inicio de la simulación si
//     el mensaje llega ANTES de T_ARRANCA; y un tiempo RELATIVO al instante
//     simulado en que el modelo lo saca de la cola, si la simulación ya está
//     en marcha;
//   * las SIGUIENTES llevan el tiempo TRANSCURRIDO DESDE LA ANTERIOR. Deltas,
//     no instantes. Un delta de 0 es legal y quiere decir «en el mismo
//     instante, y en el orden en que vienen»; un delta no cabe negativo porque
//     el campo no tiene signo, y eso es lo que garantiza la monotonía.
//
// La diferencia entre los dos casos no es cosmética: una secuencia enviada
// ANTES de arrancar es reproducible al picosegundo, y una enviada en marcha
// aterriza donde el reloj de pared decida. Por eso el modelo devuelve
// T_ORDEN_HECHA con el instante real: con eso la sesión se puede grabar y
// volver a ejecutar sin GUI (`doc/analisis_gui.md` §9).
struct Orden {
    uint64_t t_sim_ns;     // absoluto (la 1.ª) o delta desde la anterior
    uint16_t pieza;        // índice de pieza que dio el catálogo
    uint16_t mando;        // índice de mando dentro de esa pieza
    float    valor;
};
static_assert(sizeof(Orden) == 16, "Orden son 16 bytes");

// Eco de T_ORDEN_HECHA: la orden tal y como se aplicó, ya con instante absoluto.
struct OrdenHecha {
    uint64_t t_sim_ns;     // el instante simulado REAL, absoluto
    uint16_t pieza, mando;
    float    valor;
    uint32_t resultado;    // 0 = aplicada; véase Resultado
    uint32_t relleno;
};
static_assert(sizeof(OrdenHecha) == 24, "OrdenHecha son 24 bytes");

enum Resultado : uint32_t {
    RES_OK          = 0,
    RES_PIEZA       = 1,   // no hay tal pieza
    RES_MANDO       = 2,   // la pieza no tiene ese mando
    RES_RANGO       = 3,   // valor fuera de [min, max] del mando: se recorta y se avisa
    RES_TARDE       = 4    // el instante pedido ya había pasado: se aplicó al recibirla
};

// T_ARRANCA
enum Ritmo : uint32_t {
    RIT_REAL   = 0,   // 16,7 ms simulados por fotograma, esperando si sobra tiempo
    RIT_LIBRE  = 1,   // todo lo que se pueda
    RIT_DEMANDA= 2    // no avanza sin T_PASO
};
struct Arranca {
    uint32_t ritmo;        // Ritmo
    float    factor;       // solo con RIT_REAL: 1.0 = tiempo real, 0.5 = la mitad
    uint64_t ventana_ns;   // 0 = la de mcu-sim: la de su línea de órdenes, o sin
                           // fin si no se le dio ninguna (se para con T_PARA)
};
static_assert(sizeof(Arranca) == 16, "Arranca son 16 bytes");

// T_SUSCRIBE: cabecera y detrás `n` uint16_t con los id_obs que se quieren.
// n = 0 quiere decir «ninguno»: es legal y apaga las instantáneas.
struct CabSuscribe {
    uint32_t periodo_ns_lo, periodo_ns_hi;   // periodo de muestreo en ns simulados
    uint32_t n;
    uint32_t relleno;
};
static_assert(sizeof(CabSuscribe) == 16, "CabSuscribe son 16 bytes");

// T_PASO
struct Paso { uint64_t ns; };

// T_ESTADO. F_CONGELADA (2026-11-09, sin subir la versión): con
// `--stopped-core-stops-sim`, un núcleo parado por el depurador tiene el
// tiempo simulado detenido; el modelo sigue atendiendo a la ventana y a los
// depuradores. Una ventana anterior que no la conoce la trata como en marcha.
enum Fase : uint32_t { F_ESPERANDO = 0, F_CORRIENDO = 1, F_PAUSADA = 2, F_TERMINADA = 3,
                       F_CONGELADA = 4 };
struct Estado {
    uint32_t fase;         // Fase
    uint32_t relleno;
    uint64_t t_sim_ns;
    double   t_pared_s;    // segundos de reloj de pared desde T_ARRANCA
    uint64_t deltas;       // sc_delta_count()
};
static_assert(sizeof(Estado) == 32, "Estado son 32 bytes");

// T_AVISO: cabecera y detrás el texto UTF-8, `longitud - sizeof(CabAviso)` bytes.
enum Nivel : uint32_t { N_INFO = 0, N_AVISO = 1, N_ERROR = 2, N_FATAL = 3 };
struct CabAviso {
    uint32_t nivel;        // Nivel
    uint32_t origen_len;   // bytes del `id` de SC_REPORT, que van primero
    uint64_t t_sim_ns;
};
static_assert(sizeof(CabAviso) == 16, "CabAviso son 16 bytes");

// T_FIN
enum Motivo : uint32_t {
    M_VENTANA  = 0,   // se agotó la ventana de tiempo pedida
    M_PARA     = 1,   // la GUI lo pidió
    M_ERROR    = 2,   // el modelo se rindió
    M_SC_STOP  = 3    // alguien llamó a sc_stop() desde dentro del modelo
};
struct Fin {
    uint32_t motivo;       // Motivo
    int32_t  codigo;       // el que devolverá el proceso
    uint64_t t_sim_ns;
};
static_assert(sizeof(Fin) == 16, "Fin son 16 bytes");

// T_HOLA y T_VERSION llevan texto: véase `doc/protocolo.md` §3. Son los dos
// únicos mensajes cuyo cuerpo es texto estructurado y no POD, a propósito: son
// los que tienen que poder crecer sin romper a nadie.
//
// T_ILUSTRACION (2026-10, sin subir la versión: una ventana que no lo conoce
// lo salta) lleva el dibujo SVG de una o varias placas, uno por FICHERO, entre
// T_CATALOGO y T_LISTO: las cabeceras al estilo de T_HOLA hasta la primera
// línea en blanco, y detrás el SVG tal cual:
//
//   placas=L1 L2              los ids de las placas que lo usan; en una placa
//   fichero=pc104_leds.svg    suelta, `placas=` vacío
//
//   <svg xmlns=...>...</svg>

} // namespace proto
} // namespace mcusim

#endif // MCU_SIM_PROTOCOLO_H
