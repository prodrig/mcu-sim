// =============================================================================
// netlist_parts.h — El CATÁLOGO de piezas: qué sabe construir la factoría
//
// (Escrito en el paso 2 con los creadores puestos a mano; reescrito en el paso 3
//  sobre la factoría, que era lo previsto. `netlist.h` no se tocó.)
//
// `netlist.h` sabe de nodos, instancias y conexiones y no conoce ni una sola
// clase de pieza: es la máquina. Este fichero es la otra mitad, la que sabe que
// un `Led` se construye con un nodo y un `CanTransceiver` con dos nodos y una
// referencia a otra instancia. Tiene dos partes:
//
//   EL REGISTRO DE LA FACTORÍA. Una entrada por tipo, con la macro de
//   auto-registro. Es el único sitio del proyecto donde una cadena escrita por
//   una persona se convierte en un objeto. A un creador le da igual de dónde
//   venga la declaración: la instancia es la misma estructura la escriba un
//   ayudante de aquí abajo o la lea el lector de XML.
//
//   Cada entrada lleva además SU AYUDA, en la misma llamada: lo que responde
//   `sim --help Led`. Va ahí y no en una tabla aparte porque una tabla aparte
//   se queda vieja —se añade un parámetro al creador y nadie se acuerda de la
//   tabla— y una ayuda que miente es peor que ninguna. Aquí no hay dos sitios
//   que puedan discrepar: hay uno, y la macro no deja registrar sin él.
//
//   LOS AYUDANTES TIPADOS. Ya no construyen: declaran terminales, parámetros y
//   referencias. Siguen valiendo la pena porque el compilador comprueba lo que
//   un fichero no puede — que el terminal se llame "anodo" y no "anode".
// =============================================================================
#ifndef STM32_PARTS_NETLIST_PARTS_H
#define STM32_PARTS_NETLIST_PARTS_H

#include "netlist.h"
#include "part_factory.h"
#include "ext_parts.h"
#include "puente_serie.h"
#include "tft_st7735.h"
#include "boosterpack.h"
#include "servo.h"
#include "motor_cc.h"
#include "puente_h.h"
#include "motor_pap.h"
#include "driver_pap.h"
#include "potencia.h"
#include "motor_bldc.h"
#include "controlador_motor.h"
#include "transmision.h"
#include "maquina.h"
#include "jumper_quitable.h"
#include "pieza.h"
#include "bus_potencia.h"
#include "mems_st.h"
#include "xds110.h"
#include "spi_flash.h"
#include "sd_spi.h"
#include "auto_reset_esp.h"
#include "ws2812.h"
#include "lcd_fh1138p.h"
#include "fotodiodo.h"
#include "tmp235.h"
#include "logica.h"

