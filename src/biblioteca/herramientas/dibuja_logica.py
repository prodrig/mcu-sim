#!/usr/bin/env python3
# =============================================================================
# dibuja_logica.py — Una PLACA POR CHIP de la serie 7400, con su dibujo
#
# Fase L2 de doc/analisis_logica_7400.md (§6). Por cada función de
# fuentes/ti/logica/funciones.xml y cada familia pedida, escribe en
# placas/logica/:
#
#   74hc00.xml   la placa: un Conector J1 de 2x7 en U (numeracion="dip"), las
#                patillas del DIP; un zocalo la recibe con <acopla primer_pin>.
#                Las 14 patillas -las del DIP, por su
#                número- y la pieza `Logica` U1 soldada a ellas. Sin
#                alimentación ni estímulos: es un chip, y se enchufa en un
#                <sistema> como cualquier módulo (§6.4);
#   74hc00.svg   su dibujo: la FUNCIÓN, no el encapsulado. Las puertas con su
#                símbolo de forma distintiva (ANSI/IEEE 91): AND, OR, XOR y
#                buffer, la burbuja de la negación, el glifo de Schmitt, el
#                rombo de la salida abierta y la habilitación de tres estados.
#                Las del nivel B (fase L4), un BLOQUE rectangular (al estilo de
#                IEC 60617-12): las entradas a la izquierda y las salidas a la
#                derecha, con su nombre dentro y la burbuja de las activas a
#                nivel bajo; las bidireccionales del 245, a los dos lados.
#                Las del nivel C (fase L5), lo mismo, con el triángulo del
#                reloj y, abajo, una CASILLA por bit del estado que se ve
#                (U1.SR0 ... del 595). Las del nivel D (fase L6), el mismo
#                bloque, con el rombo de las salidas abiertas (las a-g de un
#                47) y las de pull-up (el BI/RBO).
#
# La familia de la placa es la de cada función (familia_placa= en
# funciones.xml; por omisión HC): 74ls47.xml para los de TTL que solo hay en
# LS, cd4026b.xml para los de la serie 4000B, que se nombran como en sus
# hojas.
#
# Los ids del dibujo (§6.3), con el perfil de autor de mcu-sim-gui (SVG 1.2
# Tiny, geometría como atributo, milímetros; una unidad es 0,1 mm):
#
#   U1        el marco del chip: la pieza
#   U1.1A     el HILO de cada patilla con señal: un rectángulo fino, donde la
#             ventana pinta el nivel (efecto `nivel`, fase L3)
#   J1        el conector, y dentro J1.1 ... J1.14: la punta de cada hilo, y
#             las de VCC, GND y las NC abajo. Ahí engancha una <ruta>
#
# La familia no cambia el dibujo, solo el rótulo. Las placas se versionan, y
# no se editan a mano: se regeneran con `make biblioteca-logica`, y
# `--comprueba` (en `make biblioteca-comprueba`) dice si están al día.
#
#   python3 dibuja_logica.py [--familias HC,LS] [--comprueba] [CARPETA]
#
# Con --familias, todas las funciones en esas familias (no se versionan).
# =============================================================================
import os
import sys
import xml.dom.minidom as minidom

AQUI = os.path.dirname(os.path.abspath(__file__))
FUNCIONES = os.path.normpath(os.path.join(AQUI, "..", "fuentes", "ti", "logica", "funciones.xml"))
SALIDA = os.path.normpath(os.path.join(AQUI, "..", "..", "placas", "logica"))
FAMILIAS = None            # las que se versionan: la de cada funcion; otras, con --familias

TINTA = "#1d2733"
PAPEL = "#fbfaf6"
HILO = "#8a96a3"
SUAVE = "#5d6b7a"
ORO, ORO_B = "#d4ac0d", "#9a7d0a"

GROSOR = 3.0               # alto del rectángulo de un hilo
L_HILO = 70                # largo de un hilo
PASO = 26                  # separación entre entradas


