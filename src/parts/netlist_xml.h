// =============================================================================
// netlist_xml.h — El netlist, LEÍDO de un fichero
//
// (Paso 3 de la ruta de adopción del esquema XML+SVG de QtSysC; véase
//  doc/stm32f4xx/stm32f407vg_parts_paso3.md.)
//
// Aquí se cierra el círculo que abrió el paso 2. El formato no se ha inventado
// para esta ocasión: es el que `Netlist::volcar_xml` ya escribía, y que salió de
// migrar la placa de verdad. Por eso este fichero es corto — el trabajo difícil
// (qué entidades hacen falta, que las referencias entre instancias no son
// nodos, que el orden de declaración es semántico) ya estaba hecho.
//
//   <placa nombre="...">
//     <mcu tipo="STM32F407VG" id="u0"         un chip: aporta 154 nodos
//          firmware="a.bin" depuracion="dap" puerto_gdb="3333"/>
//     <nodo id="PA5"/>                        un pin: ya existe
//     <nodo id="n_can" externo="si"/>         hay que crearlo
//     <nodo id="n_p" une="PB9 PD3"/>          dos pads SON este nodo
//     <componente tipo="Led" id="LD2" vf="2.0" r="330" conectada="no">
//       <pin nombre="anodo" nodo="PA5"/>
//       <ref nombre="hilo" componente="can_bus"/>
//     </componente>
//   </placa>
//
// Y el DIBUJO de la placa, para la ventana: `ilustracion="x.svg"` en la raíz
// -relativo al fichero de la placa; sin él, el SVG que se llame como ella- y,
// si hace falta, la tabla de enlaces (doc/parts.md §2.6):
//
//   <placa nombre="nucleo-f446re" ilustracion="nucleo_f446re.svg">
//     <ilustracion>
//       <enlace pieza="LD2" elemento="led-verde" efecto="brillo"/>
//     </ilustracion>
//
// `une` es el único atributo que cambia algo del MCU y no solo de la placa: los
// pads que nombra dejan de crear su propio AnalogNet. Por eso hay que leer el
// fichero ANTES de construir el MCU (véase cableado_desde_netlist en netlist.h);
// leer no construye, y esa es justo la propiedad que lo hace posible.
//
// `visible="no"` en un <componente> es solo para la ventana: una pieza que no
// interesa ver en la ilustración. Va en T_PLACA y la simulación no lo mira.
//
// Todo atributo de <componente> que no sea `tipo`, `id`, `conectada` o
// `visible` es un PARÁMETRO de la pieza, tal cual, sin lista blanca. Es
// deliberado: la factoría
// ya decide qué parámetros mira y con qué valor por omisión, y duplicar esa
// lista aquí solo daría dos sitios donde equivocarse.
//
// Leer NO construye. Devuelve un `Netlist` declarado, que hay que validar y
// construir como cualquier otro — y en la elaboración, porque la de SystemC es
// estática.
// =============================================================================
#ifndef STM32_PARTS_NETLIST_XML_H
#define STM32_PARTS_NETLIST_XML_H

#include <algorithm>
#include <cctype>
#include <cstdlib>
#include <cmath>
#include <functional>
#include <map>
#include <sstream>
#include <string>
#include "netlist.h"
#include "xml_min.h"
#include "../common/memoria_nv.h"

