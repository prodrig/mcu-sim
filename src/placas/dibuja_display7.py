#!/usr/bin/env python3
# =============================================================================
# dibuja_display7.py — El display de 7 segmentos (fase L6 de
# doc/analisis_logica_7400.md, §18): dos placas y su dibujo
#
#   display7_catodo_comun_rojo.xml   un digito de catodo comun
#   display7_anodo_comun_rojo.xml    uno de anodo comun
#   display7_rojo.svg                el dibujo de los dos
#
# Un display de 7 segmentos son ocho LED -a-g y el punto- con un comun. No es
# una pieza nueva: es una placa de ocho `Led` de dos patillas, como las barras
# de ocho LED (placas/barra8_*.xml), cada uno con el id de su segmento -A a G
# y DP-, que es tambien el de su forma en el dibujo: la ventana la enciende
# con el efecto `brillo` de cualquier LED, sin saber que es un display.
#
# Cada segmento lleva su resistencia de 330 ohm (la `r` del Led): la red de
# resistencias que se pone en una practica entre el decodificador y el
# display. Y su persistencia de 20 ms (`persistencia=`): multiplexado, se ve
# encendido con el brillo de la media, como lo ve el ojo.
#
# El conector, P1, de 9 pines con nombre (como el modulo de un digito): a, b,
# c, d, e, f, g, DP y COM.
#
#   python3 dibuja_display7.py [--comprueba]      (desde placas/)
# =============================================================================
import os
import sys

AQUI = os.path.dirname(os.path.abspath(__file__))
SEGS = ["A", "B", "C", "D", "E", "F", "G"]
PINES = ["a", "b", "c", "d", "e", "f", "g", "DP", "COM"]
W, H = 228.6, 380.0
X0, Y0, ANCHO, ALTO, GR = 64.0, 50.0, 100.0, 210.0, 16.0


def f(x):
    return ("%.1f" % x).rstrip("0").rstrip(".")


def barra(x0, y0, x1, y1, g):
    """Un segmento: un hexagono alargado de x0,y0 a x1,y1 (horizontal o vertical), de grosor g."""
    m = g / 2.0
    if y0 == y1:
        pts = [(x0, y0), (x0 + m, y0 - m), (x1 - m, y0 - m), (x1, y0), (x1 - m, y0 + m), (x0 + m, y0 + m)]
    else:
        pts = [(x0, y0), (x0 + m, y0 + m), (x0 + m, y1 - m), (x0, y1), (x0 - m, y1 - m), (x0 - m, y0 + m)]
    return " ".join("%s,%s" % (f(x), f(y)) for x, y in pts)


def svg():
    hm = Y0 + ALTO / 2
    xa, xb = X0, X0 + ANCHO
    ya, yb = Y0, Y0 + ALTO
    s = 2.0   # el hueco entre segmentos
    geo = {
        "A": (xa + s, ya, xb - s, ya),
        "B": (xb, ya + s, xb, hm - s),
        "C": (xb, hm + s, xb, yb - s),
        "D": (xa + s, yb, xb - s, yb),
        "E": (xa, hm + s, xa, yb - s),
        "F": (xa, ya + s, xa, hm - s),
        "G": (xa + s, hm, xb - s, hm),
    }
    o = ['<?xml version="1.0" encoding="UTF-8"?>',
         "<!--",
         "  UN DISPLAY DE 7 SEGMENTOS ROJO con su conector de 9 pines (fase L6 de",
         "  doc/analisis_logica_7400.md). Es el dibujo de placas/display7_catodo_comun_rojo.xml",
         "  y de placas/display7_anodo_comun_rojo.xml: los dos son iguales por fuera.",
         "  Lo escribe placas/dibuja_display7.py: no se edita a mano.",
         "",
         "  Perfil de autor (mcu-sim-gui, doc/analisis-uso-ilustraciones.md §11): SVG 1.2",
         "  Tiny, milimetros -22,86 x 38 mm; una unidad es 0,1 mm-. Cada segmento, con el",
         "  id de su LED en la placa (A a G y DP): la ventana lo enciende con el efecto",
         "  brillo. El conector P1, con cada pin por su nombre (P1.a ... P1.COM).",
         "-->",
         '<svg xmlns="http://www.w3.org/2000/svg" viewBox="0 0 %s %s" width="%smm" height="%smm">'
         % (f(W), f(H), f(W / 10), f(H / 10)),
         '  <rect x="1" y="1" width="%s" height="%s" rx="6" fill="#1e5631" stroke="#123b20" stroke-width="2"/>'
         % (f(W - 2), f(H - 2)),
         '  <rect x="34" y="24" width="160" height="262" rx="4" fill="#202020" stroke="#101010" stroke-width="1.5"/>']
    for k in SEGS:
        x0, y0, x1, y1 = geo[k]
        o.append('  <polygon id="%s" points="%s" fill="#b03a2e" stroke="#78281f" stroke-width="0.8"/>'
                 % (k, barra(x0, y0, x1, y1, GR)))
    o.append('  <circle id="DP" cx="%s" cy="%s" r="8" fill="#b03a2e" stroke="#78281f" stroke-width="0.8"/>'
             % (f(xb + 18), f(yb)))
    o.append('  <text x="114.3" y="306" font-family="Arial" font-size="9" font-weight="bold" fill="#e8f5e9" '
             'text-anchor="middle">7 SEG</text>')
    o.append('  <g id="P1">')
    o.append('    <rect x="1" y="318" width="%s" height="25.4" fill="#1a252f" stroke="#2c3e50" stroke-width="1"/>'
             % f(W - 2))
    for i, p in enumerate(PINES):
        cx = 12.7 + 25.4 * i
        o.append('    <rect id="P1.%s" x="%s" y="327.5" width="6.4" height="6.4" fill="#d4ac0d" stroke="#9a7d0a" '
                 'stroke-width="0.6"/>' % (p, f(cx - 3.2)))
    o.append("  </g>")
    for i, p in enumerate(PINES):
        cx = 12.7 + 25.4 * i
        o.append('  <text x="%s" y="360" font-family="Arial" font-size="7" fill="#e8f5e9" text-anchor="middle">%s</text>'
                 % (f(cx), p))
    o.append("</svg>")
    return "\n".join(o) + "\n"


