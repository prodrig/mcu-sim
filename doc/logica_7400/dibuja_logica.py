#!/usr/bin/env python3
# =============================================================================
# dibuja_logica.py — Dibujos de FUNCION de los chips de la serie 7400
#
# Muestra del analisis doc/analisis_logica_7400.md (§6). No dibuja el
# encapsulado: dibuja lo que el chip HACE. Las puertas, con su simbolo de forma
# distintiva (ANSI/IEEE 91); el resto, como un bloque rectangular con sus pines,
# el triangulo de reloj y las burbujas de negacion (al estilo de IEC 60617-12).
#
# Perfil de autor de mcu-sim-gui (doc/analisis-uso-ilustraciones.md §11): SVG
# 1.2 Tiny, geometria como atributo, tamano en milimetros; una unidad es 0,1 mm.
#
# Los ids, con la convencion que propone el analisis (§5.3):
#
#   U1          el marco del chip: la pieza del XML, sin efecto
#   U1.1A       el HILO de un terminal: un rectangulo fino. La ventana lo
#               colorea con su nivel y escribe encima 0, 1, X o Z
#   U1.SR0      un bit INTERNO (un observable de 0 a 1 que no es un pin): una
#               casilla; la ventana escribe dentro
#   J1.14       la punta del hilo: el pin del conector de la placa, donde
#               engancha una <ruta> de un <sistema>. Numerado como el DIP
#
# Cada chip sale dos veces: NOMBRE.svg, el que viajaria con la placa (los
# hilos en gris, sin valores), y NOMBRE_muestra.svg, con unos valores de
# ejemplo pintados como los pintaria la ventana, para ver el resultado.
#
#   python3 dibuja_logica.py [CARPETA]
# =============================================================================
import os
import sys

OUT = sys.argv[1] if len(sys.argv) > 1 else os.path.dirname(os.path.abspath(__file__))

TINTA = "#1d2733"      # trazo de los simbolos
PAPEL = "#fbfaf6"      # fondo
HILO = "#8a96a3"       # hilo sin valor
SUAVE = "#5d6b7a"      # rotulos secundarios
# Los niveles, como los pintaria la ventana (§5.4)
NIVEL = {"1": "#1f9d55", "0": "#3b5b8c", "X": "#d12f2f", "Z": "#c98a12"}

GROSOR = 3.0           # alto del rectangulo de un hilo
L_HILO = 70            # largo de un hilo de entrada o salida
PASO = 20              # separacion minima entre entradas


def f(x):
    return ("%.1f" % x).rstrip("0").rstrip(".")


class Svg:
    def __init__(self, w, h, comentario, muestra):
        self.w, self.h, self.c, self.e = w, h, comentario, []
        self.muestra = muestra or {}

    def add(self, s):
        self.e.append(s)

    def text(self, x, y, t, size=12, fill=TINTA, anchor="start", bold=False):
        b = ' font-weight="bold"' if bold else ""
        an = ' text-anchor="%s"' % anchor if anchor != "start" else ""
        self.add('<text x="%s" y="%s" font-family="Arial" font-size="%s"%s fill="%s"%s>%s</text>'
                 % (f(x), f(y), f(size), b, fill, an, t))

    # Un hilo con id: lo que la ventana colorea. En la muestra, ya coloreado y
    # con su valor encima, centrado.
    def hilo(self, id, x0, y, x1):
        x, w = min(x0, x1), abs(x1 - x0)
        v = self.muestra.get(id)
        col = NIVEL[v] if v else HILO
        extra = ' stroke="%s" stroke-width="1" stroke-dasharray="4,3"' % col if v == "Z" else ""
        fill = "none" if v == "Z" else col
        self.add('<rect id="%s" x="%s" y="%s" width="%s" height="%s" fill="%s"%s/>'
                 % (id, f(x), f(y - GROSOR / 2), f(w), f(GROSOR), fill, extra))
        if v:
            self.text(x + w / 2, y - 5, v, 15, col, "middle", True)

    # Un bit interno: una casilla. En la muestra, con el valor dentro.
    def casilla(self, id, x, y, w, h):
        v = self.muestra.get(id)
        fill = NIVEL[v] if v else "#ffffff"
        self.add('<rect id="%s" x="%s" y="%s" width="%s" height="%s" fill="%s" fill-opacity="%s" '
                 'stroke="%s" stroke-width="1.2"/>'
                 % (id, f(x), f(y), f(w), f(h), fill, "0.18" if v else "1", TINTA))
        if v:
            self.text(x + w / 2, y + h / 2 + 5, v, 14, NIVEL[v], "middle", True)

    # La punta del hilo: el pin del conector, con su numero de patilla.
    def pin(self, conector, n, x, y, lado):
        self.add('<rect id="%s.%d" x="%s" y="%s" width="8" height="8" fill="#d4ac0d" '
                 'stroke="#9a7d0a" stroke-width="1"/>' % (conector, n, f(x - 4), f(y - 4)))
        dx = -8 if lado == "izq" else 8
        self.text(x + dx, y + 4, str(n), 9, SUAVE, "end" if lado == "izq" else "start")

    def guarda(self, nombre):
        s = ['<?xml version="1.0" encoding="UTF-8"?>', "<!--", self.c.rstrip(), "-->",
             '<svg xmlns="http://www.w3.org/2000/svg" viewBox="0 0 %d %d" width="%smm" height="%smm">'
             % (self.w, self.h, f(self.w / 10), f(self.h / 10)),
             '  <rect x="0" y="0" width="%d" height="%d" fill="%s"/>' % (self.w, self.h, PAPEL)]
        s += ["  " + e for e in self.e]
        s.append("</svg>")
        with open(os.path.join(OUT, nombre), "w", encoding="utf-8", newline="\n") as fh:
            fh.write("\n".join(s) + "\n")