def f(x):
    return ("%.1f" % x).rstrip("0").rstrip(".")


class Svg:
    def __init__(self, w, h, comentario):
        self.w, self.h, self.c, self.e = w, h, comentario, []
        self.pines = []

    def add(self, s):
        self.e.append(s)

    def text(self, x, y, t, size=12, fill=TINTA, anchor="start", bold=False):
        b = ' font-weight="bold"' if bold else ""
        an = ' text-anchor="%s"' % anchor if anchor != "start" else ""
        self.add('<text x="%s" y="%s" font-family="Arial" font-size="%s"%s fill="%s"%s>%s</text>'
                 % (f(x), f(y), f(size), b, fill, an, t))

    def hilo(self, id_, x0, y0, x1, y1):
        """Un hilo recto, horizontal o vertical, como rectángulo con id."""
        x, y = min(x0, x1), min(y0, y1)
        w, h = abs(x1 - x0), abs(y1 - y0)
        if h == 0:
            y, h = y - GROSOR / 2, GROSOR
        else:
            x, w = x - GROSOR / 2, GROSOR
        self.add('<rect id="%s" x="%s" y="%s" width="%s" height="%s" fill="%s"/>'
                 % (id_, f(x), f(y), f(w), f(h), HILO))

    def pin(self, n, x, y, lado):
        """La punta de un hilo: la patilla n del DIP, que va dentro de J1."""
        self.pines.append('<rect id="J1.%d" x="%s" y="%s" width="8" height="8" fill="%s" '
                          'stroke="%s" stroke-width="1"/>' % (n, f(x - 4), f(y - 4), ORO, ORO_B))
        if lado == "izq":
            self.text(x - 8, y + 4, str(n), 9, SUAVE, "end")
        elif lado == "der":
            self.text(x + 8, y + 4, str(n), 9, SUAVE)
        else:
            self.text(x, y - 8, str(n), 9, SUAVE, "middle")

    def texto(self):
        s = ['<?xml version="1.0" encoding="UTF-8"?>', "<!--", self.c.rstrip(), "-->",
             '<svg xmlns="http://www.w3.org/2000/svg" viewBox="0 0 %d %d" width="%smm" height="%smm">'
             % (self.w, self.h, f(self.w / 10), f(self.h / 10)),
             '  <rect x="0" y="0" width="%d" height="%d" fill="%s"/>' % (self.w, self.h, PAPEL)]
        s += ["  " + e for e in self.e]
        s.append('  <g id="J1">')
        s += ["    " + p for p in self.pines]
        s.append("  </g>")
        s.append("</svg>")
        return "\n".join(s) + "\n"


# --- Los símbolos ---------------------------------------------------------
def alto_puerta(n):
    return max(60, PASO * (n + 1))


def y_entradas(y, n, h):
    if n == 1:
        return [y + h / 2]
    m = 15 if n == 2 else (h - PASO * (n - 1)) / 2
    return [y + m + i * (h - 2 * m) / (n - 1) for i in range(n)]


