#!/usr/bin/env python3
# =============================================================================
# ondas.py — Las sondas y el fichero de ondas VCD (fase A del analizador
# lógico, doc/analisis_analizador_logico.md; parts/grabador.h)
#
#   python3 verif/ondas.py --sim build/mcu-sim          (make ondas)
#
# Contra el mcu-sim de verdad y placas/sondas_demo.xml -un reloj de 100 kHz,
# un 74HC393, un condensador de reset y un LED-:
#
#   O1  --valida dice las sondas y no escribe nada
#   O2  el VCD: cabecera, ámbitos, tipos y valores iniciales
#   O3  los nodos digitales, cambio a cambio: el reloj cada 5 µs, cada
#       salida del contador tras la bajada de la anterior con el mismo
#       retardo, y la mitad de flancos que la anterior
#   O4  lo analógico: el condensador de reset bajando a escalones
#   O5  los observables, muestreados: el LED sigue a su nodo con el retraso
#       del periodo de muestreo como mucho, también con --sonda-periodo
#   O6  el umbral y el tipo de una sonda
#       -y la banda muerta de una analogica-
#   O7  dos ejecuciones dan el mismo fichero
#   O8  en un sistema, con el MCU: el blinky en N/u0.PA5 y su LED
#   O9  los errores, cada uno diciendo qué hacer
#   O10 P-25 (doc/todo.md): un condensador se entera de lo de fuera aunque
#       su nodo apenas se mueva -un reloj por una resistencia, un pulsador
#       que se suelta-, visto con las sondas
#   O11 P-25 en las demas piezas que sujetan su nodo con poca resistencia:
#       la fuente con limite y con media, el regulador y el MOSFET, con una
#       carga de menos de 1 mA que cambia
#   O12 P-26: una resistencia de 0,1 ohm -un shunt- entre la fuente y esa
#       carga, y el amplificador cuya entrada y cuya masa se mueven juntas
#   O14 (fase G) el <analizador> de la placa: --valida dice sus sondas, son
#       las de --vcd si no hay ninguna --sonda (y una --sonda las deja), sin
#       --vcd no graban nada, en un sistema con los nombres cualificados, y
#       lo que no vale, cada error diciendo que hacer; y los decodificadores
#       de segundo nivel (§19): de= sobre un id= de antes
#   O13 placas/protocolos_f407.xml, la de los decodificadores de la ventana
#       (fase F): se valida; con vcp_demo, la USART2 en PA2 leida del VCD a
#       115200 8N1 es lo que saca el puente por la consola; con spi_demo, 64
#       lecturas de reloj en PA5 (8 bytes); con i2c_demo, el bus PB6/PB7 en
#       marcha y en reposo alto al acabar
# =============================================================================
import argparse
import os
import re
import subprocess
import sys
import tempfile

AQUI = os.path.dirname(os.path.abspath(__file__))
SRC = os.path.dirname(AQUI)
DEMO = os.path.join(SRC, "placas", "sondas_demo.xml")
SONDAS = ["ck", "qa", "qb", "qc", "qd", "clr:analogica", "CR.tension", "LD1.encendido"]

n_ok = 0
n_mal = 0


def grupo(t):
    print("\n== %s" % t)


def check(c, que):
    global n_ok, n_mal
    if c:
        n_ok += 1
        print("  ok    %s" % que)
    else:
        n_mal += 1
        print("  FALLO %s" % que)


def corre(sim, args):
    r = subprocess.run([sim] + args, cwd=SRC, capture_output=True, text=True, timeout=600)
    return r.returncode, r.stdout, r.stderr


def lee_vcd(ruta):
    """{nombre completo: [(t, valor)]}, la escala, y los tipos"""
    with open(ruta, encoding="utf-8") as f:
        t = f.read()
    ids, tipos, ambito = {}, {}, []
    cuerpo = t.split("$enddefinitions $end", 1)
    for m in re.finditer(r"\$scope module (\S+) \$end|\$upscope \$end|\$var (\w+) (\d+) (\S+) (\S+) \$end",
                         cuerpo[0]):
        if m.group(1):
            ambito.append(m.group(1))
        elif m.group(0).startswith("$upscope"):
            ambito.pop()
        else:
            nombre = ".".join(ambito[1:] + [m.group(5)])
            ids[m.group(4)] = nombre
            tipos[nombre] = m.group(2)
    escala = re.search(r"\$timescale (\S+) \$end", cuerpo[0]).group(1)
    ondas = {n: [] for n in ids.values()}
    tiempos = []
    ahora = None
    for linea in cuerpo[1].splitlines():
        linea = linea.strip()
        if not linea or linea.startswith("$"):
            continue
        if linea.startswith("#"):
            ahora = int(linea[1:])
            tiempos.append(ahora)
        elif linea[0] in "rR":
            v, i = linea[1:].split()
            ondas[ids[i]].append((ahora, float(v)))
        else:
            ondas[ids[linea[1:]]].append((ahora, linea[0]))
    return ondas, escala, tipos, tiempos


