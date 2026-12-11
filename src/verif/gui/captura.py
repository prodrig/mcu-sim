#!/usr/bin/env python3
# =============================================================================
# captura.py — Las sondas de la ventana: T_CAPTURA y T_CAMBIOS
#
# Fases B y B2 del analizador logico y osciloscopio (doc/analisis_analizador_logico.md
# §4 y §7): la ventana pide unas sondas, con la sintaxis de --sonda, y el modelo
# le manda CADA cambio de cada una con su instante exacto. Este script hace de
# ventana (ventana.py) contra el mcu-sim de verdad y placas/sondas_demo.xml -un
# reloj de 100 kHz que cuenta un 74HC393-, y para saber si lo que llega es
# verdad graba LAS MISMAS sondas en un VCD (--vcd, la fase A) en la misma
# ejecucion: los dos tienen que decir lo mismo.
#
#   C1  la captura pedida antes de arrancar graba desde t = 0: el aviso dice
#       que es cada sonda; el primer T_CAMBIOS trae un registro por sonda en
#       t = 0; los T_CAMBIOS se cubren uno detras de otro sin huecos; y cada
#       sonda -de nodo y de observable, digital y analogica- da EXACTAMENTE
#       los mismos cambios que el VCD. Un flanco, unos 3 bytes;
#   C2  en marcha: una captura que empieza en t > 0, con sus valores de
#       partida en ese instante; otra que la reemplaza (otro id); y una sin
#       sondas, que la apaga: despues, ningun T_CAMBIOS mas;
#   C3  lo que no vale -una sonda que no existe, un modo que no existe, un
#       T_CAPTURA sin cabecera- se rechaza con un aviso, y sigue la anterior;
#   C4  CAP_HUECOS con una cola de 4 registros, que el reloj llena entre dos
#       vueltas del enlace: hay huecos, cada uno dicho en la cabecera y con un
#       registro por sonda en su final, ninguno con cambios dentro, y fuera de
#       los huecos lo mismo que el VCD;
#   C5  CAP_COMPLETA con la misma cola y una ventana que tarda en leer: la
#       simulacion la espera, y no falta ni un flanco;
#   C6  sin T_CAPTURA no llega ningun T_CAMBIOS: lo de siempre no cambia;
#   C7  (fase B2) LA LEY: un RC de 1 ms que un reloj de 100 Hz carga y
#       descarga. La tension y la corriente del condensador llegan como
#       EXPONENCIALES, cada una en el instante en que empieza -la de un flanco,
#       en su picosegundo-, y no una por muestra: unas pocas por flanco, las de
#       los pasos de τ/5 en los que el modelo ve otra asintota (la resistencia
#       y el condensador se resuelven por relajacion); y cada paso del VCD -lo
#       que deja ver el condensador va a escalones, los de sus pasos- es el
#       valor de la ley en ese paso;
#   C8  (fase B2) LAS RECTAS: la energia del mismo condensador, que la pieza no
#       sabe escribir con una ley, llega en tramos rectos, y ninguna muestra
#       del VCD queda a mas de la banda muerta de ellos.
#
#   make -f Makefile.mcu-sim gui-captura
#   python3 verif/gui/captura.py [--sim build/mcu-sim]
#
# Hay que ejecutarlo desde src/. Codigo de salida 0 si todo va bien.
# =============================================================================
import argparse
import os
import socket
import sys
import tempfile
import time

AQUI = os.path.dirname(os.path.abspath(__file__))
sys.path.insert(0, AQUI)
sys.path.insert(0, os.path.dirname(AQUI))

import ventana  # noqa: E402
from ventana import (Ventana, arranque, check, grupo, arranca, termina, saludo_hasta_listo,  # noqa: E402
                     fin, aviso, captura, cambios, estado,
                     T_CAMBIOS, T_AVISO, T_FIN, T_ESTADO, N_INFO, N_AVISO,
                     CAP_HUECOS, CAP_COMPLETA, CC_Z, CC_ANALOGICA)
