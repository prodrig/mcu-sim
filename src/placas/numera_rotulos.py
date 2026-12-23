#!/usr/bin/env python3
# =============================================================================
# numera_rotulos.py — Pone el NUMERO DE PIN en los rotulos de los conectores
# de un dibujo, en un grupo aparte, `numeros_pines`, que mcu-sim-gui ensena o
# esconde con su boton de numeros de pin (su plan §59).
#
# Es para los dibujos que llevan, junto a cada pin, sus rotulos: una caja de
# color con el pin del chip o su nombre, como los pinouts de ST o de TI. Asi
# estan la NUCLEO-F446RE, la STM32F3DISCOVERY, las LaunchPad de TI y las
# placas ESP32. Los pines sin rotulo los numera la ventana ella sola, junto al
# pin y por fuera de la placa: cada numero del grupo lleva el id
# `REF.k#numero`, y la ventana no pinta el suyo en los pines que el dibujo ya
# numera, y si en los demas.
#
# Como se emparejan: un pin es un <rect id="CNx.k">; un rotulo, un <rect> sin
# id de 14 a 22 de alto y esquinas redondeadas, seguido de su <text>. Cada
# rotulo es del conector cuyo pin le queda mas cerca en horizontal, en la
# misma fila. Con tantos rotulos como pines en la fila -un morpho: los impares
# en la columna de la izquierda-, por orden; con un pin y dos rotulos -un
# Arduino: su nombre y el pin del chip-, en el mas cercano al pin.
#
# Donde va: dentro del rotulo, a la izquierda del nombre, pequeno y del color
# de su texto, si cabe; si no -un rotulo estrecho, como los de TI-, en una
# cajita del color del rotulo pegada a el por fuera, por el lado contrario al
# pin. Si el dibujo ya tenia un grupo `numeros_pines`, se cambia por el nuevo.
#
# dibuja_st.py, dibuja_esp.py y dibuja_ti.py lo llaman para cada dibujo que
# hacen; a mano, para un dibujo que no sale de ellos -la Nucleo, la
# MSP-EXP430FR2433-:
#
#   python3 placas/numera_rotulos.py placas/nucleo_f446re.svg ...  (desde src/)
# =============================================================================
import re
import sys

PIN = re.compile(r'<rect id="([A-Za-z]\w*)\.(\d+)" x="([\d.]+)" y="([\d.]+)" '
                 r'width="([\d.]+)" height="([\d.]+)"')
ROTULO = re.compile(r'<rect x="([\d.]+)" y="([\d.]+)" width="([\d.]+)" height="([\d.]+)" '
                    r'rx="([\d.]+)"[^>]*?fill="(#[0-9a-fA-F]+)"[^>]*/>\s*'
                    r'<text ([^>]*)>([^<]*)</text>')
GRUPO = re.compile(r'\s*(<!-- Los numeros de pin, en sus rotulos[^>]*-->\s*)?<g id="numeros_pines">.*?\n  </g>\n?', re.S)


def atributo(attrs, nombre, defecto=None):
    m = re.search(r'\b%s="([^"]*)"' % nombre, attrs)
    return m.group(1) if m else defecto


def largo(texto):
    # Los caracteres que se ven: &lt; es uno
    return len(re.sub(r'&\w+;', 'x', texto))