namespace stm32 {


// Los nodos de un bus indexado: d0, d1, d2... hasta que falte uno.
inline std::vector<analog_net_if*> nets_bus(const Instancia& d, NodeMap& n,
                                            const char* pref) {
    std::vector<analog_net_if*> v;
    char t[24];
    const unsigned k = d.n_indexados(pref);
    for (unsigned i = 0; i < k; ++i) {
        std::snprintf(t, sizeof t, "%s%u", pref, i);
        v.push_back(&n[d.nodo_de(t)]);
    }
    return v;
}

inline Instancia& conecta(Instancia& i, std::initializer_list<Conexion> pines) {
    for (const Conexion& c : pines) i.pin(c.pin.c_str(), c.nodo);
    return i;
}

// ---------------------------------------------------------------------------
// EL REGISTRO DE LA FACTORÍA
//
// Aquí es donde una cadena se convierte en un objeto, y es el único sitio del
// proyecto donde eso pasa. Cada entrada recibe la instancia ya declarada -sus
// terminales, sus parámetros y sus referencias- y monta la pieza con ella.
//
// Nótese que ninguno de estos creadores sabe de dónde viene la declaración. Da
// exactamente igual que la haya escrito un ayudante tipado de más abajo o que
// venga de un fichero XML: la instancia es la misma estructura, y por eso el
// lector del paso 3 no necesitó ni una línea nueva aquí.
// ---------------------------------------------------------------------------

REGISTRA_PARTE(Led,
    Ayuda("Diodo con su resistencia en serie. NO ES LINEAL: mientras la "
          "tension aplicada no supera vf no conduce, y se modela con dos "
          "estados -conduciendo, con equivalente {vf, r}, o en corte, en alta "
          "impedancia- reevaluados cada vez que cambia la tension del pin.")
      .ejemplo("<componente tipo=\"Led\" id=\"LD4\" a_vss=\"si\" vf=\"2.0\" r=\"680\">\n"
               "  <pin nombre=\"anodo\" nodo=\"PD12\"/>\n"
               "</componente>")
      .pin("anodo o catodo", "uno de los dos, o los dos",
           "Con UNO, la patilla que va soldada al pin, y el otro extremo va "
           "por dentro a masa o a vdd, segun a_vss. Son EL MISMO TERMINAL CON "
           "DOS NOMBRES: el que se escriba no cambia la fisica -eso lo decide "
           "a_vss-, pero permite que el fichero diga la verdad. Con a_vss=si "
           "lo que toca el pin es el anodo; con a_vss=no, el catodo. Con LOS "
           "DOS, el LED tiene las dos patillas a la vista: el anodo en un "
           "nodo, el catodo en otro, y nada por dentro (vease la nota).")
      .atr("a_vss", "si",
           "El montaje. si: anodo al pin y catodo a masa, LUCE CON EL PIN "
           "ALTO, y conduce cuando V > vf. no: anodo a vdd y catodo al pin, "
           "LUCE CON EL PIN BAJO -el montaje de las placas Discovery y "
           "Nucleo-, y conduce cuando V < vdd - vf.")
      .atr("vdd", "3.3",
           "Tension del extremo que NO toca el pin. Solo interviene con "
           "a_vss=no; con el anodo al pin ese extremo es masa y vdd no se "
           "usa. Es lo que permite colgar el LED de una alimentacion distinta "
           "de la del MCU.")
      .atr("vf", "2.0",
           "Tension directa del diodo, en voltios. Un LED rojo ronda 1,8; uno "
           "azul o blanco, 3,0.")
      .atr("r", "330",
           "Resistencia en serie, en ohmios. Es quien fija la corriente: con "
           "vf=2,0 y r=330 salen unos 3,4 mA.")
      .atr("persistencia", "0",
           "La persistencia del ojo, en ms: lo que se VE es la media de lo que "
           "luce en ese tiempo. Con 20, un segmento de un display multiplexado "
           "que luce un cuarto del tiempo se ve encendido, con un cuarto de su "
           "corriente, en vez de parpadear al ritmo al que la ventana lo "
           "muestrea. Con 0, lo de cada instante. Solo cambia lo que se observa.")
      .nota("EL CASO DEL LED AZUL. Con vf=3,0 sobre 3,3 V no queda margen para "
            "la resistencia y el LED apenas luce; es un problema real de "
            "placa, no del modelo. La solucion de siempre es colgarlo de los "
            "5 V con el catodo al pin (a_vss=\"no\" vdd=\"5.0\" vf=\"3.0\" "
            "r=\"220\"), de modo que el MCU lo enciende poniendo el pin a "
            "cero. Cuidado con lo que este modelo NO dice: un LED en corte "
            "queda en alta impedancia, asi que con vdd=5.0 la pieza nunca "
            "presenta 5 V en el pin, y en una placa real ese pin si se iria "
            "cerca de los 5 V -por encima del maximo de un pad que no sea "
            "tolerante-. El modelo no avisa de eso.")
      .nota("LAS DOS PATILLAS A LA VISTA. Con <pin nombre=\"anodo\"> y "
            "<pin nombre=\"catodo\"> a la vez, ningun extremo va por dentro a "
            "masa ni a VDD: luce cuando la tension del anodo menos la del "
            "catodo supera vf, con r en serie. Es el LED de una barra de anodo "
            "o catodo comun, cuyo comun sale por un pin del conector y puede "
            "ir a VDD, a masa o al pin de otra placa "
            "(placas/barra8_*.xml). a_vss y vdd no tienen sentido ahi, y "
            "escribirlos es un error. Un extremo que nadie mas sujeta -el "
            "comun al aire- deja el LED apagado: no hay por donde cerrar el "
            "circuito.")
      .cpp("on() dice si luce y current() la corriente; `sim` los imprime al "
           "terminar: \"LED LD4 en PD12: encendido (3.11 V, 3.38 mA)\", o "
           "con las dos patillas \"LED D1 entre J1.9 y J1.1: ...\" -anodo y "
           "catodo-, con la tension entre los dos (tension()). dos_patillas() "
           "dice cual de los dos montajes es."),
    [](const Instancia& d, NodeMap& n, Netlist&) -> ExtPartBase* {
        // La patilla que va al pin se puede llamar `anodo` o `catodo`, segun el
        // montaje. Es un nombre, no un cambio de fisica -eso lo decide
        // `a_vss`-, pero escribir `catodo` cuando lo que va al pin es el catodo
        // es lo que haria cualquiera con un esquematico delante.
        const bool tiene_a = !d.nodo_de("anodo").empty();
        const bool tiene_c = !d.nodo_de("catodo").empty();
        if (tiene_a && tiene_c) {
            // Las dos patillas a la vista: el otro extremo ya no va por
            // dentro a ningun sitio, asi que a_vss y vdd no dicen nada, y
            // escribirlos es creer que si
            for (const char* sobra : {"a_vss", "vdd"})
                if (d.params.count(sobra)) {
                    SC_REPORT_ERROR("netlist",
                        (d.id + ": con 'anodo' y 'catodo' en sus nodos, el LED no "
                         "va por dentro a masa ni a vdd, y '" + sobra +
                         "' no se usa; quitalo").c_str());
                    return nullptr;
                }
            Led* l = new Led(d.id.c_str(), n[d.nodo_de("anodo")], n[d.nodo_de("catodo")],
                             d.num("vf", 2.0), d.num("r", 330.0));
            l->set_persistencia(d.num("persistencia", 0.0) * 1e-3);
            return l;
        }
        const char* term = tiene_c ? "catodo" : "anodo";
        Led* l = new Led(d.id.c_str(), n[d.nodo_de(term)], d.si("a_vss", true),
                         d.num("vf", 2.0), d.num("r", 330.0), d.num("vdd", 3.3),
                         term);
        l->set_persistencia(d.num("persistencia", 0.0) * 1e-3);
        return l;
    });

REGISTRA_PARTE(RGBLed,
    Ayuda("LED RGB: tres LED -rojo, verde y azul- en UN encapsulado "
          "transparente, cada uno con su resistencia, y un comun. Cada canal "
          "es un Led -luce o no por su cuenta, con su vf y su r- y la luz de "
          "los tres SE MEZCLA en la pantalla: rojo y verde, amarillo; los "
          "tres, blanco.")
      .ejemplo("<componente tipo=\"RGBLed\" id=\"LED2\" comun=\"catodo\"\n"
               "            vf_r=\"2.0\" vf_g=\"2.9\" vf_b=\"2.9\" r_r=\"110\" r_g=\"16\" r_b=\"24\">\n"
               "  <pin nombre=\"r\" nodo=\"P2.0\"/>\n"
               "  <pin nombre=\"g\" nodo=\"P2.1\"/>\n"
               "  <pin nombre=\"b\" nodo=\"P2.2\"/>\n"
               "</componente>")
      .pin("r, g, b", "al menos uno",
           "El pin de cada canal: rojo, verde y azul, cada uno tras su "
           "resistencia. Un canal sin pin no se monta.")
      .pin("comun", "opcional",
           "El comun a la vista: entonces no va por dentro a masa ni a vdd, y "
           "cada canal es un LED de dos patillas entre su pin y el comun, como "
           "los de una barra.")
      .atr("comun", "catodo",
           "catodo: el comun es el catodo; sin patilla `comun` va a masa y "
           "cada canal LUCE CON SU PIN ALTO. anodo: el comun es el anodo; sin "
           "patilla `comun` va a vdd y cada canal LUCE CON SU PIN BAJO.")
      .atr("vdd", "3.3",
           "La tension del anodo comun por dentro. Solo con comun=\"anodo\" y "
           "sin patilla `comun`.")
      .atr("vf_r, vf_g, vf_b", "2.0, 3.0, 3.0",
           "La tension directa de cada canal: el rojo ronda 2,0 y el verde y "
           "el azul, de InGaN, 3,0.")
      .atr("r_r, r_g, r_b", "330",
           "La resistencia en serie de cada canal, en ohmios.")
      .nota("Observables: `encendido` (alguno luce), y por canal `rojo`, "
            "`verde` y `azul` (0/1) y `corriente_r/g/b` (mA), cada uno con su "
            "`color` en el catalogo: la pantalla suma los canales encendidos "
            "con la intensidad de cada uno.")
      .cpp("on(k), current(k) y tension(k) por canal (0 rojo, 1 verde, 2 azul), "
           "on() si luce alguno y color_visto() la mezcla en palabras; `sim` "
           "la dice al terminar: \"LED RGB LED2: blanco (rojo en P2.0 ...)\"."),
    [](const Instancia& d, NodeMap& n, Netlist&) -> ExtPartBase* {
        const std::string c = d.txt("comun", "catodo");
        if (c != "catodo" && c != "anodo") {
            SC_REPORT_ERROR("netlist", (d.id + ": comun=\"" + c + "\" no vale: catodo o anodo").c_str());
            return nullptr;
        }
        const RGBLed::Comun co = c == "catodo" ? RGBLed::Catodo : RGBLed::Anodo;
        analog_net_if* p[3] = {nullptr, nullptr, nullptr};
        const char* t[3] = {"r", "g", "b"};
        for (int k = 0; k < 3; ++k)
            if (!d.nodo_de(t[k]).empty()) p[k] = &n[d.nodo_de(t[k])];
        if (!p[0] && !p[1] && !p[2]) {
            SC_REPORT_ERROR("netlist", (d.id + ": un RGBLed sin ningun canal: hace falta al "
                                        "menos uno de <pin nombre=\"r\">, \"g\" o \"b\"").c_str());
            return nullptr;
        }
        const RGBLed::Canal ca[3] = {{d.num("vf_r", 2.0), d.num("r_r", 330.0)},
                                     {d.num("vf_g", 3.0), d.num("r_g", 330.0)},
                                     {d.num("vf_b", 3.0), d.num("r_b", 330.0)}};
        if (!d.nodo_de("comun").empty()) {
            if (d.params.count("vdd")) {
                SC_REPORT_ERROR("netlist", (d.id + ": con el comun a la vista no va por dentro a "
                                            "vdd, y 'vdd' no se usa; quitalo").c_str());
                return nullptr;
            }
            return new RGBLed(d.id.c_str(), p[0], p[1], p[2], n[d.nodo_de("comun")], co, ca);
        }
        return new RGBLed(d.id.c_str(), p[0], p[1], p[2], co, ca, d.num("vdd", 3.3));
    });

REGISTRA_PARTE(Button,
    Ayuda("Pulsador. SIN PULSAR DEJA EL PIN ABIERTO, asi que el nivel de "
          "reposo tiene que darlo alguien: el pull interno del MCU o un Rpull "
          "externo. Sin ninguno de los dos el pin queda indeterminado, que es "
          "lo que pasa en una placa real y lo que el modelo reproduce.")
      .ejemplo("<nodo id=\"PA0\" bus=\"si\"/>\n"
               "<componente tipo=\"Button\" id=\"B1\" v_cerrado=\"3.3\" r_cerrado=\"10\">\n"
               "  <pin nombre=\"pin\" nodo=\"PA0\"/>\n"
               "</componente>\n"
               "<componente tipo=\"Rpull\" id=\"R35\" v=\"0\" r=\"100000\">\n"
               "  <pin nombre=\"a\" nodo=\"PA0\"/>\n"
               "</componente>")
      .pin("pin", "obligatorio", "El pin del pulsador.")
      .atr("r_cerrado", "10",
           "Resistencia del contacto cerrado, en ohmios. Cerrado, la pieza "
           "gobierna el nodo con {v_cerrado, r_cerrado}.")
      .atr("v_cerrado", "0",
           "LA TENSION A LA QUE LLEVA EL PIN AL CERRARSE. Cero es el pulsador "
           "a masa de siempre; 3.3 es el pulsador a VDD. No todos van a masa, "
           "y la diferencia se nota en el firmware: en la STM32F4-Discovery el "
           "boton de usuario lleva PA0 a VDD y es una resistencia externa la "
           "que lo sujeta abajo, y por eso el codigo que genera STM32CubeIDE "
           "configura PA0 como EXTI por flanco de SUBIDA y sin pull interno. "
           "Descrito con un pulsador a masa ese flanco no llegaria nunca y el "
           "firmware pareceria roto sin estarlo.")
      .atr("rebote", "2",
           "LOS REBOTES DEL CONTACTO: lo que tarda como mucho, en ms, en "
           "quedarse quieto al cerrarse -al abrirse, la mitad-. \"0\" o "
           "\"no\" es un contacto ideal, que cambia de una vez.")
      .atr("rebotes", "5",
           "CUANTAS VECES se separa y vuelve a tocar en cada rebote: "
           "exactamente esas, en instantes al azar dentro de `rebote` ms. Con "
           "N rebotes, una EXTI por flanco de subida ve N+1 flancos al pulsar. "
           "De 1 a 1000; para no rebotar, rebote=\"no\".")
      .atr("semilla", "0",
           "La del patron pseudoaleatorio de los rebotes. 0 la saca del id, "
           "asi que dos pulsadores de la misma placa no rebotan igual y el "
           "mismo rebota igual en todas las ejecuciones.")
      .atr("normalmente", "abierto",
           "El REPOSO DEL CONTACTO: abierto (suelto no conduce, pulsado "
           "conduce) o cerrado (suelto CONDUCE, y pulsarlo lo ABRE). "
           "Cualquier otra palabra es un error, no un abierto silencioso.")
      .nota("normalmente=\"cerrado\" NO ES UNA RAREZA: ES LO QUE HAY EN "
            "SEGURIDAD. Un final de carrera, una seta de emergencia o un "
            "detector de puerta se cablean NC a proposito, para que un cable "
            "cortado se vea igual que una pulsacion y la maquina pare. "
            "Descrito como NA, el montaje parece funcionar hasta el dia en que "
            "se corta el cable, que es justo el dia que importa.")
      .nota("LOS REBOTES SON LA REALIDAD, y por eso vienen puestos. Un "
            "contacto mecanico golpea y rebota antes de quedarse cerrado: "
            "un firmware que cuente flancos de EXTI sin filtrarlos cuenta "
            "varias pulsaciones donde hubo una, igual que en la placa. Los "
            "2 ms por omision son del orden de lo que se mide en pulsadores "
            "de verdad (Ganssle, \"A Guide to Debouncing\"). El patron es "
            "pseudoaleatorio pero reproducible al picosegundo: la misma "
            "pulsacion rebota igual en todas las ejecuciones y en todas las "
            "plataformas. Para un contacto ideal, rebote=\"no\".")
      .nota("Lo que conduce no es \"pulsado\" sino \"pulsado XOR normalmente "
            "cerrado\":\n"
            "    normalmente    suelto    pulsado    desoldado\n"
            "    abierto        abierto   CIERRA     abierto\n"
            "    cerrado        CIERRA    abre       abierto\n"
            "La ultima columna es la misma para los dos, y es lo razonable: "
            "una pieza que no esta no cierra ningun contacto. Al volver a "
            "soldarla recupera su reposo, que en un NC es conduciendo.")
      .cpp("press() y release() son lo que hace el DEDO; cerrado() es lo que "
           "hace el CONTACTO, y pressed() lo que hace el dedo. En un NC son "
           "opuestos, y confundirlos es el error facil."),
    [](const Instancia& d, NodeMap& n, Netlist&) -> ExtPartBase* {
        // `normalmente` solo admite dos palabras, y escribir cualquier otra es
        // un error y no un "abierto" silencioso: un pulsador de seguridad
        // descrito al reves solo se nota el dia en que se corta un cable.
        const std::string rep = d.txt("normalmente", "abierto");
        if (rep != "abierto" && rep != "cerrado") {
            SC_REPORT_ERROR("netlist",
                ("Button '" + d.id + "': normalmente=\"" + rep + "\" no vale; "
                 "solo \"abierto\" (por omision) o \"cerrado\"").c_str());
            return nullptr;
        }
        // `rebote`: un numero de ms, o "no", que es lo mismo que 0
        const std::string rb = d.txt("rebote", "2");
        char* fin = nullptr;
        const double ms = (rb == "no") ? 0.0 : std::strtod(rb.c_str(), &fin);
        if (rb != "no" && (fin == rb.c_str() || *fin != '\0' || ms < 0.0 || ms > 1000.0)) {
            SC_REPORT_ERROR("netlist",
                ("Button '" + d.id + "': rebote=\"" + rb + "\" no vale; es la "
                 "duracion maxima del rebote en ms -de 0 a 1000-, o \"no\"").c_str());
            return nullptr;
        }
        const double n_reb = d.num("rebotes", 5.0);
        if (n_reb < 1.0 || n_reb > 1000.0 || n_reb != double(unsigned(n_reb))) {
            SC_REPORT_ERROR("netlist",
                ("Button '" + d.id + "': rebotes=\"" + d.txt("rebotes") + "\" no "
                 "vale; es un entero de 1 a 1000 (para no rebotar, rebote=\"no\")").c_str());
            return nullptr;
        }
        return new Button(n[d.nodo_de("pin")], d.num("r_cerrado", 10.0),
                          d.num("v_cerrado", 0.0), rep == "cerrado", ms,
                          unsigned(n_reb), uint64_t(d.num("semilla", 0.0)));
    });

REGISTRA_PARTE(Crystal,
    Ayuda("Cristal de cuarzo con sus condensadores de carga. Lo que el pin "
          "OSC_IN ve del lazo oscilador es una red de polarizacion: una "
          "impedancia de 1 Mohm hacia vdd/2. Su presencia es LA CONDICION "
          "PARA QUE EL HSE O EL LSE ARRANQUEN, y quitarlo es lo que debe "
          "detectar el CSS.")
      .ejemplo("<componente tipo=\"Crystal\" id=\"X2\" vdd=\"3.3\">\n"
               "  <pin nombre=\"osc_in\" nodo=\"PH0\"/>\n"
               "</componente>")
      .pin("osc_in", "obligatorio", "PH0 para el HSE, PC14 para el LSE.")
      .atr("vdd", "3.3", "La pieza polariza el pin a vdd/2.")
      .nota("NO LLEVA LA FRECUENCIA, y no es un olvido: la del HSE es un dato "
            "del arbol de reloj y se configura en el RCC (PLLM/PLLN). El "
            "cristal solo dice que HAY un cristal. Con conectada=\"no\" se "
            "describe la placa que trae el zocalo vacio -el LSE de la "
            "Discovery, sin ir mas lejos-: el oscilador no arranca nunca, "
            "LSERDY se queda a cero y un firmware que lo espere se cuelga, "
            "exactamente igual que con la tarjeta en la mano.")
      .nota("Cristal y oscilador externo no son la misma pieza: si la senal la "
            "trae otro chip por el pin -el MCO de un ST-LINK, por ejemplo- lo "
            "que va es un ExtClock y HSEBYP en el RCC, no un Crystal."),
    [](const Instancia& d, NodeMap& n, Netlist&) -> ExtPartBase* {
        return new Crystal(n[d.nodo_de("osc_in")], d.num("vdd", 3.3));
    });

// El limite de una Fuente o una Gnd: mA, o "no" (lo mismo que 0, sin limite).
// Devuelve -1 si no se entiende.
inline double limite_ma_de(const Instancia& d) {
    const std::string t = d.txt("limite_ma", "no");
    if (t == "no") return 0.0;
    char* fin = nullptr;
    const double v = std::strtod(t.c_str(), &fin);
    if (fin == t.c_str() || *fin != '\0' || v < 0.0) return -1.0;
    return v;
}

REGISTRA_PARTE(Fuente,
    Ayuda("Una fuente de tension: pone `v` voltios en su nodo, con un limite de "
          "corriente opcional. Es el rail de 3,3 V de una placa sin MCU, o el "
          "de 5 V de un periferico, y deja ver cuanta corriente entrega.")
      .ejemplo("<nodo id=\"vcc\"/>\n"
               "<componente tipo=\"Fuente\" id=\"F1\" v=\"3.3\" limite_ma=\"20\">\n"
               "  <pin nombre=\"pin\" nodo=\"vcc\"/>\n"
               "</componente>")
      .pin("pin", "obligatorio", "El nodo que sostiene.")
      .atr("v", "3.3", "La tension, en voltios.")
      .atr("limite_ma", "no",
           "EL LIMITE DE CORRIENTE, en mA, o \"no\" para ninguno. Como en una "
           "fuente de laboratorio: si la carga pide mas, la fuente entrega "
           "exactamente el limite, deja caer la tension, pone su observable "
           "`sobrecorriente` a 1 y lo avisa.")
      .atr("r", "0.1", "La resistencia interna, en ohmios: 0,1 es lo menos que "
           "admite un nodo, o sea una fuente casi ideal.")
      .atr("media_ms", "0", "Con mas de 0, la corriente que deja ver es su MEDIA en "
           "esos ms -un filtro de primer orden-, como el display de una fuente de "
           "laboratorio, que no salta con el PWM de la carga; y deja ver tambien la "
           "`tension`, de media. Con 0, la de cada instante.")
      .atr("absorbe", "si", "no: una fuente CONMUTADA, que no se traga lo que le devuelven -un "
           "motor que frena-: si lo de fuera sube por encima de `v`, se aparta, como tras "
           "un diodo, y el bus sube (doc/analisis_cnc.md, fase F5).")
      .nota("Lo que deja ver: `corriente`, en mA, la que ENTREGA (negativa si "
            "otra cosa la empuja hacia atras), y `sobrecorriente`, que la "
            "ventana pinta como alarma; con media_ms, ademas, `tension`.")
      .nota("Un nodo con una fuente y varias cargas es un RAIL, no un "
            "cortocircuito: la validacion electrica no lo cuenta como dos piezas "
            "conduciendo. Dos fuentes (o fuente y masa) en el mismo nodo, si, y se "
            "avisa: se pelean por el.")
      .cpp("corriente() en A, sobrecorriente() y episodios(), las veces que ha "
           "entrado en limitacion."),
    [](const Instancia& d, NodeMap& n, Netlist&) -> ExtPartBase* {
        const double lim = limite_ma_de(d);
        if (lim < 0.0) {
            SC_REPORT_ERROR("netlist", ("Fuente '" + d.id + "': limite_ma=\"" +
                d.txt("limite_ma") + "\" no vale; mA, o \"no\"").c_str());
            return nullptr;
        }
        const double med = d.num("media_ms", 0.0);
        if (med < 0.0 || med > 10000.0) {
            SC_REPORT_ERROR("netlist", ("Fuente '" + d.id + "': media_ms=\"" +
                d.txt("media_ms") + "\" no vale; de 0 a 10000 ms").c_str());
            return nullptr;
        }
        return new Fuente(d.id.c_str(), n[d.nodo_de("pin")], d.num("v", 3.3),
                          d.num("r", 0.1), lim, med, d.si("absorbe", true));
    });

REGISTRA_PARTE(Gnd,
    Ayuda("La masa: pone 0 V en su nodo, con un limite de corriente opcional. "
          "Es la referencia de una placa sin MCU y deja ver cuanta corriente "
          "vuelve por ella.")
      .ejemplo("<nodo id=\"masa\"/>\n"
               "<componente tipo=\"Gnd\" id=\"G1\" limite_ma=\"50\">\n"
               "  <pin nombre=\"pin\" nodo=\"masa\"/>\n"
               "</componente>")
      .pin("pin", "obligatorio", "El nodo que lleva a 0 V.")
      .atr("limite_ma", "no",
           "EL LIMITE DE CORRIENTE, en mA, o \"no\" para ninguno. Si lo que "
           "entra por ella pasa del limite, solo deja pasar el limite, el nodo "
           "sube, `sobrecorriente` se pone a 1 y lo avisa.")
      .atr("r", "0.1", "La resistencia interna, en ohmios.")
      .nota("Lo que deja ver: `corriente`, en mA, la que RECIBE del nodo, y "
            "`sobrecorriente`, que la ventana pinta como alarma. Es la misma "
            "pieza que Fuente con v=0, leida desde el otro lado."),
    [](const Instancia& d, NodeMap& n, Netlist&) -> ExtPartBase* {
        const double lim = limite_ma_de(d);
        if (lim < 0.0) {
            SC_REPORT_ERROR("netlist", ("Gnd '" + d.id + "': limite_ma=\"" +
                d.txt("limite_ma") + "\" no vale; mA, o \"no\"").c_str());
            return nullptr;
        }
        return new Gnd(d.id.c_str(), n[d.nodo_de("pin")], d.num("r", 0.1), lim);
    });

REGISTRA_PARTE(Conector,
    Ayuda("Un conector de filas x columnas pines, numerados del 1 al N. No "
          "conduce ni escucha: dice que esos nodos salen de la placa. Su pin "
          "k se llama `ID.k` (`CN7.17`) y se suelda a un nodo con <pin "
          "nombre=\"k\">; uno sin soldar es un nodo propio, al aire.")
      .ejemplo("<componente tipo=\"Conector\" id=\"CN9\" filas=\"1\" "
               "columnas=\"8\">\n"
               "  <pin nombre=\"1\" nodo=\"PA3\"/>   <!-- D0 -->\n"
               "  <pin nombre=\"2\" nodo=\"PA2\"/>   <!-- D1 -->\n"
               "</componente>")
      .pin("1..N", "los que se usen",
           "Cada pin, por su numero -o por su nombre, si lo tiene-, al nodo de "
           "la placa al que va soldado.")
      .atr("columnas", "(obligatorio)", "Cuantos pines tiene cada fila. Con perfil=, el del "
           "perfil, y si se dice tiene que coincidir.")
      .atr("filas", "1", "Cuantas filas: 2 en un IDC o en un morpho. Con perfil=, el del perfil.")
      .atr("perfil", "(ninguno)",
           "EL PERFIL DEL CONECTOR, si es uno con nombre: arduino_uno_r3.digital_alto, "
           "st_morpho.cn7, boosterpack.j1... (`sim --help perfiles`). Da su forma y el USO "
           "de cada pin, que es otro nombre suyo -`CN5.D13` es `CN5.6`, si el uso no se "
           "repite-; y un <acopla> entre dos conectores con perfil solo vale si cada pin "
           "cae sobre uno con el mismo uso.")
      .atr("acodado", "no",
           "si: los pines salen de lado, por el borde de la placa -una tira "
           "acodada, como la de un KY-040-; no: hacia arriba. Solo cambia el "
           "dibujo de la ventana: un hilo llega al borde de un pin acodado, y "
           "al centro de uno derecho, con un circulo.")
      .atr("numeracion", "zigzag",
           "zigzag: el 1 y el 2 enfrentados, impares en una fila y pares en "
           "la otra (IDC, Raspberry Pi, morpho). filas: la primera fila "
           "entera, del 1 a columnas, y luego la siguiente. dip: en U, como "
           "un DIP o su zocalo (dos filas): del 1 al N/2 por abajo, de "
           "izquierda a derecha, y vuelta por arriba; el N, encima del 1.")
      .atr("nombres", "(ninguno)",
           "LOS NOMBRES DE LOS PINES, uno por pin y en orden, separados por "
           "espacios; '-' para uno que se sigue llamando por su numero. Con "
           "nombres=\"COM D1 D2\", el pin 1 es `P1.COM` y SOLO asi -`P1.1` "
           "seria el pad PB1-. El numero sigue mandando en la forma: el 1 es "
           "el primero, y al acoplar el 1 va con el 1. Un nombre empieza por "
           "letra -letras, cifras, '_', '.' y '+': `COM`, `5V`, `3.3V`-, y no "
           "puede hacer de `ID.nombre` un pad ni una patilla de alimentacion "
           "(`P1.VDD`).")
      .nota("Dos conectores se ENCHUFAN en un <sistema> con <acopla a=\"A/CN9\" "
            "b=\"B/J1\"/>: el pin k de uno queda unido al k del otro, o en "
            "espejo -espejo=\"si\", dos placas cara a cara- al que le cae "
            "enfrente. Un cable que cruza pines es <hilo a=\"..\" b=\"..\"/>.")
      .nota("GIRADO 180: <acopla a=\"A/J1\" b=\"B/J1\" giro=\"180\"/> si una de "
            "las dos placas se ve DESDE ABAJO (bottom-view): la union entre pines "
            "va girada 180 grados (el 1 cae sobre el ultimo en una tira, y sobre el "
            "N en un 2xN). Sin giro (o giro=\"0\"), las dos se ven desde arriba. "
            "Todos los acoples entre las mismas dos placas tienen el mismo giro: "
            "si no, es un error.")
      .nota("DOS DE DISTINTO TAMANO se enchufan si el pequeno cabe en el "
            "grande -un IDC20 en un IDC40, un DIP14 en un zocalo de 20-: "
            "<acopla a=\"Z/ZIF\" b=\"U/J1\" primer_pin=\"1\"/>. primer_pin es el "
            "pin del grande (numero o nombre) donde cae el 1 del pequeno, y los "
            "demas caen con el mismo desplazamiento en filas y columnas; una "
            "tira vale de lado y de pie. Sin primer_pin, el error dice donde "
            "cabe. Los pines del grande que no tocan nada quedan al aire.")
      .nota("Una PILA -PC/104, cabeceras apilables: el conector atraviesa la "
            "placa y el pin k es el mismo en todas- es un solo acople con todos: "
            "<acopla conectores=\"A/J1 B/J1 C/J1\"/>.")
      .nota("Un pin al aire no es un nodo flotante que avisar: es lo normal.")
      .cpp("filas(), columnas(), n_pines() y zigzag()."),
    [](const Instancia& d, NodeMap& n, Netlist&) -> ExtPartBase* {
        GeomConector g;
        const std::string e = Netlist::geometria(d, g);
        if (!e.empty()) {
            SC_REPORT_ERROR("netlist", ("Conector '" + d.id + "': " + e).c_str());
            return nullptr;
        }
        std::vector<std::pair<std::string, analog_net_if*>> pines;
        for (const Conexion& c : d.pines)
            pines.emplace_back(c.pin, n.existe(c.nodo) ? &n[c.nodo] : nullptr);
        return new Conector(g.filas, g.columnas, g.zigzag, pines);
    });

REGISTRA_PARTE(Xds110,
    Ayuda("La sonda XDS110 de una LaunchPad MSP432, del lado de la sonda de "
          "J101: el LDO de 3,3 V que alimenta el lado del objetivo, SWD y "
          "reset para OpenOCD (--openocd o --cmsis-dap van por ella y no por "
          "el chip) y la traza SWO a un canal del puente serie. Los puentes de "
          "J101 hacen lo que hacen en la placa: sin 3V3 el chip no arranca, sin "
          "TMS/TCK OpenOCD no encuentra el DAP.")
      .ejemplo("<componente tipo=\"Xds110\" id=\"XDS\" et=\"si\" swo=\"tcp:3358\">\n"
               "  <pin nombre=\"3v3\"   nodo=\"J101.6\"/>\n"
               "  <pin nombre=\"rst\"   nodo=\"J101.12\"/>\n"
               "  <pin nombre=\"swdio\" nodo=\"J101.14\"/>\n"
               "  <pin nombre=\"swclk\" nodo=\"J101.16\"/>\n"
               "  <pin nombre=\"swo\"   nodo=\"J101.18\"/>\n"
               "</componente>")
      .pin("3v3", "opcional", "La salida del LDO: el pin 3V3 del lado de la sonda de J101.")
      .pin("rst", "opcional", "RST: el SRST de la sonda, a masa mientras OpenOCD resetea.")
      .pin("swdio, swclk", "opcional",
           "TMS_SWDIO y TCK_SWCLK. Hacen falta para colgar la sonda de OpenOCD.")
      .pin("swo", "opcional", "TDO_SWO: la traza. Hace falta para swo=.")
      .atr("et", "no", "si: es el XDS110-ET, con EnergyTrace (la medida es de la fase X3).")
      .atr("v", "3.3", "La tension del LDO.")
      .atr("limite_ma", "500", "El limite de corriente del LDO, en mA.")
      .atr("sonda", "no",
           "openocd (remote_bitbang) o cmsis-dap (CMSIS-DAP por TCP): la sonda "
           "para OpenOCD, en estos pines. Lo normal es no ponerlo y pedirla con "
           "--openocd o --cmsis-dap, que la ponen aqui si la placa lleva un Xds110.")
      .atr("puerto", "3335 o 4441", "El puerto TCP de la sonda.")
      .atr("swo", "no",
           "A donde va la traza: tcp:PUERTO, rfc2217:PUERTO, memoria, o los "
           "clientes, como el host= de un PuenteSerie.")
      .atr("swo_bitrate", "1000000",
           "Los bit/s de la traza (NRZ): TIENEN QUE SER LOS QUE PROGRAMA EL "
           "FIRMWARE en el TPIU, o llega basura.")
      .atr("swo_formato", "itm",
           "itm: solo lo escrito en un puerto de estimulo del ITM -el printf de "
           "ITM_SendChar-; crudo: los bytes de la linea, para un decodificador "
           "externo (orbuculum, el swo de pyOCD...).")
      .atr("swo_puerto", "0", "El puerto de estimulo del ITM, con swo_formato=\"itm\".")
      .nota("Observables: `corriente` (mA, la que entrega el LDO: todo el lado del "
            "objetivo), `sobrecorriente` (alarma) y `depurando` (hay un OpenOCD "
            "conectado).")
      .nota("El backchannel (RXD/TXD de J101) no es de esta pieza: es un "
            "PuenteSerie aparte.")
      .cpp("corriente() en A, sobrecorriente(), sonda(), texto_swo() con "
           "swo=\"memoria\", bytes_swo(), mensajes_itm() y resets()."),
    [](const Instancia& d, NodeMap& n, Netlist&) -> ExtPartBase* {
        auto nodo = [&](const char* t) -> analog_net_if* {
            const std::string& s = d.nodo_de(t);
            return s.empty() ? nullptr : &n[s];
        };
        Xds110::Config c;
        c.et = d.si("et", false);
        c.v = d.num("v", 3.3);
        c.limite_ma = d.num("limite_ma", 500.0);
        c.sonda = d.txt("sonda", "no");
        if (c.sonda == "no") c.sonda.clear();
        if (!c.sonda.empty() && c.sonda != "openocd" && c.sonda != "cmsis-dap") {
            SC_REPORT_ERROR("netlist", (d.id + ": sonda=\"" + c.sonda +
                                        "\" no vale: openocd, cmsis-dap o no").c_str());
            return nullptr;
        }
        c.puerto = unsigned(d.num("puerto", c.sonda == "openocd" ? 3335.0 : 4441.0));
        if (!c.sonda.empty() && (!nodo("swdio") || !nodo("swclk"))) {
            SC_REPORT_ERROR("netlist", (d.id + ": sonda=\"" + c.sonda + "\" necesita las "
                                        "patillas swdio y swclk").c_str());
            return nullptr;
        }
        const std::string swo = d.txt("swo", "no");
        if (swo != "no") {
            if (!nodo("swo")) {
                SC_REPORT_ERROR("netlist", (d.id + ": swo=\"" + swo + "\" necesita la "
                                            "patilla swo").c_str());
                return nullptr;
            }
            c.con_swo = true;
            c.swo = serie::parsea(swo);
            c.swo_bitrate = d.num("swo_bitrate", 1e6);
            const std::string f = d.txt("swo_formato", "itm");
            if (f != "itm" && f != "crudo") {
                SC_REPORT_ERROR("netlist", (d.id + ": swo_formato=\"" + f + "\" no vale: itm "
                                            "o crudo").c_str());
                return nullptr;
            }
            c.swo_itm = f == "itm";
            c.swo_puerto = unsigned(d.num("swo_puerto", 0.0));
        }
        return new Xds110(d.id.c_str(), nodo("swdio"), nodo("swclk"), nodo("rst"), nodo("swo"),
                          nodo("3v3"), c);
    });

REGISTRA_PARTE(Jumper,
    Ayuda("Un jumper: una tira de pines como un Conector -con su forma, sus "
          "numeros y sus nombres- y un PUENTE puesto, la pieza de plastico que "
          "une dos pines vecinos. Los dos son el mismo nodo, como si un hilo los "
          "uniera dentro de la placa. Es lo que elige, por ejemplo, la tension "
          "de un adaptador USB-serie: 5V o 3.3V a VCC.")
      .ejemplo("<componente tipo=\"Jumper\" id=\"JP1\" filas=\"3\" columnas=\"1\"\n"
               "            nombres=\"5V VCC 3.3V\" puente=\"5V VCC\">\n"
               "  <pin nombre=\"VCC\" nodo=\"VCC\"/>\n"
               "</componente>")
      .pin("1..N o su nombre", "los que se usen",
           "Como en un Conector: cada pin, por su numero o su nombre, al nodo "
           "al que va soldado; uno sin soldar es `ID.nombre`, al aire.")
      .atr("puente", "(obligatorio)",
           "LOS DOS PINES QUE UNE EL PUENTE, por nombre o por numero: "
           "\"5V VCC\". Tienen que ser vecinos -uno al lado del otro en la "
           "misma fila o en la misma columna-, que es donde cabe el puente. "
           "Varios, separados por comas -\"1 2, 3 4\"-, en un bloque de 2x2 "
           "con dos puentes; un pin no puede estar en dos. "
           "\"no\": el jumper sin puente, y cada pin por su lado.")
      .atr("columnas, filas, numeracion, nombres, acodado", "como en Conector",
           "La forma de la tira y los nombres de sus pines.")
      .atr("perfil", "(ninguno)", "Como en Conector: la forma y el uso de cada pin de un "
           "conector con nombre (`sim --help perfiles`).")
      .nota("EL DIBUJO ENSEÑA EL PUENTE QUE HAY. Un elemento del SVG con id "
            "`JP1@5V-VCC` -el id del jumper, una arroba y los dos pines unidos "
            "por orden de pin, con un guion- es como se ve el puente en esa "
            "posicion, y `JP1@no` como se ve sin puente. mcu-sim manda a la "
            "ventana el dibujo con el de la posicion que dice puente= y sin los "
            "demas: cambiar el jumper en el XML cambia el dibujo.")
      .atr("quitable", "no",
           "si: los puentes se quitan y se ponen con la simulacion en marcha: cada "
           "uno es un contacto entre sus dos nodos y un mando `A-B` (una casilla "
           "en la ventana), como el bloque de aislamiento de la eZ-FET (J101)")
      .nota("El puente no se mueve con la simulacion en marcha: une dos nodos "
            "antes de construir, como un <hilo>. Un <sistema> lo puede poner en "
            "otro sitio sin tocar la placa: <jumper ref=\"E/J5\" puente=\"PWM LCD\"/>.")
      .cpp("filas(), columnas(), n_pines() y zigzag(), como un Conector."),
    [](const Instancia& d, NodeMap& n, Netlist&) -> ExtPartBase* {
        GeomConector g;
        const std::string e = Netlist::geometria(d, g);
        if (!e.empty()) {
            SC_REPORT_ERROR("netlist", ("Jumper '" + d.id + "': " + e).c_str());
            return nullptr;
        }
        std::vector<std::pair<std::string, analog_net_if*>> pines;
        for (const Conexion& c : d.pines)
            pines.emplace_back(c.pin, n.existe(c.nodo) ? &n[c.nodo] : nullptr);
        if (d.si("quitable", false)) {
            auto nodo = [&](const std::string& pin) -> analog_net_if* {
                for (const auto& p : pines) if (p.first == pin) return p.second;
                return nullptr;
            };
            std::vector<JumperQuitable::Puente> pz;
            for (const auto& q : g.puentes) {
                const std::string a = g.pin_k(q.first), b = g.pin_k(q.second);
                pz.push_back({a, b, nodo(a), nodo(b)});
            }
            return new JumperQuitable(d.id.c_str(), g.filas, g.columnas, g.zigzag, pines, pz);
        }
        return new Conector(g.filas, g.columnas, g.zigzag, pines, "Jumper");
    });

REGISTRA_PARTE(Rpull,
    Ayuda("Una rama resistiva entre el nodo y una tension fija. Es el "
          "equivalente Thevenin {v, r} y nada mas, asi que sirve para el "
          "pull-up y el pull-down de la placa, para polarizar una entrada y "
          "para cargar un pad y medir cuanta corriente entrega. CONDUCE "
          "SIEMPRE DESDE QUE SE CONSTRUYE: es el unico componente cuyo efecto "
          "no depende de ningun proceso, y por eso es la forma mas directa de "
          "sujetar un nodo que si no quedaria flotante.")
      .ejemplo("<componente tipo=\"Rpull\" id=\"R35\" v=\"0\" r=\"100000\">\n"
               "  <pin nombre=\"a\" nodo=\"PA0\"/>\n"
               "</componente>")
      .pin("a", "obligatorio", "El nodo al que se conecta.")
      .atr("v", "3.3",
           "La tension del otro extremo. ES UNA TENSION CUALQUIERA, no una "
           "eleccion entre VDD y masa, y no tiene por que existir en el MCU: "
           "3.3 es el pull-up al mismo rail que el chip, 5 el pull-up a un "
           "rail de 5 V como el de un bus I2C mixto, 0 un pull-down y 1.8 una "
           "polarizacion a media escala para una entrada de ADC.")
      .atr("r", "10000", "El valor de la resistencia, en ohmios.")
      .nota("Por que no se llama PullUp: lo que hace es una rama resistiva a "
            "un potencial, y de ahi salen tanto los pulls como las cargas de "
            "prueba -v=\"0\" r=\"1000\" es una carga de 1 kohm con la que "
            "medir la corriente que da un pad-."),
    [](const Instancia& d, NodeMap& n, Netlist&) -> ExtPartBase* {
        // `v` es una tension cualquiera, no una eleccion entre VDD y masa: 5 V
        // para un pull-up a un rail de 5 V, 1,8 para polarizar una entrada, 0
        // para un pull-down.
        return new Rpull(n[d.nodo_de("a")], d.num("v", 3.3), d.num("r", 10e3));
    });

REGISTRA_PARTE(Resistencia,
    Ayuda("Una resistencia entre DOS NODOS, a y b. A diferencia de Rpull, el "
          "otro extremo no es una tension fija sino un nodo del circuito: el "
          "pull-up que cuelga de la VCC de un conector, la que ponga quien "
          "alimenta el modulo. La corriente va hacia donde diga la tension. "
          "Con un extremo al aire no lleva corriente y ese extremo se queda a "
          "la tension del otro -el pin que solo tiene su pull-up lee la VCC-; "
          "con los dos al aire no hace nada.")
      .ejemplo("<componente tipo=\"Resistencia\" id=\"R2\" r=\"10000\">\n"
               "  <pin nombre=\"a\" nodo=\"P1.VCC\"/>\n"
               "  <pin nombre=\"b\" nodo=\"P1.CLK\"/>\n"
               "</componente>")
      .pin("a", "obligatorio", "Un extremo.")
      .pin("b", "obligatorio", "El otro.")
      .atr("r", "10000", "El valor de la resistencia, en ohmios.")
      .cpp("r() y corriente(), la que va de a a b, en A."),
    [](const Instancia& d, NodeMap& n, Netlist&) -> ExtPartBase* {
        return new Resistencia(d.id.c_str(), n[d.nodo_de("a")], n[d.nodo_de("b")],
                               d.num("r", 10e3));
    });

REGISTRA_PARTE(Encoder,
    Ayuda("Encoder rotativo MECANICO, como el del modulo KY-040: un eje con "
          "`pasos` posiciones por vuelta -los clics que se notan al girarlo- "
          "y dos contactos, uno entre a y c y otro entre b y c. En cada "
          "posicion los dos estan igual, abiertos en las pares y cerrados en "
          "las impares; cada clic los cambia los dos, pero no a la vez: "
          "girando en el sentido de las agujas del reloj cambia primero a, y "
          "en el contrario primero b. Con c a masa y a y b con su pull-up, a "
          "y b dan un codigo Gray de dos bits -11, 01, 00, 10 hacia un lado, "
          "al reves hacia el otro-. Los pull-ups no son del encoder: los pone "
          "la placa. Eso es medio ciclo por clic; con `pulsos` igual a `pasos`, "
          "un ciclo ENTERO: en el reposo los dos abiertos, y cada clic los "
          "cierra y los abre, a delante a la derecha -11, 01, 00, 10, 11-.")
      .ejemplo("<componente tipo=\"Encoder\" id=\"ENC\" pasos=\"30\">\n"
               "  <pin nombre=\"a\" nodo=\"P1.CLK\"/>\n"
               "  <pin nombre=\"b\" nodo=\"P1.DT\"/>\n"
               "  <pin nombre=\"c\" nodo=\"P1.GND\"/>\n"
               "</componente>")
      .pin("a", "obligatorio", "El contacto A, el que va delante girando a la derecha.")
      .pin("b", "obligatorio", "El contacto B, el que va delante girando a la izquierda.")
      .pin("c", "obligatorio", "El comun de los dos contactos.")
      .atr("pasos", "30", "Las posiciones -los clics- de una vuelta.")
      .atr("pulsos", "pasos/2",
           "Los pulsos de una vuelta en cada contacto (PPR): pasos/2, medio "
           "ciclo por clic, como el de 30 clics y 15 pulsos; o pasos, un ciclo "
           "entero por clic, como los de 20 o 24 clics y otros tantos pulsos.")
      .atr("r_cerrado", "1", "La resistencia de un contacto cerrado, en ohmios.")
      .atr("desfase_ms", "1",
           "Lo que tarda el segundo contacto en seguir al primero dentro de un "
           "clic, en ms. Es lo que deja ver el sentido; tiene que ser menor "
           "que clic_ms, y con un ciclo entero por clic, que son tres "
           "desfases, menor que un tercio.")
      .atr("clic_ms", "5",
           "Lo que se tarda de un clic al siguiente cuando se le pide girar "
           "varios de una vez, en ms.")
      .nota("El MANDO es `girar`, la CUENTA de clics sin vueltas -sube hacia la "
            "derecha y baja hacia la izquierda-, entre -30000 y 30000. Pedir "
            "otra cuenta gira el eje hasta ella, un clic detras de otro. Lo que "
            "deja ver: `posicion` -la cuenta en la vuelta, de 0 a pasos-1-, "
            "`cuenta`, `contacto_a` y `contacto_b`. En una ilustracion, el "
            "efecto `giro` hace girar el dibujo de la pieza con la posicion.")
      .cpp("gira(clics) gira n clics -negativos, a la izquierda-, gira_a(cuenta) "
           "hasta una cuenta; cuenta(), posicion(), cerrado_a() y cerrado_b()."),
    [](const Instancia& d, NodeMap& n, Netlist&) -> ExtPartBase* {
        const double pasos = d.num("pasos", 30.0);
        const double desfase = d.num("desfase_ms", 1.0), clic = d.num("clic_ms", 5.0);
        if (pasos < 1.0 || pasos != std::floor(pasos) || pasos > 1000.0) {
            SC_REPORT_ERROR("netlist", ("Encoder '" + d.id + "': pasos=\"" + d.txt("pasos") +
                                        "\" no vale; es un entero de 1 a 1000").c_str());
            return nullptr;
        }
        // Los pulsos: pasos/2 (medio ciclo por clic, el de siempre) o pasos
        // (uno entero). Sin el atributo, medio, tambien con pasos impares
        bool entero = false;
        if (!d.txt("pulsos").empty()) {
            const double p = d.num("pulsos", 0.0);
            if (p == pasos) {
                entero = true;
            } else if (p * 2.0 != pasos) {
                char t[160];
                if (std::fmod(pasos, 2.0) == 0.0)
                    std::snprintf(t, sizeof t, "es %g, medio ciclo por clic, o %g, uno entero",
                                  pasos / 2.0, pasos);
                else
                    std::snprintf(t, sizeof t, "es %g, uno entero por clic: con pasos impares "
                                  "no hay medio", pasos);
                SC_REPORT_ERROR("netlist", ("Encoder '" + d.id + "': pulsos=\"" +
                                            d.txt("pulsos") + "\" no vale; " + t).c_str());
                return nullptr;
            }
        }
        if (desfase <= 0.0 || clic <= desfase) {
            SC_REPORT_ERROR("netlist", ("Encoder '" + d.id + "': desfase_ms tiene que ser "
                                        "positivo y menor que clic_ms").c_str());
            return nullptr;
        }
        if (entero && clic <= 3.0 * desfase) {
            SC_REPORT_ERROR("netlist", ("Encoder '" + d.id + "': con un ciclo entero por "
                                        "clic son tres desfases, y desfase_ms tiene que "
                                        "ser menor que un tercio de clic_ms").c_str());
            return nullptr;
        }
        return new Encoder(d.id.c_str(), n[d.nodo_de("a")], n[d.nodo_de("b")],
                           n[d.nodo_de("c")], unsigned(pasos), d.num("r_cerrado", 1.0),
                           desfase, clic, entero);
    });

REGISTRA_PARTE(Tft128x160,
    Ayuda("Una pantalla TFT de 1,8 pulgadas y 128x160 pixeles con su controlador "
          "ST7735S, por SPI de CUATRO hilos: el modulo rojo de ocho pines, con su "
          "regulador de 3,3 V y su retroiluminacion. Lo que se ve es lo que "
          "ensenaria la pantalla de verdad: BLANCA mientras el chip no tiene "
          "tension, esta en reset, dormido o con la pantalla apagada -el cristal es "
          "de los normalmente blancos-; ruido al encenderla sin borrar la memoria; "
          "y la imagen, con MADCTL, desplazamiento, modo parcial, ocho colores e "
          "inversion. Todo con la LUZ del pin LED: sin ella, negro. Las ordenes "
          "del sistema estan todas, tambien las de lectura, que contestan por SDA; "
          "las del panel (B1h-FCh) se aceptan y no cambian nada de lo que se ve.")
      .ejemplo("<componente tipo=\"Tft128x160\" id=\"TFT\">\n"
               "  <pin nombre=\"vcc\"   nodo=\"P1.VCC\"/>\n"
               "  <pin nombre=\"gnd\"   nodo=\"P1.GND\"/>\n"
               "  <pin nombre=\"cs\"    nodo=\"P1.CS\"/>\n"
               "  <pin nombre=\"reset\" nodo=\"P1.RESET\"/>\n"
               "  <pin nombre=\"ad\"    nodo=\"P1.AD\"/>\n"
               "  <pin nombre=\"sda\"   nodo=\"P1.SDA\"/>\n"
               "  <pin nombre=\"sck\"   nodo=\"P1.SCK\"/>\n"
               "  <pin nombre=\"led\"   nodo=\"P1.LED\"/>\n"
               "</componente>")
      .pin("vcc", "obligatorio", "La alimentacion del modulo, de 3,3 a 5 V: va al "
           "regulador de 3,3 V del chip. Con menos de 2,65 V el chip no arranca.")
      .pin("gnd", "obligatorio", "La masa.")
      .pin("cs", "obligatorio", "CSX, la seleccion: con ella alta no atiende.")
      .pin("reset", "obligatorio", "RESX: un pulso bajo de mas de 5 us reinicia el chip, "
           "que no atiende ordenes hasta 5 ms despues.")
      .pin("ad", "obligatorio", "D/CX, el A0: bajo, el byte es una orden; alto, un dato.")
      .pin("sda", "obligatorio", "SDA, el dato: lo toma en el flanco de subida de SCK, y "
           "lo pone el chip al contestar una lectura.")
      .pin("sck", "obligatorio", "SCL, el reloj.")
      .pin("led", "obligatorio", "La retroiluminacion: el anodo de los LEDs, con su "
           "resistencia en la placa. A 3,3 V da la luz entera.")
      .atr("memoria", "128x160",
           "Como direcciona la memoria el ST7735S: 128x160 (GM = 11, la imagen empieza "
           "en la columna 0 y la fila 0) o 132x162 (GM = 00, el de algunos modulos: "
           "lo visible empieza en la columna 2 y la fila 1).")
      .atr("panel", "rgb",
           "El orden de los filtros de color del panel, rgb o bgr. Con uno bgr el rojo "
           "y el azul salen cambiados si el firmware no pone el bit RGB de MADCTL.")
      .atr("vf_luz", "2.9", "La tension de los LEDs de la retroiluminacion, en V.")
      .atr("r_luz", "15", "Su resistencia en la placa, en ohmios.")
      .nota("Deja ver `encendida` (si ensena la memoria), `luz` (mA de la "
            "retroiluminacion) y una IMAGEN, `pantalla`, de 128x160: lo que se ve, que "
            "la ventana pinta encima del dibujo de la pieza. Avisa, una vez cada cosa, "
            "de lo que en la pantalla de verdad saldria mal: ordenes en los 5 ms tras "
            "el reset (se pierden), las esperas de 120 ms de SLPOUT, SLPIN y SWRESET, "
            "un reloj mas rapido que 66 ns de ciclo (150 al leer) y 5 V en sus "
            "entradas, que son de 3,3 V.")
      .cpp("mostrando(), dormida(), encendida(), alimentada(), madctl(), "
           "bits_por_pixel(), ordenes(), pixeles(), luz_ma(); color_en(x, y), el color "
           "que se ve, y memoria(col, fila), lo que hay en la memoria."),
    [](const Instancia& d, NodeMap& n, Netlist&) -> ExtPartBase* {
        const std::string mem = d.txt("memoria").empty() ? "128x160" : d.txt("memoria");
        const std::string pan = d.txt("panel").empty() ? "rgb" : d.txt("panel");
        if (mem != "128x160" && mem != "132x162") {
            SC_REPORT_ERROR("netlist", ("Tft128x160 '" + d.id + "': memoria=\"" + mem +
                                        "\" no vale; es 128x160 o 132x162").c_str());
            return nullptr;
        }
        if (pan != "rgb" && pan != "bgr") {
            SC_REPORT_ERROR("netlist", ("Tft128x160 '" + d.id + "': panel=\"" + pan +
                                        "\" no vale; es rgb o bgr").c_str());
            return nullptr;
        }
        return new Tft128x160(d.id.c_str(), n[d.nodo_de("vcc")], n[d.nodo_de("gnd")],
                              n[d.nodo_de("cs")], n[d.nodo_de("reset")], n[d.nodo_de("ad")],
                              n[d.nodo_de("sda")], n[d.nodo_de("sck")], n[d.nodo_de("led")],
                              mem == "132x162", pan == "bgr", d.num("vf_luz", 2.9),
                              d.num("r_luz", 15.0));
    });

REGISTRA_PARTE(Servo,
    Ayuda("Un SERVO de modelismo, como el SG90: un motor con reductora que lleva "
          "su eje al angulo que pide la ANCHURA del pulso de la senal PWM, que "
          "llega cada `periodo_ms`. `pulso_min_ms` es `angulo_min` y "
          "`pulso_max_ms` es `angulo_max`, en linea recta; fuera de ese rango se "
          "queda en el extremo, y lo dice. Va hacia el angulo a su VELOCIDAD, que "
          "depende de la tension de VCC, y tiene banda muerta. Es una carga de "
          "verdad sobre VCC: poco quieto, mas moviendose y mucho bloqueado. Y al "
          "arrancar el eje esta DONDE SE QUEDO, en un angulo cualquiera del rango, "
          "como el de verdad: el primer pulso lo lleva a su sitio. De giro "
          "continuo (`continuo=\"si\"`) el pulso es una velocidad: el del centro "
          "lo para.")
      .ejemplo("<componente tipo=\"Servo\" id=\"SERVO\" velocidad=\"0.12@5\" aspa=\"cuatro\">\n"
               "  <pin nombre=\"vcc\" nodo=\"P1.VCC\"/>\n"
               "  <pin nombre=\"gnd\" nodo=\"P1.GND\"/>\n"
               "  <pin nombre=\"pwm\" nodo=\"P1.PWM\"/>\n"
               "</componente>")
      .pin("vcc", "obligatorio", "La alimentacion, de `v_min` a `v_max`.")
      .pin("gnd", "obligatorio", "La masa.")
      .pin("pwm", "obligatorio", "La senal: alta de alta impedancia, con umbrales de "
           "1,6 V al subir y 0,8 V al bajar; vale con 3,3 V.")
      .atr("periodo_ms", "20", "El periodo que espera de la senal, en ms. Uno que "
           "llegue a menos de la mitad o a mas del doble se avisa.")
      .atr("angulo_min", "-90", "El angulo del pulso mas corto, en grados.")
      .atr("angulo_max", "90", "El del pulso mas largo. Positivo es en el sentido de "
           "las agujas del reloj, mirando el eje desde arriba.")
      .atr("pulso_min_ms", "1", "La anchura del pulso de `angulo_min`, en ms.")
      .atr("pulso_max_ms", "2", "La del de `angulo_max`.")
      .atr("continuo", "no", "si: de giro continuo. El pulso es la velocidad y el "
           "sentido; el rango de angulos no cuenta.")
      .atr("velocidad", "0.12@4.8",
           "Lo que tarda en girar 60 grados a cada tension: `s@V`, separados por "
           "blancos -`0.12@4.8 0.10@6`-. Entre dos, en linea recta; con uno solo, "
           "la velocidad es proporcional a la tension.")
      .atr("v_min", "4", "Por debajo, en V, el motor no puede con la reductora.")
      .atr("v_max", "7.2", "Lo que aguanta, en V: por encima, lo avisa.")
      .atr("banda_muerta_us", "10", "Un cambio de pulso menor, en us, no lo mueve.")
      .atr("sin_senal", "suelta", "Que hace si deja de llegar senal -tres periodos sin "
           "pulso-: suelta, el analogico, que deja el motor; mantiene, el digital, "
           "que sigue yendo al ultimo angulo.")
      .atr("i_reposo_ma", "6", "Lo que gasta quieto, en mA, a 5 V.")
      .atr("i_marcha_ma", "150", "Lo que gasta moviendose.")
      .atr("i_bloqueo_ma", "650", "Lo que gasta con el eje sujeto y queriendo moverse.")
      .atr("posicion_inicial", "aleatoria", "Donde esta el eje al arrancar: aleatoria, "
           "en cualquier punto del rango, o un angulo en grados.")
      .atr("semilla", "0", "Fija la posicion aleatoria: con la misma semilla, el mismo "
           "angulo. 0, distinta cada vez.")
      .atr("aspa", "dos", "El aspa que lleva en el eje, para el dibujo: una, dos (a "
           "180 grados), cuatro (dos largas y dos cortas, en cruz), seis o disco. Una de "
           "las palas lleva una marca para seguirla con la vista.")
      .atr("color", "azul", "El color del cuerpo en el dibujo: azul o negro.")
      .nota("El dibujo de la pieza elige su cuerpo y su aspa con las variantes "
            "`ID.cuerpo@azul|negro` y `ID.aspa@una|dos|cuatro|seis|disco`, y la "
            "ventana gira el elemento de la pieza con el angulo (el efecto "
            "`angulo`). Deja ver `angulo` (grados), `pulso` (us), `corriente` (mA) y "
            "`rpm`; el MANDO `bloquear` sujeta el eje con la mano. Avisa, una vez "
            "cada cosa, de pulsos fuera de rango o que no lo son, de un periodo que "
            "no es el suyo, de la sobretension y de cuando se queda sin senal.")
      .cpp("angulo(), objetivo(), inicial(), pulso_us(), periodo_ms(), moviendose(), "
           "con_senal(), tension(), corriente_ma(), rpm(), pulsos(); bloquea(si)."),
    [](const Instancia& d, NodeMap& n, Netlist&) -> ExtPartBase* {
        auto mal = [&](const std::string& t) {
            SC_REPORT_ERROR("netlist", ("Servo '" + d.id + "': " + t).c_str());
            return nullptr;
        };
        // Un numero, todo el texto
        auto numero = [](const std::string& t, double& v) {
            if (t.empty()) return false;
            char* fin = nullptr;
            v = std::strtod(t.c_str(), &fin);
            return fin && *fin == '\0' && std::isfinite(v);
        };
        auto lee = [&](const char* clave, double omision, double& v) {
            const std::string t = d.txt(clave);
            if (t.empty()) { v = omision; return true; }
            return numero(t, v);
        };
        ConfigServo c;
        const char* claves[] = {"periodo_ms", "angulo_min", "angulo_max", "pulso_min_ms",
                                "pulso_max_ms", "v_min", "v_max", "banda_muerta_us",
                                "i_reposo_ma", "i_marcha_ma", "i_bloqueo_ma"};
        double* destinos[] = {&c.periodo_ms, &c.angulo_min, &c.angulo_max, &c.pulso_min_ms,
                              &c.pulso_max_ms, &c.v_min, &c.v_max, &c.banda_muerta_us,
                              &c.i_reposo_ma, &c.i_marcha_ma, &c.i_bloqueo_ma};
        for (unsigned k = 0; k < sizeof claves / sizeof *claves; ++k)
            if (!lee(claves[k], *destinos[k], *destinos[k]))
                return mal(std::string(claves[k]) + "=\"" + d.txt(claves[k]) +
                           "\" no es un numero");
        const std::string cont = d.txt("continuo", "no");
        if (cont != "si" && cont != "no") return mal("continuo es si o no");
        c.continuo = cont == "si";
        if (c.periodo_ms < 2.0 || c.periodo_ms > 100.0)
            return mal("periodo_ms tiene que estar entre 2 y 100");
        if (!c.continuo && c.angulo_max <= c.angulo_min)
            return mal("angulo_max tiene que ser mayor que angulo_min");
        if (!c.continuo && c.angulo_max - c.angulo_min > 360.0)
            return mal("el rango de angulos pasa de una vuelta; para girar sin fin, "
                       "continuo=\"si\"");
        if (c.pulso_min_ms < 0.3 || c.pulso_max_ms > 3.0 || c.pulso_max_ms <= c.pulso_min_ms)
            return mal("los pulsos van de 0.3 a 3 ms, y pulso_max_ms mayor que pulso_min_ms");
        if (c.pulso_max_ms >= c.periodo_ms)
            return mal("pulso_max_ms tiene que ser menor que periodo_ms");
        if (c.v_min <= 0.0 || c.v_max <= c.v_min)
            return mal("v_min tiene que ser positivo y menor que v_max");
        if (c.banda_muerta_us < 0.0 || c.banda_muerta_us > 200.0)
            return mal("banda_muerta_us va de 0 a 200");
        if (c.i_reposo_ma < 0.0 || c.i_marcha_ma <= 0.0 || c.i_bloqueo_ma <= 0.0)
            return mal("las corrientes tienen que ser positivas");
        // La velocidad: pares s@V
        const std::string vel = d.txt("velocidad", "0.12@4.8");
        c.velocidad.clear();
        {
            std::string pal;
            std::istringstream is(vel);
            while (is >> pal) {
                const size_t a = pal.find('@');
                double s = 0, v = 0;
                if (a == std::string::npos || !numero(pal.substr(0, a), s) ||
                    !numero(pal.substr(a + 1), v) || s <= 0.0 || v <= 0.0)
                    return mal("velocidad=\"" + vel + "\": cada punto es s@V, los segundos "
                               "por 60 grados a esa tension, los dos positivos (0.12@4.8)");
                c.velocidad.push_back({v, s});
            }
        }
        if (c.velocidad.empty()) return mal("velocidad vacia; es s@V, como 0.12@4.8");
        std::sort(c.velocidad.begin(), c.velocidad.end());
        for (size_t k = 1; k < c.velocidad.size(); ++k)
            if (c.velocidad[k].first == c.velocidad[k - 1].first)
                return mal("velocidad=\"" + vel + "\" da dos veces la misma tension");
        const std::string ss = d.txt("sin_senal", "suelta");
        if (ss != "suelta" && ss != "mantiene") return mal("sin_senal es suelta o mantiene");
        c.mantiene = ss == "mantiene";
        const std::string pi = d.txt("posicion_inicial", "aleatoria");
        if (pi == "aleatoria") {
            c.inicial_aleatoria = true;
        } else {
            c.inicial_aleatoria = false;
            if (!numero(pi, c.posicion_inicial))
                return mal("posicion_inicial es aleatoria o un angulo en grados");
            if (!c.continuo && (c.posicion_inicial < c.angulo_min ||
                                c.posicion_inicial > c.angulo_max))
                return mal("posicion_inicial=\"" + pi + "\" esta fuera del rango de angulos");
        }
        double sem = 0;
        if (!lee("semilla", 0.0, sem) || sem < 0 || sem > 4294967295.0 ||
            sem != std::floor(sem))
            return mal("semilla es un entero de 0 a 4294967295");
        c.semilla = uint32_t(sem);
        const std::string aspa = d.txt("aspa", "dos"), color = d.txt("color", "azul");
        if (aspa != "una" && aspa != "dos" && aspa != "cuatro" && aspa != "seis" &&
            aspa != "disco")
            return mal("aspa=\"" + aspa + "\" no vale; es una, dos, cuatro, seis o disco");
        if (color != "azul" && color != "negro")
            return mal("color=\"" + color + "\" no vale; es azul o negro");
        return new Servo(d.id.c_str(), n[d.nodo_de("vcc")], n[d.nodo_de("gnd")],
                         n[d.nodo_de("pwm")], c);
    });

REGISTRA_PARTE(MotorCC,
    Ayuda("Un MOTOR DE CORRIENTE CONTINUA con reductora -el motorreductor TT "
          "amarillo de 1:48, por omision- y, si se le dan sus cuatro patillas, "
          "un ENCODER incremental en el eje de salida. Entre a y b, una f.e.m. "
          "Ke*w en serie con la resistencia y la INDUCTANCIA del bobinado: con a "
          "mas alto que b gira a la derecha, que es el angulo positivo. La "
          "corriente de la bobina no cambia de golpe: con PWM sube y baja en cada "
          "periodo, y si el puente suelta los bornes sigue por sus diodos, o se "
          "corta si no los hay. El eje tiene su inercia, un rozamiento seco, uno "
          "de arranque mayor y la carga del mando. Las cifras son las de una hoja "
          "de datos: la tension nominal, las rpm y la corriente en vacio, y la de "
          "bloqueo; de ahi salen R y Ke. El encoder es un disco de `ppr` ventanas "
          "con dos sensores en cuadratura: A va delante a la derecha; salidas de "
          "colector abierto con pull-up de 10 kohm a enc_vcc.")
      .ejemplo("<componente tipo=\"MotorCC\" id=\"MOTOR\" ppr=\"24\">\n"
               "  <pin nombre=\"a\"       nodo=\"M.ROJO\"/>\n"
               "  <pin nombre=\"b\"       nodo=\"M.NEGRO\"/>\n"
               "  <pin nombre=\"enc_vcc\" nodo=\"P1.VCC\"/>\n"
               "  <pin nombre=\"enc_gnd\" nodo=\"P1.GND\"/>\n"
               "  <pin nombre=\"enc_a\"   nodo=\"P1.A\"/>\n"
               "  <pin nombre=\"enc_b\"   nodo=\"P1.B\"/>\n"
               "</componente>")
      .pin("a", "obligatorio", "Un borne del motor: el +, el que hace girar a la derecha.")
      .pin("b", "obligatorio", "El otro.")
      .pin("enc_vcc", "con ppr", "La alimentacion del encoder: con menos de 2,5 V sus "
           "salidas se quedan al aire.")
      .pin("enc_gnd", "con ppr", "Su masa.")
      .pin("enc_a", "con ppr", "La salida A: va delante girando a la derecha.")
      .pin("enc_b", "con ppr", "La salida B.")
      .atr("v_nominal", "6", "La tension a la que se dan las demas cifras, en V.")
      .atr("rpm_vacio", "250", "Las rpm del eje de salida en vacio, a v_nominal.")
      .atr("i_vacio_ma", "160", "La corriente en vacio, a v_nominal: el rozamiento.")
      .atr("i_bloqueo_ma", "1500", "La corriente con el eje sujeto, a v_nominal: "
           "R = v_nominal / i_bloqueo.")
      .atr("i_arranque_ma", "250", "La que hace falta para que arranque parado: el "
           "rozamiento de arranque, que es mayor que el de marcha.")
      .atr("tau_ms", "50", "La constante de tiempo mecanica en vacio, en ms: lo que "
           "tarda en llegar al 63 % de su velocidad. De ella sale la inercia.")
      .atr("l_mh", "1.5", "La inductancia del bobinado, en mH. La del TT no la da su "
           "hoja de datos; los motores de su tamano andan entre 0,5 y 3 mH.")
      .atr("reduccion", "48", "La de la reductora: solo para decir las rpm del motor.")
      .atr("v_max", "7.2", "Lo que aguanta, en V: por encima, se avisa.")
      .atr("ppr", "0", "Las ventanas del disco del encoder, los pulsos por vuelta del "
           "eje de salida en cada canal. 0: sin encoder, y sin sus patillas.")
      .atr("enc_i_ma", "20", "Lo que gasta el sensor del encoder a 3,3 V, en mA.")
      .atr("eje_mm", "0", "El diametro de su eje, para ver si encaja con el acople de una "
           "<transmision>; 0, no se comprueba.")
      .atr("posicion_inicial", "0", "El angulo del eje al arrancar, en grados.")
      .nota("Deja ver `angulo` (grados, de 0 a 360, el que sugiere pintar: la "
            "ventana gira el elemento de la pieza con el, el efecto `angulo`), "
            "`rpm` del eje de salida, `corriente` (mA, de a a b) y `tension` (V), "
            "estas dos DE MEDIA -un filtro de 5 ms: lo que marcaria un polimetro con "
            "PWM-; "
            "con encoder, tambien `cuenta` (los cuartos de ciclo, con signo), "
            "`enc_a` y `enc_b`. Los MANDOS: `bloquear`, la mano que sujeta el eje, "
            "y `carga`, un par que se opone al giro, de 0 a 100 % del de bloqueo. "
            "Avisa de la sobretension.")
      .cpp("rpm(), rpm_motor(), angulo(), vueltas(), corriente_ma(), tension(), "
           "fem(), cuenta(), enc_a(), enc_b(); bloquea(si), pon_carga(0..1)."),
    [](const Instancia& d, NodeMap& n, Netlist&) -> ExtPartBase* {
        auto mal = [&](const std::string& t) {
            SC_REPORT_ERROR("netlist", ("MotorCC '" + d.id + "': " + t).c_str());
            return nullptr;
        };
        auto numero = [](const std::string& t, double& v) {
            if (t.empty()) return false;
            char* fin = nullptr;
            v = std::strtod(t.c_str(), &fin);
            return fin && *fin == '\0' && std::isfinite(v);
        };
        ConfigMotorCC c;
        double ppr = 0;
        const char* claves[] = {"v_nominal", "rpm_vacio", "i_vacio_ma", "i_bloqueo_ma",
                                "i_arranque_ma", "tau_ms", "l_mh", "reduccion", "v_max", "ppr",
                                "enc_i_ma", "posicion_inicial", "eje_mm"};
        double* destinos[] = {&c.v_nominal, &c.rpm_vacio, &c.i_vacio_ma, &c.i_bloqueo_ma,
                              &c.i_arranque_ma, &c.tau_ms, &c.l_mh, &c.reduccion, &c.v_max,
                              &ppr, &c.enc_i_ma, &c.posicion_inicial, &c.eje_mm};
        for (unsigned k = 0; k < sizeof claves / sizeof *claves; ++k) {
            const std::string t = d.txt(claves[k]);
            if (!t.empty() && !numero(t, *destinos[k]))
                return mal(std::string(claves[k]) + "=\"" + t + "\" no es un numero");
        }
        if (d.nodo_de("a").empty() || d.nodo_de("b").empty())
            return mal("le faltan sus bornes, <pin nombre=\"a\"> y <pin nombre=\"b\">");
        if (c.v_nominal <= 0 || c.rpm_vacio <= 0 || c.tau_ms <= 0 || c.reduccion <= 0 ||
            c.v_max <= 0 || c.enc_i_ma <= 0)
            return mal("v_nominal, rpm_vacio, tau_ms, reduccion, v_max y enc_i_ma tienen que "
                       "ser positivos");
        if (c.l_mh < 0.001 || c.l_mh > 1000.0)
            return mal("l_mh va de 0.001 a 1000 mH");
        if (c.i_vacio_ma <= 0 || c.i_bloqueo_ma <= c.i_vacio_ma)
            return mal("las corrientes van i_vacio_ma > 0 e i_bloqueo_ma mayor que ella");
        if (c.i_arranque_ma < c.i_vacio_ma || c.i_arranque_ma >= c.i_bloqueo_ma)
            return mal("i_arranque_ma va de i_vacio_ma a i_bloqueo_ma: arrancar cuesta mas "
                       "que seguir, y menos que el bloqueo");
        if (ppr < 0 || ppr > 10000 || ppr != std::floor(ppr))
            return mal("ppr es un entero de 0 a 10000");
        c.ppr = unsigned(ppr);
        const char* enc[4] = {"enc_vcc", "enc_gnd", "enc_a", "enc_b"};
        unsigned con = 0;
        for (const char* e : enc) con += d.nodo_de(e).empty() ? 0u : 1u;
        if (c.ppr && con != 4)
            return mal("con ppr, el encoder lleva sus cuatro patillas: enc_vcc, enc_gnd, "
                       "enc_a y enc_b");
        if (!c.ppr && con)
            return mal("las patillas del encoder piden ppr=, los pulsos por vuelta");
        if (!c.ppr)
            return new MotorCC(d.id.c_str(), n[d.nodo_de("a")], n[d.nodo_de("b")], c);
        return new MotorCC(d.id.c_str(), n[d.nodo_de("a")], n[d.nodo_de("b")], c,
                           &n[d.nodo_de("enc_vcc")], &n[d.nodo_de("enc_gnd")],
                           &n[d.nodo_de("enc_a")], &n[d.nodo_de("enc_b")]);
    });

// Un diametro en mm, sin ceros de sobra: 6.35, 5, 8
inline std::string num_mm(double d) {
    char b[32];
    std::snprintf(b, sizeof b, "%.2f", d);
    std::string t = b;
    while (!t.empty() && t.back() == '0') t.pop_back();
    if (!t.empty() && t.back() == '.') t.pop_back();
    return t;
}

REGISTRA_PARTE(Volante,
    Ayuda("UN VOLANTE: una inercia en un eje, con su rozamiento seco y viscoso, y "
          "nada mas. Va en una <transmision> detras de un motor (parts/cadena.h): la "
          "cadena suma su inercia a la del motor y la integra con el, y el motor "
          "tarda mas en arrancar y en pararse. Con uno de inercia conocida, la "
          "constante de tiempo del motor es la que sale de la cuenta, "
          "tau = (J_motor + J_volante)·R / (Ke·Kt). Suelto, sin transmision, no se "
          "mueve.")
      .ejemplo("<componente tipo=\"Volante\" id=\"V\" diametro_mm=\"60\" espesor_mm=\"10\"/>\n"
               "<transmision id=\"EJE\" cadena=\"MOTOR V\"/>")
      .sin_terminales("No va a ningun nodo: es una pieza mecanica, y lo que la une al "
                      "motor es la <transmision> que los nombra a los dos.")
      .atr("inercia_gcm2", "", "Su inercia en g·cm² (1 g·cm² = 1e-7 kg·m²). O esta, o "
           "diametro_mm y espesor_mm.")
      .atr("diametro_mm", "", "El diametro de un disco macizo de acero (7850 kg/m³): la "
           "inercia sale de J = m·r²/2.")
      .atr("espesor_mm", "", "Y su espesor.")
      .atr("rozamiento_ncm", "0", "Su rozamiento seco, en N·cm: el de sus rodamientos.")
      .atr("viscoso_mnms", "0", "Su rozamiento viscoso, en mN·m por rad/s.")
      .nota("Deja ver `angulo` (grados, de 0 a 360, el que sugiere pintar: la ventana "
            "gira el elemento con el) y `rpm`.")
      .cpp("angulo(), rpm(), vueltas(), inercia() (kg·m²)."),
    [](const Instancia& d, NodeMap&, Netlist&) -> ExtPartBase* {
        auto mal = [&](const std::string& t) {
            SC_REPORT_ERROR("netlist", ("Volante '" + d.id + "': " + t).c_str());
            return nullptr;
        };
        if (!d.pines.empty()) return mal("no lleva patillas: lo une al motor una <transmision>");
        const bool por_j = !d.txt("inercia_gcm2").empty();
        const bool por_disco = !d.txt("diametro_mm").empty() || !d.txt("espesor_mm").empty();
        if (por_j == por_disco)
            return mal("su inercia es inercia_gcm2, o diametro_mm y espesor_mm; una de las dos");
        double j = 0.0;
        if (por_j) {
            j = d.num("inercia_gcm2", 0.0) * 1e-7;
        } else {
            const double dm = d.num("diametro_mm", 0.0) * 1e-3, e = d.num("espesor_mm", 0.0) * 1e-3;
            if (dm <= 0 || e <= 0) return mal("diametro_mm y espesor_mm tienen que ser positivos");
            const double r = dm / 2.0, m = 7850.0 * 3.14159265358979323846 * r * r * e;
            j = m * r * r / 2.0;
        }
        const double f = d.num("rozamiento_ncm", 0.0) * 1e-2, b = d.num("viscoso_mnms", 0.0) * 1e-3;
        if (j <= 0 || f < 0 || b < 0)
            return mal("la inercia tiene que ser positiva, y los rozamientos no negativos");
        return new Volante(d.id.c_str(), j, f, b);
    });

REGISTRA_PARTE(Reductora,
    Ayuda("UNA REDUCTORA en una cadena (parts/transmision.h): una relacion -vueltas de "
          "su entrada por cada una de su salida-, un rendimiento directo y otro inverso "
          "-cero o menos en un sinfin que se sujeta solo: la carga no puede mover el "
          "motor-, una holgura en minutos de arco, la inercia de su entrada y un par "
          "maximo en su salida, que se avisa si se pasa. Va en una <transmision>.")
      .ejemplo("<componente tipo=\"Reductora\" id=\"R\" relacion=\"5\" rendimiento=\"0.9\"\n"
               "            holgura_arcmin=\"15\" inercia_gcm2=\"8\" par_max_nm=\"6\"/>")
      .sin_terminales("Es una pieza mecanica: la une su <transmision>.")
      .atr("relacion", "3", "Vueltas de la entrada por cada una de la salida.")
      .atr("rendimiento", "0.9", "El directo, de 0 a 1.")
      .atr("rendimiento_inverso", "el directo", "El de cuando la carga mueve al motor; cero "
           "o menos, se sujeta sola (un sinfin).")
      .atr("holgura_arcmin", "0", "En minutos de arco, en la salida: una zona muerta.")
      .atr("inercia_gcm2", "0", "La de su entrada.")
      .atr("par_max_nm", "0", "El par de su salida que aguanta; 0, sin limite.")
      .atr("entrada_mm, salida_mm", "0", "Los diametros de sus ejes, para ver si encajan.")
      .nota("Deja ver `angulo` y `rpm` de su salida.")
      .cpp("rpm_salida(), par_salida(), config()."),
    [](const Instancia& d, NodeMap&, Netlist&) -> ExtPartBase* {
        auto mal = [&](const std::string& t) {
            SC_REPORT_ERROR("netlist", ("Reductora '" + d.id + "': " + t).c_str());
            return nullptr;
        };
        if (!d.pines.empty()) return mal("no lleva patillas: la une su <transmision>");
        ConfigReductora c;
        c.relacion = d.num("relacion", c.relacion);
        c.rendimiento = d.num("rendimiento", c.rendimiento);
        c.rendimiento_inverso = d.txt("rendimiento_inverso").empty() ? -1.0
                              : d.num("rendimiento_inverso", 0.0);
        c.holgura_arcmin = d.num("holgura_arcmin", 0.0);
        c.inercia_gcm2 = d.num("inercia_gcm2", 0.0);
        c.par_max_nm = d.num("par_max_nm", 0.0);
        c.entrada_mm = d.num("entrada_mm", 0.0);
        c.salida_mm = d.num("salida_mm", 0.0);
        if (c.relacion <= 0) return mal("relacion es positiva");
        if (c.rendimiento <= 0 || c.rendimiento > 1) return mal("rendimiento va de 0 a 1");
        if (c.rendimiento_inverso > 1 || (c.rendimiento_inverso < -0.5 && !d.txt("rendimiento_inverso").empty()))
            return mal("rendimiento_inverso va de -0,5 a 1: cero o menos, se sujeta sola");
        if (c.holgura_arcmin < 0 || c.inercia_gcm2 < 0 || c.par_max_nm < 0)
            return mal("holgura_arcmin, inercia_gcm2 y par_max_nm no pueden ser negativos");
        return new Reductora(d.id.c_str(), c);
    });

REGISTRA_PARTE(Acople,
    Ayuda("UN ACOPLE entre el eje del motor y el del husillo (parts/transmision.h): una "
          "inercia y, si acaso, una holgura -la estrella de uno de mordaza-. Sus dos "
          "diametros tienen que encajar con el eje de delante y el de detras: la "
          "<transmision> lo comprueba, y un acople de 5 mm en un eje de 6,35 no se "
          "monta.")
      .ejemplo("<componente tipo=\"Acople\" id=\"A\" tipo_acople=\"espiral\" d1_mm=\"5\" d2_mm=\"8\"/>")
      .sin_terminales("Es una pieza mecanica: la une su <transmision>.")
      .atr("tipo_acople", "espiral", "espiral, mordaza o fuelle: para el dibujo y los mensajes.")
      .atr("d1_mm, d2_mm", "0", "El agujero del lado del motor y el del husillo; 0, no se "
           "comprueba.")
      .atr("inercia_gcm2", "2", "La suya.")
      .atr("holgura_arcmin", "0", "En minutos de arco.")
      .nota("Deja ver `angulo`.")
      .cpp("config()."),
    [](const Instancia& d, NodeMap&, Netlist&) -> ExtPartBase* {
        auto mal = [&](const std::string& t) {
            SC_REPORT_ERROR("netlist", ("Acople '" + d.id + "': " + t).c_str());
            return nullptr;
        };
        if (!d.pines.empty()) return mal("no lleva patillas: lo une su <transmision>");
        ConfigAcople c;
        c.tipo = d.txt("tipo_acople", "espiral");
        c.d1_mm = d.num("d1_mm", 0.0);
        c.d2_mm = d.num("d2_mm", 0.0);
        c.inercia_gcm2 = d.num("inercia_gcm2", c.inercia_gcm2);
        c.holgura_arcmin = d.num("holgura_arcmin", 0.0);
        if (c.tipo != "espiral" && c.tipo != "mordaza" && c.tipo != "fuelle")
            return mal("tipo_acople es espiral, mordaza o fuelle");
        if (c.d1_mm < 0 || c.d2_mm < 0 || c.inercia_gcm2 < 0 || c.holgura_arcmin < 0)
            return mal("los diametros, la inercia y la holgura no pueden ser negativos");
        return new Acople(d.id.c_str(), c);
    });

REGISTRA_PARTE(Husillo,
    Ayuda("UN HUSILLO CON SU TUERCA (parts/transmision.h): trapezoidal (Tr), ACME o de "
          "bolas. Pasa el giro a avance: su relacion es 2·pi/avance. EL RENDIMIENTO NO SE "
          "DA, SE CALCULA: del angulo de la helice, atan(avance/(pi·d_medio)), y del "
          "rozamiento de la tuerca, mu. Con el, el inverso y el AUTOBLOQUEO: un Tr8x2 "
          "sujeta solo un eje Z; uno de bolas, no. Su inercia, la de un cilindro de acero. "
          "La holgura de su tuerca. Avisa de pasar de su velocidad critica y, si es de "
          "bolas, de su DN.")
      .ejemplo("<componente tipo=\"Husillo\" id=\"H\" rosca=\"Tr\" diametro_mm=\"8\" avance_mm=\"2\"\n"
               "            paso_mm=\"2\" mu=\"0.15\" longitud_mm=\"350\" holgura_mm=\"0.02\"/>")
      .sin_terminales("Es una pieza mecanica: la une su <transmision>.")
      .atr("rosca", "Tr", "Tr (30°), ACME (29°) o bolas.")
      .atr("diametro_mm", "8", "El nominal.")
      .atr("avance_mm", "8", "Lo que avanza la tuerca por vuelta.")
      .atr("paso_mm", "2", "El de la rosca: avance/entradas. Un Tr8x8 tiene cuatro entradas "
           "de 2 mm.")
      .atr("mu", "0.15", "El rozamiento de la tuerca: 0,15 laton o bronce en acero, 0,1 POM, "
           "0,005 bolas.")
      .atr("longitud_mm", "350", "Su largo: su inercia y su velocidad critica.")
      .atr("apoyos", "fijo-apoyado", "fijo-libre, apoyado-apoyado, fijo-apoyado o fijo-fijo: la "
           "velocidad critica.")
      .atr("holgura_mm", "0", "La de su tuerca: unas centesimas simple, casi nada doble o "
           "antiholgura.")
      .atr("extremo_mm", "el nominal", "El del extremo que va al acople (un 1605 mecanizado, 10).")
      .nota("Deja ver `angulo` y `rpm`. Al montar dice su angulo de helice, sus dos "
            "rendimientos y si se sujeta solo.")
      .cpp("lambda_grados(), rendimiento_directo(), rendimiento_inv(), se_sujeta(), "
           "velocidad_critica(), fuerza_de(par), rpm()."),
    [](const Instancia& d, NodeMap&, Netlist&) -> ExtPartBase* {
        auto mal = [&](const std::string& t) {
            SC_REPORT_ERROR("netlist", ("Husillo '" + d.id + "': " + t).c_str());
            return nullptr;
        };
        if (!d.pines.empty()) return mal("no lleva patillas: lo une su <transmision>");
        ConfigHusillo c;
        c.rosca = d.txt("rosca", "Tr");
        c.diametro_mm = d.num("diametro_mm", c.diametro_mm);
        c.avance_mm = d.num("avance_mm", c.avance_mm);
        c.paso_mm = d.num("paso_mm", c.rosca == "bolas" ? c.avance_mm : 2.0);
        c.mu = d.num("mu", c.rosca == "bolas" ? 0.005 : 0.15);
        c.longitud_mm = d.num("longitud_mm", c.longitud_mm);
        c.apoyos = d.txt("apoyos", "fijo-apoyado");
        c.holgura_mm = d.num("holgura_mm", 0.0);
        c.extremo_mm = d.num("extremo_mm", 0.0);
        if (c.rosca != "Tr" && c.rosca != "ACME" && c.rosca != "bolas")
            return mal("rosca es Tr, ACME o bolas");
        if (c.diametro_mm <= 0 || c.avance_mm <= 0 || c.paso_mm <= 0 || c.longitud_mm <= 0)
            return mal("diametro_mm, avance_mm, paso_mm y longitud_mm son positivos");
        if (c.paso_mm >= c.diametro_mm) return mal("paso_mm tiene que ser menor que el diametro");
        if (c.mu < 0 || c.mu > 1) return mal("mu va de 0 a 1");
        if (c.apoyos != "fijo-libre" && c.apoyos != "apoyado-apoyado" &&
            c.apoyos != "fijo-apoyado" && c.apoyos != "fijo-fijo")
            return mal("apoyos es fijo-libre, apoyado-apoyado, fijo-apoyado o fijo-fijo");
        if (c.holgura_mm < 0 || c.extremo_mm < 0) return mal("holgura_mm y extremo_mm no pueden ser negativos");
        return new Husillo(d.id.c_str(), c);
    });

REGISTRA_PARTE(Carro,
    Ayuda("UN CARRO, con sus guias y lo que lleva encima (parts/transmision.h): una masa, "
          "un rozamiento seco y otro viscoso, un recorrido con TOPES DUROS -llegar a uno "
          "para la cadena en seco: un paso a paso pierde pasos, uno de continua pide la "
          "corriente de bloqueo- y, si es vertical, SU PESO, que empuja hacia abajo. Va "
          "detras de un husillo: su entrada es lineal. Su posicion, en mm, es lo que mueve "
          "el dibujo.")
      .ejemplo("<componente tipo=\"Carro\" id=\"CZ\" eje=\"z\" masa_kg=\"1.2\" rozamiento_n=\"4\"\n"
               "            recorrido_mm=\"72\" posicion_mm=\"60\" vertical=\"si\"/>")
      .sin_terminales("Es una pieza mecanica: la une su <transmision>.")
      .atr("masa_kg", "1", "La del carro y lo que lleva: el X lleva el Z, el Z el cabezal.")
      .atr("rozamiento_n", "5", "El seco de sus guias, en N.")
      .atr("viscoso_ns_m", "0", "El viscoso, en N·s/m.")
      .atr("recorrido_mm", "300", "De tope a tope.")
      .atr("posicion_mm", "0", "Donde empieza, desde el tope de abajo.")
      .atr("vertical", "no", "si: con su peso, hacia las posiciones bajas.")
      .atr("eje", "x", "x, y o z: para los mensajes.")
      .nota("Deja ver `posicion` (mm), `velocidad` (mm/s) y la alarma `en_tope`. Su mando es "
            "`fuerza`, en N: la de fuera, la del corte (positiva, hacia arriba del "
            "recorrido). Avisa de cada choque contra un tope.")
      .cpp("posicion_mm(), velocidad_mm_s(), en_tope(), choques(), pon_fuerza(N)."),
    [](const Instancia& d, NodeMap&, Netlist&) -> ExtPartBase* {
        auto mal = [&](const std::string& t) {
            SC_REPORT_ERROR("netlist", ("Carro '" + d.id + "': " + t).c_str());
            return nullptr;
        };
        if (!d.pines.empty()) return mal("no lleva patillas: lo une su <transmision>");
        ConfigCarro c;
        c.masa_kg = d.num("masa_kg", c.masa_kg);
        c.rozamiento_n = d.num("rozamiento_n", c.rozamiento_n);
        c.viscoso_ns_m = d.num("viscoso_ns_m", 0.0);
        c.recorrido_mm = d.num("recorrido_mm", c.recorrido_mm);
        c.posicion_mm = d.num("posicion_mm", 0.0);
        c.vertical = d.si("vertical", false);
        c.eje = d.txt("eje", "x");
        if (c.masa_kg <= 0 || c.recorrido_mm <= 0) return mal("masa_kg y recorrido_mm son positivos");
        if (c.rozamiento_n < 0 || c.viscoso_ns_m < 0) return mal("los rozamientos no pueden ser negativos");
        if (c.posicion_mm < 0 || c.posicion_mm > c.recorrido_mm)
            return mal("posicion_mm va de 0 a recorrido_mm");
        return new Carro(d.id.c_str(), c);
    });

REGISTRA_PARTE(Freno,
    Ayuda("UN FRENO DE MUELLE (parts/transmision.h), como los BWA y BCD de Nanotec: "
          "frena SIN corriente y se suelta con la suya. Una bobina de V²/P ohmios entre a "
          "y b, que se suelta con el 70 % de su tension y se echa por debajo del 25 %, "
          "cada cosa con su retardo; echado, su par de retencion entra en la cadena como "
          "rozamiento. Va en una <transmision>, normalmente pegado al motor.")
      .ejemplo("<componente tipo=\"Freno\" id=\"F\" v_nominal=\"24\" potencia_w=\"8\" par_ncm=\"50\">\n"
               "  <pin nombre=\"a\" nodo=\"BRK+\"/> <pin nombre=\"b\" nodo=\"BRK-\"/>\n"
               "</componente>")
      .pin("a, b", "obligatorios", "Los dos hilos de su bobina.")
      .atr("v_nominal", "24", "La tension de su bobina.")
      .atr("potencia_w", "8", "Lo que gasta suelto: la bobina es de V²/P.")
      .atr("par_ncm", "50", "El de retencion, en N·cm.")
      .atr("suelta_ms, echa_ms", "30, 20", "Lo que tarda en soltarse y en echarse "
           "(estimados: las fichas no los dan).")
      .atr("eje_mm", "0", "El diametro de su eje, para ver si encaja.")
      .nota("Deja ver `suelto`, `corriente` (mA) y la alarma `patina`: echado y girando.")
      .cpp("suelto(), corriente_ma(), r_bobina()."),
    [](const Instancia& d, NodeMap& n, Netlist&) -> ExtPartBase* {
        auto mal = [&](const std::string& t) {
            SC_REPORT_ERROR("netlist", ("Freno '" + d.id + "': " + t).c_str());
            return nullptr;
        };
        if (d.nodo_de("a").empty() || d.nodo_de("b").empty())
            return mal("lleva su bobina: <pin nombre=\"a\"> y <pin nombre=\"b\">");
        ConfigFreno c;
        c.v_nominal = d.num("v_nominal", c.v_nominal);
        c.potencia_w = d.num("potencia_w", c.potencia_w);
        c.par_ncm = d.num("par_ncm", c.par_ncm);
        c.suelta_ms = d.num("suelta_ms", c.suelta_ms);
        c.echa_ms = d.num("echa_ms", c.echa_ms);
        c.eje_mm = d.num("eje_mm", 0.0);
        if (c.v_nominal <= 0 || c.potencia_w <= 0 || c.par_ncm <= 0)
            return mal("v_nominal, potencia_w y par_ncm son positivos");
        if (c.suelta_ms < 0 || c.echa_ms < 0) return mal("los retardos no pueden ser negativos");
        return new Freno(d.id.c_str(), n[d.nodo_de("a")], n[d.nodo_de("b")], c);
    });

// ---------------------------------------------------------------------------
// LO QUE RODEA A LOS EJES DE UNA FRESADORA (F3, parts/maquina.h)
// ---------------------------------------------------------------------------
namespace detalle_maquina {
inline Carro* carro(const Instancia& d, Netlist& red, const char* nombre = "carro") {
    const std::string r = d.ref_de(nombre);
    if (r.empty()) {
        SC_REPORT_ERROR("netlist", (d.id + ": le falta <ref nombre=\"" + std::string(nombre) +
                                    "\" componente=\"...\"/>, el Carro que lo acciona").c_str());
        return nullptr;
    }
    Carro* c = red.como<Carro>(r);
    if (!c)
        SC_REPORT_ERROR("netlist", (d.id + ": el Carro '" + r + "' no existe o todavia no se ha "
                                    "construido: va antes").c_str());
    return c;
}
} // namespace detalle_maquina

REGISTRA_PARTE(FinalCarrera,
    Ayuda("UN FINAL DE CARRERA: un microinterruptor que pisa un Carro al pasar por una "
          "posicion, con sus contactos COM, NO y NC. El homing ($H) y los limites duros "
          "de una fresadora. Con lado=min se pisa con el carro por debajo de posicion_mm; "
          "con lado=max, por encima; y para soltarlo hay que volver histeresis_mm. Lo "
          "habitual: COM a masa y NO al pin, con su pull-up: pisado, se lee bajo.")
      .ejemplo("<componente tipo=\"FinalCarrera\" id=\"FX\" posicion_mm=\"1\" lado=\"min\">\n"
               "  <ref nombre=\"carro\" componente=\"CX\"/>\n"
               "  <pin nombre=\"com\" nodo=\"GND\"/> <pin nombre=\"no\" nodo=\"LIM_X\"/>\n"
               "</componente>")
      .pin("com", "obligatorio", "El comun.")
      .pin("no, nc", "uno o los dos", "El normalmente abierto y el normalmente cerrado.")
      .ref("carro", "El Carro que lo pisa, declarado antes.", "Carro")
      .atr("posicion_mm", "1", "Donde se pisa, en la posicion del carro.")
      .atr("lado", "min", "min: pisado por debajo; max: por encima.")
      .atr("histeresis_mm", "0.02", "Lo que hay que volver para soltarlo.")
      .nota("Deja ver la alarma `pisado`.")
      .cpp("pisado(), veces(), carro()."),
    [](const Instancia& d, NodeMap& n, Netlist& red) -> ExtPartBase* {
        auto mal = [&](const std::string& t) {
            SC_REPORT_ERROR("netlist", ("FinalCarrera '" + d.id + "': " + t).c_str());
            return nullptr;
        };
        Carro* c = detalle_maquina::carro(d, red);
        if (!c) return nullptr;
        if (d.nodo_de("com").empty()) return mal("le falta <pin nombre=\"com\">");
        if (d.nodo_de("no").empty() && d.nodo_de("nc").empty())
            return mal("lleva <pin nombre=\"no\">, <pin nombre=\"nc\"> o los dos");
        ConfigFinalCarrera k;
        k.posicion_mm = d.num("posicion_mm", k.posicion_mm);
        const std::string lado = d.txt("lado", "min");
        if (lado != "min" && lado != "max") return mal("lado es min o max");
        k.lado_max = lado == "max";
        k.histeresis_mm = d.num("histeresis_mm", k.histeresis_mm);
        if (k.histeresis_mm < 0) return mal("histeresis_mm no puede ser negativa");
        auto nd = [&](const char* t) -> analog_net_if* {
            return d.nodo_de(t).empty() ? nullptr : &n[d.nodo_de(t)];
        };
        return new FinalCarrera(d.id.c_str(), *c, k, n[d.nodo_de("com")], nd("no"), nd("nc"));
    });

REGISTRA_PARTE(Sonda,
    Ayuda("LA SONDA DE HERRAMIENTA: una placa de contacto sobre la pieza, para el cero de "
          "Z (G38.2). La fresa la toca cuando el Carro Z baja hasta altura_mm, y entonces "
          "cierra el circuito entre sus dos pinzas: la de la placa -al pin de la sonda, con "
          "su pull-up- y la de la fresa -a masa-. El mando `puesta` la pone o la quita.")
      .ejemplo("<componente tipo=\"Sonda\" id=\"PRB\" altura_mm=\"20\">\n"
               "  <ref nombre=\"carro\" componente=\"CZ\"/>\n"
               "  <pin nombre=\"placa\" nodo=\"PROBE\"/> <pin nombre=\"fresa\" nodo=\"GND\"/>\n"
               "</componente>")
      .pin("placa, fresa", "obligatorios", "Las dos pinzas.")
      .ref("carro", "El Carro Z, declarado antes.", "Carro")
      .atr("altura_mm", "20", "La posicion del carro Z con la fresa tocando la placa.")
      .atr("puesta", "si", "si: la placa esta en la mesa al arrancar.")
      .nota("Deja ver `toca`; su mando es `puesta`.")
      .cpp("toca(), altura_mm(), puesta(), pon(si)."),
    [](const Instancia& d, NodeMap& n, Netlist& red) -> ExtPartBase* {
        Carro* c = detalle_maquina::carro(d, red);
        if (!c) return nullptr;
        if (d.nodo_de("placa").empty() || d.nodo_de("fresa").empty()) {
            SC_REPORT_ERROR("netlist", ("Sonda '" + d.id + "': lleva sus dos pinzas, placa y "
                                        "fresa").c_str());
            return nullptr;
        }
        return new Sonda(d.id.c_str(), *c, d.num("altura_mm", 20.0), n[d.nodo_de("placa")],
                         n[d.nodo_de("fresa")], d.si("puesta", true));
    });

REGISTRA_PARTE(Interruptor,
    Ayuda("UN INTERRUPTOR A MANO con uno o dos contactos, cada uno normalmente cerrado o "
          "abierto (contactos=), con enclavamiento o sin el. Una SETA DE EMERGENCIA es uno "
          "enclavado de dos contactos: el NC corta la potencia de los drivers -no basta "
          "con avisar al MCU-, y el NO le avisa. Su mando es `pulsar`: un boton, o una "
          "casilla si se enclava.")
      .ejemplo("<componente tipo=\"Interruptor\" id=\"SETA\" contactos=\"NC NO\" enclavado=\"si\">\n"
               "  <pin nombre=\"a1\" nodo=\"V24\"/> <pin nombre=\"b1\" nodo=\"VMOT\"/>\n"
               "  <pin nombre=\"a2\" nodo=\"ABORT\"/> <pin nombre=\"b2\" nodo=\"GND\"/>\n"
               "</componente>")
      .pin("a1, b1", "obligatorios", "El primer contacto.")
      .pin("a2, b2", "opcionales", "El segundo.")
      .atr("contactos", "NC", "NC o NO por contacto: \"NC NO\".")
      .atr("enclavado", "no", "si: se queda pulsado hasta que se suelta (una seta).")
      .atr("pulsado", "no", "si: empieza pulsado.")
      .nota("Deja ver la alarma `pulsado`.")
      .cpp("pulsado(), pulsa(si)."),
    [](const Instancia& d, NodeMap& n, Netlist&) -> ExtPartBase* {
        auto mal = [&](const std::string& t) {
            SC_REPORT_ERROR("netlist", ("Interruptor '" + d.id + "': " + t).c_str());
            return nullptr;
        };
        if (d.nodo_de("a1").empty() || d.nodo_de("b1").empty())
            return mal("lleva su primer contacto, a1 y b1");
        const bool dos = !d.nodo_de("a2").empty() || !d.nodo_de("b2").empty();
        if (dos && (d.nodo_de("a2").empty() || d.nodo_de("b2").empty()))
            return mal("el segundo contacto lleva a2 y b2");
        const std::string t = d.txt("contactos", dos ? "NC NC" : "NC");
        bool nc[2] = {true, true};
        size_t k = 0, i = 0;
        while (i < t.size()) {
            while (i < t.size() && t[i] == ' ') ++i;
            size_t j = i;
            while (j < t.size() && t[j] != ' ') ++j;
            if (j > i) {
                const std::string w = t.substr(i, j - i);
                if (k >= 2 || (w != "NC" && w != "NO")) return mal("contactos es NC o NO por contacto");
                nc[k++] = w == "NC";
            }
            i = j;
        }
        if (k != (dos ? 2u : 1u)) return mal("contactos= dice uno por contacto");
        auto nd = [&](const char* p) -> analog_net_if* {
            return d.nodo_de(p).empty() ? nullptr : &n[d.nodo_de(p)];
        };
        Interruptor* s = new Interruptor(d.id.c_str(), n[d.nodo_de("a1")], n[d.nodo_de("b1")],
                                         nd("a2"), nd("b2"), nc[0], nc[1], d.si("enclavado", false));
        if (d.si("pulsado", false)) s->pulsa(true);
        return s;
    });

REGISTRA_PARTE(Cotas,
    Ayuda("LAS COTAS de una fresadora: la posicion de sus tres Carro, X, Y y Z, en mm, como "
          "el display de un control numerico. Es lo que pide el efecto display del dibujo, y "
          "el desplaza de un elemento que se mueve con dos ejes a la vez -la herramienta en "
          "el alzado, con X y Z-.")
      .ejemplo("<componente tipo=\"Cotas\" id=\"MAQ\">\n"
               "  <ref nombre=\"x\" componente=\"CX\"/> <ref nombre=\"y\" componente=\"CY\"/>\n"
               "  <ref nombre=\"z\" componente=\"CZ\"/>\n"
               "</componente>")
      .sin_terminales("No va a ningun nodo: lee la posicion de los carros.")
      .ref("x, y, z", "Los tres Carro, declarados antes. Alguno puede faltar.", "Carro")
      .nota("Deja ver `x`, `y` y `z`, en mm.")
      .cpp("cota(k)."),
    [](const Instancia& d, NodeMap&, Netlist& red) -> ExtPartBase* {
        const Carro* c[3] = {nullptr, nullptr, nullptr};
        const char* nm[3] = {"x", "y", "z"};
        for (int k = 0; k < 3; ++k) {
            const std::string r = d.ref_de(nm[k]);
            if (r.empty()) continue;
            c[k] = red.como<Carro>(r);
            if (!c[k]) {
                SC_REPORT_ERROR("netlist", ("Cotas '" + d.id + "': el Carro '" + r +
                                            "' no existe o todavia no se ha construido").c_str());
                return nullptr;
            }
        }
        if (!c[0] && !c[1] && !c[2]) {
            SC_REPORT_ERROR("netlist", ("Cotas '" + d.id + "': no lleva ningun carro: "
                                        "<ref nombre=\"x\" componente=\"...\"/>").c_str());
            return nullptr;
        }
        return new Cotas(d.id.c_str(), c[0], c[1], c[2]);
    });

REGISTRA_PARTE(Pieza,
    Ayuda("LA PIEZA QUE SE MECANIZA: un bloque sujeto a la mesa, con un mapa de alturas que "
          "la fresa va comiendo. La fresa esta donde la ponen los tres Carro: su punta, en "
          "(X - x_mm, Y - y_mm) de la pieza y a Z - mesa_mm por encima de la mesa. Es plana, "
          "en V o de bola, y al moverse barre su perfil y deja en cada celda lo mas bajo. "
          "Ensena la pieza desde arriba -mas oscura cuanto mas honda- en su imagen, que sale "
          "a trozos. Con fuerzas=si, el corte (Kienzle, con el k_c1.1 del material) frena "
          "el cabezal y resiste el avance de los carros.")
      .ejemplo("<componente tipo=\"Pieza\" id=\"PZA\" material=\"mdf\"\n"
               "     largo_mm=\"100\" ancho_mm=\"60\" espesor_mm=\"12\"\n"
               "     x_mm=\"100\" y_mm=\"70\" mesa_mm=\"3\" fresa=\"plana\">\n"
               "  <ref nombre=\"x\" componente=\"CX\"/> <ref nombre=\"y\" componente=\"CY\"/>\n"
               "  <ref nombre=\"z\" componente=\"CZ\"/>\n"
               "</componente>")
      .sin_terminales("No va a ningun nodo: la mueven los carros.")
      .ref("x, y, z", "Los tres Carro, declarados antes.", "Carro")
      .ref("cabezal", "(opcional) El MotorCC que hace girar la fresa: el corte lo frena. En un "
                      "<sistema>, de otra placa: <ref pieza=\"M/PZA\" nombre=\"cabezal\" "
                      "componente=\"C/MOTOR\"/>.", "MotorCC")
      .atr("material", "mdf", "mdf, madera, metacrilato o aluminio: su color y su k_c1.1.")
      .atr("largo_mm, ancho_mm", "100, 60", "En X y en Y.")
      .atr("espesor_mm", "12", "En Z.")
      .atr("x_mm, y_mm", "100, 70", "Los carros X e Y con la fresa en la esquina (0, 0).")
      .atr("mesa_mm", "3", "El carro Z con la punta de la fresa tocando la mesa.")
      .atr("celda_mm", "0.25", "El lado de una celda del mapa: un pixel de la imagen.")
      .atr("fresa", "plana", "plana, v o bola.")
      .atr("fresa_mm", "3.175", "Su diametro.")
      .atr("angulo_v", "60", "El de la punta de una fresa en V, en grados.")
      .atr("filos", "2", "Para el espesor de viruta.")
      .atr("rpm", "10000", "La fresa, si no hay ref cabezal.")
      .atr("fuerzas", "si", "si: el corte frena el cabezal y resiste el avance.")
      .atr("mapa", "", "Un fichero: al acabar, las alturas en CSV, una fila por celda en Y.")
      .nota("Deja ver quitado (mm3), hondo (mm), q (mm3/s), par (N cm), fuerza (N), mesa "
            "-el carro Y, para mover la imagen con la mesa- y la alarma choque -la fresa en "
            "la mesa-; su imagen, pieza; su mando, nueva.")
      .cpp("altura(i, j), nx(), ny(), quitado_mm3(), hondo_mm(), guarda_mapa(ruta)."),
    [](const Instancia& d, NodeMap&, Netlist& red) -> ExtPartBase* {
        auto mal = [&](const std::string& t) {
            SC_REPORT_ERROR("netlist", ("Pieza '" + d.id + "': " + t).c_str());
            return nullptr;
        };
        Carro* c[3];
        const char* nm[3] = {"x", "y", "z"};
        for (int k = 0; k < 3; ++k) {
            c[k] = detalle_maquina::carro(d, red, nm[k]);
            if (!c[k]) return nullptr;
        }
        ConfigPieza k;
        k.material = material_pieza(d.txt("material", "mdf"));
        if (!k.material) return mal("material=\"" + d.txt("material") + "\": los que hay son "
                                    "mdf, madera, metacrilato y aluminio");
        k.largo_mm = d.num("largo_mm", k.largo_mm);
        k.ancho_mm = d.num("ancho_mm", k.ancho_mm);
        k.espesor_mm = d.num("espesor_mm", k.espesor_mm);
        k.x_mm = d.num("x_mm", k.x_mm);
        k.y_mm = d.num("y_mm", k.y_mm);
        k.mesa_mm = d.num("mesa_mm", k.mesa_mm);
        k.celda_mm = d.num("celda_mm", k.celda_mm);
        k.fresa_mm = d.num("fresa_mm", k.fresa_mm);
        k.angulo_v = d.num("angulo_v", k.angulo_v);
        k.filos = unsigned(std::max(1.0, d.num("filos", 2)));
        k.rpm = d.num("rpm", k.rpm);
        k.fuerzas = d.si("fuerzas", true);
        k.mapa = d.txt("mapa", "");
        k.cabezal = d.ref_de("cabezal");
        const std::string f = d.txt("fresa", "plana");
        if (f == "plana") k.fresa = TipoFresa::Plana;
        else if (f == "v") k.fresa = TipoFresa::V;
        else if (f == "bola") k.fresa = TipoFresa::Bola;
        else return mal("fresa=\"" + f + "\": plana, v o bola");
        if (k.largo_mm <= 0 || k.ancho_mm <= 0 || k.espesor_mm <= 0)
            return mal("largo_mm, ancho_mm y espesor_mm tienen que ser positivos");
        if (k.celda_mm < 0.05 || k.celda_mm > 5)
            return mal("celda_mm va de 0.05 a 5");
        if (k.largo_mm / k.celda_mm > 4000 || k.ancho_mm / k.celda_mm > 4000)
            return mal("mas de 4000 celdas de lado: una celda mas grande");
        if (k.fresa_mm <= 0) return mal("fresa_mm tiene que ser positivo");
        if (k.fresa == TipoFresa::V && (k.angulo_v <= 0 || k.angulo_v >= 180))
            return mal("angulo_v va de 0 a 180, sin llegar");
        return new Pieza(d.id.c_str(), *c[0], *c[1], *c[2], k);
    });

REGISTRA_PARTE(Condensador,
    Ayuda("EL CONDENSADOR DEL BUS de una maquina: la energia que devuelve un motor al "
          "frenar va a parar aqui si la fuente no la absorbe (absorbe=\"no\"), y su "
          "tension sube. Integra su carga, exacta entre dos cambios del nodo, tras su "
          "resistencia serie (ESR); por encima de v_max avisa: se hincha o revienta. "
          "Se entera de lo de fuera aunque mueva su nodo microvoltios: un reloj "
          "tras 10 kohm, un pull-up al soltar un pulsador.")
      .ejemplo("<componente tipo=\"Condensador\" id=\"CBUS\" c_uf=\"2200\" v_max=\"63\">\n"
               "  <pin nombre=\"mas\" nodo=\"BUS\"/> <pin nombre=\"menos\" nodo=\"GND\"/>\n"
               "</componente>")
      .pin("mas, menos", "obligatorios", "Sus dos patas; menos, a la masa del bus.")
      .atr("c_uf", "1000", "La capacidad, en uF.")
      .atr("esr_ohm", "0.1", "Su resistencia serie, en ohmios: 0,1 es lo menos que admite un nodo.")
      .atr("v_max", "63", "La tension que aguanta.")
      .atr("v_inicial", "0", "Con la que empieza: 0, descargado.")
      .nota("Deja ver tension (V), corriente (A, positiva si se carga), energia (J) y la "
            "alarma sobretension."),
    [](const Instancia& d, NodeMap& n, Netlist&) -> ExtPartBase* {
        if (d.nodo_de("mas").empty() || d.nodo_de("menos").empty()) {
            SC_REPORT_ERROR("netlist", ("Condensador '" + d.id + "': le faltan mas y menos").c_str());
            return nullptr;
        }
        const double c = d.num("c_uf", 1000.0);
        if (c <= 0.0) {
            SC_REPORT_ERROR("netlist", ("Condensador '" + d.id + "': c_uf tiene que ser positivo").c_str());
            return nullptr;
        }
        return new Condensador(d.id.c_str(), n[d.nodo_de("mas")], n[d.nodo_de("menos")], c,
                               d.num("esr_ohm", 0.1), d.num("v_max", 63.0), d.num("v_inicial", 0.0));
    });

REGISTRA_PARTE(ChopperFrenado,
    Ayuda("LA RESISTENCIA DE FRENADO con su comparador -el chopper de frenado de un "
          "controlador, o un modulo aparte-: con el bus por encima de v_on pone r_ohm entre "
          "mas y menos y quema lo que devuelven los motores; por debajo de v_off la quita. "
          "Sin ella, con una fuente que no absorbe, el bus sube al frenar hasta que salta la "
          "proteccion de sobretension.")
      .ejemplo("<componente tipo=\"ChopperFrenado\" id=\"RF\" r_ohm=\"10\" v_on=\"50.5\"\n"
               "            v_off=\"49.5\" potencia_w=\"50\">\n"
               "  <pin nombre=\"mas\" nodo=\"BUS\"/> <pin nombre=\"menos\" nodo=\"GND\"/>\n"
               "</componente>")
      .pin("mas, menos", "obligatorios", "El bus y su masa.")
      .atr("r_ohm", "10", "La resistencia.")
      .atr("v_on, v_off", "50.5, 49.5", "Las tensiones a las que entra y sale.")
      .atr("potencia_w", "50", "La que aguanta, de media: por encima, avisa.")
      .nota("Deja ver conduce, potencia (W, la media de un segundo), energia (J) y la "
            "alarma caliente."),
    [](const Instancia& d, NodeMap& n, Netlist&) -> ExtPartBase* {
        if (d.nodo_de("mas").empty() || d.nodo_de("menos").empty()) {
            SC_REPORT_ERROR("netlist", ("ChopperFrenado '" + d.id + "': le faltan mas y menos").c_str());
            return nullptr;
        }
        const double on = d.num("v_on", 50.5), off = d.num("v_off", 49.5);
        if (off > on) {
            SC_REPORT_ERROR("netlist", ("ChopperFrenado '" + d.id + "': v_off no puede pasar de v_on").c_str());
            return nullptr;
        }
        return new ChopperFrenado(d.id.c_str(), n[d.nodo_de("mas")], n[d.nodo_de("menos")],
                                  d.num("r_ohm", 10.0), on, off, d.num("potencia_w", 50.0));
    });

REGISTRA_PARTE(Optoacoplador,
    Ayuda("UN OPTOACOPLADOR, como un PC817: un LED entre anodo y catodo y un fototransistor "
          "entre colector y emisor que pasa como mucho ctr veces la corriente del LED. Lo "
          "que separa un sensor inductivo de 24 V de un pin de 3,3 V, o un MCU de las "
          "entradas de 5 V de un driver: el LED, con su resistencia; la salida, con un "
          "pull-up.")
      .ejemplo("<componente tipo=\"Optoacoplador\" id=\"U1\" ctr=\"1\">\n"
               "  <pin nombre=\"anodo\" nodo=\"A\"/> <pin nombre=\"catodo\" nodo=\"SENSOR\"/>\n"
               "  <pin nombre=\"colector\" nodo=\"PIN\"/> <pin nombre=\"emisor\" nodo=\"GND\"/>\n"
               "</componente>")
      .pin("anodo, catodo", "obligatorios", "El LED.")
      .pin("colector, emisor", "obligatorios", "El fototransistor.")
      .atr("vf", "1.2", "La tension del LED, en V.")
      .atr("r_led", "10", "Su resistencia interna, en ohmios (la de fuera va aparte).")
      .atr("ctr", "1", "La relacion de transferencia: 1 es el 100 %.")
      .atr("vce_sat", "0.2", "La tension de la salida saturada.")
      .atr("if_max_ma", "50", "Lo que aguanta el LED: por encima, avisa.")
      .nota("Deja ver led y salida, en mA, y saturado."),
    [](const Instancia& d, NodeMap& n, Netlist&) -> ExtPartBase* {
        for (const char* p : {"anodo", "catodo", "colector", "emisor"})
            if (d.nodo_de(p).empty()) {
                SC_REPORT_ERROR("netlist", ("Optoacoplador '" + d.id + "': le falta el pin " +
                                            std::string(p)).c_str());
                return nullptr;
            }
        return new Optoacoplador(d.id.c_str(), n[d.nodo_de("anodo")], n[d.nodo_de("catodo")],
                                 n[d.nodo_de("colector")], n[d.nodo_de("emisor")],
                                 d.num("vf", 1.2), d.num("r_led", 10.0), d.num("ctr", 1.0),
                                 d.num("vce_sat", 0.2), d.num("if_max_ma", 50.0));
    });

REGISTRA_PARTE(Transmision,
    Ayuda("UNA CADENA MECANICA: los motores y lo que mueven, en un solo eje rigido "
          "(parts/cadena.h). Se declara con <transmision id=\"X\" cadena=\"M1 V\"/>: "
          "primero los motores -uno, o varios en el mismo eje-, despues los "
          "elementos, del motor hacia la carga. Todo se refleja en el eje de los "
          "motores -la inercia de cada elemento dividida por el cuadrado de la "
          "relacion que hay antes de el; su rozamiento, por la relacion y el "
          "rendimiento- y la cadena integra una sola ecuacion mecanica con las "
          "corrientes de todos sus motores. Un motor que no esta en ninguna lleva la "
          "suya, de el solo, con su carga de siempre.")
      .ejemplo("<componente tipo=\"MotorCC\" id=\"M\" .../>\n"
               "<componente tipo=\"Volante\" id=\"V\" inercia_gcm2=\"500\"/>\n"
               "<transmision id=\"EJE\" cadena=\"M V\"/>")
      .sin_terminales("No va a ningun nodo: une piezas por su eje, no por sus patillas. "
                      "Las nombra en cadena=, que son sus <ref> e0, e1...")
      .ref("e0, e1 ...", "Las piezas de la cadena, en orden: es lo que escribe cadena= en "
           "<transmision>. Primero los motores, despues los elementos.")
      .nota("Deja ver `angulo` y `rpm` del eje de los motores, e `inercia`, la de todo "
            "reflejada en el, en g·cm². Los mandos de cada motor -bloquear, carga- "
            "siguen siendo suyos, y actuan sobre la cadena entera.")
      .nota("Una pieza va en una cadena como mucho; y un elemento suelto, sin "
            "transmision, no se mueve.")
      .cpp("cadena(): rpm(), th(), w(), inercia(), relacion_total(), actuadores(), "
           "elementos()."),
    [](const Instancia& d, NodeMap&, Netlist& nl) -> ExtPartBase* {
        auto mal = [&](const std::string& t) {
            SC_REPORT_ERROR("netlist", ("transmision '" + d.id + "': " + t).c_str());
            return nullptr;
        };
        if (!d.pines.empty()) return mal("no lleva patillas: une piezas por su eje");
        std::vector<Actuador*> act;
        std::vector<ElementoMecanico*> elem;
        for (unsigned k = 0;; ++k) {
            const std::string r = d.ref_de(("e" + std::to_string(k)).c_str());
            if (r.empty()) break;
            ExtPartBase* p = nl.pieza(r);
            if (!p) return mal(r + " no se ha construido");
            Actuador* a = dynamic_cast<Actuador*>(p);
            ElementoMecanico* e = dynamic_cast<ElementoMecanico*>(p);
            if (!a && !e)
                return mal(r + " es un " + p->tipo() + ", que no tiene eje: en una cadena "
                           "van motores y elementos mecanicos");
            if ((a && a->transmision()) || (e && e->transmision()))
                return mal(r + " ya va en otra transmision");
            if (a) {
                if (!elem.empty())
                    return mal(r + " es un motor y va detras de un elemento: primero los "
                               "motores, despues lo que mueven");
                if (act.size() >= Cadena::MAX_A)
                    return mal("lleva mas de " + std::to_string(Cadena::MAX_A) + " motores");
                act.push_back(a);
            } else {
                elem.push_back(e);
            }
        }
        if (act.empty()) return mal("no lleva ningun motor: cadena= empieza por ellos");
        // F2: que los ejes encajen. Cada motor con el primer elemento, y cada
        // elemento con el siguiente
        auto encaja = [&](double a, double b, const std::string& qa, const std::string& qb) {
            return a <= 0.0 || b <= 0.0 || std::fabs(a - b) < 0.01 ? std::string()
                 : qa + " da un eje de " + num_mm(a) + " mm y " + qb + " lo recibe de " +
                   num_mm(b) + ": no encajan";
        };
        if (!elem.empty())
            for (Actuador* a : act) {
                const std::string t = encaja(a->diametro_eje(), elem[0]->diametro_entrada(),
                                             a->nombre_actuador(), elem[0]->nombre_elemento());
                if (!t.empty()) return mal(t);
            }
        for (size_t k = 0; k + 1 < elem.size(); ++k) {
            const std::string t = encaja(elem[k]->diametro_salida(), elem[k + 1]->diametro_entrada(),
                                         elem[k]->nombre_elemento(), elem[k + 1]->nombre_elemento());
            if (!t.empty()) return mal(t);
        }
        return new Transmision(d.id.c_str(), act, elem);
    });

REGISTRA_PARTE(MotorPaP,
    Ayuda("Un MOTOR PASO A PASO hibrido bipolar de dos fases, el de las impresoras "
          "y las fresadoras: 200 pasos por vuelta, dos bobinas, A (a1-a2) y B "
          "(b1-b2). El modelo clasico: cada bobina con su R, su L y su f.e.m., y el "
          "par -Km·ia·sin(Nr·th) + Km·ib·cos(Nr·th) - Td·sin(4·Nr·th). De ahi salen "
          "la curva par-velocidad, la perdida de pasos y la resonancia. Cada bobina "
          "va como este cableada: entre las dos salidas de una fase de un DriverPaP, "
          "la corriente es su consigna mientras la tension le llegue (CORRIENTE "
          "IMPUESTA CON TOPE DE TENSION); entre nodos de Thevenin -un L298-, como un "
          "motor de continua; al aire, sin corriente. Lo mecanico es de su cadena "
          "(parts/cadena.h). Sabe donde tendria que estar y cuenta los PASOS "
          "PERDIDOS.")
      .ejemplo("<componente tipo=\"MotorPaP\" id=\"MX\" par_retencion_ncm=\"25\" corriente_a=\"1.3\"\n"
               "            r_ohm=\"2.4\" l_mh=\"2.8\" inercia_gcm2=\"34\">\n"
               "  <pin nombre=\"a1\" nodo=\"M.A1\"/><pin nombre=\"a2\" nodo=\"M.A2\"/>\n"
               "  <pin nombre=\"b1\" nodo=\"M.B1\"/><pin nombre=\"b2\" nodo=\"M.B2\"/>\n"
               "</componente>")
      .pin("a1, a2", "obligatorios", "La bobina A. Con la corriente de a1 a a2, el rotor va a 0.")
      .pin("b1, b2", "obligatorios", "La B. Con la corriente de b1 a b2, el rotor va un paso a la "
           "derecha.")
      .atr("par_retencion_ncm", "25", "El par de retencion, en N·cm, con las dos fases a la "
           "corriente nominal (o con una, con retencion_una_fase).")
      .atr("corriente_a", "1.3", "La corriente nominal por fase, en A.")
      .atr("r_ohm", "2.4", "La resistencia de cada fase, en ohmios.")
      .atr("l_mh", "2.8", "La inductancia de cada fase, en mH.")
      .atr("conexion", "bipolar", "bipolar: las tres cifras de arriba son las de cada bobina. "
           "serie o paralelo: un motor de OCHO hilos, y son las de media bobina, las de "
           "unipolar, que es como las da Nanotec: en serie, 2R, 4L e I/1,41; en paralelo, "
           "R/2, L e I·1,41.")
      .atr("retencion_una_fase", "no", "si: el par de retencion se midio con una fase.")
      .atr("km", "0", "La constante de par, en N·m/A. 0: del par de retencion, "
           "Km = T/(I·1,41) con dos fases.")
      .atr("detent_ncm", "1.5", "El par sin corriente, en N·cm: el que se nota al girarlo a mano.")
      .atr("inercia_gcm2", "34", "La del rotor, en g·cm².")
      .atr("rozamiento_ncm", "0.5", "El rozamiento seco de sus rodamientos, en N·cm.")
      .atr("viscoso_mnms", "0.1", "El amortiguamiento, en mN·m por rad/s (estimado).")
      .atr("pasos", "200", "Los pasos enteros por vuelta: 200 (1,8°) o 400 (0,9°).")
      .atr("modelo", "dinamico", "ideal: cada paso es exactamente un paso, sin corrientes ni "
           "perdidas; el rotor va a donde dicen las consignas. Para probar firmware deprisa.")
      .atr("eje_mm", "0", "El diametro de su eje, para ver si encaja con el acople de una "
           "<transmision>; 0, no se comprueba.")
      .atr("posicion_inicial", "0", "El angulo del eje al arrancar, en grados.")
      .nota("Deja ver `angulo` (el que sugiere pintar), `rpm`, `corriente_a` y `corriente_b` "
            "(mA, las de ahora), `par` (N·m), `retraso` (en pasos enteros, de -2 a 2: lo "
            "que va el rotor tras donde lo llevan las corrientes), `pasos_perdidos` -de "
            "cuatro en cuatro, una vuelta electrica cada vez que se descuelga- y la alarma "
            "`pierde_pasos`. Los mandos: `bloquear` y `carga`, en % del par de retencion.")
      .nota("Avisa de una bobina al aire, de una entre dos fases o dos drivers, y de los "
            "pasos perdidos.")
      .cpp("rpm(), angulo(), vueltas(), posicion_pasos(), corriente_ma(k), par(), retraso(), "
           "pasos_perdidos(), modo(k) -corriente, tension, suelta o mal-, km(), r_fase(), "
           "l_fase(), corriente_nominal(); bloquea(si), pon_carga(0..1)."),
    [](const Instancia& d, NodeMap& n, Netlist&) -> ExtPartBase* {
        auto mal = [&](const std::string& t) {
            SC_REPORT_ERROR("netlist", ("MotorPaP '" + d.id + "': " + t).c_str());
            return nullptr;
        };
        for (const char* t : {"a1", "a2", "b1", "b2"})
            if (d.nodo_de(t).empty())
                return mal(std::string("le falta <pin nombre=\"") + t + "\">: lleva sus dos bobinas");
        ConfigMotorPaP c;
        c.par_retencion_ncm = d.num("par_retencion_ncm", c.par_retencion_ncm);
        c.corriente_a = d.num("corriente_a", c.corriente_a);
        c.r_ohm = d.num("r_ohm", c.r_ohm);
        c.l_mh = d.num("l_mh", c.l_mh);
        c.conexion = d.txt("conexion", "bipolar");
        c.retencion_una_fase = d.si("retencion_una_fase", false);
        c.km = d.num("km", 0.0);
        c.detent_ncm = d.num("detent_ncm", c.detent_ncm);
        c.inercia_gcm2 = d.num("inercia_gcm2", c.inercia_gcm2);
        c.rozamiento_ncm = d.num("rozamiento_ncm", c.rozamiento_ncm);
        c.viscoso_mnms = d.num("viscoso_mnms", c.viscoso_mnms);
        c.posicion_inicial = d.num("posicion_inicial", 0.0);
        c.eje_mm = d.num("eje_mm", 0.0);
        if (c.eje_mm < 0) return mal("eje_mm no puede ser negativo");
        const double pasos = d.num("pasos", 200.0);
        const std::string mo = d.txt("modelo", "dinamico");
        if (c.conexion != "bipolar" && c.conexion != "serie" && c.conexion != "paralelo")
            return mal("conexion es bipolar, serie o paralelo");
        if (mo != "dinamico" && mo != "ideal") return mal("modelo es dinamico o ideal");
        c.ideal = mo == "ideal";
        if (c.par_retencion_ncm <= 0 || c.corriente_a <= 0 || c.r_ohm <= 0 || c.l_mh <= 0 ||
            c.inercia_gcm2 <= 0)
            return mal("par_retencion_ncm, corriente_a, r_ohm, l_mh e inercia_gcm2 tienen que "
                       "ser positivos");
        if (c.km < 0 || c.detent_ncm < 0 || c.rozamiento_ncm < 0 || c.viscoso_mnms < 0)
            return mal("km, detent_ncm, rozamiento_ncm y viscoso_mnms no pueden ser negativos");
        if (pasos < 4 || std::fmod(pasos, 4.0) != 0.0 || pasos > 2000)
            return mal("pasos es un multiplo de 4, de 4 a 2000: 200 o 400");
        c.pasos = unsigned(pasos);
        return new MotorPaP(d.id.c_str(), n[d.nodo_de("a1")], n[d.nodo_de("a2")],
                            n[d.nodo_de("b1")], n[d.nodo_de("b2")], c);
    });

REGISTRA_PARTE(DriverPaP,
    Ayuda("Un DRIVER DE PASO A PASO con entradas de paso y direccion: el chip de un "
          "modulo de la CNC Shield, A4988, DRV8825 o TMC2209, o uno externo tipo DM542 "
          "(modelo=). Cada flanco de "
          "subida de STEP avanza un micropaso hacia donde diga DIR; las MS eligen el "
          "micropaso, y Vref la corriente. Cada fase de salida es una CORRIENTE "
          "IMPUESTA CON TOPE DE TENSION: el driver dice que corriente quiere y puede "
          "poner de -VMOT a +VMOT, y la bobina la sigue mientras le llegue (no hay "
          "sucesos de chopper). Comprueba lo que se equivoca en la vida real: el ancho "
          "del pulso, DIR antes de STEP, los niveles de las entradas contra su VDD, EN, "
          "RESET y SLEEP, la corriente, VMOT y la temperatura.")
      .ejemplo("<componente tipo=\"DriverPaP\" id=\"U1\" modelo=\"A4988\" vref=\"0.6\">\n"
               "  <pin nombre=\"vmot\" nodo=\"VMOT\"/> <pin nombre=\"gnd\" nodo=\"GND\"/>\n"
               "  <pin nombre=\"vdd\" nodo=\"VDD\"/>   <pin nombre=\"en\" nodo=\"EN\"/>\n"
               "  <pin nombre=\"ms1\" nodo=\"MS1\"/>   <pin nombre=\"ms2\" nodo=\"MS2\"/>\n"
               "  <pin nombre=\"ms3\" nodo=\"MS3\"/>   <pin nombre=\"rst\" nodo=\"RST\"/>\n"
               "  <pin nombre=\"slp\" nodo=\"SLP\"/>   <pin nombre=\"step\" nodo=\"STEP\"/>\n"
               "  <pin nombre=\"dir\" nodo=\"DIR\"/>\n"
               "  <pin nombre=\"out1a\" nodo=\"1A\"/> <pin nombre=\"out1b\" nodo=\"1B\"/>\n"
               "  <pin nombre=\"out2a\" nodo=\"2A\"/> <pin nombre=\"out2b\" nodo=\"2B\"/>\n"
               "</componente>")
      .pin("vmot, gnd", "obligatorios", "La alimentacion de los motores y la masa.")
      .pin("vdd", "A4988 y TMC2209", "La de la logica (VIO en el TMC2209). El DRV8825 no la "
           "tiene: su logica es suya, de VMOT.")
      .pin("en", "obligatorio (en el DM542, opcional)", "La habilitacion, ACTIVA A NIVEL BAJO: "
           "alto, salidas apagadas. En el DM542 es ENA+, con ENA- a masa: sin conectar, habilitado.")
      .pin("ms1, ms2, ms3", "ms3 no en el TMC2209; ninguna en el DM542", "El micropaso. A4988: 000 paso entero, 100 "
           "medio, 010 cuarto, 110 octavo, 111 dieciseisavo. DRV8825 (MODE0..2): de 000 entero "
           "a 101 1/32. TMC2209 (MS1, MS2): 00 1/8, 10 1/32, 01 1/64, 11 1/16.")
      .pin("rst, slp", "A4988 y DRV8825", "RESET y SLEEP, activos a nivel bajo. En el A4988 "
           "RESET no lleva resistencia: al aire se avisa.")
      .pin("step, dir", "obligatorios", "Paso y direccion: DIR alto, hacia delante. En el DM542, "
           "PUL+ y DIR+, con PUL- y DIR- a masa.")
      .pin("out1a, out1b, out2a, out2b", "obligatorios", "Las salidas: la fase 1 de OUT1A a "
           "OUT1B, la 2 de OUT2A a OUT2B.")
      .atr("modelo", "A4988", "A4988, DRV8825, TMC2209 o DM542: los cuatro juegos de parametros. "
           "El DM542 es un driver externo de 20 a 50 V y 4,2 A con ENTRADAS OPTOACOPLADAS: cada "
           "una es el LED de un optoacoplador con 270 ohm, que pide de 7 a 16 mA a quien la "
           "mueve -con 3,3 V, por poco-; ENA con corriente apaga las salidas.")
      .atr("micropasos", "8", "Solo en el DM542: el micropaso de sus interruptores, potencia "
           "de dos de 1 a 128.")
      .atr("corriente_a", "2", "Solo en el DM542: la corriente de pico de sus interruptores, "
           "de 1 a 4,2 A.")
      .atr("vref", "segun el modelo", "La tension del potenciometro, en V: la corriente de pico "
           "es Vref/(8·0,068) en el A4988 del modulo Pololu, 2·Vref en el DRV8825 y Vref en un "
           "TMC2209 con Rs de 0,11 ohm. Omision: 0,6, 0,5 y 1,4 V.")
      .atr("disipador", "no", "si: con disipador, la mitad de resistencia termica.")
      .atr("t_ambiente", "25", "La temperatura del aire, en °C.")
      .nota("Deja ver `corriente_1` y `corriente_2` (las consignas, mA), `micropasos`, "
            "`pasos` (con signo), `corriente_vmot` (lo que pide a VMOT, mA), `temperatura` "
            "(°C) y las alarmas `sobretemperatura` y `sin_tension`. Su mando es `vref`, el "
            "potenciometro.")
      .nota("Lo que no hace: el rizado del chopper, la interpolacion, el UART, el StallGuard y "
            "el StealthChop del TMC2209, ni la energia que vuelve al frenar.")
      .cpp("micropasos(), pasos(), posicion(), consigna_ma(f), corriente_ma(f), activo(), "
           "logica(), temperatura(), sobretemperatura(), corriente_vmot_ma(), disipacion(), "
           "vref(), pon_vref(v), corriente_ajustada()."),
    [](const Instancia& d, NodeMap& n, Netlist&) -> ExtPartBase* {
        auto mal = [&](const std::string& t) {
            SC_REPORT_ERROR("netlist", ("DriverPaP '" + d.id + "': " + t).c_str());
            return nullptr;
        };
        ConfigDriverPaP c;
        c.modelo = d.txt("modelo", "A4988");
        const ModeloDriverPaP* m = modelo_driver_pap(c.modelo);
        if (!m)
            return mal("modelo=\"" + c.modelo + "\" no existe: A4988, DRV8825, TMC2209 o DM542");
        std::vector<std::string> pide = {"vmot", "gnd", "step", "dir", "out1a", "out1b", "out2a",
                                         "out2b"};
        std::vector<std::string> no = {};
        if (m->con_vdd) pide.push_back("vdd"); else no.push_back("vdd");
        if (c.modelo == "DM542") {
            for (const char* t : {"ms1", "ms2", "ms3", "rst", "slp"}) no.push_back(t);
        } else {
            for (const char* t : {"en", "ms1", "ms2"}) pide.push_back(t);
            if (c.modelo == "TMC2209")
                for (const char* t : {"ms3", "rst", "slp"}) no.push_back(t);
            else
                for (const char* t : {"ms3", "rst", "slp"}) pide.push_back(t);
        }
        for (const std::string& t : pide)
            if (d.nodo_de(t).empty()) return mal("le falta <pin nombre=\"" + t + "\">");
        for (const std::string& t : no)
            if (!d.nodo_de(t).empty())
                return mal("el " + c.modelo + " no tiene " + t +
                           (c.modelo == "DM542" ? ": el micropaso y la corriente van con sus "
                                                  "interruptores, micropasos= y corriente_a="
                                                : ""));
        c.vref = d.num("vref", -1.0);
        c.disipador = d.si("disipador", false);
        c.t_ambiente = d.num("t_ambiente", 25.0);
        if (c.modelo == "DM542") {
            const double mp = d.num("micropasos", 8.0), ia = d.num("corriente_a", 2.0);
            const unsigned u = unsigned(mp);
            if (mp != double(u) || u < 1 || u > 128 || (u & (u - 1)))
                return mal("micropasos es una potencia de dos, de 1 a 128 (los de 400 a 25600 "
                           "pasos por vuelta de sus interruptores)");
            if (ia < 1.0 || ia > 4.2) return mal("corriente_a va de 1 a 4,2 A de pico");
            c.micropasos = u;
            c.corriente_a = ia;
        } else if (!d.txt("micropasos").empty() || !d.txt("corriente_a").empty()) {
            return mal("micropasos= y corriente_a= son de un DM542: el " + c.modelo +
                       " los toma de sus MS y de vref");
        }
        auto nd = [&](const char* t) -> analog_net_if* {
            return d.nodo_de(t).empty() ? nullptr : &n[d.nodo_de(t)];
        };
        return new DriverPaP(d.id.c_str(), c, n[d.nodo_de("vmot")], n[d.nodo_de("gnd")], nd("vdd"),
                             nd("en"), nd("ms1"), nd("ms2"), nd("ms3"), nd("rst"), nd("slp"),
                             n[d.nodo_de("step")], n[d.nodo_de("dir")], n[d.nodo_de("out1a")],
                             n[d.nodo_de("out1b")], n[d.nodo_de("out2a")], n[d.nodo_de("out2b")]);
    });

REGISTRA_PARTE(GeneradorPasos,
    Ayuda("Un GENERADOR DE PASOS de banco: STEP y DIR para mover un driver de paso a paso "
          "sin MCU. Va a `hz` pasos por segundo y llega con una rampa de aceleracion "
          "constante; un cambio de sentido en marcha frena, cambia DIR, espera y vuelve a "
          "arrancar. Es un instrumento, como un generador de funciones con rampa.")
      .ejemplo("<componente tipo=\"GeneradorPasos\" id=\"G\" hz=\"4000\" rampa_ms=\"200\">\n"
               "  <pin nombre=\"step\" nodo=\"STEP\"/><pin nombre=\"dir\" nodo=\"DIR\"/>\n"
               "</componente>")
      .pin("step, dir", "obligatorios", "Las salidas, de vdd voltios con 50 ohm.")
      .atr("hz", "0", "Los pasos por segundo a los que va (el objetivo, el mando `hz`).")
      .atr("aceleracion", "0", "En pasos/s². 0 y sin rampa_ms: de golpe.")
      .atr("rampa_ms", "0", "O la rampa como el tiempo de parado a hz: aceleracion = hz/rampa.")
      .atr("ancho_us", "2", "Lo que dura el pulso alto de STEP.")
      .atr("dir_us", "5", "Lo que espera tras cambiar DIR antes del primer paso.")
      .atr("sentido", "1", "1: DIR alto; 0: bajo (el mando `sentido`).")
      .atr("vdd", "3.3", "La tension de las salidas.")
      .nota("Deja ver `hz`, la de ahora, y `pasos`, con su signo."),
    [](const Instancia& d, NodeMap& n, Netlist&) -> ExtPartBase* {
        if (d.nodo_de("step").empty() || d.nodo_de("dir").empty()) {
            SC_REPORT_ERROR("netlist", ("GeneradorPasos '" + d.id + "': le faltan step y dir").c_str());
            return nullptr;
        }
        const double hz = d.num("hz", 0.0);
        double a = d.num("aceleracion", 0.0);
        const double rampa = d.num("rampa_ms", 0.0);
        if (a <= 0.0 && rampa > 0.0 && hz > 0.0) a = hz / (rampa * 1e-3);
        if (hz < 0 || a < 0 || d.num("ancho_us", 2.0) <= 0) {
            SC_REPORT_ERROR("netlist", ("GeneradorPasos '" + d.id + "': hz, aceleracion y "
                                        "ancho_us no pueden ser negativos").c_str());
            return nullptr;
        }
        return new GeneradorPasos(d.id.c_str(), n[d.nodo_de("step")], n[d.nodo_de("dir")], hz, a,
                                  d.num("ancho_us", 2.0), d.num("dir_us", 5.0),
                                  d.num("sentido", 1.0) >= 0.5, d.num("vdd", 3.3));
    });

REGISTRA_PARTE(Mosfet,
    Ayuda("Un N-MOSFET DE LADO BAJO, como el IRLZ44N de los modulos que gobiernan el "
          "cabezal de una fresadora con el PWM de GRBL: el canal entre drenador y fuente "
          "conduce con la tension de la puerta por encima del umbral, con una RDS que baja "
          "con ella -un MOSFET que no es de nivel logico apenas conduce con 3,3 V-. Con "
          "diodo=si y la patilla libre, el DIODO DE LIBRE CIRCULACION del modulo, del "
          "drenador al + del motor: la corriente de la bobina sigue por el al abrirse el "
          "canal. Sin el, la bobina sube el drenador hasta la avalancha y el MOSFET se "
          "rompe: aqui la corriente se corta, y se avisa.")
      .ejemplo("<componente tipo=\"Mosfet\" id=\"Q1\" modelo=\"IRLZ44N\" diodo=\"si\">\n"
               "  <pin nombre=\"drenador\" nodo=\"OUT-\"/><pin nombre=\"fuente\" nodo=\"GND\"/>\n"
               "  <pin nombre=\"puerta\" nodo=\"SIG\"/><pin nombre=\"libre\" nodo=\"OUT+\"/>\n"
               "</componente>")
      .pin("drenador", "obligatorio", "Al - de la carga.")
      .pin("fuente", "obligatorio", "A masa.")
      .pin("puerta", "obligatorio", "La senal: con Vgs por encima del umbral, conduce.")
      .pin("libre", "con diodo=si", "El catodo del diodo de libre circulacion: el + de la carga.")
      .atr("modelo", "IRLZ44N", "IRLZ44N (de nivel logico: 25 mohm a 5 V, umbral de 1 a 2 V) o "
           "IRF520 (0,27 ohm a 10 V, umbral de 2 a 4 V: el de los modulos azules, que con 5 V "
           "apenas se abre). Las cifras de abajo cambian las suyas.")
      .atr("vth", "segun el modelo", "El umbral, en V.")
      .atr("rds_on", "segun el modelo", "La resistencia del canal a vgs_ref, en ohmios.")
      .atr("vgs_ref", "segun el modelo", "La tension de la puerta a la que se da rds_on.")
      .atr("vgs_plena", "segun el modelo", "La que garantiza la hoja de datos: con menos y mas de "
           "1 A, se avisa.")
      .atr("i_max", "segun el modelo", "Lo que aguanta, en A: por encima, se avisa.")
      .atr("diodo", "si", "El diodo de libre circulacion del modulo, con su patilla libre.")
      .nota("Deja ver `conduce`, `corriente` (mA, de media), `disipacion` (W, I²·RDS) y `vgs`. "
            "Avisa de abrirse sin diodo con corriente, de la puerta que no lo abre del todo y de "
            "la sobrecorriente.")
      .cpp("conduce(), por_el_diodo(), rds(), corriente(), corriente_diodo(), vgs(), disipacion()."),
    [](const Instancia& d, NodeMap& n, Netlist&) -> ExtPartBase* {
        auto mal = [&](const std::string& t) {
            SC_REPORT_ERROR("netlist", ("Mosfet '" + d.id + "': " + t).c_str());
            return nullptr;
        };
        for (const char* t : {"drenador", "fuente", "puerta"})
            if (d.nodo_de(t).empty()) return mal(std::string("le falta <pin nombre=\"") + t + "\">");
        ConfigMosfet c;
        c.modelo = d.txt("modelo", "IRLZ44N");
        if (!modelo_mosfet(c.modelo, c)) return mal("modelo es IRLZ44N o IRF520");
        c.vth = d.num("vth", c.vth);
        c.rds_on = d.num("rds_on", c.rds_on);
        c.vgs_ref = d.num("vgs_ref", c.vgs_ref);
        c.vgs_plena = d.num("vgs_plena", c.vgs_plena);
        c.i_max = d.num("i_max", c.i_max);
        c.diodo = d.si("diodo", true);
        if (c.vth <= 0 || c.rds_on <= 0 || c.vgs_ref <= c.vth || c.i_max <= 0)
            return mal("vth, rds_on e i_max son positivos, y vgs_ref pasa de vth");
        if (c.diodo && d.nodo_de("libre").empty())
            return mal("con diodo=si, el diodo va a <pin nombre=\"libre\">, el + de la carga");
        if (!c.diodo && !d.nodo_de("libre").empty())
            return mal("la patilla libre es la del diodo: con diodo=no, sobra");
        return new Mosfet(d.id.c_str(), n[d.nodo_de("drenador")], n[d.nodo_de("fuente")],
                          n[d.nodo_de("puerta")],
                          d.nodo_de("libre").empty() ? nullptr : &n[d.nodo_de("libre")], c);
    });

REGISTRA_PARTE(MedioPuente,
    Ayuda("Un MEDIO PUENTE INTEGRADO, el BTS7960 de Infineon: con INH alto, IN alto pone "
          "la salida en VS por el transistor de arriba (7 mohm) e IN bajo en masa por el "
          "de abajo (9 mohm); con INH bajo duerme, y la salida se queda al aire: la "
          "corriente de la bobina de un motor sigue por los diodos de sus transistores "
          "hasta acabarse. IS es una FUENTE DE CORRIENTE, la de la salida entre 8500. Dos "
          "son un puente en H: el modulo IBT-2, de 43 A. Con vdd, las entradas pasan por el "
          "74HC244 del modulo, alimentado de su VCC.")
      .ejemplo("<componente tipo=\"MedioPuente\" id=\"U1\">\n"
               "  <pin nombre=\"vs\" nodo=\"B+\"/> <pin nombre=\"gnd\" nodo=\"B-\"/>\n"
               "  <pin nombre=\"in\" nodo=\"RPWM\"/> <pin nombre=\"inh\" nodo=\"R_EN\"/>\n"
               "  <pin nombre=\"out\" nodo=\"M+\"/> <pin nombre=\"is\" nodo=\"R_IS\"/>\n"
               "  <pin nombre=\"vdd\" nodo=\"VCC\"/>\n"
               "</componente>")
      .pin("vs, gnd", "obligatorios", "La alimentacion, de 5,5 a 27,5 V, y la masa.")
      .pin("in", "obligatorio", "Alto: la salida a VS; bajo: a masa.")
      .pin("inh", "obligatorio", "Alto: despierto; bajo: duerme, la salida al aire.")
      .pin("out", "obligatorio", "La salida.")
      .pin("is", "opcional", "La medida de la corriente: una fuente de corriente.")
      .pin("vdd", "opcional", "El VCC del 74HC244 del modulo: con el, las entradas cortan en "
           "VCC/2 y piden 0,7·VCC para un alto.")
      .nota("Deja ver `corriente` (mA, de media, la que sale), `disipacion` (W) y `despierto`. "
            "Avisa de los niveles dudosos de sus entradas y de pasar de 43 A.")
      .cpp("estado() -alto, bajo o dormido-, corriente(), corriente_media(), corriente_is(), "
           "disipacion()."),
    [](const Instancia& d, NodeMap& n, Netlist&) -> ExtPartBase* {
        for (const char* t : {"vs", "gnd", "in", "inh", "out"})
            if (d.nodo_de(t).empty()) {
                SC_REPORT_ERROR("netlist", ("MedioPuente '" + d.id + "': le falta <pin nombre=\"" +
                                            std::string(t) + "\">").c_str());
                return nullptr;
            }
        auto nd = [&](const char* t) -> analog_net_if* {
            return d.nodo_de(t).empty() ? nullptr : &n[d.nodo_de(t)];
        };
        return new MedioPuente(d.id.c_str(), n[d.nodo_de("vs")], n[d.nodo_de("gnd")],
                               n[d.nodo_de("in")], n[d.nodo_de("inh")], n[d.nodo_de("out")],
                               nd("is"), nd("vdd"));
    });

REGISTRA_PARTE(PuenteTrifasico,
    Ayuda("Un PUENTE TRIFASICO integrado, el L6230 de ST: tres medios puentes de DMOS, de 8 a "
          "52 V y 2,8 A de pico, para un BLDC que conmuta el MCU (el de la X-NUCLEO-IHM07M1). "
          "Por medio puente: ENx lo habilita -bajo, sus dos transistores abiertos- e INx elige: "
          "alto, OUTx a VS por el de arriba; bajo, a masa por el de abajo, 0,73 ohm cada uno. "
          "DIAG-EN, baja, los abre todos, y el chip la baja el mismo -drenador abierto- con una "
          "SOBRECORRIENTE de 2,8 A, durante t_bloqueo_us. La corriente de una fase que se suelta "
          "sigue por los diodos de sus transistores hasta acabarse.")
      .ejemplo("<componente tipo=\"PuenteTrifasico\" id=\"U1\">\n"
               "  <pin nombre=\"vs\" nodo=\"VBUS\"/> <pin nombre=\"gnd\" nodo=\"GND\"/>\n"
               "  <pin nombre=\"in1\" nodo=\"IN1\"/> <pin nombre=\"in2\" nodo=\"IN2\"/>\n"
               "  <pin nombre=\"in3\" nodo=\"IN3\"/>\n"
               "  <pin nombre=\"en1\" nodo=\"EN1\"/> <pin nombre=\"en2\" nodo=\"EN2\"/>\n"
               "  <pin nombre=\"en3\" nodo=\"EN3\"/>\n"
               "  <pin nombre=\"out1\" nodo=\"J2.A\"/> <pin nombre=\"out2\" nodo=\"J2.B\"/>\n"
               "  <pin nombre=\"out3\" nodo=\"J2.C\"/>\n"
               "  <pin nombre=\"diag\" nodo=\"DIAG\"/>\n"
               "</componente>")
      .pin("vs, gnd", "obligatorios", "La alimentacion de los transistores, de 8 a 52 V. Por "
           "debajo de 5,5 V no hace nada (UVLO; vuelve a 6,3).")
      .pin("in1, in2, in3", "obligatorios", "Las entradas de cada medio puente: alto, la salida a "
           "VS; bajo, a masa. Cortan en 1,8 V al subir y en 1,3 al bajar.")
      .pin("en1, en2, en3", "obligatorios", "Las habilitaciones: bajo, el medio puente abierto.")
      .pin("out1, out2, out3", "obligatorios", "Las salidas, a las fases del motor.")
      .pin("diag", "opcional", "DIAG-EN: entrada -baja, todo abierto- y salida de drenador "
           "abierto, a masa con 100 ohm mientras dura una sobrecorriente. El pull-up es de la "
           "placa.")
      .pin("sense1, sense2, sense3", "opcionales", "Las fuentes de los transistores de abajo, "
           "a sus shunts, que pone la placa: por cada una sale hacia el shunt -i mientras "
           "conduce el de abajo -o su diodo-, con i la que sale por OUTx, y nada si no. Tres "
           "nodos con un shunt cada uno, o -los tres pines al mismo nodo- un shunt para las "
           "tres, que se lleva la suma. Para medir la corriente (la FOC, o la del bus). Sin "
           "ellos, las fuentes van a masa.")
      .atr("r_on", "0.73", "La resistencia de cada transistor, en ohm.")
      .atr("i_ocp", "2.8", "La sobrecorriente, en A, en cualquier transistor que conduzca.")
      .atr("t_bloqueo_us", "200", "Lo que se queda DIAG-EN bajo tras ella: el RC de REN y CEN de "
           "la placa.")
      .nota("Deja ver `corriente_1` a `corriente_3` (A, la que sale por cada salida), "
            "`disipacion`, `sobrecorrientes` y la alarma `fallo`.")
      .nota("Lo que no hace: el tiempo muerto de 1 us entre los dos transistores de una fase, "
            "los tiempos de conmutacion y la proteccion termica.")
      .cpp("estado(k), corriente(k), corriente_shunt(k), con_shunts(), shunts(), en_fallo(), "
           "sobrecorrientes(), vivo(), disipacion()."),
    [](const Instancia& d, NodeMap& n, Netlist&) -> ExtPartBase* {
        auto mal = [&](const std::string& t) {
            SC_REPORT_ERROR("netlist", ("PuenteTrifasico '" + d.id + "': " + t).c_str());
            return nullptr;
        };
        for (const char* t : {"vs", "gnd", "in1", "in2", "in3", "en1", "en2", "en3", "out1",
                              "out2", "out3"})
            if (d.nodo_de(t).empty()) return mal(std::string("le falta <pin nombre=\"") + t + "\">");
        ConfigPuenteTrifasico c;
        c.r_on = d.num("r_on", c.r_on);
        c.i_ocp = d.num("i_ocp", c.i_ocp);
        c.t_bloqueo_us = d.num("t_bloqueo_us", c.t_bloqueo_us);
        if (c.r_on <= 0 || c.i_ocp <= 0 || c.t_bloqueo_us < 0)
            return mal("r_on e i_ocp son positivos; t_bloqueo_us, no negativo");
        analog_net_if* se[3] = {nullptr, nullptr, nullptr};
        static const char* ns[3] = {"sense1", "sense2", "sense3"};
        for (int k = 0; k < 3; ++k)
            if (!d.nodo_de(ns[k]).empty()) se[k] = &n[d.nodo_de(ns[k])];
        analog_net_if* in[3] = {&n[d.nodo_de("in1")], &n[d.nodo_de("in2")], &n[d.nodo_de("in3")]};
        analog_net_if* en[3] = {&n[d.nodo_de("en1")], &n[d.nodo_de("en2")], &n[d.nodo_de("en3")]};
        analog_net_if* out[3] = {&n[d.nodo_de("out1")], &n[d.nodo_de("out2")], &n[d.nodo_de("out3")]};
        return new PuenteTrifasico(d.id.c_str(), n[d.nodo_de("vs")], n[d.nodo_de("gnd")], in, en,
                                   out, d.nodo_de("diag").empty() ? nullptr : &n[d.nodo_de("diag")],
                                   c, se);
    });

REGISTRA_PARTE(Amplificador,
    Ayuda("Un AMPLIFICADOR DE MEDIDA: la etapa de un operacional que lleva la caida en un shunt "
          "al ADC. La salida es offset + ganancia·(entrada - gnd), entre gnd y vcc -rail to "
          "rail-, tras r_salida; la entrada no carga. Los de la X-NUCLEO-IHM07M1, un TSV994 por "
          "fase: 1,528 de ganancia y 1,56 V de polarizacion, para ver la corriente en los dos "
          "sentidos.")
      .ejemplo("<componente tipo=\"Amplificador\" id=\"U10A\" ganancia=\"1.528\" offset=\"1.56\">\n"
               "  <pin nombre=\"entrada\" nodo=\"SENS1\"/> <pin nombre=\"salida\" nodo=\"CUR_A\"/>\n"
               "  <pin nombre=\"vcc\" nodo=\"V33\"/> <pin nombre=\"gnd\" nodo=\"GND\"/>\n"
               "</componente>")
      .pin("entrada", "obligatorio", "Lo que se mide, contra gnd. No carga.")
      .pin("salida", "obligatorio", "La salida, tras r_salida.")
      .pin("vcc, gnd", "obligatorios", "La alimentacion: la salida no sale de ahi.")
      .atr("ganancia", "1", "La ganancia.")
      .atr("offset", "0", "La polarizacion, en V sobre gnd: la salida con la entrada a cero.")
      .atr("r_salida", "100", "La resistencia de salida, en ohm.")
      .nota("Deja ver `salida`, en V.")
      .nota("Lo que no hace: el ancho de banda, el ruido, la deriva y el filtro RC de la placa.")
      .cpp("salida()."),
    [](const Instancia& d, NodeMap& n, Netlist&) -> ExtPartBase* {
        for (const char* t : {"entrada", "salida", "vcc", "gnd"})
            if (d.nodo_de(t).empty()) {
                SC_REPORT_ERROR("netlist", ("Amplificador '" + d.id + "': le falta <pin nombre=\"" +
                                            t + "\">").c_str());
                return nullptr;
            }
        return new Amplificador(d.id.c_str(), n[d.nodo_de("entrada")], n[d.nodo_de("salida")],
                                n[d.nodo_de("vcc")], n[d.nodo_de("gnd")], d.num("ganancia", 1.0),
                                d.num("offset", 0.0), d.num("r_salida", 100.0));
    });

REGISTRA_PARTE(MotorBLDC,
    Ayuda("Un MOTOR BLDC trifasico con sus tres sensores Hall y, con ppr=, un encoder, "
          "movido por un controlador que lo conmuta por dentro (ControladorMotor). Se "
          "modela EN EL EJE Q, como un motor de continua equivalente con las cifras de "
          "entre dos fases: V = R·i + L·di/dt + Kt·w, par Kt·i. La corriente es la del "
          "controlador, CORRIENTE IMPUESTA CON TOPE DE TENSION, como en un paso a paso. "
          "U, V y W se cablean y se comprueban: cada una, a la suya del controlador; "
          "cruzadas o al aire, sin corriente y con aviso. Los Hall y el encoder son de "
          "colector abierto: el pull-up lo pone quien los lee. Lo mecanico es de su "
          "cadena (parts/cadena.h). Las cifras de omision, las del Nanotec "
          "DB59L024035-A. Con fases=\"si\", TRES FASES DE VERDAD en estrella, para un puente "
          "trifasico que lo conmuta desde el MCU (PuenteTrifasico): Vk - Vn = Rf·ik + "
          "Lf·dik/dt + ek, con la f.e.m. trapezoidal o senoidal.")
      .ejemplo("<componente tipo=\"MotorBLDC\" id=\"MOTOR\" kt_ncm_a=\"5\" r_ohm=\"0.22\" "
               "l_mh=\"0.29\"\n"
               "            inercia_gcm2=\"119\" pares_polos=\"3\">\n"
               "  <pin nombre=\"u\" nodo=\"M.U\"/> <pin nombre=\"v\" nodo=\"M.V\"/>\n"
               "  <pin nombre=\"w\" nodo=\"M.W\"/>\n"
               "  <pin nombre=\"hall_vcc\" nodo=\"P1.VCC\"/> <pin nombre=\"hall_gnd\" nodo=\"P1.GND\"/>\n"
               "  <pin nombre=\"h1\" nodo=\"P1.H1\"/> <pin nombre=\"h2\" nodo=\"P1.H2\"/>\n"
               "  <pin nombre=\"h3\" nodo=\"P1.H3\"/>\n"
               "</componente>")
      .pin("u, v, w", "obligatorios", "Las tres fases. Con la consigna positiva del "
           "controlador, el eje gira a la DERECHA, el angulo positivo.")
      .pin("hall_vcc, hall_gnd", "con los Hall", "La alimentacion de los sensores, 5 V: con "
           "menos de 3,5, sus salidas se quedan al aire.")
      .pin("h1, h2, h3", "con hall_vcc", "Los Hall, a 120° electricos: 101, 100, 110, 010, 011, "
           "001 girando a la derecha. Colector abierto.")
      .pin("enc_a, enc_b", "con ppr", "El encoder, en cuadratura, A delante a la derecha. "
           "Colector abierto.")
      .atr("kt_ncm_a", "5", "La constante de par, en N·cm/A (y la de f.e.m., en V·s/rad·100).")
      .atr("r_ohm", "0.22", "La resistencia entre dos fases.")
      .atr("l_mh", "0.29", "La inductancia entre dos fases.")
      .atr("corriente_nominal", "9.4", "En A: la carga del mando va en % de Kt por ella.")
      .atr("corriente_pico", "28", "En A: por encima, se avisa.")
      .atr("inercia_gcm2", "119", "La del rotor.")
      .atr("rozamiento_ncm", "1.5", "El seco, en N·cm (estimado: la ficha no da la corriente "
           "en vacio).")
      .atr("viscoso_mnms", "0.02", "En mN·m por rad/s (estimado).")
      .atr("pares_polos", "3", "Los pares de polos: 6·p cambios de Hall por vuelta.")
      .atr("ppr", "0", "Las lineas del encoder por vuelta; 0, sin el. Cuesta un suceso por "
           "flanco: 1000 lineas a 3500 rpm son 233 000 por segundo.")
      .atr("eje_mm", "0", "El diametro de su eje, para ver si encaja con el acople de una "
           "<transmision>; 0, no se comprueba.")
      .atr("posicion_inicial", "0", "El angulo del eje al arrancar, en grados.")
      .atr("fases", "no", "si: tres fases en estrella, cada una con la mitad de r_ohm y de "
           "l_mh y su f.e.m., para un puente que las conmute; no: en el eje q, para un "
           "ControladorMotor.")
      .atr("fem", "trapezoidal", "Con fases=\"si\", la forma de la f.e.m.: trapezoidal (plana "
           "120°, la de U en +1 de 0° a 120° electricos, los sectores 0 y 1 de los Hall) o "
           "senoidal. La constante por fase, Kt/2 o Kt/√3.")
      .nota("Por fases deja ver ademas `corriente_u`, `corriente_v` y `corriente_w`, de cada "
            "borne hacia el neutro. Una fase que solo ve mas de 100 ohm fuera esta abierta: sin "
            "corriente, y su borne a la f.e.m.")
      .nota("Deja ver `angulo`, `rpm`, `corriente` (A, la del eje q), `par` (N·m), `tension` "
            "(la que le pone el controlador), `hall` (el codigo, H1 en el bit 2), la alarma "
            "`sobrecorriente` y, con encoder, `cuenta`. Los mandos: `bloquear` y `carga`, en "
            "% del par nominal, hasta el 300 %.")
      .cpp("rpm(), angulo(), vueltas(), corriente(), par(), tension(), fem(), sector_hall(), "
           "hall(), cuenta(), modo(), kt(), par_nominal(); bloquea(si), pon_carga(veces)."),
    [](const Instancia& d, NodeMap& n, Netlist&) -> ExtPartBase* {
        auto mal = [&](const std::string& t) {
            SC_REPORT_ERROR("netlist", ("MotorBLDC '" + d.id + "': " + t).c_str());
            return nullptr;
        };
        for (const char* t : {"u", "v", "w"})
            if (d.nodo_de(t).empty())
                return mal(std::string("le falta <pin nombre=\"") + t + "\">: lleva sus tres fases");
        ConfigMotorBLDC c;
        c.kt_ncm_a = d.num("kt_ncm_a", c.kt_ncm_a);
        c.r_ohm = d.num("r_ohm", c.r_ohm);
        c.l_mh = d.num("l_mh", c.l_mh);
        c.corriente_nominal = d.num("corriente_nominal", c.corriente_nominal);
        c.corriente_pico = d.num("corriente_pico", c.corriente_pico);
        c.inercia_gcm2 = d.num("inercia_gcm2", c.inercia_gcm2);
        c.rozamiento_ncm = d.num("rozamiento_ncm", c.rozamiento_ncm);
        c.viscoso_mnms = d.num("viscoso_mnms", c.viscoso_mnms);
        c.posicion_inicial = d.num("posicion_inicial", 0.0);
        c.eje_mm = d.num("eje_mm", 0.0);
        if (c.eje_mm < 0) return mal("eje_mm no puede ser negativo");
        c.fases = d.si("fases", false);
        const std::string fem = d.txt("fem", "trapezoidal");
        if (fem != "trapezoidal" && fem != "senoidal") return mal("fem es trapezoidal o senoidal");
        c.senoidal = fem == "senoidal";
        const double pp = d.num("pares_polos", 3.0), ppr = d.num("ppr", 0.0);
        if (c.kt_ncm_a <= 0 || c.r_ohm <= 0 || c.l_mh <= 0 || c.inercia_gcm2 <= 0 ||
            c.corriente_nominal <= 0 || c.corriente_pico <= 0)
            return mal("kt_ncm_a, r_ohm, l_mh, inercia_gcm2 y las corrientes tienen que ser "
                       "positivos");
        if (c.rozamiento_ncm < 0 || c.viscoso_mnms < 0)
            return mal("rozamiento_ncm y viscoso_mnms no pueden ser negativos");
        if (pp < 1 || pp > 50 || pp != std::floor(pp)) return mal("pares_polos va de 1 a 50");
        if (ppr < 0 || ppr > 100000 || ppr != std::floor(ppr)) return mal("ppr va de 0 a 100000");
        c.pares_polos = unsigned(pp);
        c.ppr = unsigned(ppr);
        const bool hall = !d.nodo_de("hall_vcc").empty() || !d.nodo_de("hall_gnd").empty() ||
                          !d.nodo_de("h1").empty() || !d.nodo_de("h2").empty() ||
                          !d.nodo_de("h3").empty();
        if (hall)
            for (const char* t : {"hall_vcc", "hall_gnd", "h1", "h2", "h3"})
                if (d.nodo_de(t).empty())
                    return mal(std::string("le falta <pin nombre=\"") + t + "\">: los Hall van "
                               "con su alimentacion y sus tres salidas");
        const bool enc = !d.nodo_de("enc_a").empty() || !d.nodo_de("enc_b").empty();
        if (enc && (d.nodo_de("enc_a").empty() || d.nodo_de("enc_b").empty()))
            return mal("el encoder lleva enc_a y enc_b");
        if (enc && !c.ppr) return mal("con enc_a y enc_b, ppr= dice cuantas lineas tiene");
        if (enc && !hall) return mal("el encoder se alimenta de hall_vcc y hall_gnd");
        auto nd = [&](const char* t) -> analog_net_if* {
            return d.nodo_de(t).empty() ? nullptr : &n[d.nodo_de(t)];
        };
        return new MotorBLDC(d.id.c_str(), n[d.nodo_de("u")], n[d.nodo_de("v")], n[d.nodo_de("w")],
                             c, nd("hall_vcc"), nd("hall_gnd"), nd("h1"), nd("h2"), nd("h3"),
                             nd("enc_a"), nd("enc_b"));
    });

REGISTRA_PARTE(ControladorMotor,
    Ayuda("Un CONTROLADOR DE MOTOR inteligente, de RELOJ Y DIRECCION EN LAZO CERRADO, con "
          "salida de freno y de error: un controlador tipo C5-E para un MotorBLDC. Cada "
          "flanco de subida de STEP es un paso hacia donde diga DIR; por dentro, una "
          "cascada de lazos de posicion y velocidad sobre lo que miden sus Hall o su "
          "encoder, cada lazo_us, y la corriente del eje q impuesta en el motor, con el "
          "tope en VCC. NO PIERDE PASOS SIN ENTERARSE: si el error de seguimiento pasa de "
          "error_max_grados durante error_ms, se para, echa el freno y lo dice por su "
          "salida de error. Con EN, corriente y se suelta el freno; sin EN, se echa el freno "
          "y, pasados freno_ms, se quita la corriente. Con mando=\"canopen\", en vez de STEP, "
          "DIR y EN, CANOPEN por su pin can: un esclavo CiA 301 con un subconjunto de CiA 402 "
          "-la maquina de estados, el perfil de posicion, el de velocidad y el homing- "
          "(doc/parts.md).")
      .ejemplo("<componente tipo=\"ControladorMotor\" id=\"U1\" pasos_vuelta=\"2000\">\n"
               "  <pin nombre=\"vcc\" nodo=\"X1.VCC\"/> <pin nombre=\"gnd\" nodo=\"X1.GND\"/>\n"
               "  <pin nombre=\"u\" nodo=\"X2.U\"/> <pin nombre=\"v\" nodo=\"X2.V\"/>\n"
               "  <pin nombre=\"w\" nodo=\"X2.W\"/>\n"
               "  <pin nombre=\"v5\" nodo=\"X3.5V\"/> <pin nombre=\"h1\" nodo=\"X3.H1\"/>\n"
               "  <pin nombre=\"h2\" nodo=\"X3.H2\"/> <pin nombre=\"h3\" nodo=\"X3.H3\"/>\n"
               "  <pin nombre=\"step\" nodo=\"X4.STEP\"/> <pin nombre=\"dir\" nodo=\"X4.DIR\"/>\n"
               "  <pin nombre=\"en\" nodo=\"X4.EN\"/> <pin nombre=\"freno\" nodo=\"X4.BRK\"/>\n"
               "  <pin nombre=\"error\" nodo=\"X4.ERR\"/>\n"
               "</componente>")
      .pin("vcc, gnd", "obligatorios", "La alimentacion, de 12 a 48 V: la de la logica y la del "
           "motor, y el tope de su tension.")
      .pin("u, v, w", "obligatorios", "Las tres fases del motor.")
      .pin("step, dir, en", "obligatorios, menos con CANopen", "Paso, direccion (alto: hacia "
           "delante) y habilitacion (alta: habilitado), con 10 kohm a masa por dentro y el "
           "umbral en umbral= voltios.")
      .pin("can", "con mando=\"canopen\"", "El hilo del bus CAN: el transceptor va dentro. "
           "Recesivo por encima de 1,65 V, como el de un CanWire.")
      .pin("fin_neg, fin_pos", "opcionales", "Los finales de carrera de abajo y de arriba, con "
           "pull-up a los 5 V de dentro y activos a nivel bajo: el homing por los metodos 17 y "
           "18, y fuera de el no se va hacia uno pisado. Solo con CANopen.")
      .pin("v5", "opcional", "Los 5 V de los sensores.")
      .pin("h1, h2, h3", "con los Hall", "Los Hall del motor, con 4,7 kohm a los 5 V de dentro.")
      .pin("enc_a, enc_b", "con encoder=\"si\"", "El encoder, con sus pull-ups.")
      .pin("freno", "opcional", "La salida del freno: a VCC, suelto; al aire, echado.")
      .pin("error", "opcional", "La salida de error: a masa con error, al aire sin el.")
      .atr("corriente_max", "10", "El tope de la consigna del eje q, en A.")
      .atr("pasos_vuelta", "2000", "Los pasos de STEP por vuelta del motor.")
      .atr("encoder", "no", "si: la posicion, del encoder (ppr=); no, de los Hall (pares_polos=).")
      .atr("pares_polos", "3", "Los del motor: 6·p cambios de Hall por vuelta.")
      .atr("ppr", "1000", "Las lineas del encoder.")
      .atr("kp_pos", "20; 50 con encoder", "La ganancia del lazo de posicion, en 1/s.")
      .atr("kp_vel, ki_vel", "0.015 y 1; 0.06 y 3 con encoder", "Las del de velocidad: A por rad/s y A "
           "por rad. Las de omision son las de un DB59L024035-A suelto; con los Hall, una medida "
           "cada 20°, mas bajas.")
      .atr("rpm_max", "4000", "El tope de la consigna de velocidad.")
      .atr("error_max_grados, error_ms", "360, 10", "El error de seguimiento que lo para, en "
           "grados del motor, y cuanto tiene que durar.")
      .atr("freno_ms", "100", "Lo que tarda el freno en soltarse y en echarse.")
      .atr("lazo_us", "1000", "El periodo de los lazos.")
      .atr("umbral", "2.5", "El umbral de las entradas, en V, con 0,25 de histeresis.")
      .atr("v_sobretension", "1,1 x vcc_max", "Por encima, corta el puente, echa el freno y "
           "da error: lo que devuelve el motor al frenar ha subido el bus.")
      .atr("mando", "pasos", "pasos: reloj y direccion, por STEP, DIR y EN; canopen: por el bus "
           "de campo, por el pin can.")
      .atr("nodo", "1", "Con CANopen, su numero de nodo: de 1 a 127.")
      .atr("can_kbps", "500", "La velocidad del bus: 125, 250, 500 o 1000 kbit/s.")
      .atr("terminador", "no", "si: lleva los 120 ohm del final del bus puestos.")
      .atr("arranque_ms", "100", "De la tension al boot-up: lo que tarda en hablar.")
      .nota("Deja ver `estado` (0 sin tension, 1 deshabilitado, 2 soltando el freno, 3 en "
            "marcha, 4 echando el freno, 5 error), `pasos`, `error_seguimiento` (grados), "
            "`corriente_q` (A, la consigna), `rpm` (las medidas), `corriente_vcc` (mA, de "
            "media), `freno_suelto` y la alarma `error`.")
      .nota("Con CANopen deja ver ademas `statusword` (0x6041), `nmt` (0, 4, 5 o 127), "
            "`posicion` (0x6064, en pasos) y `modo` (0x6061). Sus objetos: 1000, 1001, 1017, "
            "1018, los PDO 1400, 1401, 1600, 1601, 1800, 1801, 1A00 y 1A01 -con el mapeo fijo-, "
            "y de CiA 402 603F, 6040, 6041, 605A, 6060-6067, 606C, 607A, 607C, 6081, 6083-6085, "
            "6098, 6099, 609A, 60FF y 6502. Las posiciones, en pasos; las velocidades, en "
            "pasos/s.")
      .nota("Lo que no hace: la puesta en marcha automatica, el I²t, los modos sincronos de "
            "CiA 402 y el mapeo variable de los PDO.")
      .cpp("estado(), texto_estado(), pasos(), pasos_ignorados(), posicion_grados(), "
           "consigna_grados(), error_grados(), error_maximo_grados(), rpm_medidas(), "
           "corriente_q(), corriente_vcc_ma(), freno_suelto(), en_error(), causa()."),
    [](const Instancia& d, NodeMap& n, Netlist&) -> ExtPartBase* {
        auto mal = [&](const std::string& t) {
            SC_REPORT_ERROR("netlist", ("ControladorMotor '" + d.id + "': " + t).c_str());
            return nullptr;
        };
        const std::string mando = d.txt("mando", "pasos");
        if (mando != "pasos" && mando != "canopen") return mal("mando es pasos o canopen");
        ConfigControladorMotor c;
        c.canopen = mando == "canopen";
        for (const char* t : {"vcc", "gnd", "u", "v", "w"})
            if (d.nodo_de(t).empty()) return mal(std::string("le falta <pin nombre=\"") + t + "\">");
        if (!c.canopen) {
            for (const char* t : {"step", "dir", "en"})
                if (d.nodo_de(t).empty()) return mal(std::string("le falta <pin nombre=\"") + t + "\">");
            for (const char* t : {"can", "fin_neg", "fin_pos"})
                if (!d.nodo_de(t).empty())
                    return mal(std::string("el pin ") + t + " es del bus de campo: con mando=\"canopen\"");
        } else {
            if (d.nodo_de("can").empty()) return mal("con mando=\"canopen\" lleva <pin nombre=\"can\">");
            const double nd = d.num("nodo", 1.0), kb = d.num("can_kbps", 500.0);
            if (nd < 1 || nd > 127 || nd != std::floor(nd)) return mal("nodo va de 1 a 127");
            if (kb != 125 && kb != 250 && kb != 500 && kb != 1000)
                return mal("can_kbps es 125, 250, 500 o 1000");
            c.nodo = unsigned(nd);
            c.can_kbps = kb;
            c.terminador = d.si("terminador", false);
            c.arranque_ms = d.num("arranque_ms", c.arranque_ms);
            if (c.arranque_ms < 0 || c.arranque_ms > 10000) return mal("arranque_ms va de 0 a 10000");
        }
        c.corriente_max = d.num("corriente_max", c.corriente_max);
        const double pv = d.num("pasos_vuelta", 2000.0), pp = d.num("pares_polos", 3.0),
                     ppr = d.num("ppr", 1000.0);
        c.encoder = d.si("encoder", false);
        // Con el encoder, la medida es fina y los lazos pueden ir mas deprisa
        c.kp_pos = d.num("kp_pos", c.encoder ? 50.0 : c.kp_pos);
        c.kp_vel = d.num("kp_vel", c.encoder ? 0.06 : c.kp_vel);
        c.ki_vel = d.num("ki_vel", c.encoder ? 3.0 : c.ki_vel);
        c.rpm_max = d.num("rpm_max", c.rpm_max);
        c.error_max_grados = d.num("error_max_grados", c.error_max_grados);
        c.error_ms = d.num("error_ms", c.error_ms);
        c.freno_ms = d.num("freno_ms", c.freno_ms);
        c.lazo_us = d.num("lazo_us", c.lazo_us);
        c.v_sobretension = d.num("v_sobretension", 0.0);
        c.umbral = d.num("umbral", c.umbral);
        if (c.corriente_max <= 0 || c.corriente_max > 30)
            return mal("corriente_max va de 0 a 30 A");
        if (pv < 4 || pv > 1e6 || pv != std::floor(pv)) return mal("pasos_vuelta va de 4 a 1000000");
        if (pp < 1 || pp > 50 || pp != std::floor(pp)) return mal("pares_polos va de 1 a 50");
        if (ppr < 1 || ppr > 100000 || ppr != std::floor(ppr)) return mal("ppr va de 1 a 100000");
        if (c.kp_pos < 0 || c.kp_vel < 0 || c.ki_vel < 0 || c.rpm_max <= 0)
            return mal("las ganancias no pueden ser negativas, y rpm_max es positivo");
        if (c.error_max_grados <= 0 || c.error_ms < 0 || c.freno_ms < 0)
            return mal("error_max_grados es positivo; error_ms y freno_ms, no negativos");
        if (c.lazo_us < 50 || c.lazo_us > 10000) return mal("lazo_us va de 50 a 10000");
        c.pasos_vuelta = unsigned(pv);
        c.pares_polos = unsigned(pp);
        c.ppr = unsigned(ppr);
        if (c.encoder) {
            if (d.nodo_de("enc_a").empty() || d.nodo_de("enc_b").empty())
                return mal("con encoder=\"si\" lleva enc_a y enc_b");
        } else {
            for (const char* t : {"h1", "h2", "h3"})
                if (d.nodo_de(t).empty())
                    return mal(std::string("le falta <pin nombre=\"") + t + "\">: sin encoder, la "
                               "posicion es la de los Hall");
        }
        auto nd = [&](const char* t) -> analog_net_if* {
            return d.nodo_de(t).empty() ? nullptr : &n[d.nodo_de(t)];
        };
        return new ControladorMotor(d.id.c_str(), c, n[d.nodo_de("vcc")], n[d.nodo_de("gnd")],
                                    n[d.nodo_de("u")], n[d.nodo_de("v")], n[d.nodo_de("w")],
                                    nd("step"), nd("dir"), nd("en"),
                                    nd("v5"), nd("h1"), nd("h2"), nd("h3"), nd("enc_a"),
                                    nd("enc_b"), nd("freno"), nd("error"), nd("can"),
                                    nd("fin_neg"), nd("fin_pos"));
    });

REGISTRA_PARTE(L298,
    Ayuda("El L298 de ST: DOS PUENTES EN H completos para motores de continua. "
          "Con ENA alto, IN1 alto e IN2 bajo llevan OUT1 a VS y OUT2 a masa; al "
          "reves, al reves; iguales, el motor frena en corto; con ENA bajo las dos "
          "salidas se quedan al aire y el motor va libre. Igual ENB, IN3, IN4, OUT3 "
          "y OUT4. Las entradas son TTL -bajo hasta 1,5 V, alto desde 2,3 V-: "
          "valen con 3,3 V. Las salidas son Darlington y no llegan a los rieles: "
          "caen 0,7 V mas 0,65 ohm arriba y 0,7 V mas 0,5 ohm abajo, que son "
          "los 1,35 y 1,2 V de la hoja de datos con 1 A. Lo que sale por las "
          "salidas altas lo pide a VS, con su consumo de reposo; la logica, a VSS, "
          "que necesita de 4,5 a 7 V.")
      .ejemplo("<componente tipo=\"L298\" id=\"U1\">\n"
               "  <pin nombre=\"vs\"   nodo=\"X1.12V\"/>\n"
               "  <pin nombre=\"vss\"  nodo=\"V5\"/>\n"
               "  <pin nombre=\"gnd\"  nodo=\"X1.GND\"/>\n"
               "  <pin nombre=\"ena\"  nodo=\"JA.ENA\"/>\n"
               "  <pin nombre=\"in1\"  nodo=\"P1.IN1\"/>\n"
               "  <pin nombre=\"in2\"  nodo=\"P1.IN2\"/>\n"
               "  <pin nombre=\"enb\"  nodo=\"JB.ENB\"/>\n"
               "  <pin nombre=\"in3\"  nodo=\"P1.IN3\"/>\n"
               "  <pin nombre=\"in4\"  nodo=\"P1.IN4\"/>\n"
               "  <pin nombre=\"out1\" nodo=\"MA.OUT1\"/>\n"
               "  <pin nombre=\"out2\" nodo=\"MA.OUT2\"/>\n"
               "  <pin nombre=\"out3\" nodo=\"MB.OUT3\"/>\n"
               "  <pin nombre=\"out4\" nodo=\"MB.OUT4\"/>\n"
               "</componente>")
      .pin("vs", "obligatorio", "La alimentacion de los motores, hasta 46 V.")
      .pin("vss", "obligatorio", "La de la logica, de 4,5 a 7 V.")
      .pin("gnd", "obligatorio", "La masa; tambien la de los SENSE A y B.")
      .pin("ena, enb", "obligatorios", "La habilitacion de cada puente.")
      .pin("in1 .. in4", "obligatorios", "Las entradas: in1 e in2 del puente A, in3 e "
           "in4 del B.")
      .pin("out1 .. out4", "obligatorios", "Las salidas: out1 y out2 del A, out3 y out4 "
           "del B.")
      .atr("diodos", "no", "si: los diodos de libre circulacion que el chip necesita por "
           "fuera, y que el modulo L298N lleva. Una salida que se suelta llevando la "
           "corriente de la bobina de un motor la sigue llevando por su diodo -desde "
           "masa, a -0,9 V, o hacia VS, a VS + 0,9 V- hasta que se acaba. Sin ellos, "
           "esa corriente se corta.")
      .nota("Deja ver `corriente_a` y `corriente_b` (mA, la de cada motor, la que sale "
            "por OUT1 y OUT3), `corriente_vs` (mA, lo que pide a VS) y `disipacion` "
            "(W, lo que se queda en el chip), las cuatro DE MEDIA -un filtro de 5 ms-, "
            "y `logica` (0/1). Avisa, una vez cada "
            "cosa, de una entrada a un nivel que no es ni alto ni bajo, de la logica "
            "sin tension y de mas de 2 A por una salida, que es lo que aguanta: el "
            "L298 no se protege.")
      .cpp("logica(), habilitado(p), estado(p) -adelante, atras, freno o libre-, "
           "corriente_ma(p), corriente_salida(k), corriente_vs_ma(), "
           "corriente_vss_ma(), disipacion() y disipacion_max()."),
    [](const Instancia& d, NodeMap& n, Netlist&) -> ExtPartBase* {
        const char* todos[] = {"vs", "vss", "gnd", "ena", "enb", "in1", "in2", "in3", "in4",
                               "out1", "out2", "out3", "out4"};
        for (const char* t : todos)
            if (d.nodo_de(t).empty()) {
                SC_REPORT_ERROR("netlist", ("L298 '" + d.id + "': le falta <pin nombre=\"" +
                                            std::string(t) + "\">; lleva las trece "
                                            "patillas").c_str());
                return nullptr;
            }
        analog_net_if* en[2] = {&n[d.nodo_de("ena")], &n[d.nodo_de("enb")]};
        analog_net_if* in[4] = {&n[d.nodo_de("in1")], &n[d.nodo_de("in2")],
                                &n[d.nodo_de("in3")], &n[d.nodo_de("in4")]};
        analog_net_if* out[4] = {&n[d.nodo_de("out1")], &n[d.nodo_de("out2")],
                                 &n[d.nodo_de("out3")], &n[d.nodo_de("out4")]};
        const std::string di = d.txt("diodos", "no");
        if (di != "si" && di != "no") {
            SC_REPORT_ERROR("netlist", ("L298 '" + d.id + "': diodos es si o no").c_str());
            return nullptr;
        }
        ConfigL298 c;
        c.diodos = di == "si";
        return new L298(d.id.c_str(), n[d.nodo_de("vs")], n[d.nodo_de("vss")],
                        n[d.nodo_de("gnd")], en, in, out, c);
    });

REGISTRA_PARTE(Regulador,
    Ayuda("Un REGULADOR LINEAL de tres patillas, como el 78M05 de los modulos L298N: "
          "da `v` voltios por la salida mientras la entrada le deje `caida` de "
          "margen; con menos, la entrada menos la caida, y lo deja ver como una "
          "alarma, `sin_margen`. Lo que entrega lo pide a la entrada, mas su "
          "corriente de reposo: una bateria floja se nota a los dos lados.")
      .ejemplo("<componente tipo=\"Regulador\" id=\"U2\" v=\"5\" caida=\"2\">\n"
               "  <pin nombre=\"entrada\" nodo=\"X1.12V\"/>\n"
               "  <pin nombre=\"salida\"  nodo=\"JP5.REG\"/>\n"
               "  <pin nombre=\"gnd\"     nodo=\"X1.GND\"/>\n"
               "</componente>")
      .pin("entrada", "obligatorio", "La entrada.")
      .pin("salida", "obligatorio", "La salida regulada.")
      .pin("gnd", "obligatorio", "La masa.")
      .atr("v", "5", "La tension de salida, en V.")
      .atr("caida", "2", "El margen que necesita entre la entrada y la salida, en V.")
      .atr("limite_ma", "500", "Lo que da: pasar de ahi se avisa.")
      .atr("iq_ma", "5", "Su corriente de reposo, que tambien pide a la entrada.")
      .atr("r", "0.1", "La resistencia de su salida, en ohmios.")
      .nota("Deja ver `tension` (V), `corriente` (mA, la de la salida) y `sin_margen`, "
            "una alarma. Avisa de la falta de margen y de pasar de limite_ma.")
      .cpp("tension(), corriente_ma() y sin_margen()."),
    [](const Instancia& d, NodeMap& n, Netlist&) -> ExtPartBase* {
        for (const char* t : {"entrada", "salida", "gnd"})
            if (d.nodo_de(t).empty()) {
                SC_REPORT_ERROR("netlist", ("Regulador '" + d.id + "': le falta <pin nombre=\"" +
                                            std::string(t) + "\">").c_str());
                return nullptr;
            }
        const double v = d.num("v", 5.0), caida = d.num("caida", 2.0);
        const double lim = d.num("limite_ma", 500.0), iq = d.num("iq_ma", 5.0);
        if (v <= 0 || caida < 0 || lim <= 0 || iq < 0) {
            SC_REPORT_ERROR("netlist", ("Regulador '" + d.id + "': v y limite_ma tienen que "
                                        "ser positivos, y caida e iq_ma no negativos").c_str());
            return nullptr;
        }
        return new Regulador(d.id.c_str(), n[d.nodo_de("entrada")], n[d.nodo_de("salida")],
                             n[d.nodo_de("gnd")], v, caida, lim, iq, d.num("r", 0.1));
    });

REGISTRA_PARTE(Driver,
    Ayuda("Salida digital externa generica: otro chip de la placa gobernando "
          "ese pin. NACE EN ALTA IMPEDANCIA y solo conduce cuando se le manda "
          "desde C++. Sirve para dos cosas: dar un nivel a una entrada del "
          "MCU, y provocar a proposito el conflicto con una salida push-pull "
          "para ver la sobrecorriente en el pad.")
      .ejemplo("<componente tipo=\"Driver\" id=\"U3\" vdd=\"3.3\" r_out=\"25\">\n"
               "  <pin nombre=\"pin\" nodo=\"PB6\"/>\n"
               "</componente>")
      .pin("pin", "obligatorio", "El pin que gobierna.")
      .atr("vdd", "3.3", "La tension de su nivel alto.")
      .atr("r_out", "25",
           "Su impedancia de salida, en ohmios. Bajarla lo hace mas fuerte en "
           "un conflicto.")
      .cpp("set(nivel) para un cero o un uno, set_volts(v, r) para una tension "
           "cualquiera con su resistencia, y hiz() para soltarlo."),
    [](const Instancia& d, NodeMap& n, Netlist&) -> ExtPartBase* {
        return new Driver(n[d.nodo_de("pin")], d.num("vdd", 3.3), d.num("r_out", 25.0));
    });

// La nota de la ficha que dice que hay: sale de la tabla, para no tener dos
// listas que puedan discrepar
inline const char* nota_logica() {
    static const std::string s = "LO QUE HAY. Familias: " + familias_logica_texto() +
        ". Funciones: " + funciones_logica_texto() + ".";
    return s.c_str();
}

REGISTRA_PARTE(Logica,
    Ayuda("Un chip logico de la serie 7400, TTL o CMOS: sus puertas, su "
          "logica combinacional -decodificadores, multiplexores, comparadores, "
          "sumadores, buffers- o secuencial -biestables, registros, contadores-, "
          "con la parte electrica de su familia -los "
          "umbrales, la salida, la carga de una entrada TTL, el retardo- "
          "(doc/analisis_logica_7400.md). Deja ver el nivel de cada patilla: 0, "
          "1, X, Z o conmutando.")
      .ejemplo("<componente tipo=\"Logica\" id=\"U1\" ref=\"74HC00\">\n"
               "  <pin nombre=\"VCC\" nodo=\"5V\"/> <pin nombre=\"GND\" nodo=\"GND\"/>\n"
               "  <pin nombre=\"1A\" nodo=\"PA0\"/> <pin nombre=\"1B\" nodo=\"PA1\"/>\n"
               "  <pin nombre=\"3\" nodo=\"n1\"/>   <!-- 1Y -->\n"
               "</componente>")
      .pin("1..N o su nombre", "VCC y GND, obligatorios",
           "Las patillas del DIP, por su numero o por su nombre en la hoja de TI: "
           "`1A`, `1Y`, `1OE`, `VCC`, `GND`. Una sin <pin> esta al aire: una "
           "entrada CMOS al aire es X, y una TTL, 1.")
      .atr("ref", "(o familia y funcion)",
           "El chip: 74HC00, SN74LS04, 74hct125... La familia y la funcion, "
           "juntas. La serie 4000B, como en sus hojas: CD4511B, 4511B o "
           "74CD4000B4511.")
      .atr("familia", "(la de ref)", "La familia por separado: LS, HC, LVC, CD4000B...")
      .atr("funcion", "(la de ref)", "La funcion por separado: 00, 04, 125...")
      .atr("umbral", "garantizado",
           "garantizado: los VIL y VIH de la hoja, y entre los dos X. tipico: "
           "un solo punto, VCC/2 en CMOS y 1,4 V en TTL y en las familias T, "
           "sin X: el comportamiento de un chip medio y no del peor.")
      .atr("tpd", "(los de la familia)",
           "El retardo de cada puerta, en ns, el mismo para subir y para bajar. "
           "Sin el, los de la hoja: tPLH al subir y tPHL al bajar, interpolados "
           "en VCC. Es INERCIAL: un pulso mas corto no pasa. Con 0, logica "
           "ideal; un lazo (dos NAND cruzadas) necesita mas de 0. Los <retardo> "
           "lo pisan pin a pin.")
      .hijo("retardo", "opcional, varios",
            "<retardo pin=\"1OE 2OE\" tpzh=\"18\" tpzl=\"18\" tphz=\"12\" tplz=\"12\"/>: "
            "los retardos, en ns, de los cambios de salida que PROVOCA ese pin de "
            "entrada (o de habilitacion), por su numero o su nombre, varios "
            "separados por espacios, o `*` para todos. Por el nivel de la salida "
            "antes y despues: tplh (0 a 1), tphl (1 a 0), tpzh (Z a 1), tpzl (Z a "
            "0), tphz (1 a Z), tplz (0 a Z) y tpx (a o desde X; sin el, el mayor "
            "de los que de). tpd los da todos iguales, y los demas del mismo "
            "<retardo> lo pisan. a=\"1Y\" lo limita a esa salida. "
            "escala_vcc=\"si\" los toma como medidos a la VCC nominal de la "
            "familia y los escala con ella, en la proporcion en que cambian los "
            "de la familia. Lo que un <retardo> no da sale del siguiente: pin y "
            "salida, pin, `*` y salida, `*`, y despues tpd= de la pieza o la "
            "familia. Si cambian a la vez varias entradas, manda el mayor; un "
            "cambio que no provoca una entrada (la VCC) usa los de la pieza.")
      .nota("Deja ver un observable por patilla con senal, con el nombre de la "
            "hoja y la unidad `nivel`: 0, 1, X = 2, Z = 3, y 4 si ha cambiado "
            "mas de una vez en el ultimo 1/60 s simulado. Ademas `VCC`, en "
            "voltios, y las alarmas `fuera_de_rango` (VCC fuera de la hoja) y "
            "`sobretension` (una entrada por encima de lo que la familia admite).")
      .nota("Una salida abierta (03, 05) solo tira a masa: necesita su pull-up, "
            "y si varias comparten nodo, <nodo bus=\"si\">.")
      .nota("Las combinacionales (nivel B: 42, 85, 138...) se evaluan en tres valores, "
            "0, 1 y X: una X solo llega a una salida si importa. Las patillas A y B de "
            "un 245 son de ida y vuelta: conducen o se leen segun DIR.")
      .nota("Las secuenciales (nivel C: 74, 164, 595, 161, 393...) tienen ESTADO: X al "
            "encender, hasta que un borrado, una carga o un flanco lo fija. Las etapas de "
            "un contador asincrono (393) cambian una tras otra, con el retardo de la "
            "familia: entre medias se ven los estados falsos. El registro de "
            "desplazamiento del 595 deja ver sus bits, SR0 a SR7.")
      .nota("Las de 7 segmentos y los contadores BCD (nivel D, fase L6: 47, 247, 48, "
            "248, 49, 4511, 4543, 4026, 4033, 90, 390, 160, 162, 190, 192, 4518, 4510, "
            "4029): la salida de cada patilla puede no ser la de la familia. ABIERTA "
            "(las a-g del 47 y el 247, que absorben la corriente del segmento: "
            "necesitan la resistencia del display), con su PULL-UP INTERNO (las del 48 "
            "y el 248, el BI/RBO, que es de ida y vuelta: se lee o tira a masa) o con "
            "la fuerza de la hoja (las del 4511 de la serie 4000B, bipolares: VDD - 1 V "
            "con 22,5 ohm). Los 47 a 49 y el 90 solo se fabrican en LS; los 4026, "
            "4033, 4510 y 4029, en la serie 4000B (CD4026B...).")
      .nota("Lo que no hace: el consumo, la histeresis propia de las Schmitt (usa "
            "VIL y VIH de la familia), el retardo propio de cada funcion (usa el "
            "del 00) y la lista de que funcion existe en que familia: deja pedir un "
            "74LVC132 aunque no se fabrique.")
      .nota(nota_logica())
      .cpp("nivel(\"1Y\"), vcc(), encendido(), vih(), vil(), tplh(), tphl(), tpd() "
           "(el mayor), retardo(\"1OE\", NZ, N1) (el de un cambio que provoca un pin, "
           "con los <retardo>), sobretension() y sobretensiones(). OpcionesLogica::retardos "
           "son los <retardo>."),
    [](const Instancia& d, NodeMap& n, Netlist&) -> ExtPartBase* {
        auto mal = [&](const std::string& t) -> ExtPartBase* {
            SC_REPORT_ERROR("netlist", ("Logica '" + d.id + "': " + t).c_str());
            return nullptr;
        };
        const FamiliaLogica* fam = nullptr;
        const FuncionLogica* fun = nullptr;
        const std::string ref = d.txt("ref");
        if (!ref.empty() && !parte_ref_logica(ref, fam, fun)) {
            if (fam && !fun) return mal("la funcion de " + ref + " no esta. Las que hay: " +
                                        funciones_logica_texto());
            if (!fam && fun) return mal("la familia de " + ref + " no esta. Las que hay: " +
                                        familias_logica_texto());
            return mal(ref + " no es un chip de la serie 7400 que se conozca. Familias: " +
                       familias_logica_texto() + ". Funciones: " + funciones_logica_texto());
        }
        if (!d.txt("familia").empty()) fam = busca_familia_logica(d.txt("familia"));
        if (!d.txt("funcion").empty()) fun = busca_funcion_logica(d.txt("funcion"));
        if (!fam) return mal("falta la familia (ref= o familia=): " + familias_logica_texto());
        if (!fun) return mal("falta la funcion (ref= o funcion=): " + funciones_logica_texto());
        OpcionesLogica op;
        const std::string um = d.txt("umbral", "garantizado");
        if (um != "garantizado" && um != "tipico") return mal("umbral es garantizado o tipico");
        op.tipico = um == "tipico";
        if (!d.txt("tpd").empty()) {
            const double t = d.num("tpd", -1.0);
            if (t < 0.0 || t > 1e6) return mal("tpd va de 0 a 1000000 ns");
            op.tpd = t * 1e-9;
        }
        // Una patilla por su numero o por su nombre (0: no existe)
        auto patilla = [&](const std::string& t) -> unsigned {
            if (!t.empty() && t.find_first_not_of("0123456789") == std::string::npos)
                return t.size() < 4 ? unsigned(std::stoul(t)) : 0u;
            for (unsigned k = 1; k <= fun->patillas; ++k)
                if (t == fun->nombre[k] && *fun->nombre[k]) return k;
            return 0;
        };
        // Los <retardo>
        {
            std::vector<bool> entrada, salida;
            pines_logica(*fun, entrada, salida);
            auto gobierna = [&](unsigned e, unsigned s) { return gobierna_logica(*fun, e, s); };
            auto lista = [](const std::string& t) {
                std::vector<std::string> v;
                std::istringstream is(t);
                for (std::string w; is >> w;) v.push_back(w);
                return v;
            };
            std::set<std::pair<unsigned, unsigned>> vistos;
            for (const HijoXml& h : d.hijos) {
                if (h.nombre != "retardo") continue;
                RetardosPin r;
                std::string pins, as;
                bool hay_pin = false, tpd_pin = false;
                double tpd = -1.0;
                for (const auto& a : h.attrs) {
                    if (a.first == "pin") { pins = a.second; hay_pin = true; continue; }
                    if (a.first == "a") { as = a.second; continue; }
                    if (a.first == "escala_vcc") {
                        if (a.second != "si" && a.second != "no")
                            return mal("<retardo>: escala_vcc es si o no");
                        r.escala_vcc = a.second == "si";
                        continue;
                    }
                    int k = -1;
                    for (unsigned j = 0; j < NKind; ++j) if (a.first == kNombreKind[j]) k = int(j);
                    if (k < 0 && a.first != "tpd")
                        return mal("<retardo>: no tiene el atributo '" + a.first + "'. Los suyos: "
                                   "pin, a, tpd, tplh, tphl, tpzh, tpzl, tphz, tplz, tpx y escala_vcc");
                    char* fin = nullptr;
                    const double t = std::strtod(a.second.c_str(), &fin);
                    if (a.second.empty() || *fin || !(t >= 0.0) || t > 1e6)
                        return mal("<retardo> " + a.first + "=\"" + a.second +
                                   "\": va de 0 a 1000000 ns");
                    if (k < 0) { tpd = t * 1e-9; tpd_pin = true; }
                    else r.t[k] = t * 1e-9;
                }
                if (!hay_pin || lista(pins).empty())
                    return mal("<retardo> necesita pin=: uno o varios, o *");
                if (tpd_pin)
                    for (double& x : r.t) if (x < 0.0) x = tpd;
                if (!r.alguno())
                    return mal("<retardo pin=\"" + pins + "\"> no da ningun retardo");
                std::vector<unsigned> ps, ss;
                for (const std::string& w : lista(pins)) {
                    if (w == "*") { ps.push_back(0); continue; }
                    const unsigned p = patilla(w);
                    if (p < 1 || p > fun->patillas || !entrada[p])
                        return mal("<retardo pin=\"" + w + "\">: no es una entrada del 74xx" +
                                   std::string(fun->ref));
                    ps.push_back(p);
                }
                for (const std::string& w : lista(as)) {
                    const unsigned s = patilla(w);
                    if (s < 1 || s > fun->patillas || !salida[s])
                        return mal("<retardo a=\"" + w + "\">: no es una salida del 74xx" +
                                   std::string(fun->ref));
                    ss.push_back(s);
                }
                if (ss.empty()) ss.push_back(0);
                for (unsigned p : ps)
                    for (unsigned s : ss) {
                        if (p && s && !gobierna(p, s))
                            return mal("<retardo>: " + std::string(fun->nombre[p]) +
                                       " no gobierna " + fun->nombre[s]);
                        if (!vistos.insert({p, s}).second)
                            return mal("<retardo>: " + std::string(p ? fun->nombre[p] : "*") +
                                       (s ? std::string(" a ") + fun->nombre[s] : std::string()) +
                                       " sale dos veces");
                        RetardoPinLogica x;
                        x.pin = p; x.a = s; x.r = r;
                        op.retardos.push_back(x);
                    }
            }
        }
        // Cada <pin>, por numero o por nombre, a su patilla
        std::vector<analog_net_if*> nets(fun->patillas + 1, nullptr);
        for (const Conexion& c : d.pines) {
            const unsigned p = patilla(c.pin);
            if (p < 1 || p > fun->patillas)
                return mal("un 74xx" + std::string(fun->ref) + " no tiene la patilla '" + c.pin + "'");
            if (!*fun->nombre[p])
                return mal("la patilla " + std::to_string(p) + " de un 74xx" + fun->ref +
                           " no esta conectada por dentro (NC)");
            if (nets[p]) return mal("la patilla " + std::to_string(p) + " (" + fun->nombre[p] +
                                    ") sale dos veces");
            nets[p] = &n[c.nodo];
        }
        if (!nets[fun->vcc] || !nets[fun->gnd])
            return mal("le faltan VCC y GND (patillas " + std::to_string(fun->vcc) + " y " +
                       std::to_string(fun->gnd) + ")");
        return new Logica(d.id.c_str(), *fam, *fun, nets, op);
    });

REGISTRA_PARTE(SignalLink,
    Ayuda("Una pista de placa entre dos pines: lo que hay entre el TX de un "
          "puerto serie y el RX del otro. Lee la tension del origen, la "
          "digitaliza CON EL MISMO UMBRAL DE HISTERESIS QUE UN PAD (sube a "
          "0,55*VDD, baja a 0,45*VDD) y la reproduce en el destino con 50 "
          "ohmios.")
      .ejemplo("<componente tipo=\"SignalLink\" id=\"pista1\">\n"
               "  <pin nombre=\"origen\"  nodo=\"u0.PD12\"/>\n"
               "  <pin nombre=\"destino\" nodo=\"u1.PB4\"/>\n"
               "</componente>")
      .pin("origen", "obligatorio",
           "Solo se lee: no lleva driver, y en el netlist sale marcado como "
           "pasivo.")
      .pin("destino", "obligatorio", "El que la pista gobierna.")
      .nota("ES UNIDIRECCIONAL POR CONSTRUCCION, que es lo que hace falta en "
            "un enlace full-duplex donde cada hilo tiene un unico emisor. Un "
            "hilo compartido de verdad -medio duplex, colector abierto- no se "
            "modela con esta pieza, sino conectando los dos pines al mismo "
            "nodo con <nodo une=\"PB9 PD3\">. Frente a ese nodo compartido la "
            "pista tiene dos ventajas y una carencia: se puede desoldar en "
            "marcha (conectada=\"no\") y no carga el origen, pero el conflicto "
            "entre los dos extremos es invisible.")
      .nota("Sirve igual entre dos pines del MISMO MCU: llevar la salida PWM "
            "de un temporizador a la entrada de captura de otro es como se "
            "mide con un temporizador lo que genera el de al lado.")
      .nota("Sin atributos: 3,3 V y 50 ohmios fijos."),
    [](const Instancia& d, NodeMap& n, Netlist&) -> ExtPartBase* {
        return new SignalLink(d.id.c_str(), n[d.nodo_de("origen")],
                                            n[d.nodo_de("destino")]);
    });

REGISTRA_PARTE(ExtClock,
    Ayuda("Oscilador de encapsulado o generador de senal: una onda cuadrada "
          "de 0 a 3,3 V con 50 ohmios de salida. Es la pieza que va cuando la "
          "senal de reloj la trae otro chip por el pin -el MCO de un ST-LINK "
          "alimentando el HSE en modo BYPASS, por ejemplo-, frente al Crystal, "
          "que es el cuarzo del lazo oscilador del propio MCU.")
      .ejemplo("<componente tipo=\"ExtClock\" id=\"OSC1\" hz=\"8e6\">\n"
               "  <pin nombre=\"out\" nodo=\"PH0\"/>\n"
               "</componente>")
      .pin("out", "obligatorio", "El pin al que entrega la onda.")
      .atr("hz", "0",
           "Frecuencia en hercios. CON 0 LA PIEZA NO CONDUCE: queda en alta "
           "impedancia y no gasta tiempo de simulacion, que es lo razonable al "
           "arrancar; se enciende luego desde C++.")
      .nota("CUIDADO CON LAS UNIDADES: hz=\"8M\" son OCHO HERCIOS, no ocho "
            "megahercios, y la placa se monta sin quejarse. Escribase 8e6. Es "
            "el fallo silencioso mas caro de este formato.")
      .atr("onda", "si",
           "no: SIN ONDA. El pin queda a nivel bajo y la pieza DICE su "
           "frecuencia en el nodo; un HSE o un LSE en modo bypass la toman "
           "como si la hubieran medido, y sin cristal (HSE_ON) basta con que "
           "haya algo en el pin. Lo que se pierde es la onda: quien mire los "
           "flancos del pin no vera ninguno. Es para las fuentes de reloj que "
           "solo alimentan un oscilador -el MCO de un ST-LINK-, cuya onda a "
           "8 MHz cuesta mas que el resto de la placa.")
      .cpp("set_freq(hz) enciende, apaga (con 0) y cambia la frecuencia en "
           "marcha."),
    [](const Instancia& d, NodeMap& n, Netlist&) -> ExtPartBase* {
        return new ExtClock(d.id.c_str(), n[d.nodo_de("out")], d.num("hz", 0.0),
                            3.3, 50.0, d.si("onda", true));
    });

REGISTRA_PARTE(I2cWire,
    Ayuda("El hilo de un bus I2C: CORTOCIRCUITA ENTRE SI N PINES y les pone un "
          "pull-up comun. Es de colector abierto -nadie fuerza un uno, solo se "
          "tira de la linea a cero (30 ohmios) o se suelta- y todo eso ocurre "
          "de verdad en el nodo. Es lo que permite que el I2C1 del MCU y el "
          "I2C3 hablen por el mismo bus, o que una EEPROM este colgada de los "
          "mismos hilos que el maestro.")
      .ejemplo("<componente tipo=\"I2cWire\" id=\"scl_bus\" r_pull=\"4700\">\n"
               "  <pin nombre=\"l0\" nodo=\"PB6\"/>\n"
               "  <pin nombre=\"l1\" nodo=\"PA8\"/>\n"
               "</componente>")
      .pin("l0, l1, ...", "al menos uno",
           "Los pines que quedan unidos. Es un BUS INDEXADO: se cuenta desde "
           "cero y sin huecos, asi que declarar l0, l1 y l3 da un hilo de DOS "
           "lineas, no de cuatro.")
      .atr("r_pull", "4700",
           "El pull-up, en ohmios. Subirlo hace la linea mas lenta al "
           "soltarla, que es el efecto real de un pull-up flojo.")
      .nota("HACE FALTA UNA INSTANCIA POR LINEA: una para SCL y otra para SDA. "
            "Y el nodo de cada linea querra bus=\"si\", porque por definicion "
            "tendra varios conductores."),
    [](const Instancia& d, NodeMap& n, Netlist&) -> ExtPartBase* {
        return new I2cWire(d.id.c_str(), nets_bus(d, n, "l"), 3.3,
                           d.num("r_pull", 4700.0));
    });

REGISTRA_PARTE(I2cEeprom,
    Ayuda("Una 24Cxx colgada de los pines: 64 bytes, direccionamiento de un "
          "byte de puntero, escritura y lectura secuenciales, y su bit de "
          "reconocimiento. Habla el protocolo de verdad sobre el nodo, no una "
          "simplificacion por encima.")
      .ejemplo("<componente tipo=\"I2cEeprom\" id=\"U5\" dir=\"0x50\">\n"
               "  <pin nombre=\"scl\" nodo=\"PB6\"/>\n"
               "  <pin nombre=\"sda\" nodo=\"PB7\"/>\n"
               "</componente>")
      .pin("scl", "obligatorio", "El reloj del bus.")
      .pin("sda", "obligatorio", "Los datos del bus, bidireccional.")
      .atr("dir", "0x50 (80)",
           "Direccion de esclavo de 7 bits. Se puede escribir en hexadecimal "
           "(0x50) o en decimal (80).")
      .atr("contenido", "ninguno",
           "Un fichero Intel HEX con sus 64 bytes, desde 0: se carga al arrancar y se "
           "guarda al acabar, tambien con Ctrl-C. Si aun no existe, la pieza "
           "arranca como siempre y el fichero se crea. En un <sistema>, "
           "<memoria ref=\"placa/id\" contenido=\"...\"/> manda sobre el de la "
           "placa, y --contenido ID=FICHERO sobre los dos")
      .cpp("peek/poke para ver y poner memoria, set_ack(false) para provocar "
           "un NACK y set_stretch_us() para que retenga el reloj."),
    [](const Instancia& d, NodeMap& n, Netlist&) -> ExtPartBase* {
        return new I2cEeprom(d.id.c_str(), n[d.nodo_de("scl")], n[d.nodo_de("sda")],
                             uint8_t(d.num("dir", 0x50)));
    });

REGISTRA_PARTE(FuenteAjustable,
    Ayuda("Una tension que se mueve con un mando: el cursor de un "
          "potenciometro visto como su equivalente de Thevenin. Los ejes de un "
          "joystick, los de un acelerometro analogico, un microfono en "
          "reposo.")
      .ejemplo("<componente tipo=\"FuenteAjustable\" id=\"JOY_X\" v=\"1.65\">\n"
               "  <pin nombre=\"pin\" nodo=\"P6.0\"/>\n"
               "</componente>")
      .pin("pin", "obligatorio", "El nodo al que da la tension.")
      .atr("v", "1.65", "La tension de partida, en voltios.")
      .atr("vmin", "0", "El minimo del mando.")
      .atr("vmax", "3.3", "El maximo del mando.")
      .atr("r", "100", "Su resistencia de salida, en ohmios.")
      .cpp("pon_tension(v)."),
    [](const Instancia& d, NodeMap& n, Netlist&) -> ExtPartBase* {
        return new FuenteAjustable(n[d.nodo_de("pin")], d.num("v", 1.65), d.num("vmin", 0.0),
                                   d.num("vmax", 3.3), d.num("r", 100.0), d.id.c_str());
    });

REGISTRA_PARTE(Zumbador,
    Ayuda("Un zumbador magnetico tras su transistor: para el pin es una carga a "
          "masa, y escucha el PWM que le llega. Dice si suena y a que "
          "frecuencia (el periodo entre dos flancos de subida).")
      .ejemplo("<componente tipo=\"Zumbador\" id=\"BUZ\">\n"
               "  <pin nombre=\"pin\" nodo=\"P2.7\"/>\n"
               "</componente>")
      .pin("pin", "obligatorio", "La senal que lo mueve.")
      .atr("r_carga", "1000", "La carga que ve el pin, en ohmios.")
      .cpp("sonando() y frecuencia()."),
    [](const Instancia& d, NodeMap& n, Netlist&) -> ExtPartBase* {
        return new Zumbador(d.id.c_str(), n[d.nodo_de("pin")], d.num("r_carga", 1000.0));
    });

REGISTRA_PARTE(Opt3001,
    Ayuda("El sensor de luz ambiental OPT3001 de TI, por I2C: el resultado en "
          "lux con exponente y mantisa, la escala automatica, conversiones de "
          "100 u 800 ms, una vez o continuas, y los limites con su patilla INT. "
          "Habla el protocolo de verdad sobre los nodos.")
      .ejemplo("<componente tipo=\"Opt3001\" id=\"U3\" dir=\"0x44\" lux=\"300\">\n"
               "  <pin nombre=\"scl\" nodo=\"P6.5\"/>\n"
               "  <pin nombre=\"sda\" nodo=\"P6.4\"/>\n"
               "  <pin nombre=\"int\" nodo=\"P4.6\"/>\n"
               "</componente>")
      .pin("scl", "obligatorio", "El reloj del bus.")
      .pin("sda", "obligatorio", "Los datos del bus.")
      .pin("int", "opcional", "La interrupcion, de drenador abierto.")
      .atr("dir", "0x44", "Direccion de 7 bits (0x44-0x47 segun ADDR).")
      .atr("lux", "300", "La luz de partida; tiene mando."),
    [](const Instancia& d, NodeMap& n, Netlist&) -> ExtPartBase* {
        analog_net_if* intn = d.nodo_de("int").empty() ? nullptr : &n[d.nodo_de("int")];
        return new Opt3001(d.id.c_str(), n[d.nodo_de("scl")], n[d.nodo_de("sda")], intn,
                           uint8_t(d.num("dir", 0x44)), d.num("lux", 300.0));
    });

REGISTRA_PARTE(Tmp006,
    Ayuda("El termometro de infrarrojos TMP006 de TI, por I2C: la tension de la "
          "termopila y la temperatura del chip, con su configuracion, su "
          "ritmo de conversion y la patilla DRDY.")
      .ejemplo("<componente tipo=\"Tmp006\" id=\"U4\" dir=\"0x40\">\n"
               "  <pin nombre=\"scl\" nodo=\"P6.5\"/>\n"
               "  <pin nombre=\"sda\" nodo=\"P6.4\"/>\n"
               "  <pin nombre=\"drdy\" nodo=\"P3.6\"/>\n"
               "</componente>")
      .pin("scl", "obligatorio", "El reloj del bus.")
      .pin("sda", "obligatorio", "Los datos del bus.")
      .pin("drdy", "opcional", "Dato listo, activa baja, de drenador abierto.")
      .atr("dir", "0x40", "Direccion de 7 bits.")
      .atr("t_chip", "25", "La temperatura del chip, en C; tiene mando.")
      .atr("t_objeto", "25", "La del objeto que mira, en C; tiene mando."),
    [](const Instancia& d, NodeMap& n, Netlist&) -> ExtPartBase* {
        analog_net_if* dr = d.nodo_de("drdy").empty() ? nullptr : &n[d.nodo_de("drdy")];
        return new Tmp006(d.id.c_str(), n[d.nodo_de("scl")], n[d.nodo_de("sda")], dr,
                          uint8_t(d.num("dir", 0x40)), d.num("t_chip", 25.0),
                          d.num("t_objeto", 25.0));
    });

REGISTRA_PARTE(I2cExtMaster,
    Ayuda("Otro microcontrolador en la misma placa, hablando como MAESTRO del "
          "bus. Sirve para dos cosas que sin el no se pueden probar: el MCU "
          "como ESCLAVO, y la PERDIDA DE ARBITRAJE cuando los dos arrancan a "
          "la vez.")
      .ejemplo("<componente tipo=\"I2cExtMaster\" id=\"M2\" f_scl=\"100e3\">\n"
               "  <pin nombre=\"scl\" nodo=\"PB6\"/>\n"
               "  <pin nombre=\"sda\" nodo=\"PB7\"/>\n"
               "</componente>")
      .pin("scl", "obligatorio", "El reloj, que pone el maestro.")
      .pin("sda", "obligatorio", "Los datos, bidireccional.")
      .atr("f_scl", "100000",
           "Frecuencia de reloj del bus, en Hz. Respeta el estiramiento del "
           "esclavo.")
      .cpp("request_write y request_read piden las transacciones."),
    [](const Instancia& d, NodeMap& n, Netlist&) -> ExtPartBase* {
        return new I2cExtMaster(d.id.c_str(), n[d.nodo_de("scl")],
                                n[d.nodo_de("sda")], d.num("f_scl", 100e3));
    });

REGISTRA_PARTE(SwoReceiver,
    Ayuda("Analizador de traza colgado del pin SWO. SOLO ESCUCHA, NUNCA "
          "CONDUCE. En modo NRZ el pin es una linea serie asincrona "
          "corriente, asi que esto es un receptor de UART con el "
          "desempaquetado del protocolo ITM encima.")
      .ejemplo("<componente tipo=\"SwoReceiver\" id=\"TRAZA\" bitrate=\"2000000\">\n"
               "  <pin nombre=\"swo\" nodo=\"PB3\"/>\n"
               "</componente>")
      .pin("swo", "obligatorio", "Normalmente PB3.")
      .atr("bitrate", "1000000",
           "Velocidad en bits por segundo. TIENE QUE COINCIDIR CON LA QUE "
           "PROGRAME EL TPIU o la trama se desincroniza.")
      .nota("Capturar el SWO es una de las cosas que el simulador deja hacer y "
            "la STM32F4-Discovery real no: en esa tarjeta PB3 no va al "
            "ST-LINK, sale a los conectores de expansion.")
      .cpp("bytes(), mensajes() y texto(puerto) -que es el printf del ITM-."),
    [](const Instancia& d, NodeMap& n, Netlist&) -> ExtPartBase* {
        return new SwoReceiver(d.id.c_str(), n[d.nodo_de("swo")],
                               d.num("bitrate", 1e6));
    });

// ---------------------------------------------------------------------------
// El puente UART (P-14). La validación de sus atributos va aparte de la
// factoría porque el creador no puede decir por qué falla -solo devolver
// nullptr- y `sim` tiene que poder decirlo ANTES de construir nada, con el
// resto de errores de declaración. `sim_main.cpp` la llama en su paso 5 bis.
// ---------------------------------------------------------------------------
inline std::vector<std::string> valida_puente_serie(const Instancia& i) {
    std::vector<std::string> e;
    const std::string pre = i.id + ": ";
    const auto h = i.params.find("host");
    const serie::Destino d = h == i.params.end() ? serie::por_omision()
                                                 : serie::parsea(h->second);
    if (!d.valido) e.push_back(pre + "host=" + d.error);
    const bool rx = !i.nodo_de("rx").empty(), tx = !i.nodo_de("tx").empty();
    if (!rx && !tx) e.push_back(pre + "le falta rx y tx: hace falta al menos uno");
    double b; bool bh;
    const std::string eb = serie::parsea_baudios(i.txt("baudios", "115200"), b, bh);
    if (!eb.empty()) e.push_back(pre + "baudios=" + eb);
    FormatoUart f;
    const std::string ef = parsea_formato(i.txt("formato", "8N1"), f);
    if (!ef.empty()) e.push_back(pre + "formato=" + ef);
    const std::string fl = i.txt("flujo", "no");
    if (fl != "no" && fl != "rtscts")
        e.push_back(pre + "flujo=\"" + fl + "\": es \"no\" o \"rtscts\"");
    else if (fl == "rtscts" && i.nodo_de("cts").empty())
        e.push_back(pre + "flujo=\"rtscts\" necesita el terminal cts, que es "
                    "por donde se lee el RTS del MCU");
    std::string g;
    const std::string eg = serie::desescapa(i.txt("guion", ""), g);
    if (!eg.empty()) e.push_back(pre + "guion=" + eg);
    else if (!g.empty() && !tx)
        e.push_back(pre + "un guion sin terminal tx no llega a ningun sitio");
    else if (!g.empty() && d.valido && d.modo != serie::Modo::memoria)
        e.push_back(pre + "guion= solo tiene sentido con host=\"memoria\": con "
                    "un terminal al otro lado, teclea el terminal");
    return e;
}

REGISTRA_PARTE(PuenteSerie,
    Ayuda("Un puente UART de placa, como el puerto COM virtual del ST-LINK de "
          "una Nucleo: lee el TX de una USART por los pines, gobierna su RX y "
          "lleva los bytes a otro sitio. Si los baudios o el formato no "
          "coinciden con los del firmware, la USART ve BASURA y levanta sus "
          "errores, como en la placa.")
      .ejemplo("<componente tipo=\"PuenteSerie\" id=\"VCP\" host=\"memoria\"\n"
               "            baudios=\"115200\" formato=\"8N1\" muestra=\"si\">\n"
               "  <pin nombre=\"rx\" nodo=\"PA2\"/>   <!-- USART2_TX -->\n"
               "  <pin nombre=\"tx\" nodo=\"PA3\"/>   <!-- USART2_RX -->\n"
               "</componente>")
      .pin("rx", "opcional",
           "Lee el TX del MCU. Solo escucha. Hace falta rx, tx o los dos.")
      .pin("tx", "opcional", "Gobierna el RX del MCU, con 50 ohmios.")
      .pin("cts", "opcional",
           "Lee el RTS del MCU: con flujo=\"rtscts\", alto = no le mandes.")
      .pin("rts", "opcional",
           "Gobierna el CTS del MCU: bajo = puede mandar.")
      .pin("dtr", "opcional",
           "Alta en reposo; baja si el anfitrion activa DTR (RFC 2217).")
      .pin("vccio", "opcional",
           "La alimentacion de sus patillas, como el VCCIO de un FT232R: si "
           "esta, el nivel alto de tx, rts y dtr y el umbral de rx y cts son "
           "los de este nodo, y lo siguen si cambia; y rx y cts llevan el "
           "pull-up de 200 kohm a VCCIO del chip. Sin ella, 3,3 V y sin "
           "pull-ups.")
      .atr("host", "rfc2217:3355",
           "A donde van los bytes: memoria, tcp:PUERTO (en crudo) o "
           "rfc2217:PUERTO (Telnet con la opcion 44: el terminal puede cambiar "
           "baudios, formato, DTR, RTS y mandar breaks), escuchando siempre en "
           "esta maquina. O conectandose a un servidor que ya escucha: "
           "tcp-cliente:HOST:PUERTO y rfc2217-cliente:HOST:PUERTO (este "
           "configura el puerto remoto con los baudios y el formato del "
           "puente); reintenta cada segundo. Se cambia sin tocar el XML con "
           "--serie ID=DESTINO.")
      .atr("baudios", "115200",
           "Un numero, o host para que los fije el terminal por RFC 2217 (y con "
           "ellos el formato y el control de flujo). Con un numero, lo que pida "
           "el terminal se le contesta con lo que hay, y se avisa una vez.")
      .atr("formato", "8N1",
           "Bits (5..9, sin la paridad), paridad N/E/O/M/S y parada 1, 1.5 o 2.")
      .atr("flujo", "no", "no, o rtscts: no manda mientras el RTS del MCU este alto.")
      .atr("muestra", "si", "Imprime linea a linea lo que manda el MCU.")
      .atr("guion", "nada",
           "Lo que se teclea al arrancar, con \\r \\n \\t \\0 \\\\ y \\xNN. Solo "
           "con host=memoria.")
      .atr("guion_ms", "10", "Cuando se teclea, en ms simulados.")
      .atr("reinicio", "no",
           "esp: los cambios de DTR y RTS que llegan por RFC 2217 no se aplican uno a uno: "
           "el puente reconoce el principio del reinicio de esptool y lo hace el, con sus "
           "tiempos en tiempo simulado, como el servidor esp_rfc2217_server de Espressif. "
           "Para las placas de los ESP, con su AutoResetEsp. DTR y RTS salen inactivos (altos).")
      .nota("Una trama con error de trama o de paridad SE ENTREGA igual: es la "
            "basura que tiene que verse cuando los baudios no cuadran. Un break "
            "no es un byte: se cuenta y no se entrega.")
      .nota("El puerto serie del ordenador NO lo abre mcu-sim: lo pone una "
            "herramienta externa conectada por TCP (socat en Linux y macOS; "
            "com0com + hub4com o HW VSP3 en Windows). Para solo mirar basta un "
            "terminal que hable TCP: PuTTY en modo Raw, CoolTerm, nc. Vease "
            "doc/analisis_puente_serie.md, 7.")
      .nota("Con rfc2217, los errores de trama y de paridad y los breaks que "
            "manda el MCU llegan al terminal como NOTIFY-LINESTATE si los pide "
            "con su mascara, y el RTS del MCU (terminal cts) como el CTS del "
            "terminal, en NOTIFY-MODEMSTATE. DSR y DCD siempre estan activas.")
      .nota("Con host=tcp o rfc2217 la simulacion no termina sola, como con --gdb: se sale "
            "con Ctrl-C. Usese con --tiempo-real, o el terminal vera el ritmo "
            "de la simulacion y no el de la placa.")
      .cpp("envia(texto), recibido(), set_baudios(), set_formato(), "
           "envia_break(), set_break(), set_rts(), set_dtr(), rfc2217() y los "
           "contadores."),
    [](const Instancia& d, NodeMap& n, Netlist&) -> ExtPartBase* {
        // `sim` ya ha pasado valida_puente_serie(): aqui no se vuelve a
        // explicar nada, solo se construye lo que se sabe construir.
        if (!valida_puente_serie(d).empty()) return nullptr;
        PuenteSerie::Config c;
        const auto h = d.params.find("host");
        c.destino = h == d.params.end() ? serie::por_omision() : serie::parsea(h->second);
        serie::parsea_baudios(d.txt("baudios", "115200"), c.baudios, c.baudios_host);
        parsea_formato(d.txt("formato", "8N1"), c.formato);
        c.flujo_rtscts = d.txt("flujo", "no") == "rtscts";
        c.muestra      = d.si("muestra", true);
        serie::desescapa(d.txt("guion", ""), c.guion);
        c.guion_ms     = d.num("guion_ms", 10.0);
        c.reinicio_esp = d.txt("reinicio", "no") == "esp";
        auto nodo = [&](const char* t) -> analog_net_if* {
            const std::string& s = d.nodo_de(t);
            return s.empty() ? nullptr : &n[s];
        };
        return new PuenteSerie(d.id.c_str(), nodo("rx"), nodo("tx"), nodo("cts"),
                               nodo("rts"), nodo("dtr"), c, nodo("vccio"));
    });

REGISTRA_PARTE(SdCard,
    Ayuda("Una tarjeta SD v2.0 A NIVEL DE PIN: habla el protocolo de verdad, "
          "bit a bit, con su CRC7 en los comandos y su CRC16 por cada linea de "
          "datos. No entiende de registros del MCU; solo ve CK, CMD y D0-D3. "
          "Implementa el arranque completo: CMD0, CMD8, CMD55, ACMD41, CMD2, "
          "CMD3, CMD9, CMD7, CMD16, ACMD6 -que es lo que pone el bus a cuatro "
          "hilos-, CMD17 y CMD24.")
      .ejemplo("<componente tipo=\"SdCard\" id=\"SD1\">\n"
               "  <pin nombre=\"ck\"   nodo=\"PC12\"/>\n"
               "  <pin nombre=\"cmd\"  nodo=\"PD2\"/>\n"
               "  <pin nombre=\"dat0\" nodo=\"PC8\"/>\n"
               "</componente>")
      .pin("ck", "obligatorio", "El reloj, que pone el host. Pasivo.")
      .pin("cmd", "obligatorio",
           "Bidireccional. Lleva el pull-up de 47 kohm del zocalo.")
      .pin("dat0", "recomendado",
           "Con solo dat0 la tarjeta funciona en modo de un hilo.")
      .pin("dat1, dat2, dat3", "opcionales",
           "Hacen falta para el bus de cuatro hilos. Cada uno con su pull-up "
           "de 47 kohm.")
      .atr("contenido", "ninguno",
           "Un fichero Intel HEX con sus 2 KB, desde 0: se carga al arrancar y se "
           "guarda al acabar, tambien con Ctrl-C. Si aun no existe, la pieza "
           "arranca como siempre y el fichero se crea. En un <sistema>, "
           "<memoria ref=\"placa/id\" contenido=\"...\"/> manda sobre el de la "
           "placa, y --contenido ID=FICHERO sobre los dos")
      .nota("conectada=\"no\" es el zocalo vacio, y "
            "SE VAN CON ELLA LOS PULL-UPS, que es precisamente lo que "
            "distingue un zocalo vacio de uno ocupado.")
      .cpp("peek/poke, commands(), bus_width(), y tres averias a proposito "
           "-break_resp_crc, break_data_crc y set_mute- para comprobar que el "
           "host levanta CCRCFAIL, DCRCFAIL y CTIMEOUT de verdad."),
    [](const Instancia& d, NodeMap& n, Netlist&) -> ExtPartBase* {
        auto opt = [&](const char* t) -> analog_net_if* {
            const std::string& s = d.nodo_de(t);
            return s.empty() ? nullptr : &n[s];
        };
        return new SdCard(d.id.c_str(), n[d.nodo_de("ck")], n[d.nodo_de("cmd")],
                          opt("dat0"), opt("dat1"), opt("dat2"), opt("dat3"));
    });

REGISTRA_PARTE(Ws2812,
    Ayuda("Una tira de LED WS2812 (NeoPixel) en cadena: cada LED toma 24 bits GRB del hilo DIN "
          "(alto 0,8 us un 1, 0,4 us un 0) y 50 us en bajo los enciende. La que lleva en GPIO8 la "
          "DevKitM-1 del ESP32-C3; se maneja con el RMT (led_strip).")
      .pin("din", "obligatorio", "La entrada de datos (DIN) del primer LED.")
      .atr("n", "1", "cuantos LED")
      .nota("Observables: colorN (0xRRGGBB) y luzN (de 0 a 1)."),
    [](const Instancia& d, NodeMap& n, Netlist&) -> ExtPartBase* {
        return new Ws2812(d.id.c_str(), n[d.nodo_de("din")], unsigned(d.num("n", 1)));
    });

REGISTRA_PARTE(LcdFh1138p,
    Ayuda("El vidrio LCD FH-1138P de la MSP-EXP430FR4133: 4-mux, seis caracteres de 14 "
          "segmentos y simbolos. Mira las TENSIONES de sus 38 patillas (las ondas del LCD_E): "
          "en la fase de cada COM, un segmento esta encendido si su patilla va al extremo "
          "contrario. Las patillas 21-24 son COM3-COM0; 25-31 no van a nada [SLAU595B tabla 3].")
      .pin("1 .. 38", "los que se usen", "Las patillas del vidrio, por su numero.")
      .atr("muestra", "no", "si: escribe el texto cada vez que cambia")
      .nota("Observables: car1..car6 (el codigo ASCII de cada caracter) y tramas. "
            "La S y el 5 son el mismo glifo (hal_LCD.c): el vidrio lo lee como 5."),
    [](const Instancia& d, NodeMap& n, Netlist&) -> ExtPartBase* {
        std::vector<analog_net_if*> p(LcdFh1138p::NP, nullptr);
        for (unsigned k = 0; k < LcdFh1138p::NP; ++k) {
            const std::string& s = d.nodo_de(std::to_string(k + 1));
            if (!s.empty()) p[k] = &n[s];
        }
        return new LcdFh1138p(d.id.c_str(), p, d.si("muestra", false));
    });

REGISTRA_PARTE(Fotodiodo,
    Ayuda("Un fotodiodo a tension cero o en inversa: con luz, una corriente que entra por el "
          "catodo y sale por el anodo, proporcional a la luz (na_por_lux). El D1 (SFH 2701) "
          "de la MSP-EXP430FR2311, en la transimpedancia del SAC0 con R3 [SLAU664B].")
      .ejemplo("<componente tipo=\"Fotodiodo\" id=\"D1\" na_por_lux=\"5\" luz=\"100\">\n"
               "  <pin nombre=\"anodo\" nodo=\"DVSS\"/> <pin nombre=\"catodo\" nodo=\"OPAMP_MENOS\"/>\n"
               "</componente>")
      .pin("anodo, catodo", "obligatorios", "Sus dos patas.")
      .atr("na_por_lux", "5", "La sensibilidad, en nA por lux [de modelo].")
      .atr("luz", "0", "La luz con la que empieza, en lux.")
      .nota("Mando: luz (lux). Observables: luz y corriente (uA). Sin corriente oscura ni capacidad."),
    [](const Instancia& d, NodeMap& n, Netlist&) -> ExtPartBase* {
        if (d.nodo_de("anodo").empty() || d.nodo_de("catodo").empty()) {
            SC_REPORT_ERROR("netlist", ("Fotodiodo '" + d.id + "': le faltan anodo y catodo").c_str());
            return nullptr;
        }
        return new Fotodiodo(d.id.c_str(), n[d.nodo_de("anodo")], n[d.nodo_de("catodo")],
                             d.num("na_por_lux", 5.0), d.num("luz", 0.0));
    });

REGISTRA_PARTE(Tmp235,
    Ayuda("El sensor de temperatura analogico TMP235: con VDD, VOUT = 500 mV + 10 mV/C "
          "por la temperatura, de -40 a 150 C. El U1 de la LP-MSP430FR2476, en A1 (P1.1), "
          "con VDD tras J9 [SLAU802].")
      .ejemplo("<componente tipo=\"Tmp235\" id=\"U1\" temperatura=\"25\">\n"
               "  <pin nombre=\"vdd\" nodo=\"J9.2\"/> <pin nombre=\"vout\" nodo=\"P1.1\"/>\n"
               "</componente>")
      .pin("vdd, vout", "obligatorios", "La alimentacion y la salida.")
      .atr("temperatura", "25", "La temperatura con la que empieza, en C.")
      .nota("Mando: temperatura (C). Observables: temperatura y vout (V). Sin VDD, la salida suelta."),
    [](const Instancia& d, NodeMap& n, Netlist&) -> ExtPartBase* {
        if (d.nodo_de("vdd").empty() || d.nodo_de("vout").empty()) {
            SC_REPORT_ERROR("netlist", ("Tmp235 '" + d.id + "': le faltan vdd y vout").c_str());
            return nullptr;
        }
        return new Tmp235(d.id.c_str(), n[d.nodo_de("vdd")], n[d.nodo_de("vout")], d.num("temperatura", 25.0));
    });

REGISTRA_PARTE(AutoResetEsp,
    Ayuda("El reinicio automatico de las placas de Espressif: dos NPN cruzados "
          "entre el DTR y el RTS del puente USB-UART, y el RC del pin de "
          "habilitacion. RTS sola activa (baja) pone EN a masa; DTR sola, IO0. "
          "EN sube por el RC (tau = r c), asi que IO0 sigue abajo cuando el "
          "chip guarda los pines de arranque: es como esptool (y idf.py, "
          "PlatformIO, Arduino) lo pone en descarga sin tocar ningun boton.")
      .ejemplo("<componente tipo=\"AutoResetEsp\" id=\"Q1\">\n"
               "  <pin nombre=\"dtr\" nodo=\"DTR\"/>\n"
               "  <pin nombre=\"rts\" nodo=\"RTS\"/>\n"
               "  <pin nombre=\"en\"  nodo=\"CHIP_PU\"/>\n"
               "  <pin nombre=\"io0\" nodo=\"GPIO9\"/>\n"
               "</componente>")
      .pin("dtr", "obligatorio", "El DTR del puente (PuenteSerie, terminal dtr): alto en reposo.")
      .pin("rts", "obligatorio", "El RTS del puente (PuenteSerie, terminal rts): alto en reposo.")
      .pin("en", "obligatorio", "CHIP_PU (EN). La pieza lleva su pull-up y su condensador.")
      .pin("io0", "obligatorio", "El pin de arranque: GPIO9 en el ESP32-C3 y el C6, GPIO0 en el ESP32.")
      .atr("r", "10000", "El pull-up de EN, en ohmios.")
      .atr("c", "1e-6", "El condensador de EN, en faradios.")
      .atr("vdd", "3.3", "La alimentacion a la que sube EN.")
      .nota("No hace falta un Rpull en CHIP_PU: va dentro. Un pulsador de RESET a masa en el "
            "mismo nodo descarga el condensador, como en la placa.")
      .nota("Con RFC 2217, el terminal mueve DTR y RTS de uno en uno y al ritmo del reloj de "
            "pared: el PuenteSerie lleva reinicio=\"esp\" para que el reinicio salga con sus "
            "tiempos en tiempo simulado."),
    [](const Instancia& d, NodeMap& n, Netlist&) -> ExtPartBase* {
        return new AutoResetEsp(d.id.c_str(), n[d.nodo_de("dtr")], n[d.nodo_de("rts")],
                                n[d.nodo_de("en")], n[d.nodo_de("io0")], d.num("r", 10e3),
                                d.num("c", 1e-6), d.num("vdd", 3.3));
    });

REGISTRA_PARTE(SpiFlash,
    Ayuda("Una Flash SPI NOR (W25Q, GD25Q): la memoria de programa de un "
          "ESP32 cuando no va dentro del encapsulado. Se modela por "
          "transacciones, no por bits: el controlador del chip (el SPI0/SPI1 "
          "del ESP32-C3) la encuentra por el nodo de su CS y le da cada orden "
          "entera; lo que tarda, lo cuenta el controlador con su reloj y sus "
          "lineas. Programar y borrar tardan lo tipico de la hoja de datos, "
          "con WIP a 1 mientras tanto.")
      .ejemplo("<componente tipo=\"SpiFlash\" id=\"U2\" modelo=\"W25Q32\" contenido=\"flash.bin\">\n"
               "  <pin nombre=\"cs\"  nodo=\"SPICS0\"/>\n"
               "  <pin nombre=\"clk\" nodo=\"SPICLK\"/>\n"
               "  <pin nombre=\"di\"  nodo=\"SPID\"/>\n"
               "  <pin nombre=\"do\"  nodo=\"SPIQ\"/>\n"
               "  <pin nombre=\"wp\"  nodo=\"SPIWP\"/>\n"
               "  <pin nombre=\"hold\" nodo=\"SPIHD\"/>\n"
               "</componente>")
      .pin("cs", "obligatorio", "El CS: por su nodo la encuentra el chip (en el C3, SPICS0, GPIO14).")
      .pin("clk, di, do, wp, hold", "opcionales",
           "Para el esquema: los datos no pasan por los nodos.")
      .atr("modelo", "W25Q32", "W25Q16, W25Q32, W25Q64, W25Q128, GD25Q16, GD25Q32 o GD25Q64: el "
           "JEDEC ID, la capacidad y los tiempos de programar y borrar.")
      .atr("contenido", "ninguno",
           "Un fichero con la imagen de la Flash desde 0: se carga al arrancar y se guarda al "
           "acabar. Sin el, la Flash sale borrada (0xFF).")
      .nota("No protege por BP/CMP/SRP (se guarda en el estado y no protege), ni tiene "
            "registros OTP ni modo continuo."),
    [](const Instancia& d, NodeMap& n, Netlist&) -> ExtPartBase* {
        auto opt = [&](const char* t) -> analog_net_if* {
            const std::string& s = d.nodo_de(t);
            return s.empty() ? nullptr : &n[s];
        };
        const std::string mod = d.txt("modelo", "W25Q32");
        const ModeloFlashSpi* m = busca_modelo_flash(mod);
        if (!m) {
            SC_REPORT_ERROR("netlist", (d.id + ": modelo=\"" + mod + "\": se admiten " + modelos_flash_spi()).c_str());
            return nullptr;
        }
        return new SpiFlash(d.id.c_str(), *m, n[d.nodo_de("cs")], opt("clk"), opt("di"), opt("do"),
                            opt("wp"), opt("hold"));
    });

REGISTRA_PARTE(SdSpi,
    Ayuda("Una tarjeta microSD (SDHC) en modo SPI, a nivel de pin: CS, SCK, "
          "MOSI y MISO, modo 0, el bit alto primero. Contesta CMD0, CMD8, "
          "CMD9, CMD10, CMD12, CMD13, CMD16, CMD17, CMD24, CMD55, ACMD41 y "
          "CMD58 como una tarjeta de verdad (direcciones de bloque, CCS = 1). "
          "La de la MSP-EXP430FR5994, en la UCB0.")
      .ejemplo("<componente tipo=\"SdSpi\" id=\"SD\" mb=\"1024\">\n"
               "  <pin nombre=\"cs\"   nodo=\"P4.0\"/>\n"
               "  <pin nombre=\"sck\"  nodo=\"P2.2\"/>\n"
               "  <pin nombre=\"mosi\" nodo=\"P1.6\"/>\n"
               "  <pin nombre=\"miso\" nodo=\"P1.7\"/>\n"
               "</componente>")
      .pin("cs, sck, mosi, miso", "obligatorios", "El bus SPI; MISO en alta impedancia sin CS.")
      .atr("mb", "1024", "La capacidad en MB (bloques de 512 B).")
      .atr("imagen", "ninguna", "Un fichero con la imagen de la tarjeta desde el bloque 0 (FAT, por ejemplo)."),
    [](const Instancia& d, NodeMap& n, Netlist&) -> ExtPartBase* {
        return new SdSpi(d.id.c_str(), n[d.nodo_de("cs")], n[d.nodo_de("sck")], n[d.nodo_de("mosi")], n[d.nodo_de("miso")],
                         uint32_t(d.num("mb", 1024)), d.txt("imagen", ""));
    });

REGISTRA_PARTE(CameraSensor,
    Ayuda("Un sensor CMOS de los de una placa con OV7670 o MT9V034. Genera "
          "PIXCLK, conduce los datos EN EL FLANCO CONTRARIO AL QUE MUESTREA EL "
          "DCMI -asi se cumple el tiempo de establecimiento- y marca los "
          "bordes con VSYNC y HSYNC, o sin ellos, metiendo los codigos de "
          "sincronismo en el propio flujo (BT.656). Su rasgo esencial: NO SE "
          "PUEDE PARAR. Si el DCMI no vacia su FIFO a tiempo, los datos se "
          "pierden; un modelo de sensor que esperase seria un modelo inutil.")
      .ejemplo("<componente tipo=\"CameraSensor\" id=\"CAM\">\n"
               "  <pin nombre=\"pixclk\" nodo=\"PA6\"/>\n"
               "  <pin nombre=\"hsync\"  nodo=\"PA4\"/>\n"
               "  <pin nombre=\"vsync\"  nodo=\"PB7\"/>\n"
               "  <pin nombre=\"d0\"     nodo=\"PC6\"/>  <!-- d1, d2, ... -->\n"
               "</componente>")
      .pin("pixclk", "obligatorio", "El reloj de pixel, que pone el sensor.")
      .pin("hsync, vsync", "obligatorios", "Los sincronismos.")
      .pin("d0 ... dN", "al menos uno",
           "Los hilos de datos, bus indexado sin huecos. LOS QUE EL "
           "ENCAPSULADO NO SACA SENCILLAMENTE NO SE DECLARAN, y el DCMI leera "
           "lo que haya en unas entradas que nadie gobierna, que es justo lo "
           "que pasa en la placa.")
      .nota("Sin atributos en el XML. Por omision: 16x8 pixeles de 8 bits a "
            "6 MHz.")
      .cpp("set_formato, set_pixclk, las polaridades, el blanking, el "
           "sincronismo embebido y el patron; los cuadros se piden con "
           "emitir(n)."),
    [](const Instancia& d, NodeMap& n, Netlist&) -> ExtPartBase* {
        return new CameraSensor(d.id.c_str(), n[d.nodo_de("pixclk")],
                                n[d.nodo_de("hsync")], n[d.nodo_de("vsync")],
                                nets_bus(d, n, "d"));
    });

REGISTRA_PARTE(ExtSram,
    Ayuda("SRAM asincrona de 64 KB en el bus externo (FSMC). No tiene reloj y "
          "no negocia nada: obedece. Comparte los hilos de datos y varias "
          "senales de control con la ExtNand, y EN ESTE ENCAPSULADO COMPARTE "
          "TAMBIEN EL CHIP SELECT (PD7 es NE1 y NCE2 a la vez), asi que no "
          "pueden estar puestas las dos: una de ellas ira con "
          "conectada=\"no\".")
      .ejemplo("<componente tipo=\"ExtSram\" id=\"U7\">\n"
               "  <pin nombre=\"d0\"  nodo=\"PD14\"/>  <!-- d1 ... d15 -->\n"
               "  <pin nombre=\"ne\"  nodo=\"PD7\"/>\n"
               "  <pin nombre=\"noe\" nodo=\"PD4\"/>\n"
               "  <pin nombre=\"nwe\" nodo=\"PD5\"/>\n"
               "  <pin nombre=\"nl\"  nodo=\"PB7\"/>\n"
               "</componente>")
      .pin("d0 ... d15", "obligatorios",
           "Los hilos de datos. Bidireccionales: la memoria conduce al leer y "
           "escucha al escribir.")
      .pin("a16 ... a23", "opcionales",
           "Las direcciones altas que el encapsulado saca. EMPIEZAN EN 16 A "
           "PROPOSITO: sin A0-A15 este chip solo puede usar el bus "
           "multiplexado, y la parte baja de la direccion la engancha de los "
           "propios hilos de datos con NL.")
      .pin("ne", "obligatorio", "Chip select, activo a cero. Pasivo.")
      .pin("noe", "obligatorio", "Output enable. Pasivo.")
      .pin("nwe", "obligatorio", "Write enable; GUARDA EN SU FLANCO DE SUBIDA.")
      .pin("nl", "obligatorio",
           "Address latch; engancha la direccion baja en su flanco de subida.")
      .pin("nbl0, nbl1", "opcionales", "Byte lanes: cual de los dos bytes se escribe.")
      .pin("nwait", "opcional",
           "Si se conecta, la memoria puede pedir tiempo. Es lo unico del bus "
           "externo que no decide el controlador.")
      .nota("Sin atributos en el XML. Por omision, 16 bits y multiplexado.")
      .cpp("set_ancho() y set_mux() ajustan el bus; lee/escribe ven el "
           "contenido."),
    [](const Instancia& d, NodeMap& n, Netlist&) -> ExtPartBase* {
        auto opt = [&](const char* t) -> analog_net_if* {
            const std::string& s = d.nodo_de(t);
            return s.empty() ? nullptr : &n[s];
        };
        // Las direcciones empiezan en A16: es lo unico que este encapsulado
        // saca, y por eso el bus multiplexado no es opcional aqui.
        std::vector<analog_net_if*> a;
        char t[8];
        for (unsigned k = 16; ; ++k) {
            std::snprintf(t, sizeof t, "a%u", k);
            if (d.nodo_de(t).empty()) break;
            a.push_back(&n[d.nodo_de(t)]);
        }
        return new ExtSram(d.id.c_str(), nets_bus(d, n, "d"), a,
                           n[d.nodo_de("ne")], n[d.nodo_de("noe")],
                           n[d.nodo_de("nwe")], n[d.nodo_de("nl")],
                           opt("nbl0"), opt("nbl1"), opt("nwait"));
    });

REGISTRA_PARTE(ExtNand,
    Ayuda("NAND flash de 16 paginas de 512 bytes en el bus externo (FSMC). Una "
          "NAND NO TIENE BUS DE DIRECCIONES: tiene ocho hilos por los que van "
          "mandatos, direcciones y datos, y dos senales -CLE y ALE- que dicen "
          "cual de las tres cosas viaja en cada ciclo. El FSMC saca CLE y ALE "
          "por A16 y A17, de modo que ESCRIBIR EN UNA DIRECCION U OTRA DEL "
          "BANCO es lo que elige el tipo de ciclo. Entiende leer "
          "identificacion (0x90), leer pagina (0x00...0x30), programar "
          "(0x80...0x10) y leer estado (0x70).")
      .ejemplo("<componente tipo=\"ExtNand\" id=\"U8\" conectada=\"no\">\n"
               "  <pin nombre=\"d0\"  nodo=\"PD14\"/>  <!-- d1 ... d7 -->\n"
               "  <pin nombre=\"cle\" nodo=\"PD11\"/>\n"
               "  <pin nombre=\"ale\" nodo=\"PD12\"/>\n"
               "  <pin nombre=\"nce\" nodo=\"PD7\"/>\n"
               "</componente>")
      .pin("d0 ... d7", "obligatorios", "Los ocho hilos, compartidos con la SRAM.")
      .pin("cle", "obligatorio", "Command latch enable (A16). Pasivo.")
      .pin("ale", "obligatorio", "Address latch enable (A17). Pasivo.")
      .pin("nce", "obligatorio", "Chip enable. Pasivo.")
      .pin("noe, nwe", "obligatorios", "Output y write enable. Pasivos.")
      .pin("rb", "opcional", "Ready/Busy. Si se conecta, la NAND lo gobierna.")
      .atr("contenido", "ninguno",
           "Un fichero Intel HEX con sus 8 KB, pagina a pagina, desde 0: se carga al arrancar y se "
           "guarda al acabar, tambien con Ctrl-C. Si aun no existe, la pieza "
           "arranca como siempre y el fichero se crea. En un <sistema>, "
           "<memoria ref=\"placa/id\" contenido=\"...\"/> manda sobre el de la "
           "placa, y --contenido ID=FICHERO sobre los dos")
      .nota("Comparte el chip select con la ExtSram "
            "en este encapsulado, asi que las dos no pueden estar puestas a la "
            "vez."),
    [](const Instancia& d, NodeMap& n, Netlist&) -> ExtPartBase* {
        const std::string& rb = d.nodo_de("rb");
        return new ExtNand(d.id.c_str(), nets_bus(d, n, "d"),
                           n[d.nodo_de("cle")], n[d.nodo_de("ale")],
                           n[d.nodo_de("nce")], n[d.nodo_de("noe")],
                           n[d.nodo_de("nwe")], rb.empty() ? nullptr : &n[rb]);
    });

REGISTRA_PARTE(UsbHostRig,
    Ayuda("Un PC al otro lado del cable USB: da los 5 V de VBUS, pone los dos "
          "15 kohm a masa -que es lo que convierte a este extremo en "
          "anfitrion- y hace el reset de bus con un SE0 largo. TODO LO "
          "ELECTRICO VA POR LOS NODOS con tensiones de verdad: la conexion, la "
          "velocidad y el reset salen del divisor resistivo, no de una "
          "variable booleana. Los paquetes, en cambio, cruzan como paquetes.")
      .ejemplo("<componente tipo=\"UsbHostRig\" id=\"PC\" conectada=\"no\">\n"
               "  <pin nombre=\"dm\"   nodo=\"PA11\"/>\n"
               "  <pin nombre=\"dp\"   nodo=\"PA12\"/>\n"
               "  <pin nombre=\"vbus\" nodo=\"PA9\"/>\n"
               "  <pin nombre=\"id\"   nodo=\"PA10\"/>\n"
               "</componente>")
      .pin("dm, dp", "obligatorios", "El par diferencial.")
      .pin("vbus", "obligatorio", "Los 5 V.")
      .pin("id", "obligatorio",
           "A masa = cable A = el que lo tiene enchufado es el anfitrion.")
      .nota("Sin atributos. conectada=\"no\" es EL CABLE DESENCHUFADO, y es lo "
            "razonable al arrancar.")
      .cpp("set_vbus, reset_bus, resume, setup/in/out, sofs -el latido de "
           "1 ms, sin el cual todo dispositivo se suspende- y "
           "conectar_dispositivo para engancharlo al OTG del MCU."),
    [](const Instancia& d, NodeMap& n, Netlist&) -> ExtPartBase* {
        return new UsbHostRig(d.id.c_str(), n[d.nodo_de("dm")], n[d.nodo_de("dp")],
                              n[d.nodo_de("vbus")], n[d.nodo_de("id")]);
    });

REGISTRA_PARTE(UsbDeviceRig,
    Ayuda("Un pendrive al otro lado del cable: pone su 1,5 kohm en D+ cuando "
          "lo enchufan y SE ENTERA DEL RESET PORQUE LO VE EN EL CABLE, no "
          "porque nadie se lo diga.")
      .ejemplo("<componente tipo=\"UsbDeviceRig\" id=\"PEN\" conectada=\"no\">\n"
               "  <pin nombre=\"dm\"   nodo=\"PB14\"/>\n"
               "  <pin nombre=\"dp\"   nodo=\"PB15\"/>\n"
               "  <pin nombre=\"vbus\" nodo=\"PB13\"/>\n"
               "</componente>")
      .pin("dm, dp", "obligatorios", "El par diferencial.")
      .pin("vbus", "obligatorio",
           "El interruptor de 5 V de la placa. NO LO DA EL MCU -el pin de VBUS "
           "es una entrada de sensado-, lo da un conmutador externo.")
      .nota("Sin atributos. El 1,5 kohm es LA DECLARACION DE EXISTENCIA, y en "
            "cual de los dos hilos se pone es lo que dice la velocidad: D+ "
            "para Full Speed, D- para Low Speed.")
      .cpp("enchufar, alimentacion_placa, direccion, resets y "
           "set_baja_velocidad."),
    [](const Instancia& d, NodeMap& n, Netlist&) -> ExtPartBase* {
        return new UsbDeviceRig(d.id.c_str(), n[d.nodo_de("dm")],
                                n[d.nodo_de("dp")], n[d.nodo_de("vbus")]);
    });

REGISTRA_PARTE(EthPhy,
    Ayuda("El integrado que va entre el MAC y el conector RJ45. Hace tres "
          "cosas que el MAC no puede hacer solo: PONE LOS RELOJES del camino "
          "de datos -el MAC no genera nada, los sigue-, habla MDIO bit a bit "
          "con los registros de la norma, y hace de buzon de tramas con su "
          "CRC-32. Dieciocho terminales para MII; de ellos, nueve son los de "
          "RMII.")
      .ejemplo("<componente tipo=\"EthPhy\" id=\"PHY\">\n"
               "  <pin nombre=\"mdc\"  nodo=\"PC1\"/>\n"
               "  <pin nombre=\"mdio\" nodo=\"PA2\"/>\n"
               "  <pin nombre=\"txd0\" nodo=\"PB12\"/>  <!-- ... -->\n"
               "</componente>")
      .pin("mdc", "obligatorio", "Reloj del MDIO, que pone el MAC. Pasivo.")
      .pin("mdio", "obligatorio",
           "Datos del MDIO, bidireccional. LLEVA EL PULL-UP DE 10 kohm DE LA "
           "PLACA, sin el cual preguntar a una direccion donde no hay nadie "
           "devolveria basura en vez de todo unos.")
      .pin("tx_clk", "obligatorio", "25 MHz en MII a 100 Mbit/s.")
      .pin("rx_clk", "obligatorio",
           "En RMII es el REF_CLK de 50 MHz que sirve para los dos sentidos.")
      .pin("tx_en", "obligatorio", "Lo gobierna el MAC. Pasivo.")
      .pin("txd0 ... txd3", "segun el modo",
           "Los gobierna el MAC. Pasivos. Dos en RMII, cuatro en MII.")
      .pin("rxd0 ... rxd3", "segun el modo", "Los gobierna el PHY.")
      .pin("rx_dv", "obligatorio", "RX_DV en MII, CRS_DV en RMII.")
      .pin("rx_er, crs, col", "obligatorios",
           "Solo MII, pero se declaran igual.")
      .nota("CUIDADO CON LOS PINES: en el LQFP100 estan los dieciocho, pero "
            "TODOS ESTAN COGIDOS. MII_CRS es PA0-WKUP, asi que con MII "
            "cableado el MCU pierde el pin de despertar desde Standby; "
            "MII_RXD0/1 son PC4/PC5 = ADC12_IN14/15, y MII_COL es PA3 = "
            "OTG_HS_ULPI_D0.")
      .nota("Sin atributos en el XML.")
      .cpp("set_rmii (modo), set_cien (velocidad), set_enlace (estado del "
           "enlace) y set_dir (direccion de MDIO, 0 por omision); enviar() "
           "inyecta tramas y recibidas() ve lo capturado."),
    [](const Instancia& d, NodeMap& n, Netlist&) -> ExtPartBase* {
        return new EthPhy(d.id.c_str(), n[d.nodo_de("mdc")], n[d.nodo_de("mdio")],
                          n[d.nodo_de("tx_clk")], n[d.nodo_de("rx_clk")],
                          n[d.nodo_de("tx_en")], nets_bus(d, n, "txd"),
                          nets_bus(d, n, "rxd"), n[d.nodo_de("rx_dv")],
                          n[d.nodo_de("rx_er")], n[d.nodo_de("crs")],
                          n[d.nodo_de("col")]);
    });

REGISTRA_PARTE(CanWire,
    Ayuda("El hilo de un bus CAN, con su terminador. UN BUS CAN NO ES UNA "
          "SENAL: ES UN CABLE EN Y. El estado dominante gana al recesivo "
          "porque un cero de 20 ohmios gana a un terminador de 1 kohm, y de "
          "ahi -no de un &&- salen el arbitraje y el asentimiento. Recesivo = "
          "alto. Un bus se monta con tres piezas y EL ORDEN IMPORTA: el hilo "
          "primero, porque los otros dos lo refieren.")
      .ejemplo("<nodo id=\"n_can\" externo=\"si\" bus=\"si\"/>\n"
               "<componente tipo=\"CanWire\" id=\"bus1\" r_term=\"120\">\n"
               "  <pin nombre=\"bus\" nodo=\"n_can\"/>\n"
               "</componente>")
      .pin("bus", "obligatorio",
           "El nodo del hilo. Casi siempre un nodo externo=\"si\" y "
           "bus=\"si\", porque no es un pin de ningun MCU y tiene varios "
           "conductores por definicion.")
      .atr("vdd", "3.3",
           "Nivel recesivo, y umbral: dominante es por debajo de vdd/2.")
      .atr("r_term", "1000",
           "El terminador, en ohmios. Un bus real lleva 120. conectada=\"no\" "
           "es desenchufar el cable, y DEJA EL HILO FLOTANDO."),
    [](const Instancia& d, NodeMap& n, Netlist&) -> ExtPartBase* {
        // El nodo lo ha creado ya el netlist: el hilo solo pone su terminador
        // encima. Esa es la diferencia con el constructor histórico, y es lo
        // que permite que otro componente se refiera al mismo nodo por nombre.
        return new CanWire(n[d.nodo_de("bus")], d.num("vdd", 3.3),
                           d.num("r_term", 1000.0), d.id.c_str());
    });

REGISTRA_PARTE(CanTransceiver,
    Ayuda("El chip que va al lado del microcontrolador: convierte los dos "
          "pines digitales en el estado del hilo y al reves. Necesita EL "
          "OBJETO del hilo -para leer si el bus esta dominante y a que "
          "tension-, no solo el punto electrico, y por eso ademas del terminal "
          "bus lleva una referencia.")
      .ejemplo("<componente tipo=\"CanTransceiver\" id=\"U2\">\n"
               "  <pin nombre=\"txd\" nodo=\"PD1\"/>\n"
               "  <pin nombre=\"rxd\" nodo=\"PD0\"/>\n"
               "  <pin nombre=\"bus\" nodo=\"n_can\"/>\n"
               "  <ref nombre=\"hilo\" componente=\"bus1\"/>\n"
               "</componente>")
      .pin("txd", "obligatorio",
           "El pin CAN_TX del MCU. LLEVA PULL-UP DE 10 kohm, como los chips "
           "reales: sin el, un TXD flotante -el MCU aun sin configurar- "
           "atascaria el bus entero en dominante.")
      .pin("rxd", "obligatorio",
           "El pin CAN_RX. El transceptor lo gobierna push-pull a 50 ohmios.")
      .pin("bus", "recomendado",
           "El nodo del hilo. La construccion no lo usa -para eso esta la "
           "referencia-, pero SIN EL EL NETLIST QUEDA INCOMPLETO y la "
           "comprobacion de ida y vuelta lo detecta.")
      .ref("hilo",
           "El id del CanWire. TIENE QUE ESTAR DECLARADO ANTES: los "
           "componentes se construyen en el orden del fichero, y una "
           "referencia hacia delante se rechaza al validar.", "CanWire")
      .atr("vdd", "3.3", "Tension de la logica del transceptor.")
      .nota("TIENE DOS INTERRUPTORES DISTINTOS, y conviene no confundirlos: "
            "conectada=\"no\" es no soldarlo a la placa; set_standby(false) "
            "desde C++ es el modo de bajo consumo, en el que deja de gobernar "
            "el hilo pero sigue escuchando."),
    [](const Instancia& d, NodeMap& n, Netlist& red) -> ExtPartBase* {
        CanWire* w = red.como<CanWire>(d.ref_de("hilo"));
        if (!w) {
            SC_REPORT_ERROR("netlist",
                (d.id + ": el hilo CAN '" + d.ref_de("hilo") +
                 "' no existe o todavia no se ha construido").c_str());
            return nullptr;
        }
        return new CanTransceiver(d.id.c_str(), n[d.nodo_de("txd")],
                                  n[d.nodo_de("rxd")], *w, d.num("vdd", 3.3));
    });

REGISTRA_PARTE(CanNode,
    Ayuda("Otro controlador colgado del mismo hilo, que habla el protocolo de "
          "verdad -relleno de bits, CRC15, asentimiento- con las mismas "
          "funciones que el periferico del MCU. NO TOCA NINGUN PIN DEL MCU: "
          "todos sus terminales son del nodo externo, que es algo que un "
          "netlist tiene que poder describir porque hay componentes de placa "
          "que el MCU ni ve. SIN EL NO SE PUEDE PROBAR CASI NADA: sin nadie "
          "que asienta, un bus CAN no entrega nada.")
      .ejemplo("<componente tipo=\"CanNode\" id=\"otro\" bitrate=\"500e3\">\n"
               "  <pin nombre=\"bus\" nodo=\"n_can\"/>\n"
               "  <ref nombre=\"hilo\" componente=\"bus1\"/>\n"
               "</componente>")
      .pin("bus", "obligatorio", "El nodo del hilo.")
      .ref("hilo", "El id del CanWire, declarado antes.", "CanWire")
      .atr("bitrate", "500000",
           "Velocidad en bits por segundo. TIENE QUE COINCIDIR CON LA DEL "
           "bxCAN o no habra mas que errores de bit.")
      .cpp("send(), received(), last(), y set_ack(false) para dejar de asentir "
           "y provocar el error de reconocimiento."),
    [](const Instancia& d, NodeMap&, Netlist& red) -> ExtPartBase* {
        CanWire* w = red.como<CanWire>(d.ref_de("hilo"));
        if (!w) {
            SC_REPORT_ERROR("netlist",
                (d.id + ": el hilo CAN '" + d.ref_de("hilo") +
                 "' no existe o todavia no se ha construido").c_str());
            return nullptr;
        }
        return new CanNode(d.id.c_str(), *w, d.num("bitrate", 500e3));
    });

REGISTRA_PARTE(AnalizadorCan,
    Ayuda("Un ANALIZADOR DE BUS CAN de banco: escucha el hilo SIN TOCARLO -no asiente ni "
          "transmite- y apunta cada marco con su instante, su identificador, sus bytes y lo "
          "que significa en CANopen (NMT, SYNC, EMCY, PDO, SDO, heartbeat). Cuenta los marcos, "
          "los errores, los que NADIE ASIENTE -un bus con un solo nodo, o con el otro "
          "apagado- y la CARGA del bus. Se cuelga de cualquier nodo del hilo, sin necesitar "
          "el objeto del CanWire.")
      .ejemplo("<componente tipo=\"AnalizadorCan\" id=\"A1\" bitrate=\"500e3\" traza=\"can.txt\">\n"
               "  <pin nombre=\"bus\" nodo=\"CAN\"/>\n"
               "</componente>")
      .pin("bus", "obligatorio", "El nodo del hilo.")
      .atr("bitrate", "500000", "La velocidad del bus, en bit/s: la de los demas.")
      .atr("traza", "nada", "El fichero donde apunta cada marco, una linea por marco.")
      .atr("ventana_ms", "100", "La ventana de la carga: los bits de sus marcos contra los que "
           "caben en ella.")
      .atr("umbral", "1.65", "Dominante, por debajo de estos voltios.")
      .nota("Deja ver `tramas`, `carga` (%, en la ultima ventana), `errores`, `sin_asentir` y "
            "`ultimo_id`. Al acabar, su resumen: cuantos marcos de cada tipo.")
      .cpp("tramas(), errores(), sin_asentir(), carga(), carga_maxima(), carga_media(), "
           "por_tipo(\"SYNC\"), tipos()."),
    [](const Instancia& d, NodeMap& n, Netlist&) -> ExtPartBase* {
        if (d.nodo_de("bus").empty()) {
            SC_REPORT_ERROR("netlist", ("AnalizadorCan '" + d.id + "': le falta <pin nombre=\"bus\">").c_str());
            return nullptr;
        }
        const double b = d.num("bitrate", 500e3);
        if (b < 10e3 || b > 1e6) {
            SC_REPORT_ERROR("netlist", ("AnalizadorCan '" + d.id + "': bitrate va de 10e3 a 1e6").c_str());
            return nullptr;
        }
        return new AnalizadorCan(d.id.c_str(), n[d.nodo_de("bus")], b, d.txt("traza", ""),
                                 d.num("ventana_ms", 100.0), d.num("umbral", 1.65));
    });


// ---------------------------------------------------------------------------
// LOS SENSORES DE LA STM32F3DISCOVERY (S4 del F303): la postura y los cuatro
// MEMS de ST (mems_st.h)
// ---------------------------------------------------------------------------
namespace detalle_mems {
inline bool ejes(const Instancia& d, const char* atr, mems::Ejes& e) {
    const std::string t = d.txt(atr, "x,y,z");
    const std::string err = mems::Ejes::lee(t, e);
    if (!err.empty()) { SC_REPORT_ERROR("netlist", (d.id + ": " + err).c_str()); return false; }
    return true;
}
inline Postura* postura(const Instancia& d, Netlist& red) {
    if (d.ref_de("postura").empty()) return nullptr;
    Postura* p = red.como<Postura>(d.ref_de("postura"));
    if (!p)
        SC_REPORT_ERROR("netlist", (d.id + ": la Postura '" + d.ref_de("postura") +
                                    "' no existe o todavia no se ha construido").c_str());
    return p;
}
inline analog_net_if* opc(const Instancia& d, NodeMap& n, const char* pin) {
    return d.nodo_de(pin).empty() ? nullptr : &n[d.nodo_de(pin)];
}
} // namespace detalle_mems

REGISTRA_PARTE(Postura,
    Ayuda("La orientacion de una placa: alabeo, cabeceo y rumbo, con un mando "
          "cada uno. Al moverlo, la placa GIRA hasta ahi a su velocidad, y de "
          "ese giro sale lo que ven los giroscopos; de la orientacion, lo que "
          "ven los acelerometros (1 g hacia arriba en reposo) y las brujulas "
          "(el campo de la Tierra con su inclinacion). La placa: x al este, y "
          "al norte, z hacia fuera de la cara de los componentes. No tiene "
          "patillas: los sensores la nombran con <ref nombre=\"postura\">.")
      .ejemplo("<componente tipo=\"Postura\" id=\"MOV\" velocidad=\"90\"/>")
      .sin_terminales("No va a ningun nodo: es un dato de la placa, no un circuito. "
                      "Los sensores la leen por <ref nombre=\"postura\" "
                      "componente=\"MOV\"/>, y la ventana la mueve con sus mandos.")
      .atr("alabeo", "0", "Grados: el borde este hacia abajo, positivo.")
      .atr("cabeceo", "0", "Grados: el borde norte hacia arriba, positivo (-90 a 90).")
      .atr("rumbo", "0", "Grados desde el norte magnetico, en el sentido de las agujas.")
      .atr("velocidad", "90", "A cuantos grados por segundo gira hasta donde dice un mando.")
      .atr("campo", "0.45", "La intensidad del campo de la Tierra, en gauss.")
      .atr("inclinacion", "55", "Su inclinacion, en grados hacia abajo (55 en Madrid).")
      .atr("temperatura", "25", "La de los sensores, en grados C.")
      .cpp("pon(alabeo, cabeceo, rumbo, ya), moviendose(), aceleracion(), giro(), campo()."),
    [](const Instancia& d, NodeMap&, Netlist&) -> ExtPartBase* {
        return new Postura(d.id.c_str(), d.num("alabeo", 0), d.num("cabeceo", 0),
                           d.num("rumbo", 0), d.num("velocidad", 90), d.num("campo", 0.45),
                           d.num("inclinacion", 55), d.num("temperatura", 25));
    });

#define MCU_SIM_AYUDA_GIRO(TIPO, CHIP, QUIEN)                                                  \
    Ayuda("El giroscopo " CHIP " de ST, por SPI de cuatro hilos (modos 0 y 3), "              \
          "con WHO_AM_I = " QUIEN ": sus registros de 0x0F a 0x38, las cuatro tasas, "        \
          "los tres fondos de escala, el paso alto, STATUS, BDU y BLE, la temperatura, "      \
          "INT1 con sus umbrales y DRDY. Lo que mide sale de la Postura.")                    \
      .ejemplo("<componente tipo=\"" #TIPO "\" id=\"U5\" ejes=\"x,y,z\">\n"                   \
               "  <pin nombre=\"spc\" nodo=\"PA5\"/>\n"                                       \
               "  <pin nombre=\"sdi\" nodo=\"PA7\"/>\n"                                       \
               "  <pin nombre=\"sdo\" nodo=\"PA6\"/>\n"                                       \
               "  <pin nombre=\"cs\" nodo=\"PE3\"/>\n"                                        \
               "  <pin nombre=\"int1\" nodo=\"PE0\"/>\n"                                      \
               "  <pin nombre=\"drdy\" nodo=\"PE1\"/>\n"                                      \
               "  <ref nombre=\"postura\" componente=\"MOV\"/>\n"                             \
               "</componente>")                                                               \
      .pin("spc", "obligatorio", "El reloj del SPI.")                                         \
      .pin("sdi", "obligatorio", "MOSI.")                                                     \
      .pin("sdo", "obligatorio", "MISO; en alta impedancia salvo cuando saca un dato.")       \
      .pin("cs", "obligatorio", "La seleccion, activa baja.")                                 \
      .pin("int1", "opcional", "INT1.")                                                       \
      .pin("drdy", "opcional", "DRDY/INT2.")                                                  \
      .ref("postura", "La Postura de la placa, declarada antes. Sin ella, quieta.", "Postura") \
      .atr("ejes", "x,y,z", "Sus ejes como ejes de la placa, con signo: \"y,-x,z\".")

REGISTRA_PARTE(L3gd20,
    MCU_SIM_AYUDA_GIRO(L3gd20, "L3GD20", "0xD4")
      .atr("quien", "0xD4", "WHO_AM_I: 0xD4, o 0xD5 para el L3GD20_TR que acepta el BSP."),
    [](const Instancia& d, NodeMap& n, Netlist& red) -> ExtPartBase* {
        mems::Ejes e;
        if (!detalle_mems::ejes(d, "ejes", e)) return nullptr;
        return new L3gd20(d.id.c_str(), n[d.nodo_de("spc")], n[d.nodo_de("sdi")],
                          n[d.nodo_de("sdo")], n[d.nodo_de("cs")],
                          detalle_mems::opc(d, n, "int1"), detalle_mems::opc(d, n, "drdy"),
                          detalle_mems::postura(d, red), e, uint8_t(d.num("quien", 0xD4)));
    });

REGISTRA_PARTE(I3g4250d,
    MCU_SIM_AYUDA_GIRO(I3g4250d, "I3G4250D", "0xD3"),
    [](const Instancia& d, NodeMap& n, Netlist& red) -> ExtPartBase* {
        mems::Ejes e;
        if (!detalle_mems::ejes(d, "ejes", e)) return nullptr;
        return new I3g4250d(d.id.c_str(), n[d.nodo_de("spc")], n[d.nodo_de("sdi")],
                            n[d.nodo_de("sdo")], n[d.nodo_de("cs")],
                            detalle_mems::opc(d, n, "int1"), detalle_mems::opc(d, n, "drdy"),
                            detalle_mems::postura(d, red), e);
    });
#undef MCU_SIM_AYUDA_GIRO

#define MCU_SIM_AYUDA_LSM303(TIPO, CHIP, MAG)                                                  \
    Ayuda("La brujula con acelerometro " CHIP " de ST, por I2C: dos esclavos, el "            \
          "acelerometro en 0x19 y el magnetometro en 0x1E (" MAG "). Del "                     \
          "acelerometro, las tasas, los fondos de escala, HR y LPen, el paso alto, "           \
          "STATUS, BDU y BLE, INT1 e INT2 con sus umbrales y el DRDY en INT1. Lo que mide "    \
          "sale de la Postura.")                                                              \
      .ejemplo("<componente tipo=\"" #TIPO "\" id=\"U3\" ejes_a=\"y,-x,z\" ejes_m=\"y,-x,z\">\n" \
               "  <pin nombre=\"scl\" nodo=\"PB6\"/>\n"                                       \
               "  <pin nombre=\"sda\" nodo=\"PB7\"/>\n"                                       \
               "  <pin nombre=\"int1\" nodo=\"PE4\"/>\n"                                      \
               "  <pin nombre=\"int2\" nodo=\"PE5\"/>\n"                                      \
               "  <pin nombre=\"drdy\" nodo=\"PE2\"/>\n"                                      \
               "  <ref nombre=\"postura\" componente=\"MOV\"/>\n"                             \
               "</componente>")                                                               \
      .pin("scl", "obligatorio", "El reloj del bus. Sin pull-up: lo pone la placa.")          \
      .pin("sda", "obligatorio", "Los datos del bus.")                                        \
      .pin("int1", "opcional", "INT1 del acelerometro.")                                      \
      .pin("int2", "opcional", "INT2 del acelerometro.")                                      \
      .pin("drdy", "opcional", "El dato listo del magnetometro.")                             \
      .ref("postura", "La Postura de la placa, declarada antes. Sin ella, plana.", "Postura") \
      .atr("ejes_a", "x,y,z", "Los ejes del acelerometro como ejes de la placa.")             \
      .atr("ejes_m", "x,y,z", "Los del magnetometro.")

#define MCU_SIM_CREA_LSM303(CLASE)                                                             \
    [](const Instancia& d, NodeMap& n, Netlist& red) -> ExtPartBase* {                         \
        mems::Ejes ea, em;                                                                     \
        if (!detalle_mems::ejes(d, "ejes_a", ea) || !detalle_mems::ejes(d, "ejes_m", em))      \
            return nullptr;                                                                    \
        return new CLASE(d.id.c_str(), n[d.nodo_de("scl")], n[d.nodo_de("sda")],               \
                         detalle_mems::opc(d, n, "int1"), detalle_mems::opc(d, n, "int2"),     \
                         detalle_mems::opc(d, n, "drdy"), detalle_mems::postura(d, red), ea, em); \
    }

REGISTRA_PARTE(Lsm303dlhc,
    MCU_SIM_AYUDA_LSM303(Lsm303dlhc, "LSM303DLHC",
                         "CRA/CRB/MR, X-Z-Y y el byte alto primero, IRA/IRB/IRC")
      .nota("WHO_AM_I_A = 0x33, en 0x0F del acelerometro: su hoja de datos no lo "
            "cuenta, pero esta, y el BSP de ST distingue con el las dos revisiones."),
    MCU_SIM_CREA_LSM303(Lsm303dlhc));

REGISTRA_PARTE(Lsm303agr,
    MCU_SIM_AYUDA_LSM303(Lsm303agr, "LSM303AGR",
                         "estilo LIS2MDL: WHO_AM_I_M = 0x40, CFG_REG_A/B/C_M, el byte bajo primero"),
    MCU_SIM_CREA_LSM303(Lsm303agr));
#undef MCU_SIM_AYUDA_LSM303
#undef MCU_SIM_CREA_LSM303

// ---------------------------------------------------------------------------
// LOS AYUDANTES TIPADOS
//
// Ya no construyen nada: DECLARAN. Terminales con su nombre, parámetros y
// referencias, y `Netlist::add` le pone el creador consultando la factoría.
// Siguen valiendo la pena porque el compilador comprueba lo que un XML no
// puede: que el terminal se llame "anodo" y no "anode", y que los parámetros
// que la pieza necesita estén.
// ---------------------------------------------------------------------------

// ---------------------------------------------------------------------------
// Piezas de una patilla
// ---------------------------------------------------------------------------

// Un LED con su resistencia en serie. `a_vss` distingue el montaje: ánodo al
// pin y cátodo a masa (se enciende en alto), o ánodo a `vdd` y cátodo al pin
// (se enciende en bajo, que es lo que hacen las placas de evaluación de ST).
//
// `vdd` es la tensión del extremo que NO toca el pin, y solo interviene en el
// segundo montaje. Vale 3,3 por omisión, pero no tiene por qué ser la del MCU:
// un LED azul con vf = 3,0 no luce con 3,3 V y se cuelga de los 5 V.
inline Instancia& led(Netlist& nl, const char* id, const std::string& nodo,
                      bool a_vss = true, double vf = 2.0, double r = 330.0,
                      double vdd = 3.3) {
    Instancia& i = nl.add("Led", id);
    i.pin(a_vss ? "anodo" : "catodo", nodo)
     .par("a_vss", a_vss ? "si" : "no").par("vf", vf).par("r", r).par("vdd", vdd);
    return i;
}

inline Instancia& pulsador(Netlist& nl, const char* id, const std::string& nodo,
                           double r_cerrado = 10.0, double v_cerrado = 0.0,
                           bool normalmente_cerrado = false) {
    Instancia& i = nl.add("Button", id);
    i.pin("pin", nodo).par("r_cerrado", r_cerrado);
    // Sin rebote, salvo que se diga otra cosa con `.par("rebote", ...)`. Con
    // esta funcion se montan los BANCOS DE PRUEBAS, que pulsan con un dedo
    // perfecto y cuentan flancos exactos: llevan contando los mismos desde
    // mucho antes de que hubiera rebotes, y su tiempo simulado es un
    // invariante. Una placa escrita en XML, en cambio, rebota por omision.
    i.par("rebote", "no");
    if (v_cerrado != 0.0) i.par("v_cerrado", v_cerrado);
    if (normalmente_cerrado) i.par("normalmente", "cerrado");
    return i;
}

inline Instancia& cristal(Netlist& nl, const char* id, const std::string& nodo,
                          double vdd = 3.3) {
    Instancia& i = nl.add("Crystal", id);
    i.pin("osc_in", nodo).par("vdd", vdd);
    return i;
}

// Una rama resistiva del nodo a una tensión fija. `a_voltios` es una tensión
// cualquiera, no una elección entre VDD y masa: 5 para un pull-up a un raíl de
// 5 V, 1.8 para polarizar una entrada, 0 para un pull-down.
inline Instancia& rpull(Netlist& nl, const char* id, const std::string& nodo,
                        double a_voltios = 3.3, double ohmios = 10e3) {
    Instancia& i = nl.add("Rpull", id);
    i.pin("a", nodo).par("v", a_voltios).par("r", ohmios);
    return i;
}

inline Instancia& driver(Netlist& nl, const char* id, const std::string& nodo,
                         double vdd = 3.3, double r_out = 25.0) {
    Instancia& i = nl.add("Driver", id);
    i.pin("pin", nodo).par("vdd", vdd).par("r_out", r_out);
    return i;
}

// Una pista de placa entre dos pines. El origen solo se lee: por eso en el
// netlist sale marcado `pasivo` y aquí se declara igual que el destino.
inline Instancia& pista(Netlist& nl, const char* id, const std::string& origen,
                        const std::string& destino) {
    Instancia& i = nl.add("SignalLink", id);
    i.pin("origen", origen).pin("destino", destino);
    return i;
}

// ---------------------------------------------------------------------------
// Piezas de MUCHAS patillas
//
// Para estas, la lista de terminales se pasa como lista de pares
// {terminal, nodo}. No es un capricho de estilo: un constructor de doce
// argumentos posicionales es justo lo que el netlist viene a eliminar, y así el
// sitio de la llamada ya tiene la forma que tendrá el XML.
// ---------------------------------------------------------------------------

// Reloj externo de encapsulado. `hz` a cero es lo normal al arrancar: el banco
// lo enciende cuando le hace falta.
inline Instancia& reloj_ext(Netlist& nl, const char* id, const std::string& nodo,
                            double hz = 0.0) {
    Instancia& i = nl.add("ExtClock", id);
    i.pin("out", nodo).par("hz", hz);
    return i;
}

// El hilo de un bus I2C: colector abierto con su pull-up, sobre N pines que
// quedan cortocircuitados entre sí, como en la placa.
inline Instancia& hilo_i2c(Netlist& nl, const char* id,
                           std::initializer_list<Conexion> lineas,
                           double r_pull = 4700.0) {
    Instancia& i = nl.add("I2cWire", id);
    conecta(i, lineas).par("r_pull", r_pull);
    return i;
}

inline Instancia& eeprom_i2c(Netlist& nl, const char* id, const std::string& scl,
                             const std::string& sda, unsigned dir = 0x50) {
    Instancia& i = nl.add("I2cEeprom", id);
    i.pin("scl", scl).pin("sda", sda).par("dir", double(dir));
    return i;
}

inline Instancia& maestro_i2c(Netlist& nl, const char* id, const std::string& scl,
                              const std::string& sda, double f_scl = 100e3) {
    Instancia& i = nl.add("I2cExtMaster", id);
    i.pin("scl", scl).pin("sda", sda).par("f_scl", f_scl);
    return i;
}

inline Instancia& analizador_swo(Netlist& nl, const char* id,
                                 const std::string& nodo, double bitrate) {
    Instancia& i = nl.add("SwoReceiver", id);
    i.pin("swo", nodo).par("bitrate", bitrate);
    return i;
}

// Terminales: ck, cmd, dat0..dat3. El zócalo trae sus pull-ups.
inline Instancia& tarjeta_sd(Netlist& nl, const char* id,
                             std::initializer_list<Conexion> pines) {
    Instancia& i = nl.add("SdCard", id);
    conecta(i, pines);
    return i;
}

// Terminales: pixclk, hsync, vsync, d0..dN. Los hilos que el encapsulado no
// saca sencillamente no se declaran: el DCMI leerá lo que haya, que es lo que
// pasa en la placa.
inline Instancia& sensor_imagen(Netlist& nl, const char* id,
                                std::initializer_list<Conexion> pines) {
    Instancia& i = nl.add("CameraSensor", id);
    conecta(i, pines);
    return i;
}

// Terminales: d0..d15, a16..a23, ne, noe, nwe, nl, nbl0, nbl1, nwait.
inline Instancia& sram_ext(Netlist& nl, const char* id,
                           std::initializer_list<Conexion> pines) {
    Instancia& i = nl.add("ExtSram", id);
    conecta(i, pines);
    return i;
}

// Terminales: d0..d7, cle, ale, nce, noe, nwe, rb.
inline Instancia& nand_ext(Netlist& nl, const char* id,
                           std::initializer_list<Conexion> pines) {
    Instancia& i = nl.add("ExtNand", id);
    conecta(i, pines);
    return i;
}

// Terminales: dm, dp, vbus, id.
inline Instancia& aparejo_usb_host(Netlist& nl, const char* id,
                                   std::initializer_list<Conexion> pines) {
    Instancia& i = nl.add("UsbHostRig", id);
    conecta(i, pines);
    return i;
}

// Terminales: dm, dp, vbus.
inline Instancia& aparejo_usb_disp(Netlist& nl, const char* id,
                                   std::initializer_list<Conexion> pines) {
    Instancia& i = nl.add("UsbDeviceRig", id);
    conecta(i, pines);
    return i;
}

// Terminales: mdc, mdio, tx_clk, rx_clk, tx_en, txd0..3, rxd0..3, rx_dv,
// rx_er, crs, col. Dieciocho para MII; de ellos, nueve son los de RMII.
inline Instancia& phy_eth(Netlist& nl, const char* id,
                          std::initializer_list<Conexion> pines) {
    Instancia& i = nl.add("EthPhy", id);
    conecta(i, pines);
    return i;
}

// ---------------------------------------------------------------------------
// El bus CAN
//
// Es el grupo que obligó a que el netlist supiera hacer tres cosas que las
// piezas de una patilla no exigen: NODOS QUE NO SON PINES (el hilo),
// REFERENCIAS ENTRE INSTANCIAS (un transceptor necesita su hilo, no solo el
// nodo) y ORDEN DE CONSTRUCCIÓN (el hilo antes que quien se cuelga de él).
// ---------------------------------------------------------------------------

// El hilo. Su terminal `bus` NO es un pin del MCU: es un nodo externo, y el
// creador lo da de alta en el mapa si no existía.
inline Instancia& hilo_can(Netlist& nl, const char* id, const std::string& nodo,
                           double vdd = 3.3, double r_term = 1000.0) {
    nl.nodo_externo(nodo);           // el hilo no es un pin: hay que crearlo
    Instancia& i = nl.add("CanWire", id);
    i.pin("bus", nodo).par("vdd", vdd).par("r_term", r_term);
    return i;
}

// El transceptor. `hilo` es el IDENTIFICADOR de la instancia del hilo, no un
// nodo: es una referencia entre componentes, que un netlist tiene que admitir
// igual que admite conexiones a nodos.
inline Instancia& transceptor_can(Netlist& nl, const char* id,
                                  const std::string& txd, const std::string& rxd,
                                  const char* hilo, double vdd = 3.3) {
    // El hilo se declara ANTES, y de él sale el nodo al que va el terminal
    // `bus` del transceptor: la declaración queda completa —los tres terminales
    // con su nodo— aunque para construirlo haga falta además el OBJETO del hilo.
    const Instancia* w = nl.busca(hilo);
    Instancia& i = nl.add("CanTransceiver", id);
    i.pin("txd", txd).pin("rxd", rxd);
    if (w) i.pin("bus", w->nodo_de("bus"));
    i.ref("hilo", hilo).par("vdd", vdd);
    return i;
}

// Otro controlador colgado del mismo hilo. No tiene ningún pin del MCU: todos
// sus terminales son del nodo externo. Un netlist tiene que poder describir eso
// —hay componentes de placa que el MCU ni ve— y por eso el `bus` va como
// conexión y no como parámetro.
inline Instancia& nodo_can(Netlist& nl, const char* id, const std::string& nodo,
                           const char* hilo, double bitrate = 500e3) {
    Instancia& i = nl.add("CanNode", id);
    i.pin("bus", nodo).ref("hilo", hilo).par("bitrate", bitrate);
    return i;
}

} // namespace stm32
#endif // STM32_PARTS_NETLIST_PARTS_H