from ondas import lee_vcd  # noqa: E402

DEMO = "placas/sondas_demo.xml"
SONDAS = ["ck", "qa", "qd", "clr:analogica:0", "LD1.encendido"]
NOMBRES_VCD = ["ck", "qa", "qd", "clr", "LD1.encendido"]

# C7 y C8: un RC de 1 ms, cargado y descargado por un reloj de 100 Hz
RC = """<placa nombre="rc">
  <nodo id="ck" bus="si"/><nodo id="c" bus="si"/><nodo id="gnd" bus="si"/>
  <componente tipo="Gnd" id="G1"><pin nombre="pin" nodo="gnd"/></componente>
  <componente tipo="ExtClock" id="OSC" hz="100"><pin nombre="out" nodo="ck"/></componente>
  <componente tipo="Resistencia" id="R1" r="1000"><pin nombre="a" nodo="ck"/><pin nombre="b" nodo="c"/></componente>
  <componente tipo="Condensador" id="C1" c_uf="1" v_max="16">
    <pin nombre="mas" nodo="c"/><pin nombre="menos" nodo="gnd"/></componente>
</placa>
"""


def vcd_args(vcd, sondas=SONDAS):
    a = ["--vcd", vcd]
    for s in sondas:
        a += ["--sonda", s]
    return a


def recoge(v, seg=60, al_estado=None):
    """Todo hasta T_FIN: ([T_CAMBIOS leidos], [avisos], fin). `al_estado(t_ns)`,
    si se da, se llama con cada T_ESTADO"""
    cam, avs = [], []
    while True:
        t, c = v.recibe(seg=seg)
        if t is None:
            return cam, avs, None
        if t == T_CAMBIOS:
            cam.append(cambios(c) + (len(c),))
        elif t == T_AVISO:
            avs.append(aviso(c))
        elif t == T_ESTADO and al_estado:
            al_estado(estado(c)[1])
        elif t == T_FIN:
            return cam, avs, fin(c)


def ondas_de(cam, n_sondas, ident=None):
    """{sonda: [(t_ps, valor)]} con los cambios de verdad: a igual instante el
    ultimo, y lo que no cambia fuera. Digital: '0', '1', 'z'; analogica: float"""
    r = {k: [] for k in range(n_sondas)}
    for t0, t1, h0, h1, cap, regs, _ in cam:
        if ident is not None and cap != ident:
            continue
        for t, k, clase, val in regs:
            x = "z" if clase == CC_Z else (val if clase == CC_ANALOGICA else str(int(val)))
            o = r[k]
            if o and o[-1][0] == t:
                o[-1] = (t, x)
            else:
                o.append((t, x))
    for k in r:
        limpio = []
        for t, x in r[k]:
            if limpio and limpio[-1][1] == x:
                continue
            limpio.append((t, x))
        r[k] = limpio
    return r


def igual(a, b, analogica):
    if len(a) != len(b):
        return False
    for (ta, xa), (tb, xb) in zip(a, b):
        if ta != tb:
            return False
        if analogica:
            if isinstance(xa, str) or isinstance(xb, str):
                if xa != xb:
                    return False
            elif abs(xa - xb) > 1e-5 * max(1.0, abs(xb)):
                return False
        elif xa != xb:
            return False
    return True


def parecido(mia, ref, tol_ps, analogica):
    """Cada cambio de `mia` es uno de `ref` con el mismo valor, a `tol_ps`
    como mucho, y no le faltan mas que los que se juntan en un periodo"""
    for t, x in mia:
        if not any(abs(t - tr) <= tol_ps and
                   (abs(x - xr) <= 1e-5 * max(1.0, abs(xr)) if analogica and not isinstance(x, str)
                    else x == xr) for tr, xr in ref):
            return False
    return len(mia) >= len(ref) - 2


