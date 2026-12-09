// =============================================================================
// sim_main.cpp — El modelo, con la placa en un fichero
//
//   ./build/mcu-sim placa.xml [firmware.bin] [ms_simulados]
//
// (Paso 3 de la ruta de adopción del esquema XML+SVG de QtSysC; véase
//  doc/stm32f4xx/stm32f407vg_parts_paso3.md.)
//
// Es el modo de uso que justifica los tres pasos. `sc_main.cpp` es la suite de
// verificación: 1871 comprobaciones sobre una placa fija escrita en C++. Esto
// es lo otro — los MCUs y la placa que diga el XML, con el firmware que se les
// pase—, y para cambiar de placa no hace falta recompilar nada.
//
// VARIOS MCUs. Una placa puede declarar cero, uno o varios `<mcu>`, cada uno
// con su firmware, su modo de depuración y su puerto de GDB
// [doc/multi_mcu.md, §5]:
//
//   <mcu tipo="STM32F407VG" id="u0" firmware="maestro.bin"
//        depuracion="dap"   puerto_gdb="3333"/>
//   <mcu tipo="STM32F407VG" id="u1" firmware="esclavo.bin"
//        depuracion="pines" puerto_gdb="3334"/>
//
// o `depuracion="openocd"`, con el puerto de remote_bitbang en puerto_gdb: una
// sonda SWD para que OpenOCD hable con los pines (verif/sonda_openocd.h); o
// `depuracion="cmsis-dap"`, una sonda CMSIS-DAP por TCP para el `cmsis-dap tcp`
// de OpenOCD (verif/sonda_cmsis_dap.h). Si la placa del chip lleva una pieza
// `Xds110`, esas dos sondas son la suya: van por J101 (doc/analisis_xds110.md).
//
// Y la regla que hace que nada de esto rompa lo anterior:
//
//   ningún <mcu>   con `--mcu TIPO`, un MCU de ese tipo y nodos con nombre
//                  desnudo (`PD12`). SIN `--mcu`, LA PLACA NO LLEVA MCU: solo
//                  sus piezas, todo nodo es de la placa, y un nodo con nombre
//                  de pin (`PD12`, `NRST`, `VDD`...) es un error que dice qué
//                  falta, porque casi siempre es un <mcu> olvidado. Hasta el
//                  2026-10-05 sin decir nada se montaba un STM32F407VG; ahora
//                  el MCU se declara siempre;
//   un <mcu>       valen los dos nombres, `PD12` y `u0.PD12`, y los argumentos
//                  de la línea de órdenes siguen sirviendo: manda la línea de
//                  órdenes sobre lo que diga el XML, también `--mcu` sobre su
//                  tipo;
//   dos o más      solo con prefijo, y cada MCU lleva LO SUYO en el XML. Un
//                  firmware o un puerto sueltos en la línea de órdenes ya no
//                  designan a nadie, así que se rechazan nombrando los MCUs:
//                  un firmware cargado en el chip equivocado es de los fallos
//                  más caros de diagnosticar.
//
// El orden importa y es el único posible:
//
//   1. leer el fichero -que NO construye nada, solo declara-;
//   2. resolver la lista de MCUs y aplicarle la línea de órdenes;
//   3. crear los nodos COMPARTIDOS que la placa declare con `une`, porque un
//      pad que va a un nodo compartido no puede crear el suyo y `Pad::net` es
//      un `sc_port` que se ata en el constructor: la decisión hay que tomarla
//      antes de que el MCU exista;
//   4. construir los MCUs con ese cableado y dar de alta sus nodos (154 por
//      chip: los 144 pads con su nombre de esquemático y los diez de
//      alimentación);
//   5. validar la declaración: nodo inexistente, pad que este encapsulado no
//      saca, identificador repetido, referencia hacia delante, tipo que la
//      factoría no conoce;
//   6. construir las piezas;
//   7. validar lo ELÉCTRICO, que necesita las piezas montadas para saber qué
//      terminal conduce y cuál solo escucha;
//   8. y solo entonces `sc_start()`.
//
// Que leer vaya ANTES que construir los MCUs no era así al principio, y es lo
// que permite los pasos 2 y 3. Fue un acierto del paso 3 que aquí se cobra
// solo: leer devuelve datos, y con datos todavía se puede decidir.
//
// Todo lo que va del 1 al 7 ocurre en la elaboración, porque la de SystemC es
// estática: no se puede añadir una pieza con la simulación en marcha. Esa es
// también la razón por la que los pasos 5 y 7 sirven para algo — avisan antes
// de simular, que es cuando el aviso todavía ahorra tiempo.
// =============================================================================
#include <systemc>
#include <chrono>
#include <csignal>
#include <thread>
#include <cstdio>
#include <cstdlib>
#include <fstream>
#include <map>
#include <memory>
#include <sstream>
#include <set>
#include <string>
#include <vector>
#include "../common/congela.h"
#include "../common/asan_opciones.h"
#include "../common/memoria_nv.h"
#include "../common/gui_destino.h"
#include "../common/gui_cliente.h"
#include "../common/serie_destino.h"
#include "../common/svg_variantes.h"
#include "../common/verbosidad.h"
#include "soc_f4.h"
#include "../verif/image_loader.h"
#if defined(_WIN32)
#include <windows.h>
#include <timeapi.h>          // timeBeginPeriod: -lwinmm
#endif

// ---------------------------------------------------------------------------
// EL TITULAR DEL COPYRIGHT, EN UN SOLO SITIO.
//
// La AGPL se hace valer a traves del copyright, asi que este nombre no es
// decorativo: es lo que convierte «hay que publicar las mejoras» en algo
// exigible. Va aqui y no repartido por cien ficheros para que cambiarlo sea
// una linea. Lo imprime `--licencia`, y el fichero LICENSE de la raiz dice lo
// mismo.
//
// ESTA A PROPOSITO SIN RELLENAR EN EL PARCHE QUE LO INTRODUJO: ponerle un
// nombre a la titularidad de otro no es cosa de quien escribe el codigo.
// ---------------------------------------------------------------------------
// La version que `mcu-sim` dice de si mismo: con `-v` o `--version`, en
// `--argumentos` y en el saludo con la GUI (T_HOLA, clave `mcu_sim`). Es
// informativa: lo que decide si los dos se entienden es la version del
// PROTOCOLO, no esta.
//
// Se escribe igual que la de `mcu-sim-gui`: la de la proxima Release con
// «-desarrollo» detras (`0.2.0-desarrollo`) en lo compilado a mano, y la de la
// etiqueta sola en una Release (el Makefile pasa -DVERSION_MCU_SIM=\"0.2.0\"
// al construir `v0.2.0`). VERSION_BASE_MCU_SIM es el equivalente del
// `project(... VERSION 0.2.0)` del CMakeLists.txt de la GUI: al preparar una
// Release se sube en los dos sitios a la vez.
#define VERSION_BASE_MCU_SIM "0.2.0"
#ifndef VERSION_MCU_SIM
#define VERSION_MCU_SIM VERSION_BASE_MCU_SIM "-desarrollo"
#endif

#ifndef TITULAR_COPYRIGHT
#define TITULAR_COPYRIGHT "Francisco Rodríguez Ballester (prodrig@disca.upv.es)"
#endif
#include "../verif/gdb_stub.h"
#include "../verif/sonda_openocd.h"
#include "../verif/sonda_cmsis_dap.h"
#include "../verif/sonda_jtag_rv.h"
#include "../rv/gdb/gdb_stub_rv.h"
#include "../parts/netlist_parts.h"
#include "../parts/netlist_xml.h"
#include "../parts/frontera_gui.h"
#include "../parts/enlace_gui.h"
#include "../parts/exporta_piezas.h"
#include "../parts/grabador.h"
#include "../parts/captura.h"
#include "exporta_mcu.h"
#include "../soc/stm32f4_mcu.h"
#include "../soc/stm32f446.h"
#include "../soc/msp432p4/msp432p4_mcu.h"
#include "../soc/msp432e4/msp432e4_mcu.h"
#include "../soc/stm32f3/stm32f3_mcu.h"
#include "../soc/esp32c3/esp32c3_mcu.h"
#include "../soc/msp430/g2553/g2553_mcu.h"
#include "../soc/msp430/f5529/f5529_mcu.h"
#include "../soc/msp430/fr2/fr2_mcu.h"
#include "../soc/msp430/ezfet/ezfet.h"
#include "../soc/esp32c6/esp32c6_mcu.h"

using namespace sc_core;
using namespace stm32;

// Los tipos de MCU que este ejecutable sabe CONSTRUIR: los once miembros de la
// familia F405/F407, que salen del catálogo de `top/mcu_caps.h` y no de una
// lista escrita aquí. Un miembro nuevo aparece en `--mcu`, en `--help` y en el
// mensaje de error sin tocar este fichero.
static std::string mayus(std::string s) {
    for (char& c : s) if (c >= 'a' && c <= 'z') c = char(c - 'a' + 'A');
    return s;
}
// Desde T0, el catalogo COMUN: los STM32 de `top/mcu_caps.h` y los de las
// familias que se dan de alta solas (`soc/mcu_desc.h`).
static std::string tipos_como_texto() { return CatalogoMcu::como_texto(); }

// Y las FAMILIAS que este ejecutable sabe construir, que es otra cosa: el
// catálogo dice qué chips existen, y la factoría dice de cuáles hay modelo.
// Mientras solo esté registrada `STM32F4` las dos listas se corresponden; el
// día que el catálogo tenga un F446 y su modelo no esté enlazado, este texto
// es el que se lo explica al usuario en vez de montarle otro chip a escondidas.
static std::string familias_como_texto() {
    std::string s;
    for (const std::string& f : FabricaMcu::familias()) {
        if (!s.empty()) s += ", ";
        s += f;
    }
    return s.empty() ? std::string("(ninguna)") : s;
}

static std::string g_placa, g_img, g_nombre = "placa";
static double      g_ms      = 100.0;
// Si la ventana de tiempo se dio en la linea de ordenes. Con `--gui` importa:
// si no se dio, y la ventana tampoco la pone en T_ARRANCA, la simulacion no
// tiene fin y se para desde la ventana (fase 6).
static bool        g_ms_dado = false;
static bool        g_sin_fin = false;
static bool        g_solo_valida = false;
static bool        g_netlist = false;      // --netlist: --valida, y el volcado
// `--vcd FICHERO`, `--sonda REF[:tipo[:umbral|banda]]` y `--sonda-periodo NS`: las
// sondas y su fichero de ondas (parts/grabador.h, fase A del analizador
// logico, doc/analisis_analizador_logico.md)
static std::string g_vcd;
static std::vector<std::string> g_sondas;
static double      g_sonda_periodo_ns = 1000.0;
// `--espera-terminal` (P-14, fase D7): no arrancar el MCU hasta que haya un
// terminal en cada puente serie por red. Sin esto, lo primero que imprime un
// firmware -el saludo- sale cuando todavia no hay nadie y se descarta (D-6).
static bool        g_espera_terminal = false;
static bool        g_ondas = false;
static bool        g_traza_gdb = false;
// Factor de tiempo real: 0 = a toda velocidad (lo de siempre);
// 1 = un segundo simulado por segundo de reloj de pared; 0,5 = a la
// mitad, para poder mirar lo que pasa.
static double      g_tiempo_real = 0.0;
// `--mcu TIPO`. Vacio, no se ha dicho. NO HAY MCU POR OMISION: sin <mcu> en el
// XML y sin esto, la placa va sin MCU. Con un <mcu> en el XML, MANDA SOBRE SU
// TIPO -como el firmware o el puerto de la linea de ordenes mandan sobre los
// suyos-; con varios, no dice a cual y es un error.
static std::string g_tipo_mcu;
// Depuración pedida por la línea de órdenes. `g_gdb_modo` vacío = no se pidió.
static std::string g_gdb_modo;          // "pines", "dap", "openocd" o "cmsis-dap"
static std::string g_swo;               // --swo: a donde va la traza del Xds110
static double      g_swo_bitrate = 0;   // --swo-bitrate (0: el de la placa)
// `--firmware ID=FICHERO` y `--sin-firmware[=ID]`: el firmware de CADA chip,
// o ninguno, por la linea de ordenes, tambien con varios MCUs. Mandan sobre
// el firmware= de su <mcu>. Lo pide el dialogo de lanzamiento de mcu-sim-gui
// (su plan §42), que tiene una fila por chip.
static std::vector<std::pair<std::string, std::string>> g_firmwares;   // id, fichero
// `--contenido ID=FICHERO`: el fichero de la memoria no volatil de un MCU o de
// una pieza, por encima del `contenido` del XML (common/memoria_nv.h)
static std::vector<std::pair<std::string, std::string>> g_contenidos;
static bool g_lista_memorias = false;
// Ctrl-C o SIGTERM con memorias que guardar: la simulacion acaba en orden, y
// las guarda (`Sim::vigila_senal`). La segunda vez, se muere sin mas
static volatile std::sig_atomic_t g_senal = 0;
static void al_recibir_senal(int s) {
    g_senal = s;
    std::signal(s, SIG_DFL);
}
static std::vector<std::string> g_sin_firmware;                        // ids
// `--restore-rdp[=ID]`: el RDP de un STM32 a su valor de fabrica tras cargar
// su contenido, aunque este en el nivel 2. Sin ID, el de todos
static std::vector<std::string> g_restore_rdp;
static bool        g_restore_rdp_todos = false;
// `--restore-otp[=ID]`: la OTP de un STM32F4 con `contenido` a la de fabrica
// tras cargarlo. Sin ID, la de todos los que tienen contenido
static std::vector<std::string> g_restore_otp;
static bool        g_restore_otp_todos = false;
static bool        g_sin_firmware_todos = false;
// `--rom [ID=]VALOR` y `--tlv [ID=]FICHERO` (T4 del MSP432): la ROM de
// DriverLib y el TLV de los chips que los tienen. Con ID, de ese chip, y
// manda sobre el rom=/tlv= de su <mcu>; sin ID, de todos los que los tienen
// -y es un error que no lo tenga ninguno-.
static std::vector<std::pair<std::string, std::string>> g_roms, g_tlvs, g_bsls,
                                                        g_eths, g_usbs, g_jtags;   // id ("" = todos), valor
// `--mcus`: la lista de los MCUs de la placa, en XML, y nada mas
static bool        g_lista_mcus = false;
static unsigned    g_gdb_puerto = 0;
static bool        g_flash_rapida = false;   // --flash-rapida (E6)
static std::string g_ezfet_dir;               // --ezfet-imagenes (M11)
static std::string g_ezfet_pty = "/tmp/ttyEZFET";   // --ezfet-pty
static stm32::EzFet* g_ezfet = nullptr;
static bool        g_congela = false;        // --stopped-core-stops-sim
static bool        g_puerto_dado = false;

// --- La ventana (`mcu-sim-gui`) ---------------------------------------------
// `--gui host:puerto` dice donde esta la ventana. Desde la fase 3 del plan,
// `sim` se conecta a ella despues de montar la placa, le manda la placa y el
// catalogo, y NO EMPIEZA a simular hasta que la ventana diga «arranca»
// (`saluda_gui`, mas abajo). Sin el argumento, nada de esto existe.
static bool          g_gui_pedida = false;
static stm32::gui::Destino g_gui;

// --- Los puentes serie (`PuenteSerie`) --------------------------------------
// `--serie ID=DESTINO` se aplica sobre lo que dice la placa y se comprueba que
// no choca con nada (fase D0). La pieza existe desde la D2 con el destino
// `memoria`; el socket en crudo llegó en la D3 y RFC 2217 en la D5
// [doc/analisis_puente_serie.md §10].
static std::vector<stm32::serie::Asignacion> g_serie;

// ---------------------------------------------------------------------------
// Un MCU montado: lo que la placa declaró, el chip, su stub de pines si lo
// lleva, y los drivers con los que se le da corriente.
// ---------------------------------------------------------------------------
struct McuMontado {
    DeclMcu       decl;
    // El chip, por la interfaz: es lo que la factoria devuelve, y lo que
    // permite que `tipo=` despache de verdad en vez de comprobarse.
    mcu_if*       mcu  = nullptr;
    GdbStub*      stub = nullptr;       // solo en modo "pines" y con puerto
    // El de pines de un RISC-V (G2', E6): el stub sobre un DTM por JTAG
    GdbStubRv*    stub_rv = nullptr;
    // El que el chip se hace él (un MSP430: su sonda por SBW, P-20)
    GdbRspBase*   stub_chip = nullptr;
    JtagSonda*    sonda_jtag = nullptr;
    DmiPorJtag*   dmi_jtag = nullptr;
    SondaRed*     ocd  = nullptr;       // modos "openocd" y "cmsis-dap", con puerto
    std::string   xds;                  // la pieza Xds110 que hace de sonda, si la hay
    // Las limitaciones que se dijeron al montar: si `--rom`/`--tlv` las
    // cambian, se dicen las nuevas (T4 del MSP432)
    std::vector<std::string> ojo;
};

// La conexion con la ventana, si hay `--gui` y el saludo ha empezado. Es
// global por `muere()`: un modelo que se rinde con la GUI escuchando se lo
// dice con un T_FIN antes de irse, en vez de dejarla mirando un socket que se
// cierra sin explicacion.
static stm32::gui::ClienteGui* g_cliente = nullptr;
// Y con la simulacion en marcha, el enlace que atiende esa conexion (fase 4).
static stm32::gui::EnlaceGui*  g_enlace  = nullptr;

static uint64_t ahora_ns() {
    return uint64_t(sc_time_stamp().value() / sc_time(1, SC_NS).value());
}

static void muere(const std::string& msg) {
    std::fprintf(stderr, "%s\n", msg.c_str());
    if (g_enlace)       g_enlace->termina(mcusim::proto::M_ERROR, 2);
    else if (g_cliente) g_cliente->fin(mcusim::proto::M_ERROR, 2, ahora_ns());
    std::exit(2);
}

// ---------------------------------------------------------------------------
// `sim --help COMPONENTE`
//
// La ficha de una pieza: qué hace, qué terminales tiene y qué atributos admite
// en el XML. El texto NO ESTÁ AQUÍ: lo lleva cada entrada de la factoría, en la
// misma llamada que da de alta el creador [parts/part_help.h]. Esto solo lo
// busca y lo imprime, y por eso una pieza nueva sale en `--help` sin tocar este
// fichero — que es media respuesta a «añade esta capacidad a todos los
// componentes que se añadan en el futuro». La otra media es que la macro de
// registro exige la ayuda, así que no se puede añadir una pieza sin ella.
// ---------------------------------------------------------------------------
// `--help perfiles`: los perfiles de conector (B14); `--help PERFIL`, uno
static int ayuda_de_perfiles(const std::string& que) {
    if (que == "perfiles") {
        std::printf("Los perfiles de conector: perfil=\"...\" en un Conector o un Jumper.\n"
                    "Dan su forma y el uso de cada pin: `CN5.D13` es otro nombre de `CN5.6`,\n"
                    "y un <acopla> entre dos con perfil comprueba que cada pin cae sobre\n"
                    "uno con el mismo uso. `--help PERFIL` dice los de uno.\n\n");
        for (const PerfilConector& p : perfiles_conector())
            std::printf("  %-30s %ux%-3u %s\n", p.nombre, p.filas, p.columnas, p.titulo);
        return 0;
    }
    const PerfilConector* p = perfil_conector(que);
    if (!p) return -1;
    std::printf("%s: %s, %ux%u, en zigzag\n  (%s)\n\n", p->nombre, p->titulo, p->filas, p->columnas, p->fuente);
    GeomConector g;
    g.filas = p->filas;
    g.columnas = p->columnas;
    g.perfil = p;
    for (unsigned k = 1; k <= p->pines.size(); ++k) {
        const PinPerfil& q = p->pines[k - 1];
        const std::string a = g.alias_k(k);
        std::printf("  %3u  %-12s %-13s %s%s\n", k, q.uso, q.clase, q.otros,
                    a.empty() ? "  (sin alias: se repite o no es un nombre)" : "");
    }
    return 0;
}

static int ayuda_de_componente(const std::string& que) {
    if (const int r = ayuda_de_perfiles(que); r >= 0) return r;
    const std::string tipo = Fabrica::busca_laxo(que);
    if (tipo.empty()) {
        std::fprintf(stderr,
            "no se que es un componente de tipo '%s'.\n\n"
            "Los tipos que se saben construir son:\n  %s\n\n"
            "Se escriben con la mayuscula inicial en el XML -`Led`, no `LED`-,\n"
            "aunque aqui, para preguntar, da igual como se escriban.\n",
            que.c_str(), Fabrica::tipos_como_texto().c_str());
        return 1;
    }
    const Ayuda* a = Fabrica::ayuda(tipo);
    // No puede pasar -la macro de registro exige la ayuda-, pero si alguien
    // consigue registrar una pieza sin ella, que se vea, y que se vea dónde se
    // arregla. Una ayuda vacía en silencio sería lo único peor que no tenerla.
    if (!a || !a->completa()) {
        std::fprintf(stderr,
            "el componente '%s' existe pero no se ha explicado: su entrada en\n"
            "src/parts/netlist_parts.h se registro con una ayuda vacia. Eso es\n"
            "un fallo del modelo, no del fichero de placa.\n", tipo.c_str());
        return 1;
    }
    std::fputs(a->texto(tipo).c_str(), stdout);
    return 0;
}