# -----------------------------------------------------------------------------
# PUERTAS: forma distintiva. Una puerta es (funcion, entradas, negada, salida,
# schmitt), que es justo la ficha del nivel A del analisis (§4.1).
# -----------------------------------------------------------------------------
def alto_puerta(n):
    return max(60, PASO * (n + 1))


def y_entradas(y, n, h):
    if n == 1:
        return [y + h / 2]
    m = 15 if n == 2 else (h - PASO * (n - 1)) / 2
    return [y + m + i * (h - 2 * m) / (n - 1) for i in range(n)]


def cuerpo(svg, func, x, y, h):
    """Dibuja el cuerpo y devuelve (x de la salida, funcion de x del borde de
    entrada segun y)."""
    w = 60
    if func == "and":
        svg.add('<path d="M%s %s H%s A%s %s 0 0 1 %s %s H%s Z" fill="#ffffff" stroke="%s" stroke-width="2.5"/>'
                % (f(x), f(y), f(x + w / 2), f(w / 2), f(h / 2), f(x + w / 2), f(y + h), f(x), TINTA))
        return x + w, lambda yy: x
    if func in ("or", "xor"):
        c = 16
        svg.add('<path d="M%s %s Q%s %s %s %s Q%s %s %s %s Q%s %s %s %s Z" fill="#ffffff" stroke="%s" '
                'stroke-width="2.5"/>'
                % (f(x), f(y), f(x + 0.6 * w), f(y), f(x + w), f(y + h / 2),
                   f(x + 0.6 * w), f(y + h), f(x), f(y + h),
                   f(x + c), f(y + h / 2), f(x), f(y), TINTA))
        borde = lambda yy: x + 2 * ((yy - y) / h) * (1 - (yy - y) / h) * c
        if func == "xor":
            svg.add('<path d="M%s %s Q%s %s %s %s" fill="none" stroke="%s" stroke-width="2.5"/>'
                    % (f(x - 9), f(y), f(x - 9 + c), f(y + h / 2), f(x - 9), f(y + h), TINTA))
            return x + w, lambda yy: borde(yy) - 9
        return x + w, borde
    if func == "buf":
        svg.add('<path d="M%s %s L%s %s L%s %s Z" fill="#ffffff" stroke="%s" stroke-width="2.5"/>'
                % (f(x), f(y), f(x + 52), f(y + h / 2), f(x), f(y + h), TINTA))
        return x + 52, lambda yy: x
    raise ValueError(func)


def schmitt(svg, cx, cy):
    svg.add('<path d="M%s %s H%s V%s M%s %s V%s H%s" fill="none" stroke="%s" stroke-width="1.5"/>'
            % (f(cx - 9), f(cy + 5), f(cx + 3), f(cy - 5), f(cx - 3), f(cy + 5), f(cy - 5), f(cx + 9), TINTA))