def vcd_limpio(o):
    """La onda de un VCD, sin repetidos (los valores iniciales repetidos)"""
    r = []
    for t, x in o:
        if isinstance(x, str):
            x = x.lower()
        if r and r[-1][1] == x:
            continue
        if r and r[-1][0] == t:
            r[-1] = (t, x)
        else:
            r.append((t, x))
    return r


def sesion(sim, args, antes=None, en_marcha=None, ritmo=ventana.RIT_LIBRE, rcvbuf=None,
           lento=0.0, seg=120, factor=1.0):
    """Una ejecucion con la ventana. `antes(v)` manda lo que va antes de
    T_ARRANCA; `en_marcha(v, t_ns)` se llama con cada T_ESTADO. Con `rcvbuf`
    la ventana tiene un buzon pequeño, y con `lento` no lee durante esos
    segundos tras arrancar. (cam, avisos, fin, rc, out)"""
    v = Ventana()
    if rcvbuf:
        v.srv.setsockopt(socket.SOL_SOCKET, socket.SO_RCVBUF, rcvbuf)
    p = arranca(sim, args, v.puerto)
    try:
        if not v.acepta():
            return [], [], None, None, ""
        saludo_hasta_listo(v)
        if antes:
            antes(v)
        arranque(v, ritmo, factor)
        if lento:
            time.sleep(lento)
        cam, avs, f = recoge(v, seg=seg, al_estado=(lambda t: en_marcha(v, t)) if en_marcha else None)
        rc, out, _ = termina(p)
    finally:
        if p.poll() is None:
            p.kill()
        v.cierra()
    return cam, avs, f, rc, out


def contiguos(cam):
    """Cada T_CAMBIOS empieza donde acabo el anterior, y sus registros caen
    dentro de lo que cubre"""
    ok = True
    for a, b in zip(cam, cam[1:]):
        if b[4] == a[4] and b[0] != a[1] and b[2] == b[3]:
            ok = False
    for t0, t1, h0, h1, cap, regs, _ in cam:
        if any(t < t0 or t > t1 for t, _, _, _ in regs):
            ok = False
    return ok