SC_MODULE(Sim) {
    std::vector<McuMontado> mcus;
    // Las memorias no volatiles con `contenido`: se cargan antes del firmware
    // y se guardan al acabar (common/memoria_nv.h)
    struct MemoriaMontada {
        std::string     id;          // "N/u0", "U5"; "(el mcu)" el de --mcu
        std::string     ruta;
        memoria_nv_if*  nv  = nullptr;
        mcu_if*         mcu = nullptr;   // si es la de un chip
        bool            cargada = false; // se intento: al acabar, se guarda
        size_t          bytes = 0;       // los que trajo el fichero
    };
    std::vector<MemoriaMontada> memorias;
    NodeMap      nodos;
    Netlist      placa;
    unsigned     n_avisos = 0;
    bool         hay_stub = false;
    bool         hay_puente_red = false;   // un PuenteSerie por TCP (D3)

    // La frontera con `mcu-sim-gui` (fase 1 de su plan): el muestreador y el
    // aplicador. Se construye SIEMPRE, porque la elaboracion de SystemC es
    // estatica y no se puede decidir despues; y mientras nadie la active sus
    // dos procesos esperan sobre un evento que nadie notifica, asi que sin
    // `--gui` este programa simula exactamente lo mismo que antes. La activa
    // el saludo (`saluda_gui`), con el catalogo de las piezas ya montadas.
    stm32::gui::FronteraGui frontera{"frontera"};
    // Y el enlace que atiende la conexion con la simulacion en marcha (fase
    // 4): lo mismo, construido siempre y quieto hasta que el saludo lo active.
    stm32::gui::EnlaceGui   enlace{"enlace", frontera};
    // Las sondas: construido siempre, como la frontera; sin --sonda su
    // proceso acaba en cuanto empieza y no engancha ningun nodo
    stm32::Grabador grabador{"grabador"};
    // Y las que pide la ventana (T_CAPTURA, fase B): lo mismo, y su proceso
    // espera a la primera captura
    stm32::Captura  captura{"captura"};
    // Los avisos de la placa -lo electrico y los puentes serie-, para la
    // ventana: los ve antes de pulsar «arranca», que es cuando ahorran tiempo.
    std::vector<std::string> avisos_placa;
    // Los dibujos de las placas, leídos, para mandárselos a la ventana: uno
    // por FICHERO, con las placas que lo usan (doc/analisis-uso-ilustraciones.md)
    struct DibujoLeido {
        std::vector<std::string> placas;   // ids en el sistema; "" en una placa suelta
        std::string ruta, svg;
        std::map<std::string, std::string> variantes;   // las de sus piezas
        std::map<std::string, std::string> rotulos;     // y lo que dicen sus textos
        int giro = 0;                                   // y cuánto se gira
    };
    std::vector<DibujoLeido> dibujos;
    // Un dibujo de placa es un dibujo, no una foto en alta resolucion: mucho
    // menos que los 8 MiB que deja pasar el protocolo
    static constexpr size_t DIBUJO_MAX = 2u * 1024u * 1024u;

    SC_CTOR(Sim) {
        // --- 1. Leer. No construye nada: devuelve datos ---------------------
        // `--mcu` decide tambien como se leen los nombres de pin de la placa
        // (T0): `P1.0` es PB0 en un STM32 y el primer pin de un MSP432P4.
        ContextoNomenclatura::g().pon_tipo_por_omision(g_tipo_mcu);
        const std::string e = placa_o_sistema_desde_fichero(placa, g_placa, &g_nombre);
        if (!e.empty()) muere("error de netlist: " + e);

        // --- 2. La lista de MCUs, y la línea de órdenes encima ---------------
        std::vector<DeclMcu> decls = placa.mcus();
        if (!g_tipo_mcu.empty()) {
            if (decls.empty() && placa.es_sistema()) {
                // En un sistema no hay a qué placa ponérselo: el chip se
                // declara en la placa que lo lleva.
                muere("en un <sistema>, --mcu no pone un MCU: ninguna placa declara "
                      "uno, y no se sabe en cual iria. Declaralo en la placa que lo "
                      "lleva, con <mcu tipo=\"" + g_tipo_mcu + "\" id=\"u0\"/>");
            } else if (decls.empty()) {      // ninguno declarado: el de --mcu
                DeclMcu m;
                m.tipo = g_tipo_mcu;         // id vacío -> nodos con nombre desnudo
                decls.push_back(m);
            } else if (decls.size() == 1) {  // --mcu manda sobre su tipo
                // Se vacia la salida: si la placa no cabe en el chip nuevo, el
                // error sale por stderr y tiene que leerse DESPUES de esto.
                if (mayus(decls[0].tipo) != g_tipo_mcu) {
                    std::printf("  [mcu] %s: --mcu %s sustituye al %s que declara "
                                "la placa\n", decls[0].id.c_str(), g_tipo_mcu.c_str(),
                                decls[0].tipo.c_str());
                    std::fflush(stdout);
                }
                decls[0].tipo = g_tipo_mcu;
                placa.cambia_tipo_mcu(decls[0].id, g_tipo_mcu);
            } else {
                std::string ids;
                for (const DeclMcu& m : decls) { if (!ids.empty()) ids += ", "; ids += m.id; }
                muere("la placa lleva " + std::to_string(decls.size()) + " MCUs (" + ids +
                      "), asi que --mcu no dice a cual cambiar de tipo.\n"
                      "Cambialo en su <mcu tipo=\"...\">");
            }
        }
        if (decls.empty()) {
            placa.pon_sin_mcu();
            comprueba_sin_mcu();
        }
        aplica_linea_de_ordenes(decls);
        // Cada chip se resuelve contra el catálogo, y de ahí sale su descriptor
        // completo: núcleo, memorias, encapsulado y qué periféricos lleva. Un
        // tipo que no está NO se sustituye por otro — se rechaza diciendo
        // cuáles hay, porque montar un F407 donde el usuario escribió otra cosa
        // sería la clase de mentira que este modelo no se permite.
        std::vector<const McuDesc*> caps_de(decls.size(), nullptr);
        for (size_t k = 0; k < decls.size(); ++k) {
            DeclMcu& m = decls[k];
            m.tipo = mayus(m.tipo);
            caps_de[k] = CatalogoMcu::busca(m.tipo);
            if (!caps_de[k])
                muere("mcu " + (m.id.empty() ? std::string("(el de --mcu)") : m.id) +
                      ": no se sabe construir un '" + m.tipo + "'.\n"
                      "Los tipos que este programa modela son:\n  " +
                      tipos_como_texto() + "\n"
                      "Un MCU de OTRA FAMILIA no es un parametro: es otro modelo, "
                      "con su arbol de reloj y sus perifericos.");
            m.enc = caps_de[k]->enc;
            // Y el encapsulado tambien al netlist, que es quien valida los pads
            // ANTES de que los MCU existan.
            if (m.id.empty()) placa.fija_encapsulado_implicito(m.enc);
            else              placa.fija_encapsulado(m.id, m.enc);
            // El WLCSP90 lleva su reparto de bolas sin contrastar, y eso se
            // dice en voz alta en vez de esconderse en un comentario.
            if (!caps_de[k]->enc->verificado)
                std::printf("  [aviso] %s: el reparto de pads del %s es una "
                            "reconstruccion a partir del recuento del datasheet "
                            "(%u E/S) y NO esta contrastado bola a bola\n",
                            caps_de[k]->nombre, caps_de[k]->enc->nombre,
                            caps_de[k]->enc->n_gpio);
        }

        // --- 2 bis. Conectores, acoples e hilos: qué nodos son el mismo ------
        // Antes de los MCUs por lo mismo que `une`: un pin de conector unido a
        // otro pad de otro chip hace que esos dos pads compartan nodo, y eso
        // se decide antes de atar un solo `sc_port`. Sin conectores ni hilos
        // no hace nada.
        {
            const std::vector<std::string> ea = placa.resuelve_alias();
            for (const std::string& q : ea) std::fprintf(stderr, "  [decl] %s\n", q.c_str());
            if (!ea.empty())
                muere(g_placa + ": " + std::to_string(ea.size()) +
                      " problemas con conectores e hilos; no se monta");
        }

        // --- 3. Los nodos COMPARTIDOS, antes de los MCUs --------------------
        // Si la placa no declara ninguno -que es lo normal- los cableados salen
        // vacíos y cada chip se construye exactamente igual que siempre.
        std::map<std::string, Cableado> cabs;
        const std::string ec = cableado_desde_netlist(placa, nodos, cabs);
        if (!ec.empty()) muere("  [decl] " + ec);

        // --- 4. Los MCUs, y sus nodos ---------------------------------------
        const Cableado sin_puentes;          // para el chip que no tiene ninguno
        for (const DeclMcu& d : decls) {
            McuMontado m;
            m.decl = d;
            const auto it = cabs.find(d.id);
            const Cableado& cab = (it == cabs.end()) ? sin_puentes : it->second;
            // Los rasgos de depuración son POR INSTANCIA, que es lo que permite
            // que un chip lleve el stub interno y el de al lado el de pines.
            DebugCaps caps = DBG_PINES;
            if (d.depuracion == "dap") {
                caps.attach = DebugAttach::Interno;
                caps.puerto = d.puerto_gdb;      // 0: reserva los pines, no escucha
            }
            const std::string nm = d.id.empty() ? std::string("dut") : d.id;
            const McuDesc* mc = caps_de[size_t(&d - &decls[0])];
            // AQUI es donde una cadena se convierte en un objeto. La factoria
            // despacha por FAMILIA -los once miembros del F405/407 son la misma
            // clase con distintos descriptores- y devuelve nullptr si esa
            // familia no esta registrada, sin montar otra cosa en su lugar.
            m.mcu = FabricaMcu::crea(*mc, nm.c_str(), caps, cab);
            if (!m.mcu)
                muere("mcu " + nm + ": el tipo '" + mc->nombre + "' es de la "
                      "familia '" + mc->familia + "', y no hay ningun modelo "
                      "registrado para ella.\n"
                      "Las familias que este programa sabe construir son: " +
                      familias_como_texto() + ".");
            // Y lo que el modelo sabe de si mismo y todavia no hace. Se dice
            // al montar, no al final: quien lee esto tiene que saberlo ANTES
            // de fiarse de lo que vea.
            m.ojo = m.mcu->limitaciones();
            for (const std::string& q : m.ojo)
                stm32::avisa_consola("  [ojo] %s: %s\n", nm.c_str(), q.c_str());
            // Los nodos, con el prefijo del chip. Y además con el nombre
            // desnudo cuando solo hay uno: es lo que hace que las placas
            // escritas hasta hoy sigan valiendo sin migrarlas.
            // Los stubs internos hacen lo que haría OpenOCD con este chip
            // (soc/herramientas.h): el de dentro del chip, aquí; el de pines,
            // al crearlo
            m.mcu->herramienta_interno(m.mcu->herramienta());
            m.mcu->registra_nodos(d.id, nodos);
            // En un <sistema> no: allí no hay nombres desnudos, todo es
            // `A/u0.PA5`, y el desnudo solo podría confundir.
            if (decls.size() == 1 && !d.id.empty() && !placa.es_sistema())
                m.mcu->registra_nodos(std::string(), nodos);
            // El stub de PINES se cuelga por fuera de PA14/PA13, como un
            // ST-LINK. El de DAP lo ha creado ya el propio núcleo.
            // Un chip con JTAG y sin SWD (un RISC-V: el ESP32-C3, E6): el stub
            // de pines es G2', el de RISC-V, con su sonda JTAG de bancada
            analog_net_if* jt[4] = {m.mcu->nodo_depuracion("tck"), m.mcu->nodo_depuracion("tms"),
                                    m.mcu->nodo_depuracion("tdi"), m.mcu->nodo_depuracion("tdo")};
            const bool solo_jtag = !m.mcu->nodo_swclk() && jt[0] && jt[1] && jt[2] && jt[3];
            if (d.depuracion == "pines" && d.puerto_gdb)
                m.stub_chip = m.mcu->stub_pines("gdb_" + (d.id.empty() ? std::string("dut") : d.id), d.puerto_gdb);
            if (m.stub_chip) {
                // el chip se ha colgado su propia sonda
            } else if (d.depuracion == "pines" && d.puerto_gdb && solo_jtag) {
                const std::string snm = "gdb_" + (d.id.empty() ? "dut" : d.id);
                m.sonda_jtag = new JtagSonda(JtagSonda::Pines{jt[0], jt[1], jt[2], jt[3], nullptr}, 10e6);
                m.dmi_jtag = new DmiPorJtag(*m.sonda_jtag);
                m.stub_rv = new GdbStubRv(snm.c_str(), *m.dmi_jtag, d.puerto_gdb, "gdb-pines");
                m.stub_rv->pon_programador(m.mcu->programador());
                m.stub_rv->pon_herramienta(m.mcu->herramienta());
                m.stub_rv->set_enabled(false);
            } else if (d.depuracion == "pines" && d.puerto_gdb) {
                const std::string snm = "gdb_" + (d.id.empty() ? "dut" : d.id);
                // SWCLK y SWDIO los dice el chip: PA14/PA13 en un STM32, las
                // patillas dedicadas en un MSP432P4 (T0).
                analog_net_if* swclk = m.mcu->nodo_swclk();
                analog_net_if* swdio = m.mcu->nodo_swdio();
                if (!swclk || !swdio)
                    muere("mcu " + nm + ": este chip no saca SWCLK/SWDIO, y "
                          "depuracion=\"pines\" no tiene de donde colgarse");
                m.stub = new GdbStub(snm.c_str(), *swclk, *swdio,
                                     d.puerto_gdb, 2e6);
                // Y la secuencia de Flash de ESE chip (nullptr: la del F407).
                m.stub->pon_programador(m.mcu->programador());
                m.stub->pon_herramienta(m.mcu->herramienta());
                m.stub->set_enabled(false);      // se abre al arrancar, no aquí
            }
            // --ezfet-imagenes: la eZ-FET de la LaunchPad, un F5528 con el
            // firmware de TI, cableada por SBW al primer MSP430 de la placa (M11).
            // Aquí, al montar: es un módulo más
            if (!g_ezfet_dir.empty() && !g_ezfet) {
                analog_net_if* tck = m.mcu->nodo_depuracion("sbwtck");
                analog_net_if* tdio = m.mcu->nodo_depuracion("sbwtdio");
                if (tck && tdio) {
                    g_ezfet = new stm32::EzFet("ezfet", *tck, *tdio, g_ezfet_dir, g_ezfet_pty);
                    if (!g_ezfet->error().empty()) muere("--ezfet-imagenes: " + g_ezfet->error());
                    std::printf("ezfet de %s: %s\n", d.id.empty() ? "(el mcu)" : d.id.c_str(),
                                g_ezfet->describir().c_str());
                    std::printf("  para libmsp430 (la de herramientas/libmsp430): MSP430_PUERTO_CDC=%s\n",
                                g_ezfet_pty.c_str());
                }
            }
            // La sonda de OpenOCD se cuelga de los mismos pines, y su SRST es
            // el NRST del chip, como en una sonda de verdad (T5 del MSP432)
            // Con una pieza Xds110 en la placa del chip, la sonda es la suya:
            // se le dice aqui, antes de construirla, y va por J101
            if ((d.depuracion == "openocd" || d.depuracion == "cmsis-dap") && d.puerto_gdb) {
                m.xds = busca_xds110(d);
                if (Instancia* i = m.xds.empty() ? nullptr : placa.busca(m.xds)) {
                    i->params["sonda"] = d.depuracion;
                    i->params["puerto"] = std::to_string(d.puerto_gdb);
                }
            }
            if ((d.depuracion == "openocd" || d.depuracion == "cmsis-dap") && d.puerto_gdb &&
                m.xds.empty()) {
                const std::string snm = "ocd_" + (d.id.empty() ? "dut" : d.id);
                analog_net_if* swclk = m.mcu->nodo_swclk();
                analog_net_if* swdio = m.mcu->nodo_swdio();
                mcu_if* chip_j = m.mcu;
                if (solo_jtag) {
                    // JTAG (E6): la sonda en TCK, TMS, TDI y TDO; su SRST,
                    // el reset del chip
                    if (d.depuracion == "openocd")
                        m.ocd = new SondaOpenOcd(snm.c_str(), SondaOpenOcd::PinesJtag{jt[0], jt[1], jt[2], jt[3], nullptr},
                                                 d.puerto_gdb, [chip_j](bool v) { chip_j->reset_pin(v); });
                    else
                        m.ocd = new SondaCmsisDap(snm.c_str(), SondaCmsisDap::PinesJtag{jt[0], jt[1], jt[2], jt[3], nullptr},
                                                  d.puerto_gdb, [chip_j](bool v) { chip_j->reset_pin(v); });
                } else {
                    if (!swclk || !swdio)
                        muere("mcu " + nm + ": este chip no saca SWCLK/SWDIO, y "
                              "depuracion=\"" + d.depuracion + "\" no tiene de donde colgarse");
                    mcu_if* chip = m.mcu;
                    if (d.depuracion == "openocd")
                        m.ocd = new SondaOpenOcd(snm.c_str(), *swclk, *swdio, d.puerto_gdb,
                                                 [chip](bool v) { chip->reset_pin(v); });
                    else
                        m.ocd = new SondaCmsisDap(snm.c_str(), *swclk, *swdio, d.puerto_gdb,
                                                  [chip](bool v) { chip->reset_pin(v); });
                }
            }
            if (d.puerto_gdb) hay_stub = true;
            // Los cuatro drivers de alimentacion los registra el adaptador en
            // su constructor: son suyos, no de aqui.
            mcus.push_back(m);
        }

        // --- 5. Validar la declaración --------------------------------------
        for (const std::string& q : placa.valida(nodos)) {
            std::fprintf(stderr, "  [decl] %s\n", q.c_str());
            ++n_avisos;
        }
        if (n_avisos)
            muere(g_placa + ": " + std::to_string(n_avisos) +
                  " problemas de declaracion; no se monta");

        // --- 5 bis. Los puentes serie: a donde da cada uno -------------------
        // Tambien es declaracion, y va aqui por lo mismo que el resto: avisa
        // antes de construir nada. Un puerto repetido o cogido por un GDB no
        // falla al montar sino al abrir, en marcha, y ese mensaje sale donde
        // nadie mira.
        resuelve_puentes_serie();
        aplica_swo();

        // --- 6 y 7. Construir las piezas y validar lo eléctrico -------------
        placa.construye(nodos);
        for (McuMontado& m : mcus) {
            if (!m.xds.empty())
                if (Xds110* x = placa.como<Xds110>(m.xds)) m.ocd = x->sonda();
            // Si la placa del chip lleva un XDS110 con su LDO, el 3V3 es suyo:
            // llega al chip por el puente de J101, o no llega
            const std::string xi = busca_xds110(m.decl);
            if (const Xds110* x = xi.empty() ? nullptr : placa.como<Xds110>(xi))
                if (x->tiene_ldo()) m.mcu->alimentacion_externa(true);
        }
        resuelve_memorias();
        for (const std::string& q : placa.valida_electrica(nodos)) {
            stm32::avisa_consola("  [elec] %s\n", q.c_str());
            avisos_placa.push_back(q);
            ++n_avisos;
        }
        // Lo de mcu-sim-build que nombra algo que la placa no tiene: se monta
        // igual, y lo arregla mcu-sim-build al abrirla (B7, lee_build)
        for (const std::string& q : placa.avisos_build()) {
            stm32::avisa_consola("  [build] %s\n", q.c_str());
            avisos_placa.push_back(q);
            ++n_avisos;
        }
        // Un conflicto eléctrico NO detiene la simulación: puede ser una
        // decisión deliberada -un pin compartido entre dos montajes- y el que
        // manda es quien escribe la placa. Pero se dice, y se dice antes.
        if (placa.es_sistema()) {
            std::string l;
            for (const PlacaDeSistema& p : placa.placas())
                l += (l.empty() ? "" : ", ") + p.id + " (" + p.nombre + ")";
            std::printf("sistema '%s': %u placas: %s\n", g_nombre.c_str(),
                        unsigned(placa.placas().size()), l.c_str());
            for (const Netlist::Acople& a : placa.acoples())
                std::printf("  [acopla] %s%s%s%s\n", a.texto().c_str(),
                            a.espejo ? ", en espejo"
                                     : (a.conectores.size() > 2 ? ", en pila" : ""),
                            a.giro ? ", girado 180" : "",
                            a.primer_pin.empty() ? ""
                                : (", desde el pin " + a.primer_pin).c_str());
        }
        // En un sistema, el nombre ya se ha dicho arriba: aquí van los totales
        const std::string cab = placa.es_sistema() ? std::string("  en total")
                                                   : "placa '" + g_nombre + "'";
        if (mcus.empty())
            std::printf("%s: SIN MCU, %u componentes, %u nodos, %u avisos\n",
                        cab.c_str(), unsigned(placa.instancias().size()),
                        nodos.n_nodos(), n_avisos);
        else
            std::printf("%s: %u MCU(s), %u componentes, %u nodos, %u avisos\n",
                        cab.c_str(), unsigned(mcus.size()),
                        unsigned(placa.instancias().size()), nodos.n_nodos(), n_avisos);
        if (g_netlist) {
            const std::vector<std::string> v = placa.volcado(nodos);
            std::printf("netlist: %u nodos con dos o mas miembros\n", unsigned(v.size()));
            for (const std::string& l : v) std::printf("  [red] %s\n", l.c_str());
        }
        // La revision de la PCB de las placas que la dicen: decide que
        // componentes se han montado (los sensores de la STM32F3DISCOVERY)
        for (const auto& r : placa.revisiones())
            std::printf("  revision%s%s: %s\n", r.first.empty() ? "" : " de ",
                        r.first.c_str(), r.second.c_str());
        lee_dibujos();
        prepara_sondas();
        // Sin MCU, sin ventana y sin --valida, simular es ver pasar el tiempo
        // sin que nada lo mueva: se dice, por si era un <mcu> olvidado que el
        // nombre de los nodos no ha delatado.
        if (mcus.empty() && !g_gui_pedida && !g_solo_valida)
            std::printf("  [aviso] sin MCU y sin --gui, nadie toca las piezas: esto "
                        "solo tiene sentido con --gui o con --valida\n");
        // Las sondas XDS110 de la placa: lo que hacen, y su canal de la traza
        for (const Instancia& i : placa.instancias()) {
            if (i.tipo != "Xds110") continue;
            const Xds110* x = placa.como<Xds110>(i.id);
            if (!x) continue;
            if (!x->swo_ok()) muere("  [xds110] " + i.id + ": " + x->error_swo());
            if (x->swo_por_red()) hay_puente_red = true;
            std::printf("  sonda %s: %s\n", i.id.c_str(), x->describir().c_str());
        }
        for (const serie::Pieza& p : puentes) {
            const PuenteSerie* ps = placa.como<PuenteSerie>(p.id);
            if (!ps) continue;
            // Un puente que no escucha no es un puente: el alumno abriria su
            // terminal contra un puerto que es de otro. Se para aqui.
            if (!ps->canal_ok()) muere("  [serie] " + p.id + ": " + ps->error_canal());
            if (ps->por_red()) hay_puente_red = true;
            std::printf("  serie %s: %s\n", p.id.c_str(), ps->describir().c_str());
        }
        // Con los ms dichos la simulacion acaba igual (abajo), y el ritmo del
        // terminal da lo mismo: el aviso es para quien se queda mirando
        if (hay_puente_red && g_tiempo_real <= 0.0 && !g_solo_valida && !g_ms_dado) {
            avisos_placa.push_back(
                "hay un puente serie por TCP y no se ha pedido --tiempo-real: el "
                "terminal vera el ritmo de la simulacion, no el de la placa");
            stm32::avisa_consola(
                "  [serie] AVISO: hay un puente serie por TCP y no se ha pedido\n"
                "          --tiempo-real. El terminal vera el ritmo de la\n"
                "          simulacion, no el de la placa: un printf por segundo\n"
                "          puede llegar cien veces por segundo, y el procesador\n"
                "          va a tope. Con --tiempo-real va como en la placa.\n");
        }
        for (const McuMontado& m : mcus) {
            if (!m.decl.puerto_gdb && m.decl.firmware.empty() && m.decl.id.empty())
                continue;                    // el caso de siempre: no dice nada
            std::string linea = "  mcu ";
            linea += m.decl.id.empty() ? "(unico)" : m.decl.id;
            linea += ": ";
            linea += m.decl.firmware.empty() ? "sin firmware" : m.decl.firmware;
            if (m.decl.puerto_gdb) {
                const std::string por = m.xds.empty() ? std::string()
                                                      : " por " + m.xds + " (J101)";
                if (m.decl.depuracion == "openocd")
                    linea += ", sonda remote_bitbang para OpenOCD en el puerto " +
                             std::to_string(m.decl.puerto_gdb) + por;
                else if (m.decl.depuracion == "cmsis-dap")
                    linea += ", sonda CMSIS-DAP por TCP en el puerto " +
                             std::to_string(m.decl.puerto_gdb) + por;
                else {
                    linea += ", gdb por " + m.decl.depuracion + " en el puerto " +
                             std::to_string(m.decl.puerto_gdb);
                    if (const herramienta_if* h = m.mcu->herramienta())
                        linea += std::string(" (hace lo que ") + h->nombre() + ")";
                }
            }
            std::printf("%s\n", linea.c_str());
        }
        // El modelo no adelanta al reloj de pared mientras haya un depurador
        // conectado (common/congela.h); y con --stopped-core-stops-sim, el
        // tiempo simulado se detiene mientras un nucleo este parado
        congela::estado().ritmo_real = true;
        congela::estado().senal = &g_senal;
        if (g_congela) {
            congela::estado().habilitado = true;
            congela::ronda();
            congela::inicio();
            congelador_ = new congela::Congelador("congelador");
            for (McuMontado& m : mcus)
                for (congela::Nucleo& n : m.mcu->nucleos()) congelador_->nucleos.push_back(n);
            std::printf("  --stopped-core-stops-sim: %zu nucleo(s); con uno parado por la depuracion, "
                        "el tiempo simulado de toda la placa se detiene\n", congelador_->nucleos.size());
            if (congelador_->nucleos.empty())
                stm32::avisa_consola("  AVISO: --stopped-core-stops-sim: ningun MCU de la placa dice sus nucleos\n");
        }
        SC_THREAD(run);
    }
    congela::Congelador* congelador_ = nullptr;

    // -----------------------------------------------------------------------
    // Las memorias no volatiles con `contenido` (common/memoria_nv.h): el del
    // XML -el del <sistema> ya ha pisado el de la placa al leerlo- y, encima,
    // `--contenido ID=FICHERO`. Un id que no es de nadie, o de algo sin
    // memoria no volatil, es un error que dice cuales hay.
    // -----------------------------------------------------------------------
    void resuelve_memorias() {
        std::string hay;
        for (const McuMontado& m : mcus)
            if (m.mcu->memoria_nv())
                hay += (hay.empty() ? "" : ", ") + (m.decl.id.empty() ? std::string("u0") : m.decl.id);
        for (const Instancia& i : placa.instancias())
            if (es_memoria_nv(i.tipo)) hay += (hay.empty() ? "" : ", ") + i.id;
        std::set<std::string> dichos;
        for (const auto& c : g_contenidos) {
            if (!dichos.insert(c.first).second)
                muere("--contenido " + c.first + ": se dice dos veces");
            bool ok = false;
            for (McuMontado& m : mcus)
                if (m.decl.id == c.first || (m.decl.id.empty() && c.first == "u0")) {
                    m.decl.contenido = c.second;
                    ok = true;
                }
            if (!ok)
                if (Instancia* i = placa.busca(c.first))
                    if (es_memoria_nv(i->tipo)) { i->params["contenido"] = c.second; ok = true; }
            if (!ok)
                muere("--contenido " + c.first + ": no hay ningun MCU ni pieza con memoria no "
                      "volatil con ese id. Las que hay: " + (hay.empty() ? std::string("ninguna") : hay));
        }
        for (McuMontado& m : mcus) {
            if (m.decl.contenido.empty()) continue;
            const std::string id = m.decl.id.empty() ? std::string("(el mcu)") : m.decl.id;
            memoria_nv_if* nv = m.mcu->memoria_nv();
            if (!nv) muere("contenido de " + id + ": el " + m.mcu->desc().nombre +
                           " no tiene memoria no volatil que guardar");
            MemoriaMontada mm;
            mm.id = id; mm.ruta = m.decl.contenido; mm.nv = nv; mm.mcu = m.mcu;
            memorias.push_back(mm);
        }
        for (const Instancia& i : placa.instancias()) {
            const auto c = i.params.find("contenido");
            if (c == i.params.end() || c->second.empty()) continue;
            ExtPartBase* p = placa.pieza(i.id);
            memoria_nv_if* nv = p ? p->memoria_nv() : nullptr;
            if (!nv) muere("contenido de " + i.id + ": un " + i.tipo + " no tiene memoria no volatil");
            MemoriaMontada mm;
            mm.id = i.id; mm.ruta = c->second; mm.nv = nv;
            memorias.push_back(mm);
        }
        for (const MemoriaMontada& mm : memorias)
            std::printf("  contenido de %s (%s): %s%s\n", mm.id.c_str(), mm.nv->describe_nv().c_str(),
                        mm.ruta.c_str(), existe_fichero(mm.ruta) ? "" : ", que aun no existe: se "
                        "creara al acabar");
        // Ctrl-C o SIGTERM acaban la simulacion en orden, para guardarlas (y
        // para cerrar bien el fichero de ondas)
        if ((!memorias.empty() || grabador.abierto()) && !g_solo_valida) {
            std::signal(SIGINT, al_recibir_senal);
#ifdef SIGTERM
            std::signal(SIGTERM, al_recibir_senal);
#endif
            SC_THREAD(vigila_senal);
        }
    }
    // -----------------------------------------------------------------------
    // Las sondas (--sonda) y su fichero de ondas (--vcd): se resuelven contra
    // los nodos y las piezas ya montados, se dicen, y con --vcd se enganchan
    // y se abre el fichero. Con --valida solo se comprueban
    // -----------------------------------------------------------------------
    void prepara_sondas() {
        // Las de la placa (fase G, <analizador>): se comprueban siempre -una
        // que no existe es un error de la placa, como cualquier otro- y son
        // las de --vcd si no se pide ninguna --sonda
        const std::vector<std::string> de_placa = placa.analizador().sondas();
        for (const std::string& q : de_placa) {
            stm32::DefSonda d;
            const std::string e = stm32::resuelve_sonda(q, nodos, placa, d, "<sonda ref>");
            if (!e.empty()) muere("<analizador> de la placa: " + e);
        }
        const bool de_la_placa = g_sondas.empty() && !de_placa.empty();
        if (g_sondas.empty() && de_placa.empty()) {
            if (!g_vcd.empty() && !g_solo_valida)
                muere("--vcd " + g_vcd + ": sin ninguna --sonda no hay nada que grabar. Se piden "
                      "como --sonda PA5 (un nodo) o --sonda LD1.encendido (lo que deja ver una pieza), "
                      "o en la placa, con <analizador><sonda ref=\"PA5\"/></analizador>");
            return;
        }
        // Las de la placa sin --vcd: para la ventana; aquí no se graban
        if (de_la_placa && g_vcd.empty() && !g_solo_valida) return;
        grabador.periodo(g_sonda_periodo_ns);
        for (const std::string& q : de_la_placa ? de_placa : g_sondas) {
            const std::string e = grabador.anade(q, nodos, placa);
            if (!e.empty()) muere(e);
        }
        for (const stm32::Grabador::Sonda& so : grabador.sondas())
            std::printf("  [sonda%s] %s\n", de_la_placa ? " de la placa" : "", grabador.describe(so).c_str());
        if (g_solo_valida) return;
        if (g_vcd.empty())
            muere("--sonda sin --vcd: las sondas se graban en un fichero de ondas, como en "
                  "--vcd ondas.vcd");
        const std::string e = grabador.abre(g_vcd, g_nombre);
        if (!e.empty()) muere(e);
        std::printf("  ondas: %u sondas a %s\n", unsigned(grabador.sondas().size()), g_vcd.c_str());
        std::fflush(stdout);
    }
    void cierra_ondas() {
        if (!grabador.abierto()) return;
        const std::string r = grabador.ruta();
        grabador.cierra();
        std::printf("ondas: %llu cambios en %s\n", grabador.cambios(), r.c_str());
        std::fflush(stdout);
    }
    // Un milisegundo simulado tras otro, mirando si ha llegado una senal
    void vigila_senal() {
        for (;;) {
            wait(1, SC_MS);
            if (g_senal) {
                std::printf("\nsenal %d: la simulacion acaba en t = %.3f ms\n", int(g_senal),
                            sc_time_stamp().to_seconds() * 1e3);
                std::fflush(stdout);
                sc_stop();
                return;
            }
        }
    }
    // Cargar, antes del firmware. Devuelve los chips cuyo contenido traia algo:
    // esos, sin firmware, arrancan lo que haya, y no se aparcan
    std::set<mcu_if*> carga_memorias() {
        std::set<mcu_if*> con;
        for (MemoriaMontada& mm : memorias) {
            bool existia = false;
            mm.nv->antes_de_cargar_nv();          // las referencias, ya montado
            const std::string e = carga_contenido(*mm.nv, mm.ruta, mm.bytes, existia);
            if (!e.empty()) muere("contenido de " + mm.id + ": " + e);
            mm.cargada = true;
            if (existia)
                std::printf("contenido de %s: %zu bytes de %s\n", mm.id.c_str(), mm.bytes, mm.ruta.c_str());
            else
                std::printf("contenido de %s: %s no existe; arranca como siempre\n", mm.id.c_str(),
                            mm.ruta.c_str());
            // Lo que el chip hace con lo cargado: el fichero llega con NRST
            // abajo, despues del reset de alimentacion que lo habria leido
            std::string e2;
            for (const std::string& a : mm.nv->tras_cargar_nv(e2))
                std::printf("  contenido de %s: %s\n", mm.id.c_str(), a.c_str());
            if (!e2.empty()) muere("contenido de " + mm.id + ": " + e2);
            if (mm.mcu && mm.bytes) con.insert(mm.mcu);
        }
        return con;
    }
    // `--restore-otp[=ID]`: tras cargar, la OTP de esos STM32F4 -sin ID, de
    // todos los que tienen `contenido`- a la de fabrica. Sin contenido no
    // tiene sentido -la OTP arranca de fabrica-: con ID es un error, y sin ID,
    // si no hay ninguno
    void restablece_otp() {
        if (!g_restore_otp_todos && g_restore_otp.empty()) return;
        auto contenido_de = [&](mcu_if* m) -> MemoriaMontada* {
            for (MemoriaMontada& mm : memorias)
                if (mm.mcu == m && mm.cargada) return &mm;
            return nullptr;
        };
        for (const std::string& id : g_restore_otp) {
            McuMontado* e = nullptr;
            for (McuMontado& m : mcus)
                if (m.decl.id == id || (m.decl.id.empty() && id == "u0")) e = &m;
            if (!e || !e->mcu->memoria_nv() || !e->mcu->memoria_nv()->tiene_otp())
                muere("--restore-otp=" + id + ": no hay ningun STM32F4 con ese id (la OTP es "
                      "de los STM32F4)");
            if (!contenido_de(e->mcu))
                muere("--restore-otp=" + id + ": ese chip no tiene contenido, y sin el su OTP "
                      "ya arranca de fabrica");
        }
        unsigned n = 0;
        for (McuMontado& m : mcus) {
            memoria_nv_if* nv = m.mcu->memoria_nv();
            if (!nv || !nv->tiene_otp() || !contenido_de(m.mcu)) continue;
            const std::string id = m.decl.id.empty() ? std::string("u0") : m.decl.id;
            if (!g_restore_otp_todos &&
                std::find(g_restore_otp.begin(), g_restore_otp.end(), id) == g_restore_otp.end())
                continue;
            ++n;
            const std::string q = nv->restablece_otp();
            std::printf("--restore-otp en %s: %s\n", id.c_str(),
                        q.empty() ? "la OTP ya estaba de fabrica" : q.c_str());
        }
        if (n == 0) muere("--restore-otp: ningun STM32F4 de la placa tiene contenido (la OTP "
                          "arranca de fabrica sin el)");
    }
    // `--restore-rdp[=ID]`: tras cargar, el RDP de esos chips -sin ID, de
    // todos los que lo tienen- a su valor de fabrica. Con ID, uno que no lo
    // tiene es un error
    void restablece_rdp() {
        if (!g_restore_rdp_todos && g_restore_rdp.empty()) return;
        for (const std::string& id : g_restore_rdp) {
            bool ok = false;
            for (McuMontado& m : mcus)
                if (m.decl.id == id || (m.decl.id.empty() && id == "u0"))
                    ok = m.mcu->memoria_nv() && m.mcu->memoria_nv()->tiene_rdp();
            if (!ok) muere("--restore-rdp=" + id + ": no hay ningun STM32 con ese id (RDP es de los "
                           "STM32F4 y F3)");
        }
        unsigned n = 0;
        for (McuMontado& m : mcus) {
            memoria_nv_if* nv = m.mcu->memoria_nv();
            if (!nv || !nv->tiene_rdp()) continue;
            const std::string id = m.decl.id.empty() ? std::string("u0") : m.decl.id;
            if (!g_restore_rdp_todos &&
                std::find(g_restore_rdp.begin(), g_restore_rdp.end(), id) == g_restore_rdp.end())
                continue;
            ++n;
            const std::string q = nv->restablece_rdp();
            std::printf("--restore-rdp en %s: %s\n", id.c_str(),
                        q.empty() ? "RDP ya estaba en el de fabrica" : q.c_str());
        }
        if (n == 0) muere("--restore-rdp: ninguno de los MCUs de la placa tiene RDP (es de los "
                          "STM32F4 y F3)");
    }
    // Guardar, al acabar: lo llama sc_main tras sc_start(), sea cual sea el
    // final -los ms, Parar en la ventana, la ventana que se va, una senal-
    void guarda_memorias() {
        for (MemoriaMontada& mm : memorias) {
            if (!mm.cargada) continue;       // --valida, o no se llego a arrancar
            size_t n = 0;
            const std::string e = guarda_contenido(*mm.nv, mm.ruta, n);
            if (!e.empty()) std::fprintf(stderr, "contenido de %s: %s\n", mm.id.c_str(), e.c_str());
            else std::printf("contenido de %s: %zu bytes a %s\n", mm.id.c_str(), n, mm.ruta.c_str());
        }
        std::fflush(stdout);
    }

    ~Sim() {
        placa.libera();                      // las piezas, antes que los nodos
        // El chip lo borra su ADAPTADOR, que es quien lo creo. Se borra por la
        // interfaz, y el destructor virtual hace el resto.
        for (McuMontado& m : mcus) { delete m.stub; delete m.mcu; }
    }

    // -----------------------------------------------------------------------
    // Los puentes serie de la placa, con `--serie` encima.
    //
    // Los puertos que ya tienen dueño son los de los stubs de GDB -uno por MCU
    // que lo pida- y el de la GUI si es esta maquina: `mcu-sim` es CLIENTE de
    // la GUI, pero la GUI escucha en ese puerto aqui mismo, y un puente que se
    // pusiera encima no podria abrirlo.
    // -----------------------------------------------------------------------
    std::vector<serie::Pieza> puentes;

    // EL DIBUJO DE CADA PLACA. Aquí no se interpreta: se busca, se mira por
    // encima -que exista, que parezca un SVG, que no sea enorme- y se guarda
    // para mandarlo. Lo que falla es un AVISO: una placa sin dibujo funciona
    // igual, y la ventana dibuja una genérica. Que no esté el que se llama
    // como la placa no es ni un aviso: es lo normal.
    void lee_dibujos() {
        const bool sis = placa.es_sistema();
        auto aviso = [&](const std::string& t) {
            stm32::avisa_consola("  [dibujo] %s\n", t.c_str());
            avisos_placa.push_back(t);
        };
        auto base = [](const std::string& r) {
            const size_t b = r.find_last_of("/\\");
            return b == std::string::npos ? r : r.substr(b + 1);
        };
        // Las variantes de las piezas de una placa -el puente de un Jumper, el
        // color y el aspa de un Servo-,
        // por su id en ella: lo que su dibujo tiene que enseñar
        auto variantes = [&](const std::string& id) {
            std::map<std::string, std::string> v;
            for (const Instancia& i : placa.instancias()) {
                for (const auto& x : Netlist::variantes(i)) {
                    if (!sis) v[i.id + x.first] = x.second;
                    else if (placa.placa_de(i.id) == id)
                        v[i.id.substr(id.size() + 1) + x.first] = x.second;
                }
            }
            return v;
        };
        // Y sus rótulos: lo que dice el dibujo de cada puente serie, con el
        // destino que ha quedado -el del XML, o el de --serie-
        auto rotulos = [&](const std::string& id) {
            std::map<std::string, std::string> r;
            for (const Instancia& i : placa.instancias()) {
                if (i.tipo != "PuenteSerie") continue;
                std::string local = i.id;
                if (sis) {
                    if (placa.placa_de(i.id) != id) continue;
                    local = i.id.substr(id.size() + 1);
                }
                const auto h = i.params.find("host");
                const serie::Destino d = h == i.params.end() ? serie::por_omision()
                                                             : serie::parsea(h->second);
                r[local + "#destino"] = serie::describe(d);
                r[local + "#host"] = serie::como_texto(d);
            }
            return r;
        };
        auto mira = [&](const std::string& id, const Ilustracion& il) {
            const std::string quien = sis ? "dibujo " + id : std::string("dibujo");
            if (il.ruta.empty()) {
                if (sis) std::printf("  %s: ninguno\n", quien.c_str());
                return;
            }
            // El mismo fichero con las mismas variantes es el mismo dibujo; con
            // otras -dos adaptadores con el jumper distinto- es otro
            const std::map<std::string, std::string> var = variantes(id), rot = rotulos(id);
            for (DibujoLeido& d : dibujos)
                if (d.ruta == il.ruta && d.variantes == var && d.rotulos == rot &&
                    d.giro == il.giro) {
                    std::printf("  %s: %s, el mismo que %s\n", quien.c_str(),
                                base(il.ruta).c_str(), d.placas[0].c_str());
                    d.placas.push_back(id);
                    return;
                }
            std::ifstream f(il.ruta, std::ios::binary);
            if (!f) {
                if (!il.declarada.empty())
                    aviso((sis ? "placa " + id + ": " : std::string()) +
                          "no se encuentra su dibujo " + il.ruta);
                else if (sis)
                    std::printf("  %s: ninguno\n", quien.c_str());
                return;
            }
            std::string svg((std::istreambuf_iterator<char>(f)), std::istreambuf_iterator<char>());
            if (svg.size() > DIBUJO_MAX) {
                aviso((sis ? "placa " + id + ": " : std::string()) + "el dibujo " + il.ruta +
                      " pesa " + std::to_string(svg.size() / 1024) + " kB, y el maximo es " +
                      std::to_string(DIBUJO_MAX / 1024) + ": no se manda");
                return;
            }
            size_t k = 0;
            if (svg.compare(0, 3, "\xEF\xBB\xBF") == 0) k = 3;      // la marca UTF-8
            while (k < svg.size() && (svg[k] == ' ' || svg[k] == '\t' || svg[k] == '\r' ||
                                      svg[k] == '\n'))
                ++k;
            const std::string ini = svg.substr(k, 9);
            if (ini.compare(0, 4, "<svg") != 0 && ini.compare(0, 5, "<?xml") != 0 &&
                ini.compare(0, 4, "<!--") != 0 && ini.compare(0, 9, "<!DOCTYPE") != 0) {
                aviso((sis ? "placa " + id + ": " : std::string()) + il.ruta +
                      " no parece un SVG (no empieza por <svg ni por <?xml): no se manda");
                return;
            }
            std::string con;
            for (const auto& kv : var) con += ", " + kv.first + " " + kv.second;
            if (il.giro) con += ", girado " + std::to_string(il.giro);
            std::printf("  %s: %s (%u kB%s)\n", quien.c_str(), base(il.ruta).c_str(),
                        unsigned((svg.size() + 1023) / 1024), con.c_str());
            svg = pon_rotulos(quita_variantes(svg, var), rot);
            if (il.giro) {
                std::string e;
                svg = gira_svg(svg, il.giro, &e);
                if (!e.empty())
                    aviso((sis ? "placa " + id + ": " : std::string()) + "el dibujo " +
                          il.ruta + " no se puede girar (" + e + "): se manda como esta");
            }
            dibujos.push_back({{id}, il.ruta, std::move(svg), var, rot, il.giro});
        };
        if (sis)
            for (const PlacaDeSistema& p : placa.placas()) mira(p.id, p.ilustracion);
        else
            mira(std::string(), placa.ilustracion());
        // La disposición para la ventana (plan §38 de mcu-sim-gui), si la hay:
        // aquí no se usa, pero se dice que se ha leído
        {
            auto num = [](double v) {
                char b[32];
                std::snprintf(b, sizeof b, "%g", v);
                return std::string(b);
            };
            std::vector<std::string> l;
            if (placa.lienzo().fijo)
                l.push_back("lienzo " + num(placa.lienzo().ancho) + " x " +
                            num(placa.lienzo().alto) + " mm");
            auto una = [&](const std::string& id, const Ilustracion& il) {
                std::string t;
                if (il.colocada) t += " en (" + num(il.x_mm) + ", " + num(il.y_mm) + ") mm";
                if (il.escala != 1.0) t += " al " + num(il.escala * 100) + " %";
                if (!t.empty()) l.push_back((id.empty() ? std::string("la placa") : id) + t);
            };
            if (sis)
                for (const PlacaDeSistema& p : placa.placas()) una(p.id, p.ilustracion);
            else
                una(std::string(), placa.ilustracion());
            if (!placa.rutas().empty())
                l.push_back(std::to_string(placa.rutas().size()) + " linea(s) en tramos rectos");
            if (!l.empty()) {
                std::string t;
                for (const std::string& x : l) t += (t.empty() ? "" : "; ") + x;
                std::printf("  ventana: %s\n", t.c_str());
            }
        }
    }

    // `--swo DESTINO` y `--swo-bitrate`: la traza de LA sonda Xds110 de la
    // placa, sin tocar el XML. Con ninguna, o con dos, no se sabe cual
    void aplica_swo() {
        if (g_swo.empty() && g_swo_bitrate <= 0) return;
        std::vector<Instancia*> x;
        for (const Instancia& i : placa.instancias())
            if (i.tipo == "Xds110") x.push_back(placa.busca(i.id));
        if (x.empty()) muere("--swo: la placa no lleva ninguna sonda Xds110 (la de las LaunchPad MSP432)");
        if (x.size() > 1) muere("--swo: la placa lleva " + std::to_string(x.size()) +
                                " sondas Xds110; ponlo en el swo= de la que sea");
        if (!g_swo.empty()) {
            const serie::Destino d = serie::parsea(g_swo);
            if (!d.valido) muere("--swo " + g_swo + ": " + d.error);
            x[0]->params["swo"] = g_swo;
        }
        if (g_swo_bitrate > 0) {
            char b[32];
            std::snprintf(b, sizeof b, "%.0f", g_swo_bitrate);
            x[0]->params["swo_bitrate"] = b;
        }
    }

    // La pieza Xds110 de la placa de un chip: en una placa suelta, la que
    // haya; en un sistema, la de la misma placa (`L/XDS` para `L/u0`)
    std::string busca_xds110(const DeclMcu& d) {
        const size_t b = d.id.find('/');
        const std::string pl = b == std::string::npos ? std::string() : d.id.substr(0, b);
        std::string hallada;
        for (const Instancia& i : placa.instancias()) {
            if (i.tipo != "Xds110") continue;
            if (placa.es_sistema() && placa.placa_de(i.id) != pl) continue;
            if (!hallada.empty())
                muere("mcu " + d.id + ": su placa lleva dos sondas Xds110 (" + hallada + " y " +
                      i.id + "), y --" + d.depuracion + " no sabe cual usar");
            hallada = i.id;
        }
        return hallada;
    }

    void resuelve_puentes_serie() {
        std::vector<serie::Pieza> decl;
        for (const Instancia& i : placa.instancias()) {
            if (i.tipo != "PuenteSerie") continue;
            const auto h = i.params.find("host");
            decl.push_back({ i.id, h == i.params.end() ? serie::por_omision()
                                                       : serie::parsea(h->second) });
        }
        std::vector<serie::Ocupado> ocupados;
        for (const McuMontado& m : mcus)
            if (m.decl.puerto_gdb)
                ocupados.push_back({ m.decl.puerto_gdb,
                                     m.decl.id.empty() ? std::string("el GDB")
                                                       : "el GDB de " + m.decl.id });
        if (g_gui_pedida && gui::es_bucle_local(g_gui.host))
            ocupados.push_back({ g_gui.puerto, "mcu-sim-gui" });

        const serie::Resultado r = serie::resuelve(decl, g_serie, ocupados);
        std::vector<std::string> err = r.errores;
        // Lo que manda la linea de ordenes se ESCRIBE en la instancia, para que
        // la validacion y el creador vean lo mismo que se ha decidido aqui.
        if (err.empty())
            for (const serie::Pieza& p : r.piezas)
                if (Instancia* i = placa.busca(p.id))
                    i->params["host"] = serie::como_texto(p.destino);
        // Y el resto de atributos de cada puente: baudios, formato, flujo,
        // guion y los terminales. Tambien antes de construir.
        for (const Instancia& i : placa.instancias())
            if (i.tipo == "PuenteSerie")
                for (const std::string& q : valida_puente_serie(i)) err.push_back(q);
        for (const std::string& q : err)
            std::fprintf(stderr, "  [serie] %s\n", q.c_str());
        if (!err.empty())
            muere(g_placa + ": " + std::to_string(err.size()) +
                  " problemas con los puentes serie; no se monta");
        for (const std::string& q : r.notas) std::printf("  [serie] %s\n", q.c_str());
        puentes = r.piezas;
    }

    // -----------------------------------------------------------------------
    // La línea de órdenes sobre la lista declarada.
    //
    //   con 0 o 1 MCU   los argumentos globales siguen sirviendo y MANDAN sobre
    //                   el XML: el fichero es la configuración y el argumento
    //                   es la intención inmediata. Así se puede depurar la
    //                   placa de otro sin editarla;
    //   con 2 o más     un argumento global ya no designa a nadie. Se rechaza
    //                   nombrando los MCUs, en vez de elegir uno por su cuenta.
    // -----------------------------------------------------------------------
    // -----------------------------------------------------------------------
    // UNA PLACA SIN MCU. Es legitima -un pulsador, una fuente y un LED; validar
    // una placa antes de tener firmware; probar la ventana sin chip-, pero
    // tambien es lo que sale de olvidarse el <mcu>, y entonces `<nodo id=PD12>`
    // seria un cable suelto en silencio. Lo que lo distingue es el nombre: sin
    // MCU no hay pines, asi que un nodo que se llama como un pin es un error
    // que dice que falta. Y lo que solo tiene sentido con un MCU -un firmware,
    // un stub de GDB, sus relojes- tambien.
    // -----------------------------------------------------------------------
    static bool parece_pin_de_mcu(const std::string& nodo) {
        std::string pref;
        unsigned p = 0, i = 0;
        if (pad_desde_nombre(nodo, pref, p, i)) return true;
        // Con mayúsculas exactas, como los registra el MCU: `vdd` es un hilo
        // de la placa y no la patilla del chip.
        std::string a;
        return alim_desde_nombre(nodo, pref, a);
    }
    void comprueba_sin_mcu() {
        std::vector<std::string> pins;
        auto mira = [&](const std::string& nodo) {
            if (!parece_pin_de_mcu(nodo)) return;
            for (const std::string& q : pins) if (q == nodo) return;
            pins.push_back(nodo);
        };
        for (const std::string& n : placa.externos()) mira(n);
        for (const Instancia& i : placa.instancias())
            for (const Conexion& c : i.pines) mira(c.nodo);
        if (!pins.empty()) {
            std::string l;
            for (const std::string& q : pins) { if (!l.empty()) l += ", "; l += q; }
            muere("la placa no lleva MCU -ni <mcu> en el XML ni --mcu-, y usa "
                  "nodos con nombre de pin de MCU: " + l + ".\n"
                  "Si la placa lleva un MCU, declaralo:\n"
                  "  <mcu tipo=\"STM32F407VG\" id=\"u0\"/>     (en el XML)\n"
                  "  --mcu STM32F407VG                     (en la linea de ordenes)\n"
                  "Si de verdad no lleva ninguno, esos nodos son cables de la "
                  "placa: dales otro nombre.");
        }
        auto no = [](const std::string& que) {
            muere("la placa no lleva MCU -ni <mcu> en el XML ni --mcu-, asi que " + que +
                  " no tiene sentido. Si lleva uno, declaralo: <mcu tipo=\"...\" "
                  "id=\"u0\"/> en el XML, o --mcu TIPO");
        };
        if (!g_img.empty())        no("un firmware (" + g_img + ") no tiene donde cargarse y");
        if (!g_firmwares.empty())  no("--firmware");
        if (!g_sin_firmware.empty() || g_sin_firmware_todos) no("--sin-firmware");
        if (!g_restore_rdp.empty() || g_restore_rdp_todos) no("--restore-rdp");
        if (!g_restore_otp.empty() || g_restore_otp_todos) no("--restore-otp");
        if (!g_roms.empty())       no("--rom");
        if (!g_tlvs.empty())       no("--tlv");
        if (!g_bsls.empty())       no("--bsl");
        if (!g_eths.empty())       no("--eth");
        if (!g_usbs.empty())       no("--usb");
        if (!g_jtags.empty())      no("--jtag");
        if (!g_gdb_modo.empty())   no("un stub de GDB (--gdb, --gdb-dap)");
        if (g_puerto_dado)         no("--port");
        if (g_traza_gdb)           no("--traza-gdb");
        if (g_ondas)               no("--ondas, que son los relojes del MCU,");
    }

    // `--firmware ID=FICHERO` y `--sin-firmware[=ID]`, chip a chip y con
    // cualquier numero de chips. Sin ID, --sin-firmware es para todos; un
    // --firmware con su ID manda sobre eso. Un ID que no esta, o el mismo chip
    // dos veces, es un error que dice cuales hay.
    void aplica_firmwares(std::vector<DeclMcu>& decls) {
        if (g_firmwares.empty() && g_sin_firmware.empty() && !g_sin_firmware_todos) return;
        std::string ids;
        for (const DeclMcu& m : decls) {
            if (!ids.empty()) ids += ", ";
            ids += m.id.empty() ? std::string("(sin id)") : m.id;
        }
        auto busca = [&](const std::string& op, const std::string& id) -> DeclMcu& {
            for (DeclMcu& m : decls)
                if (m.id == id) return m;
            muere(op + " " + id + ": no hay ningun MCU con ese id. Los que hay: " + ids);
            return decls.front();            // no se llega
        };
        std::set<std::string> dichos;
        auto una_vez = [&](const std::string& op, const std::string& id) {
            if (!dichos.insert(id).second)
                muere(op + " " + id + ": el firmware de ese MCU se dice dos veces");
        };
        if (g_sin_firmware_todos)
            for (DeclMcu& m : decls) m.firmware.clear();
        for (const std::string& id : g_sin_firmware) {
            una_vez("--sin-firmware", id);
            busca("--sin-firmware", id).firmware.clear();
        }
        for (const auto& f : g_firmwares) {
            una_vez("--firmware", f.first);
            busca("--firmware", f.first).firmware = f.second;
        }
    }
    // `--rom ID=VALOR` y `--tlv ID=FICHERO`: al <mcu> de ese id, encima de lo
    // que diga el XML. Los que van sin id se aplican al montar, a todos.
    void aplica_rom_tlv(std::vector<DeclMcu>& decls) {
        auto aplica = [&](const char* op, const std::vector<std::pair<std::string, std::string>>& v,
                          std::string DeclMcu::*campo) {
            std::set<std::string> dichos;
            for (const auto& x : v) {
                if (x.first.empty()) continue;
                if (!dichos.insert(x.first).second)
                    muere(std::string(op) + " " + x.first + ": se dice dos veces");
                bool hay = false;
                for (DeclMcu& m : decls)
                    if (m.id == x.first) { m.*campo = x.second; hay = true; }
                if (!hay) muere(std::string(op) + " " + x.first + ": no hay ningun MCU con ese id");
            }
        };
        aplica("--rom", g_roms, &DeclMcu::rom);
        aplica("--tlv", g_tlvs, &DeclMcu::tlv);
        aplica("--bsl", g_bsls, &DeclMcu::bsl);
        aplica("--eth", g_eths, &DeclMcu::eth);
        aplica("--usb", g_usbs, &DeclMcu::usb);
        aplica("--jtag", g_jtags, &DeclMcu::jtag);
    }

    void aplica_linea_de_ordenes(std::vector<DeclMcu>& decls) {
        if (decls.empty()) return;           // sin MCU: ya lo ha mirado comprueba_sin_mcu
        aplica_firmwares(decls);
        aplica_rom_tlv(decls);
        const bool global = !g_img.empty() || !g_gdb_modo.empty() || g_puerto_dado;
        if (decls.size() > 1) {
            if (!global) return;
            std::string ids;
            for (const DeclMcu& m : decls) { if (!ids.empty()) ids += ", "; ids += m.id; }
            if (placa.es_sistema())
                muere("el sistema lleva " + std::to_string(decls.size()) + " MCUs (" +
                      ids + "), asi que un firmware o un puerto sueltos en la linea "
                      "de ordenes no dicen a cual.\nDilo en el <sistema>, uno por "
                      "chip: <mcu ref=\"" + decls.front().id + "\" firmware=\"...\" "
                      "depuracion=\"pines|dap\" puerto_gdb=\"...\"/>");
            muere("la placa lleva " + std::to_string(decls.size()) + " MCUs (" +
                  ids + "), asi que un firmware o un puerto sueltos en la linea "
                  "de ordenes no dicen a cual.\nPonlo en cada <mcu>: "
                  "firmware=\"...\" depuracion=\"pines|dap\" puerto_gdb=\"...\"");
        }
        DeclMcu& m = decls.front();
        if (!g_img.empty()) {
            if (g_sin_firmware_todos || !g_firmwares.empty() || !g_sin_firmware.empty())
                muere("el firmware " + g_img + " de la linea de ordenes y --firmware o "
                      "--sin-firmware a la vez: dilo de una sola manera");
            m.firmware = g_img;
        }
        if (!g_gdb_modo.empty()) {
            m.depuracion = g_gdb_modo;
            // el de siempre; el de OpenOCD, otro, porque OpenOCD abre el 3333
            // para su propio GDB
            if (!m.puerto_gdb)
                m.puerto_gdb = g_gdb_modo == "openocd"   ? 3335u
                             : g_gdb_modo == "cmsis-dap" ? cmsis_dap::PUERTO_OMISION
                                                         : 3333u;
        }
        if (g_puerto_dado) {
            m.puerto_gdb = g_gdb_puerto;
            if (m.depuracion.empty()) m.depuracion = "pines";
        }
    }

    // -----------------------------------------------------------------------
    // ESPERAR, con freno opcional de tiempo real.
    //
    // Sin `--tiempo-real` esto es un `wait()` y ya está: el modelo corre todo lo
    // deprisa que puede, que es lo que quiere una prueba. Con él, el proceso se
    // DUERME hasta que el reloj de pared alcanza al simulado, y eso arregla dos
    // cosas de golpe:
    //
    //   * un LED que parpadea a 1 Hz parpadea a 1 Hz, y no doscientas veces por
    //     segundo, así que se puede MIRAR. Para un simulador didáctico eso no es
    //     un lujo: es la diferencia entre ver el sistema y ver un borrón;
    //   * deja de comerse un núcleo entero esperando —medido: 98,6 % de CPU—,
    //     porque dormir es dormir.
    //
    // Dormir dentro de un proceso de SystemC detiene TODA la simulación, que es
    // justo lo que aquí se quiere: las corrutinas comparten el hilo del sistema.
    // El freno solo frena; si el modelo va MÁS LENTO que el tiempo real, no hay
    // nada que hacer y se sigue sin dormir, sin acumular deuda.
    // -----------------------------------------------------------------------
    //
    // El freno se mide contra un ANCLA -un instante de pared y uno simulado-
    // y no rodaja a rodaja. Medido rodaja a rodaja, lo que cada `sleep_for` se
    // pasaba se iba sumando: un 10 % de retraso a los pocos segundos con
    // rodajas de 1 ms. Con el ancla no se suma nada. Y si el modelo va por
    // DETRAS mas de 50 ms, el ancla se mueve al presente: no se acumula una
    // deuda que luego se pagaria corriendo sin freno.
    sc_time  ancla_sim_ = SC_ZERO_TIME;
    std::chrono::steady_clock::time_point ancla_pared_;
    bool     anclado_ = false;

    void espera(const sc_time& d) {
        if (g_tiempo_real <= 0.0) { wait(d); return; }
        if (!anclado_) {
            ancla_pared_ = std::chrono::steady_clock::now();
            ancla_sim_   = sc_time_stamp();
            anclado_     = true;
        }
        wait(d);
        const double debe = (sc_time_stamp() - ancla_sim_).to_seconds() / g_tiempo_real;
        const auto   ahora = std::chrono::steady_clock::now();
        const double lleva = std::chrono::duration<double>(ahora - ancla_pared_).count();
        if (debe > lleva)
            std::this_thread::sleep_for(std::chrono::duration<double>(debe - lleva));
        else if (lleva - debe > 0.05) {
            ancla_pared_ = ahora;
            ancla_sim_   = sc_time_stamp();
        }
    }

    // -----------------------------------------------------------------------
    // `--espera-terminal`: con el tiempo simulado en CERO, antes de dar
    // corriente al MCU, espera en tiempo de pared a que cada puente serie por
    // red tenga su terminal. Es lo que en una Nucleo se hace abriendo el
    // terminal y pulsando RESET: sin ello, lo que el firmware imprime al
    // arrancar sale cuando todavia no hay nadie, y se descarta (D-6).
    //
    // Y no basta con que se conecte: un terminal, al abrir, CONFIGURA -
    // negocia Telnet, manda baudios, formato, lineas, y el de pySerial acaba
    // PURGANDO lo recibido-. Lo que el MCU mandase en medio se perderia igual,
    // o saldria antes de BINARY con la regla del NVT. Asi que se espera a que
    // el cliente lleve 300 ms callado (con RFC 2217, ademas, con la
    // negociacion terminada si la empezo, y como mucho dos segundos). Mientras
    // tanto no corre ningun proceso de SystemC -comparten un hilo-, asi que
    // el sondeo del canal, que en marcha hace la pieza, es cosa de aqui.
    // -----------------------------------------------------------------------
    void espera_terminales() {
        // Los canales por red: los de los puentes serie y la traza SWO de las
        // sondas XDS110 (esa, sin RFC 2217 que negociar)
        struct Espera { CanalTcp* c; CanalRfc2217* rfc; std::string que; };
        std::vector<Espera> red;
        for (const serie::Pieza& p : puentes)
            if (PuenteSerie* ps = placa.como<PuenteSerie>(p.id))
                if (ps->por_red()) red.push_back({ps->tcp(), ps->rfc2217(), ps->canal().describir()});
        for (const Instancia& i : placa.instancias())
            if (i.tipo == "Xds110")
                if (Xds110* x = placa.como<Xds110>(i.id))
                    if (CanalTcp* c = x->canal_swo_tcp())
                        red.push_back({c, nullptr, c->describir() + " (SWO de " + i.id + ")"});
        if (red.empty()) {
            stm32::avisa_consola("  [serie] --espera-terminal: esta placa no tiene "
                         "puentes serie por red; no hay nada que esperar\n");
            return;
        }
        for (const Espera& e : red)
            std::printf("esperando a un terminal en %s (Ctrl-C para salir)\n", e.que.c_str());
        std::fflush(stdout);
        using reloj = std::chrono::steady_clock;
        const auto segundos = [](reloj::time_point t) {
            return std::chrono::duration<double>(reloj::now() - t).count();
        };
        const std::size_t n = red.size();
        std::vector<reloj::time_point> desde(n), ultimo(n);
        std::vector<uint64_t> bytes(n, 0);
        std::vector<bool> tenia(n, false);
        for (;;) {
            bool todos = true;
            for (std::size_t i = 0; i < n; ++i) {
                CanalTcp* c = red[i].c;
                c->sondear();
                const bool hay = c->conectado();
                if (hay && !tenia[i]) { desde[i] = ultimo[i] = reloj::now(); bytes[i] = 0; }
                tenia[i] = hay;
                if (!hay) { todos = false; continue; }
                if (c->recibidos_conexion() != bytes[i]) {
                    bytes[i] = c->recibidos_conexion();
                    ultimo[i] = reloj::now();
                }
                bool listo = segundos(ultimo[i]) > 0.3;
                if (CanalRfc2217* r = red[i].rfc) {
                    const auto& ng = r->negociador();
                    if (ng.despierto() && !(ng.com_port() && ng.binario_salida()))
                        listo = false;
                }
                todos = todos && (listo || segundos(desde[i]) > 2.0);
            }
            if (todos || g_senal) break;
            std::this_thread::sleep_for(std::chrono::milliseconds(10));
        }
        std::printf("terminal conectado: arranca el MCU\n");
        std::fflush(stdout);
    }

    void run() {
        if (g_solo_valida) { sc_stop(); return; }
        if (g_espera_terminal) espera_terminales();
        if (g_senal) { sc_stop(); return; }   // Ctrl-C esperando al terminal
        // La onda cuadrada de los relojes internos se apaga por omision. No es
        // una simplificacion del modelo: es un interruptor que ya existia. Con
        // ella encendida, los flancos de HCLK son el noventa y tantos por
        // ciento de los eventos de la simulacion, y solo hacen falta cuando lo
        // que se mira es el propio arbol de reloj. `--ondas` la devuelve.
        for (McuMontado& m : mcus) {
            m.mcu->set_ondas_reloj(g_ondas);
            // Arranque eléctrico: el mismo de siempre, porque el MCU no sabe
            // que su placa viene de un fichero.
            m.mcu->alimenta(false);      // todo a cero, con NRST abajo
        }
        wait(10, SC_US);

        // La ROM y el TLV de los chips que los tienen (T4), antes del
        // firmware: lo que dice su <mcu> o `--rom/--tlv ID=`, y si no, lo que
        // vaya sin id en la linea de ordenes. Sin id, un chip que no lo tiene
        // se salta; con id, o en el XML, es un error.
        // El HFXT de las FR5xx/FR6xx: solo del <mcu hfxt="Hz">
        for (McuMontado& m : mcus) {
            if (m.decl.hfxt.empty()) continue;
            const char* quien = m.decl.id.empty() ? "(el mcu)" : m.decl.id.c_str();
            const std::string e = m.mcu->opcion("hfxt", m.decl.hfxt);
            if (!e.empty()) muere(std::string("hfxt de ") + quien + ": " + e);
            std::printf("hfxt de %s: %s\n", quien, m.mcu->describe_opcion("hfxt").c_str());
        }
        for (const char* clave : {"rom", "tlv", "bsl", "eth", "usb", "jtag"}) {
            const char c = clave[0];
            auto& lista = c == 'r' ? g_roms : c == 't' ? g_tlvs : c == 'b' ? g_bsls : c == 'e' ? g_eths
                        : c == 'j' ? g_jtags : g_usbs;
            std::string todos;
            for (const auto& x : lista)
                if (x.first.empty()) todos = x.second;
            unsigned aceptan = 0;
            for (McuMontado& m : mcus) {
                const std::string& propio = c == 'r' ? m.decl.rom : c == 't' ? m.decl.tlv
                                          : c == 'b' ? m.decl.bsl : c == 'e' ? m.decl.eth
                                          : c == 'j' ? m.decl.jtag : m.decl.usb;
                const std::string v = !propio.empty() ? propio : todos;
                if (v.empty()) continue;
                if (propio.empty() && !m.mcu->admite_opcion(clave)) continue;  // sin id: no lo tiene
                const std::string e = m.mcu->opcion(clave, v);
                const char* quien = m.decl.id.empty() ? "(el mcu)" : m.decl.id.c_str();
                if (!e.empty()) muere(std::string(clave) + " de " + quien + ": " + e);
                ++aceptan;
                std::printf("%s de %s: %s\n", clave, quien,
                            m.mcu->describe_opcion(clave).c_str());
                // Un puente Ethernet por TCP sin --tiempo-real: los plazos de
                // ARP y TCP del otro lado son de reloj de pared
                if (c == 'e' && v.rfind("qemu", 0) == 0 && g_tiempo_real <= 0.0 && !g_ms_dado)
                    stm32::avisa_consola("  [eth] AVISO: el Ethernet de %s va por TCP y no se ha "
                                 "pedido --tiempo-real: los plazos de ARP y TCP del ordenador\n"
                                 "        son de reloj de pared, y la simulacion va a su ritmo\n", quien);
                // Y uno USB por TCP: como el puente serie, el terminal vera el
                // ritmo de la simulacion
                if (c == 'u' && v != "memoria" && g_tiempo_real <= 0.0 && !g_ms_dado)
                    stm32::avisa_consola("  [usb] AVISO: el USB de %s va a un terminal por TCP y no se ha "
                                 "pedido --tiempo-real:\n        el terminal vera el ritmo de la "
                                 "simulacion, no el de la placa\n", quien);
            }
            if (!todos.empty() && aceptan == 0)
                muere(std::string("--") + clave + " " + todos + ": ninguno de los MCUs de "
                      "la placa tiene " + clave + " que se pueda cambiar (es de los MSP432; el bsl, tambien de los MSP430G2553, F5529 y FR; el usb, del STM32F303 y el F5529)");
        }
        // --flash-rapida: los tiempos de programar y borrar de la Flash SPI
        // de los chips que la tienen (ESP32-C3), al 1 % (E6)
        if (g_flash_rapida) {
            unsigned n = 0;
            for (McuMontado& m : mcus)
                if (m.mcu->admite_opcion("flash_rapida")) {
                    const std::string e = m.mcu->opcion("flash_rapida", "si");
                    if (!e.empty()) muere("--flash-rapida: " + e);
                    std::printf("flash de %s: %s\n", m.decl.id.empty() ? "(el mcu)" : m.decl.id.c_str(),
                                m.mcu->describe_opcion("flash_rapida").c_str());
                    ++n;
                }
            if (!n) muere("--flash-rapida: ningun MCU de la placa tiene una Flash SPI (es del ESP32-C3)");
        }
        if (!g_ezfet_dir.empty() && !g_ezfet)
            muere("--ezfet-imagenes: la placa no tiene un MSP430 con SBW (TEST y RST)");
        // Lo que la ROM o el TLV nuevos cambian de lo que se dijo al montar
        for (McuMontado& m : mcus) {
            const std::string nm = m.decl.id.empty() ? std::string("dut") : m.decl.id;
            for (const std::string& q : m.mcu->limitaciones())
                if (std::find(m.ojo.begin(), m.ojo.end(), q) == m.ojo.end())
                    stm32::avisa_consola("  [ojo] %s: %s\n", nm.c_str(), q.c_str());
        }

        // Las memorias no volatiles, ANTES del firmware: el firmware se graba
        // encima, como lo grabaria el IDE, y lo demas que guardo el programa
        // -sus datos en otras paginas- sigue ahi
        const std::set<mcu_if*> con_contenido = carga_memorias();
        restablece_rdp();
        restablece_otp();
        for (McuMontado& m : mcus) {
            const char* quien = m.decl.id.empty() ? "" : m.decl.id.c_str();
            // Todo por la interfaz: DONDE va el firmware y donde esta la SRAM
            // lo sabe el chip, y con dos familias montadas eso ya no es un
            // detalle -son dos mapas de memoria distintos-.
            if (!m.decl.firmware.empty()) {
                if (!m.mcu->carga_firmware(m.decl.firmware))
                    muere("no se puede cargar " + m.decl.firmware);
                std::printf("firmware%s%s: %s\n",
                            *quien ? " de " : "", quien, m.decl.firmware.c_str());
            } else if (con_contenido.count(m.mcu)) {
                std::printf("sin firmware%s%s: arranca lo que haya en su contenido\n",
                            *quien ? " en " : "", quien);
            } else {
                const std::string que = m.mcu->sin_firmware();
                std::printf("sin firmware%s%s: %s\n", *quien ? " en " : "", quien, que.c_str());
            }
        }

        for (McuMontado& m : mcus) {
            m.mcu->alimenta(true);
        }
        wait(100, SC_US);
        for (McuMontado& m : mcus) m.mcu->reset_pin(false);   // se suelta NRST

        // --- Los stubs de GDB, uno por MCU ----------------------------------
        // Se abren DESPUÉS del reset, como en el banco: un depurador que se
        // engancha antes de que el chip arranque ve un DAP que todavía no
        // responde.
        //
        // Un stub NO es un hilo del sistema operativo: es un SC_THREAD que
        // atiende un socket no bloqueante cada 100 us de tiempo SIMULADO
        // (common/gdb_rsp.h). La consecuencia practica es que su capacidad de
        // respuesta va atada a lo deprisa que avance el tiempo simulado: con el
        // modelo yendo mas rapido que el tiempo real es instantaneo, y con
        // --ondas se nota. Cada uno tiene su propio puerto TCP, eso si.
        if (hay_stub) {
            for (McuMontado& m : mcus) {
                if (!m.decl.puerto_gdb) continue;
                // La traza imprime CADA paquete RSP que llega. Es lo unico que
                // sirve cuando un IDE se conecta y se va sin decir por que: el
                // ultimo paquete antes del "cliente desconectado" es el que no
                // le gusto. La capacidad ya existia en el stub (set_verbose);
                // lo que faltaba era poder pedirla desde fuera.
                if (m.ocd) {                                    // modo openocd
                    m.ocd->set_verbose(g_traza_gdb);
                    m.ocd->set_enabled(true);
                } else if (m.stub) {                            // modo pines
                    m.stub->set_verbose(g_traza_gdb);
                    m.stub->set_enabled(true);
                } else if (m.stub_rv) {                         // modo pines, RISC-V (G2')
                    m.stub_rv->set_verbose(g_traza_gdb);
                    m.stub_rv->set_enabled(true);
                } else if (m.stub_chip) {                       // modo pines, el del chip (MSP430)
                    m.stub_chip->set_verbose(g_traza_gdb);
                    m.stub_chip->set_enabled(true);
                } else if (m.mcu->tiene_gdb_interno()) {       // modo dap
                    m.mcu->gdb_interno(true, g_traza_gdb);
                }
            }
        }
        // Con un stub de GDB o con un puente serie por TCP hay alguien al otro
        // lado de un puerto, y la simulacion no puede terminar por su cuenta:
        // se sale con Ctrl-C. SALVO un puente serie con los ms DICHOS -`--ms=`
        // o el tercer argumento-: quien los da quiere que acabe, y la placa
        // que lleva un VCP de serie, como la Nucleo, se sigue pudiendo
        // simular un rato y mirar como acaba. El puente escucha mientras tanto.
        if (hay_puente_red && !hay_stub && g_ms_dado) {
            std::printf("  [serie] los puentes por red escuchan; la simulacion "
                        "acaba a los %g ms que se han pedido\n", g_ms);
        } else if (hay_stub || hay_puente_red) {
            std::printf("esperando a %s; la simulacion no se detiene sola "
                        "(Ctrl-C para salir)\n",
                        hay_stub && hay_puente_red ? "GDB y a los puentes serie"
                        : hay_stub ? "GDB (u OpenOCD)" : "los puentes serie");
            // Y se vacia el buffer, que aqui no es manía. Este printf es el
            // ULTIMO antes de un bucle infinito: redirigida la salida a un
            // fichero deja de ser linea a linea y pasa a bloques, y como de
            // este modo solo se sale con Ctrl-C, sin este fflush el mensaje que
            // explica como salir es justo el que se pierde.
            std::fflush(stdout);
            // Rodajas de 1 ms: con el freno puesto, la rodaja es tambien lo
            // que el proceso duerme de una vez, y dormido no atiende el socket.
            // Un milisegundo de latencia ante GDB no se nota; diez, si.
            for (;;) espera(sc_time(1, SC_MS));
        }

        h0_ = std::chrono::steady_clock::now();
        t0_ = sc_time_stamp();
        // Sin ventana de tiempo (con --gui, cuando nadie la dio): hasta que la
        // ventana diga T_PARA, en rodajas de 1 ms como el bucle de GDB.
        if (g_sin_fin) for (;;) espera(sc_time(1, SC_MS));
        // CON --tiempo-real, EN RODAJAS DE 1 ms, como el bucle de arriba. Una
        // sola espera de toda la ventana simulaba los segundos de golpe, en
        // centesimas, y DESPUES dormia lo que faltaba: el total cuadraba con el
        // reloj de pared, pero el LED parpadeaba a toda velocidad y luego nada.
        // En la consola no se notaba -solo se ve como acaba-; con una ventana
        // mirando (mcu-sim-gui, fase 4) es lo primero que se ve.
        if (g_tiempo_real > 0.0) {
            const sc_time rodaja(1, SC_MS);
            sc_time quedan(g_ms, SC_MS);
            while (quedan > SC_ZERO_TIME) {
                const sc_time d = quedan < rodaja ? quedan : rodaja;
                espera(d);
                quedan -= d;
            }
        } else {
            espera(sc_time(g_ms, SC_MS));
        }
        informe();
        sc_stop();
    }

    // Lo que se dice al acabar: cuanto se ha simulado y como acaba lo que se ve
    // desde fuera. Lo llama `run()` al agotar la ventana y, desde la fase 6 de
    // mcu-sim-gui, `sc_main` cuando la ventana dice T_PARA en marcha.
    std::chrono::steady_clock::time_point h0_ = std::chrono::steady_clock::now();
    sc_time t0_ = SC_ZERO_TIME;

    void informe() {
        const double seg =
            std::chrono::duration<double>(std::chrono::steady_clock::now() - h0_).count();
        std::printf("simulados %.3f ms en %.3f s de anfitrion (%llu deltas)\n",
                    (sc_time_stamp() - t0_).to_seconds() * 1e3, seg,
                    (unsigned long long)sc_delta_count());
        // Y lo que se ve desde fuera. Un LED es el instrumento de medida mas
        // antiguo de este oficio, asi que se dice como acabo cada uno: su
        // tension de pin y la corriente que le pasa, en float, como el modelo
        // las resuelve de verdad.
        for (const Instancia& i : placa.instancias()) {
            if (i.tipo != "Led") continue;
            const Led* l = placa.como<Led>(i.id);
            if (!l) continue;
            // Con las dos patillas, entre que nodos esta y la tension entre
            // ellos, que es la que lo hace lucir; o que un extremo esta al aire
            if (l->dos_patillas()) {
                char medida[64];
                if (l->al_aire())
                    std::snprintf(medida, sizeof medida, "un extremo al aire");
                else {
                    const double v = std::fabs(l->tension()) < 0.005 ? 0.0 : l->tension();
                    std::snprintf(medida, sizeof medida, "%.2f V, %.2f mA", v,
                                  l->current() * 1e3);
                }
                std::printf("  LED %s entre %s y %s: %s  (%s)\n", i.id.c_str(),
                            i.nodo_de("anodo").c_str(), i.nodo_de("catodo").c_str(),
                            l->on() ? "encendido" : "apagado", medida);
                continue;
            }
            // La patilla del pin se llama `anodo` o `catodo` segun el montaje.
            const std::string& nd = i.nodo_de("anodo").empty()
                                  ? i.nodo_de("catodo") : i.nodo_de("anodo");
            std::printf("  LED %s en %s: %s  (%.2f V, %.2f mA)\n", i.id.c_str(),
                        nd.c_str(), l->on() ? "encendido" : "apagado",
                        double(l->pin_voltage()), l->current() * 1e3);
        }
        // Los LED RGB: lo que se ve -la mezcla- y cada canal con su pin, como
        // un LED suelto
        for (const Instancia& i : placa.instancias()) {
            if (i.tipo != "RGBLed") continue;
            const RGBLed* l = placa.como<RGBLed>(i.id);
            if (!l) continue;
            std::string canales;
            for (unsigned k = 0; k < 3; ++k) {
                if (!l->tiene(k)) continue;
                char c[160];
                if (l->al_aire(k))
                    std::snprintf(c, sizeof c, "%s en %s: un extremo al aire", RGBLed::nombre_canal(k),
                                  i.nodo_de(RGBLed::terminal_canal(k)).c_str());
                else
                    std::snprintf(c, sizeof c, "%s en %s: %s, %.2f V, %.2f mA", RGBLed::nombre_canal(k),
                                  i.nodo_de(RGBLed::terminal_canal(k)).c_str(),
                                  l->on(k) ? "encendido" : "apagado",
                                  std::fabs(l->tension(k)) < 0.005 ? 0.0 : l->tension(k),
                                  l->current(k) * 1e3);
                canales += (canales.empty() ? "" : "; ") + std::string(c);
            }
            std::printf("  LED RGB %s: %s  (%s)\n", i.id.c_str(), l->color_visto().c_str(),
                        canales.c_str());
        }
        // Las fuentes y las masas: cuanto entregan -o reciben- y si han tenido
        // que limitar. Es lo que se mira en una placa sin MCU.
        for (const Instancia& i : placa.instancias()) {
            if (i.tipo != "Fuente" && i.tipo != "Gnd") continue;
            const FuenteTension* f = placa.como<FuenteTension>(i.id);
            if (!f) continue;
            char lim[48] = "sin limite";
            if (f->limite_ma() > 0.0)
                std::snprintf(lim, sizeof lim, "limite %.3g mA", f->limite_ma());
            if (f->media_ms() > 0.0)
                std::printf("  %s %s en %s: %.2f V, %.2f mA de media (%s)%s", i.tipo.c_str(),
                            i.id.c_str(), i.nodo_de("pin").c_str(), f->tension_media(),
                            f->corriente_media() * 1e3, lim,
                            f->sobrecorriente() ? "  SOBRECORRIENTE" : "");
            else
                std::printf("  %s %s en %s: %.2f mA (%s)%s", i.tipo.c_str(), i.id.c_str(),
                            i.nodo_de("pin").c_str(), f->corriente() * 1e3, lim,
                            f->sobrecorriente() ? "  SOBRECORRIENTE" : "");
            if (f->episodios())
                std::printf(", %u episodio(s) de sobrecorriente", f->episodios());
            std::printf("\n");
        }
        // Las sondas XDS110: lo que entrega su LDO -todo el lado del objetivo-
        // y lo que ha llegado por la traza
        for (const Instancia& i : placa.instancias()) {
            if (i.tipo != "Xds110") continue;
            const Xds110* x = placa.como<Xds110>(i.id);
            if (!x) continue;
            std::printf("  XDS110 %s:", i.id.c_str());
            if (x->tiene_ldo())
                std::printf(" 3V3 %.3f mA (limite %.3g mA)%s",
                            std::fabs(x->corriente()) < 5e-7 ? 0.0 : x->corriente() * 1e3,
                            x->config().limite_ma, x->sobrecorriente() ? "  SOBRECORRIENTE" : "");
            else
                std::printf(" sin LDO");
            if (x->config().con_swo)
                std::printf("; SWO %llu bytes, %llu mensajes ITM",
                            (unsigned long long)x->bytes_swo(),
                            (unsigned long long)x->mensajes_itm());
            if (x->resets()) std::printf("; %u SRST", x->resets());
            std::printf("\n");
            const std::string t = x->texto_swo();
            if (!t.empty()) {
                std::printf("  SWO %s (memoria):\n", i.id.c_str());
                size_t a = 0;
                while (a < t.size()) {
                    size_t b = t.find('\n', a);
                    if (b == std::string::npos) b = t.size();
                    std::printf("    | %s\n", t.substr(a, b - a).c_str());
                    a = b + 1;
                }
            }
        }
        // Las pantallas: que ensenan y como lo tienen puesto. Lo que se ve de
        // verdad lo pinta la ventana; aqui, lo que hay que saber si no se ve
        // nada -dormida, apagada, sin luz-.
        for (const Instancia& i : placa.instancias()) {
            if (i.tipo != "Tft128x160") continue;
            const Tft128x160* t = placa.como<Tft128x160>(i.id);
            if (!t) continue;
            const char* estado = !t->alimentada() ? "sin tension"
                               : t->en_reset()    ? "en reset (blanca)"
                               : t->dormida()     ? "dormida (blanca)"
                               : !t->encendida()  ? "apagada con DISPOFF (blanca)"
                                                  : "ensena su memoria";
            std::printf("  TFT %s: %s; %u bits por pixel, MADCTL 0x%02X; %llu ordenes, "
                        "%llu pixeles; luz %.1f mA%s\n", i.id.c_str(), estado,
                        t->bits_por_pixel(), unsigned(t->madctl()),
                        (unsigned long long)t->ordenes(), (unsigned long long)t->pixeles(),
                        t->luz_ma(), t->luz_ma() < 0.05 ? " (a oscuras: negra)" : "");
            if (t->ordenes_perdidas())
                std::printf("  TFT %s: %llu ordenes perdidas por llegar antes de 5 ms tras "
                            "el reset\n", i.id.c_str(),
                            (unsigned long long)t->ordenes_perdidas());
        }
        // Los servos: donde ha quedado el eje, hacia donde iba, la senal que le
        // llega y donde empezo -que, aleatorio, cambia de una vez a otra-
        for (const Instancia& i : placa.instancias()) {
            if (i.tipo != "Servo") continue;
            const Servo* s = placa.como<Servo>(i.id);
            if (!s) continue;
            const char* estado = s->bloqueado()  ? "bloqueado"
                               : s->moviendose() ? "moviendose"
                               : "quieto";
            char senal[96];
            if (!s->pulsos())
                std::snprintf(senal, sizeof senal, "sin un pulso");
            else
                std::snprintf(senal, sizeof senal, "pulso %.0f us cada %.1f ms%s", s->pulso_us(),
                              s->periodo_ms(), s->con_senal() ? "" : " (ya sin senal)");
            std::printf("  SERVO %s: %+.1f grados (objetivo %+.1f), %s; %s; %.2f V, %.0f mA; "
                        "empezo en %+.1f grados\n", i.id.c_str(), s->angulo(), s->objetivo(),
                        senal, estado, s->tension(), s->corriente_ma(), s->inicial());
        }
        // Los motores: a cuanto van, lo que gastan y lo que ha contado su
        // encoder; los puentes en H, que hace cada uno y lo que disipan; y los
        // reguladores, si les falta margen
        for (const Instancia& i : placa.instancias()) {
            if (i.tipo != "MotorCC") continue;
            const MotorCC* m = placa.como<MotorCC>(i.id);
            if (!m) continue;
            std::printf("  MOTOR %s: %+.1f rpm (%+.0f en el motor), %+.2f V y %+.0f mA de media; "
                        "%+.2f vueltas%s", i.id.c_str(), m->rpm(), m->rpm_motor(),
                        m->tension_media(), m->corriente_media_ma(), m->vueltas(),
                        m->bloqueado() ? "; bloqueado" : "");
            if (m->tiene_encoder())
                std::printf("; encoder %+ld cuartos (%u PPR)", m->cuenta(), m->config().ppr);
            std::printf("\n");
        }
        // Los paso a paso: donde estan, a cuanto van y si han perdido pasos; sus
        // drivers, que micropaso llevan, cuantos pasos han contado y lo que
        // gastan; y los generadores de pasos
        for (const Instancia& i : placa.instancias()) {
            if (i.tipo != "MotorPaP") continue;
            const MotorPaP* m = placa.como<MotorPaP>(i.id);
            if (!m) continue;
            std::printf("  PASO A PASO %s: %+.1f rpm, %+.2f pasos (%+.2f vueltas); A %s %+.0f mA, "
                        "B %s %+.0f mA; retraso %+.2f pasos, %ld perdidos%s%s\n", i.id.c_str(),
                        m->rpm(), m->posicion_pasos(), m->vueltas(), m->modo(0),
                        m->corriente_ma(0), m->modo(1), m->corriente_ma(1), m->retraso(),
                        m->pasos_perdidos(), m->ideal() ? "; ideal" : "",
                        m->bloqueado() ? "; bloqueado" : "");
        }
        for (const Instancia& i : placa.instancias()) {
            if (i.tipo != "DriverPaP") continue;
            const DriverPaP* d = placa.como<DriverPaP>(i.id);
            if (!d) continue;
            std::printf("  DRIVER %s (%s): %s, 1/%u, %+ld pasos; fases %+.0f y %+.0f mA de %.2f A; "
                        "VMOT %.0f mA de media; %.0f °C%s\n", i.id.c_str(), d->modelo().nombre,
                        d->activo() ? "activo" : (d->logica() ? "salidas apagadas" : "sin logica"),
                        d->micropasos(), d->pasos(), d->consigna_ma(0), d->consigna_ma(1),
                        d->corriente_ajustada(), d->corriente_vmot_ma(), d->temperatura(),
                        d->sobretemperatura() ? "; PROTECCION TERMICA" : "");
        }
        for (const Instancia& i : placa.instancias()) {
            if (i.tipo != "GeneradorPasos") continue;
            const GeneradorPasos* g = placa.como<GeneradorPasos>(i.id);
            if (!g) continue;
            std::printf("  GENERADOR %s: %.0f Hz, %+ld pasos\n", i.id.c_str(), g->hz(), g->pasos());
        }
        // Los interruptores de potencia: el MOSFET de un cabezal y los medios
        // puentes de un IBT-2
        for (const Instancia& i : placa.instancias()) {
            if (i.tipo != "Mosfet") continue;
            const Mosfet* q = placa.como<Mosfet>(i.id);
            if (!q) continue;
            std::printf("  MOSFET %s (%s): %s, Vgs %.2f V, %.0f mA de media, %.0f mohm; disipa %.2f "
                        "W%s\n", i.id.c_str(), q->config().modelo.c_str(),
                        q->conduce() ? "conduce" : (q->por_el_diodo() ? "por el diodo" : "abierto"),
                        q->vgs(), q->corriente_media() * 1e3, q->rds() * 1e3, q->disipacion(),
                        q->config().diodo ? "" : "; SIN DIODO");
        }
        for (const Instancia& i : placa.instancias()) {
            if (i.tipo != "MedioPuente") continue;
            const MedioPuente* h = placa.como<MedioPuente>(i.id);
            if (!h) continue;
            std::printf("  BTS7960 %s: %s, %+.0f mA de media, IS %.1f uA; disipa %.2f W\n",
                        i.id.c_str(), h->estado(), h->corriente_media() * 1e3,
                        h->corriente_is() * 1e6, h->disipacion());
        }
        // El puente trifasico de un BLDC conmutado por el MCU (F7): cada medio
        // puente, su corriente, y si ha saltado la sobrecorriente
        for (const Instancia& i : placa.instancias()) {
            if (i.tipo != "PuenteTrifasico") continue;
            const PuenteTrifasico* p = placa.como<PuenteTrifasico>(i.id);
            if (!p) continue;
            std::printf("  L6230 %s: %s %+.2f A, %s %+.2f A, %s %+.2f A; disipa %.2f W; %u "
                        "sobrecorrientes%s%s%s\n", i.id.c_str(), p->estado(0), p->corriente(0),
                        p->estado(1), p->corriente(1), p->estado(2), p->corriente(2),
                        p->disipacion(), p->sobrecorrientes(),
                        !p->con_shunts() ? "" : (p->shunts() == 1 ? "; un shunt" : "; tres shunts"),
                        p->en_fallo() ? "; EN FALLO" : "", p->vivo() ? "" : "; SIN TENSION");
        }
        for (const Instancia& i : placa.instancias()) {
            if (i.tipo != "Amplificador") continue;
            const Amplificador* a = placa.como<Amplificador>(i.id);
            if (!a) continue;
            std::printf("  AMPLIFICADOR %s: %.3f V\n", i.id.c_str(), a->salida());
        }
        // Los BLDC y sus controladores: a cuanto van, su corriente, sus Hall; y el
        // estado del controlador, sus pasos y su error de seguimiento
        for (const Instancia& i : placa.instancias()) {
            if (i.tipo != "MotorBLDC") continue;
            const MotorBLDC* m = placa.como<MotorBLDC>(i.id);
            if (!m) continue;
            std::printf("  BLDC %s: %+.1f rpm, %+.2f vueltas; %s, %+.2f A, %+.3f N·m, %+.1f V; Hall "
                        "%u%u%u", i.id.c_str(), m->rpm(), m->vueltas(), m->modo(), m->corriente(),
                        m->par(), m->tension(), (m->hall() >> 2) & 1, (m->hall() >> 1) & 1,
                        m->hall() & 1);
            if (m->por_fases())
                std::printf("; fases %+.2f %+.2f %+.2f A, neutro %.1f V", m->corriente_fase(0),
                            m->corriente_fase(1), m->corriente_fase(2), m->tension_neutro());
            if (m->tiene_encoder()) std::printf("; encoder %+ld cuartos", m->cuenta());
            std::printf("%s\n", m->bloqueado() ? "; bloqueado" : "");
        }
        for (const Instancia& i : placa.instancias()) {
            if (i.tipo != "ControladorMotor") continue;
            const ControladorMotor* c = placa.como<ControladorMotor>(i.id);
            if (!c) continue;
            std::printf("  CONTROLADOR %s (%s): %s%s%s, %+ld pasos (%ld sin seguir); error de "
                        "seguimiento %+.1f°, %.1f como mucho; iq %+.2f A; VCC %.0f mA de media; "
                        "freno %s\n", i.id.c_str(), c->config().nombre.c_str(), c->texto_estado(),
                        c->causa().empty() ? "" : " por ", c->causa().c_str(), c->pasos(),
                        c->pasos_ignorados(), c->error_grados(), c->error_maximo_grados(),
                        c->corriente_q(), c->corriente_vcc_ma(),
                        c->freno_suelto() ? "suelto" : "echado");
            // Por CANopen (F6): su nodo, su estado y lo que ha pasado por el bus
            if (const EsclavoCanOpen* e = c->esclavo())
                std::printf("    CANopen nodo %u: %s; %s (0x%04X), modo %d, posicion %+ld pasos%s; "
                            "%u SDO (%u abortados), %u RPDO, %u TPDO, %u EMCY, %u SYNC; TEC %u\n",
                            unsigned(e->nodo()), canopen::texto_nmt(e->estado()),
                            ControladorMotor::texto_402(c->estado_402()), unsigned(c->statusword()),
                            c->modo(), c->posicion_real(), c->homing_hecho() ? ", con homing" : "",
                            e->sdos(), e->abortos(), e->rpdos(), e->tpdos(), e->emcys(),
                            e->syncs(), c->puerto()->tec());
        }
        // Los analizadores de bus CAN (F6): cuantos marcos de cada tipo
        for (const Instancia& i : placa.instancias()) {
            if (i.tipo != "AnalizadorCan") continue;
            const AnalizadorCan* a = placa.como<AnalizadorCan>(i.id);
            if (!a) continue;
            std::printf("  ANALIZADOR CAN %s: %u marcos", i.id.c_str(), a->tramas());
            const char* sep = " (";
            for (const auto& kv : a->tipos()) {
                std::printf("%s%u %s", sep, kv.second, kv.first.c_str());
                sep = ", ";
            }
            std::printf("%s; %u errores, %u sin asentir; carga %.1f %% de media, %.1f como mucho\n",
                        a->tramas() ? ")" : "", a->errores(), a->sin_asentir(), a->carga_media(),
                        a->carga_maxima());
        }
        // La transmision (F2): cada husillo con sus rendimientos, cada carro donde
        // esta, cada reductora y cada freno
        for (const Instancia& i : placa.instancias()) {
            if (i.tipo == "Husillo") {
                const Husillo* h = placa.como<Husillo>(i.id);
                if (!h) continue;
                const ConfigHusillo& c = h->config();
                std::printf("  HUSILLO %s: %s%.0fx%.0f, helice %.1f°, rendimiento %.2f directo y "
                            "%.2f inverso%s; %+.0f rpm (critica %.0f)\n", i.id.c_str(),
                            c.rosca == "bolas" ? "bolas " : c.rosca.c_str(), c.diametro_mm,
                            c.avance_mm, h->lambda_grados(), h->rendimiento_directo(),
                            h->rendimiento_inv(), h->se_sujeta() ? ": SE SUJETA SOLO" : "",
                            h->rpm(), h->velocidad_critica());
            } else if (i.tipo == "Carro") {
                const Carro* c = placa.como<Carro>(i.id);
                if (!c) continue;
                std::printf("  CARRO %s (%s): %.3f mm, %+.1f mm/s%s%s\n", i.id.c_str(),
                            c->config().eje.c_str(), c->posicion_mm(), c->velocidad_mm_s(),
                            c->en_tope() ? "; EN UN TOPE" : "",
                            c->choques() ? "; ha chocado" : "");
            } else if (i.tipo == "Reductora") {
                const Reductora* r = placa.como<Reductora>(i.id);
                if (!r) continue;
                std::printf("  REDUCTORA %s: 1:%g, %+.1f rpm en su salida\n", i.id.c_str(),
                            r->config().relacion, r->rpm_salida());
            } else if (i.tipo == "Condensador") {
                const Condensador* c = placa.como<Condensador>(i.id);
                if (!c) continue;
                std::printf("  CONDENSADOR %s: %.0f uF, %.2f V (pico %.2f, aguanta %.0f)%s\n",
                            i.id.c_str(), c->capacidad_uf(), c->tension(), c->v_pico(), c->v_max(),
                            c->v_pico() > c->v_max() ? ": SE HA PASADO" : "");
            } else if (i.tipo == "ChopperFrenado") {
                const ChopperFrenado* r = placa.como<ChopperFrenado>(i.id);
                if (!r) continue;
                std::printf("  FRENADO %s: %s, ha entrado %u veces y ha quemado %.3f J\n",
                            i.id.c_str(), r->conduce() ? "CONDUCE" : "abierta", r->veces(),
                            r->energia_j());
            } else if (i.tipo == "Optoacoplador") {
                const Optoacoplador* o = placa.como<Optoacoplador>(i.id);
                if (!o) continue;
                std::printf("  OPTO %s: LED %.2f mA, salida %.2f mA%s\n", i.id.c_str(), o->led_ma(),
                            o->salida_ma(), o->saturado() ? ", saturada" : "");
            } else if (i.tipo == "Pieza") {
                const Pieza* p = placa.como<Pieza>(i.id);
                if (!p) continue;
                const ConfigPieza& k = p->config();
                const char* fr = k.fresa == TipoFresa::Plana ? "plana"
                               : k.fresa == TipoFresa::V ? "en V" : "de bola";
                std::printf("  PIEZA %s: %s de %g x %g x %g mm, fresa %s de %g mm; %.1f mm3 "
                            "quitados, hasta %.3f mm de hondo%s\n", i.id.c_str(),
                            k.material->texto, k.largo_mm, k.ancho_mm, k.espesor_mm, fr,
                            k.fresa_mm, p->quitado_mm3(), p->hondo_mm(),
                            p->choque() ? "; LA FRESA HA ENTRADO EN LA MESA" : "");
            } else if (i.tipo == "FinalCarrera") {
                const FinalCarrera* f = placa.como<FinalCarrera>(i.id);
                if (!f) continue;
                std::printf("  FINAL %s: %s, pisado %u veces\n", i.id.c_str(),
                            f->pisado() ? "PISADO" : "suelto", f->veces());
            } else if (i.tipo == "Sonda") {
                const Sonda* p = placa.como<Sonda>(i.id);
                if (!p) continue;
                std::printf("  SONDA %s: %s, la fresa la toca con el Z a %.2f mm\n", i.id.c_str(),
                            !p->puesta() ? "quitada" : (p->toca() ? "TOCA" : "puesta"),
                            p->altura_mm());
            } else if (i.tipo == "Interruptor") {
                const Interruptor* t = placa.como<Interruptor>(i.id);
                if (!t) continue;
                std::printf("  INTERRUPTOR %s: %s\n", i.id.c_str(),
                            t->pulsado() ? "PULSADO" : "en reposo");
            } else if (i.tipo == "Freno") {
                const Freno* f = placa.como<Freno>(i.id);
                if (!f) continue;
                std::printf("  FRENO %s: %s, %.0f mA\n", i.id.c_str(),
                            f->suelto() ? "suelto" : "echado", f->corriente_ma());
            }
        }
        // Las cadenas mecanicas: a cuanto va su eje, cuanto ha girado y la
        // inercia que mueve, todo reflejada en el
        for (const Instancia& i : placa.instancias()) {
            if (i.tipo != "Transmision") continue;
            const Transmision* t = placa.como<Transmision>(i.id);
            if (!t) continue;
            const Cadena& c = t->cadena();
            std::printf("  TRANSMISION %s: %+.1f rpm, %+.2f vueltas; %u motor(es) y %u "
                        "elemento(s), %.1f g·cm2 reflejados%s\n", i.id.c_str(), c.rpm(),
                        c.th() / (2.0 * 3.14159265358979323846), unsigned(c.actuadores().size()),
                        unsigned(c.elementos().size()), c.inercia() * 1e7,
                        c.bloqueada() ? "; bloqueada" : "");
        }
        for (const Instancia& i : placa.instancias()) {
            if (i.tipo != "L298") continue;
            const L298* l = placa.como<L298>(i.id);
            if (!l) continue;
            std::printf("  L298 %s: A %s (%+.0f mA), B %s (%+.0f mA); VS %.0f mA, VSS %.0f mA; "
                        "disipa %.2f W (como mucho %.2f), de media%s\n", i.id.c_str(), l->estado(0),
                        l->corriente_ma(0), l->estado(1), l->corriente_ma(1),
                        l->corriente_vs_ma(), l->corriente_vss_ma(), l->disipacion(),
                        l->disipacion_max(), l->logica() ? "" : "; SIN LOGICA");
        }
        for (const Instancia& i : placa.instancias()) {
            if (i.tipo != "Regulador") continue;
            const Regulador* r = placa.como<Regulador>(i.id);
            if (!r) continue;
            std::printf("  REGULADOR %s: %.2f V, %.1f mA%s\n", i.id.c_str(), r->tension(),
                        r->corriente_ma(), r->sin_margen() ? "; SIN MARGEN" : "");
        }
        // Y lo que los puentes serie tengan a medias, que tambien se ve desde
        // fuera: es la basura de unos baudios equivocados.
        for (const serie::Pieza& p : puentes)
            if (PuenteSerie* ps = placa.como<PuenteSerie>(p.id)) {
                ps->vacia_muestra();
                std::printf("  serie %s: %llu bytes del MCU (%llu con error de "
                            "trama, %llu de paridad), %llu hacia el MCU\n",
                            p.id.c_str(), (unsigned long long)ps->bytes_desde_mcu(),
                            (unsigned long long)ps->errores_trama(),
                            (unsigned long long)ps->errores_paridad(),
                            (unsigned long long)ps->bytes_hacia_mcu());
            }
    }

    // El freno de tiempo real se echa el ancla de nuevo: lo usa el enlace al
    // salir de una pausa, para que el freno no crea que va con retraso.
    void reancla() { anclado_ = false; }
};