def placa(comun):
    cat = comun == "catodo"
    nombre = "display7-%s-comun-rojo" % comun
    o = ['<?xml version="1.0" encoding="UTF-8"?>',
         "<!-- =========================================================================",
         "     UN DISPLAY DE 7 SEGMENTOS ROJO DE %s COMUN, con su resistencia de" % comun.upper(),
         "     330 ohm por segmento (fase L6 de doc/analisis_logica_7400.md, §18)",
         "",
         "     Ocho LED -a a g y el punto- con el %s comun en P1.COM, como las" % comun,
         "     barras de ocho LED (placas/barra8_*.xml): cada uno, con las dos patillas",
         "     a la vista. El conector P1, de 9 pines con nombre:",
         "",
         "         P1.a .. P1.g, P1.DP   %s de cada segmento" % ("el anodo" if cat else "el catodo"),
         "         P1.COM                el %s comun" % comun,
         "",
         "     Se usa con el comun %s y cada segmento %s:" % (
             "a masa" if cat else "a VCC", "a un 1 que de corriente -un 4511, un 48-"
             if cat else "a un 0 que la absorba -un 47, un 247-"),
         "     %s." % ("luce con su pin ALTO" if cat else "luce con su pin BAJO"),
         "",
         "     LA RESISTENCIA de 330 ohm es la `r` de cada LED: la red de resistencias",
         "     que se pone entre el decodificador y el display. vf = 1.8 (rojo).",
         "     LA PERSISTENCIA de 20 ms: multiplexado, el segmento se ve encendido con",
         "     el brillo de la media, como lo ve el ojo (`./build/mcu-sim --help Led`).",
         "",
         "     Lo escribe placas/dibuja_display7.py: no se edita a mano.",
         "     ========================================================================= -->",
         '<placa nombre="%s" ilustracion="display7_rojo.svg">' % nombre,
         '  <componente tipo="Conector" id="P1" filas="1" columnas="9"',
         '              nombres="%s"/>' % " ".join(PINES),
         "",
         "  <!-- El comun: los ocho LED lo conducen a la vez, y es a proposito. Y cada",
         "       segmento: el LED es una carga (vf y r), y lo conduce tambien el chip",
         "       que lo enciende, un 4511 o un 47 -->",
         '  <nodo id="P1.COM" bus="si"/>']
    o += ['  <nodo id="P1.%s" bus="si"/>' % p for p in PINES[:8]]
    o.append("")
    for k, p in zip(SEGS + ["DP"], PINES[:8]):
        o.append('  <componente tipo="Led" id="%s" vf="1.8" r="330" persistencia="20">' % k)
        if cat:
            o.append('    <pin nombre="anodo" nodo="P1.%s"/>' % p)
            o.append('    <pin nombre="catodo" nodo="P1.COM"/>')
        else:
            o.append('    <pin nombre="anodo" nodo="P1.COM"/>')
            o.append('    <pin nombre="catodo" nodo="P1.%s"/>' % p)
        o.append("  </componente>")
    o.append("</placa>")
    return "\n".join(o) + "\n"


def main():
    out = {"display7_rojo.svg": svg(),
           "display7_catodo_comun_rojo.xml": placa("catodo"),
           "display7_anodo_comun_rojo.xml": placa("anodo")}
    if "--comprueba" in sys.argv:
        mal = [n for n, t in out.items()
               if not os.path.exists(os.path.join(AQUI, n)) or open(os.path.join(AQUI, n), encoding="utf-8").read() != t]
        if mal:
            sys.exit("el display de 7 segmentos no esta al dia (%s): python3 placas/dibuja_display7.py" % ", ".join(mal))
        print("display7 al dia")
        return
    for n, t in out.items():
        with open(os.path.join(AQUI, n), "w", encoding="utf-8", newline="\n") as fh:
            fh.write(t)
    print("display7: %d ficheros" % len(out))


if __name__ == "__main__":
    main()