def cuerpo(svg, forma, x, y, h):
    """Dibuja el cuerpo; devuelve (x de la salida, x del borde de entrada
    según y, x e y donde va el glifo de dentro)."""
    w = 60
    if forma == "and":
        svg.add('<path d="M%s %s H%s A%s %s 0 0 1 %s %s H%s Z" fill="#ffffff" stroke="%s" '
                'stroke-width="2.5"/>' % (f(x), f(y), f(x + w / 2), f(w / 2), f(h / 2),
                                          f(x + w / 2), f(y + h), f(x), TINTA))
        return x + w, (lambda yy: x), x + 28
    if forma in ("or", "xor"):
        c = 16
        svg.add('<path d="M%s %s Q%s %s %s %s Q%s %s %s %s Q%s %s %s %s Z" fill="#ffffff" '
                'stroke="%s" stroke-width="2.5"/>'
                % (f(x), f(y), f(x + 0.6 * w), f(y), f(x + w), f(y + h / 2),
                   f(x + 0.6 * w), f(y + h), f(x), f(y + h), f(x + c), f(y + h / 2),
                   f(x), f(y), TINTA))

        def borde(yy):
            t = (yy - y) / h
            return x + 2 * t * (1 - t) * c
        if forma == "xor":
            svg.add('<path d="M%s %s Q%s %s %s %s" fill="none" stroke="%s" stroke-width="2.5"/>'
                    % (f(x - 9), f(y), f(x - 9 + c), f(y + h / 2), f(x - 9), f(y + h), TINTA))
            return x + w, (lambda yy: borde(yy) - 9), x + 32
        return x + w, borde, x + 32
    # buffer e inversor: un triángulo
    svg.add('<path d="M%s %s L%s %s L%s %s Z" fill="#ffffff" stroke="%s" stroke-width="2.5"/>'
            % (f(x), f(y), f(x + 52), f(y + h / 2), f(x), f(y + h), TINTA))
    return x + 52, (lambda yy: x), x + 18


def schmitt(svg, cx, cy):
    svg.add('<path d="M%s %s H%s V%s M%s %s V%s H%s" fill="none" stroke="%s" stroke-width="1.5"/>'
            % (f(cx - 9), f(cy + 5), f(cx + 3), f(cy - 5), f(cx - 3), f(cy + 5), f(cy - 5),
               f(cx + 9), TINTA))


def abierta(svg, cx, cy):
    svg.add('<path d="M%s %s L%s %s L%s %s L%s %s Z M%s %s H%s" fill="none" stroke="%s" '
            'stroke-width="1.3"/>' % (f(cx), f(cy - 6), f(cx + 6), f(cy), f(cx), f(cy + 6),
                                      f(cx - 6), f(cy), f(cx - 6), f(cy + 6), f(cx + 6), TINTA))


def burbuja(svg, cx, cy):
    svg.add('<circle cx="%s" cy="%s" r="5.5" fill="#ffffff" stroke="%s" stroke-width="2.2"/>'
            % (f(cx), f(cy), TINTA))


FORMA = {"and": ("and", False), "nand": ("and", True), "or": ("or", False),
         "nor": ("or", True), "xor": ("xor", False), "buf": ("buf", False), "not": ("buf", True)}


def puerta(svg, fun, g, x, y):
    forma, neg = FORMA[g["tipo"]]
    ent = g["entradas"]
    h = alto_puerta(len(ent))
    xs, borde, xg = cuerpo(svg, forma, x, y, h)
    for (nom, pat), yy in zip(ent, y_entradas(y, len(ent), h)):
        x0 = x - L_HILO
        svg.hilo("U1.%s" % nom, x0, yy, borde(yy), yy)
        svg.text(x0 + 2, yy + 14, nom, 10, SUAVE)
        svg.pin(pat, x0, yy, "izq")
    cy = y + h / 2
    if neg:
        burbuja(svg, xs + 5.5, cy)
        xs += 11
    if fun["schmitt"]:
        schmitt(svg, xg, cy)
    if fun["abierta"]:
        abierta(svg, xs - (37 if neg else 26), cy)
    if g["oe"]:
        # La habilitación entra por arriba, hasta el lado de arriba del
        # triángulo; activa a nivel bajo, con su burbuja
        nom, pat = g["oe"]
        xm = x + 26
        ytop = y + h / 2 - 26 * (h / 2) / 52
        y0 = y - 45
        fin = ytop - (11 if g["oe_bajo"] else 0)
        svg.hilo("U1.%s" % nom, xm, y0, xm, fin)
        if g["oe_bajo"]:
            burbuja(svg, xm, ytop - 5.5)
        svg.text(xm + 7, y0 + 12, nom, 10, SUAVE)
        svg.pin(pat, xm, y0, "arr")
    nom, pat = g["salida"]
    svg.hilo("U1.%s" % nom, xs, cy, xs + L_HILO, cy)
    svg.text(xs + L_HILO - 2, cy + 14, nom, 10, SUAVE, "end")
    svg.pin(pat, xs + L_HILO, cy, "der")