// ---------------------------------------------------------------------------
// EL SALUDO CON LA VENTANA (fase 3 del plan de mcu-sim-gui)
//
// Va DESPUES de construir la placa -T_PLACA y T_CATALOGO hablan de piezas que
// tienen que existir- y ANTES de `sc_start()`, que es lo que hace verdadero el
// «la simulacion no empieza hasta que la GUI lo diga»: no es que empiece y se
// quede quieta, es que el nucleo de SystemC todavia no ha dado un paso. La
// espera de T_ARRANCA es un `select` que duerme, asi que no gasta CPU, y no
// tiene plazo.
//
// Devuelve -1 si hay que simular, o el codigo de salida si no. Con `--valida`
// tambien devuelve -1: se manda la placa, se termina con T_FIN y se deja que
// `run()` haga lo de siempre con `--valida`, que es parar sin simular.
//
// El contenido de T_ARRANCA -ritmo, factor, ventana- se aplica desde la fase 6
// (`aplica_arranca`, mas abajo).
// Lo que llegue antes de T_ARRANCA -la ultima T_SUSCRIBE y todos los
// T_ORDENES- se aplica antes de `sc_start()` (fases 4 y 5).
// ---------------------------------------------------------------------------
// EL CONTENIDO DE T_ARRANCA (fase 6): el ritmo y la ventana de tiempo.
//
//   * RIT_REAL con su factor es `--tiempo-real=F`; RIT_LIBRE, sin freno; y
//     RIT_DEMANDA, sin freno y EN PAUSA desde t = 0: solo avanza con T_PASO.
//     Con `--gui` el ritmo lo dice la ventana, que es quien lo esta mirando;
//     el `--tiempo-real` de la linea de ordenes deja de mandar, y se dice;
//   * `ventana_ns` > 0 es la ventana de tiempo; 0 es la de mcu-sim: la de su
//     linea de ordenes o, si no se dio ninguna, SIN FIN, hasta que la ventana
//     diga T_PARA. Antes de la fase 6 no habia T_PARA en marcha y por eso
//     habia que tener siempre un final.
static const char* nombre_ritmo(uint32_t r) {
    switch (r) {
        case mcusim::proto::RIT_REAL:    return "tiempo real";
        case mcusim::proto::RIT_LIBRE:   return "libre";
        case mcusim::proto::RIT_DEMANDA: return "a demanda";
    }
    return "?";
}