def colector_abierto(svg, cx, cy):
    svg.add('<path d="M%s %s L%s %s L%s %s L%s %s Z M%s %s H%s" fill="none" stroke="%s" stroke-width="1.3"/>'
            % (f(cx), f(cy - 6), f(cx + 6), f(cy), f(cx), f(cy + 6), f(cx - 6), f(cy),
               f(cx - 6), f(cy + 6), f(cx + 6), TINTA))


def puerta(svg, u, conector, g, x, y):
    """g: dict con func, ent (lista de (nombre, patilla)), sal (nombre, patilla),
    neg, schmitt y oc (colector abierto). Lo que falta -el tri-estado de un
    74125, con su OE por arriba- es la fase L1 del analisis."""
    n = len(g["ent"])
    h = alto_puerta(n)
    xs, borde = cuerpo(svg, g["func"], x, y, h)
    ys = y_entradas(y, n, h)
    for (nom, pat), yy in zip(g["ent"], ys):
        x0 = x - L_HILO
        svg.hilo("%s.%s" % (u, nom), x0, yy, borde(yy))
        svg.text(x0 + 2, yy + 14, nom, 10, SUAVE)
        svg.pin(conector, pat, x0, yy, "izq")
    cy = y + h / 2
    if g.get("neg"):
        svg.add('<circle cx="%s" cy="%s" r="5.5" fill="#ffffff" stroke="%s" stroke-width="2.2"/>'
                % (f(xs + 5.5), f(cy), TINTA))
        xs += 11
    if g.get("schmitt"):
        schmitt(svg, x + (22 if g["func"] == "buf" else 28), cy)
    if g.get("oc"):
        colector_abierto(svg, xs - 26, cy)
    nom, pat = g["sal"]
    svg.hilo("%s.%s" % (u, nom), xs, cy, xs + L_HILO)
    svg.text(xs + L_HILO - 2, cy + 14, nom, 10, SUAVE, "end")
    svg.pin(conector, pat, xs + L_HILO, cy, "der")
    return h


def alimentacion(svg, conector, x, y, vcc, gnd):
    svg.text(x, y, "VCC", 10, SUAVE)
    svg.pin(conector, vcc, x + 34, y - 4, "der")
    svg.text(x + 70, y, "GND", 10, SUAVE)
    svg.pin(conector, gnd, x + 104, y - 4, "der")


# -----------------------------------------------------------------------------
# Las fichas de funcion: lo que el analisis llama el catalogo de funciones. La
# familia (HC, LS...) no cambia el dibujo; solo el rotulo.
# -----------------------------------------------------------------------------
def cuadruple(func, neg, patillas, **k):
    # patillas: [(a, b, y), ...] para las cuatro puertas, numeradas 1..4
    gs = []
    for i, p in enumerate(patillas, 1):
        ent = [("%d%s" % (i, "AB"[j]), p[j]) for j in range(len(p) - 1)]
        g = dict(func=func, neg=neg, ent=ent, sal=("%dY" % i, p[-1]))
        g.update(k)
        gs.append(g)
    return gs


FUNCIONES = {
    "00": ("4 × NAND de 2 entradas", cuadruple("and", True, [(1, 2, 3), (4, 5, 6), (9, 10, 8), (12, 13, 11)])),
    "02": ("4 × NOR de 2 entradas", cuadruple("or", True, [(2, 3, 1), (5, 6, 4), (8, 9, 10), (11, 12, 13)])),
    "03": ("4 × NAND de 2 entradas, colector abierto",
           cuadruple("and", True, [(1, 2, 3), (4, 5, 6), (9, 10, 8), (12, 13, 11)], oc=True)),
    "86": ("4 × XOR de 2 entradas", cuadruple("xor", False, [(1, 2, 3), (4, 5, 6), (9, 10, 8), (12, 13, 11)])),
    "132": ("4 × NAND Schmitt de 2 entradas",
            cuadruple("and", True, [(1, 2, 3), (4, 5, 6), (9, 10, 8), (12, 13, 11)], schmitt=True)),
}