# --- Las funciones ----------------------------------------------------------
def pin(t):
    n, p = t.split(":")
    return n, int(p)


def funciones():
    d = minidom.parse(FUNCIONES)
    out = []
    for fn in d.getElementsByTagName("funcion"):
        if fn.getAttribute("nivel") in ("B", "C"):
            izq, der, casillas, relojes = [], [], [], set()
            for e in fn.childNodes:
                if e.nodeType != e.ELEMENT_NODE:
                    continue
                if e.tagName in ("biestable", "cerrojo") and e.getAttribute("observable") == "si":
                    casillas.append(e.getAttribute("nombre"))
                if e.tagName not in ("entrada", "salida"):
                    continue
                x = (e.getAttribute("nombre"), int(e.getAttribute("patilla")),
                     e.getAttribute("activa") == "baja", e.tagName == "salida",
                     e.getAttribute("habilita") != "" and not e.getAttribute("pullup"),
                     e.getAttribute("abierta") == "si" or bool(e.getAttribute("pullup")))
                if e.getAttribute("reloj") == "si":
                    relojes.add(x[0])
                lado = e.getAttribute("lado") or ("izq" if e.tagName == "entrada" else "der")
                (izq if lado == "izq" else der).append(x)
            out.append(dict(ref=fn.getAttribute("ref"), titulo=fn.getAttribute("titulo"),
                            patillas=int(fn.getAttribute("patillas")), vcc=int(fn.getAttribute("vcc")),
                            gnd=int(fn.getAttribute("gnd")), hoja=fn.getAttribute("hoja"),
                            nc=[int(x) for x in fn.getAttribute("nc").split()],
                            abierta=False, schmitt=False, puertas=[], izq=izq, der=der,
                            casillas=casillas, relojes=relojes,
                            familia=fn.getAttribute("familia_placa") or "HC"))
            continue
        gs = []
        for g in fn.getElementsByTagName("puerta"):
            gs.append(dict(tipo=g.getAttribute("tipo"),
                           entradas=[pin(x) for x in g.getAttribute("entradas").split()],
                           salida=pin(g.getAttribute("salida")),
                           oe=pin(g.getAttribute("oe")) if g.getAttribute("oe") else None,
                           oe_bajo=g.getAttribute("oe_activo") == "bajo"))
        out.append(dict(ref=fn.getAttribute("ref"), titulo=fn.getAttribute("titulo"),
                        patillas=int(fn.getAttribute("patillas")), vcc=int(fn.getAttribute("vcc")),
                        gnd=int(fn.getAttribute("gnd")), hoja=fn.getAttribute("hoja"),
                        nc=[int(x) for x in fn.getAttribute("nc").split()],
                        abierta=fn.getAttribute("salida") == "oc",
                        schmitt=fn.getAttribute("schmitt") == "si", puertas=gs,
                        familia=fn.getAttribute("familia_placa") or "HC"))
    return out


def nombre_chip(familia, ref):
    """74HC00; en la serie 4000B, como en sus hojas: CD4511B."""
    return ("CD%sB" % ref) if familia == "CD4000B" else ("74%s%s" % (familia, ref))