static void aplica_arranca(Sim& s, const mcusim::proto::Arranca& a) {
    using namespace mcusim::proto;
    const double antes = g_tiempo_real;
    uint32_t ritmo = a.ritmo;
    if (ritmo > RIT_DEMANDA) {
        std::printf("gui: ritmo %u desconocido; se usa tiempo real\n", unsigned(ritmo));
        ritmo = RIT_REAL;
    }
    if (ritmo == RIT_REAL) {
        // Un factor que no es un numero positivo no frena nada con sentido
        g_tiempo_real = (a.factor > 0.0f && a.factor < 1e6f) ? double(a.factor) : 1.0;
    } else {
        g_tiempo_real = 0.0;
    }
    s.enlace.ritmo(ritmo);
    s.enlace.al_seguir([&s] { s.reancla(); });
    if (a.ventana_ns > 0) {
        g_ms = double(a.ventana_ns) / 1e6;
    } else if (!g_ms_dado) {
        g_sin_fin = true;
        s.enlace.para_al_perderse(true);
    }
    std::printf("gui: ritmo %s", nombre_ritmo(ritmo));
    if (ritmo == RIT_REAL) std::printf(" (x%g)", g_tiempo_real);
    if (g_sin_fin) std::printf(", sin fin: hasta que la ventana diga parar\n");
    else           std::printf(", ventana de %.3f ms\n", g_ms);
    if (antes > 0.0 && g_tiempo_real != antes)
        std::printf("gui: el ritmo lo dice la ventana; --tiempo-real no se aplica\n");
    std::fflush(stdout);
}

