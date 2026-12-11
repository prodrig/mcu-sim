#!/usr/bin/env python3
# =============================================================================
# deriva_familias.py — La ficha de MODELO de cada familia lógica, sacada de la
# transcripción de su datasheet (fase L0 de doc/analisis_logica_7400.md, §3.1)
#
# Lee fuentes/ti/logica/*.datos y escribe fuentes/ti/logica/familias.modelo:
# por familia, lo que necesita la pieza `Logica` de la fase L1 —los umbrales,
# el Thevenin de la salida a nivel alto y a nivel bajo, la carga de la
# entrada, si tolera tensiones por encima de VCC y el retardo—, cada número
# con la fila del datasheet de la que sale. Las reglas están en §3.1 del
# análisis y, abreviadas, en los comentarios de cada función.
#
#   python3 deriva_familias.py [--comprueba]    (desde biblioteca/herramientas/)
#
# --comprueba no escribe: falla si familias.modelo no está al día.
# =============================================================================
import glob
import os
import sys

AQUI = os.path.dirname(os.path.abspath(__file__))
DIR = os.path.normpath(os.path.join(AQUI, "..", "fuentes", "ti", "logica"))
SALIDA = os.path.join(DIR, "familias.modelo")

SUF = {"p": 1e-12, "n": 1e-9, "u": 1e-6, "m": 1e-3, "k": 1e3}


def num(s):
    s = s.strip()
    if s in ("-", "?"):
        return None
    if s[-1] in SUF:
        return float(s[:-1]) * SUF[s[-1]]
    return float(s)


def lee(fichero):
    d = {"umbral": [], "baja": [], "alta": [], "tpd": [], "fichero": os.path.basename(fichero)}
    for linea in open(fichero, encoding="utf-8"):
        linea = linea.split("#", 1)[0].split()
        if not linea:
            continue
        k, v = linea[0], linea[1:]
        if k in ("umbral", "baja", "alta", "tpd"):
            d[k].append(v)
        else:
            d[k] = v
    return d


def expr(s, vcc):
    """Un umbral o un VOH: un número, `VCC-2` o `0.65*VCC`."""
    s = s.replace("VCC", "(%r)" % vcc)
    return float(eval(s, {"__builtins__": {}}))


# -- Umbrales --------------------------------------------------------------
# Los de la tabla, tal cual: VIL y VIH garantizados. Entre los dos, X. Entre
# dos filas de VCC, la pieza interpolará en línea recta; aquí se dan las filas
# y el valor a la VCC nominal, para leerlo de un vistazo.
def umbrales(d):
    filas = []
    for v in d["umbral"]:
        filas.append((v[0], v[1], v[2]))
    return filas


def umbral_a(d, vcc):
    pts = []
    for c, vih, vil in umbrales(d):
        if c == "*":
            return expr(vih, vcc), expr(vil, vcc)
        pts.append((float(c), expr(vih, float(c)), expr(vil, float(c))))
    pts.sort()
    for (c0, h0, l0), (c1, h1, l1) in zip(pts, pts[1:]):
        if c0 <= vcc <= c1:
            t = (vcc - c0) / (c1 - c0)
            return h0 + t * (h1 - h0), l0 + t * (l1 - l0)
    c, h, l = min(pts, key=lambda p: abs(p[0] - vcc))
    return h * vcc / c, l * vcc / c   # fuera de la tabla: proporcional


# -- Salida ----------------------------------------------------------------
# CMOS: un Thevenin {VCC, R_alta} y otro {0, R_baja}, con R sacada de la fila
# de MÁS corriente de cada VCC: R_baja = VOL/IOL, R_alta = (VCC - VOH)/|IOH|.
# Son los garantizados en todo el rango de temperatura: el PEOR caso, más
# flojo que un chip típico.
def salida_cmos(d):
    filas = []
    por_vcc = {}
    for v in d["baja"]:
        c, i, vol = float(v[0]), num(v[1]), expr(v[2], float(v[0]))
        if c not in por_vcc or i > por_vcc[c][0]:
            por_vcc[c] = (i, vol)
    for c, (i, vol) in sorted(por_vcc.items()):
        filas.append(("baja", c, vol / i, "VOL %.2f V a IOL %g mA" % (vol, i * 1e3)))
    por_vcc = {}
    for v in d["alta"]:
        c, i, voh = float(v[0]), abs(num(v[1])), expr(v[2], float(v[0]))
        if c not in por_vcc or i > por_vcc[c][0]:
            por_vcc[c] = (i, voh)
    for c, (i, voh) in sorted(por_vcc.items()):
        filas.append(("alta", c, (c - voh) / i, "VOH %.2f V a IOH -%g mA" % (voh, i * 1e3)))
    return filas