def bloque(fun, familia):
    """El nivel B: un rectángulo con las señales a los lados."""
    chip = nombre_chip(familia, fun["ref"])
    izq, der = fun["izq"], fun["der"]
    cas = fun.get("casillas", [])
    filas = max(len(izq), len(der))
    BW, x0 = 240, 46
    bx = x0 + L_HILO + 30
    W = bx + BW + L_HILO + 60
    by = 115
    CAS, POR_FILA = 24, 8              # las casillas del estado que se ve, de 8 en 8
    filas_cas = (len(cas) + POR_FILA - 1) // POR_FILA
    bh = filas * PASO + 50 + filas_cas * (CAS + 22)
    H = by + bh + 90
    com = ("  %s: %s. Dibujo de la FUNCION, no del encapsulado (doc/analisis_logica_7400.md,\n"
           "  fase L4: un bloque, al estilo de IEC 60617-12). Lo escribe\n"
           "  biblioteca/herramientas/dibuja_logica.py desde funciones.xml: no se edita a mano.\n"
           "  U1 es la pieza; U1.<patilla>, el hilo de cada patilla con senal; J1.<n>, la\n"
           "  patilla n del DIP: donde engancha una linea del sistema. Patillaje: %s.\n"
           % (chip, fun["titulo"], fun["hoja"]))
    svg = Svg(W, H, com)
    svg.text(30, 42, chip, 22, TINTA, bold=True)
    svg.text(30, 64, fun["titulo"], 13, SUAVE)
    svg.add('<rect id="U1" x="14" y="80" width="%d" height="%d" rx="8" fill="none" stroke="%s" '
            'stroke-width="1.2" stroke-dasharray="6,4"/>' % (W - 28, H - 106, SUAVE))
    svg.add('<rect x="%s" y="%s" width="%s" height="%s" fill="#ffffff" stroke="%s" stroke-width="2.5"/>'
            % (f(bx), f(by), f(BW), f(bh), TINTA))
    svg.text(bx + BW / 2, by + 22, chip, 13, TINTA, "middle", bold=True)

    def fila(i):
        return by + 40 + i * PASO + PASO / 2

    for i, (nom, pat, baja, es_sal, tres, ab) in enumerate(izq):
        y = fila(i)
        fin = bx - (11 if baja else 0)
        svg.hilo("U1.%s" % id_svg(nom), x0, y, fin, y)
        if baja:
            burbuja(svg, bx - 5.5, y)
        if ab:
            abierta(svg, bx + 12, y)
        if tres:
            svg.add('<path d="M%s %s h10 l-5 8 Z" fill="none" stroke="%s" stroke-width="1.2"/>'
                    % (f(bx + 6), f(y - 5), TINTA))
        if nom in fun.get("relojes", ()):
            # El reloj: el triangulo del flanco (IEC), por dentro
            svg.add('<path d="M%s %s l9 5 l-9 5" fill="none" stroke="%s" stroke-width="1.5"/>'
                    % (f(bx), f(y - 5), TINTA))
            svg.text(bx + 14, y + 4, nom, 11, TINTA)
        else:
            svg.text(bx + (22 if tres or ab else 6), y + 4, nom, 11, TINTA)
        svg.pin(pat, x0, y, "izq")
    for i, (nom, pat, baja, es_sal, tres, ab) in enumerate(der):
        y = fila(i)
        ini = bx + BW + (11 if baja else 0)
        if baja:
            burbuja(svg, bx + BW + 5.5, y)
        svg.hilo("U1.%s" % id_svg(nom), ini, y, bx + BW + L_HILO, y)
        svg.text(bx + BW - 6, y + 4, nom, 11, TINTA, "end")
        if tres:
            # El triángulo de una salida de tres estados (IEC: ▽), dentro
            svg.add('<path d="M%s %s h10 l-5 8 Z" fill="none" stroke="%s" stroke-width="1.2"/>'
                    % (f(bx + BW - 24 - 7 * len(nom)), f(y - 5), TINTA))
        if ab:
            # El rombo de una salida abierta (IEC), dentro
            abierta(svg, bx + BW - 18 - 7 * len(nom), y)
        svg.pin(pat, bx + BW + L_HILO, y, "der")
    # Las casillas: U1.<nombre>, donde la ventana escribe el nivel de cada bit
    # del estado (§6.3), con su nombre encima
    y_cas = by + 40 + filas * PASO + 18
    for i, nom in enumerate(cas):
        c, r = i % POR_FILA, i // POR_FILA
        xc = bx + (BW - POR_FILA * (CAS + 4)) / 2 + c * (CAS + 4)
        yc = y_cas + r * (CAS + 22)
        svg.text(xc + CAS / 2, yc - 4, nom, 8, SUAVE, "middle")
        svg.add('<rect id="U1.%s" x="%s" y="%s" width="%s" height="%s" fill="#eef1f4" stroke="%s" '
                'stroke-width="1"/>' % (nom, f(xc), f(yc), f(CAS), f(CAS), HILO))
    yb = H - 34
    x = 40
    for p in fun["nc"]:
        svg.text(x, yb + 4, "NC", 10, SUAVE)
        svg.pin(p, x + 30, yb, "der")
        x += 80
    svg.text(W - 175, yb + 4, "VCC", 10, SUAVE)
    svg.pin(fun["vcc"], W - 141, yb, "der")
    svg.text(W - 105, yb + 4, "GND", 10, SUAVE)
    svg.pin(fun["gnd"], W - 71, yb, "der")
    return svg.texto()