def dibuja_puertas(ref, familia, muestra=None, nombre=None, filas=2):
    titulo, gs = FUNCIONES[ref]
    nombre = nombre or ("74%s%s" % (familia, ref)).lower()
    cols = (len(gs) + filas - 1) // filas
    celda_w, celda_h = 330, 150
    W, H = 60 + cols * celda_w, 130 + filas * celda_h
    com = ("  74%s%s: %s. Dibujo de FUNCION, no de encapsulado.\n"
           "  Generado por dibuja_logica.py: no se edita a mano.\n"
           "  U1 = la pieza; U1.<pin> = el hilo de cada terminal; J1.<n> = la patilla del DIP.\n"
           % (familia, ref, titulo))
    if muestra:
        com += "  MUESTRA: con valores de ejemplo pintados como los pintaria la ventana.\n"
    svg = Svg(W, H, com, muestra)
    svg.text(30, 42, "74%s%s" % (familia, ref), 22, TINTA, bold=True)
    svg.text(30, 64, titulo, 13, SUAVE)
    svg.add('<rect id="U1" x="14" y="80" width="%d" height="%d" rx="8" fill="none" stroke="%s" '
            'stroke-width="1.2" stroke-dasharray="6,4"/>' % (W - 28, H - 106, SUAVE))
    for i, g in enumerate(gs):
        c, r = i % cols, i // cols
        puerta(svg, "U1", "J1", g, 30 + c * celda_w + L_HILO + 30, 105 + r * celda_h)
    alimentacion(svg, "J1", W - 175, H - 34, 14, 7)
    svg.guarda(nombre + ("_muestra" if muestra else "") + ".svg")


# -----------------------------------------------------------------------------
# BLOQUES: el resto, como rectangulo. Una ficha de pines basta para dibujarlo.
# Un pin: (nombre, patilla, rotulo dentro, reloj, activo_bajo, tri_estado)
# -----------------------------------------------------------------------------
HC595 = dict(
    titulo="Registro de desplazamiento de 8 bits con latch de salida",
    izq=[("SER", 14, "SER", False, False), ("SRCLK", 11, "SRCLK", True, False),
         ("SRCLR", 10, "SRCLR", False, True), ("RCLK", 12, "RCLK", True, False),
         ("OE", 13, "OE", False, True)],
    der=[("QA", 15), ("QB", 1), ("QC", 2), ("QD", 3), ("QE", 4), ("QF", 5), ("QG", 6), ("QH", 7),
         ("QH'", 9)],
    tri=["QA", "QB", "QC", "QD", "QE", "QF", "QG", "QH"],
    internos=[("SR", "desplazamiento"), ("ST", "almacen")],
    vcc=16, gnd=8,
)


def id_pin(n):
    return n.replace("'", "p")   # QH' -> QHp: el apostrofo no vale en un id