# TTL: la salida baja, como en CMOS (VOL/IOL a la IOL más alta). La alta es un
# seguidor de emisor (un Darlington en la LS): no llega a VCC. El Thevenin es
# {VCC - caida, R}:
#   LS:  caida = 5 - VOH típica (3,4 V a 5 V); R = (VCC max - caida)/|IOS min|,
#        con la salida en corto a masa.
#   ALS: caida = 2 (el VOH mínimo es VCC - 2); R = (5,5 - 2 - 2,25)/|IO min|,
#        de la fila de IO a VO = 2,25 V y VCC = 5,5 V.
def salida_ttl(d):
    filas = [f for f in salida_cmos(d) if f[0] == "baja"]
    if "alta_tipica" in d:
        c, i, voh = float(d["alta_tipica"][0]), num(d["alta_tipica"][1]), float(d["alta_tipica"][2])
        caida = c - voh
        vmax, ios = float(d["corto"][0]), abs(num(d["corto"][1]))
        r = (vmax - caida) / ios
        nota = "VOH tip %.1f V a %g V; IOS min %g mA a %g V" % (voh, c, ios * 1e3, vmax)
    else:
        caida = 2.0
        vcc, vo, io = float(d["salida"][0]), float(d["salida"][1]), abs(num(d["salida"][2]))
        r = (vcc - caida - vo) / io
        nota = "VOH min VCC-2; IO min %g mA a VO %.2f V y %g V" % (io * 1e3, vo, vcc)
    return filas, caida, r, nota


# -- Entrada ---------------------------------------------------------------
# TTL: un Thevenin {VCC - 0,7, R} que da IIL a VI = 0,4 V con VCC nominal:
# R = (VCC - 0,7 - 0,4)/|IIL|. Reproduce la carga a nivel bajo (el fan-out) y
# pone a 1 una entrada al aire; a nivel alto saca algo de corriente cuando la
# de verdad mete IIH (20 uA): el error está del lado del 1, que no cambia el
# nivel. CMOS: no carga (II es de microamperios).
def entrada(d):
    if d["tecnologia"][0] != "TTL":
        return None, "CMOS: II %s A, sin carga" % d.get("ii", ["", "?"])[1]
    vnom = float(d["vcc"][1])
    vi, iil = float(d["iil"][0]), abs(num(d["iil"][1]))
    r = (vnom - 0.7 - vi) / iil
    return r, "IIL %g mA a VI %.1f V" % (iil * 1e3, vi)


# Tolera si el máximo de VI es una tensión fija, no «VCC»: con VCC baja, la
# entrada acepta más que VCC (LVC y AHC a 3,3 V con 5 V; las TTL, hasta 7 V).
def tolera(d):
    return d["vi"][1] != "VCC"


# -- Retardo ---------------------------------------------------------------
# Una fila por cada VCC de la hoja, con tPLH y tPHL por separado: el típico
# de cada uno, y sin típico (la ALS), el máximo, y se dice. De las cargas que
# dé la hoja a esa VCC, la más cercana a 50 pF —la de casi todas, y así se
# comparan—. La pieza interpola en VCC entre las filas, y fuera de ellas se
# queda con la más cercana. Una fila de la hoja:
#   tpd VCC CL tPLH_tip tPLH_max tPHL_tip tPHL_max      (- si no lo da)
def retardos(d):
    filas = [(float(v[0]), v[1], num(v[2]), num(v[3]), num(v[4]), num(v[5])) for v in d["tpd"]]
    out = []
    for vcc in sorted({f[0] for f in filas}):
        cand = [f for f in filas if f[0] == vcc]
        cand.sort(key=lambda f: abs(num(f[1]) - 50e-12) if f[1] != "?" else 1.0)
        _, cl, lh_t, lh_m, hl_t, hl_m = cand[0]
        cl_txt = "CL ?" if cl == "?" else "CL %g pF" % (num(cl) * 1e12)
        if lh_t is not None and hl_t is not None:
            out.append((vcc, lh_t, hl_t, "tip, %s" % cl_txt))
        else:
            out.append((vcc, lh_m, hl_m, "SIN TIPICO: max, %s" % cl_txt))
    return out