def id_svg(nombre):
    """Lo que no vale en un id se cambia, como en la ventana: QH' es QHp."""
    return "".join("p" if ch == "'" else ch if ch.isalnum() or ch in "_-" else "_" for ch in nombre)


def dibujo(fun, familia):
    if "izq" in fun:
        return bloque(fun, familia)
    chip = nombre_chip(familia, fun["ref"])
    gs = fun["puertas"]
    cols = 2
    filas = (len(gs) + cols - 1) // cols
    con_oe = any(g["oe"] for g in gs)
    alto = max(alto_puerta(len(g["entradas"])) for g in gs)
    celda_w, celda_h = 330, alto + (95 if con_oe else 60)
    W, H = 60 + cols * celda_w, 140 + filas * celda_h
    com = ("  %s: %s. Dibujo de la FUNCION, no del encapsulado (doc/analisis_logica_7400.md,\n"
           "  fase L2). Lo escribe biblioteca/herramientas/dibuja_logica.py desde funciones.xml:\n"
           "  no se edita a mano. U1 es la pieza; U1.<patilla>, el hilo de cada patilla con\n"
           "  senal; J1.<n>, la patilla n del DIP: donde engancha una linea del sistema.\n"
           "  Patillaje de la hoja %s de TI.\n" % (chip, fun["titulo"], fun["hoja"]))
    svg = Svg(W, H, com)
    svg.text(30, 42, chip, 22, TINTA, bold=True)
    svg.text(30, 64, fun["titulo"], 13, SUAVE)
    svg.add('<rect id="U1" x="14" y="80" width="%d" height="%d" rx="8" fill="none" stroke="%s" '
            'stroke-width="1.2" stroke-dasharray="6,4"/>' % (W - 28, H - 106, SUAVE))
    y0 = 105 + (45 if con_oe else 0)
    for i, g in enumerate(gs):
        c, r = i % cols, i // cols
        puerta(svg, fun, g, 30 + c * celda_w + L_HILO + 30, y0 + r * celda_h)
    # Abajo: las NC a la izquierda; VCC y GND a la derecha
    yb = H - 34
    x = 40
    for p in fun["nc"]:
        svg.text(x, yb + 4, "NC", 10, SUAVE)
        svg.pin(p, x + 30, yb, "der")
        x += 80
    svg.text(W - 175, yb + 4, "VCC", 10, SUAVE)
    svg.pin(fun["vcc"], W - 141, yb, "der")
    svg.text(W - 105, yb + 4, "GND", 10, SUAVE)
    svg.pin(fun["gnd"], W - 71, yb, "der")
    return svg.texto()