static std::string texto_hola(const Sim& s, int argc, char** argv) {
    std::string mcus, fws, args;
    for (const McuMontado& m : s.mcus) {
        if (!mcus.empty()) mcus += ",";
        mcus += m.decl.tipo;
        if (!m.decl.firmware.empty()) {
            if (!fws.empty()) fws += ",";
            fws += m.decl.firmware;
        }
    }
    for (int i = 1; i < argc; ++i) {
        if (i > 1) args += " ";
        args += argv[i];
    }
#if defined(_WIN32)
    const unsigned long pid = (unsigned long)::GetCurrentProcessId();
#else
    const unsigned long pid = (unsigned long)::getpid();
#endif
    return "protocolo_max=" + std::to_string(mcusim::proto::VERSION_PROTO) + "\n" +
           "mcu_sim=" + VERSION_MCU_SIM + "\n" +
           "pid=" + std::to_string(pid) + "\n" +
           "placa=" + g_placa + "\n" +
           "mcu=" + mcus + "\n" +
           "firmware=" + fws + "\n" +
           "argumentos=" + args + "\n" +
           "modo=" + (g_solo_valida ? "valida" : "simula") + "\n";
}

static int saluda_gui(Sim& s, stm32::gui::ClienteGui& cli,
                      std::unique_ptr<stm32::gui::CanalGui>& canal,
                      int argc, char** argv) {
    using stm32::gui::ClienteGui;
    std::printf("gui: conectando con mcu-sim-gui en %s (protocolo v%u)\n",
                stm32::gui::como_texto(g_gui).c_str(),
                unsigned(mcusim::proto::VERSION_PROTO));
    std::fflush(stdout);
    if (!cli.conecta(g_gui)) {
        std::fprintf(stderr, "gui: %s\n", cli.error().c_str());
        return 2;
    }
    g_cliente = &cli;

    // El catalogo, sobre las piezas ya montadas. La frontera se activa con el
    // MISMO, para que los indices que la GUI usa en las suscripciones y en las ordenes
    // sean los suyos. Activarla no cuesta nada mientras no haya suscripciones
    // ni ordenes: sus dos procesos siguen esperando un evento.
    const stm32::gui::Catalogo cat(ExtPartBase::inventario());
    s.frontera.activa(cat);
    std::ostringstream placa, placa_v1;
    s.placa.volcar_xml(placa, g_nombre.c_str());
    // Un <sistema>, a una ventana de la versión 1 del protocolo: lo mismo con
    // la raíz <placa>, que es lo único que sabe leer (doc/protocolo.md §3).
    if (s.placa.es_sistema()) {
        s.placa.volcar_xml(placa_v1, g_nombre.c_str(), false);
        cli.placa_para_v1(placa_v1.str());
    }

    if (!g_solo_valida) {
        std::printf("gui: conectado; la simulacion espera a que la ventana diga "
                    "'arranca'\n");
        std::fflush(stdout);
    }
    mcusim::proto::Arranca arr{};
    cli.avisos_de_placa(s.avisos_placa);
    // Los dibujos: las cabeceras hasta la línea en blanco, y el SVG tal cual
    std::vector<std::string> ilus;
    for (const Sim::DibujoLeido& d : s.dibujos) {
        std::string pl;
        for (const std::string& p : d.placas) pl += (pl.empty() ? "" : " ") + p;
        const size_t b = d.ruta.find_last_of("/\\");
        ilus.push_back("placas=" + pl + "\nfichero=" +
                       (b == std::string::npos ? d.ruta : d.ruta.substr(b + 1)) + "\n\n" +
                       d.svg);
    }
    cli.ilustraciones(std::move(ilus));
    switch (cli.saluda(texto_hola(s, argc, argv), placa.str(), cat.xml(),
                       g_solo_valida, arr)) {
        case ClienteGui::Desenlace::Arranca:
            std::printf("gui: la ventana dice 'arranca'\n");
            std::fflush(stdout);
            // La conexion pasa al enlace, que la atiende en marcha. La
            // suscripcion que llego antes de arrancar se aplica AHORA, antes
            // de sc_start(): por eso la secuencia de instantaneas se repite al
            // picosegundo de una ejecucion a otra.
            canal = cli.entrega();
            s.frontera.imagen_parcial(cli.imagen_parcial());
            s.enlace.activa(canal.get(), cli.emisor(), cli.lector());
            aplica_arranca(s, arr);
            if (cli.hay_suscripcion()) s.enlace.suscripcion_inicial(cli.suscripcion());
            // La captura de sondas que pidio antes de arrancar: graba desde t = 0
            s.captura.monta(&s.nodos, &s.placa);
            s.enlace.captura(&s.captura);
            if (cli.hay_captura()) s.enlace.captura_inicial(cli.captura());
            // Fase E: la condicion de parada, sobre esa captura, y el avance
            if (cli.hay_para_si()) s.enlace.para_si_inicial(cli.para_si());
            if (cli.hay_avanza()) s.enlace.avanza_inicial(cli.avanza());
            // Y lo mismo las ordenes que llegaron antes de arrancar: su primera
            // orden es un instante ABSOLUTO, y encoladas antes de sc_start()
            // se aplican al picosegundo en todas las ejecuciones.
            for (const std::string& o : cli.ordenes_previas())
                s.enlace.ordenes(o, false);
            g_enlace  = &s.enlace;
            g_cliente = nullptr;
            return -1;
        case ClienteGui::Desenlace::Valida:
            cli.fin(mcusim::proto::M_VENTANA, 0, 0);
            g_cliente = nullptr;
            return -1;
        case ClienteGui::Desenlace::Para:
            std::printf("gui: la ventana pidio parar antes de arrancar; no se "
                        "simula nada\n");
            cli.fin(mcusim::proto::M_PARA, 0, 0);
            g_cliente = nullptr;
            return 0;
        case ClienteGui::Desenlace::Error:
        default:
            std::fprintf(stderr, "gui: %s\n", cli.error().c_str());
            g_cliente = nullptr;
            return 2;
    }
}