RC_RELOJ = """<placa nombre="p25">
  <nodo id="ck" bus="si"/><nodo id="gnd" bus="si"/><nodo id="c"/>
  <componente tipo="Gnd" id="G1"><pin nombre="pin" nodo="gnd"/></componente>
  <componente tipo="ExtClock" id="OSC" hz="1000"><pin nombre="out" nodo="ck"/></componente>
  <componente tipo="Resistencia" id="R1" r="%s"><pin nombre="a" nodo="ck"/><pin nombre="b" nodo="c"/></componente>
  <componente tipo="Condensador" id="C1" c_uf="0.01" v_max="16"><pin nombre="mas" nodo="c"/><pin nombre="menos" nodo="gnd"/></componente>
</placa>
"""


# O11: una carga de menos de 1 mA, por una resistencia desde un reloj, sobre
# la pieza que sujeta el nodo
P25_PIEZAS = {
    "fl": """<placa nombre="fl">
  <nodo id="vcc" bus="si"/><nodo id="ck" bus="si"/><nodo id="gnd" bus="si"/>
  <componente tipo="Gnd" id="G1"><pin nombre="pin" nodo="gnd"/></componente>
  <componente tipo="Fuente" id="F1" v="3.3" limite_ma="0.5"><pin nombre="pin" nodo="vcc"/></componente>
  <componente tipo="ExtClock" id="OSC" hz="1000"><pin nombre="out" nodo="ck"/></componente>
  <componente tipo="Resistencia" id="R1" r="4700"><pin nombre="a" nodo="vcc"/><pin nombre="b" nodo="ck"/></componente>
</placa>
""",
    "fm": """<placa nombre="fm">
  <nodo id="vcc" bus="si"/><nodo id="ck" bus="si"/><nodo id="gnd" bus="si"/>
  <componente tipo="Gnd" id="G1"><pin nombre="pin" nodo="gnd"/></componente>
  <componente tipo="Fuente" id="F1" v="3.3" media_ms="20"><pin nombre="pin" nodo="vcc"/></componente>
  <componente tipo="ExtClock" id="OSC" hz="1000"><pin nombre="out" nodo="ck"/></componente>
  <componente tipo="Resistencia" id="R1" r="10000"><pin nombre="a" nodo="vcc"/><pin nombre="b" nodo="ck"/></componente>
</placa>
""",
    "rg": """<placa nombre="rg">
  <nodo id="vin" bus="si"/><nodo id="vout" bus="si"/><nodo id="ck" bus="si"/><nodo id="gnd" bus="si"/>
  <componente tipo="Gnd" id="G1"><pin nombre="pin" nodo="gnd"/></componente>
  <componente tipo="Fuente" id="F1" v="9"><pin nombre="pin" nodo="vin"/></componente>
  <componente tipo="Regulador" id="U1" v="5" caida="2" iq_ma="0"><pin nombre="entrada" nodo="vin"/><pin nombre="salida" nodo="vout"/><pin nombre="gnd" nodo="gnd"/></componente>
  <componente tipo="ExtClock" id="OSC" hz="1000"><pin nombre="out" nodo="ck"/></componente>
  <componente tipo="Resistencia" id="R1" r="10000"><pin nombre="a" nodo="vout"/><pin nombre="b" nodo="ck"/></componente>
</placa>
""",
    "rr": """<placa nombre="rr">
  <nodo id="vcc" bus="si"/><nodo id="x" bus="si"/><nodo id="ck" bus="si"/><nodo id="gnd" bus="si"/>
  <componente tipo="Gnd" id="G1"><pin nombre="pin" nodo="gnd"/></componente>
  <componente tipo="Fuente" id="F1" v="3.3"><pin nombre="pin" nodo="vcc"/></componente>
  <componente tipo="Resistencia" id="R0" r="0.1"><pin nombre="a" nodo="vcc"/><pin nombre="b" nodo="x"/></componente>
  <componente tipo="ExtClock" id="OSC" hz="1000"><pin nombre="out" nodo="ck"/></componente>
  <componente tipo="Resistencia" id="R1" r="10000"><pin nombre="a" nodo="x"/><pin nombre="b" nodo="ck"/></componente>
</placa>
""",
    "am": """<placa nombre="am">
  <nodo id="ck" bus="si"/><nodo id="vcc" bus="si"/><nodo id="sal" bus="si"/>
  <componente tipo="Fuente" id="F1" v="12"><pin nombre="pin" nodo="vcc"/></componente>
  <componente tipo="ExtClock" id="OSC" hz="1000"><pin nombre="out" nodo="ck"/></componente>
  <componente tipo="Amplificador" id="U1" ganancia="2" offset="1.5"><pin nombre="entrada" nodo="ck"/><pin nombre="salida" nodo="sal"/><pin nombre="vcc" nodo="vcc"/><pin nombre="gnd" nodo="ck"/></componente>
</placa>
""",
    "mo": """<placa nombre="mo">
  <nodo id="d" bus="si"/><nodo id="ck" bus="si"/><nodo id="gnd" bus="si"/><nodo id="g" bus="si"/>
  <componente tipo="Gnd" id="G1"><pin nombre="pin" nodo="gnd"/></componente>
  <componente tipo="Fuente" id="FG" v="5"><pin nombre="pin" nodo="g"/></componente>
  <componente tipo="Mosfet" id="Q1" diodo="no"><pin nombre="drenador" nodo="d"/><pin nombre="fuente" nodo="gnd"/><pin nombre="puerta" nodo="g"/></componente>
  <componente tipo="ExtClock" id="OSC" hz="1000"><pin nombre="out" nodo="ck"/></componente>
  <componente tipo="Resistencia" id="R1" r="10000"><pin nombre="a" nodo="ck"/><pin nombre="b" nodo="d"/></componente>
</placa>
""",
}