def placa(fun, familia):
    chip = nombre_chip(familia, fun["ref"])
    n = fun["patillas"]
    s = ['<?xml version="1.0" encoding="UTF-8"?>',
         "<!-- =========================================================================",
         "     %s: %s." % (chip, fun["titulo"]),
         "",
         "     UNA PLACA POR CHIP (doc/analisis_logica_7400.md, fases L2, L4 a L6): el conector J1",
         "     son las %d patillas del DIP, por su numero -J1.%d es VCC y J1.%d GND-, en U"
         % (n, fun["vcc"], fun["gnd"]),
         "     como en el chip (numeracion=\"dip\"): entra en un zocalo igual o mayor con",
         "     <acopla primer_pin>, como placas/logica_zocalo.xml. Y la",
         "     pieza Logica U1 esta soldada a ellas. No lleva alimentacion: se enchufa en",
         "     un <sistema>, con un <hilo> de cada patilla que se use. El dibujo,",
         "     %s.svg, es el de la funcion: cada patilla con senal, U1.<nombre>, y la" % chip.lower(),
         "     punta de cada hilo, J1.<n>. Otra familia es la misma placa con otro ref=.",
         "",
         "     Lo escribe biblioteca/herramientas/dibuja_logica.py: no se edita a mano.",
         "     ========================================================================= -->",
         '<placa nombre="%s">' % chip.lower(),
         '  <componente tipo="Conector" id="J1" filas="2" columnas="%d" numeracion="dip"/>' % (n // 2),
         '  <componente tipo="Logica" id="U1" ref="%s">' % chip]
    nombres = {fun["vcc"]: "VCC", fun["gnd"]: "GND"}
    for nm, p, *_ in fun.get("izq", []) + fun.get("der", []):
        nombres[p] = nm
    for g in fun["puertas"]:
        for nm, p in g["entradas"] + [g["salida"]] + ([g["oe"]] if g["oe"] else []):
            nombres[p] = nm
    for p in range(1, n + 1):
        if p in fun["nc"]:
            continue
        s.append('    <pin nombre="%d" nodo="J1.%d"/>%s<!-- %s -->'
                 % (p, p, " " * (3 - len(str(p)) * 2 + 2), nombres[p]))
    s += ["  </componente>", "</placa>"]
    return "\n".join(s) + "\n"


def genera(familias):
    """Sin familias, la de cada funcion (familia_placa: HC, LS o CD4000B)."""
    out = {}
    for fun in funciones():
        for fam in (familias or [fun["familia"]]):
            base = nombre_chip(fam, fun["ref"]).lower()
            out[base + ".svg"] = dibujo(fun, fam)
            out[base + ".xml"] = placa(fun, fam)
    return out


def main():
    args = sys.argv[1:]
    familias = FAMILIAS
    if "--familias" in args:
        i = args.index("--familias")
        familias = [x.strip().upper() for x in args[i + 1].split(",")]
        del args[i:i + 2]
    comprueba = "--comprueba" in args
    args = [a for a in args if a != "--comprueba"]
    carpeta = args[0] if args else SALIDA
    out = genera(familias)
    if comprueba:
        mal = []
        for nombre, texto in sorted(out.items()):
            ruta = os.path.join(carpeta, nombre)
            if not os.path.exists(ruta) or open(ruta, encoding="utf-8").read() != texto:
                mal.append(nombre)
        sobran = sorted(set(os.listdir(carpeta)) - set(out) - {"LEEME.md"}) if os.path.isdir(carpeta) else []
        if mal or sobran:
            sys.exit("placas/logica NO esta al dia (%s%s): make biblioteca-logica"
                     % (", ".join(mal), (" sobran: " + ", ".join(sobran)) if sobran else ""))
        print("placas/logica al dia: %d placas con su dibujo" % (len(out) // 2))
        return
    os.makedirs(carpeta, exist_ok=True)
    for nombre, texto in out.items():
        with open(os.path.join(carpeta, nombre), "w", encoding="utf-8", newline="\n") as fh:
            fh.write(texto)
    print("%s: %d placas con su dibujo (%s)" % (carpeta, len(out) // 2,
                                               ", ".join(familias) if familias else "la de cada funcion"))


if __name__ == "__main__":
    main()