// ---------------------------------------------------------------------------
// `--argumentos` (fase 7 del plan de mcu-sim-gui): la lista de opciones de este
// programa, en XML, para que la ventana construya con ella su dialogo de
// lanzamiento. Es la tercera vez que el proyecto hace que un programa se
// describa a si mismo -el netlist, `--help COMPONENTE`, y ahora esto- y por la
// misma razon: si la ventana llevase su propia lista de opciones habria DOS
// sitios que la saben, y el segundo envejeceria. Asi, una opcion nueva aparece
// sola en el dialogo.
//
// Dentro de este fichero la lista sigue estando dos veces -aqui y en el bucle
// que lee `argv`-, y eso no se arregla sin reescribir el bucle. Lo que lo
// vigila es `make gui-argumentos` (`verif/gui/argumentos.py`): toda opcion que
// cite `--help` tiene que estar aqui, toda la de aqui en `--help`, y cada una,
// con su valor por omision, la tiene que aceptar este programa.
//
// El formato:
//
//   <argumentos programa="mcu-sim" version="...">
//     <posicional nombre="placa" tipo="fichero" filtro="*.xml" obligatorio="si" ayuda="..."/>
//     <opcion nombre="--ms" forma="valor" tipo="numero" unidad="ms" omision="100" ayuda="..."/>
//     <opcion nombre="--mcu" forma="valor" tipo="eleccion" ayuda="...">
//       <valor>STM32F405RG</valor> ...
//     </opcion>
//   </argumentos>
//
// `forma`: `bandera` (--x), `valor` (--x=V), `valor_opcional` (--x o --x=V)
// o `accion` (--help: hace otra cosa y sale; el dialogo no la ofrece). `tipo`
// de lo que va detras del igual: numero, entero, texto, eleccion o fichero.
// `grupo`: las del mismo grupo se excluyen. `repetible="si"`: puede ir varias
// veces. `con_gui="no"`: con `--gui` no tiene sentido -la pone la ventana, o la
// decide ella- y el dialogo no la ofrece.
// ---------------------------------------------------------------------------
struct OpcionCli {
    const char* nombre;
    const char* forma;
    const char* tipo;        // "" para banderas y acciones
    const char* omision;
    const char* unidad;
    const char* grupo;
    bool        repetible;
    bool        con_gui;
    const char* ejemplo;
    const char* ayuda;
};

static const OpcionCli OPCIONES[] = {
    // Sin omision a proposito: sin --ms son 100 ms, pero con --gui es SIN FIN,
    // y un dialogo que enseñase «100» mentiria justo en su caso.
    {"--ms", "valor", "numero", "", "ms", "", false, true, "2000",
     "tiempo simulado. Es lo mismo que el tercer argumento posicional. Sin el son "
     "100 ms; con --gui, no hay fin: se para desde la ventana"},
    {"--mcu", "valor", "eleccion", "", "", "", false, true, "STM32F407VG",
     "el MCU de la placa: si el XML no declara ninguno, lo pone; si declara uno, "
     "manda sobre su tipo. Sin <mcu> ni --mcu, la placa va sin MCU"},
    {"--netlist", "bandera", "", "", "", "", false, true, "",
     "como --valida, y escribe cada nodo electrico con lo que toca: los terminales "
     "de las piezas, los pines de los conectores y los pads del MCU"},
    {"--valida", "bandera", "", "", "", "", false, true, "",
     "solo comprueba la placa, sin simular"},
    {"--ondas", "bandera", "", "", "", "", false, true, "",
     "con la onda cuadrada de los relojes internos"},
    {"--vcd", "valor", "fichero", "", "", "", false, true, "ondas.vcd",
     "graba las --sonda en un fichero de ondas VCD, cada cambio en su instante, para "
     "GTKWave, Surfer o PulseView"},
    {"--sonda", "valor", "texto", "", "", "", true, true, "PD12",
     "una sonda para --vcd: un nodo (PA5, N/u0.PA5, S/J5.3) o lo que deja ver una pieza "
     "(LD1.encendido), como REF[:digital|analogica[:umbral|banda]]: el umbral de una digital, o la banda muerta de una analogica"},
    {"--buscar", "valor", "texto", "", "", "", true, false, "mis_placas",
     "una carpeta en la que buscar placas y sistemas, repetible y en orden: el "
     "fichero= de una placa de un sistema, y la placa de la orden, se buscan junto "
     "al sistema (o en el directorio actual) y luego en cada una; con dos del mismo "
     "nombre, el de la primera. Detras, las de MCU_SIM_BUSCAR. La ventana y "
     "mcu-sim-build la ponen con su lista"},
    {"--sonda-periodo", "valor", "numero", "1000", "ns", "", false, true, "1000",
     "cada cuanto se muestrean las sondas de observable (las de nodo graban cada cambio)"},
    {"--gdb", "bandera", "", "", "", "gdb", false, true, "",
     "stub de GDB por los pines SWD"},
    {"--gdb-dap", "bandera", "", "", "", "gdb", false, true, "",
     "stub de GDB contra el DAP"},
    {"--openocd", "bandera", "", "", "", "gdb", false, true, "",
     "sonda SWD para OpenOCD (remote_bitbang) en los pines; puerto 3335 si no se "
     "dice --port"},
    {"--cmsis-dap", "bandera", "", "", "", "gdb", false, true, "",
     "sonda CMSIS-DAP por TCP para OpenOCD (cmsis-dap tcp) en los pines; puerto 4441 "
     "si no se dice --port"},
    {"--port", "valor", "entero", "3333", "", "", false, true, "3333",
     "puerto TCP del stub de GDB, o de la sonda de OpenOCD"},
    {"--traza-gdb", "bandera", "", "", "", "", false, true, "",
     "imprime cada paquete RSP que llega al stub"},
    {"--verbose", "bandera", "", "", "", "", false, true, "",
     "con los avisos por la consola: lo declarado y no modelado de cada MCU ([ojo]), "
     "las erratas, los conflictos electricos que no paran la simulacion... Sin ella "
     "solo salen los errores"},
    {"--firmware", "valor", "texto", "", "", "", true, true, "u0=mi_programa.bin",
     "el firmware del MCU ID, como ID=FICHERO (u0, o N/u0 en un sistema), tambien "
     "con varios MCUs. Manda sobre el firmware= de su <mcu>"},
    {"--sin-firmware", "valor_opcional", "texto", "", "", "", true, true, "u0",
     "ese MCU -sin ID, todos- sin firmware, aunque el XML diga uno: el nucleo se "
     "aparca en wfe (un MSP432E4 con ROM arranca en blanco su cargador serie)"},
    {"--restore-otp", "valor_opcional", "texto", "", "", "", true, true, "u0",
     "la OTP de ese STM32F4 -sin ID, de todos los que tienen contenido- a la de "
     "fabrica (todo a 0xFF, tambien los bytes de bloqueo) tras cargar su contenido: "
     "el chip no la borra nunca; es la salida de un contenido con la OTP gastada"},
    {"--restore-rdp", "valor_opcional", "texto", "", "", "", true, true, "u0",
     "el RDP de ese STM32 -sin ID, de todos- a su valor de fabrica (0xAA, nivel 0) "
     "tras cargar su contenido, aunque este en el nivel 2, y sin borrar la Flash: "
     "la salida de emergencia de un contenido con el chip protegido"},
    {"--rom", "valor", "texto", "", "", "", true, true, "u0=ninguna",
     "la ROM de DriverLib de un MSP432P4 o un MSP432E4, como [ID=]VALOR: r1 (la "
     "sustituta, por omision), ninguna, o la de TI de un fichero: un volcado de la "
     "ventana (0x0200_0000 en el P4, 0x0100_0000 en el E4) o un ELF. Sin ID, de "
     "todos los que la tienen"},
    {"--bsl", "valor", "texto", "", "", "", true, true, "u0=ninguno",
     "el BSL de un MSP432P4 o de un MSP430 (G2553, F5529, las FR), como "
     "[ID=]VALOR: b1 (el de mcu-sim, por omision), ninguno, o el de TI de un "
     "fichero: el BSL432_MSP432P401.txt (o .out) del paquete MSP432BSL, o el "
     "volcado de la ROM (o de la Flash del BSL del F5529) de un chip en TI-TXT, "
     "Intel HEX o ELF. Sin ID, de todos los que lo tienen"},
    {"--eth", "valor", "texto", "", "", "", true, true, "u0=qemu:5555",
     "el Ethernet de un MSP432E4, como [ID=]DESTINO: memoria, qemu:PUERTO (un "
     "servidor con el protocolo de -netdev stream de QEMU, el de gvproxy y passt) "
     "o qemu-cliente:HOST:PUERTO; con ,pcap=FICHERO guarda lo que pasa. Sin ID, "
     "de todos los que lo tienen"},
    {"--usb", "valor", "texto", "", "", "", true, true, "u0=rfc2217:3356",
     "el USB de un MSP432E4 o de un STM32F303 como dispositivo, como [ID=]DESTINO: un PC que enumera "
     "el CDC-ACM del firmware y lo lleva a un puerto serie del puente serie: "
     "rfc2217:PUERTO, tcp:PUERTO, rfc2217-cliente:HOST:PUERTO, tcp-cliente:HOST:PUERTO "
     "o memoria. Los baudios del terminal llegan al firmware en SET_LINE_CODING. "
     "Sin ID, de todos los que lo tienen"},
    {"--stopped-core-stops-sim", "bandera", "", "", "", "", false, true, "",
     "con un nucleo parado por la depuracion (cualquiera, de cualquier MCU de la placa), el "
     "tiempo simulado se detiene: ni perifericos ni piezas avanzan hasta que siga"},
    {"--flash-rapida", "bandera", "", "", "", "", false, true, "",
     "los tiempos de programar y borrar la Flash SPI de un ESP32-C3, al 1 %: para "
     "programar con OpenOCD (program_esp), que espera con plazos de reloj de pared"},
    {"--ezfet-imagenes", "valor", "texto", "", "", "", false, true, "~/ti/MSPDebugStack_OS_Package_3_15_1_1",
     "la eZ-FET de la LaunchPad de bajo nivel: un MSP430F5528 que ejecuta el firmware "
     "de TI (Bios/include/eZ_Fet*.h de la copia de la MSP Debug Stack de DIR), "
     "cableado por SBW al MSP430 de la placa; su USB va a un pty (--ezfet-pty) para "
     "la libmsp430 con el parche de herramientas/libmsp430"},
    {"--ezfet-pty", "valor", "texto", "/tmp/ttyEZFET", "", "", false, true, "/tmp/ttyEZFET",
     "el enlace del pty de la eZ-FET (Linux y macOS)"},
    {"--jtag", "valor", "texto", "", "", "", true, true, "u0=pines",
     "a donde va el JTAG de un ESP32-C3, como [ID=]VALOR: pines (MTMS-MTDO, como con "
     "EFUSE_DIS_USB_JTAG quemado: lo que piden --openocd, --cmsis-dap y --gdb) o usb (el "
     "USB-Serial-JTAG, de fabrica). Sin ID, de todos los que lo tienen"},
    {"--tlv", "valor", "texto", "", "", "", true, true, "u0=tlv.bin",
     "el TLV de una placa MSP432P4, como [ID=]FICHERO: los 4 KB de 0x0020_1000 "
     "volcados. Sin ID, de todos los que lo tienen"},
    {"--mcus", "accion", "", "", "", "", false, false, "",
     "la lista de los MCUs de la placa en XML -id, tipo y firmware-, para mcu-sim-gui"},
    {"--contenido", "valor", "texto", "", "", "", true, true, "u0=flash.hex",
     "el fichero Intel HEX de la memoria no volatil de un MCU o de una pieza, como "
     "ID=FICHERO (u0, U5, o N/u0 y N/U5 en un sistema): se carga al arrancar -antes "
     "del firmware- y se guarda al acabar. Si no existe, se crea. Manda sobre el "
     "contenido= del XML"},
    {"--memorias", "accion", "", "", "", "", false, false, "",
     "la lista de las memorias no volatiles de la placa en XML -id, tipo, que son y "
     "su contenido-, para mcu-sim-gui"},
    {"--swo", "valor", "texto", "", "", "", false, true, "tcp:3358",
     "a donde va la traza SWO de la sonda Xds110 de la placa: memoria, tcp:PUERTO, "
     "rfc2217:PUERTO o sus clientes"},
    {"--swo-bitrate", "valor", "numero", "", "bit/s", "", false, true, "1000000",
     "los bit/s de la traza SWO: los que programa el firmware en el TPIU"},
    {"--serie", "valor", "texto", "", "", "", true, true, "VCP=rfc2217:4000",
     "a donde da el PuenteSerie ID: ID=memoria, tcp:PUERTO, rfc2217:PUERTO, "
     "tcp-cliente:HOST:PUERTO o rfc2217-cliente:HOST:PUERTO"},
    {"--espera-terminal", "bandera", "", "", "", "", false, true, "",
     "no arranca el MCU hasta que haya un terminal en cada puente serie por red"},
    {"--tiempo-real", "valor_opcional", "numero", "1", "", "", false, false, "0.5",
     "frena la simulacion al reloj de pared. Con --gui el ritmo lo dice la ventana"},
    {"--gui", "valor_opcional", "texto", "localhost:3344", "", "", false, false,
     "localhost:3344", "habla con mcu-sim-gui. Con la ventana, la pone ella"},
    {"--exporta-piezas", "valor", "texto", "", "", "", false, false, "biblioteca/piezas",
     "escribe en la carpeta DIR, que tiene que existir, un TIPO.pieza.xml por cada "
     "tipo de componente: su ficha de --help como dato, para mcu-sim-build. No "
     "necesita placa"},
    {"--exporta-mcu", "valor", "texto", "", "", "", false, false, "STM32F446RE",
     "escribe por la salida, en XML, los pads que el MCU TIPO saca a su encapsulado "
     "y las funciones que el modelo simula en cada uno, para mcu-sim-build. No "
     "necesita placa"},
    {"--argumentos", "accion", "", "", "", "", false, false, "",
     "esta lista de opciones, en XML, para mcu-sim-gui"},
    {"--help", "accion", "", "", "", "", false, false, "",
     "la ayuda; con COMPONENTE, la de ese componente"},
    {"--licencia", "accion", "", "", "", "", false, false, "",
     "licencia, donde esta el fuente y el software ajeno que lleva"},
    {"--version", "accion", "", "", "", "", false, false, "",
     "la version; tambien -v"},
};

