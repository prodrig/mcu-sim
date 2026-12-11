#!/usr/bin/env python3
# =============================================================================
# disparo.py — La fase E del analizador logico: avanzar y parar donde pasa
#
# (doc/analisis_analizador_logico.md §7 y §16.) Hace de ventana (ventana.py)
# contra el mcu-sim de verdad y placas/sondas_demo.xml -un reloj de 100 kHz que
# cuenta un 74HC393, y un condensador CR de 3,3 V que se descarga con
# tau = 1 us-, y comprueba lo que se promete en common/protocolo.h:
#
#   E1  T_AVANZA con ritmo libre: el pedido antes de arrancar, hasta 1 ms,
#       deja la simulacion en pausa EXACTAMENTE en 1 ms -lo dice el T_CAMBIOS
#       que lo cierra, en picosegundos-; otro, durante 123 456 789 ps, se suma
#       al picosegundo; uno hasta un instante que ya ha pasado se queda donde
#       esta, con un aviso;
#   E2  T_PARA_SI, un flanco de subida de qd, armado antes de arrancar: la
#       simulacion se para en el mismo picosegundo de la primera subida de qd
#       que traen los T_CAMBIOS, y lo dice T_DISPARO; es de un disparo: al
#       seguir, la siguiente subida no para nada;
#   E3  un patron, qa=1 qd=1, con 7 us + 3 ps de retardo, armado en pausa: la
#       condicion, cuando empieza a cumplirse segun los T_CAMBIOS; la pausa,
#       el retardo justo despues;
#   E4  un nivel que ya se cumple al armarlo: dispara alli mismo;
#   E5  una analogica con ley: CR.tension cruzando 3 V al descargarse, en
#       1 us x ln(3,3/3) = 95,31 ns -su exponencial, no la muestra de 1 us-;
#       la pausa, en cuanto la muestra lo ve;
#   E6  lo que no vale -sin captura, una sonda que no esta, un patron con una
#       analogica, un T_AVANZA que no mide 16 bytes- se rechaza con un aviso, y
#       un T_CAPTURA nuevo desarma la condicion, con otro.
#
#   make -f Makefile.mcu-sim gui-disparo
#   python3 verif/gui/disparo.py [--sim build/mcu-sim]
#
# Hay que ejecutarlo desde src/. Codigo de salida 0 si todo va bien.
# =============================================================================
import argparse
import math
import os
import sys
import time

AQUI = os.path.dirname(os.path.abspath(__file__))
sys.path.insert(0, AQUI)

import ventana  # noqa: E402
from ventana import (Ventana, arranque, check, grupo, arranca, termina, saludo_hasta_listo,  # noqa: E402
                     aviso, captura, cambios, estado, avanza, para_si, disparado,
                     T_CAMBIOS, T_AVISO, T_FIN, T_ESTADO, T_DISPARO, T_SIGUE, T_PARA,
                     N_INFO, N_AVISO, F_PAUSADA, RIT_LIBRE, CC_1,
                     AV_DURANTE, AV_HASTA, PS_NADA, PS_FLANCO, PS_NIVEL, PS_PATRON, PS_SUBE, PS_BAJA)

DEMO = "placas/sondas_demo.xml"
SONDAS = ["ck", "qa", "qd", "CR.tension:analogica"]
CK, QA, QD, CR = 0, 1, 2, 3
US = 10 ** 6
MS = 10 ** 9