def p25_pieza(sim, tmp, cual, ms, sondas):
    f = os.path.join(tmp, "%s.xml" % cual)
    with open(f, "w", encoding="utf-8") as fh:
        fh.write(P25_PIEZAS[cual])
    v = os.path.join(tmp, "%s.vcd" % cual)
    rc, out, err = corre(sim, [f, "--ms=%d" % ms, "--vcd", v] + sum([["--sonda", x] for x in sondas], []))
    return lee_vcd(v)[0] if rc == 0 else {}


def en(onda, t_ps):
    """el valor de una onda en t (el ultimo cambio hasta t); -1 si no hay"""
    v = -1
    for t, x in onda:
        if t > t_ps:
            break
        v = x
    return v


def pulsa_sr(sim, vcd):
    """placas/logica_contador7.xml con SR pulsado de 60 a 70 ms por la ventana,
    grabando B/mr y la tension de B/CR. (rc, salida)"""
    sys.path.insert(0, os.path.join(AQUI, "gui"))
    from ventana import Ventana, arranca, termina, saludo_hasta_listo, ordenes, arranque
    from sin_mcu import piezas, hasta_fin
    ms = 1000000
    v = Ventana()
    p = arranca(sim, [os.path.join(SRC, "placas", "logica_contador7.xml"), "--ms=120", "--vcd", vcd,
                      "--sonda", "B/mr:analogica", "--sonda", "B/CR.tension",
                      "--sonda-periodo", "100000"], v.puerto)
    try:
        if not v.acepta():
            return 1, ""
        _, _, cat, _ = saludo_hasta_listo(v)
        b = piezas(cat)["B/SR"]
        ordenes(v, [(60 * ms, b[0], b[1]["pulsar"], 1.0), (10 * ms, b[0], b[1]["pulsar"], 0.0)])
        arranque(v)
        hasta_fin(v)
        rc, out, _ = termina(p)
    finally:
        if p.poll() is None:
            p.kill()
        v.cierra()
    return rc, out