def main():
    a = argparse.ArgumentParser()
    a.add_argument("--sim", default="build/mcu-sim")
    sim = a.parse_args().sim
    tmp = tempfile.mkdtemp(prefix="captura_")

    # ------------------------------------------------------------------------
    grupo("C1 Antes de arrancar: desde t = 0, y lo mismo que el VCD")
    vcd = os.path.join(tmp, "c1.vcd")
    cam, avs, f, rc, out = sesion(sim, [DEMO, "--ms=1"] + vcd_args(vcd),
                                  antes=lambda v: captura(v, 41, SONDAS))
    check(f is not None and rc == 0, "la ejecucion acaba bien, con T_FIN")
    info = [x for x in avs if x[0] == N_INFO and x[3].startswith("captura 41")]
    check(info and "5 sondas" in info[0][3] and "0 ck: nodo ck, digital, umbral 1.65 V" in info[0][3] and
          "4 LD1.encendido: observable encendido de LD1, digital" in info[0][3],
          "un aviso N_INFO dice que es cada sonda: %r" % (info[0][3].splitlines()[:2] if info else None))
    check(cam and all(c[4] == 41 for c in cam), "%d T_CAMBIOS, todos de la captura 41" % len(cam))
    primero = cam[0] if cam else (0, 0, 0, 0, 0, [], 0)
    inicio = [r for r in primero[5] if r[0] == 0]
    check(primero[0] == 0 and sorted(set(k for _, k, _, _ in inicio)) == list(range(5)),
          "el primero empieza en t = 0 con un registro por sonda (los valores de partida)")
    check(contiguos(cam) and all(c[2] == c[3] for c in cam),
          "cada uno empieza donde acabo el anterior, sin huecos")
    o, _, _, _ = lee_vcd(vcd) if os.path.exists(vcd) else ({}, "", {}, [])
    mias = ondas_de(cam, 5, 41)
    for k, nom in enumerate(NOMBRES_VCD):
        an = ":analogica" in SONDAS[k]
        ref = vcd_limpio(o.get("sondas-demo." + nom, o.get(nom, [])))
        if "." not in nom:
            check(len(ref) > 1 and igual(mias[k], ref, an),
                  "%s: %d cambios, los mismos que el VCD (%d)" % (SONDAS[k], len(mias[k]), len(ref)))
        else:
            # Un observable se muestrea: el VCD y la captura lo miran en el
            # mismo instante, desde dos procesos, y el orden de los deltas
            # decide si ven ya el valor nuevo de la pieza o el de antes
            check(len(ref) > 1 and parecido(mias[k], ref, 10 ** 6, an),
                  "%s: %d cambios, los del VCD con un periodo de muestreo de diferencia como mucho (%d)"
                  % (SONDAS[k], len(mias[k]), len(ref)))
    regs = sum(len(c[5]) for c in cam)
    byts = sum(c[6] - 40 for c in cam)
    check(regs and byts / regs < 5.0, "%d registros en %d bytes: %.2f bytes por registro"
          % (regs, byts, byts / max(regs, 1)))

    # ------------------------------------------------------------------------
    grupo("C2 En marcha: empezar, reemplazar y apagar")
    estado_c2 = {"fase": 0}

    def c2(v, t):
        if estado_c2["fase"] == 0 and t >= 1000000:
            captura(v, 7, ["qa", "qb"])
            estado_c2["fase"] = 1
        elif estado_c2["fase"] == 1 and t >= 3000000:
            captura(v, 8, ["qc"])
            estado_c2["fase"] = 2
        elif estado_c2["fase"] == 2 and t >= 5000000:
            captura(v, 9, [])
            estado_c2["fase"] = 3
    cam, avs, f, rc, out = sesion(sim, [DEMO, "--ms=8"], en_marcha=c2, ritmo=ventana.RIT_REAL,
                                  factor=0.002)
    c7 = [c for c in cam if c[4] == 7]
    c8 = [c for c in cam if c[4] == 8]
    check(c7 and c7[0][0] >= 1000000 * 1000 and sorted(set(r[1] for r in c7[0][5] if r[0] == c7[0][0])) == [0, 1],
          "la captura 7 empieza en t = %.3f ms, con sus dos valores de partida ahi"
          % ((c7[0][0] / 1e9) if c7 else -1))
    o7 = ondas_de(c7, 2)
    check(len(o7[0]) > 50 and len(o7[1]) > 25, "y graba: %d cambios de qa, %d de qb" % (len(o7[0]), len(o7[1])))
    check(c8 and c7 and c8[0][0] >= c7[-1][1] and all(r[1] == 0 for c in c8 for r in c[5]),
          "la 8 la reemplaza: empieza donde acabo la 7, con su unica sonda (qc)")
    apagada = [i for i, x in enumerate(avs) if "captura 9: sin sondas, apagada" in x[3]]
    ultimo = max([c[1] for c in cam] or [0])
    check(apagada and avs[apagada[0]][1] * 1000 >= ultimo,
          "la 9, sin sondas, la apaga: ningun cambio despues (el ultimo, en %.3f ms)" % (ultimo / 1e9))

    # ------------------------------------------------------------------------
    grupo("C3 Lo que no vale se rechaza, y sigue la anterior")
    # Los cuatro malos salen en el T_ESTADO de 0.5 ms y la simulacion dura 6:
    # 2.5 s de reloj de margen para que lleguen antes del final. Con 3 ms y a
    # partir de 1 ms, el 2026-12-11 en Ubuntu 26.04 solo llego el primer
    # rechazo: el T_ESTADO se leyo tarde -la maquina iba cargada-, los otros
    # tres llegaron con la simulacion ya acabada, y lo que llega despues del
    # final no se aplica (a proposito). El instante en que salieron y el del
    # ultimo T_ESTADO van en el mensaje, para que un fallo diga si fue eso.
    estado_c3 = {"fase": 0, "t_malos": None, "t_ultimo": 0}

    def c3(v, t):
        estado_c3["t_ultimo"] = t
        if estado_c3["fase"] == 0:
            captura(v, 1, ["qa"])
            estado_c3["fase"] = 1
        elif estado_c3["fase"] == 1 and t >= 500000:
            captura(v, 2, ["qa", "nada"])
            captura(v, 3, ["qa"], modo=5)
            v.manda(ventana.T_CAPTURA, b"\x01\x02")
            captura(v, 4, ["LD1.brillo"])
            estado_c3["fase"] = 2
            estado_c3["t_malos"] = t
    cam, avs, f, rc, out = sesion(sim, [DEMO, "--ms=6"], en_marcha=c3, ritmo=ventana.RIT_REAL,
                                  factor=0.002)
    textos = [x[3] for x in avs if x[0] == N_AVISO]
    cuando = "" if all(any(d in x for x in textos) for d in ("T_CAPTURA 3", "de 2 bytes", "brillo")) else \
        " (salieron con t = %s ns; ultimo T_ESTADO, %d ns)" % (estado_c3["t_malos"], estado_c3["t_ultimo"])
    for debe, que in (("T_CAPTURA 2 rechazada: T_CAPTURA nada: no es un nodo de la placa", "una sonda que no existe"),
                      ("T_CAPTURA 3 rechazada: el modo 5 no existe", "un modo que no existe"),
                      ("T_CAPTURA de 2 bytes, sin cabecera", "un T_CAPTURA sin cabecera"),
                      ("la pieza LD1 no deja ver 'brillo'", "un observable que la pieza no tiene")):
        hay = any(debe in x for x in textos)
        check(hay, "%s: %s%s" % (que, debe, "" if hay else cuando))
    check(cam and all(c[4] == 1 for c in cam) and max(c[1] for c in cam) > 5 * 10 ** 9,
          "y la 1 sigue hasta el final (%.2f ms)" % (max([c[1] for c in cam] or [0]) / 1e9))

    # ------------------------------------------------------------------------
    grupo("C4 Con huecos: una cola de 4 registros, que el reloj llena")
    vcd4 = os.path.join(tmp, "c4.vcd")
    cam, avs, f, rc, out = sesion(sim, [DEMO, "--ms=2"] + vcd_args(vcd4, ["ck", "qa"]),
                                  antes=lambda v: captura(v, 5, ["ck", "qa"], modo=CAP_HUECOS, max_cambios=4))
    huecos = [(c[2], c[3]) for c in cam if c[3] > c[2]]
    check(len(huecos) > 5, "%d huecos, cada uno en la cabecera de su T_CAMBIOS" % len(huecos))
    resinc = all(sorted(set(r[1] for r in c[5] if r[0] == c[3])) == [0, 1] for c in cam if c[3] > c[2])
    check(huecos and resinc, "y en el final de cada uno, un registro por sonda")
    dentro = [r for c in cam for r in c[5] for h in huecos if h[0] < r[0] < h[1]]
    check(not dentro, "ningun cambio dentro de un hueco")
    o4, _, _, _ = lee_vcd(vcd4) if os.path.exists(vcd4) else ({}, "", {}, [])
    mias = ondas_de(cam, 2)
    ref = vcd_limpio(o4.get("sondas-demo.ck", o4.get("ck", [])))

    def fuera(onda):
        return [(t, x) for t, x in onda if not any(h0 <= t <= h1 for h0, h1 in huecos)]
    vistos = set(fuera(mias[0]))
    check(ref and vistos and vistos <= set(ref) | set((h1, x) for _, h1 in huecos for x in "01"),
          "fuera de los huecos, ck dice lo que el VCD (%d de %d cambios)" % (len(vistos), len(ref)))

    # ------------------------------------------------------------------------
    grupo("C5 Completa: la misma cola de 4, y no falta nada")
    vcd5 = os.path.join(tmp, "c5.vcd")
    cam, avs, f, rc, out = sesion(sim, [DEMO, "--ms=20"] + vcd_args(vcd5, ["ck", "qa", "qd"]),
                                  antes=lambda v: captura(v, 6, ["ck", "qa", "qd"], modo=CAP_COMPLETA,
                                                          max_cambios=4),
                                  rcvbuf=4096, lento=1.5)
    check(f is not None and not [c for c in cam if c[3] > c[2]], "ni un hueco")
    o5, _, _, _ = lee_vcd(vcd5) if os.path.exists(vcd5) else ({}, "", {}, [])
    mias = ondas_de(cam, 3)
    for k, nom in enumerate(["ck", "qa", "qd"]):
        ref = vcd_limpio(o5.get("sondas-demo." + nom, o5.get(nom, [])))
        check(ref and igual(mias[k], ref, False),
              "%s: %d cambios, todos los del VCD (%d)" % (nom, len(mias[k]), len(ref)))
    check(len(mias[0]) >= 4000, "el reloj de 100 kHz, 20 ms: %d flancos" % len(mias[0]))

    # ------------------------------------------------------------------------
    grupo("C6 Sin T_CAPTURA, ningun T_CAMBIOS")
    cam, avs, f, rc, out = sesion(sim, [DEMO, "--ms=1"])
    check(f is not None and not cam, "la ejecucion de siempre: ni un T_CAMBIOS")

    # ------------------------------------------------------------------------
    grupo("C7 La ley: el condensador manda su exponencial, no sus muestras")
    rc = os.path.join(tmp, "rc.xml")
    with open(rc, "w", encoding="utf-8") as fh:
        fh.write(RC)
    vcd7 = os.path.join(tmp, "c7.vcd")
    cam, avs, f, rc_, out = sesion(sim, [rc, "--ms=30"] + vcd_args(vcd7, ["C1.tension:analogica",
                                                                          "C1.corriente:analogica", "ck"]),
                                   antes=lambda v: captura(v, 70, ["C1.tension:analogica:1e-6",
                                                                   "C1.corriente:analogica:1e-9", "ck"]))
    regs = {k: [(t, c, x) for c0 in cam for (t, k2, c, x) in c0[5] if k2 == k] for k in range(3)}
    tens, corr, ck = regs[0], regs[1], regs[2]
    flancos = [t for t, c, x in ck][1:]
    check(f is not None and tens and all(c == ventana.CC_EXPONENCIAL for t, c, x in tens),
          "la tension llega en EXPONENCIALES: %d registros" % len(tens))
    check(len(flancos) >= 5 and all(any(t == tf for t, c, x in tens) for tf in flancos),
          "una en el picosegundo de cada flanco del reloj (%d)" % len(flancos))
    tau = tens[-1][2][2] if tens else 0
    check(abs(tau - 1.0001e-3) < 1e-7, "τ = %.4f ms: 1 kohm y la ESR de 0,1, por 1 uF" % (tau * 1e3))
    o7, _, _, _ = lee_vcd(vcd7) if os.path.exists(vcd7) else ({}, "", {}, [])
    US = 10 ** 6

    def en_su_paso(regs, t):
        # Lo que deja ver la pieza en t es su valor en su ultimo paso: la ley
        # en vigor, en el instante en que empezo
        ts = [r[0] for r in regs if r[0] <= t]
        return ventana.valor_tramos(regs, ts[-1]) if ts else None

    def cerca(regs, ref):
        # el VCD y la captura miran desde dos procesos: vale lo de esa muestra
        # o lo de la anterior
        return max([min(abs(en_su_paso(regs, t) - x), abs(en_su_paso(regs, t - US) - x))
                    for t, x in ref if t > US] or [1.0])
    ref = o7.get("C1.tension", [])
    peor = cerca(tens, ref)
    check(len(ref) > 50 and peor < 1e-5 and len(tens) <= len(ref) + 3,
          "cada uno de los %d escalones del VCD es la ley en su paso: %.1g V de diferencia como "
          "mucho; con una banda de 1 uV, una ley por paso (%d) para 30 000 muestras"
          % (len(ref), peor, len(tens)))
    # Con la banda de omision -la milesima de la escala, 19 mV- una ley que se
    # aparta menos no se manda: menos registros, y a menos de la banda
    cam_b, _, _, _, _ = sesion(sim, [rc, "--ms=30"] + vcd_args(os.path.join(tmp, "c7b.vcd"),
                                                               ["C1.tension:analogica"]),
                               antes=lambda v: captura(v, 71, ["C1.tension:analogica"]))
    tb = [(t, c, x) for c0 in cam_b for (t, k, c, x) in c0[5] if k == 0]
    # (en el instante de cada escalon del VCD -el de un paso del modelo, o la
    # muestra siguiente- la curva pasa por su valor)
    peorb = max([min(abs(ventana.valor_tramos(tb, t) - x), abs(ventana.valor_tramos(tb, t - US) - x))
                 for t, x in ref if t > US] or [1.0])
    check(tb and len(tb) < len(tens) / 2 and peorb < 0.0192,
          "con la banda de omision (19 mV): %d leyes, a %.1f mV como mucho" % (len(tb), peorb * 1e3))
    refi = o7.get("C1.corriente", [])
    peori = cerca(corr, refi)
    check(corr and all(c == ventana.CC_EXPONENCIAL for t, c, x in corr) and peori < 1e-8,
          "y la corriente, igual: %d leyes, %.1g A de diferencia" % (len(corr), peori))

    # ------------------------------------------------------------------------
    grupo("C8 Las rectas: lo que no tiene ley, en tramos rectos con su banda")
    vcd8 = os.path.join(tmp, "c8.vcd")
    banda = 1e-7
    cam, avs, f, rc_, out = sesion(sim, [rc, "--ms=12"] + vcd_args(vcd8, ["C1.energia:analogica"]),
                                   antes=lambda v: captura(v, 80, ["C1.energia:analogica:%g" % banda]))
    ene = [(t, c, x) for c0 in cam for (t, k, c, x) in c0[5] if k == 0]
    check(ene and ene[0][1] == ventana.CC_ANALOGICA and all(c == ventana.CC_RECTA for t, c, x in ene[1:]),
          "la energia llega en RECTAS, tras el valor de partida: %d registros" % len(ene))
    o8, _, _, _ = lee_vcd(vcd8) if os.path.exists(vcd8) else ({}, "", {}, [])
    ref = o8.get("C1.energia", [])

    def vcd_en(t):
        v = None
        for tr, x in ref:
            if tr > t:
                break
            v = x
        return v
    # Cada muestra (cada 1 us); el VCD y la captura la miran desde dos
    # procesos, asi que vale la de ese instante o la del anterior
    ultimo = ene[-1][0] if ene else 0
    peor = 0.0
    n = 0
    for t in range(0, ultimo + 1, 10 ** 6):
        x = ventana.valor_tramos(ene, t)
        a, b = vcd_en(t), vcd_en(t - 10 ** 6) if t else vcd_en(t)
        if x is None or a is None:
            continue
        peor = max(peor, min(abs(x - a), abs(x - b)))
        n += 1
    check(n > 10000 and peor <= banda * 1.01,
          "las %d muestras quedan a %.2g J de las rectas como mucho (la banda, %g)" % (n, peor, banda))
    check(len(ene) < n / 20, "con %d registros para %d muestras" % (len(ene), n))

    return ventana.resumen("CAPTURA")


if __name__ == "__main__":
    sys.exit(main())