class Sesion:
    """Una ejecucion con la ventana, que guarda todo lo que llega"""

    def __init__(self, sim, antes=None):
        self.v = Ventana()
        self.p = arranca(sim, [DEMO], self.v.puerto)
        self.cam, self.avs, self.disp, self.est = [], [], [], []
        self.fin = False
        if not self.v.acepta():
            raise RuntimeError("mcu-sim no se conecta")
        saludo_hasta_listo(self.v)
        if antes:
            antes(self.v)
        arranque(self.v, RIT_LIBRE)

    def lee(self, hasta, seg=60):
        """Lee hasta que `hasta(tipo, cuerpo)` diga True, como mucho `seg`
        segundos; True si llego"""
        fin = time.time() + seg
        while True:
            quedan = fin - time.time()
            if quedan <= 0:
                return False
            t, c = self.v.recibe(seg=quedan)
            if t is None:
                return False
            if t == T_CAMBIOS:
                self.cam.append(cambios(c))
            elif t == T_AVISO:
                self.avs.append(aviso(c))
            elif t == T_DISPARO:
                self.disp.append(disparado(c))
            elif t == T_ESTADO:
                self.est.append(estado(c))
            elif t == T_FIN:
                self.fin = True
            if hasta(t, c):
                return True

    def pausa(self, seg=60, otra_que=None):
        """Hasta un T_ESTADO en pausa; su t_sim_ns, o None. Con `otra_que`, el
        t_sim_ns de una pausa anterior: hasta una pausa EN OTRO INSTANTE. En
        pausa, el modelo sigue mandando su T_ESTADO cada 250 ms, y uno de esos
        puede llegar entre el T_SIGUE (o el T_AVANZA) y su efecto: sin esto se
        tomaba por la pausa nueva"""
        ok = self.lee(lambda t, c: t == T_ESTADO and estado(c)[0] == F_PAUSADA and
                      (otra_que is None or estado(c)[1] != otra_que), seg)
        return self.est[-1][1] if ok else None

    def aviso_con(self, texto, seg=10):
        """Hasta un aviso con `texto`; el aviso, o None"""
        ok = self.lee(lambda t, c: t == T_AVISO and texto in aviso(c)[3], seg)
        return self.avs[-1] if ok else None

    def hasta_ps(self):
        """Hasta donde cubren los T_CAMBIOS llegados"""
        return self.cam[-1][1] if self.cam else None

    def drena(self, seg=0.5):
        """Lo que llegue en `seg` segundos"""
        self.lee(lambda t, c: False, seg)

    def onda(self, k):
        """[(t_ps, clase)] de la sonda k, a igual instante el ultimo"""
        r = []
        for _, _, _, _, _, regs in self.cam:
            for t, s, cl, _ in regs:
                if s != k:
                    continue
                if r and r[-1][0] == t:
                    r[-1] = (t, cl)
                else:
                    r.append((t, cl))
        return r

    def termina(self):
        self.v.manda(T_PARA)
        self.lee(lambda t, c: t == T_FIN, 20)
        rc, out, _ = termina(self.p)
        self.v.cierra()
        return rc


def valor_en(onda, t):
    """La clase de una digital en t"""
    x = None
    for ti, cl in onda:
        if ti > t:
            break
        x = cl
    return x


def subidas(onda, desde=0):
    return [t for (t, cl), (_, ca) in zip(onda[1:], onda[:-1]) if cl == CC_1 and ca != CC_1 and t > desde]