# El de la VCC nominal (o la más cercana), el mayor de los dos sentidos: para
# las tablas de un vistazo
def retardo(d):
    vnom = float(d["vcc"][1])
    vcc, lh, hl, nota = min(retardos(d), key=lambda r: abs(r[0] - vnom))
    return max(lh, hl), "%s a %g V" % (nota, vcc)


def f3(x):
    return ("%.3g" % x)


def genera():
    out = ["# familias.modelo: la ficha de MODELO de cada familia, para la pieza `Logica` (L1).",
           "# La escribe biblioteca/herramientas/deriva_familias.py desde los .datos; no se edita a mano.",
           "# Las reglas: doc/analisis_logica_7400.md §3.1. Todo es el PEOR caso garantizado,",
           "# salvo el retardo (el tipico). Los .datos estan transcritos a mano y contrastados",
           "# con los PDF de doc/refs/logica (doc/fuentes.md §5).",
           "#",
           "# familia F TECNOLOGIA vcc MIN NOM MAX tolera SI|NO     (de DOCUMENTO)",
           "#   umbral VCC VIH VIL           (* = fijo; si no, por filas, interpolando)",
           "#   salida baja|alta VCC R_ohm   (alta: Thevenin a VCC; TTL: a VCC - caida)",
           "#   caida V                      (solo TTL)",
           "#   entrada R_ohm                (solo TTL: Thevenin a VCC - 0,7)",
           "#   tpd VCC tPLH tPHL            (una fila por VCC de la hoja; se interpola)",
           ""]
    for fichero in sorted(glob.glob(os.path.join(DIR, "*.datos"))):
        d = lee(fichero)
        fam = d["familia"][0]
        tec = d["tecnologia"][0]
        v = d["vcc"]
        out.append("familia %s %s vcc %s %s %s tolera %s     (de %s)"
                   % (fam, tec, v[0], v[1], v[2], "SI" if tolera(d) else "NO", d["documento"][0]))
        for c, vih, vil in umbrales(d):
            out.append("  umbral %s %s %s" % (c, vih, vil))
        vnom = float(v[1])
        vih, vil = umbral_a(d, vnom)
        out.append("  # a %g V: VIH %.2f, VIL %.2f" % (vnom, vih, vil))
        if tec == "TTL":
            filas, caida, r, nota = salida_ttl(d)
            for lado, c, rr, n in filas:
                out.append("  salida %s %g %s   # %s" % (lado, c, f3(rr), n))
            out.append("  salida alta * %s   # %s" % (f3(r), nota))
            out.append("  caida %s" % f3(caida))
        else:
            for lado, c, rr, n in salida_cmos(d):
                out.append("  salida %s %g %s   # %s" % (lado, c, f3(rr), n))
        r, nota = entrada(d)
        if r is not None:
            out.append("  entrada %s   # %s" % (f3(r), nota))
        else:
            out.append("  # entrada: %s" % nota)
        for vcc, lh, hl, nota in retardos(d):
            out.append("  tpd %g %sn %sn   # tPLH, tPHL; %s" % (vcc, "%.3g" % (lh * 1e9),
                                                              "%.3g" % (hl * 1e9), nota))
        out.append("")
    return "\n".join(out)


if __name__ == "__main__":
    texto = genera()
    if "--comprueba" in sys.argv:
        viejo = open(SALIDA, encoding="utf-8").read() if os.path.exists(SALIDA) else ""
        if viejo != texto:
            sys.exit("familias.modelo no esta al dia: python3 deriva_familias.py")
        print("familias.modelo al dia")
    else:
        with open(SALIDA, "w", encoding="utf-8", newline="\n") as fh:
            fh.write(texto)
        print(texto)