namespace stm32 {

// ---------------------------------------------------------------------------
// UNA PLACA DENTRO DE UN <sistema>. Fuera de un sistema todo esto está vacío y
// la placa se lee exactamente como siempre.
//
// Dentro, cada nombre de la placa se CUALIFICA con su id y una barra: el LED
// `LD2` de la placa `A` es `A/LD2`, su chip `u0` es `A/u0` y su nodo `vcc` es
// `A/vcc`. Así dos placas pueden llamar igual a sus cosas -las dos Nucleo de
// un montaje llevan las dos un `LD2`- y el resto del programa sigue viendo un
// netlist plano con nombres únicos. La barra no puede aparecer en un nombre
// de la placa: es del sistema.
//
// Los pines del chip se escriben dentro de la placa como siempre: `PA5` es el
// del único MCU de ESA placa -aunque el sistema lleve varios- y pasa a ser
// `A/u0.PA5`. Con dos chips en la placa hay que decir cuál (`u1.PA5`), y en
// una placa sin MCU un nombre de pin es un error que lo dice.
// ---------------------------------------------------------------------------
struct ContextoPlaca {
    std::string              id;      // "A"; vacío fuera de un sistema
    std::vector<std::string> mcus;    // los ids de SUS chips, sin cualificar
    // La revisión de la PCB que se monta: la que diga el sistema
    // (`<placa id fichero revision="D">`) o `--revision`; vacía, la que diga
    // la placa en su raíz (`<placa revision="E">`)
    std::string              revision;
    bool en_sistema() const { return !id.empty(); }
};

// LAS REVISIONES de una placa: una letra de la A a la Z. Un componente con
// `revision="A-D"` (un intervalo), `revision="E-"` (de la E en adelante) o
// `revision="E"` solo se monta en esas. "" si `r` vale; `dentro` dice si la
// revisión de la placa entra
inline bool revision_valida(const std::string& r) {
    return r.size() == 1 && r[0] >= 'A' && r[0] <= 'Z';
}
inline std::string revision_casa(const std::string& espec, const std::string& rev, bool& dentro) {
    dentro = false;
    char a = 0, b = 0;
    if (espec.size() == 1) a = b = espec[0];
    else if (espec.size() == 2 && espec[1] == '-') { a = espec[0]; b = 'Z'; }
    else if (espec.size() == 3 && espec[1] == '-') { a = espec[0]; b = espec[2]; }
    if (a < 'A' || a > 'Z' || b < 'A' || b > 'Z' || b < a)
        return "revision=\"" + espec + "\" no vale: una letra (\"E\"), un intervalo "
               "(\"A-D\") o de una en adelante (\"E-\")";
    dentro = rev[0] >= a && rev[0] <= b;
    return std::string();
}

// `giro="90"`: el dibujo de la placa, girado al mandarlo, en grados en el
// sentido de las agujas del reloj. "" si vale.
inline std::string lee_giro(const std::string& t, int& giro) {
    if (t == "0" || t == "90" || t == "180" || t == "270") {
        giro = std::stoi(t);
        return std::string();
    }
    return "giro=\"" + t + "\" no vale: es 0, 90, 180 o 270 (grados, en el sentido de las "
           "agujas del reloj)";
}

// LA DISPOSICIÓN DE LA VENTANA (plan §38 de mcu-sim-gui): números separados
// por blancos, todos de verdad -"12", "-3.5"-. false si alguno no lo es.
inline bool lee_numeros(const std::string& t, std::vector<double>& v) {
    v.clear();
    std::string pal;
    std::istringstream is(t);
    while (is >> pal) {
        char* fin = nullptr;
        const double x = std::strtod(pal.c_str(), &fin);
        if (!fin || *fin != '\0' || !std::isfinite(x)) return false;
        v.push_back(x);
    }
    return true;
}

// `x`, `y` y `escala` de una placa: dónde la pone la ventana y a qué escala.
// `posicion`: si aquí se puede decir dónde va -en un sistema sí; en una placa
// suelta, no-. "" si vale.
inline std::string lee_colocacion(const XmlNodo& h, Ilustracion& il, bool posicion) {
    std::vector<double> v;
    if (h.tiene("x") || h.tiene("y")) {
        if (!posicion)
            return "x= e y= son la posicion de la placa en la ventana, y solo se dicen en "
                   "su <placa id> de un sistema";
        if (!h.tiene("x") || !h.tiene("y"))
            return "x= e y= van juntos: la esquina de arriba a la izquierda, en mm";
        std::vector<double> y;
        if (!lee_numeros(h.attr_o("x"), v) || v.size() != 1 ||
            !lee_numeros(h.attr_o("y"), y) || y.size() != 1)
            return "x=\"" + h.attr_o("x") + "\" y=\"" + h.attr_o("y") + "\": son dos numeros, "
                   "en mm";
        il.colocada = true;
        il.x_mm = v[0];
        il.y_mm = y[0];
    }
    if (h.tiene("escala")) {
        if (!lee_numeros(h.attr_o("escala"), v) || v.size() != 1 || v[0] < 0.25 || v[0] > 4)
            return "escala=\"" + h.attr_o("escala") + "\" no vale: es un numero de 0.25 a 4, "
                   "sobre el tamano real";
        il.escala = v[0];
    }
    return std::string();
}

// `lienzo="x y ancho alto"`, en mm. "" si vale.
inline std::string lee_lienzo(const std::string& t, LienzoVentana& l) {
    std::vector<double> v;
    if (!lee_numeros(t, v) || v.size() != 4 || v[2] <= 0 || v[3] <= 0)
        return "lienzo=\"" + t + "\" no vale: son cuatro numeros en mm, x y ancho alto, con el "
               "ancho y el alto positivos";
    l.fijo = true;
    l.x = v[0];
    l.y = v[1];
    l.ancho = v[2];
    l.alto = v[3];
    return std::string();
}

// ---------------------------------------------------------------------------
// <build>: LO QUE SOLO USA mcu-sim-build (doc/analisis_build.md §7, fase B7)
//
// mcu-sim-build guarda en el propio XML dónde puso cada pieza, las conexiones
// que dibujó entre patillas -con su trazado y si se ven- y si un MCU va con
// su dibujo detallado o con el simple. Para la simulación NO SIGNIFICA NADA:
// las conexiones ya están en los nodos de los <pin>, y el dibujo de la placa
// ya está en su SVG. Por eso aquí se comprueba lo justo para que una errata no
// pase en silencio, y no se guarda: no llega al `Netlist`, y así no puede
// llegar a la ventana en T_PLACA. Que las conexiones internas de una placa
// NUNCA se vean en mcu-sim-gui (N12 del análisis) depende de esto; T134 lo
// vigila.
//
//   <placa nombre="mi-placa">                  En una placa, como hijo de la
//     ...                                      raíz (al final, por costumbre;
//     <build version="1" programa="...">       no se exige):
//       <marco x="0" y="0" ancho="70" alto="45"/>
//       <instancia id="LD2" fuente="piezas/Led" x="5" y="30" giro="90"
//                  escala="1" dibujo="simple"/>
//       <conexion a="LD2.anodo" b="u0.PA5" trazado="tramos" eje="h"
//                 codos="31 12" visible="no"/>
//     </build>
//   </placa>
//
//   <sistema nombre="...">                     En un sistema, solo la
//     ...                                      visibilidad de cada línea: el
//     <build version="1">                      trazado ya lo dicen las <ruta>
//       <linea linea="hilo S/P1.PWM N/CN9.6" visible="no"/>
//     </build>
//   </sistema>
//
// Qué es un ERROR -la placa no se monta-: un <build> repetido o dentro de una
// placa escrita en un sistema (esa la edita el sistema), una `version` que no
// es 1, un elemento o un atributo desconocido, un número que no lo es, un giro
// que no es 0, 90, 180 o 270, una escala fuera de 0.25 a 4, un dibujo que no
// es `simple` ni `detalle`, un trazado que no es `curva` ni `tramos`, un eje o
// unos codos en una curva, una conexión de una patilla consigo misma, una
// instancia o una línea repetidas.
//
// Qué es un AVISO -se monta igual-: una <instancia> o un extremo de una
// <conexion> que nombran algo que la placa no tiene, o una <linea> que el
// sistema no tiene. Es lo que pasa cuando alguien edita a mano una placa de
// mcu-sim-build, y quien lo arregla es mcu-sim-build al abrirla (§7). En una
// placa leída desde un sistema no se miran: los dice su propio --valida.
//
// `existe(id)`: si la placa tiene ese componente o MCU (sin cualificar).
// `lineas`: las líneas del sistema, o nullptr en una placa.
// ---------------------------------------------------------------------------
inline std::string lee_build(const XmlNodo& b, bool de_sistema,
                             const std::function<bool(const std::string&)>& existe,
                             const std::vector<std::string>* lineas,
                             std::vector<std::string>* avisos) {
    char pos[48];
    auto donde = [&](const XmlNodo& n) {
        std::snprintf(pos, sizeof pos, "linea %u: ", n.linea);
        return std::string(pos);
    };
    auto avisa = [&](const XmlNodo& n, const std::string& t) {
        if (avisos) avisos->push_back(donde(n) + "<build>: " + t);
    };
    auto solo = [&](const XmlNodo& n, std::initializer_list<const char*> v) -> std::string {
        for (const auto& a : n.attrs) {
            bool ok = false;
            for (const char* x : v) ok = ok || a.first == x;
            if (!ok) {
                std::string l;
                for (const char* x : v) l += (l.empty() ? "" : ", ") + std::string(x);
                return donde(n) + "<build>: <" + n.nombre + ">: atributo desconocido: " +
                       a.first + " (los que tiene: " + l + ")";
            }
        }
        return std::string();
    };
    auto numero = [&](const XmlNodo& n, const char* at, double& v) -> std::string {
        std::vector<double> x;
        if (!lee_numeros(n.attr_o(at), x) || x.size() != 1)
            return donde(n) + "<build>: <" + n.nombre + "> " + at + "=\"" + n.attr_o(at) +
                   "\": es un numero";
        v = x[0];
        return std::string();
    };
    std::string e = solo(b, {"version", "programa"});
    if (!e.empty()) return e;
    if (!b.tiene("version"))
        return donde(b) + "<build> sin version=: la de hoy es la 1";
    if (b.attr_o("version") != "1")
        return donde(b) + "<build version=\"" + b.attr_o("version") + "\">: este mcu-sim "
               "solo conoce la 1, y la placa es de un mcu-sim-build mas nuevo";
    // El extremo de una conexión: «ID.patilla». El id es lo de antes del
    // primer punto -`u0.P1.0` es la P1.0 del chip u0-
    auto id_de_extremo = [](const std::string& x) {
        const size_t p = x.find('.');
        return p == std::string::npos ? std::string() : x.substr(0, p);
    };
    std::vector<std::string> vistos;
    bool hay_marco = false;
    for (const XmlNodo& h : b.hijos) {
        if (de_sistema) {
            if (h.nombre != "linea")
                return donde(h) + "<build> de un <sistema>: dentro solo va <linea>, no <" +
                       h.nombre + ">";
            if (!(e = solo(h, {"linea", "visible"})).empty()) return e;
            if (!h.tiene("linea")) return donde(h) + "<build>: <linea> sin linea=";
            const std::string v = h.attr_o("visible", "si");
            if (v != "si" && v != "no")
                return donde(h) + "<build>: <linea> visible=\"" + v + "\": es si o no";
            const std::string l = h.attr_o("linea");
            if (std::find(vistos.begin(), vistos.end(), l) != vistos.end())
                return donde(h) + "<build>: <linea linea=\"" + l + "\"> repetida";
            vistos.push_back(l);
            if (lineas && std::find(lineas->begin(), lineas->end(), l) == lineas->end())
                avisa(h, "<linea linea=\"" + l + "\">: el sistema no tiene esa linea");
            continue;
        }
        if (h.nombre == "marco") {
            if (hay_marco) return donde(h) + "<build>: <marco> repetido";
            hay_marco = true;
            if (!(e = solo(h, {"x", "y", "ancho", "alto"})).empty()) return e;
            double v[4];
            const char* n[4] = {"x", "y", "ancho", "alto"};
            for (int k = 0; k < 4; ++k)
                if (!(e = numero(h, n[k], v[k])).empty()) return e;
            if (v[2] <= 0 || v[3] <= 0)
                return donde(h) + "<build>: <marco>: el ancho y el alto son positivos";
        } else if (h.nombre == "instancia") {
            if (!(e = solo(h, {"id", "fuente", "x", "y", "giro", "escala", "dibujo"})).empty())
                return e;
            if (!h.tiene("id") || !h.tiene("x") || !h.tiene("y"))
                return donde(h) + "<build>: <instancia> necesita id=, x= e y=";
            double v;
            if (!(e = numero(h, "x", v)).empty() || !(e = numero(h, "y", v)).empty()) return e;
            if (h.tiene("giro")) {
                int g = 0;
                const std::string eg = lee_giro(h.attr_o("giro"), g);
                if (!eg.empty()) return donde(h) + "<build>: <instancia>: " + eg;
            }
            if (h.tiene("escala")) {
                if (!(e = numero(h, "escala", v)).empty()) return e;
                if (v < 0.25 || v > 4)
                    return donde(h) + "<build>: <instancia> escala=\"" + h.attr_o("escala") +
                           "\": va de 0.25 a 4";
            }
            const std::string d = h.attr_o("dibujo", "simple");
            if (d != "simple" && d != "detalle")
                return donde(h) + "<build>: <instancia> dibujo=\"" + d +
                       "\": es simple o detalle";
            const std::string id = h.attr_o("id");
            if (std::find(vistos.begin(), vistos.end(), id) != vistos.end())
                return donde(h) + "<build>: <instancia id=\"" + id + "\"> repetida";
            vistos.push_back(id);
            if (existe && !existe(id))
                avisa(h, "<instancia id=\"" + id + "\">: la placa no tiene ningun "
                         "componente ni MCU con ese id");
        } else if (h.nombre == "conexion") {
            if (!(e = solo(h, {"a", "b", "trazado", "eje", "codos", "visible"})).empty())
                return e;
            if (!h.tiene("a") || !h.tiene("b"))
                return donde(h) + "<build>: <conexion> necesita a= y b=";
            const std::string a = h.attr_o("a"), z = h.attr_o("b");
            if (a == z)
                return donde(h) + "<build>: <conexion> de " + a + " consigo misma";
            const std::string t = h.attr_o("trazado", "curva");
            if (t != "curva" && t != "tramos")
                return donde(h) + "<build>: <conexion> trazado=\"" + t +
                       "\": es curva o tramos";
            if (t == "curva" && (h.tiene("eje") || h.tiene("codos")))
                return donde(h) + "<build>: <conexion>: eje= y codos= solo van con "
                       "trazado=\"tramos\"";
            const std::string ej = h.attr_o("eje", "h");
            if (ej != "h" && ej != "v")
                return donde(h) + "<build>: <conexion> eje=\"" + ej + "\": es h o v";
            std::vector<double> c;
            if (h.tiene("codos") && !lee_numeros(h.attr_o("codos"), c))
                return donde(h) + "<build>: <conexion> codos=\"" + h.attr_o("codos") +
                       "\": son numeros, en mm";
            const std::string v = h.attr_o("visible", "si");
            if (v != "si" && v != "no")
                return donde(h) + "<build>: <conexion> visible=\"" + v + "\": es si o no";
            for (const std::string& x : {a, z}) {
                const std::string id = id_de_extremo(x);
                if (id.empty())
                    return donde(h) + "<build>: <conexion>: '" + x + "' no es ID.patilla";
                if (existe && !existe(id))
                    avisa(h, "<conexion> " + a + " - " + z + ": la placa no tiene ningun "
                             "componente ni MCU '" + id + "'");
            }
        } else {
            return donde(h) + "<build>: elemento desconocido <" + h.nombre +
                   ">. Lo que va aqui: <marco>, <instancia> y <conexion>";
        }
    }
    return std::string();
}

// Un nombre de la placa, cualificado. "" en `err` si todo bien.
inline std::string cualifica(const ContextoPlaca& cx, const std::string& n,
                             std::string& err) {
    err.clear();
    if (!cx.en_sistema()) return n;
    if (n.find('/') != std::string::npos) {
        err = "'" + n + "' lleva '/', y dentro de una placa no puede: la barra "
              "separa la placa del nombre, y los nombres de otra placa solo se "
              "usan en el <sistema>";
        return std::string();
    }
    std::string pref, alim;
    unsigned p = 0, i = 0;
    const bool pad = pad_desde_nombre(n, pref, p, i);
    if (!pad && !alim_desde_nombre(n, pref, alim)) return cx.id + "/" + n;
    const std::string local = pad ? nombre_canonico_pad(n) : n;
    if (!pref.empty()) {
        for (const std::string& m : cx.mcus)
            if (m == pref) return cx.id + "/" + local;
        err = "'" + n + "': la placa " + cx.id + " no lleva ningun MCU llamado '" +
              pref + "'";
        return std::string();
    }
    if (cx.mcus.size() == 1) return cx.id + "/" + cx.mcus[0] + "." + local;
    if (cx.mcus.empty())
        err = "'" + n + "' es una patilla de MCU, y la placa " + cx.id +
              " no lleva ninguno";
    else {
        err = "'" + n + "' es ambiguo: la placa " + cx.id + " lleva " +
              std::to_string(cx.mcus.size()) + " MCUs. Escribe ";
        for (size_t k = 0; k < cx.mcus.size(); ++k)
            err += (k ? (k + 1 == cx.mcus.size() ? " o " : ", ") : "") +
                   cx.mcus[k] + "." + local;
    }
    return std::string();
}

// ---------------------------------------------------------------------------
// CON QUÉ NOMENCLATURA SE LEEN LOS NOMBRES DE ESTA PLACA (T0)
//
// Los nombres se canonizan al leerlos, y para eso hay que saber de qué chip es
// cada uno: `P1.0` es PB0 en un STM32 y el primer pin del primer puerto en un
// MSP432. Se decide aquí, ANTES de leer un solo nodo, con los <mcu> de la placa
// y el `--mcu` de la línea de órdenes, que manda sobre el tipo de una placa con
// uno o ningún chip. Si todos los chips siguen la regla de ST el contexto queda
// inactivo y la lectura es la de siempre. [pins/nomenclatura.h]
// ---------------------------------------------------------------------------
inline void fija_nomenclatura_placa(const XmlNodo& raiz, const ContextoPlaca& cx) {
    ContextoNomenclatura& c = ContextoNomenclatura::g();
    if (!cx.en_sistema()) c.limpia();        // el sistema limpia una vez, al entrar
    std::vector<std::pair<std::string, std::string>> mcus;   // id, tipo
    for (const XmlNodo& h : raiz.hijos)
        if (h.nombre == "mcu") mcus.emplace_back(h.attr_o("id"), h.attr_o("tipo"));
    const std::string& om = c.tipo_por_omision();
    if (!om.empty() && mcus.size() <= 1 && !cx.en_sistema()) {
        if (mcus.empty()) mcus.emplace_back(std::string(), om);
        else              mcus[0].second = om;
    }
    const Nomenclatura* desnudo = nullptr;
    for (const auto& m : mcus) {
        const Nomenclatura* n = c.de_tipo(m.second);
        if (!m.first.empty()) {
            c.fija(m.first, n);
            if (cx.en_sistema()) c.fija(cx.id + "/" + m.first, n);
        }
        if (mcus.size() == 1) desnudo = n;
    }
    c.fija_desnudo(desnudo);
}

// LA VISTA 3D de una placa (F8 de doc/analisis_cnc.md, §9), en mm, con Z
// hacia arriba:
//
//   <vista3d camara="x y z" mira="x y z">          desde dónde se mira, y adónde
//     <solido forma="caja" tam="dx dy dz" en="x y z" color="#rrggbb"/>
//     <solido forma="cilindro" tam="diametro largo" eje="x|y|z" en="x y z"
//             pieza="HX" gira="angulo"/>            gira sobre su eje con un observable, en grados
//     <solido pieza="CX" forma="caja" ... observable="posicion" vector="1 0 0"/>
//     <superficie pieza="PZA" imagen="alturas" tam="largo ancho" en="x y z"
//                 observable="mesa" vector="0 -1 0" color="#rrggbb"/>
//   </vista3d>
//
// `en` es el centro de un sólido -con todos sus observables a cero- y la
// esquina (x, y) de abajo a la izquierda de una superficie, a la altura z de
// su base. Cada observable lo traslada su vector, x, y y z por unidad, como
// `desplaza` en el dibujo. Una superficie es la imagen de alturas de su
// pieza, celda a celda. Aquí se comprueba la forma -las piezas existen, los
// números son los que tocan-; los observables y las imágenes, que son de la
// pieza ya construida, los comprueba la ventana, que los conoce, y lo dice.
inline std::string lee_vista3d(Netlist& nl, const XmlNodo& h, const std::string& prefijo,
                               Vista3d& v) {
    char pos[48];
    auto donde = [&](const XmlNodo& n) {
        std::snprintf(pos, sizeof pos, "linea %u: ", n.linea);
        return std::string(pos);
    };
    auto numeros = [](const std::string& t, size_t n) {
        std::vector<double> x;
        return lee_numeros(t, x) && x.size() == n;
    };
    auto palabras = [](const std::string& t) {
        size_t n = 0;
        bool en = false;
        for (char c : t) {
            const bool b = c == ' ' || c == '\t' || c == '\n' || c == '\r';
            if (!b && !en) ++n;
            en = !b;
        }
        return n;
    };
    auto color_ok = [](const std::string& c) {
        if (c.size() != 7 || c[0] != '#') return false;
        for (size_t k = 1; k < 7; ++k)
            if (!std::isxdigit(static_cast<unsigned char>(c[k]))) return false;
        return true;
    };
    v.hay = true;
    for (const auto& a : h.attrs) {
        if (a.first != "camara" && a.first != "mira")
            return donde(h) + "<vista3d>: atributo desconocido: " + a.first +
                   " (camara y mira, x y z en mm)";
        if (!numeros(a.second, 3))
            return donde(h) + "<vista3d>: " + a.first + "=\"" + a.second + "\" no vale: x y z";
        v.attrs.push_back(a);
    }
    for (const XmlNodo& e : h.hijos) {
        const bool sol = e.nombre == "solido", sup = e.nombre == "superficie";
        if (!sol && !sup)
            return donde(e) + "dentro de <vista3d> van <solido> y <superficie>, no <" +
                   e.nombre + ">";
        const std::string q = "<" + e.nombre + ">: ";
        for (const auto& a : e.attrs) {
            const std::string& n = a.first;
            const bool comun = n == "pieza" || n == "tam" || n == "en" || n == "color" ||
                               n == "observable" || n == "vector";
            if (!comun && !(sol && (n == "forma" || n == "eje" || n == "gira")) &&
                !(sup && n == "imagen"))
                return donde(e) + q + "atributo desconocido: " + n;
        }
        const std::string pieza = e.attr_o("pieza", "");
        if (!pieza.empty() && (pieza.find('/') != std::string::npos || !nl.busca(prefijo + pieza)))
            return donde(e) + q + "la placa no tiene ninguna pieza '" + pieza + "'";
        if (e.tiene("color") && !color_ok(e.attr_o("color")))
            return donde(e) + q + "color=\"" + e.attr_o("color") + "\" no vale: #rrggbb";
        if (e.tiene("en") && !numeros(e.attr_o("en"), 3))
            return donde(e) + q + "en=\"" + e.attr_o("en") + "\" no vale: x y z, en mm";
        const std::string obs = e.attr_o("observable", "");
        if ((!obs.empty() || e.tiene("vector") || e.tiene("gira")) && pieza.empty())
            return donde(e) + q + "observable=, vector= y gira= son de una pieza: falta pieza=";
        if (!obs.empty() || e.tiene("vector")) {
            const size_t n = palabras(obs);
            if (!n || !numeros(e.attr_o("vector", ""), 3 * n))
                return donde(e) + q + "observable= y vector= van juntos: tres numeros, x y z, "
                       "por cada observable";
        }
        if (sol) {
            const std::string f = e.attr_o("forma", "");
            if (f != "caja" && f != "cilindro")
                return donde(e) + q + "forma=\"" + f + "\": caja o cilindro";
            if (!numeros(e.attr_o("tam", ""), f == "caja" ? 3 : 2))
                return donde(e) + q + "tam=\"" + e.attr_o("tam", "") + "\" no vale: " +
                       (f == "caja" ? "largo, ancho y alto" : "diametro y largo") + ", en mm";
            if (e.tiene("eje")) {
                const std::string x = e.attr_o("eje");
                if (f != "cilindro") return donde(e) + q + "eje= es de un cilindro";
                if (x != "x" && x != "y" && x != "z")
                    return donde(e) + q + "eje=\"" + x + "\": x, y o z";
            }
            if (e.tiene("gira") && (f != "cilindro" || palabras(e.attr_o("gira")) != 1))
                return donde(e) + q + "gira= es UN observable, en grados, y es de un cilindro: "
                       "gira sobre su eje";
        } else {
            if (pieza.empty() || !e.tiene("imagen"))
                return donde(e) + q + "una superficie es la imagen de alturas de una pieza: "
                       "pieza= e imagen=";
            if (!numeros(e.attr_o("tam", ""), 2))
                return donde(e) + q + "tam=\"" + e.attr_o("tam", "") + "\" no vale: largo y "
                       "ancho, en mm";
        }
        Elemento3d x;
        x.etiqueta = e.nombre;
        x.attrs = e.attrs;
        x.linea = e.linea;
        v.elementos.push_back(x);
    }
    return std::string();
}

// EL <analizador> (fase G de doc/analisis_analizador_logico.md, §18): las
// sondas, los decodificadores y el disparo que la placa -o el sistema- trae
// para el analizador lógico. Se comprueba lo que se puede sin montar nada
// -los atributos, los valores, los tiempos-; las referencias de las sondas,
// en sim_main con los nodos ya hechos. Lo de los decodificadores y el disparo
// es de la ventana: aquí solo su forma
inline std::string lee_analizador(const XmlNodo& h, AnalizadorPlaca& a) {
    char pos[48];
    auto donde = [&](const XmlNodo& n) {
        std::snprintf(pos, sizeof pos, "linea %u: ", n.linea);
        return std::string(pos);
    };
    auto numero = [](const std::string& t, double& v) {
        char* f = nullptr;
        v = std::strtod(t.c_str(), &f);
        return !t.empty() && f && *f == 0 && std::isfinite(v);
    };
    auto es_tiempo = [&](const std::string& t) {
        // 0, o un número con ps, ns, us, µs, ms o s
        size_t k = 0;
        while (k < t.size() && (std::isdigit((unsigned char)t[k]) || t[k] == '.' || t[k] == ',')) ++k;
        if (k == 0) return false;
        std::string u = t.substr(k);
        while (!u.empty() && u[0] == ' ') u.erase(0, 1);
        if (u.empty()) return std::strtod(t.c_str(), nullptr) == 0;
        return u == "ps" || u == "ns" || u == "us" || u == "\xC2\xB5s" || u == "ms" || u == "s";
    };
    auto uno_de = [](const std::string& v, std::initializer_list<const char*> l) {
        for (const char* x : l) if (v == x) return true;
        return false;
    };
    a = AnalizadorPlaca();
    a.hay = true;
    for (const auto& x : h.attrs) {
        if (x.first != "completa")
            return donde(h) + "<analizador>: atributo desconocido: " + x.first + " (lo que va aqui: completa)";
        if (x.second != "si" && x.second != "no")
            return donde(h) + "<analizador completa=\"" + x.second + "\">: es si o no";
        a.attrs.push_back(x);
    }
    bool hay_disparo = false;
    std::vector<std::string> vistas;
    std::vector<std::string> ids_dec;   // los id= de los decodificadores, en orden
    for (const XmlNodo& e : h.hijos) {
        ElementoAnalizador el;
        el.etiqueta = e.nombre;
        el.attrs = e.attrs;
        el.linea = e.linea;
        const std::string q = donde(e) + "<" + e.nombre + ">: ";
        if (!e.hijos.empty()) return q + "no lleva hijos: todo va en sus atributos";
        auto solo = [&](std::initializer_list<const char*> l) -> std::string {
            for (const auto& x : e.attrs) {
                bool ok = false;
                for (const char* n : l) ok = ok || x.first == n;
                if (!ok) {
                    std::string t;
                    for (const char* n : l) t += (t.empty() ? "" : ", ") + std::string(n);
                    return q + "atributo desconocido: " + x.first + " (lo que va aqui: " + t + ")";
                }
            }
            return std::string();
        };
        std::string r;
        double v = 0;
        if (e.nombre == "sonda") {
            if (!(r = solo({"ref", "tipo", "umbral", "banda"})).empty()) return r;
            if (!e.tiene("ref") || e.attr_o("ref").empty()) return q + "sin ref: el nodo (PA5) o lo que deja ver una pieza (LD1.encendido)";
            const std::string tipo = e.attr_o("tipo");
            if (!tipo.empty() && tipo != "digital" && tipo != "analogica")
                return q + "tipo=\"" + tipo + "\": es digital o analogica";
            if (e.tiene("umbral") && e.tiene("banda")) return q + "umbral o banda, no los dos";
            if (e.tiene("umbral") && tipo == "analogica")
                return q + "una analogica no tiene umbral: su banda muerta es banda=";
            if (e.tiene("banda") && tipo == "digital") return q + "una digital no tiene banda: su umbral es umbral=";
            for (const char* n : {"umbral", "banda"})
                if (e.tiene(n) && (!numero(e.attr_o(n), v) || v < 0))
                    return q + n + "=\"" + e.attr_o(n) + "\": es un numero, en voltios";
            a.elementos.push_back(el);
            const std::string s = a.sondas().back();
            for (const std::string& o : vistas)
                if (o == s) return q + "la sonda " + s + " esta dos veces";
            vistas.push_back(s);
        } else if (e.nombre == "decodificador") {
            if (!(r = solo({"def"})).empty()) return r;
            const std::string d = e.attr_o("def");
            const std::string t = d.substr(0, d.find(' '));
            if (t != "uart" && t != "spi" && t != "i2c" && t != "modbus" && t != "registros" && t != "st7735" &&
                t != "st7735s")
                return q + "def=\"" + d + "\": empieza por uart, spi o i2c, como en "
                       "def=\"uart rx=PA2 baud=115200 8N1\"; o, encima de otro, por modbus, registros "
                       "o st7735, como en def=\"modbus de=uart1\"";
            // Las palabras id=X y de=X: el de abajo, antes y con su id
            std::string id, de;
            {
                std::string w;
                const std::string dd = d + " ";
                for (char c : dd) {
                    if (c != ' ' && c != '\t' && c != ',' && c != ';') { w.push_back(c); continue; }
                    if (w.compare(0, 3, "id=") == 0) id = w.substr(3);
                    if (w.compare(0, 3, "de=") == 0) de = w.substr(3);
                    w.clear();
                }
            }
            const bool superior = t == "modbus" || t == "registros" || t == "st7735" || t == "st7735s";
            if (superior && de.empty())
                return q + "def=\"" + d + "\": un " + t + " lee otro decodificador: falta de=ID, como de=uart1";
            if (!superior && !de.empty()) return q + "def=\"" + d + "\": de= es de modbus, registros y st7735";
            if (superior && std::find(ids_dec.begin(), ids_dec.end(), de) == ids_dec.end())
                return q + "def=\"" + d + "\": de=" + de + ": no hay antes ningun <decodificador> con id=" + de;
            if (!id.empty()) {
                if (std::find(ids_dec.begin(), ids_dec.end(), id) != ids_dec.end())
                    return q + "def=\"" + d + "\": id=" + id + " repetido";
                ids_dec.push_back(id);
            }
            a.elementos.push_back(el);
        } else if (e.nombre == "disparo") {
            if (hay_disparo) return q + "repetido: uno por placa";
            hay_disparo = true;
            if (!(r = solo({"tipo", "sonda", "sentido", "nivel", "patron", "dly", "modo", "antes", "para"})).empty())
                return r;
            const std::string tipo = e.attr_o("tipo");
            if (!uno_de(tipo, {"flanco", "nivel", "patron"})) return q + "tipo=\"" + tipo + "\": es flanco, nivel o patron";
            if (tipo != "patron" && e.attr_o("sonda").empty()) return q + "un " + tipo + " necesita su sonda=";
            if (tipo == "patron" && e.attr_o("patron").empty())
                return q + "un patron necesita patron=, como patron=\"qa=1 qd=1\"";
            if (e.tiene("sentido") && !uno_de(e.attr_o("sentido"), {"sube", "baja", "ambos", "encima", "debajo"}))
                return q + "sentido=\"" + e.attr_o("sentido") + "\": es sube, baja, ambos, encima o debajo";
            if (e.tiene("nivel") && !numero(e.attr_o("nivel"), v)) return q + "nivel=\"" + e.attr_o("nivel") + "\": es un numero";
            if (e.tiene("dly") && !es_tiempo(e.attr_o("dly")))
                return q + "dly=\"" + e.attr_o("dly") + "\": es un tiempo, como 1ms, 250us o 40ns";
            if (e.tiene("modo") && !uno_de(e.attr_o("modo"), {"unico", "normal", "automatico"}))
                return q + "modo=\"" + e.attr_o("modo") + "\": es unico, normal o automatico";
            if (e.tiene("antes") && (!numero(e.attr_o("antes"), v) || v < 0 || v > 100))
                return q + "antes=\"" + e.attr_o("antes") + "\": es un tanto por ciento, de 0 a 100";
            if (e.tiene("para") && !uno_de(e.attr_o("para"), {"si", "no"})) return q + "para= es si o no";
            if (tipo == "patron") {
                // Cada uno NOMBRE=0, NOMBRE=1, NOMBRE=X o dly=TIEMPO
                std::string pt = e.attr_o("patron"), t;
                for (char& c : pt) if (c == ',' || c == ';' || c == '\t') c = ' ';
                pt += ' ';
                for (char c : pt) {
                    if (c != ' ') { t.push_back(c); continue; }
                    if (t.empty()) continue;
                    const size_t i = t.rfind('=');
                    const std::string n = i == std::string::npos ? "" : t.substr(0, i), x = i == std::string::npos ? "" : t.substr(i + 1);
                    if (n == "dly" ? !es_tiempo(x) : (n.empty() || (x != "0" && x != "1" && x != "X" && x != "x")))
                        return q + "patron=: \"" + t + "\" no se entiende; cada uno, NOMBRE=0, NOMBRE=1 o NOMBRE=X";
                    t.clear();
                }
            }
            a.elementos.push_back(el);
        } else {
            return q + "elemento desconocido dentro de <analizador>; lo que va aqui: <sonda>, "
                       "<decodificador> y <disparo>";
        }
    }
    return std::string();
}

// Rellena `nl` a partir del árbol ya analizado. Devuelve "" si todo bien, o el
// primer problema con su línea. `cx` dice si la placa es una de un <sistema>.
// En `ilus`, si se pide, lo que la placa dice de su dibujo: el fichero tal
// como lo escribe y la tabla de enlaces. La ruta la resuelve quien sabe dónde
// está la placa.
inline std::string netlist_desde_xml(Netlist& nl, const XmlNodo& raiz,
                                     std::string* nombre_placa = nullptr,
                                     ContextoPlaca cx = ContextoPlaca(),
                                     Ilustracion* ilus = nullptr) {
    char pos[48];
    auto donde = [&](const XmlNodo& n) {
        std::snprintf(pos, sizeof pos, "linea %u: ", n.linea);
        return std::string(pos);
    };
    if (raiz.nombre != "placa")
        return donde(raiz) + "el elemento raiz es <" + raiz.nombre +
               ">, se esperaba <placa> o <sistema>";
    fija_nomenclatura_placa(raiz, cx);
    if (nombre_placa) *nombre_placa = raiz.attr_o("nombre", "placa");
    // Los atributos de la raíz: hasta el dibujo se aceptaba cualquiera y se
    // ignoraba en silencio, que es justo lo que hace que una errata no se vea
    // Una placa escrita DENTRO de un sistema dice ahí también dónde va en la
    // ventana; una de un fichero, en su <placa id> del sistema
    const bool dentro = cx.en_sistema() && raiz.tiene("id");
    for (const auto& a : raiz.attrs)
        if (a.first != "nombre" && a.first != "ilustracion" && a.first != "giro" &&
            a.first != "escala" && a.first != "lienzo" && a.first != "x" && a.first != "y" &&
            a.first != "revision" && !(dentro && a.first == "id"))
            return donde(raiz) + "<placa>: atributo desconocido: " + a.first +
                   " (lo que va aqui: nombre, ilustracion, giro, escala, lienzo y revision)";
    // La revisión que se monta: la de fuera, si la hay, o la suya
    const std::string rev = cx.revision.empty() ? raiz.attr_o("revision", "") : cx.revision;
    if (raiz.tiene("revision") && !revision_valida(raiz.attr_o("revision")))
        return donde(raiz) + "<placa>: revision=\"" + raiz.attr_o("revision") +
               "\" no vale: es una letra, de la A a la Z";
    if (!rev.empty()) {
        if (!revision_valida(rev))
            return donde(raiz) + "revision \"" + rev + "\" no vale: es una letra, de la A a la Z";
        nl.pon_revision(cx.id, rev);
    }
    Ilustracion il;
    il.declarada = raiz.attr_o("ilustracion", "");
    if (raiz.tiene("ilustracion") && il.declarada.empty())
        return donde(raiz) + "<placa>: ilustracion vacia";
    if (raiz.tiene("giro")) {
        const std::string e = lee_giro(raiz.attr_o("giro"), il.giro);
        if (!e.empty()) return donde(raiz) + "<placa>: " + e;
    }
    {
        const std::string e = lee_colocacion(raiz, il, dentro);
        if (!e.empty()) return donde(raiz) + "<placa>: " + e;
    }
    // El lienzo es de lo que se enseña entero: una placa suelta o el sistema.
    // El de una placa leída desde un sistema no cuenta -manda el del sistema-
    if (raiz.tiene("lienzo")) {
        if (dentro)
            return donde(raiz) + "<placa id>: el lienzo es del <sistema>, no de una placa";
        LienzoVentana l;
        const std::string e = lee_lienzo(raiz.attr_o("lienzo"), l);
        if (!e.empty()) return donde(raiz) + "<placa>: " + e;
        if (!cx.en_sistema()) nl.pon_lienzo(l);
    }
    std::string eq;
    // El nombre local de algo de la placa: un id (no lleva barra) ...
    auto id_de = [&](const std::string& id) -> std::string {
        if (!cx.en_sistema()) return id;
        if (id.find('/') != std::string::npos) {
            eq = "'" + id + "' lleva '/', y un identificador de la placa no puede";
            return std::string();
        }
        return cx.id + "/" + id;
    };
    // ... o un nodo, con las reglas de `cualifica`
    // `cx.mcus` -los chips de ESTA placa, que deciden qué es `PA5`- lo
    // rellena quien llama, antes, porque también lo necesita después.
    auto nodo_de = [&](const std::string& n) { return cualifica(cx, n, eq); };

    // Pasada cero: los MCUs. Van antes que los nodos porque son quienes los
    // aportan: sin saber cuántos hay no se puede decidir si `PD12` designa un
    // pin concreto o es ambiguo.
    for (const XmlNodo& h : raiz.hijos) {
        if (h.nombre != "mcu") continue;
        if (!h.tiene("tipo")) return donde(h) + "<mcu> sin atributo tipo";
        if (!h.tiene("id"))   return donde(h) + "<mcu> sin atributo id";
        DeclMcu m;
        m.tipo = h.attr_o("tipo");
        m.id   = id_de(h.attr_o("id"));
        if (!eq.empty()) return donde(h) + eq;
        for (const auto& a : h.attrs) {
            if (a.first == "tipo" || a.first == "id") continue;
            if      (a.first == "firmware")   m.firmware   = a.second;
            // `dm` es `dap` con el nombre que tiene en un RISC-V: el stub
            // interno pegado a su Debug Module (E0.8). Se normaliza al leer.
            else if (a.first == "depuracion") m.depuracion = (a.second == "dm") ? "dap" : a.second;
            else if (a.first == "rom")        m.rom        = a.second;
            else if (a.first == "tlv")        m.tlv        = a.second;
            else if (a.first == "bsl")        m.bsl        = a.second;
            else if (a.first == "eth")        m.eth        = a.second;
            else if (a.first == "usb")        m.usb        = a.second;
            else if (a.first == "jtag")       m.jtag       = a.second;
            else if (a.first == "hfxt")       m.hfxt       = a.second;
            else if (a.first == "contenido")  m.contenido  = a.second;
            else if (a.first == "puerto_gdb") {
                const long v = std::atol(a.second.c_str());
                if (v < 0 || v > 65535)
                    return donde(h) + "<mcu id=\"" + m.id + "\">: puerto_gdb "
                           "fuera de rango: " + a.second;
                m.puerto_gdb = unsigned(v);
            } else {
                return donde(h) + "<mcu id=\"" + m.id +
                       "\">: atributo desconocido: " + a.first;
            }
        }
        if (!h.hijos.empty())
            return donde(h) + "<mcu id=\"" + m.id + "\">: un MCU no lleva hijos; "
                   "sus pines existen sin declararlos";
        nl.add_mcu(m);
    }

    // Primera pasada: los nodos. Tienen que estar antes de que nadie los
    // mencione, igual que en el modelo.
    for (const XmlNodo& h : raiz.hijos) {
        if (h.nombre != "nodo") continue;
        if (!h.tiene("id")) return donde(h) + "<nodo> sin atributo id";
        const std::string id = h.attr_o("id");
        const std::string ex = h.attr_o("externo", "no");
        const std::string bs = h.attr_o("bus", "no");
        const std::string un = h.attr_o("une", "");
        if (ex != "si" && ex != "no")
            return donde(h) + "<nodo id=\"" + id + "\">: externo debe ser si o no";
        if (bs != "si" && bs != "no")
            return donde(h) + "<nodo id=\"" + id + "\">: bus debe ser si o no";
        for (const auto& a : h.attrs)
            if (a.first != "id" && a.first != "externo" && a.first != "bus" &&
                a.first != "une")
                return donde(h) + "<nodo id=\"" + id + "\">: atributo desconocido: " +
                       a.first;
        const std::string qid = nodo_de(id);
        if (!eq.empty()) return donde(h) + "<nodo>: " + eq;
        nl.nodo_declarado(qid);
        // En una placa SIN MCU de un sistema, todo nodo es de la placa: el
        // mismo criterio que una placa suelta sin MCU (Netlist::pon_sin_mcu).
        if (ex == "si" || (cx.en_sistema() && cx.mcus.empty())) nl.nodo_externo(qid);
        if (bs == "si") nl.nodo_bus(qid);
        // `une` es la lista de pads que SON este nodo, separados por espacios.
        // No es una conexión más: dice que esos pads no van a crear su propio
        // AnalogNet, y por eso hay que leerlo antes de construir el MCU. La
        // comprobación de que cada nombre es un pad de verdad la hace
        // `Netlist::valida()`; aquí solo se separa la lista.
        if (!un.empty()) {
            std::vector<std::string> pads;
            std::string t;
            for (size_t k = 0; k <= un.size(); ++k) {
                const char c = (k == un.size()) ? ' ' : un[k];
                if (c == ' ' || c == '\t' || c == '\n' || c == '\r') {
                    if (!t.empty()) { pads.push_back(t); t.clear(); }
                } else t.push_back(c);
            }
            if (pads.size() < 2)
                return donde(h) + "<nodo id=\"" + id + "\">: une necesita al menos "
                       "dos pads separados por espacios";
            for (std::string& pd : pads) {
                pd = nodo_de(pd);
                if (!eq.empty()) return donde(h) + "<nodo id=\"" + id + "\">: " + eq;
            }
            nl.nodo_une(qid, pads);         // implica externo: lo crea la placa
        }
    }

    // Segunda pasada: los componentes, EN ORDEN. El orden del fichero es el
    // orden de construccion, y de eso depende que una referencia funcione.
    for (const XmlNodo& h : raiz.hijos) {
        if (h.nombre == "nodo" || h.nombre == "mcu" || h.nombre == "ilustracion" ||
            h.nombre == "vista3d" || h.nombre == "build" || h.nombre == "analizador")
            continue;
        // UNA CADENA MECANICA (parts/cadena.h): `<transmision id cadena="M V">`
        // es una pieza Transmision cuyas referencias e0, e1... son las piezas
        // de cadena=, en su orden. Va en el mismo orden que los componentes,
        // detras de todos los que nombra, como cualquier referencia
        if (h.nombre == "transmision") {
            if (!h.tiene("id"))     return donde(h) + "<transmision> sin atributo id";
            if (!h.tiene("cadena")) return donde(h) + "<transmision> sin atributo cadena";
            for (const auto& a : h.attrs)
                if (a.first != "id" && a.first != "cadena")
                    return donde(h) + "<transmision>: atributo desconocido: " + a.first;
            if (!h.hijos.empty())
                return donde(h) + "<transmision> no lleva hijos: las piezas van en cadena=";
            const std::string id = id_de(h.attr_o("id"));
            if (!eq.empty()) return donde(h) + "<transmision>: " + eq;
            std::vector<std::string> piezas;
            {
                std::string t;
                const std::string ca = h.attr_o("cadena");
                for (size_t k = 0; k <= ca.size(); ++k) {
                    const char c = (k == ca.size()) ? ' ' : ca[k];
                    if (c == ' ' || c == '\t' || c == '\n' || c == '\r') {
                        if (!t.empty()) { piezas.push_back(t); t.clear(); }
                    } else t.push_back(c);
                }
            }
            if (piezas.empty())
                return donde(h) + "<transmision id=\"" + id + "\">: cadena= esta vacia; son "
                       "las piezas, separadas por espacios, del motor hacia la carga";
            Instancia& in = nl.add("Transmision", id.c_str());
            in.oculta();            // no es algo que se dibuje: es un eje
            for (size_t k = 0; k < piezas.size(); ++k) {
                for (size_t j = 0; j < k; ++j)
                    if (piezas[j] == piezas[k])
                        return donde(h) + "<transmision id=\"" + id + "\">: " + piezas[k] +
                               " esta dos veces en la cadena";
                const std::string q = id_de(piezas[k]);
                if (!eq.empty()) return donde(h) + "<transmision>: " + eq;
                in.ref(("e" + std::to_string(k)).c_str(), q);
            }
            continue;
        }
        if (h.nombre != "componente")
            return donde(h) + "elemento desconocido dentro de <placa>: <" +
                   h.nombre + ">";
        if (!h.tiene("tipo")) return donde(h) + "<componente> sin atributo tipo";
        if (!h.tiene("id"))   return donde(h) + "<componente> sin atributo id";
        const std::string tipo = h.attr_o("tipo");
        const std::string id   = id_de(h.attr_o("id"));
        if (!eq.empty()) return donde(h) + "<componente>: " + eq;
        // Un componente de otras revisiones de la PCB no se monta: ni se
        // declara, y su id queda libre para el de esta
        if (h.tiene("revision")) {
            if (rev.empty())
                return donde(h) + id + ": revision=\"" + h.attr_o("revision") + "\", y la placa "
                       "no dice cual es la suya (<placa revision=\"...\">)";
            bool casa = false;
            const std::string er = revision_casa(h.attr_o("revision"), rev, casa);
            if (!er.empty()) return donde(h) + id + ": " + er;
            if (!casa) continue;
        }

        Instancia& in = nl.add(tipo.c_str(), id.c_str());
        for (const auto& a : h.attrs) {
            if (a.first == "tipo" || a.first == "id") continue;
            if (a.first == "conectada") {
                if (a.second != "si" && a.second != "no")
                    return donde(h) + id + ": conectada debe ser si o no";
                if (a.second == "no") in.desconectada();
                continue;
            }
            if (a.first == "visible") {
                if (a.second != "si" && a.second != "no")
                    return donde(h) + id + ": visible debe ser si o no";
                if (a.second == "no") in.oculta();
                continue;
            }
            if (a.first == "revision") continue;    // ya mirada arriba
            // El fichero de su memoria no volatil: solo las que la tienen
            if (a.first == "contenido" && !es_memoria_nv(tipo))
                return donde(h) + id + ": contenido=\"" + a.second + "\": un " + tipo +
                       " no tiene memoria no volatil (la tienen los MCU, " + tipos_memoria_nv() + ")";
            in.par(a.first.c_str(), a.second);      // cualquier otro: parametro
        }
        for (const XmlNodo& c : h.hijos) {
            if (c.nombre == "pin") {
                if (!c.tiene("nombre") || !c.tiene("nodo"))
                    return donde(c) + id + ": <pin> necesita nombre y nodo";
                const std::string nd = nodo_de(c.attr_o("nodo"));
                if (!eq.empty()) return donde(c) + id + ": " + eq;
                in.pin(c.attr_o("nombre").c_str(), nd);
            } else if (c.nombre == "ref") {
                if (!c.tiene("nombre") || !c.tiene("componente"))
                    return donde(c) + id + ": <ref> necesita nombre y componente";
                const std::string rf = id_de(c.attr_o("componente"));
                if (!eq.empty()) return donde(c) + id + ": " + eq;
                in.ref(c.attr_o("nombre").c_str(), rf);
            } else if (c.nombre == "retardo") {
                // Los que declara la ficha del tipo (Ayuda::hijo); si el tipo
                // no lo admite, lo dice Netlist::valida, que conoce la ficha
                std::map<std::string, std::string> at(c.attrs.begin(), c.attrs.end());
                in.hijo(c.nombre.c_str(), at);
            } else {
                return donde(c) + id + ": elemento desconocido dentro de " +
                       "<componente>: <" + c.nombre + ">";
            }
        }
    }

    // Tercera pasada: la tabla de enlaces del dibujo, con las piezas ya
    // declaradas. Una pieza que no existe es un error de la placa, como
    // cualquier otra referencia rota.
    bool hay_tabla = false;
    for (const XmlNodo& h : raiz.hijos) {
        if (h.nombre != "ilustracion") continue;
        if (hay_tabla) return donde(h) + "<ilustracion> repetida: una tabla por placa";
        hay_tabla = true;
        if (!h.attrs.empty())
            return donde(h) + "<ilustracion> no lleva atributos: el fichero se dice en "
                   "<placa ilustracion=\"...\">";
        for (const XmlNodo& e : h.hijos) {
            if (e.nombre != "enlace")
                return donde(e) + "dentro de <ilustracion> solo va <enlace>, no <" +
                       e.nombre + ">";
            for (const auto& a : e.attrs)
                if (a.first != "pieza" && a.first != "elemento" && a.first != "efecto" &&
                    a.first != "observable" && a.first != "vector")
                    return donde(e) + "<enlace>: atributo desconocido: " + a.first;
            if (!e.tiene("pieza") || !e.tiene("elemento"))
                return donde(e) + "<enlace> necesita pieza= y elemento=";
            EnlaceIlustracion en;
            en.pieza = e.attr_o("pieza");
            en.elemento = e.attr_o("elemento");
            en.efecto = e.attr_o("efecto", "");
            // observable= dice cual mueve el giro o el angulo, o cuales
            // ensena un display, uno por fila; la ventana comprueba que la
            // pieza los tenga y, si no, lo dice
            en.observable = e.attr_o("observable", "");
            // Una pantalla que se mueve -la imagen de la pieza mecanizada de
            // una fresadora, que va con la mesa- se traslada como `desplaza`
            const bool traslada = en.efecto == "desplaza" ||
                                  (en.efecto == "pantalla" && !en.observable.empty());
            if (!en.observable.empty() && en.efecto != "giro" && en.efecto != "angulo" &&
                en.efecto != "display" && !traslada)
                return donde(e) + "<enlace pieza=\"" + en.pieza + "\">: observable= solo vale con "
                       "efecto=\"giro\", \"angulo\", \"display\", \"desplaza\" o \"pantalla\"";
            if (en.efecto != "display" && !traslada &&
                en.observable.find_first_of(" \t") != std::string::npos)
                return donde(e) + "<enlace pieza=\"" + en.pieza + "\">: con efecto=\"" +
                       en.efecto + "\", observable= es uno solo; varios solo con "
                       "efecto=\"display\" o \"desplaza\"";
            if (!en.efecto.empty() && en.efecto != "brillo" && en.efecto != "hundido" &&
                en.efecto != "giro" && en.efecto != "pantalla" && en.efecto != "angulo" &&
                en.efecto != "display" && en.efecto != "desplaza" && en.efecto != "ninguno")
                return donde(e) + "<enlace pieza=\"" + en.pieza + "\">: efecto '" +
                       en.efecto + "' desconocido (brillo, hundido, giro, pantalla, " +
                       "angulo, display, desplaza o ninguno)";
            // `desplaza` (doc/analisis_cnc.md §9): traslada el elemento, cada
            // observable por su vector, en unidades del dibujo por unidad del
            // observable -dos numeros por observable, x e y-. Los dos hacen
            // falta, y casan
            en.vector = e.attr_o("vector", "");
            if (e.tiene("vector") && en.efecto != "desplaza" && en.efecto != "pantalla")
                return donde(e) + "<enlace pieza=\"" + en.pieza + "\">: vector= solo vale con "
                       "efecto=\"desplaza\" o \"pantalla\"";
            if (traslada || (en.efecto == "pantalla" && e.tiene("vector"))) {
                std::vector<double> v;
                size_t n_obs = 0;
                {
                    bool en_palabra = false;
                    for (char c : en.observable) {
                        const bool blanco = c == ' ' || c == '\t' || c == '\n' || c == '\r';
                        if (!blanco && !en_palabra) ++n_obs;
                        en_palabra = !blanco;
                    }
                }
                if (!n_obs || en.vector.empty())
                    return donde(e) + "<enlace pieza=\"" + en.pieza + "\">: efecto=\"" +
                           en.efecto + "\" necesita observable= -uno o varios- y vector=, dos "
                           "numeros por observable: lo que se mueve el elemento, en x y en y, "
                           "por unidad";
                if (!lee_numeros(en.vector, v) || v.size() != 2 * n_obs)
                    return donde(e) + "<enlace pieza=\"" + en.pieza + "\">: vector=\"" + en.vector +
                           "\" no vale: son " + std::to_string(2 * n_obs) + " numeros, x e y "
                           "por cada observable";
            }
            const std::string q = id_de(en.pieza);
            if (!eq.empty()) return donde(e) + "<enlace>: " + eq;
            if (!nl.busca(q))
                return donde(e) + "<enlace>: la placa no tiene ninguna pieza '" + en.pieza +
                       "'";
            for (const EnlaceIlustracion& o : il.enlaces)
                if (o.pieza == en.pieza)
                    return donde(e) + "<enlace>: la pieza '" + en.pieza +
                           "' ya esta en la tabla";
            il.enlaces.push_back(en);
        }
    }
    // Cuarta pasada: la vista 3D (F8 de doc/analisis_cnc.md), también con las
    // piezas ya declaradas
    for (const XmlNodo& h : raiz.hijos) {
        if (h.nombre != "vista3d") continue;
        if (il.vista3d.hay) return donde(h) + "<vista3d> repetida: una por placa";
        const std::string e =
            lee_vista3d(nl, h, cx.en_sistema() ? cx.id + "/" : std::string(), il.vista3d);
        if (!e.empty()) return e;
    }
    // Quinta: lo de mcu-sim-build (B7 de doc/analisis_build.md). Se comprueba
    // y no se guarda: ver lee_build
    bool hay_build = false;
    for (const XmlNodo& h : raiz.hijos) {
        if (h.nombre != "build") continue;
        if (hay_build) return donde(h) + "<build> repetido: uno por placa";
        hay_build = true;
        if (dentro)
            return donde(h) + "<build> en una placa escrita dentro de un <sistema>: esa "
                   "placa la edita el sistema, y lo suyo va en el <build> del sistema";
        // Las referencias, solo en una placa suelta: en una de un sistema las
        // dice su propio --valida
        std::function<bool(const std::string&)> existe;
        if (!cx.en_sistema())
            existe = [&nl](const std::string& id) {
                if (nl.busca(id)) return true;
                for (const DeclMcu& m : nl.mcus()) if (m.id == id) return true;
                return false;
            };
        std::vector<std::string> av;
        const std::string e = lee_build(h, false, existe, nullptr, &av);
        if (!e.empty()) return e;
        for (const std::string& a : av) nl.pon_aviso_build(a);
    }
    // Sexta: el analizador lógico (fase G). En una placa de un sistema se
    // comprueba y no se usa: vale el del sistema, con los nombres cualificados
    bool hay_an = false;
    for (const XmlNodo& h : raiz.hijos) {
        if (h.nombre != "analizador") continue;
        if (hay_an) return donde(h) + "<analizador> repetido: uno por placa";
        hay_an = true;
        AnalizadorPlaca an;
        const std::string e = lee_analizador(h, an);
        if (!e.empty()) return e;
        if (!cx.en_sistema()) nl.pon_analizador(an);
    }
    if (ilus) *ilus = il;
    return std::string();
}

// Dónde está un fichero que una placa nombra: relativo a su carpeta, salvo
// que sea absoluto
inline std::string junto_a(const std::string& carpeta, const std::string& f);
// El SVG que se llama como la placa: `placas/nucleo.xml` -> `placas/nucleo.svg`
inline std::string svg_hermano(const std::string& ruta_xml) {
    std::string r = ruta_xml;
    const size_t b = r.find_last_of("/\\");
    const size_t p = r.rfind('.');
    if (p != std::string::npos && (b == std::string::npos || p > b)) r.erase(p);
    return r + ".svg";
}

// Lee un fichero entero. El error, si lo hay, ya lleva fichero y línea.
inline std::string netlist_desde_fichero(Netlist& nl, const std::string& ruta,
                                         std::string* nombre_placa = nullptr) {
    XmlLector lx;
    if (!lx.parse_fichero(ruta)) return lx.error();
    Ilustracion il;
    const std::string e = netlist_desde_xml(nl, lx.raiz(), nombre_placa, ContextoPlaca(), &il);
    if (!e.empty()) return ruta + ": " + e;
    std::string carpeta;
    const size_t b = ruta.find_last_of("/\\");
    if (b != std::string::npos) carpeta = ruta.substr(0, b + 1);
    il.ruta = il.declarada.empty() ? svg_hermano(ruta) : junto_a(carpeta, il.declarada);
    nl.pon_ilustracion(il);
    return std::string();
}

inline std::string netlist_desde_texto(Netlist& nl, const std::string& texto,
                                       std::string* nombre_placa = nullptr) {
    XmlLector lx;
    if (!lx.parse(texto)) return lx.error();
    Ilustracion il;
    const std::string e = netlist_desde_xml(nl, lx.raiz(), nombre_placa, ContextoPlaca(), &il);
    il.ruta = il.declarada;              // sin fichero, respecto a donde se esté
    nl.pon_ilustracion(il);
    return e;
}

// ---------------------------------------------------------------------------
// UN <sistema>: varias placas y cómo se enchufan.
//
//   <sistema nombre="nucleo-y-shield">
//     <placa id="A" fichero="nucleo_f446re.xml"/>     una placa, de su fichero
//     <placa id="B" nombre="shield"> ... </placa>     u otra, escrita aquí
//     <acopla a="A/CN9" b="B/J1"/>                    dos conectores enchufados
//     <acopla a="A/CN5" b="B/J2" espejo="si"/>        cara a cara
//     <acopla a="A/J1" b="B/J1" giro="180"/>          una placa, desde abajo: la
//                                                     union de pines, girada 180
//     <acopla a="Z/ZIF" b="U/J1" primer_pin="1"/>     de distinto tamano: el 1
//                                                     del pequeno, en ese pin
//     <hilo a="A/CN10.3" b="B/J3.5"/>                 un cable, pin a pin
//     <mcu ref="A/u0" firmware="demo.bin"/>           lo que el montaje decide
//   </sistema>
//
// LAS PLACAS NO SABEN DÓNDE LAS ENCHUFAN: el fichero de una Nucleo sirve igual
// sola que con cualquier shield encima, y por eso lo que une una placa con
// otra se dice aquí y no dentro de ninguna. Un fichero se resuelve respecto a
// la carpeta del sistema. Lo que el sistema puede cambiar de una placa es, de
// momento, lo de sus chips -firmware, depuración, puerto de GDB-: el montaje
// decide qué programa corre, la placa no.
//
// Leer el sistema APLANA: sale un único `Netlist` con todo lo de todas las
// placas cualificado (`A/LD2`), y los acoples y los hilos apuntados para que
// `resuelve_alias()` los convierta en nodos. Ese es el punto de diseño: del
// lector en adelante, nadie sabe que hay placas.
// ---------------------------------------------------------------------------
inline bool id_de_placa_valido(const std::string& id) {
    if (id.empty()) return false;
    for (char c : id)
        if (!((c >= 'A' && c <= 'Z') || (c >= 'a' && c <= 'z') ||
              (c >= '0' && c <= '9') || c == '_' || c == '-'))
            return false;
    return true;
}

inline std::string carpeta_de(const std::string& ruta) {
    const size_t p = ruta.find_last_of("/\\");
    return p == std::string::npos ? std::string() : ruta.substr(0, p + 1);
}
inline bool ruta_absoluta(const std::string& r) {
    return !r.empty() && (r[0] == '/' || r[0] == '\\' ||
                          (r.size() > 1 && r[1] == ':'));
}
inline std::string junto_a(const std::string& carpeta, const std::string& f) {
    return ruta_absoluta(f) ? f : carpeta + f;
}

// ---------------------------------------------------------------------------
// LAS CARPETAS DE BÚSQUEDA de placas y sistemas: `--buscar CARPETA`
// (repetible) y, detrás, las de la variable de entorno MCU_SIM_BUSCAR
// (separadas por ';' en Windows y por ':' en los demás). Para tener un
// catálogo propio de placas y sistemas que nombra las de `mcu-sim` -o las de
// otro catálogo- POR SU NOMBRE, sin una ruta en el XML.
//
// Un `fichero=` relativo de un <placa> de un sistema, y la placa que se le
// da a `mcu-sim` si no está donde se dice, se buscan:
//   1. en la carpeta del sistema (para la placa de la línea de órdenes, el
//      directorio actual): lo de siempre, así que lo que ya funcionaba sigue;
//   2. en cada carpeta de la lista, EN SU ORDEN: con dos ficheros del mismo
//      nombre, vale el de la primera carpeta que lo tenga.
// Sin `.xml` al final, se prueba también con él (`fichero="nucleo_f446re"`).
// Una ruta absoluta va tal cual.
// ---------------------------------------------------------------------------
struct CarpetasBusqueda {
    std::vector<std::string> carpetas;     // las de --buscar, en orden
    bool entorno_leido = false;
    static CarpetasBusqueda& g() {
        static CarpetasBusqueda c;
        return c;
    }
    // Las de --buscar y, detrás, las de MCU_SIM_BUSCAR
    std::vector<std::string> todas() {
        std::vector<std::string> r = carpetas;
        if (const char* v = std::getenv("MCU_SIM_BUSCAR")) {
#ifdef _WIN32
            const char sep = ';';
#else
            const char sep = ':';
#endif
            std::string w;
            const std::string t = std::string(v) + sep;
            for (char c : t) {
                if (c != sep) { w.push_back(c); continue; }
                if (!w.empty() && std::find(r.begin(), r.end(), w) == r.end()) r.push_back(w);
                w.clear();
            }
        }
        return r;
    }
};

inline bool hay_fichero(const std::string& r) {
    std::FILE* f = std::fopen(r.c_str(), "rb");
    if (!f) return false;
    std::fclose(f);
    return true;
}

inline std::string con_barra(const std::string& c) {
    if (c.empty()) return c;
    const char u = c.back();
    return (u == '/' || u == '\\') ? c : c + "/";
}

// `f`, como va en el XML; `carpeta`, la del sistema (con su barra) o "" para
// el directorio actual. La ruta del primero que exista; si no hay ninguno, ""
// y en `buscadas` dónde se miró
inline std::string busca_placa(const std::string& f, const std::string& carpeta,
                               std::vector<std::string>* buscadas = nullptr) {
    std::vector<std::string> nombres{f};
    if (f.size() < 4 || f.compare(f.size() - 4, 4, ".xml") != 0) nombres.push_back(f + ".xml");
    if (ruta_absoluta(f)) {
        for (const std::string& n : nombres)
            if (hay_fichero(n)) return n;
        if (buscadas) buscadas->push_back(f);
        return std::string();
    }
    std::vector<std::string> sitios{carpeta};
    for (const std::string& c : CarpetasBusqueda::g().todas()) sitios.push_back(con_barra(c));
    for (const std::string& c : sitios) {
        for (const std::string& n : nombres)
            if (hay_fichero(c + n)) return c + n;
        if (buscadas) buscadas->push_back(c.empty() ? std::string("el directorio actual") : c);
    }
    return std::string();
}

inline std::string donde_se_busco(const std::vector<std::string>& b) {
    std::string r;
    for (size_t i = 0; i < b.size(); ++i) r += (i ? ", " : "") + b[i];
    return r;
}

inline std::string sistema_desde_xml(Netlist& nl, const XmlNodo& raiz,
                                     const std::string& carpeta,
                                     std::string* nombre = nullptr,
                                     const std::string& revision_omision = std::string()) {
    char pos[48];
    auto donde = [&](const XmlNodo& n) {
        std::snprintf(pos, sizeof pos, "linea %u: ", n.linea);
        return std::string(pos);
    };
    if (nombre) *nombre = raiz.attr_o("nombre", "sistema");
    // Las nomenclaturas de las placas se van sumando, una por placa, con su
    // prefijo cualificado (`A/u0`). Se empieza de cero aquí. [T0]
    ContextoNomenclatura::g().limpia();
    for (const auto& a : raiz.attrs)
        if (a.first != "nombre" && a.first != "lienzo")
            return donde(raiz) + "<sistema>: atributo desconocido: " + a.first;
    if (raiz.tiene("lienzo")) {
        LienzoVentana l;
        const std::string e = lee_lienzo(raiz.attr_o("lienzo"), l);
        if (!e.empty()) return donde(raiz) + "<sistema>: " + e;
        nl.pon_lienzo(l);
    }
    std::vector<PlacaDeSistema> placas;
    std::map<std::string, ContextoPlaca> contexto;

    // Primero TODAS las placas: un acople o un hilo pueden nombrar cualquiera
    for (const XmlNodo& h : raiz.hijos) {
        if (h.nombre != "placa") continue;
        const std::string id = h.attr_o("id");
        if (!h.tiene("id")) return donde(h) + "<placa> sin atributo id dentro de un <sistema>";
        if (!id_de_placa_valido(id))
            return donde(h) + "<placa id=\"" + id + "\">: el id de una placa son letras, "
                   "cifras, '_' o '-' (ni '/', que separa la placa del nombre, ni '.')";
        if (contexto.count(id)) return donde(h) + "<placa id=\"" + id + "\">: id repetido";
        PlacaDeSistema ps;
        ps.id = id;
        ContextoPlaca cx;
        cx.id = id;
        std::string e;
        if (h.tiene("fichero")) {
            if (!h.hijos.empty())
                return donde(h) + "<placa id=\"" + id + "\">: o fichero=, o la placa "
                       "escrita dentro; las dos cosas no";
            for (const auto& a : h.attrs)
                if (a.first != "id" && a.first != "fichero" && a.first != "ilustracion" &&
                    a.first != "giro" && a.first != "x" && a.first != "y" &&
                    a.first != "escala" && a.first != "revision")
                    return donde(h) + "<placa id=\"" + id + "\" fichero=...>: atributo "
                           "desconocido: " + a.first + " (lo de la placa va en su fichero)";
            ps.fichero = h.attr_o("fichero");
            // La revisión que monta ESTE sistema, sobre la de la placa
            if (h.tiene("revision")) cx.revision = h.attr_o("revision");
            else cx.revision = revision_omision;
            // En la carpeta del sistema y, si no, en las de búsqueda, en su orden
            std::vector<std::string> buscadas;
            const std::string ruta = busca_placa(ps.fichero, carpeta, &buscadas);
            if (ruta.empty())
                return donde(h) + "<placa id=\"" + id + "\" fichero=\"" + ps.fichero +
                       "\">: no esta; se ha buscado en " + donde_se_busco(buscadas) +
                       ". Las carpetas de busqueda se dan con --buscar CARPETA o en "
                       "MCU_SIM_BUSCAR";
            XmlLector lx;
            if (!lx.parse_fichero(ruta))
                return donde(h) + "<placa id=\"" + id + "\">: " + lx.error();
            if (lx.raiz().nombre == "sistema")
                return donde(h) + "<placa id=\"" + id + "\">: " + ruta + " es un <sistema>, "
                       "y un sistema dentro de otro todavia no se puede";
            for (const XmlNodo& m : lx.raiz().hijos)
                if (m.nombre == "mcu" && m.tiene("id")) cx.mcus.push_back(m.attr_o("id"));
            e = netlist_desde_xml(nl, lx.raiz(), &ps.nombre, cx, &ps.ilustracion);
            if (!e.empty()) return "placa " + id + " (" + ruta + "): " + e;
            // El dibujo: el que diga el MONTAJE para esta placa -y entonces la
            // tabla de la placa, que es de SU dibujo, no vale-; si no, el que
            // diga la placa, junto a ella; si tampoco, el que se llame como ella
            Ilustracion& il = ps.ilustracion;
            if (h.tiene("ilustracion")) {
                il.declarada = h.attr_o("ilustracion");
                if (il.declarada.empty())
                    return donde(h) + "<placa id=\"" + id + "\">: ilustracion vacia";
                il.ruta = junto_a(carpeta, il.declarada);
                il.enlaces.clear();
            } else if (!il.declarada.empty()) {
                il.ruta = junto_a(carpeta_de(ruta), il.declarada);
            } else {
                il.ruta = svg_hermano(ruta);
            }
            // Y el giro: el del MONTAJE, si lo dice, manda sobre el de la placa
            if (h.tiene("giro")) {
                const std::string eg = lee_giro(h.attr_o("giro"), il.giro);
                if (!eg.empty()) return donde(h) + "<placa id=\"" + id + "\">: " + eg;
            }
            // Y dónde va en la ventana, y a qué escala: del montaje también
            il.colocada = false;
            const std::string ec = lee_colocacion(h, il, true);
            if (!ec.empty()) return donde(h) + "<placa id=\"" + id + "\">: " + ec;
        } else {
            for (const XmlNodo& m : h.hijos)
                if (m.nombre == "mcu" && m.tiene("id")) cx.mcus.push_back(m.attr_o("id"));
            cx.revision = revision_omision;
            e = netlist_desde_xml(nl, h, &ps.nombre, cx, &ps.ilustracion);
            if (!e.empty()) return "placa " + id + ": " + e;
            // Escrita aquí, su dibujo es relativo al sistema, y solo si lo dice
            if (!ps.ilustracion.declarada.empty())
                ps.ilustracion.ruta = junto_a(carpeta, ps.ilustracion.declarada);
            if (!h.tiene("nombre")) ps.nombre = id;
        }
        contexto[id] = cx;
        placas.push_back(ps);
    }
    if (placas.empty()) return donde(raiz) + "un <sistema> sin ninguna <placa>";

    // `A/CN7` -> la placa A y su conector CN7; `A/PA5` -> el pad de A
    auto parte = [&](const std::string& s, std::string& placa,
                     std::string& resto) -> std::string {
        const size_t b = s.find('/');
        if (b == std::string::npos || b == 0 || b + 1 >= s.size())
            return "'" + s + "': se esperaba placa/nombre, por ejemplo A/CN7";
        placa = s.substr(0, b);
        resto = s.substr(b + 1);
        if (!contexto.count(placa)) {
            std::string l;
            for (const PlacaDeSistema& p : placas) l += (l.empty() ? "" : ", ") + p.id;
            return "'" + s + "': no hay ninguna placa '" + placa + "' (hay " + l + ")";
        }
        if (resto.find('/') != std::string::npos)
            return "'" + s + "': una sola barra, entre la placa y el nombre";
        return std::string();
    };
    std::vector<RutaLinea> rutas;
    std::vector<unsigned> lineas_ruta;
    const XmlNodo* build = nullptr;      // el <build> de mcu-sim-build, si lo hay
    for (const XmlNodo& h : raiz.hijos) {
        if (h.nombre == "placa") continue;
        if (h.nombre == "ruta") {
            // Plan §38 de mcu-sim-gui: una línea enrutada en tramos rectos
            for (const auto& a : h.attrs)
                if (a.first != "linea" && a.first != "eje" && a.first != "codos")
                    return donde(h) + "<ruta>: atributo desconocido: " + a.first;
            RutaLinea r;
            r.linea = h.attr_o("linea");
            if (r.linea.empty())
                return donde(h) + "<ruta> necesita linea=, como la nombra la ventana: \"hilo "
                       "A/P1.TX B/u0.PA3\" o \"acople A/J1 B/J1\"";
            const std::string eje = h.attr_o("eje", "h");
            if (eje != "h" && eje != "v")
                return donde(h) + "<ruta>: eje=\"" + eje + "\" no vale: h o v, el del primer "
                       "tramo";
            r.horizontal = eje == "h";
            if (!lee_numeros(h.attr_o("codos"), r.codos))
                return donde(h) + "<ruta>: codos=\"" + h.attr_o("codos") + "\": son numeros en "
                       "mm, separados por blancos";
            for (const RutaLinea& o : rutas)
                if (o.linea == r.linea)
                    return donde(h) + "<ruta linea=\"" + r.linea + "\">: repetida";
            rutas.push_back(r);
            lineas_ruta.push_back(h.linea);
            continue;
        }
        if (h.nombre == "acopla") {
            // Dos conectores con a= y b=, o los que sean -una pila PC/104- con
            // conectores="A/J1 B/J1 C/J1". Las dos formas no a la vez.
            for (const auto& a : h.attrs)
                if (a.first != "a" && a.first != "b" && a.first != "espejo" &&
                    a.first != "conectores" && a.first != "primer_pin" && a.first != "giro")
                    return donde(h) + "<acopla>: atributo desconocido: " + a.first;
            const bool lista = h.tiene("conectores");
            if (lista && (h.tiene("a") || h.tiene("b")))
                return donde(h) + "<acopla>: o a= y b=, o conectores=; las dos cosas no";
            if (!lista && (!h.tiene("a") || !h.tiene("b")))
                return donde(h) + "<acopla> necesita a= y b=, los dos conectores, o "
                       "conectores=\"A/J1 B/J1 C/J1\" para una pila";
            const std::string es = h.attr_o("espejo", "no");
            if (es != "si" && es != "no")
                return donde(h) + "<acopla>: espejo debe ser si o no";
            std::vector<std::string> nombres;
            if (lista) {
                const std::string l = h.attr_o("conectores");
                std::string t;
                for (size_t k = 0; k <= l.size(); ++k) {
                    const char c = k == l.size() ? ' ' : l[k];
                    if (c == ' ' || c == '\t' || c == '\n' || c == '\r' || c == ',') {
                        if (!t.empty()) { nombres.push_back(t); t.clear(); }
                    } else t.push_back(c);
                }
                if (nombres.size() < 2)
                    return donde(h) + "<acopla conectores=...>: hacen falta al menos dos, "
                           "separados por espacios";
            } else {
                nombres = {h.attr_o("a"), h.attr_o("b")};
            }
            std::vector<std::string> q;
            for (const std::string& n : nombres) {
                std::string pl, rs;
                const std::string e = parte(n, pl, rs);
                if (!e.empty()) return donde(h) + "<acopla>: " + e;
                q.push_back(pl + "/" + rs);
            }
            const std::string pp = h.attr_o("primer_pin");
            if (h.tiene("primer_pin") && pp.empty())
                return donde(h) + "<acopla>: primer_pin vacio; el pin del conector grande donde "
                       "cae el 1 del pequeno";
            if (!pp.empty() && lista)
                return donde(h) + "<acopla>: primer_pin es de un acople de dos conectores, con "
                       "a= y b=, no de una pila";
            const std::string gi = h.attr_o("giro", "0");
            if (gi != "0" && gi != "180")
                return donde(h) + "<acopla>: giro debe ser 0 (las dos placas se ven desde arriba) "
                       "o 180 (una se ve desde abajo)";
            if (gi == "180" && lista)
                return donde(h) + "<acopla>: giro=\"180\" es de un acople de dos conectores, con "
                       "a= y b=, no de una pila";
            nl.acopla(q, es == "si", pp, gi == "180");
        } else if (h.nombre == "hilo") {
            for (const auto& a : h.attrs)
                if (a.first != "a" && a.first != "b")
                    return donde(h) + "<hilo>: atributo desconocido: " + a.first;
            if (!h.tiene("a") || !h.tiene("b"))
                return donde(h) + "<hilo> necesita a= y b=, los dos nodos";
            std::string q[2];
            const char* lado[2] = {"a", "b"};
            for (int k = 0; k < 2; ++k) {
                std::string pl, rs;
                std::string e = parte(h.attr_o(lado[k]), pl, rs);
                if (e.empty()) q[k] = cualifica(contexto[pl], rs, e);
                if (!e.empty()) return donde(h) + "<hilo>: " + e;
            }
            nl.hilo(q[0], q[1]);
        } else if (h.nombre == "mcu") {
            if (!h.tiene("ref"))
                return donde(h) + "<mcu> dentro de un <sistema> lleva ref=\"placa/id\": "
                       "los chips se declaran en su placa";
            DeclMcu* m = nl.mcu_mut(h.attr_o("ref"));
            if (!m) return donde(h) + "<mcu ref=\"" + h.attr_o("ref") + "\">: no hay ningun "
                        "MCU con ese nombre (se escriben placa/id, como A/u0)";
            for (const auto& a : h.attrs) {
                if (a.first == "ref") continue;
                if      (a.first == "firmware")   m->firmware   = a.second;
                else if (a.first == "depuracion") m->depuracion = (a.second == "dm") ? "dap" : a.second;   // E0.8
                else if (a.first == "rom")        m->rom        = a.second;
                else if (a.first == "tlv")        m->tlv        = a.second;
                else if (a.first == "bsl")        m->bsl        = a.second;
                else if (a.first == "eth")        m->eth        = a.second;
                else if (a.first == "usb")        m->usb        = a.second;
                else if (a.first == "jtag")       m->jtag       = a.second;
                else if (a.first == "contenido")  m->contenido  = a.second;
                else if (a.first == "puerto_gdb") {
                    const long v = std::atol(a.second.c_str());
                    if (v < 0 || v > 65535)
                        return donde(h) + "<mcu ref=...>: puerto_gdb fuera de rango: " +
                               a.second;
                    m->puerto_gdb = unsigned(v);
                } else
                    return donde(h) + "<mcu ref=...>: atributo desconocido: " + a.first +
                           " (el tipo lo dice la placa, o --mcu)";
            }
        } else if (h.nombre == "memoria") {
            // El fichero de una memoria no volátil EN ESTE MONTAJE, sin tocar
            // la placa: el de un chip (`N/u0`) o el de una pieza (`N/U5`).
            // Manda sobre el `contenido` de la placa (common/memoria_nv.h)
            for (const auto& a : h.attrs)
                if (a.first != "ref" && a.first != "contenido")
                    return donde(h) + "<memoria>: atributo desconocido: " + a.first;
            if (!h.tiene("ref") || !h.tiene("contenido"))
                return donde(h) + "<memoria> necesita ref=\"placa/id\" -un MCU o una pieza- y "
                       "contenido=\"fichero.hex\"";
            std::string pl, rs;
            const std::string ep = parte(h.attr_o("ref"), pl, rs);
            if (!ep.empty()) return donde(h) + "<memoria>: " + ep;
            if (DeclMcu* m = nl.mcu_mut(pl + "/" + rs)) {
                m->contenido = h.attr_o("contenido");
            } else if (Instancia* im = nl.busca(pl + "/" + rs)) {
                if (!es_memoria_nv(im->tipo))
                    return donde(h) + "<memoria ref=\"" + h.attr_o("ref") + "\">: " + rs + " es un " +
                           im->tipo + ", que no tiene memoria no volatil (la tienen los MCU, " +
                           tipos_memoria_nv() + ")";
                im->params["contenido"] = h.attr_o("contenido");
            } else {
                return donde(h) + "<memoria ref=\"" + h.attr_o("ref") + "\">: la placa " + pl +
                       " no tiene ningun MCU ni pieza que se llame " + rs;
            }
        } else if (h.nombre == "jumper") {
            // Como esta puesto el puente de un Jumper de una placa EN ESTE
            // MONTAJE, sin tocar su fichero: la EDUMKII lleva su J5 al rojo
            // del RGB de fabrica, y un sistema que quiere la pantalla con luz
            // lo pasa a la retroiluminacion
            for (const auto& a : h.attrs)
                if (a.first != "ref" && a.first != "puente")
                    return donde(h) + "<jumper>: atributo desconocido: " + a.first;
            if (!h.tiene("ref") || !h.tiene("puente"))
                return donde(h) + "<jumper> necesita ref=\"placa/id\" y puente=\"A B\" (o \"no\")";
            std::string pl, rs;
            const std::string ep = parte(h.attr_o("ref"), pl, rs);
            if (!ep.empty()) return donde(h) + "<jumper>: " + ep;
            Instancia* ij = nl.busca(pl + "/" + rs);
            if (!ij || ij->tipo != "Jumper")
                return donde(h) + "<jumper ref=\"" + h.attr_o("ref") + "\">: la placa " + pl +
                       " no tiene ningun Jumper que se llame " + rs;
            ij->params["puente"] = h.attr_o("puente");
            GeomConector gj;
            const std::string eg = Netlist::geometria(*ij, gj);
            if (!eg.empty()) return donde(h) + "<jumper ref=\"" + h.attr_o("ref") + "\">: " + eg;
        } else if (h.nombre == "ref") {
            // Una pieza de una placa que mira a otra pieza de OTRA placa: la
            // pieza mecanizada de una fresadora y el motor de su cabezal, que
            // va en su propia placa. Lo que pide la pieza como <ref> en su
            // placa, aquí con el nombre cualificado. La pieza lo busca cuando
            // ya está todo montado: no importa cuál se construye antes
            for (const auto& a : h.attrs)
                if (a.first != "pieza" && a.first != "nombre" && a.first != "componente")
                    return donde(h) + "<ref>: atributo desconocido: " + a.first;
            if (!h.tiene("pieza") || !h.tiene("nombre") || !h.tiene("componente"))
                return donde(h) + "<ref> dentro de un <sistema> necesita pieza=\"placa/id\", "
                       "nombre=\"...\" y componente=\"placa/id\"";
            std::string q[2];
            const char* lado[2] = {"pieza", "componente"};
            for (int k = 0; k < 2; ++k) {
                std::string pl, rs;
                const std::string e = parte(h.attr_o(lado[k]), pl, rs);
                if (!e.empty()) return donde(h) + "<ref>: " + e;
                q[k] = pl + "/" + rs;
                if (!nl.busca(q[k]))
                    return donde(h) + "<ref " + lado[k] + "=\"" + h.attr_o(lado[k]) +
                           "\">: la placa " + pl + " no tiene ningun componente que se llame " + rs;
            }
            nl.busca(q[0])->ref_tardia(h.attr_o("nombre").c_str(), q[1]);
        } else if (h.nombre == "build") {
            // Lo de mcu-sim-build: se mira al final, con las lineas ya puestas
            if (build) return donde(h) + "<build> repetido: uno por sistema";
            build = &h;
        } else if (h.nombre == "analizador") {
            // El analizador lógico (fase G), con las sondas cualificadas
            if (nl.analizador().hay) return donde(h) + "<analizador> repetido: uno por sistema";
            AnalizadorPlaca an;
            const std::string e = lee_analizador(h, an);
            if (!e.empty()) return e;
            nl.pon_analizador(an);
        } else {
            return donde(h) + "elemento desconocido dentro de <sistema>: <" + h.nombre +
                   ">. Lo que va aqui: <placa>, <acopla>, <hilo>, <mcu ref>, <jumper ref>, "
                   "<memoria ref>, <ref pieza>, <ruta>, <build> y <analizador>";
        }
    }
    // Las rutas, de líneas que hay: ya están todos los acoples y los hilos
    const std::vector<std::string> lineas = nl.claves_lineas();
    for (size_t k = 0; k < rutas.size(); ++k)
        if (std::find(lineas.begin(), lineas.end(), rutas[k].linea) == lineas.end()) {
            std::string l;
            for (const std::string& x : lineas) l += (l.empty() ? "" : "; ") + x;
            std::snprintf(pos, sizeof pos, "linea %u: ", lineas_ruta[k]);
            return std::string(pos) + "<ruta linea=\"" + rutas[k].linea + "\">: no hay esa "
                   "linea. Las que hay: " + (l.empty() ? std::string("ninguna") : l);
        }
    nl.pon_rutas(rutas);
    nl.pon_placas(placas);
    if (build) {
        std::vector<std::string> av;
        const std::string e = lee_build(*build, true, nullptr, &lineas, &av);
        if (!e.empty()) return e;
        for (const std::string& a : av) nl.pon_aviso_build(a);
    }
    return std::string();
}

// Una placa o un sistema, segun lo que haya en el fichero.
// `revision`: la de `--revision`, para la placa o, en un sistema, para las que
// no digan la suya
inline std::string placa_o_sistema_desde_fichero(Netlist& nl, const std::string& ruta,
                                                 std::string* nombre = nullptr,
                                                 const std::string& revision = std::string()) {
    XmlLector lx;
    if (!lx.parse_fichero(ruta)) return lx.error();
    if (lx.raiz().nombre == "sistema") {
        const std::string e = sistema_desde_xml(nl, lx.raiz(), carpeta_de(ruta), nombre, revision);
        return e.empty() ? e : ruta + ": " + e;
    }
    Ilustracion il;
    ContextoPlaca cx;
    cx.revision = revision;
    const std::string e = netlist_desde_xml(nl, lx.raiz(), nombre, cx, &il);
    if (!e.empty()) return ruta + ": " + e;
    il.ruta = il.declarada.empty() ? svg_hermano(ruta) : junto_a(carpeta_de(ruta), il.declarada);
    nl.pon_ilustracion(il);
    return std::string();
}

} // namespace stm32
#endif // STM32_PARTS_NETLIST_XML_H