def main():
    a = argparse.ArgumentParser()
    a.add_argument("--sim", default=os.path.join(SRC, "build", "mcu-sim"))
    sim = os.path.abspath(a.parse_args().sim)
    tmp = tempfile.mkdtemp(prefix="ondas_")
    vcd = os.path.join(tmp, "d.vcd")
    args = [DEMO, "--ms=1", "--vcd", vcd] + sum([["--sonda", s] for s in SONDAS], [])

    grupo("O1 --valida dice las sondas y no escribe nada")
    rc, out, err = corre(sim, args + ["--valida"])
    check(rc == 0 and out.count("[sonda] ") == 8 and not os.path.exists(vcd),
          "las ocho sondas dichas, y ningun fichero")
    check("[sonda] ck: nodo ck, digital, umbral 1.65 V" in out and
          "[sonda] clr: nodo clr, analogica, en V" in out and
          "[sonda] CR.tension: observable tension de CR, analogica, en V, muestreado cada 1000 ns" in out and
          "[sonda] LD1.encendido: observable encendido de LD1, digital, umbral 0.5, muestreado cada 1000 ns" in out,
          "cada una, con lo que es: nodo u observable, digital con su umbral o analogica")

    grupo("O2 El VCD: cabecera, ambitos, tipos y valores iniciales")
    rc, out, err = corre(sim, args)
    check(rc == 0 and "ondas: 8 sondas a %s" % vcd in out and re.search(r"ondas: \d+ cambios en", out),
          "simula, y dice cuantas sondas y cuantos cambios")
    ondas, escala, tipos, tiempos = lee_vcd(vcd)
    check(escala == "1ps", "la escala, la de SystemC: 1 ps (%s)" % escala)
    check(tipos == {"ck": "wire", "qa": "wire", "qb": "wire", "qc": "wire", "qd": "wire", "clr": "real",
                    "CR.tension": "real", "LD1.encendido": "wire"},
          "cada sonda en su ambito (CR > tension) y con su tipo: wire las digitales, real las analogicas")
    check(all(o and o[0][0] == 0 for o in ondas.values()), "todas con su valor inicial en #0 ($dumpvars)")
    check(ondas["qa"][0][1] == "z" and abs(ondas["clr"][0][1] - 3.3) < 0.01,
          "en el instante 0, el chip sin alimentar flota (z) y el condensador esta a 3,3 V")
    check(tiempos == sorted(set(tiempos)) and tiempos[-1] >= 10 ** 9,
          "los instantes, crecientes y sin repetir, hasta el final (1 ms)")
    check(all(o[k][1] != o[k - 1][1] for o in ondas.values() for k in range(1, len(o))),
          "cada sonda, solo cuando cambia")

    grupo("O3 Los nodos digitales, cambio a cambio")
    ck = ondas["ck"]
    flancos = [t for t, v in ck[1:]]
    check(flancos[0] == 5 * 10 ** 6 and all(b - a == 5 * 10 ** 6 for a, b in zip(flancos, flancos[1:])),
          "el reloj de 100 kHz: un flanco cada 5 us exactos, el primero a los 5 us")
    bajadas = [t for t, v in ck if v == "0" and t > 0]

    def retardos(sal, de_bajada):
        r = []
        for t, v in ondas[sal]:
            antes = [b for b in de_bajada if b < t]
            if t > 0 and v in "01" and antes:
                r.append(t - antes[-1])
        return r

    suelta = [t for t, v in ondas["qa"] if v in "01" and t > 0 and v == "1"][0]
    ra = [d for d in retardos("qa", bajadas) if d < 5 * 10 ** 6]
    da = [t for t, v in ondas["qa"] if v in "01" and t >= suelta]
    check(len(set(ra[1:])) == 1 and 0 < ra[1] < 10 ** 6,
          "qa cambia tras cada bajada del reloj, siempre con el mismo retardo (%s ps)" % (ra[1] if ra[1:] else "?"))
    for ant, sal in (("qa", "qb"), ("qb", "qc"), ("qc", "qd")):
        b_ant = [t for t, v in ondas[ant] if v == "0" and t > 0]
        r = retardos(sal, b_ant)
        n_ant = len([t for t, v in ondas[ant] if t >= suelta])
        n_sal = len([t for t, v in ondas[sal] if t >= suelta])
        check(r and all(0 < d < 10 ** 6 for d in r) and abs(n_ant - 2 * n_sal) <= 2,
              "%s cambia tras cada bajada de %s, con el retardo del chip, y la mitad de veces (%d y %d)"
              % (sal, ant, n_sal, n_ant))
    check(len(da) > 80, "qa: %d flancos en 1 ms, desde que se suelta el reset" % len(da))

    grupo("O4 Lo analogico: el condensador de reset")
    clr = [v for t, v in ondas["clr"]]
    tc = [v for t, v in ondas["CR.tension"]]
    check(all(b < a for a, b in zip(clr, clr[1:])) and clr[-1] < 0.01,
          "clr baja, y solo baja, de 3,3 V a casi 0 (%d escalones)" % len(clr))
    pasos = [t for t, v in ondas["clr"][1:]]
    check(pasos and all(abs((b - a) - 10 ** 6) < 10 ** 4 for a, b in zip(pasos[:4], pasos[1:5])),
          "a escalones de 1 us: el condensador pone el nodo al dia cada tau/5, y cada 1 us como poco")
    check(abs(clr[1] / clr[0] - 0.3679) < 0.005,
          "el primero, tras un tau (1 us): de 3,3 V a 3,3/e (%.3f V)" % clr[1])
    check(len(tc) > 5 and all(b < a for a, b in zip(tc, tc[1:])),
          "CR.tension, muestreada, tambien baja (y tambien a escalones: la curva es la fase B2)")


    grupo("O5 Los observables, muestreados")

    def sigue(o_obs, o_nodo, margen):
        # Los cambios del nodo entre 0 y 1 (de z a 0 al encender no lo es)
        cambios, previo = [], o_obs[0][1] if o_obs else None
        for t, v in o_nodo:
            if t > 0 and v in "01" and v != previo:
                cambios.append((t, v))
                previo = v
        obs = [(t, v) for t, v in o_obs if t > 0]
        if len(cambios) != len(obs):
            return False, "%d cambios del nodo y %d del observable" % (len(cambios), len(obs))
        for (tn, vn), (to, vo) in zip(cambios, obs):
            if vn != vo or not (0 <= to - tn <= margen):
                return False, "el nodo a %s en %d y el LED en %d" % (vn, tn, to)
        return True, "%d cambios" % len(obs)

    ok, que = sigue(ondas["LD1.encendido"], ondas["qd"], 10 ** 6)
    check(ok, "LD1.encendido sigue a qd con 1 us de retraso como mucho, el periodo de muestreo (%s)" % que)
    vcd2 = os.path.join(tmp, "p.vcd")
    rc, out, err = corre(sim, [DEMO, "--ms=1", "--vcd", vcd2, "--sonda", "qd", "--sonda", "LD1.encendido",
                               "--sonda-periodo", "100"])
    o2 = lee_vcd(vcd2)[0] if rc == 0 else {}
    ok, que = sigue(o2.get("LD1.encendido", []), o2.get("qd", []), 10 ** 5) if o2 else (False, out + err)
    check(ok and "muestreado cada 100 ns" in out, "con --sonda-periodo 100, con 100 ns como mucho (%s)" % que)

    grupo("O6 El umbral y el tipo de una sonda")
    vcd3 = os.path.join(tmp, "u.vcd")
    rc, out, err = corre(sim, [DEMO, "--ms=1", "--vcd", vcd3, "--sonda", "qa:digital:3.5",
                               "--sonda", "ck:analogica"])
    o3, _, t3, _ = lee_vcd(vcd3) if rc == 0 else ({}, "", {}, [])
    check(rc == 0 and [v for t, v in o3.get("qa", []) if v in "01"] == ["0"],
          "qa con umbral 3,5 V: una salida de 3,3 V nunca llega, y se queda en 0")
    check(t3.get("ck") == "real" and sorted(set(round(v, 3) for t, v in o3["ck"])) == [0.0, 3.3] if o3 else False,
          "ck:analogica, en voltios: 0 y 3,3")
    vcd4 = os.path.join(tmp, "dos.vcd")
    rc, out, err = corre(sim, [DEMO, "--ms=0.1", "--vcd", vcd4, "--sonda", "qa", "--sonda", "qa:analogica"])
    o4, _, t4, _ = lee_vcd(vcd4) if rc == 0 else ({}, "", {}, [])
    check(t4 == {"qa": "wire", "qa_v": "real"}, "la misma, digital y analogica: la analogica, con _v (%s)" % t4)
    vcd5b = os.path.join(tmp, "banda.vcd")
    rc, out, err = corre(sim, [DEMO, "--ms=0.1", "--vcd", vcd5b, "--sonda", "clr:analogica",
                               "--sonda", "CR.tension:analogica:0.5"])
    o5b, _, _, _ = lee_vcd(vcd5b) if rc == 0 else ({}, "", {}, [])
    ct = [v for t, v in o5b.get("CR.tension", [])]
    check(rc == 0 and "banda muerta 0.5" in out and len(ct) >= 3 and
          all(abs(b - a) >= 0.5 for a, b in zip(ct, ct[1:])) and len(o5b.get("clr", [])) > len(ct),
          "CR.tension:analogica:0.5, con una banda muerta de 0,5 V: %d cambios, cada uno de 0,5 V "
          "o mas (clr sin banda, %d)" % (len(ct), len(o5b.get("clr", []))))

    grupo("O7 Dos ejecuciones dan el mismo fichero")
    vcd5 = os.path.join(tmp, "otra.vcd")
    rc, out, err = corre(sim, [DEMO, "--ms=1", "--vcd", vcd5] + sum([["--sonda", s] for s in SONDAS], []))
    with open(vcd, "rb") as f1, open(vcd5, "rb") as f2:
        check(rc == 0 and f1.read().replace(vcd.encode(), b"") == f2.read().replace(vcd5.encode(), b""),
              "byte a byte: sin fecha en la cabecera")

    grupo("O8 En un sistema, con el MCU")
    vcd6 = os.path.join(tmp, "n.vcd")
    rc, out, err = corre(sim, ["placas/nucleo_y_shield.xml", "--ms=450", "--vcd", vcd6,
                               "--sonda", "N/u0.PA5", "--sonda", "N/LD2.encendido",
                               "--sonda", "S/LD_D13.corriente", "--sonda-periodo", "10000"])
    o6, _, t6, _ = lee_vcd(vcd6) if rc == 0 else ({}, "", {}, [])
    pa5 = [(t, v) for t, v in o6.get("N.u0.PA5", []) if t > 0]
    sube = [t for t, v in pa5 if v == "1"]
    check(t6 == {"N.u0.PA5": "wire", "N.LD2.encendido": "wire", "S.LD_D13.corriente": "real"},
          "las placas y el chip, en sus ambitos: N > u0 > PA5")
    check(len(sube) >= 2 and all(abs((b - a) - 2 * 10 ** 11) < 10 ** 8 for a, b in zip(sube, sube[1:])),
          "el blinky en PA5: sube cada 200 ms")
    check(len([1 for t, v in o6.get("S.LD_D13.corriente", []) if v > 3.0]) >= 2,
          "y el LED del shield, en la otra placa, da sus 3 mA cada vez")

    grupo("O9 Los errores, cada uno diciendo que hacer")
    SIN_ANALIZADOR = os.path.join(tmp, "sin_analizador.xml")
    with open(SIN_ANALIZADOR, "w", encoding="utf-8") as f:
        f.write(RC_RELOJ % "10000")
    for a2, debe, que in (
            ([DEMO, "--sonda", "ck"], "--sonda sin --vcd", "una sonda sin fichero"),
            ([SIN_ANALIZADOR, "--vcd", os.path.join(tmp, "x.vcd")], "sin ninguna --sonda no hay nada que grabar",
             "un fichero sin sondas, en una placa que no trae las suyas"),
            ([DEMO, "--vcd", os.path.join(tmp, "x.vcd"), "--sonda", "nada"],
             "--sonda nada: no es un nodo de la placa, ni el observable de una pieza", "una que no existe"),
            ([DEMO, "--vcd", os.path.join(tmp, "x.vcd"), "--sonda", "LD1.brillo"],
             "la pieza LD1 no deja ver 'brillo'. Deja ver: encendido", "un observable que la pieza no tiene"),
            ([DEMO, "--vcd", os.path.join(tmp, "x.vcd"), "--sonda", "ck:rara"],
             "el tipo es digital o analogica", "un tipo que no existe"),
            ([DEMO, "--vcd", os.path.join(tmp, "x.vcd"), "--sonda", "ck:analogica:-1"],
             "la banda muerta no puede ser negativa", "una banda muerta negativa"),
            ([DEMO, "--vcd", os.path.join(tmp, "x.vcd"), "--sonda", "ck:digital:alto"],
             "el umbral es un numero, en voltios", "un umbral que no es un numero"),
            ([DEMO, "--vcd", os.path.join(tmp, "x.vcd"), "--sonda", "ck", "--sonda", "ck"],
             "--sonda ck: esta dos veces", "la misma dos veces"),
            ([DEMO, "--vcd", os.path.join(tmp, "x.vcd"), "--sonda", "ck", "--sonda-periodo", "0"],
             "--sonda-periodo: '0' no vale", "un periodo de 0 ns"),
            ([DEMO, "--vcd", os.path.join(tmp, "no", "existe", "x.vcd"), "--sonda", "ck"],
             "no se puede escribir", "un fichero que no se puede escribir"),
            (["placas/nucleo_y_shield.xml", "--vcd", os.path.join(tmp, "x.vcd"), "--sonda", "PA5"],
             "¿Querias decir N/u0.PA5?", "en un sistema, un pin sin su placa: dice cual")):
        rc, out, err = corre(sim, a2)
        check(rc != 0 and debe in out + err, "%s: %s" % (que, debe))

    grupo("O10 P-25: el condensador se entera de lo de fuera aunque su nodo apenas se mueva")
    for r, que in (("10000", "10 kohm"), ("3300", "3,3 kohm, la frontera de antes")):
        f = os.path.join(tmp, "rc%s.xml" % r)
        with open(f, "w", encoding="utf-8") as fh:
            fh.write(RC_RELOJ % r)
        vr = os.path.join(tmp, "rc%s.vcd" % r)
        rc, out, err = corre(sim, [f, "--ms=3", "--vcd", vr, "--sonda", "c:analogica", "--sonda", "C1.tension"])
        o, _, _, _ = lee_vcd(vr) if rc == 0 else ({}, "", {}, [])
        pico = max([v for t, v in o.get("C1.tension", [])] or [0])
        check(pico > 3.2 and len(o.get("c", [])) > 20,
              "un reloj de 0 a 3,3 V por %s carga el condensador: %.2f V, %d cambios en c "
              "(antes, 0 V: el nodo se movia microvoltios y no lo despertaba)"
              % (que, pico, len(o.get("c", []))))
    vr = os.path.join(tmp, "c7.vcd")
    rc, out = pulsa_sr(sim, vr)
    o, _, _, _ = lee_vcd(vr) if rc == 0 else ({}, "", {}, [])
    mr = o.get("B.mr", [])
    antes = [v for t, v in mr if 60 * 10 ** 9 <= t < 70 * 10 ** 9]
    luego = [v for t, v in mr if t >= 110 * 10 ** 9] or [v for t, v in mr][-1:]
    check(antes and max(antes) > 4.9 and luego and luego[-1] < 0.1,
          "logica_contador7.xml: con SR pulsado de 60 a 70 ms MR sube a 5 V, y al soltarlo RR descarga "
          "CR y MR vuelve a 0 (%.2f V; antes, 4,99 V para siempre)" % (luego[-1] if luego else -1))

    grupo("O11 P-25 en las demas piezas: la fuente, el regulador y el MOSFET ven una carga de menos de 1 mA")
    US = 10 ** 6
    o = p25_pieza(sim, tmp, "fl", 3, ["F1.sobrecorriente", "F1.corriente", "ck"])
    sc, i = o.get("F1.sobrecorriente", []), o.get("F1.corriente", [])
    check(en(sc, 250 * US) == "1" and abs(en(i, 250 * US) - 0.5) < 0.01
          and en(sc, 750 * US) == "0" and abs(en(i, 750 * US)) < 0.01,
          "una fuente de 3,3 V limitada a 0,5 mA, con 4,7 kohm a un reloj: con el reloj abajo pide 0,7 mA, "
          "se limita a %.3f mA y avisa; con el reloj arriba, 0 (antes, ni avisaba ni media: 0 mA)"
          % en(i, 250 * US))
    o = p25_pieza(sim, tmp, "fm", 100, ["F1.corriente"])
    i = en(o.get("F1.corriente", []), 99 * 1000 * US)
    check(0.15 < i < 0.18,
          "una fuente con media_ms=20 y 10 kohm a un reloj de 1 kHz: la media, %.3f mA "
          "(la mitad de 0,33 mA; antes, 0)" % i)
    o = p25_pieza(sim, tmp, "rg", 3, ["U1.corriente", "F1.corriente"])
    u, f = o.get("U1.corriente", []), o.get("F1.corriente", [])
    check(abs(en(u, 250 * US) - 0.5) < 0.01 and abs(en(u, 750 * US) - 0.17) < 0.01
          and abs(en(f, 250 * US) - en(u, 250 * US)) < 0.001,
          "un regulador de 5 V con 10 kohm a un reloj: %.3f mA con el reloj abajo, %.3f arriba, y la "
          "fuente de 9 V lo ve en su entrada (antes, 0 en los dos)"
          % (en(u, 250 * US), en(u, 750 * US)))
    o = p25_pieza(sim, tmp, "mo", 100, ["Q1.corriente"])
    i = en(o.get("Q1.corriente", []), 99 * 1000 * US)
    check(0.15 < i < 0.19,
          "un MOSFET conduciendo, con 10 kohm a un reloj en el drenador: la corriente media, %.3f mA "
          "(antes, 0)" % i)

    grupo("O12 P-26: el shunt de 0,1 ohm y el amplificador con la masa que se mueve")
    o = p25_pieza(sim, tmp, "rr", 3, ["F1.corriente"])
    i = o.get("F1.corriente", [])
    check(abs(en(i, 250 * US) - 0.33) < 0.01 and abs(en(i, 750 * US)) < 0.01,
          "una fuente, una resistencia de 0,1 ohm en serie -un shunt- y 10 kohm a un reloj: "
          "%.3f mA con el reloj abajo, %.3f arriba (antes, 0: la resistencia no se enteraba)"
          % (en(i, 250 * US), en(i, 750 * US)))
    o = p25_pieza(sim, tmp, "am", 3, ["sal:analogica"])
    sa = o.get("sal", [])
    check(abs(en(sa, 250 * US) - 1.5) < 0.01 and abs(en(sa, 750 * US) - 4.8) < 0.01,
          "un amplificador con la entrada y la masa en el mismo reloj: la salida es la masa mas el "
          "offset, %.2f V y %.2f V (antes, 1,5 V siempre: x no cambiaba y no volvia a ponerla)"
          % (en(sa, 250 * US), en(sa, 750 * US)))

    # ------------------------------------------------------------------------
    grupo("O13 placas/protocolos_f407.xml: UART, SPI e I2C de verdad, para los decodificadores")
    rc, out, err = corre(sim, ["placas/protocolos_f407.xml", "--valida"])
    check(rc == 0 and "protocolos-f407" in out + err, "se valida")
    vcd = os.path.join(tmp, "uart.vcd")
    rc, out, err = corre(sim, ["placas/protocolos_f407.xml", "verif/fw/vcp_demo/vcp_demo.bin", "--ms=3",
                               "--vcd", vcd, "--sonda", "PA2"])
    o, _, _, _ = lee_vcd(vcd)
    tx = o.get("PA2", [])
    # Un UART en Python: cada arranque en una bajada, cada bit en su mitad
    T = 1e12 / 115200
    def nivel(t):
        v = "1"
        for ti, x in tx:
            if ti > t:
                break
            v = x
        return 1 if v == "1" else 0
    leido, t = bytearray(), -1
    for ti, x in tx:
        if x != "0" or ti <= t:
            continue
        b = sum(nivel(ti + (1.5 + i) * T) << i for i in range(8))
        if nivel(ti + 9.5 * T) == 1:
            leido.append(b)
        t = ti + 9.5 * T
    m = re.search(r"\[VCP\] (.*)", out + err)
    check(m is not None and leido.decode("latin-1").strip() == m.group(1).strip(),
          "vcp_demo: PA2 leida del VCD a 115200 8N1 es «%s», lo que dice el puente"
          % leido.decode("latin-1").strip())
    vcd = os.path.join(tmp, "spi.vcd")
    corre(sim, ["placas/protocolos_f407.xml", "verif/fw/spi_demo/spi_demo.bin", "--ms=5",
                "--vcd", vcd, "--sonda", "PA5", "--sonda", "PA7", "--sonda", "PA6"])
    o, _, _, _ = lee_vcd(vcd)
    sck = o.get("PA5", [])
    subidas = sum(1 for (_, a), (_, b) in zip(sck, sck[1:]) if a == "0" and b == "1")
    check(subidas == 64 and len(o.get("PA7", [])) > 2 and len(o.get("PA6", [])) > 2,
          "spi_demo: %d subidas de SCK (8 bytes), y MOSI y MISO que se mueven" % subidas)
    vcd = os.path.join(tmp, "i2c.vcd")
    corre(sim, ["placas/protocolos_f407.xml", "verif/fw/i2c_demo/i2c_demo.bin", "--ms=5",
                "--vcd", vcd, "--sonda", "PB6", "--sonda", "PB7"])
    o, _, _, _ = lee_vcd(vcd)
    scl, sda = o.get("PB6", []), o.get("PB7", [])
    check(len(scl) > 100 and scl and scl[-1][1] == "1" and sda and sda[-1][1] == "1",
          "i2c_demo: %d cambios en SCL, y el bus en reposo alto al acabar" % len(scl))

    # ------------------------------------------------------------------------
    grupo("O14 El <analizador> de la placa (fase G)")
    rc, out, err = corre(sim, [DEMO, "--valida"])
    de_placa = [l.strip() for l in (out + err).splitlines() if "[sonda de la placa]" in l]
    check(rc == 0 and len(de_placa) == 5 and de_placa[0].startswith("[sonda de la placa] ck: nodo ck") and
          "CR.tension: observable tension de CR" in de_placa[4],
          "--valida dice las cinco sondas de la placa")
    vcd = os.path.join(tmp, "placa.vcd")
    rc, out, err = corre(sim, [DEMO, "--ms=0.1", "--vcd", vcd])
    o, _, tipos, _ = lee_vcd(vcd) if rc == 0 else ({}, "", {}, [])
    check(sorted(tipos) == ["CR.tension", "ck", "clr", "qa", "qd"] and tipos["clr"] == "real",
          "--vcd sin --sonda graba las de la placa: %s" % ", ".join(sorted(tipos)))
    rc, out, err = corre(sim, [DEMO, "--ms=0.1", "--vcd", vcd, "--sonda", "qb"])
    o, _, tipos, _ = lee_vcd(vcd) if rc == 0 else ({}, "", {}, [])
    check(list(tipos) == ["qb"] and "[sonda] qb" in out and "de la placa" not in out,
          "con una --sonda, solo esa: las de la placa se dejan")
    rc, out, err = corre(sim, [DEMO, "--ms=0.1"])
    check(rc == 0 and "[sonda" not in out + err and "ondas:" not in out,
          "sin --vcd no graban nada: son para la ventana")
    with open(os.path.join(SRC, "placas", "nucleo_y_shield.xml"), encoding="utf-8") as f:
        sis = f.read()
    for x in ("nucleo_f446re.xml", "shield_leds.xml"):
        sis = sis.replace('fichero="%s"' % x, 'fichero="%s"' % os.path.join(SRC, "placas", x))
    sis = sis.replace("</sistema>", '  <analizador><sonda ref="N/u0.PA5"/><sonda ref="S/LD_D13.corriente"/>'
                      '<disparo tipo="flanco" sonda="N/u0.PA5"/></analizador>\n</sistema>')
    ruta = os.path.join(tmp, "sis_analizador.xml")
    with open(ruta, "w", encoding="utf-8") as f:
        f.write(sis)
    rc, out, err = corre(sim, [ruta, "--valida"])
    check(rc == 0 and "[sonda de la placa] N/u0.PA5: nodo" in out and
          "[sonda de la placa] S/LD_D13.corriente: observable" in out,
          "en un sistema, con los nombres cualificados")
    base = RC_RELOJ % "10000"
    for an, debe, que in (
            ('<sonda ref="nada"/>', "<analizador> de la placa: ", "una sonda que la placa no tiene"),
            ('<sonda ref="ck"/><sonda ref="ck"/>', "la sonda ck esta dos veces", "una sonda dos veces"),
            ('<sonda ref="c" tipo="analogica" umbral="1"/>', "una analogica no tiene umbral", "un umbral en una analogica"),
            ('<sonda ref="c" tipo="rara"/>', "es digital o analogica", "un tipo que no existe"),
            ('<sonda/>', "sin ref", "una sonda sin ref"),
            ('<cosa/>', "elemento desconocido dentro de <analizador>", "un elemento que no es"),
            ('<decodificador def="can rx=ck"/>', "empieza por uart, spi o i2c", "un decodificador que no es"),
            ('<decodificador def="modbus"/>', "falta de=ID", "un modbus sin de="),
            ('<decodificador def="modbus de=uart1"/>', "no hay antes ningun <decodificador> con id=uart1",
             "un modbus sobre un id que no hay antes"),
            ('<decodificador def="uart id=u rx=ck"/><decodificador def="spi id=u sclk=ck"/>', "id=u repetido",
             "dos con el mismo id"),
            ('<decodificador def="uart rx=ck de=x"/>', "de= es de modbus, registros y st7735", "de= en un uart"),
            ('<disparo tipo="flanco"/>', "un flanco necesita su sonda=", "un flanco sin sonda"),
            ('<disparo tipo="patron" patron="ck=2"/>', "no se entiende", "un patron mal escrito"),
            ('<disparo tipo="flanco" sonda="ck" dly="pronto"/>', "dly=\"pronto\": es un tiempo", "un dly que no es un tiempo"),
            ('<disparo tipo="flanco" sonda="ck" modo="a_veces"/>', "es unico, normal o automatico", "un modo que no existe"),
            ('<disparo tipo="flanco" sonda="ck" antes="150"/>', "de 0 a 100", "antes= de mas de 100"),
            ('<disparo tipo="nivel" sonda="ck"/><disparo tipo="nivel" sonda="ck"/>', "repetido", "dos disparos")):
        ruta = os.path.join(tmp, "an_mal.xml")
        with open(ruta, "w", encoding="utf-8") as f:
            f.write(base.replace("</placa>", "<analizador>%s</analizador>\n</placa>" % an))
        rc, out, err = corre(sim, [ruta, "--valida"])
        check(rc != 0 and debe in out + err, "%s: %s" % (que, (out + err).strip().splitlines()[-1][:110]))

    # El segundo nivel (§19): uart, modbus encima; y la TFT, con sus tres niveles
    ruta = os.path.join(tmp, "an_bien.xml")
    with open(ruta, "w", encoding="utf-8") as f:
        f.write(base.replace("</placa>", '<analizador><decodificador def="uart id=u1 rx=ck"/>'
                             '<decodificador def="modbus de=u1 gap=3.5"/></analizador>\n</placa>'))
    rc, out, err = corre(sim, [ruta, "--valida"])
    check(rc == 0, "modbus de=u1 sobre un uart id=u1 de antes: vale")
    rc, out, err = corre(sim, [os.path.join("placas", "nucleo_f446re_tft.xml"), "--valida"])
    check(rc == 0 and "[sonda de la placa] N/u0.PC7: nodo" in out,
          "placas/nucleo_f446re_tft.xml, con spi, registros y st7735 en su <analizador>, se valida")

    print("\nTOTAL: %d comprobaciones, %d fallos" % (n_ok + n_mal, n_mal))
    sys.exit(1 if n_mal else 0)


if __name__ == "__main__":
    main()