def main():
    a = argparse.ArgumentParser()
    a.add_argument("--sim", default="build/mcu-sim")
    sim = a.parse_args().sim

    # ------------------------------------------------------------------------
    grupo("E1 T_AVANZA: hasta un instante y durante un tiempo, al picosegundo")
    s = Sesion(sim, antes=lambda v: (captura(v, 1, SONDAS), avanza(v, 1 * MS, AV_HASTA)))
    t = s.pausa()
    s.drena()
    check(t == 1000000 and s.hasta_ps() == 1 * MS,
          "el pedido antes de arrancar, hasta 1 ms: en pausa en t = %s ns, y lo capturado hasta %s ps"
          % (t, s.hasta_ps()))
    avanza(s.v, 123456789)
    t = s.pausa(otra_que=t)
    s.drena()
    check(t == 1123456 and s.hasta_ps() == 1 * MS + 123456789,
          "otro, durante 123 456 789 ps, con ritmo libre: en pausa en %s ps" % s.hasta_ps())
    avanza(s.v, 500 * US, AV_HASTA)
    av = s.aviso_con("ya ha pasado")
    s.drena()
    check(av is not None and av[0] == N_AVISO and s.hasta_ps() == 1 * MS + 123456789 and
          (not s.est or s.est[-1][0] == F_PAUSADA),
          "hasta 0,5 ms, que ya ha pasado: se queda donde esta, con un aviso")
    check(s.termina() == 0, "y T_PARA lo acaba bien")

    # ------------------------------------------------------------------------
    grupo("E2 T_PARA_SI: la primera subida de qd, armado antes de arrancar")
    s = Sesion(sim, antes=lambda v: (para_si(v, 7, PS_FLANCO, QD, PS_SUBE), captura(v, 2, SONDAS)))
    t = s.pausa()
    s.drena()
    sub = subidas(s.onda(QD))
    d = s.disp[0] if s.disp else (None, None, None)
    check(len(s.disp) == 1 and d[0] == 7 and sub and d[1] == sub[0] and d[2] == sub[0],
          "T_DISPARO 7: la condicion y la pausa en %s ps, la primera subida de qd en los T_CAMBIOS (%s)"
          % (d[1], sub[:1]))
    check(t is not None and t == d[2] // 1000 and s.hasta_ps() == d[2],
          "en pausa ahi: T_ESTADO en %s ns, y lo capturado hasta la pausa" % t)
    info = [x for x in s.avs if "T_PARA_SI 7: flanco" in x[3]]
    check(len(info) == 1 and info[0][0] == N_INFO, "un aviso dice que se armo")
    s.v.manda(T_SIGUE)
    avanza(s.v, 400 * US)
    t2 = s.pausa(otra_que=t)
    s.drena()
    check(len(s.disp) == 1 and len(subidas(s.onda(QD), d[2])) >= 1 and t2 is not None and t2 > d[2] // 1000,
          "es de un disparo: al seguir, otra subida de qd (%d) no para nada; la pausa es la de T_AVANZA"
          % len(subidas(s.onda(QD), d[2])))

    # ------------------------------------------------------------------------
    grupo("E3 Un patron con retardo: qa=1 qd=1, y 7 us + 3 ps despues")
    t_armado = s.hasta_ps()
    para_si(s.v, 8, PS_PATRON, patron=[(QA, 1), (QD, 1)], retardo_ps=7 * US + 3)
    s.v.manda(T_SIGUE)
    s.lee(lambda t, c: t == T_DISPARO)
    s.pausa()
    s.drena()
    qa, qd = s.onda(QA), s.onda(QD)
    cambia = sorted(set(t for t, _ in qa + qd if t > t_armado))
    ambos = lambda x: valor_en(qa, x) == CC_1 and valor_en(qd, x) == CC_1  # noqa: E731
    empieza = None
    previo = ambos(t_armado)
    for x in cambia:
        ahora = ambos(x)
        if ahora and not previo:
            empieza = x
            break
        previo = ahora
    d = s.disp[-1]
    check(len(s.disp) == 2 and d[0] == 8 and d[1] == empieza and d[2] == empieza + 7 * US + 3 and
          s.hasta_ps() == d[2],
          "T_DISPARO 8: el patron empieza a cumplirse en %s ps (%s en los T_CAMBIOS) y la pausa, en %s ps"
          % (d[1], empieza, d[2]))

    # ------------------------------------------------------------------------
    grupo("E4 Un nivel que ya se cumple al armarlo")
    alto = valor_en(s.onda(CK), s.hasta_ps()) == CC_1
    para_si(s.v, 9, PS_NIVEL, CK, PS_SUBE if alto else PS_BAJA)
    s.lee(lambda t, c: t == T_DISPARO, 10)
    s.drena()
    d = s.disp[-1]
    check(len(s.disp) == 3 and d[0] == 9 and d[1] == d[2] == s.hasta_ps(),
          "ck esta %s y se pide por %s: dispara alli mismo, en %s ps"
          % ("a 1" if alto else "a 0", "encima" if alto else "debajo", d[1]))
    check(s.termina() == 0, "y T_PARA lo acaba bien")

    # ------------------------------------------------------------------------
    grupo("E5 Una analogica con su ley: CR.tension cruza 3 V")
    s = Sesion(sim, antes=lambda v: (captura(v, 5, SONDAS),
                                    para_si(v, 10, PS_FLANCO, CR, PS_BAJA, 3.0)))
    s.lee(lambda t, c: t == T_DISPARO)
    s.pausa()
    s.drena()
    d = s.disp[-1] if s.disp else (None, 0, 0)
    esperado = 1e6 * math.log(3.3 / 3.0)
    check(d[0] == 10 and abs(d[1] - esperado) < 10,
          "la condicion en %s ps: 1 us x ln(3,3/3) = %.1f ps, en su exponencial" % (d[1], esperado))
    check(d[2] == 1 * US and d[2] > d[1],
          "la pausa, en %s ps: la muestra de 1 us, la primera que lo ve" % d[2])
    s.termina()

    # ------------------------------------------------------------------------
    grupo("E6 Lo que no vale")
    s = Sesion(sim)
    avanza(s.v, 100 * US, AV_HASTA)
    s.pausa()
    para_si(s.v, 11, PS_FLANCO, 0)
    check(s.aviso_con("T_PARA_SI 11 rechazado: no hay captura") is not None, "sin captura")
    captura(s.v, 6, SONDAS)
    para_si(s.v, 12, PS_FLANCO, 9)
    check(s.aviso_con("T_PARA_SI 12 rechazado: la sonda 9 no esta; hay 4") is not None, "una sonda que no esta")
    para_si(s.v, 13, PS_PATRON, patron=[(QA, 1), (CR, 1)])
    check(s.aviso_con("T_PARA_SI 13 rechazado: el patron es de digitales") is not None,
          "un patron con una analogica")
    s.v.manda(ventana.T_AVANZA, b"\0" * 8)
    check(s.aviso_con("T_AVANZA de 8 bytes") is not None, "un T_AVANZA que no mide 16 bytes")
    para_si(s.v, 14, PS_FLANCO, QD)
    check(s.aviso_con("T_PARA_SI 14: flanco") is not None, "uno que vale se arma")
    captura(s.v, 7, SONDAS[:3])
    check(s.aviso_con("era de la captura anterior; desarmada") is not None,
          "y un T_CAPTURA nuevo lo desarma, con un aviso")
    t_antes = s.est[-1][1] if s.est else None
    avanza(s.v, 400 * US)
    s.pausa(otra_que=t_antes)
    s.drena()
    check(not s.disp, "desarmado: qd sube y no para nada")
    check(s.termina() == 0, "y T_PARA lo acaba bien")

    return ventana.resumen("gui-disparo")


if __name__ == "__main__":
    sys.exit(main())