def numera(svg):
    svg = GRUPO.sub("\n", svg)
    pines = []           # (conector, k, x centro, y centro)
    for m in PIN.finditer(svg):
        con, k, x, y, w, h = m.group(1), int(m.group(2)), *map(float, m.groups()[2:])
        pines.append((con, k, x + w / 2, y + h / 2))
    rotulos = []         # dict: x, y, w, h, yc, fondo, color, izq (donde empieza el texto)
    for m in ROTULO.finditer(svg):
        x, y, w, h, rx = map(float, m.groups()[:5])
        if not (14 <= h <= 22 and 1.5 <= rx <= 4 and 20 <= w <= 140):
            continue
        attrs, texto = m.group(7), m.group(8)
        if atributo(attrs, "transform"):
            continue
        tam = float(atributo(attrs, "font-size", "10"))
        ancla = atributo(attrs, "text-anchor", "start")
        tx = float(atributo(attrs, "x", x))
        ancho = largo(texto) * tam * 0.62
        izq = tx if ancla == "start" else tx - ancho / 2 if ancla == "middle" else tx - ancho
        rotulos.append(dict(x=x, y=y, w=w, h=h, yc=y + h / 2, fondo=m.group(6),
                            color=atributo(attrs, "fill", "#1b2631"), izq=izq))
    # Cada rotulo, a su conector: el del pin mas cercano en horizontal, en su fila
    por_fila = {}        # (conector, y redondeada) -> [rotulos]
    for r in rotulos:
        rx = r["x"] + r["w"] / 2
        en_fila = [p for p in pines if abs(p[3] - r["yc"]) < 4]
        if not en_fila:
            continue
        p = min(en_fila, key=lambda p: abs(p[2] - rx))
        if abs(p[2] - rx) > 200:
            continue
        por_fila.setdefault((p[0], round(p[3])), []).append(r)
    textos = []
    for (con, yf), rs in sorted(por_fila.items()):
        ps = sorted([p for p in pines if p[0] == con and abs(p[3] - yf) < 4], key=lambda p: p[2])
        rs = sorted(rs, key=lambda r: r["x"])
        if len(rs) == len(ps):
            pares = list(zip(ps, rs))
        elif len(ps) == 1:
            p = ps[0]
            pares = [(p, min(rs, key=lambda r: abs(r["x"] + r["w"] / 2 - p[2])))]
        else:
            continue
        for p, r in pares:
            t = str(p[1])
            tam = min(10.0, round(r["h"] * 0.55, 1))
            ancho = len(t) * tam * 0.58
            y = r["yc"] + tam * 0.35
            ide = '%s.%d#numero' % (con, p[1])
            if r["izq"] - r["x"] >= ancho + 4:
                # Dentro, a la izquierda del nombre
                textos.append('    <text id="%s" x="%.1f" y="%.1f" font-family="Arial" font-size="%g" '
                              'fill="%s" opacity="0.85">%s</text>' % (ide, r["x"] + 3, y, tam, r["color"], t))
            else:
                # Fuera, en una cajita del color del rotulo, por el lado sin pin
                cw = ancho + 5
                cx = r["x"] - cw - 1 if p[2] > r["x"] + r["w"] / 2 else r["x"] + r["w"] + 1
                textos.append('    <g id="%s"><rect x="%.1f" y="%.1f" width="%.1f" height="%.1f" rx="2" '
                              'fill="%s"/><text x="%.1f" y="%.1f" font-family="Arial" font-size="%g" '
                              'fill="%s" text-anchor="middle">%s</text></g>'
                              % (ide, cx, r["y"] + 1, cw, r["h"] - 2, r["fondo"], cx + cw / 2, y, tam,
                                 r["color"], t))
    if not textos:
        return svg, 0
    grupo = ('  <!-- Los numeros de pin, en sus rotulos: los ensena o los esconde la '
             'ventana (numera_rotulos.py) -->\n  <g id="numeros_pines">\n' +
             "\n".join(textos) + "\n  </g>\n")
    return svg.replace("</svg>", grupo + "</svg>"), len(textos)


def numera_fichero(f):
    """Numera los rotulos del dibujo `f`, en su sitio; dice cuantos numeros"""
    with open(f, encoding="utf-8", newline="") as e:
        svg = e.read()
    nuevo, n = numera(svg)
    if nuevo != svg:
        with open(f, "w", encoding="utf-8", newline="") as s:
            s.write(nuevo)
    return n


if __name__ == "__main__":
    for f in sys.argv[1:]:
        print("%s: %d numeros" % (f, numera_fichero(f)))