static int vuelca_argumentos() {
    using stm32::xml_escapa;
    std::string x = "<argumentos programa=\"mcu-sim\" version=\"" +
                    xml_escapa(VERSION_MCU_SIM) + "\">\n";
    x += "  <posicional nombre=\"placa\" tipo=\"fichero\" filtro=\"*.xml\" "
         "obligatorio=\"si\" ayuda=\"la placa -MCUs, nodos y componentes- o el sistema "
         "de placas enchufadas, en XML\"/>\n";
    x += "  <posicional nombre=\"firmware\" tipo=\"fichero\" filtro=\"*.bin\" "
         "obligatorio=\"no\" ayuda=\"la imagen binaria que se carga en la Flash; "
         "sin ella el nucleo se aparca en wfe\"/>\n";
    for (const OpcionCli& o : OPCIONES) {
        const bool es_mcu = std::string(o.nombre) == "--mcu";
        x += std::string("  <opcion nombre=\"") + o.nombre + "\" forma=\"" + o.forma + "\"";
        if (*o.tipo)     x += std::string(" tipo=\"") + o.tipo + "\"";
        const std::string om = o.omision;
        if (!om.empty()) x += " omision=\"" + xml_escapa(om) + "\"";
        if (*o.unidad)   x += std::string(" unidad=\"") + o.unidad + "\"";
        if (*o.grupo)    x += std::string(" grupo=\"") + o.grupo + "\"";
        if (o.repetible) x += " repetible=\"si\"";
        if (!o.con_gui)  x += " con_gui=\"no\"";
        if (*o.ejemplo)  x += " ejemplo=\"" + xml_escapa(o.ejemplo) + "\"";
        x += " ayuda=\"" + xml_escapa(o.ayuda) + "\"";
        if (!es_mcu) { x += "/>\n"; continue; }
        x += ">\n";
        for (const McuDesc& m : CatalogoMcu::todos())
            x += std::string("    <valor>") + xml_escapa(m.nombre) + "</valor>\n";
        x += "  </opcion>\n";
    }
    x += "</argumentos>\n";
    std::fputs(x.c_str(), stdout);
    return 0;
}

// `--mcus`: los MCUs de la placa o del sistema, como los declara el XML -con
// --mcu encima, como al montarla-, para que el dialogo de lanzamiento de
// mcu-sim-gui ponga una fila por chip con su firmware (su plan §42). Lee y no
// construye nada:
//
//   <mcus placa="placas/x.xml">
//     <mcu id="N/u0" tipo="STM32F446RE" firmware="verif/fw/x/x.bin"/>
//   </mcus>
//
// Un id vacio es el chip que pone --mcu en una placa sin <mcu>.
static int lista_mcus() {
    using stm32::xml_escapa;
    Netlist placa;
    std::string nombre;
    ContextoNomenclatura::g().pon_tipo_por_omision(g_tipo_mcu);
    const std::string e = placa_o_sistema_desde_fichero(placa, g_placa, &nombre);
    if (!e.empty()) {
        std::fprintf(stderr, "error de netlist: %s\n", e.c_str());
        return 1;
    }
    std::vector<DeclMcu> decls = placa.mcus();
    if (!g_tipo_mcu.empty() && decls.empty() && !placa.es_sistema()) {
        DeclMcu m;
        m.tipo = g_tipo_mcu;
        decls.push_back(m);
    } else if (!g_tipo_mcu.empty() && decls.size() == 1) {
        decls[0].tipo = g_tipo_mcu;
    }
    std::string x = "<mcus placa=\"" + xml_escapa(g_placa) + "\">\n";
    for (const DeclMcu& m : decls)
        x += "  <mcu id=\"" + xml_escapa(m.id) + "\" tipo=\"" + xml_escapa(mayus(m.tipo)) +
             "\" firmware=\"" + xml_escapa(m.firmware) + "\"/>\n";
    x += "</mcus>\n";
    std::fputs(x.c_str(), stdout);
    return 0;
}

// `--memorias`: las memorias no volatiles de la placa o del sistema, como las
// declara el XML, para que el dialogo de lanzamiento de mcu-sim-gui ponga una
// fila por memoria con su fichero `contenido` (common/memoria_nv.h). Las de
// los MCUs y las de las piezas que las tienen. Lee y no construye nada:
//
//   <memorias placa="placas/x.xml">
//     <memoria id="N/u0" tipo="STM32F446RE" clase="mcu" que="Flash" contenido=""/>
//     <memoria id="N/U5" tipo="I2cEeprom" clase="pieza" que="EEPROM" contenido="e.hex"/>
//   </memorias>
static std::string que_memoria_de_mcu(const std::string& tipo) {
    const std::string t = mayus(tipo);
    if (t.rfind("MSP432E4", 0) == 0) return "Flash, EEPROM, BOOTCFG, USER_REG, FMPRE y FMPPE";
    if (t.rfind("MSP432P4", 0) == 0) return "Flash, Flash de informacion, TLV y BSL";
    if (t.rfind("STM32F3", 0) == 0) return "Flash y bytes de opcion";
    return "Flash, OTP y bytes de opcion";
}
static std::string que_memoria_de_pieza(const std::string& tipo) {
    if (tipo == "I2cEeprom") return "EEPROM de 64 bytes";
    if (tipo == "SdCard")    return "tarjeta SD de 2 KB";
    if (tipo == "ExtNand")   return "NAND de 8 KB";
    return "memoria";
}
static int lista_memorias() {
    using stm32::xml_escapa;
    Netlist placa;
    std::string nombre;
    ContextoNomenclatura::g().pon_tipo_por_omision(g_tipo_mcu);
    const std::string e = placa_o_sistema_desde_fichero(placa, g_placa, &nombre);
    if (!e.empty()) {
        std::fprintf(stderr, "error de netlist: %s\n", e.c_str());
        return 1;
    }
    std::vector<DeclMcu> decls = placa.mcus();
    if (!g_tipo_mcu.empty() && decls.empty() && !placa.es_sistema()) {
        DeclMcu m;
        m.tipo = g_tipo_mcu;
        decls.push_back(m);
    } else if (!g_tipo_mcu.empty() && decls.size() == 1) {
        decls[0].tipo = g_tipo_mcu;
    }
    std::string x = "<memorias placa=\"" + xml_escapa(g_placa) + "\">\n";
    // Un chip sin id -el de --mcu en una placa sin <mcu>- es `u0` para
    // --contenido
    for (const DeclMcu& m : decls)
        x += "  <memoria id=\"" + xml_escapa(m.id.empty() ? std::string("u0") : m.id) + "\" tipo=\"" + xml_escapa(mayus(m.tipo)) +
             "\" clase=\"mcu\" que=\"" + que_memoria_de_mcu(m.tipo) + "\" contenido=\"" +
             xml_escapa(m.contenido) + "\"/>\n";
    for (const Instancia& i : placa.instancias()) {
        if (!stm32::es_memoria_nv(i.tipo)) continue;
        const auto c = i.params.find("contenido");
        x += "  <memoria id=\"" + xml_escapa(i.id) + "\" tipo=\"" + xml_escapa(i.tipo) +
             "\" clase=\"pieza\" que=\"" + que_memoria_de_pieza(i.tipo) + "\" contenido=\"" +
             xml_escapa(c == i.params.end() ? std::string() : c->second) + "\"/>\n";
    }
    x += "</memorias>\n";
    std::fputs(x.c_str(), stdout);
    return 0;
}