def dibuja_bloque(ref, familia, d, muestra=None):
    nombre = ("74%s%s" % (familia, ref)).lower()
    paso = 40
    n = max(len(d["izq"]), len(d["der"]))
    bx, by, bw = 200, 95, 360
    bh = paso * (n + 1)
    W, H = bx + bw + 190, by + bh + 80
    com = ("  74%s%s: %s. Dibujo de FUNCION, no de encapsulado.\n"
           "  Generado por dibuja_logica.py: no se edita a mano.\n"
           "  U1 = la pieza; U1.<pin> = el hilo de cada terminal; U1.SR0..7 y U1.ST0..7, los bits\n"
           "  internos; J1.<n> = la patilla del DIP. QH' es U1.QHp: el apostrofo no vale en un id.\n"
           % (familia, ref, d["titulo"]))
    if muestra:
        com += "  MUESTRA: con valores de ejemplo pintados como los pintaria la ventana.\n"
    svg = Svg(W, H, com, muestra)
    svg.text(30, 42, "74%s%s" % (familia, ref), 22, TINTA, bold=True)
    svg.text(30, 64, d["titulo"], 13, SUAVE)
    svg.add('<rect id="U1" x="%d" y="%d" width="%d" height="%d" fill="#ffffff" stroke="%s" stroke-width="2.5"/>'
            % (bx, by, bw, bh, TINTA))
    for i, (nom, pat, rot, reloj, bajo) in enumerate(d["izq"]):
        y = by + paso * (i + 1)
        x_fin = bx - (11 if bajo else 0)
        svg.hilo("U1." + id_pin(nom), bx - L_HILO - 40, y, x_fin)
        svg.pin("J1", pat, bx - L_HILO - 40, y, "izq")
        if bajo:
            svg.add('<circle cx="%s" cy="%s" r="5.5" fill="#ffffff" stroke="%s" stroke-width="2.2"/>'
                    % (f(bx - 5.5), f(y), TINTA))
        tx = bx + 8
        if reloj:
            svg.add('<path d="M%s %s L%s %s L%s %s" fill="none" stroke="%s" stroke-width="1.8"/>'
                    % (f(bx), f(y - 7), f(bx + 11), f(y), f(bx), f(y + 7), TINTA))
            tx += 10
        svg.text(tx, y + 4, rot, 11, TINTA)
    for i, (nom, pat) in enumerate(d["der"]):
        y = by + paso * (i + 1)
        svg.hilo("U1." + id_pin(nom), bx + bw, y, bx + bw + L_HILO + 40)
        svg.pin("J1", pat, bx + bw + L_HILO + 40, y, "der")
        svg.text(bx + bw - 8, y + 4, nom, 11, TINTA, "end")
        if nom in d["tri"]:   # salida de tres estados: el triangulo hacia abajo
            tx = bx + bw - 42
            svg.add('<path d="M%s %s H%s L%s %s Z" fill="none" stroke="%s" stroke-width="1.3"/>'
                    % (f(tx - 6), f(y - 4), f(tx + 6), f(tx), f(y + 6), TINTA))
    # Los bits internos: dos filas de ocho casillas, del bit 0 (QA) al 7 (QH)
    cw, ch = 22, 22
    x0 = bx + 92
    for r, (pre, rot) in enumerate(d["internos"]):
        yy = by + 120 + r * 90
        svg.text(x0, yy - 8, rot, 10, SUAVE)
        for b in range(8):
            svg.casilla("U1.%s%d" % (pre, b), x0 + b * (cw + 3), yy, cw, ch)
    yb = by + 120
    svg.text(x0 + 4 * (cw + 3) - 2, yb + 62, "RCLK ↑ copia", 9, SUAVE, "middle")
    svg.add('<path d="M%s %s V%s" fill="none" stroke="%s" stroke-width="1.2"/>'
            % (f(x0 + 8 * (cw + 3) + 8), f(yb + ch + 6), f(yb + 84), SUAVE))
    svg.add('<path d="M%s %s L%s %s L%s %s Z" fill="%s"/>'
            % (f(x0 + 8 * (cw + 3) + 4), f(yb + 80), f(x0 + 8 * (cw + 3) + 12), f(yb + 80),
               f(x0 + 8 * (cw + 3) + 8), f(yb + 88), SUAVE))
    alimentacion(svg, "J1", W - 175, H - 30, d["vcc"], d["gnd"])
    svg.guarda(nombre + ("_muestra" if muestra else "") + ".svg")


def muestra_595():
    m = {"U1.SER": "1", "U1.SRCLK": "0", "U1.SRCLR": "1", "U1.RCLK": "0", "U1.OE": "0"}
    sr, st = "01001101", "10010110"      # bit 0 primero
    for b in range(8):
        m["U1.SR%d" % b] = sr[b]
        m["U1.ST%d" % b] = st[b]
        m["U1.Q" + "ABCDEFGH"[b]] = st[b]
    m["U1.QHp"] = sr[7]
    return m


if __name__ == "__main__":
    os.makedirs(OUT, exist_ok=True)
    dibuja_puertas("00", "HC")
    dibuja_puertas("00", "HC", muestra={
        "U1.1A": "1", "U1.1B": "1", "U1.1Y": "0",
        "U1.2A": "1", "U1.2B": "0", "U1.2Y": "1",
        "U1.3A": "0", "U1.3B": "0", "U1.3Y": "1",
        "U1.4A": "X", "U1.4B": "1", "U1.4Y": "X"})
    dibuja_bloque("595", "HC", HC595)
    dibuja_bloque("595", "HC", HC595, muestra=muestra_595())
    # Que el mismo codigo da las otras puertas: NOR, colector abierto, XOR, Schmitt
    for r, fam in (("02", "HC"), ("03", "LS"), ("86", "HCT"), ("132", "HC")):
        dibuja_puertas(r, fam)