int sc_main(int argc, char** argv) {
    sc_report_handler::set_actions("rcc",   SC_WARNING, SC_DO_NOTHING);
    sc_report_handler::set_actions("flash", SC_WARNING, SC_DO_NOTHING);
    sc_report_handler::set_actions("pll",   SC_WARNING, SC_DO_NOTHING);
    // Los avisos por stderr, callados salvo con --verbose (common/verbosidad.h).
    // mcu-sim-gui pinta en rojo todo lo que llega por stderr, y entre tanto
    // aviso -lo no modelado de cada MCU, las erratas...- los errores de verdad
    // no se veian. Los errores salen siempre.
    stm32::verbose() = false;

    std::vector<std::string> libres;
    for (int i = 1; i < argc; ++i) {
        const std::string a = argv[i];
        if (a == "--valida") g_solo_valida = true;
        else if (a == "--netlist") g_solo_valida = g_netlist = true;
        else if (a == "--espera-terminal") g_espera_terminal = true;
        else if (a == "--ondas") g_ondas = true;
        else if (a == "--traza-gdb") g_traza_gdb = true;
        // `--vcd FICHERO`, `--sonda REF[:tipo[:umbral|banda]]` (repetible) y
        // `--sonda-periodo NS` (parts/grabador.h)
        else if (a == "--vcd" || a.rfind("--vcd=", 0) == 0 ||
                 a == "--sonda" || a.rfind("--sonda=", 0) == 0 ||
                 a == "--sonda-periodo" || a.rfind("--sonda-periodo=", 0) == 0) {
            const std::string op = a.substr(0, a.find('='));
            std::string v;
            if (a.size() > op.size()) v = a.substr(op.size() + 1);
            else if (i + 1 < argc && argv[i + 1][0] != '-') v = argv[++i];
            if (v.empty()) {
                std::fprintf(stderr, "%s: falta %s\n", op.c_str(),
                             op == "--vcd" ? "el fichero, como en --vcd ondas.vcd"
                             : op == "--sonda" ? "la sonda, como en --sonda PA5 o --sonda LD1.encendido"
                                               : "el periodo en ns, como en --sonda-periodo 1000");
                return 1;
            }
            if (op == "--vcd") g_vcd = v;
            else if (op == "--sonda") g_sondas.push_back(v);
            else {
                char* fin = nullptr;
                const double ns = std::strtod(v.c_str(), &fin);
                if (!fin || *fin || !(ns >= 1.0)) {
                    std::fprintf(stderr, "--sonda-periodo: '%s' no vale; es el periodo con que se "
                                 "muestrean las sondas de observable, en ns (1 como poco)\n", v.c_str());
                    return 1;
                }
                g_sonda_periodo_ns = ns;
            }
        }
        // `--buscar CARPETA`, repetible: las carpetas de búsqueda de placas y
        // sistemas, en orden (`CarpetasBusqueda`, parts/netlist_xml.h)
        else if (a == "--buscar" || a.rfind("--buscar=", 0) == 0) {
            std::string v;
            if (a.size() > 8) v = a.substr(9);
            else if (i + 1 < argc && argv[i + 1][0] != '-') v = argv[++i];
            if (v.empty()) {
                std::fprintf(stderr, "--buscar: falta la carpeta, como en --buscar mis_placas\n");
                return 1;
            }
            stm32::CarpetasBusqueda::g().carpetas.push_back(v);
        }
        else if (a == "--verbose") stm32::verbose() = true;
        else if (a == "--argumentos") return vuelca_argumentos();
        // `-v` y `--version`, como `mcu-sim-gui` (QCommandLineParser::
        // addVersionOption): el nombre y la version en una linea por la
        // salida estandar, y sale con 0. No necesita placa
        else if (a == "-v" || a == "--version") {
            std::printf("mcu-sim %s\n", VERSION_MCU_SIM);
            return 0;
        }
        // `--exporta-piezas DIR`: las fichas de la factoria como XML, una por
        // tipo, para la biblioteca de mcu-sim-build (parts/exporta_piezas.h,
        // fase B1 de doc/analisis_build.md). No necesita placa ni simula
        else if (a == "--exporta-piezas" || a.rfind("--exporta-piezas=", 0) == 0) {
            std::string dir;
            if (a.rfind("--exporta-piezas=", 0) == 0) dir = a.substr(17);
            else if (i + 1 < argc && argv[i + 1][0] != '-') dir = argv[++i];
            if (dir.empty()) {
                std::fprintf(stderr, "--exporta-piezas: falta la carpeta, como en "
                             "--exporta-piezas biblioteca/piezas\n");
                return 1;
            }
            unsigned n = 0;
            const std::string e = stm32::exporta_piezas(dir, &n);
            if (!e.empty()) {
                std::fprintf(stderr, "--exporta-piezas: %s\n", e.c_str());
                return 1;
            }
            std::printf("%u piezas en %s\n", n, dir.c_str());
            return 0;
        }
        // `--exporta-mcu TIPO`: lo que el modelo sabe de los pines de un chip
        // (top/exporta_mcu.h, fase B2 de doc/analisis_build.md). Construye el
        // chip y no simula
        else if (a == "--exporta-mcu" || a.rfind("--exporta-mcu=", 0) == 0) {
            std::string tipo;
            if (a.rfind("--exporta-mcu=", 0) == 0) tipo = a.substr(14);
            else if (i + 1 < argc && argv[i + 1][0] != '-') tipo = argv[++i];
            if (tipo.empty()) {
                std::fprintf(stderr, "--exporta-mcu: falta el tipo, como en --exporta-mcu "
                             "STM32F446RE. Los que hay: %s\n", tipos_como_texto().c_str());
                return 1;
            }
            std::string x;
            const std::string e = stm32::exporta_mcu(tipo, x);
            if (!e.empty()) {
                std::fprintf(stderr, "--exporta-mcu: %s\n", e.c_str());
                return 1;
            }
            std::fputs(x.c_str(), stdout);
            return 0;
        }
        else if (a == "--mcus") g_lista_mcus = true;
        else if (a == "--memorias") g_lista_memorias = true;
        // `--contenido ID=FICHERO`: como --firmware, con el id de un MCU o de
        // una pieza con memoria no volatil
        else if (a == "--contenido" || a.rfind("--contenido=", 0) == 0) {
            std::string v;
            if (a.rfind("--contenido=", 0) == 0) v = a.substr(12);
            else if (i + 1 < argc && argv[i + 1][0] != '-') v = argv[++i];
            const size_t igual = v.find('=');
            if (igual == std::string::npos || igual == 0 || igual + 1 == v.size()) {
                std::fprintf(stderr, "--contenido: hace falta ID=FICHERO, como en "
                             "--contenido N/u0=flash.hex o --contenido U5=eeprom.hex\n");
                return 1;
            }
            g_contenidos.emplace_back(v.substr(0, igual), v.substr(igual + 1));
        }
        // `--firmware ID=FICHERO`, `--firmware=ID=FICHERO`; el id es el del
        // <mcu> -`u0`, o `N/u0` en un sistema- y lo demas, el fichero
        else if (a == "--firmware" || a.rfind("--firmware=", 0) == 0) {
            std::string v;
            if (a.rfind("--firmware=", 0) == 0) v = a.substr(11);
            else if (i + 1 < argc && argv[i + 1][0] != '-') v = argv[++i];
            const size_t igual = v.find('=');
            if (igual == std::string::npos || igual == 0 || igual + 1 == v.size()) {
                std::fprintf(stderr, "--firmware: hace falta ID=FICHERO, como en "
                             "--firmware N/u0=mi_programa.bin\n");
                return 1;
            }
            g_firmwares.emplace_back(v.substr(0, igual), v.substr(igual + 1));
        }
        // `--rom [ID=]VALOR` y `--tlv [ID=]FICHERO`, con o sin igual detras
        // de la opcion. Lo que va antes del primer igual es un id si no lleva
        // ni '.', ni '\', ni ':' -un fichero o una ruta de Windows si los
        // llevan; `N/u0`, el id de un sistema, no-. Que exista se mira luego.
        else if (a == "--rom" || a.rfind("--rom=", 0) == 0 ||
                 a == "--tlv" || a.rfind("--tlv=", 0) == 0 ||
                 a == "--bsl" || a.rfind("--bsl=", 0) == 0 ||
                 a == "--eth" || a.rfind("--eth=", 0) == 0 ||
                 a == "--usb" || a.rfind("--usb=", 0) == 0 ||
                 a == "--jtag" || a.rfind("--jtag=", 0) == 0) {
            const char c = a[2];
            const bool es_rom = c == 'r';
            const char* op = c == 'r' ? "--rom" : c == 't' ? "--tlv" : c == 'b' ? "--bsl" : c == 'e' ? "--eth"
                           : c == 'j' ? "--jtag" : "--usb";
            const size_t lop = std::strlen(op);
            std::string v;
            if (a.size() > lop && a[lop] == '=') v = a.substr(lop + 1);
            else if (i + 1 < argc && argv[i + 1][0] != '-') v = argv[++i];
            if (v.empty()) {
                std::fprintf(stderr, "%s: hace falta [ID=]%s, como en %s u0=%s\n",
                             op, es_rom || c == 'b' || c == 'e' || c == 'j' ? "VALOR" : c == 'u' ? "DESTINO" : "FICHERO",
                             op, es_rom ? "ninguna" : c == 'b' ? "ninguno" : c == 'e' ? "qemu:5555" : c == 'j' ? "pines"
                                 : c == 'u' ? "rfc2217:3356" : "tlv.bin");
                return 1;
            }
            std::string id;
            const size_t igual = v.find('=');
            if (igual != std::string::npos && igual > 0 &&
                v.find_first_of(".\\:", 0) > igual) {
                id = v.substr(0, igual);
                v = v.substr(igual + 1);
            }
            (c == 'r' ? g_roms : c == 't' ? g_tlvs : c == 'b' ? g_bsls : c == 'e' ? g_eths
             : c == 'j' ? g_jtags : g_usbs).emplace_back(id, v);
        }
        // `--sin-firmware`, todos los chips; `--sin-firmware=ID`, ese. Solo con
        // igual: detras puede ir la placa, que no es un id
        else if (a == "--sin-firmware") g_sin_firmware_todos = true;
        else if (a.rfind("--sin-firmware=", 0) == 0) {
            const std::string id = a.substr(15);
            if (id.empty()) {
                std::fprintf(stderr, "--sin-firmware=: falta el id del MCU; sin "
                             "igual es para todos\n");
                return 1;
            }
            g_sin_firmware.push_back(id);
        }
        else if (a == "--restore-otp") g_restore_otp_todos = true;
        else if (a.rfind("--restore-otp=", 0) == 0) {
            const std::string id = a.substr(14);
            if (id.empty()) {
                std::fprintf(stderr, "--restore-otp=: falta el id del MCU; sin igual es "
                             "para todos los que tienen contenido\n");
                return 1;
            }
            g_restore_otp.push_back(id);
        }
        else if (a == "--restore-rdp") g_restore_rdp_todos = true;
        else if (a.rfind("--restore-rdp=", 0) == 0) {
            const std::string id = a.substr(14);
            if (id.empty()) {
                std::fprintf(stderr, "--restore-rdp=: falta el id del MCU; sin igual es "
                             "para todos\n");
                return 1;
            }
            g_restore_rdp.push_back(id);
        }
        else if (a == "--mcu" && i + 1 < argc) g_tipo_mcu = mayus(argv[++i]);
        else if (a.rfind("--mcu=", 0) == 0)    g_tipo_mcu = mayus(a.substr(6));
        else if (a == "--tiempo-real") g_tiempo_real = 1.0;
        else if (a.rfind("--tiempo-real=", 0) == 0)
            g_tiempo_real = std::atof(a.c_str() + 14);
        // El tiempo simulado SÍ es global: hay un solo reloj de simulación por
        // muchos chips que haya. Como argumento posicional va detrás del
        // firmware, y con varios MCUs el firmware ya no se pone ahí; de ahí
        // esta forma con nombre, que es la única utilizable entonces.
        else if (a.rfind("--ms=", 0) == 0) { g_ms = std::atof(a.c_str() + 5); g_ms_dado = true; }
        else if (a == "--gdb")     g_gdb_modo = "pines";
        else if (a == "--gdb-dap") g_gdb_modo = "dap";
        else if (a == "--openocd") g_gdb_modo = "openocd";
        else if (a == "--cmsis-dap") g_gdb_modo = "cmsis-dap";
        else if (a == "--flash-rapida") g_flash_rapida = true;
        else if (a == "--ezfet-imagenes" && i + 1 < argc) g_ezfet_dir = argv[++i];
        else if (a.rfind("--ezfet-imagenes=", 0) == 0) g_ezfet_dir = a.substr(17);
        else if (a == "--ezfet-pty" && i + 1 < argc) g_ezfet_pty = argv[++i];
        else if (a.rfind("--ezfet-pty=", 0) == 0) g_ezfet_pty = a.substr(12);
        else if (a == "--stopped-core-stops-sim") g_congela = true;
        else if (a.rfind("--port=", 0) == 0) {
            g_gdb_puerto = unsigned(std::atoi(a.c_str() + 7));
            g_puerto_dado = true;
        }
        // `--gui`, `--gui host:puerto` y `--gui=host:puerto`. Lo que sigue se
        // toma como destino solo si NO empieza por guion: asi `--gui --ondas`
        // sigue siendo la ventana por omision y las ondas, y no un host
        // llamado `--ondas`. Es la misma regla que ya usa `--help`.
        else if (a == "--gui" || a.rfind("--gui=", 0) == 0) {
            std::string dest;
            if (a.rfind("--gui=", 0) == 0) dest = a.substr(6);
            else if (i + 1 < argc && argv[i + 1][0] != '-') dest = argv[++i];
            g_gui = stm32::gui::parsea(dest);
            if (!g_gui.valido) {
                std::fprintf(stderr, "--gui: %s\n", g_gui.error.c_str());
                return 1;
            }
            g_gui_pedida = true;
        }
        // `--serie ID=DESTINO` y `--serie=ID=DESTINO`, tantas veces como
        // puentes. La SINTAXIS se comprueba aqui, en cuanto se lee, como la de
        // `--gui`; que el puente exista y que su puerto este libre se
        // comprueba al leer la placa, que es cuando se sabe.
        else if (a == "--swo" || a.rfind("--swo=", 0) == 0) {
            if (a.rfind("--swo=", 0) == 0) g_swo = a.substr(6);
            else if (i + 1 < argc && argv[i + 1][0] != '-') g_swo = argv[++i];
            if (g_swo.empty()) {
                std::fprintf(stderr, "--swo: falta el destino de la traza: memoria, tcp:PUERTO, "
                             "rfc2217:PUERTO...\n");
                return 1;
            }
        }
        else if (a.rfind("--swo-bitrate=", 0) == 0) {
            g_swo_bitrate = std::atof(a.c_str() + 14);
            if (g_swo_bitrate < 100.0 || g_swo_bitrate > 50e6) {
                std::fprintf(stderr, "--swo-bitrate: %s no vale (de 100 a 50000000 bit/s)\n",
                             a.c_str() + 14);
                return 1;
            }
        }
        else if (a == "--serie" || a.rfind("--serie=", 0) == 0) {
            std::string v;
            if (a.rfind("--serie=", 0) == 0) v = a.substr(8);
            else if (i + 1 < argc && argv[i + 1][0] != '-') v = argv[++i];
            if (v.empty()) {
                std::fprintf(stderr, "--serie: falta ID=DESTINO, como en "
                             "--serie VCP=rfc2217:%u\n",
                             stm32::serie::PUERTO_OMISION);
                return 1;
            }
            const stm32::serie::Asignacion as = stm32::serie::parsea_asignacion(v);
            if (!as.valido) {
                std::fprintf(stderr, "--serie: %s\n", as.error.c_str());
                return 1;
            }
            g_serie.push_back(as);
        } else if (a == "--licencia" || a == "--licencias") {
            // POR QUE ESTO ES UNA OPCION Y NO SOLO UN FICHERO SUELTO.
            //
            // Dos obligaciones distintas se cumplen con el mismo parrafo. La
            // seccion 4 de la Apache-2.0 -SystemC va enlazada ESTATICAMENTE en
            // los paquetes de Linux y de Windows- admite trasladar las
            // atribuciones «within a display generated by the Derivative
            // Works». Y la seccion 13 de la AGPL pide que quien use el programa
            // POR UNA RED pueda llegar al codigo fuente; un aviso que el propio
            // programa imprime viaja con el aunque el fichero de licencia se
            // quede por el camino, que es justo lo que pasa cuando alguien
            // copia solo el ejecutable.
            std::printf(
                "mcu-sim - modelo SystemC de microcontroladores STM32\n"
                "Copyright (C) 2026 %s\n"
                "\n"
                "Este programa es software libre: puedes redistribuirlo y/o\n"
                "modificarlo bajo los terminos de la GNU Affero General Public\n"
                "License, version 3, publicada por la Free Software Foundation.\n"
                "\n"
                "Se distribuye con la esperanza de que sea util, pero SIN NINGUNA\n"
                "GARANTIA; ni siquiera la garantia implicita de COMERCIABILIDAD o\n"
                "IDONEIDAD PARA UN PROPOSITO PARTICULAR. La licencia completa esta\n"
                "en el fichero LICENSE y en https://www.gnu.org/licenses/\n"
                "\n"
                "EL CODIGO FUENTE de esta copia esta en:\n"
                "  https://github.com/prodrig/mcu-sim\n"
                "\n"
                "Si ofreces este programa A TRAVES DE UNA RED, la seccion 13 de la\n"
                "AGPL te obliga a dar acceso al fuente de TU version a quien lo use.\n"
                "\n"
                "SOFTWARE DE TERCEROS\n"
                "  SystemC            Apache-2.0, Accellera Systems Initiative.\n"
                "                     Atribuciones completas en su NOTICE, que\n"
                "                     viaja en los paquetes que la llevan dentro.\n"
                "  CMSIS y cabeceras de dispositivo de ST     Apache-2.0 / BSD-3.\n"
                "  CoreMark           EEMBC, Apache-2.0.\n"
                "  libstdc++, libgcc  GPLv3 CON la GCC Runtime Library Exception,\n"
                "                     que es la que permite enlazarlas de forma\n"
                "                     estatica sin arrastrar sus condiciones.\n"
                "\n"
                "El inventario completo, y que parte viaja en cada paquete, esta en\n"
                "TERCEROS.md.\n",
                TITULAR_COPYRIGHT);
            return 0;
        } else if (a == "-h" || a == "--help" || a.rfind("--help=", 0) == 0) {
            // `--help COMPONENTE` y `--help=COMPONENTE`. Lo que sigue se toma
            // como nombre de pieza solo si no empieza por guion: así
            // `sim --help --valida` sigue siendo la ayuda general y no un
            // componente llamado `--valida`.
            std::string que;
            if (a.rfind("--help=", 0) == 0) que = a.substr(7);
            else if (i + 1 < argc && argv[i + 1][0] != '-') que = argv[++i];
            if (!que.empty()) return ayuda_de_componente(que);
            std::printf(
                "uso: sim placa.xml [firmware.bin] [ms]\n"
                "     sim --help perfiles        los perfiles de conector (perfil=)\n"
                "     sim placa.xml --valida     solo comprueba la placa\n"
                "     sim placa.xml --netlist    lo mismo, y cada nodo electrico\n"
                "                                con lo que toca\n"
                "     sim placa.xml --ondas      con la onda cuadrada de los relojes\n"
                "     sim placa.xml --gdb        stub de GDB por los pines SWD\n"
                "     sim placa.xml --gdb-dap    stub de GDB contra el DAP\n"
                "     sim placa.xml --openocd    sonda SWD para OpenOCD por\n"
                "                                remote_bitbang (puerto 3335)\n"
                "     sim placa.xml --cmsis-dap  sonda CMSIS-DAP por TCP para\n"
                "                                OpenOCD (puerto 4441)\n"
                "     sim placa.xml --port=3333  puerto TCP del stub\n"
                "     sim placa.xml --traza-gdb  imprime cada paquete RSP recibido\n"
                "     sim placa.xml --gui[=host:puerto]  habla con mcu-sim-gui\n"
                "                                (por omision localhost:%u): le\n"
                "                                manda la placa y no simula hasta\n"
                "                                que la ventana diga 'arranca'.\n"
                "                                El ritmo, la pausa y parar los\n"
                "                                lleva la ventana; sin [ms] en la\n"
                "                                linea de ordenes no hay fin.\n"
                "                                Con --valida, solo le manda la\n"
                "                                placa. Sin la GUI escuchando, sale\n"
                "                                con codigo 2\n"
                "     sim placa.xml --tiempo-real  frena la simulacion al reloj de\n"
                "                                pared (=0.5 a mitad de velocidad)\n"
                "     sim placa.xml --flash-rapida  los tiempos de la Flash SPI de\n"
                "                                un ESP32-C3 al 1 %%: para OpenOCD y\n"
                "                                esptool, con plazos de reloj de pared\n"
                "     sim placa.xml --jtag [ID=]VALOR  el JTAG de un ESP32-C3: pines\n"
                "                                (MTMS-MTDO) o usb (USB-Serial-JTAG)\n"
                "     sim placa.xml --stopped-core-stops-sim  con un nucleo parado\n"
                "                                por la depuracion (de cualquier MCU),\n"
                "                                el tiempo simulado se detiene: ni\n"
                "                                perifericos ni piezas avanzan\n"
                "     sim placa.xml --serie ID=DESTINO  a donde da el PuenteSerie ID:\n"
                "                                memoria, tcp:PUERTO, rfc2217:PUERTO,\n"
                "                                tcp-cliente:HOST:PUERTO o\n"
                "                                rfc2217-cliente:HOST:PUERTO\n"
                "                                (manda sobre su host= del XML)\n"
                "     sim placa.xml --espera-terminal  no arranca el MCU hasta que\n"
                "                                haya un terminal en cada puente\n"
                "                                serie por red: asi se ve el saludo\n"
                "                                (doc/puente_serie.md)\n"
                "     sim placa.xml --swo DESTINO  la traza SWO de la sonda Xds110\n"
                "                                (LaunchPad MSP432): memoria, tcp:..,\n"
                "                                rfc2217:.. como --serie\n"
                "     sim placa.xml --swo-bitrate=N  bit/s del SWO (1000000)\n"
                "     sim placa.xml --mcu TIPO   el MCU de la placa: lo pone si el XML\n"
                "                                no declara ninguno y manda sobre el\n"
                "                                tipo si declara uno. Sin <mcu> ni\n"
                "                                --mcu la placa va sin MCU\n"
                "     sim placa.xml --firmware ID=FICHERO  el firmware del MCU ID\n"
                "                                (u0, o N/u0 en un sistema), tambien\n"
                "                                con varios MCUs; manda sobre su\n"
                "                                firmware= del XML. Una vez por chip\n"
                "     sim placa.xml --sin-firmware[=ID]  ese MCU -sin ID, todos- sin\n"
                "                                firmware, aunque el XML diga uno: el\n"
                "                                nucleo se aparca en wfe (un MSP432E4\n"
                "                                con ROM: Flash en blanco, y arranca\n"
                "                                el cargador serie de la ROM)\n"
                "     sim placa.xml --restore-otp[=ID]  la OTP de ese STM32F4 -sin ID,\n"
                "                                todos los que tienen contenido- a la de\n"
                "                                fabrica tras cargarlo, bloqueos incluidos\n"
                "     sim placa.xml --restore-rdp[=ID]  el RDP de ese STM32 -sin ID,\n"
                "                                todos- a su valor de fabrica tras cargar\n"
                "                                su contenido, aunque este en el nivel 2\n"
                "                                y sin borrar la Flash\n"
                "     sim placa.xml --rom [ID=]VALOR  la ROM de DriverLib de un\n"
                "                                MSP432P4 o E4: r1 (la sustituta, por\n"
                "                                omision), ninguna, o la de TI: un\n"
                "                                volcado de la ventana (0x0200_0000\n"
                "                                en el P4, 0x0100_0000 en el E4) o un\n"
                "                                ELF. Sin ID, de todos\n"
                "     sim placa.xml --bsl [ID=]VALOR  el BSL de un MSP432P4: b1 (el\n"
                "                                sustituto, por omision), ninguno, o\n"
                "                                el de TI (BSL432_MSP432P401.txt u\n"
                "                                .out). Con la Flash en blanco el\n"
                "                                chip arranca en el. Sin ID, de todos\n"
                "     sim placa.xml --eth [ID=]DESTINO  el Ethernet de un MSP432E4: memoria,\n"
                "                                qemu:PUERTO (tramas por TCP con el\n"
                "                                protocolo de QEMU, el de gvproxy) o\n"
                "                                qemu-cliente:HOST:PUERTO; y\n"
                "                                ,pcap=FICHERO guarda lo que pasa\n"
                "     sim placa.xml --usb [ID=]DESTINO  el USB de un MSP432E4 o un F303 como\n"
                "                                dispositivo CDC-ACM, hasta un puerto\n"
                "                                serie: rfc2217:PUERTO, tcp:PUERTO,\n"
                "                                sus -cliente:HOST:PUERTO o memoria\n"
                "     sim placa.xml --ezfet-imagenes DIR  la eZ-FET de una LaunchPad de\n"
                "                                MSP430: un F5528 con el firmware de TI\n"
                "                                (de la MSP Debug Stack de DIR) por SBW\n"
                "                                al MSP430; su USB, a un pty para la\n"
                "                                libmsp430 (--ezfet-pty ENLACE, por\n"
                "                                omision /tmp/ttyEZFET; Linux y macOS)\n"
                "     sim placa.xml --tlv [ID=]FICHERO  el TLV de una placa MSP432P4\n"
                "                                (los 4 KB de 0x0020_1000): el DCO\n"
                "                                sigue sus calibraciones\n"
                "     sim placa.xml --mcus       la lista de sus MCUs en XML -id, tipo\n"
                "                                y firmware-, para mcu-sim-gui\n"
                "     sim placa.xml --contenido ID=FICHERO  la memoria no volatil\n"
                "                                del MCU o de la pieza ID -su Flash, una\n"
                "                                EEPROM- en Intel HEX: se carga al\n"
                "                                arrancar y se guarda al acabar (tambien\n"
                "                                con Ctrl-C); si no existe, se crea.\n"
                "                                Manda sobre su contenido= del XML\n"
                "     sim placa.xml --memorias   la lista de sus memorias no volatiles\n"
                "                                en XML, para mcu-sim-gui\n"
                "     sim placa.xml --ms=2       tiempo simulado (global: hay un\n"
                "                                solo reloj por muchos chips)\n"
                "     sim placa.xml --vcd ondas.vcd --sonda PA5 --sonda LD1.encendido\n"
                "                                graba cada cambio de esas sondas en un\n"
                "                                fichero de ondas (GTKWave, PulseView):\n"
                "                                un nodo, digital -umbral 1,65 V- o con\n"
                "                                :analogica -con :analogica:0.01, sin lo\n"
                "                                que se mueva menos de 10 mV-; o lo que\n"
                "                                deja ver una pieza, muestreado cada\n"
                "                                --sonda-periodo ns (1000)\n"
                "     sim mi_sistema --buscar mis_placas --buscar placas\n"
                "                                busca la placa o el sistema, y el\n"
                "                                fichero= de cada <placa> del sistema,\n"
                "                                junto a el y luego en esas carpetas, en\n"
                "                                orden: con dos del mismo nombre, el de\n"
                "                                la primera. Detras, MCU_SIM_BUSCAR\n"
                "                                (separadas por ':'; ';' en Windows)\n"
                "     sim placa.xml --verbose    con los avisos por la consola (stderr):\n"
                "                                lo declarado y no modelado de cada MCU\n"
                "                                ([ojo]), las erratas, los conflictos\n"
                "                                electricos que no paran la simulacion...\n"
                "                                Sin ella solo salen los errores\n"
                "     sim --argumentos           estas opciones en XML, para que\n"
                "                                mcu-sim-gui construya su dialogo\n"
                "     sim --help COMPONENTE      que hace ese componente y que\n"
                "                                atributos admite en el XML\n"
                "     sim --exporta-piezas DIR   la ficha de cada componente como\n"
                "                                DIR/TIPO.pieza.xml, para mcu-sim-build\n"
                "     sim --exporta-mcu TIPO     los pads de ese MCU y lo que el modelo\n"
                "                                simula en cada uno, en XML\n"
                "     sim -v, --version          la version\n"
                "     sim --licencia             licencia de mcu-sim (AGPLv3), donde\n"
                "                                esta el fuente y el software ajeno\n"
                "                                que lleva dentro\n"
                "\n"
                "Por omision simula 100 ms y para. Para que NO termine hasta que lo\n"
                "digas tu, pide un stub: con un puerto escuchando la simulacion corre\n"
                "indefinidamente y se sale con Ctrl-C. No hace falta que GDB llegue a\n"
                "conectarse. A cambio no se imprime el informe final de los LEDs, que\n"
                "sale al acabar la ventana de --ms.\n"
                "\n"
                "La placa se describe en XML: MCUs, nodos, componentes y conexiones.\n"
                "Varias placas enchufadas entre si son un <sistema>: cada <placa>\n"
                "con su id -de su fichero o escrita dentro-, y lo que las une con\n"
                "<acopla a=\"A/CN9\" b=\"B/J9\"/> (dos Conector, pin a pin, o en\n"
                "espejo) y <hilo a=\"A/CN9.2\" b=\"B/J9.1\"/>. Todo lo de la placa\n"
                "A se nombra A/...: A/LD2, A/u0.PA5. Vease doc/parts.md, 2.5.\n"
                "\n"
                "Con un solo MCU (de <mcu> o de --mcu) estos argumentos valen y\n"
                "mandan sobre lo que diga el XML. Con dos o mas, cada chip lleva lo\n"
                "suyo en su <mcu ... firmware= depuracion= puerto_gdb=> y un\n"
                "argumento global se rechaza, porque ya no dice a cual; el firmware\n"
                "se puede cambiar chip a chip con --firmware y --sin-firmware.\n"
                "\n"
                "Los MCUs que se saben construir son:\n  %s\n"
                "\n"
                "Los tipos de componente que se saben construir son:\n  %s\n"
                "\n"
                "Cada uno se explica solo: `sim --help Led` cuenta lo que hace un\n"
                "LED y que atributos admite. El catalogo completo, con tablas y\n"
                "ejemplos, esta en doc/parts.md.\n",
                unsigned(mcusim::proto::PUERTO_OMISION),
                tipos_como_texto().c_str(),
                Fabrica::tipos_como_texto().c_str());
            // Si alguna pieza se ha registrado sin explicarse, que se sepa
            // aquí y no el día que alguien la busque. No debería pasar -la
            // macro exige la ayuda- y la suite lo comprueba (T126).
            const std::vector<std::string> mudas = Fabrica::sin_documentar();
            if (!mudas.empty()) {
                std::string s;
                for (const std::string& t : mudas) {
                    if (!s.empty()) s += ", ";
                    s += t;
                }
                std::fprintf(stderr,
                    "\nAVISO: estos componentes se registraron sin ayuda y "
                    "`--help` no sabra\nque decir de ellos: %s\n"
                    "Se arregla en su entrada de src/parts/netlist_parts.h.\n",
                    s.c_str());
            }
            return 0;
        } else if (a.size() > 1 && a[0] == '-') {
            // Una opcion que no existe NO es un posicional. Antes de la fase 7
            // de mcu-sim-gui `--no-existe` se tomaba en silencio por el nombre
            // del firmware -y con la placa declarando el suyo, ni se notaba-;
            // con un dialogo donde se escriben argumentos a mano, una errata
            // tiene que decirse. Lo encontro `make gui-argumentos`.
            std::fprintf(stderr, "opcion desconocida: '%s' (sim --help las "
                                 "enumera)\n", a.c_str());
            return 1;
        } else libres.push_back(a);
    }
    if (libres.empty()) {
        std::fprintf(stderr, "uso: sim placa.xml [firmware.bin] [ms]\n");
        return 1;
    }
    g_placa = libres[0];
    // Una placa que no está donde se dice se busca en las carpetas de búsqueda
    // (y sin .xml, con él): `mcu-sim nucleo_f446re_tft --buscar placas`
    if (!stm32::hay_fichero(g_placa)) {
        std::vector<std::string> buscadas;
        const std::string r = stm32::busca_placa(g_placa, std::string(), &buscadas);
        if (!r.empty()) g_placa = r;
        else if (!stm32::CarpetasBusqueda::g().todas().empty()) {
            std::fprintf(stderr, "%s: no esta; se ha buscado en %s\n", g_placa.c_str(),
                         stm32::donde_se_busco(buscadas).c_str());
            return 1;
        }
    }
    if (g_lista_mcus) return lista_mcus();
    if (g_lista_memorias) return lista_memorias();
    if (libres.size() > 1) g_img = libres[1];
    if (libres.size() > 2) { g_ms = std::atof(libres[2].c_str()); g_ms_dado = true; }

    // --- La ventana ----------------------------------------------------------
    // Se avisa ANTES de conectarse si no es la propia maquina: el enlace no
    // esta autenticado. Se permite -hace falta para una GUI en otra maquina-,
    // pero no en silencio (doc/protocolo.md §1).
    if (g_gui_pedida) {
        if (!stm32::gui::es_bucle_local(g_gui.host))
            std::fprintf(stderr,
                "AVISO: '%s' no es la propia maquina. Este enlace NO esta\n"
                "       autenticado: quien lo alcance podra ver el estado de la\n"
                "       simulacion y accionar sus mandos. Los servidores de GDB\n"
                "       de este programa solo escuchan en bucle local por esto\n"
                "       mismo.\n", g_gui.host.c_str());
    }

    // EL RELOJ DE WINDOWS, A 1 ms. Sin pedirlo, Windows no despierta a un
    // proceso dormido antes de su tic, unos 15,6 ms, y el freno de tiempo real
    // duerme en rodajas de 1 ms (`espera`): cada `sleep_for` se pasaba de
    // largo hasta quince veces. El ritmo medio lo salvaba el ancla, pero cada
    // paquete de GDB -que el stub atiende entre rodaja y rodaja- esperaba esos
    // 15 ms, y un IDE que refresca sus vistas con cien paquetes por paso
    // tardaba segundos en cada uno. Solo con freno -o con la ventana, que
    // pone el ritmo-; el sistema lo devuelve al acabar el proceso.
#if defined(_WIN32)
    if (g_tiempo_real > 0.0 || g_gui_pedida) ::timeBeginPeriod(1);
#endif
    Sim s("sim");
    stm32::gui::ClienteGui cliente;
    std::unique_ptr<stm32::gui::CanalGui> canal;
    if (g_gui_pedida) {
        const int r = saluda_gui(s, cliente, canal, argc, argv);
        if (r >= 0) return r;
    }
    sc_start();
    // El fichero de ondas, cerrado con su instante final
    s.cierra_ondas();
    // Las memorias con `contenido`, a sus ficheros: antes de despedirse de la
    // ventana, que puede lanzar otra simulacion en cuanto lo sepa
    s.guarda_memorias();
    // Se acabo la ventana: se le dice a la GUI, con lo que quedara pendiente
    // -avisos, instantaneas, un T_ESTADO final- y el instante en que se acabo.
    // Si la GUI ya no esta, no pasa nada. Desde la fase 6, tambien puede ser
    // que la ventana dijera T_PARA en marcha: entonces el resumen no lo ha
    // dicho `run()`, y el motivo es M_PARA.
    if (g_enlace && g_enlace->parada()) {
        std::printf("gui: la ventana pidio parar en t = %.3f ms\n",
                    sc_time_stamp().to_seconds() * 1e3);
        s.informe();
        g_enlace->termina(mcusim::proto::M_PARA, 0);
        g_enlace = nullptr;
    } else if (g_enlace && g_sin_fin) {
        // Sin fin solo se acaba asi: la ventana se fue y el enlace paro
        s.informe();
        g_enlace->termina(mcusim::proto::M_VENTANA, 0);
        g_enlace = nullptr;
    } else if (g_enlace) {
        g_enlace->termina(mcusim::proto::M_VENTANA, 0);
        g_enlace = nullptr;
    } else if (g_cliente) {
        g_cliente->fin(mcusim::proto::M_VENTANA, 0, ahora_ns());
        g_cliente = nullptr;
    }
    return 0;
}
