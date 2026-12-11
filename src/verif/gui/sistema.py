#!/usr/bin/env python3
# =============================================================================
# sistema.py — Conectores, y varias placas enchufadas entre si (<sistema>)
#
# Un `Conector` es una pieza que no conduce: dice que unos nodos salen de la
# placa. Un <sistema> junta varias placas -cada una de su fichero, o escrita
# dentro- y dice como se enchufan: <acopla> dos conectores pin a pin (o en
# espejo) y <hilo> dos nodos sueltos. Todo lo de la placa A se llama A/...
# Este script lo prueba contra el `mcu-sim` de verdad, por la consola y, como
# los otros de esta carpeta, haciendo de VENTANA (`ventana.py`).
#
#   C1  un conector en una placa: un pin soldado a un pad es ese pad, uno al
#       aire es un nodo propio, y los errores de su declaracion;
#   C2  placas/nucleo_y_shield.xml: la Nucleo y un shield sin MCU, sus cuatro
#       conectores Arduino acoplados, y el blinky de la Nucleo encendiendo a
#       la vez su LD2 y el LED del shield, que esta en OTRA placa;
#   C3  espejo y cruce: dos conectores de 2x3 cara a cara, uno de 1x4, y un
#       hilo que cruza dos pines;
#   C4  dos placas con un MCU cada una: dos u0 que no se pisan, un hilo de
#       pad a pad entre chips, y la linea de ordenes, que ya no dice a cual;
#   C5  T_PLACA en la version 2 del protocolo -un <sistema>, con sus placas
#       y sus acoples- y en la 1 -lo mismo con la raiz <placa>-;
#   C6  los errores del sistema, cada uno con lo que hay que hacer;
#   C7  una PILA (placas/pila_pc104.xml): un acople de tres conectores, el
#       mismo pin en las tres placas, y sus errores;
#   C8  lo que T_PLACA cuenta de cada placa para poder DIBUJAR el sistema:
#       sus piezas, sus chips, sus conectores con su forma, y que placas une
#       cada acople y cada hilo;
#   C9  VDD, VSS, NRST y BOOT0 entre chips: un reset sujeto en una placa
#       para tambien el chip de la otra si sus NRST estan unidos.
#   C10 el DIBUJO de cada placa: el SVG que se llama como ella o el que dice
#       `ilustracion=`, la tabla de enlaces, el que pone el montaje; uno por
#       fichero en T_ILUSTRACION, con sus placas; y lo que falla, que es un
#       aviso -un fichero que no esta, uno que no es SVG, uno enorme- o un
#       error -una tabla que nombra una pieza que no hay-.
#   C11 la barra de 8 LEDs (placas/barra8_*.xml): LEDs con LAS DOS PATILLAS a
#       la vista y el comun saliendo por el conector, a una fuente, a masa,
#       al aire o al pin de otra placa (placas/barra8_en_nucleo.xml).
#   C12 los pines de conector con NOMBRE (`nombres="COM D1 ..."`) y sus
#       errores; los morpho CN7 y CN10 de la Nucleo, cada pin a su pad; y
#       placas/nucleo_f446re_barra8ac_azul.xml, la barra azul por los morpho.
#   C13 placas/ftdi_ft232rl.xml, el adaptador USB-serie: el Jumper que elige
#       VCC -5 V o 3,3 V-, el VCCIO del puente UART que lo sigue, sus errores,
#       y el dibujo con el puente donde esta.
#   C14 el VCP del ST-LINK de la Nucleo (un PuenteSerie en la USART2): por
#       RFC 2217 en el 3355, una simulacion con los ms dichos que acaba, dos
#       Nucleo en un sistema que no se pisan el puerto, el puerto en el
#       dibujo junto al ST-LINK, y la barra del sistema de los morpho con el
#       FT232RL en la USART1.
#   C15 el GIRO del dibujo de una placa (`giro=`, en la placa o en su <placa
#       id> del sistema): la pantalla TFT montada a 90 y a 180 grados, cada
#       una con su dibujo girado -viewBox, tamano y un grupo que lo gira, con
#       los ids de siempre-; un giro que no vale; y un dibujo sin viewBox, que
#       no se puede girar y se manda como esta.
#   C16 la DISPOSICION de la ventana en el XML: x, y y escala en cada <placa
#       id>, el lienzo en el sistema -o escala y lienzo en la raiz de una
#       placa suelta- y las <ruta> de las lineas en tramos rectos; la consola
#       y T_PLACA las cuentan, y lo que no vale es un error que dice por que.
#   C17 visible="no" en un <componente>: va en T_PLACA, tambien en un sistema,
#       la simulacion no cambia, y otro valor es un error.
#   C18 acodado="si" en un Conector: va en su <conector> de T_PLACA, el
#       derecho no dice nada, y otro valor es un error.
#   C19 las placas de TI -la MSP-EXP432P401R, la MSP-EXP432E401Y y la
#       BOOSTXL-EDUMKII- y la STM32F3DISCOVERY con su dibujo, cada pieza visible y cada pin en el;
#       un Jumper con VARIOS puentes (los 2x2 JP4/JP5 de la E401Y) y sus
#       errores; y <jumper ref> en un sistema, que cambia el puente de una
#       placa sin tocar su fichero -el J5 de la EDUMKII- y el dibujo con el.
#   C20 el LED RGB: la LED2 de la P401R y el D1 de la EDUMKII son UNA pieza
#       RGBLed, con sus patillas r/g/b, y el catalogo marca sus canales con
#       color= para que la ventana los mezcle.
#   C21 las placas del sistema de los motores -el L298N, el motorreductor con
#       su encoder y la fuente de laboratorio-, con su dibujo de
#       placas/dibuja_motores.py:
#       cada pieza visible y cada pin, con su id; los puentes de ENA, ENB y
#       5V-EN, como variantes; y en el sistema, el L298N sin los de ENA y ENB.
#
#   C22 las placas de Espressif (E13 de doc/analisis_esp32_riscv.md): la
#       ESP32-C3-DevKitM-1, la SuperMini, la del C3 y el F407 y la
#       ESP32-C6-DevKitC-1, con su dibujo de placas/dibuja_esp.py: cada pieza
#       visible y cada pin de sus tiras, con su id; y en T_PLACA, los pines
#       de las tiras van a nodos como GPIO8, sin nada de la forma Pxn.
#
#   C24 los chips de la serie 7400 (L2, L4 y L5 de doc/analisis_logica_7400.md): una
#       placa por chip en placas/logica, al dia con funciones.xml, cada una
#       valida, con su dibujo, sus patillas J1.n y el hilo U1.<patilla> de
#       cada senal; y placas/logica_banco.xml, el 74HC00 con su banco, que
#       enciende un LED y deja ver sus niveles en el catalogo.
#
#   C27 las carpetas de busqueda (--buscar, MCU_SIM_BUSCAR): un sistema de un
#       catalogo propio que nombra las placas de placas/ por su nombre, sin
#       ruta; el sistema tambien por el suyo; con dos del mismo nombre, el de
#       la primera carpeta; junto al sistema, antes; y lo que no esta.
#
#   make -f Makefile.mcu-sim gui-sistema
#   python3 verif/gui/sistema.py [--sim build/mcu-sim]
#
# Hay que ejecutarlo desde src/. Codigo de salida 0 si todo va bien.
# =============================================================================
import argparse
import os
import re
import shutil
import subprocess
import sys
import tempfile
import xml.etree.ElementTree as ET

import ventana
from ventana import (Ventana, arranque, check, grupo, arranca, termina, saludo_hasta_listo,
                     fin, suscribe, instantanea, aviso, resto_del_saludo, T_INSTANTANEA,
                     T_AVISO, T_FIN, M_VENTANA)

MS = 1000000
SRC = os.getcwd()


def corre(sim, args, seg=60):
    p = subprocess.run([sim] + args, stdout=subprocess.PIPE, stderr=subprocess.PIPE,
                       timeout=seg, cwd=SRC)
    return (p.returncode, p.stdout.decode("utf-8", "replace"),
            p.stderr.decode("utf-8", "replace"))


class Carpeta:
    """Una carpeta temporal con ficheros XML escritos a mano."""

    def __init__(self):
        self.d = tempfile.mkdtemp(prefix="sistema")

    def escribe(self, nombre, texto):
        ruta = os.path.join(self.d, nombre)
        with open(ruta, "w", encoding="utf-8") as f:
            f.write(texto)
        return ruta

    def borra(self):
        shutil.rmtree(self.d, ignore_errors=True)


def led(out, id_):
    """'encendido', 'apagado' o None, del informe final de un LED."""
    for l in out.splitlines():
        l = l.strip()
        if l.startswith("LED %s en " % id_) or l.startswith("LED %s entre " % id_):
            return "encendido" if ": encendido" in l else "apagado"
    return None


def medida(out, id_):
    """Lo que va entre parentesis en el informe de un LED: '3.30 V, 0.75 mA'"""
    for l in out.splitlines():
        l = l.strip()
        if l.startswith("LED %s " % id_) and "(" in l:
            return l[l.rindex("(") + 1:l.rindex(")")]
    return None


def nodo_de_led(out, id_):
    for l in out.splitlines():
        l = l.strip()
        if l.startswith("LED %s en " % id_):
            return l[len("LED %s en " % id_):].split(":")[0]
    return None


# ---------------------------------------------------------------------------
# C1
# ---------------------------------------------------------------------------
def c1_conector(sim, cp):
    grupo("C1 Un conector en una placa")
    rc, out, err = corre(sim, ["placas/nucleo_f446re.xml", "--valida"])
    check(rc == 0 and "13 componentes, 171 nodos, 0 avisos" in out,
          "la Nucleo con sus cuatro conectores Arduino y sus dos morpho valida sin un aviso: "
          "154 nodos del chip, el +5V del USB, el de B1 -con su pull-up de 4K7- y 15 pines de "
          "conector al aire -5 de los Arduino "
          "(VIN, AREF, un NC, y D0 y D1, que son del VCP) y 10 de los morpho (E5V, VIN y los "
          "NC)-, ninguno flotante")
    placa = cp.escribe("c1.xml", """<placa nombre="c1">
  <mcu tipo="STM32F407VG" id="u0"/>
  <componente tipo="Conector" id="CN1" filas="1" columnas="4">
    <pin nombre="1" nodo="PD12"/>
  </componente>
  <componente tipo="Led" id="LA" a_vss="si"><pin nombre="anodo" nodo="CN1.1"/></componente>
  <componente tipo="Fuente" id="F"><pin nombre="pin" nodo="CN1.2"/></componente>
  <componente tipo="Led" id="LB" a_vss="si"><pin nombre="anodo" nodo="CN1.2"/></componente>
</placa>
""")
    rc, out, err = corre(sim, [placa, "--ms=1"])
    check(rc == 0 and nodo_de_led(out, "LA") == "PD12",
          "un LED en CN1.1, que esta soldado a PD12, ES un LED en PD12")
    check(nodo_de_led(out, "LB") == "CN1.2" and led(out, "LB") == "encendido",
          "uno en CN1.2, al aire, es un nodo propio: con la Fuente en el, luce")
    malas = [
        ('<componente tipo="Conector" id="J" filas="1"/>', "falta columnas", "sin columnas"),
        ('<componente tipo="Conector" id="J" columnas="3" numeracion="raro"/>',
         "numeracion", "numeracion que no es zigzag ni filas"),
        ('<componente tipo="Conector" id="J" columnas="3"><pin nombre="4" nodo="PA1"/>'
         '</componente>', "del 1 al 3", "un pin 4 en un conector de 3"),
        ('<componente tipo="Conector" id="P1" columnas="3"/>', "seria el nombre de un pad",
         "un conector llamado P1, cuyo pin 1 seria PB1"),
    ]
    for xml, dice, que in malas:
        f = cp.escribe("mal.xml", '<placa nombre="m"><mcu tipo="STM32F407VG" id="u0"/>%s</placa>'
                       % xml)
        rc, out, err = corre(sim, [f, "--valida"])
        check(rc != 0 and dice in err, "%s: error que lo dice" % que)


# ---------------------------------------------------------------------------
# C2
# ---------------------------------------------------------------------------
def c2_nucleo_y_shield(sim):
    grupo("C2 Una Nucleo con un shield enchufado (placas/nucleo_y_shield.xml)")
    rc, out, err = corre(sim, ["placas/shield_leds.xml", "--valida"])
    check(rc == 0 and "SIN MCU" in out, "el shield solo, sin chip, valida")
    rc, out, err = corre(sim, ["placas/nucleo_y_shield.xml", "--valida"])
    check(rc == 0 and "sistema 'nucleo-y-shield': 2 placas: N (nucleo-f446re), "
          "S (shield-leds)" in out and out.count("[acopla]") == 4 and "0 avisos" in out,
          "el sistema valida: dos placas, cuatro acoples y ni un aviso")
    check("mcu N/u0: verif/fw/blinky446/blinky446.bin" in out,
          "el chip se llama N/u0, y lleva el firmware que dice el <sistema>")
    # El blinky446 conmuta PA5 cada 100 ms. Se mira en una ventana de tiempo
    # en la que esta encendido y en otra en que no.
    estados = {}
    for ms in (250, 350):
        rc, out, err = corre(sim, ["placas/nucleo_y_shield.xml", "--ms=%d" % ms])
        estados[ms] = (led(out, "N/LD2"), led(out, "S/LD_D13"), nodo_de_led(out, "S/LD_D13"))
    check(estados[250][:2] == ("encendido", "encendido") and
          estados[350][:2] == ("apagado", "apagado") and estados[250][2] == "N/u0.PA5",
          "el blinky enciende y apaga A LA VEZ el LD2 de la Nucleo y el LED del shield: el "
          "D13 del shield es N/u0.PA5 (%s)" % estados)
    check(led(out, "S/LD_PWR") == "encendido" and nodo_de_led(out, "S/LD_PWR") == "N/u0.VDD",
          "y el LED de alimentacion del shield luce con el VDD de la Nucleo: su J6.4 es el "
          "+3V3, soldado a N/u0.VDD")


# ---------------------------------------------------------------------------
# C3
# ---------------------------------------------------------------------------
SIS_ESPEJO = """<sistema nombre="espejo">
  <placa id="A" nombre="fuentes">
    <componente tipo="Conector" id="J" filas="2" columnas="3"/>
    <componente tipo="Fuente" id="F"><pin nombre="pin" nodo="J.1"/></componente>
    <componente tipo="Conector" id="K" filas="1" columnas="4"/>
    <componente tipo="Fuente" id="G"><pin nombre="pin" nodo="K.1"/></componente>
    <componente tipo="Conector" id="H" filas="1" columnas="4"/>
    <componente tipo="Fuente" id="E"><pin nombre="pin" nodo="H.3"/></componente>
  </placa>
  <placa id="B" nombre="leds">
    <componente tipo="Conector" id="J" filas="2" columnas="3"/>
    <componente tipo="Led" id="J1" a_vss="si"><pin nombre="anodo" nodo="J.1"/></componente>
    <componente tipo="Led" id="J2" a_vss="si"><pin nombre="anodo" nodo="J.2"/></componente>
    <componente tipo="Conector" id="K" filas="1" columnas="4"/>
    <componente tipo="Led" id="K1" a_vss="si"><pin nombre="anodo" nodo="K.1"/></componente>
    <componente tipo="Led" id="K4" a_vss="si"><pin nombre="anodo" nodo="K.4"/></componente>
    <componente tipo="Conector" id="H" filas="1" columnas="4"/>
    <componente tipo="Led" id="H5" a_vss="si"><pin nombre="anodo" nodo="H.4"/></componente>
  </placa>
  <acopla a="A/J" b="B/J"%s/>
  <acopla a="A/K" b="B/K"%s/>
  <hilo a="A/H.3" b="B/H.4"/>
</sistema>
"""


def c3_espejo(sim, cp):
    grupo("C3 Pin a pin, en espejo, y un hilo que cruza")
    f = cp.escribe("espejo_no.xml", SIS_ESPEJO % ("", ""))
    rc, out, err = corre(sim, [f, "--ms=1"])
    check(rc == 0 and led(out, "B/J1") == "encendido" and led(out, "B/J2") == "apagado" and
          led(out, "B/K1") == "encendido" and led(out, "B/K4") == "apagado",
          "pin a pin: la Fuente del 1 de A enciende el LED del 1 de B, en el 2x3 y en el 1x4")
    f = cp.escribe("espejo_si.xml", SIS_ESPEJO % (' espejo="si"', ' espejo="si"'))
    rc, out, err = corre(sim, [f, "--ms=1"])
    check(rc == 0 and led(out, "B/J1") == "apagado" and led(out, "B/J2") == "encendido",
          "en espejo, un 2x3 en zigzag da la vuelta a las filas: el 1 cae sobre el 2")
    check(led(out, "B/K1") == "apagado" and led(out, "B/K4") == "encendido",
          "y uno de una sola fila, a las columnas: el 1 cae sobre el 4")
    check(led(out, "B/H5") == "encendido" and nodo_de_led(out, "B/H5") == "A/H.3",
          "un <hilo> une el 3 de A con el 4 de B, que no estan enfrente")


# ---------------------------------------------------------------------------
# C4
# ---------------------------------------------------------------------------
def c4_dos_mcus(sim, cp):
    grupo("C4 Dos placas con un MCU cada una")
    nucleo = os.path.join(SRC, "placas", "nucleo_f446re.xml")
    f = cp.escribe("dos.xml", """<sistema nombre="dos-nucleo">
  <placa id="A" fichero="%s"/>
  <placa id="B" fichero="%s"/>
  <hilo a="A/CN9.2" b="B/CN9.1"/>
  <hilo a="A/PA3" b="B/PA2"/>
  <mcu ref="A/u0" puerto_gdb="3401"/>
</sistema>
""" % (nucleo, nucleo))
    rc, out, err = corre(sim, [f, "--valida"])
    check(rc == 0 and "2 MCU(s)" in out and "mcu A/u0" in out and "mcu B/u0" in out and
          "0 avisos" in out,
          "la misma placa dos veces: A/u0 y B/u0, sin pisarse, y la UART cruzada con dos "
          "hilos -uno por conector, otro de pad a pad, con PA3 resuelto en SU placa-")
    check("gdb por pines en el puerto 3401" in out,
          "el <sistema> le pone puerto de GDB al chip de una placa sin tocar su fichero")
    rc, out, err = corre(sim, [f, "verif/fw/blinky446/blinky446.bin", "--valida"])
    check(rc != 0 and "no dicen a cual" in err and '<mcu ref="A/u0"' in err,
          "un firmware suelto ya no dice a cual: el error dice como escribirlo en el sistema")
    rc, out, err = corre(sim, ["placas/nucleo_y_shield.xml", "--valida", "--mcu",
                               "STM32F446RC"])
    check(rc == 0 and "N/u0: --mcu STM32F446RC sustituye al STM32F446RE" in out,
          "con un solo chip en todo el sistema, --mcu sigue mandando sobre su tipo")


# ---------------------------------------------------------------------------
# C5
# ---------------------------------------------------------------------------
def saludo_valida(sim, version):
    v = Ventana()
    p = arranca(sim, ["placas/nucleo_y_shield.xml", "--valida"], v.puerto)
    try:
        if not v.acepta():
            return None, None, None
        hola, placa, cat, _ = saludo_hasta_listo(v, valida=True, version=version)
        termina(p)
        return hola, placa, cat
    finally:
        if p.poll() is None:
            p.kill()
        v.cierra()


def c5_t_placa(sim):
    grupo("C5 T_PLACA: un <sistema> en la version 2, una <placa> en la 1")
    hola, placa, cat = saludo_valida(sim, 2)
    if not check(placa is not None, "saludo en la version 2"):
        return
    r = ET.fromstring(placa)
    pl = [(x.get("id"), x.get("nombre"), x.get("fichero")) for x in r.findall("placa")]
    check(r.tag == "sistema" and r.get("nombre") == "nucleo-y-shield" and
          pl == [("N", "nucleo-f446re", "nucleo_f446re.xml"), ("S", "shield-leds",
                                                              "shield_leds.xml")],
          "la raiz es <sistema>, con una <placa id nombre fichero> por placa")
    comps = {c.get("id"): c for c in r.findall("componente")}
    d13 = comps.get("S/LD_D13")
    check(d13 is not None and d13.find("pin").get("nodo") == "N/u0.PA5" and
          [m.get("id") for m in r.findall("mcu")] == ["N/u0"],
          "todo con su nombre cualificado: el LED del shield, en N/u0.PA5; el chip, N/u0")
    j5 = comps.get("S/J5")
    check(j5 is not None and len(j5.findall("pin")) == 10 and
          j5.findall("pin")[5].get("nodo") == "N/u0.PA5" and
          j5.findall("pin")[6].get("nodo") == "N/u0.VSS" and
          j5.findall("pin")[7].get("nodo") == "N/CN5.8",
          "los conectores, ya resueltos: J5.6 es N/u0.PA5, J5.7 -GND- la masa del chip, "
          "N/u0.VSS, y J5.8 -AREF, al aire en las dos- N/CN5.8")
    check([(a.get("a"), a.get("b")) for a in r.findall("acopla")] ==
          [("N/CN5", "S/J5"), ("N/CN6", "S/J6"), ("N/CN8", "S/J8"), ("N/CN9", "S/J9")],
          "y al final los cuatro <acopla>, para que la ventana sepa que se enchufo con que")
    ids_cat = [p.get("id") for p in ET.fromstring(cat).iter("pieza")]
    check("S/LD_D13" in ids_cat and "N/LD2" in ids_cat and "N/CN5" in ids_cat,
          "el catalogo usa los mismos nombres")
    check(hola.get("mcu") == "STM32F446RE" and
          hola.get("firmware") == "verif/fw/blinky446/blinky446.bin",
          "T_HOLA dice el tipo del chip y su firmware, el que puso el <sistema>")
    hola1, placa1, cat1 = saludo_valida(sim, 1)
    if not check(placa1 is not None, "saludo en la version 1"):
        return
    r1 = ET.fromstring(placa1)
    check(r1.tag == "placa" and r1.get("nombre") == "nucleo-y-shield" and
          not r1.findall("placa") and not r1.findall("acopla") and
          len(r1.findall("componente")) == len(r.findall("componente")),
          "en la 1, la raiz de siempre, <placa>, con las mismas piezas y sin lo que solo "
          "tiene un sistema: una ventana vieja lo pinta, sin agrupar")


# ---------------------------------------------------------------------------
# C6
# ---------------------------------------------------------------------------
def c6_errores(sim, cp):
    grupo("C6 Los errores de un sistema")
    cp.escribe("shield.xml", open(os.path.join(SRC, "placas", "shield_leds.xml"),
                                  encoding="utf-8").read())
    cp.escribe("nucleo.xml", open(os.path.join(SRC, "placas", "nucleo_f446re.xml"),
                                  encoding="utf-8").read())
    casos = [
        ('<placa id="A/B" fichero="shield.xml"/>', "el id de una placa", "un id con barra"),
        ('<placa id="A" fichero="shield.xml"/><placa id="A" fichero="shield.xml"/>',
         "id repetido", "dos placas con el mismo id"),
        ('<placa id="A" fichero="no_existe.xml"/>', "no esta; se ha buscado en",
         "un fichero que no esta"),
        ('<placa id="A" fichero="shield.xml"/><placa id="B" fichero="shield.xml"/>'
         '<acopla a="A/LD_D13" b="B/J5"/>', "no un Conector",
         "acoplar algo que no es un conector"),
        ('<placa id="A" fichero="shield.xml"/><placa id="B" fichero="shield.xml"/>'
         '<acopla a="A/J5" b="B/J6"/>', "no tienen los mismos pines",
         "conectores de 10 y de 8 pines"),
        ('<placa id="A" fichero="shield.xml"/><placa id="B" fichero="shield.xml"/>'
         '<placa id="C" fichero="shield.xml"/>'
         '<acopla a="A/J5" b="B/J5"/><acopla a="A/J5" b="C/J5"/>', "ya esta en otro acople",
         "un conector enchufado a dos"),
        ('<placa id="A" fichero="shield.xml"/><placa id="B" fichero="shield.xml"/>'
         '<acopla a="A/J5" b="X/J5"/>', "no hay ninguna placa 'X'",
         "una placa que no esta en el sistema"),
        ('<placa id="A" fichero="shield.xml"/><placa id="B" fichero="shield.xml"/>'
         '<hilo a="A/J5.1" b="B/no_hay"/>', "no es ningun nodo",
         "un hilo a un nodo que no existe"),
        ('<placa id="A" fichero="shield.xml"/><placa id="B" fichero="shield.xml"/>'
         '<hilo a="A/J5.1" b="B/PA5"/>', "la placa B no lleva ninguno",
         "un hilo a un pin de MCU de una placa sin MCU"),
        ('<placa id="A" fichero="nucleo.xml"/><mcu ref="A/u7" firmware="x.bin"/>',
         "no hay ningun MCU", "<mcu ref> a un chip que no esta"),
        ('<placa id="A" nombre="a"><componente tipo="Led" id="L"><pin nombre="anodo" '
         'nodo="B/x"/></componente></placa>', "lleva '/'",
         "una placa que nombra un nodo de otra: eso solo se dice en el sistema"),
        ('<placa id="A" fichero="shield.xml"/><cable a="x" b="y"/>',
         "elemento desconocido dentro de <sistema>", "un elemento que no existe"),
    ]
    for cuerpo, dice, que in casos:
        f = cp.escribe("mal_sis.xml", '<sistema nombre="mal">%s</sistema>' % cuerpo)
        rc, out, err = corre(sim, [f, "--valida"])
        check(rc != 0 and dice in (out + err), "%s: error que lo dice%s"
              % (que, "" if dice in (out + err) else " (dijo: %s)" % (err.strip()[-160:])))
    f = cp.escribe("sis_en_sis.xml", '<sistema nombre="x"><placa id="A" fichero="mal_sis.xml"/>'
                   '</sistema>')
    cp.escribe("mal_sis.xml", '<sistema nombre="y"><placa id="Z" fichero="shield.xml"/></sistema>')
    rc, out, err = corre(sim, [f, "--valida"])
    check(rc != 0 and "un sistema dentro de otro" in err, "un sistema dentro de otro, todavia no")
    f = cp.escribe("sin_mcu_sis.xml", '<sistema nombre="s"><placa id="A" fichero="shield.xml"/>'
                   '</sistema>')
    rc, out, err = corre(sim, [f, "--valida", "--mcu", "STM32F446RE"])
    check(rc != 0 and "--mcu no pone un MCU" in err,
          "--mcu en un sistema sin chips: no se sabe en que placa iria")


# ---------------------------------------------------------------------------
# C7
# ---------------------------------------------------------------------------
def c7_pila(sim, cp):
    grupo("C7 Una pila PC/104: un acople de tres")
    rc, out, err = corre(sim, ["placas/pila_pc104.xml", "--valida"])
    check(rc == 0 and "[acopla] CPU/J1, L1/J1 y L2/J1, en pila" in out and
          "0 avisos" in out,
          "la pila valida: un acople de tres conectores, y ni un aviso")
    est = {}
    for ms in (150, 250):
        rc, out, err = corre(sim, ["placas/pila_pc104.xml", "--ms=%d" % ms])
        est[ms] = (led(out, "L1/LD1"), led(out, "L2/LD1"), nodo_de_led(out, "L2/LD1"))
    check(est[150][:2] == ("apagado", "apagado") and est[250][:2] == ("encendido", "encendido")
          and est[250][2] == "CPU/u0.PD12",
          "el pin 1 es el mismo hilo en las tres placas: el blinky de la CPU enciende y "
          "apaga a la vez el LD1 de los dos modulos, que son el mismo fichero (%s)" % est)
    cp.escribe("cpu.xml", open(os.path.join(SRC, "placas", "pc104_cpu.xml"),
                               encoding="utf-8").read())
    cp.escribe("leds.xml", open(os.path.join(SRC, "placas", "pc104_leds.xml"),
                                encoding="utf-8").read())
    cp.escribe("corto.xml", '<placa nombre="corto"><componente tipo="Conector" id="J1" '
                            'filas="2" columnas="20"/></placa>')
    placas = ('<placa id="A" fichero="cpu.xml"/><placa id="B" fichero="leds.xml"/>'
              '<placa id="C" fichero="leds.xml"/><placa id="D" fichero="corto.xml"/>')
    casos = [
        ('<acopla conectores="A/J1 B/J1 C/J1" espejo="si"/>', "dos y solo dos",
         "una pila en espejo"),
        ('<acopla conectores="A/J1 B/J1 D/J1"/>', "no tienen los mismos pines",
         "un conector de 40 en una pila de 64"),
        ('<acopla conectores="A/J1"/>', "al menos dos", "una pila de uno"),
        ('<acopla conectores="A/J1 B/J1 A/J1"/>', "aparece dos veces",
         "el mismo conector dos veces en la pila"),
        ('<acopla a="A/J1" b="B/J1" conectores="A/J1 B/J1"/>', "las dos cosas no",
         "a= y b= junto con conectores="),
        ('<acopla a="A/J1" b="B/J1"/><acopla a="B/J1" b="C/J1"/>', "pila PC/104",
         "la pila hecha de acoples de dos: el error dice como escribirla"),
    ]
    for cuerpo, dice, que in casos:
        f = cp.escribe("mal_pila.xml", '<sistema nombre="mal">%s%s</sistema>' % (placas, cuerpo))
        rc, out, err = corre(sim, [f, "--valida"])
        check(rc != 0 and dice in (out + err), "%s: error que lo dice%s"
              % (que, "" if dice in (out + err) else " (dijo: %s)" % (err.strip()[-160:])))


# ---------------------------------------------------------------------------
# C8
# ---------------------------------------------------------------------------
def c8_dibujable(sim):
    grupo("C8 Lo que T_PLACA cuenta de cada placa, para poder dibujarla")
    v = Ventana()
    p = arranca(sim, ["placas/pila_pc104.xml", "--valida"], v.puerto)
    try:
        v.acepta()
        _, placa, _, _ = saludo_hasta_listo(v, valida=True, version=2)
        termina(p)
    finally:
        if p.poll() is None:
            p.kill()
        v.cierra()
    if not check(placa is not None, "saludo en la version 2"):
        return
    r = ET.fromstring(placa)
    pls = {x.get("id"): x for x in r.findall("placa")}
    check(list(pls) == ["CPU", "L1", "L2"] and pls["CPU"].get("piezas") == "2" and
          pls["L1"].get("piezas") == "3" and pls["L1"].get("fichero") == "pc104_leds.xml",
          "una <placa> por placa, en orden, con cuantas piezas lleva cada una")
    m = pls["CPU"].findall("mcu")
    check(len(m) == 1 and m[0].get("ref") == "CPU/u0" and m[0].get("tipo") == "STM32F407VG" and
          not pls["L1"].findall("mcu"),
          "con sus chips: la CPU lleva CPU/u0, un STM32F407VG; los modulos, ninguno")
    cs = [(c.get("ref"), c.get("filas"), c.get("columnas"), c.get("numeracion"),
           c.get("acople")) for p_ in pls.values() for c in p_.findall("conector")]
    check(cs == [("CPU/J1", "2", "32", "zigzag", "0"), ("L1/J1", "2", "32", "zigzag", "0"),
                 ("L2/J1", "2", "32", "zigzag", "0")],
          "y sus conectores con su forma -2x32, en zigzag- y el acople en el que estan")
    a = r.findall("acopla")
    check(len(a) == 1 and a[0].get("n") == "0" and
          a[0].get("conectores") == "CPU/J1 L1/J1 L2/J1" and
          a[0].get("placas") == "CPU L1 L2" and a[0].get("a") is None,
          "el acople dice sus tres conectores y las tres placas que une; sin a= ni b=, "
          "que solo tienen sentido con dos")
    v = Ventana()
    p = arranca(sim, ["placas/nucleo_y_shield.xml", "--valida"], v.puerto)
    try:
        v.acepta()
        _, placa, _, _ = saludo_hasta_listo(v, valida=True, version=2)
        termina(p)
    finally:
        if p.poll() is None:
            p.kill()
        v.cierra()
    r = ET.fromstring(placa) if placa else None
    a = r.findall("acopla") if r is not None else []
    check(len(a) == 4 and a[0].get("a") == "N/CN5" and a[0].get("b") == "S/J5" and
          a[0].get("conectores") == "N/CN5 S/J5" and a[0].get("placas") == "N S",
          "uno de dos lleva ademas a= y b=, como lo lee una ventana de la primera "
          "version de los sistemas")


# ---------------------------------------------------------------------------
# C9
# ---------------------------------------------------------------------------
SIS_RESET = """<sistema nombre="reset">
  <placa id="A" nombre="a">
    <mcu tipo="STM32F407VG" id="u0"/>
    <nodo id="PH0"/>
    <componente tipo="Crystal" id="X" vdd="3.3"><pin nombre="osc_in" nodo="PH0"/></componente>
    <componente tipo="Led" id="L" a_vss="si"><pin nombre="anodo" nodo="PD12"/></componente>
    <componente tipo="Button" id="R" normalmente="cerrado" rebote="no">
      <pin nombre="pin" nodo="NRST"/>
    </componente>
  </placa>
  <placa id="B" nombre="b">
    <mcu tipo="STM32F407VG" id="u0"/>
    <nodo id="PH0"/>
    <componente tipo="Crystal" id="X" vdd="3.3"><pin nombre="osc_in" nodo="PH0"/></componente>
    <componente tipo="Led" id="L" a_vss="si"><pin nombre="anodo" nodo="PD12"/></componente>
    <componente tipo="Conector" id="J" filas="1" columnas="2">
      <pin nombre="1" nodo="VSS"/><pin nombre="2" nodo="BOOT0"/>
    </componente>
  </placa>
  %s
  <mcu ref="A/u0" firmware="verif/fw/blinky/blinky.bin"/>
  <mcu ref="B/u0" firmware="verif/fw/blinky/blinky.bin"/>
</sistema>
"""


def c9_alimentacion(sim, cp):
    grupo("C9 VDD, masa, NRST y BOOT0 entre chips")
    f = cp.escribe("reset0.xml", SIS_RESET % "")
    rc, out, err = corre(sim, [f, "--ms=250"])
    check(rc == 0 and led(out, "A/L") == "apagado" and led(out, "B/L") == "encendido" and
          "308 nodos" in out,
          "sin unir nada, el pulsador NC de A sujeta el reset de A, y B arranca y "
          "enciende su LED")
    f = cp.escribe("reset1.xml", SIS_RESET % '<hilo a="A/NRST" b="B/NRST"/>')
    rc, out, err = corre(sim, [f, "--ms=250"])
    check(rc == 0 and led(out, "A/L") == "apagado" and led(out, "B/L") == "apagado" and
          "307 nodos" in out and "0 avisos" in out,
          "con los NRST unidos por un hilo, el reset de A para tambien a B: un nodo menos, "
          "y ni un aviso")
    f = cp.escribe("reset2.xml", SIS_RESET % (
        '<hilo a="A/VDD" b="B/VDD"/><hilo a="A/VSS" b="B/J.1"/>'
        '<hilo a="A/BOOT0" b="B/J.2"/>'))
    rc, out, err = corre(sim, [f, "--ms=250"])
    check(rc == 0 and led(out, "B/L") == "encendido" and "305 nodos" in out and
          "0 avisos" in out,
          "VDD, VSS -por un pin de conector- y BOOT0 de los dos chips unidos: tres nodos "
          "menos, y B arranca igual")
    f = cp.escribe("une_nrst.xml", """<placa nombre="dos">
  <mcu tipo="STM32F407VG" id="u0"/><mcu tipo="STM32F407VG" id="u1"/>
  <nodo id="rst" une="u0.NRST u1.NRST"/>
  <componente tipo="Button" id="R" rebote="no"><pin nombre="pin" nodo="rst"/></componente>
</placa>
""")
    rc, out, err = corre(sim, [f, "--valida"])
    check(rc == 0 and "0 avisos" in out,
          "y en una sola placa, un <nodo une> con los NRST de dos chips y un pulsador de "
          "reset para los dos")


# ---------------------------------------------------------------------------
# C10
# ---------------------------------------------------------------------------
def saludo_con_dibujos(sim, args, version=2):
    """(rc, salida, placa, ilustraciones, avisos) de un --valida con ventana"""
    v = Ventana()
    p = arranca(sim, args + ["--valida"], v.puerto)
    try:
        if not v.acepta():
            return None, "", None, [], []
        _, placa, _, _ = saludo_hasta_listo(v, valida=True, version=version)
        resto_del_saludo(v)
        rc, out, err = termina(p)
        return rc, out + err, placa, v.ilustraciones, v.avisos_placa
    finally:
        if p.poll() is None:
            p.kill()
        v.cierra()


MODULO = """<placa nombre="modulo"%s>
  %s
  <nodo id="a"/>
  <componente tipo="Led" id="LD" a_vss="si"><pin nombre="anodo" nodo="a"/></componente>
  <componente tipo="Fuente" id="F" v="3.3"><pin nombre="pin" nodo="a"/></componente>
</placa>
"""
SVG = '<svg xmlns="http://www.w3.org/2000/svg" viewBox="0 0 10 10"><circle id="%s" cx="5" cy="5" r="2"/></svg>'


def c10_dibujos(sim, cp):
    grupo("C10 El dibujo de cada placa: T_ILUSTRACION")
    rc, out, placa, il, av = saludo_con_dibujos(sim, ["placas/nucleo_y_shield.xml"])
    check(rc == 0 and len(il) == 1 and il[0][0].get("placas") == "N" and
          il[0][0].get("fichero") == "nucleo_f446re.svg" and b'id="LD2"' in il[0][1] and
          il[0][1].lstrip().startswith(b"<?xml"),
          "la Nucleo del sistema lleva su dibujo sin decirlo -se llama como ella-: un "
          "T_ILUSTRACION, para la placa N, con el SVG tal cual")
    # Los kB, los del fichero tal como esta en ESTA maquina: en Windows, con
    # core.autocrlf, el SVG sale con CRLF y pesa un 2 % mas
    kb = (os.path.getsize(os.path.join(SRC, "placas", "nucleo_f446re.svg")) + 1023) // 1024
    check(("dibujo N: nucleo_f446re.svg (%d kB)" % kb) in out and "dibujo S: ninguno" in out,
          "y la consola dice el de cada placa: N el suyo (%d kB), S ninguno" % kb)
    r = ET.fromstring(placa) if placa else None
    check(r is not None and all(x.get("ilustracion") is None for x in r.findall("placa")),
          "en T_PLACA, nada: el dibujo que se encuentra sin decirlo no es de la placa")
    rc, out, placa, il, av = saludo_con_dibujos(sim, ["placas/nucleo_f446re.xml"], 1)
    check(rc == 0 and len(il) == 1 and il[0][0].get("placas") == "" and
          "dibujo: nucleo_f446re.svg" in out,
          "una placa suelta, tambien en la version 1: placas= vacio quiere decir ella")
    rc, out, placa, il, av = saludo_con_dibujos(sim, ["placas/pila_pc104.xml"])
    check(rc == 0 and il == [] and "dibujo CPU: ninguno" in out,
          "sin dibujos, ningun T_ILUSTRACION")

    cp.escribe("dib.svg", SVG % "led")
    cp.escribe("otro.svg", SVG % "LD")
    cp.escribe("mod.xml", MODULO % (' ilustracion="dib.svg"',
                                    '<ilustracion><enlace pieza="LD" elemento="led" '
                                    'efecto="brillo"/></ilustracion>'))
    f = cp.escribe("pila.xml", """<sistema nombre="dos-modulos">
  <placa id="M1" fichero="mod.xml"/>
  <placa id="M2" fichero="mod.xml"/>
  <placa id="M3" fichero="mod.xml" ilustracion="otro.svg"/>
</sistema>
""")
    rc, out, placa, il, av = saludo_con_dibujos(sim, [f])
    pl = {i[0].get("fichero"): i[0].get("placas") for i in il}
    check(rc == 0 and len(il) == 2 and pl == {"dib.svg": "M1 M2", "otro.svg": "M3"},
          "uno por FICHERO, con las placas que lo usan: dib.svg para M1 y M2, una vez; y "
          "otro.svg para M3, que es el que pone el montaje")
    check("dibujo M2: dib.svg, el mismo que M1" in out, "y la consola lo dice")
    r = ET.fromstring(placa) if placa else None
    pls = {x.get("id"): x for x in r.findall("placa")} if r is not None else {}
    e1 = pls["M1"].findall("ilustracion/enlace") if "M1" in pls else []
    check(pls.get("M1") is not None and pls["M1"].get("ilustracion") == "dib.svg" and
          [(e.get("pieza"), e.get("elemento"), e.get("efecto")) for e in e1] ==
          [("LD", "led", "brillo")],
          "T_PLACA dice el dibujo declarado de cada placa y su tabla de enlaces, con el "
          "nombre de la pieza en SU placa")
    check(pls.get("M3") is not None and pls["M3"].get("ilustracion") == "otro.svg" and
          not pls["M3"].findall("ilustracion"),
          "el del montaje manda, y sin la tabla de la placa, que era de su dibujo")
    rc, out, placa, il, av = saludo_con_dibujos(sim, [cp.d + "/mod.xml"], 1)
    r = ET.fromstring(placa) if placa else None
    check(r is not None and r.get("ilustracion") == "dib.svg" and
          [e.get("elemento") for e in r.findall("ilustracion/enlace")] == ["led"],
          "una placa suelta: en su raiz, como se escribe en el fichero")

    # Lo que falla: avisos, y la simulacion sigue
    cp.escribe("falta.xml", MODULO % (' ilustracion="no_esta.svg"', ""))
    cp.escribe("texto.svg", "esto no es un dibujo\n")
    cp.escribe("texto.xml", MODULO % (' ilustracion="texto.svg"', ""))
    cp.escribe("gordo.svg", "<svg>" + " " * (2 * 1024 * 1024) + "</svg>")
    cp.escribe("gordo.xml", MODULO % (' ilustracion="gordo.svg"', ""))
    for fich, que, texto in (("falta.xml", "no se encuentra su dibujo", "un fichero que no esta"),
                             ("texto.xml", "no parece un SVG", "uno que no es SVG"),
                             ("gordo.xml", "y el maximo es 2048", "uno de mas de 2 MiB")):
        rc, out, placa, il, av = saludo_con_dibujos(sim, [os.path.join(cp.d, fich), "--verbose"])
        check(rc == 0 and il == [] and any(que in a[3] for a in av) and "[dibujo]" in out,
              "%s: un aviso -en la consola y a la ventana- y no se manda" % texto)
    # Y los errores de la placa: no se monta
    for txt, que, texto in (
            (MODULO % (' ilustarcion="x.svg"', ""), "atributo desconocido: ilustarcion",
             "un atributo de la raiz mal escrito ya no se ignora"),
            (MODULO % ("", '<ilustracion><enlace pieza="LD9" elemento="x"/></ilustracion>'),
             "no tiene ninguna pieza 'LD9'", "una tabla que nombra una pieza que no hay"),
            (MODULO % ("", '<ilustracion><enlace pieza="LD" elemento="x" efecto="luz"/>'
                       '</ilustracion>'), "efecto 'luz' desconocido", "un efecto que no existe"),
            (MODULO % ("", '<ilustracion><enlace pieza="LD" elemento="x"/>'
                       '<enlace pieza="LD" elemento="y"/></ilustracion>'),
             "ya esta en la tabla", "una pieza dos veces")):
        f = cp.escribe("mal.xml", txt)
        rc, out, err = corre(sim, [f, "--valida"])
        check(rc != 0 and que in err, "%s: \"%s\"" % (texto, que))


# ---------------------------------------------------------------------------
# C11
# ---------------------------------------------------------------------------
# La barra, con una placa de pruebas sin MCU enfrente, acoplada a su P1 -de
# nueve pines, por numero: el 1 de J cae en P1.COM y el k+1 en P1.Dk-: lo que
# se pone en cada pin lo dicen las piezas de P
SIS_BARRA = """<sistema nombre="banco-barra">
  <placa id="B" fichero="%s"/>
  <placa id="P">
    <componente tipo="Conector" id="J" filas="1" columnas="9"/>
    %s
  </placa>
  <acopla a="B/P1" b="P/J"/>
</sistema>
"""
COM = 1                         # el pin de J que cae en P1.COM


def D(k):
    """El pin de J que cae en P1.Dk"""
    return k + 1


def fuente(pin, v=3.3):
    return ('<componente tipo="Fuente" id="F%d" v="%g"><pin nombre="pin" nodo="J.%d"/>'
            '</componente>' % (pin, v, pin))


def masa(pin):
    return '<componente tipo="Gnd" id="G%d"><pin nombre="pin" nodo="J.%d"/></componente>' % (
        pin, pin)


def c11_barra(sim, cp):
    grupo("C11 Una barra de 8 LEDs con el comun en el conector")
    bien = True
    for comun in ("anodo", "catodo"):
        for col in ("rojo", "azul"):
            rc, out, err = corre(sim, ["placas/barra8_%s_comun_%s.xml" % (comun, col),
                                       "--valida"])
            bien = bien and rc == 0 and \
                "SIN MCU, 9 componentes, 9 nodos, 0 avisos" in out and \
                ("dibujo: barra8_%s.svg" % col) in out
    check(bien, "las cuatro barras -anodo o catodo comun, roja o azul- validan sin un aviso: "
          "el conector y ocho LEDs, nueve nodos, y el dibujo de su color")

    def banco(barra, piezas):
        f = cp.escribe("banco.xml", SIS_BARRA % (os.path.join(SRC, "placas", barra),
                                                 "\n    ".join(piezas)))
        return corre(sim, [f, "--ms=1"])

    rc, out, err = banco("barra8_anodo_comun_rojo.xml",
                         [fuente(COM), masa(D(1)), fuente(D(2)), masa(D(3))])
    check(rc == 0 and led(out, "B/D1") == "encendido" and
          medida(out, "B/D1") == "3.30 V, 0.75 mA" and led(out, "B/D3") == "encendido",
          "anodo comun a 3,3 V: el LED con su pin a masa luce, con (3,3 - 1,8) / 2 kohm = "
          "0,75 mA: \"%s\"" % medida(out, "B/D1"))
    check(led(out, "B/D2") == "apagado" and medida(out, "B/D2") == "0.00 V, 0.00 mA",
          "el que tiene su pin tambien a 3,3 V no: no hay tension entre sus patillas")
    check(led(out, "B/D4") == "apagado" and medida(out, "B/D4") == "un extremo al aire" and
          "LED B/D1 entre B/P1.COM y B/P1.D1" in out,
          "ni el de un pin al aire, y se dice; el informe dice entre que nodos esta cada uno")
    rc, out, err = banco("barra8_anodo_comun_rojo.xml", [masa(D(1)), masa(D(3))])
    check(rc == 0 and all(led(out, "B/D%d" % k) == "apagado" for k in range(1, 9)) and
          medida(out, "B/D1") == "un extremo al aire",
          "con el comun al aire no luce ninguno: no va por dentro ni a VDD ni a masa")
    rc, out, err = banco("barra8_catodo_comun_azul.xml",
                         [masa(COM), fuente(D(1)), fuente(D(3), 5.0), masa(D(2))])
    check(rc == 0 and medida(out, "B/D1") == "3.30 V, 0.15 mA" and
          medida(out, "B/D3") == "5.00 V, 1.00 mA" and led(out, "B/D2") == "apagado",
          "catodo comun a masa, azul: con 3,3 V en su pin pasan 0,15 mA y con 5 V, 1 mA; "
          "el de un pin a masa no luce")
    rc, out, err = banco("barra8_catodo_comun_azul.xml", [fuente(COM), masa(D(1))])
    check(rc == 0 and led(out, "B/D1") == "apagado" and
          medida(out, "B/D1") == "-3.30 V, 0.00 mA",
          "y al reves -el comun alto y el pin a masa- es un diodo en inversa, y no conduce")

    f = cp.escribe("led_mal.xml", """<placa nombre="mal">
  <nodo id="a" externo="si"/><nodo id="k" externo="si"/>
  <componente tipo="Fuente" id="F"><pin nombre="pin" nodo="a"/></componente>
  <componente tipo="Led" id="L" a_vss="no">
    <pin nombre="anodo" nodo="a"/><pin nombre="catodo" nodo="k"/>
  </componente>
</placa>
""")
    rc, out, err = corre(sim, [f, "--valida"])
    todo = out + err                     # SystemC lo dice por la salida estandar
    check(rc != 0 and "L: con 'anodo' y 'catodo' en sus nodos" in todo and "'a_vss'" in todo,
          "con las dos patillas, a_vss no tiene sentido, y escribirlo es un error que lo dice")

    rc, out, err = corre(sim, ["placas/barra8_en_nucleo.xml", "--valida"])
    check(rc == 0 and "1 MCU(s), 22 componentes, 171 nodos, 0 avisos" in out and
          "dibujo B: barra8_rojo.svg" in out,
          "placas/barra8_en_nucleo.xml: la barra cableada a la Nucleo con nueve hilos, el "
          "comun a D10; ni un aviso")

    def encendidos(out):
        return [k for k in range(1, 9) if led(out, "B/D%d" % k) == "encendido"]

    def corre_ms(fichero, lista):
        vistos = []
        for ms in lista:
            rc, out, err = corre(sim, [fichero, "--ms=%d" % ms])
            vistos.append(encendidos(out) if rc == 0 else None)
        return vistos

    vistos = corre_ms("placas/barra8_en_nucleo.xml", (25, 75, 375, 425, 475))
    check(vistos == [[1], [2], [8], [], []],
          "con el anodo comun en un pin a 1, la luz corre de D1 a D8 cada 50 ms; y con el "
          "pin a 0, la barra se apaga entera: %s" % vistos)
    rc, out, err = corre(sim, ["placas/barra8_en_nucleo.xml", "--ms=75"])
    check("LED B/D2 entre N/u0.PB6 y N/u0.PA9: encendido" in out,
          "el comun es el PB6 de la Nucleo y el D2, su PA9: los hilos unen los nodos de las "
          "dos placas")
    with open(os.path.join(SRC, "placas", "barra8_en_nucleo.xml"), encoding="utf-8") as fx:
        sis = fx.read()
    for de, a in (("nucleo_f446re.xml", "nucleo_f446re.xml"),
                  ("barra8_anodo_comun_rojo.xml", "barra8_catodo_comun_azul.xml")):
        sis = sis.replace('fichero="%s"' % de,
                          'fichero="%s"' % os.path.join(SRC, "placas", a))
    vistos = corre_ms(cp.escribe("barra_catodo.xml", sis), (75, 425, 475, 775))
    check(vistos == [[], [1], [2], [8]],
          "con la de catodo comun, el mismo firmware: apagada mientras el comun esta a 1, "
          "y la luz corre cuando pasa a 0: %s" % vistos)


# ---------------------------------------------------------------------------
# C12
# ---------------------------------------------------------------------------
def c12_nombres_y_morpho(sim, cp):
    grupo("C12 Pines de conector con nombre, y los morpho de la Nucleo")
    f = cp.escribe("nombres.xml", """<placa nombre="nombres">
  <mcu tipo="STM32F407VG" id="u0"/>
  <componente tipo="Conector" id="P1" filas="1" columnas="4" nombres="COM D1 D2 D3">
    <pin nombre="COM" nodo="PD12"/>
  </componente>
  <componente tipo="Conector" id="J" filas="1" columnas="3" nombres="- X -">
    <pin nombre="3" nodo="PD13"/>
  </componente>
  <componente tipo="Fuente" id="F"><pin nombre="pin" nodo="P1.D1"/></componente>
  <componente tipo="Led" id="LC" a_vss="si"><pin nombre="anodo" nodo="P1.COM"/></componente>
  <componente tipo="Led" id="L1" a_vss="si"><pin nombre="anodo" nodo="P1.D1"/></componente>
  <componente tipo="Led" id="LJ" a_vss="si"><pin nombre="anodo" nodo="J.3"/></componente>
  <componente tipo="Led" id="LX" a_vss="si"><pin nombre="anodo" nodo="J.X"/></componente>
  <componente tipo="Led" id="LB" a_vss="si"><pin nombre="anodo" nodo="P1.1"/></componente>
</placa>
""")
    rc, out, err = corre(sim, [f, "--ms=1"])
    check(rc == 0 and nodo_de_led(out, "LC") == "PD12",
          "nombres=\"COM D1 D2 D3\": el pin 1 se suelda por su nombre (COM, a PD12), y un "
          "LED en P1.COM esta en PD12")
    check(nodo_de_led(out, "LJ") == "PD13" and nodo_de_led(out, "LX") == "J.X",
          "con nombres=\"- X -\", el 3 se sigue llamando por su numero (J.3, a PD13) y el "
          "2 por su nombre (J.X)")
    check(nodo_de_led(out, "L1") == "P1.D1" and led(out, "L1") == "encendido",
          "uno al aire se llama por su nombre, P1.D1, y es un nodo propio: la Fuente lo "
          "enciende")
    check(nodo_de_led(out, "LB") == "PB1",
          "y P1.1 NO es el pin 1 de P1, que se llama COM: es el pad PB1, como siempre")

    malas = [
        ('nombres="A B C"', "hay 3 y el conector tiene 4", "tres nombres para cuatro pines"),
        ('nombres="A B A C"', "'A' esta dos veces", "un nombre repetido"),
        ('nombres="A 7 C D"', "'7' no vale", "un nombre que es un numero"),
        ('nombres="A B$ C D"', "'B$' no vale", "un nombre con un caracter que no vale"),
        ('nombres="A VDD C D"', "seria la patilla VDD de un MCU 'X'",
         "un nombre que haria de X.VDD la alimentacion de un chip"),
        ('nombres="A PA0 C D"', "seria el nombre de un pad",
         "uno que haria de X.PA0 un pad de un chip X"),
    ]
    f = cp.escribe("mal.xml", '<placa nombre="m"><mcu tipo="STM32F407VG" id="u0"/>'
                   '<componente tipo="Conector" id="P1" columnas="3" nombres="A - C"/></placa>')
    rc, out, err = corre(sim, [f, "--valida"])
    check(rc != 0 and "'P1.2' seria el nombre de un pad (PB2)" in err,
          "un P1 con un pin sin nombre: P1.2 seria PB2, y se dice")
    for atr, dice, que in malas:
        f = cp.escribe("mal.xml", '<placa nombre="m"><mcu tipo="STM32F407VG" id="u0"/>'
                       '<componente tipo="Conector" id="X" columnas="4" %s/></placa>' % atr)
        rc, out, err = corre(sim, [f, "--valida"])
        check(rc != 0 and dice in err, "%s: error que lo dice" % que)
    f = cp.escribe("mal.xml", '<placa nombre="m"><mcu tipo="STM32F407VG" id="u0"/>'
                   '<componente tipo="Conector" id="X" columnas="2" nombres="A B">'
                   '<pin nombre="Z" nodo="PA1"/></componente></placa>')
    rc, out, err = corre(sim, [f, "--valida"])
    check(rc != 0 and "el pin 'Z' no existe" in err and "o por su nombre: A B" in err,
          "un pin que no es ni un numero ni un nombre: el error dice cuales hay")

    # Los morpho: cada pin a su pad, y los de alimentacion a la suya
    nucleo = os.path.join(SRC, "placas", "nucleo_f446re.xml")
    f = cp.escribe("morpho.xml", """<sistema nombre="morpho">
  <placa id="N" fichero="%s"/>
  <placa id="P">
    <componente tipo="Conector" id="J" filas="1" columnas="6"/>
    <componente tipo="Led" id="L1" a_vss="si"><pin nombre="anodo" nodo="J.1"/></componente>
    <componente tipo="Led" id="L2" a_vss="si"><pin nombre="anodo" nodo="J.2"/></componente>
    <componente tipo="Led" id="L3" a_vss="si"><pin nombre="anodo" nodo="J.3"/></componente>
    <componente tipo="Led" id="L4" a_vss="si"><pin nombre="anodo" nodo="J.4"/></componente>
    <componente tipo="Led" id="L5" a_vss="si"><pin nombre="anodo" nodo="J.5"/></componente>
    <componente tipo="Led" id="L6" a_vss="si"><pin nombre="anodo" nodo="J.6"/></componente>
  </placa>
  <hilo a="P/J.1" b="N/CN7.5"/>
  <hilo a="P/J.2" b="N/CN7.38"/>
  <hilo a="P/J.3" b="N/CN10.16"/>
  <hilo a="P/J.4" b="N/CN10.11"/>
  <hilo a="P/J.5" b="N/CN7.14"/>
  <hilo a="P/J.6" b="N/CN10.32"/>
</sistema>
""" % nucleo)
    rc, out, err = corre(sim, [f, "--ms=1"])
    nodos = [nodo_de_led(out, "P/L%d" % k) for k in range(1, 7)]
    check(rc == 0 and nodos == ["N/u0.VDD", "N/u0.PC0", "N/u0.PB12", "N/u0.PA5",
                                "N/u0.NRST", "N/u0.VSSA"] and led(out, "P/L1") == "encendido",
          "los morpho van a los pines de la tarjeta: CN7.5 es VDD -y un LED ahi luce-, "
          "CN7.38 PC0, CN10.16 PB12, CN10.11 PA5 -el D13-, CN7.14 el RESET y CN10.32 "
          "AGND: %s" % nodos)

    # El sistema de ejemplo: la barra azul por los morpho, el comun a VDD
    ej = "placas/nucleo_f446re_barra8ac_azul.xml"
    rc, out, err = corre(sim, [ej, "--valida"])
    check(rc == 0 and "3 placas: N (nucleo-f446re), B (barra8-anodo-comun-azul)" in out and
          "1 MCU(s), 28 componentes, 175 nodos, 0 avisos" in out,
          "%s: la Nucleo y la barra de anodo comun azul, nueve hilos, ni un aviso -el comun "
          "es bus aunque el hilo lo lleve a VDD-" % ej)
    rc, out, err = corre(sim, [ej, "--ms=75"])
    pines = []
    for k in range(1, 9):
        for l in out.splitlines():
            l = l.strip()
            if l.startswith("LED B/D%d entre " % k):
                pines.append(l.split(" entre ")[1].split(":")[0])
    check(pines == ["N/u0.VDD y N/u0.P%s" % p for p in
                    ("C0", "C1", "C2", "C3", "B12", "B13", "B14", "B15")],
          "P1.D1..D8 en PC0..PC3 y PB12..PB15, y P1.COM en VDD, por CN7 y CN10")
    vistos = []
    for ms in (25, 75, 225, 375, 425):
        rc, out, err = corre(sim, [ej, "--ms=%d" % ms])
        vistos.append([k for k in range(1, 9) if led(out, "B/D%d" % k) == "encendido"])
    check(vistos == [[1], [2], [5], [8], [1]] and medida(out, "B/D1") == "3.29 V, 0.15 mA",
          "y el firmware hace correr la luz, un LED cada 50 ms, cada uno con su pin a cero; "
          "azul con 3,3 V, 0,15 mA: %s" % vistos)

    v = Ventana()
    p = arranca(sim, [ej, "--valida"], v.puerto)
    try:
        v.acepta()
        _, placa, _, _ = saludo_hasta_listo(v, valida=True, version=2)
        termina(p)
    finally:
        if p.poll() is None:
            p.kill()
        v.cierra()
    if not check(placa is not None, "saludo en la version 2"):
        return
    r = ET.fromstring(placa)
    cs = {c.get("ref"): c for pl in r.findall("placa") for c in pl.findall("conector")}
    check(sorted(cs) == ["B/P1", "F/JP1", "F/P1", "N/CN10", "N/CN5", "N/CN6", "N/CN7",
                         "N/CN8", "N/CN9"] and
          cs["N/CN7"].get("filas") == "2" and cs["N/CN7"].get("columnas") == "19" and
          cs["B/P1"].get("nombres") == "COM D1 D2 D3 D4 D5 D6 D7 D8" and
          cs["N/CN7"].get("nombres") is None,
          "T_PLACA cuenta los seis conectores de la Nucleo -los morpho, de 2x19-, el P1 de "
          "la barra con los nombres de sus pines y los dos del FT232RL, P1 y JP1")


# ---------------------------------------------------------------------------
# C13
# ---------------------------------------------------------------------------
def ftdi(cp, puente="5V VCC", nombre="ftdi.xml"):
    """placas/ftdi_ft232rl.xml con el puente que se pida y el puente UART en
    memoria, tecleando "eco": una copia en la carpeta de la prueba, con su
    dibujo al lado"""
    with open(os.path.join(SRC, "placas", "ftdi_ft232rl.xml"), encoding="utf-8") as f:
        x = f.read()
    x = x.replace('puente="5V VCC"', 'puente="%s"' % puente)
    x = x.replace('host="rfc2217:3356"', 'host="memoria" guion="eco\\r\\n" guion_ms="20"')
    x = x.replace('baudios="host"', 'baudios="115200"')
    shutil.copy(os.path.join(SRC, "placas", "ftdi_ft232rl.svg"),
                os.path.join(cp.d, nombre[:-4] + ".svg"))
    return cp.escribe(nombre, x)


# Un banco sin MCU: lo que hay en VCC, en TX y en DTR, con un LED de
# 100 kohm en cada uno, que mide sin cargar
SIS_FTDI = """<sistema nombre="banco-ftdi">
  <placa id="F" fichero="%s"/>
  <placa id="M">
    <componente tipo="Conector" id="J" filas="1" columnas="3"/>
    <componente tipo="Led" id="VCC" a_vss="si" r="100000"><pin nombre="anodo" nodo="J.1"/></componente>
    <componente tipo="Led" id="TX" a_vss="si" r="100000"><pin nombre="anodo" nodo="J.2"/></componente>
    <componente tipo="Led" id="DTR" a_vss="si" r="100000"><pin nombre="anodo" nodo="J.3"/></componente>
  </placa>
  <hilo a="F/P1.VCC" b="M/J.1"/>
  <hilo a="F/P1.TX" b="M/J.2"/>
  <hilo a="F/P1.DTR" b="M/J.3"/>
</sistema>
"""


def c13_ftdi(sim, cp):
    grupo("C13 El adaptador USB-serie FT232RL, y su jumper de 5V o 3.3V")
    rc, out, err = corre(sim, ["placas/ftdi_ft232rl.xml", "--valida"])
    check(rc == 0 and "placa 'ftdi-ft232rl': SIN MCU, 6 componentes, 7 nodos, 0 avisos" in out
          and "dibujo: ftdi_ft232rl.svg (" in out and "JP1 5V-VCC)" in out and
          "serie U1: RFC 2217 en localhost:3356" in out,
          "placas/ftdi_ft232rl.xml valida sin un aviso -sus entradas RX y CTS llevan el "
          "pull-up a VCCIO-, con su dibujo y el puente que dice el jumper, y el puente UART "
          "en el 3356")

    medidas = {}
    for puente in ("5V VCC", "VCC 3.3V", "no"):
        f = cp.escribe("banco_ftdi.xml", SIS_FTDI % ftdi(cp, puente))
        rc, out, err = corre(sim, [f, "--ms=2"])
        medidas[puente] = [medida(out, "M/%s" % x) for x in ("VCC", "TX", "DTR")] \
            if rc == 0 else None
    check(medidas["5V VCC"] == ["5.00 V, 0.03 mA"] * 3,
          "puente en 5V-VCC: VCC a 5 V, y TX y DTR en reposo tambien, que VCC es el VCCIO "
          "del FT232RL: %s" % medidas["5V VCC"])
    check(medidas["VCC 3.3V"] == ["3.30 V, 0.01 mA"] * 3,
          "en VCC-3.3V, todo a 3,3 V: %s" % medidas["VCC 3.3V"])
    check(medidas["no"] is not None and medidas["no"][0] == "0.00 V, 0.00 mA",
          "y sin puente, VCC al aire: %s" % medidas["no"])

    for puente, dice, que in (("5V 3.3V", "no estan uno al lado del otro",
                               "un puente entre dos pines que no son vecinos"),
                              ("5V GND", "'GND' no es ningun pin del jumper",
                               "un pin que el jumper no tiene"),
                              ("VCC VCC", "un pin no se une consigo mismo", "un pin consigo"),
                              ("5V", "dos pines", "un pin solo")):
        rc, out, err = corre(sim, [ftdi(cp, puente), "--valida"])
        check(rc != 0 and dice in out + err, "%s: error que lo dice" % que)
    f = cp.escribe("sin_puente.xml", '<placa nombre="j"><componente tipo="Jumper" id="J" '
                   'columnas="2"/></placa>')
    rc, out, err = corre(sim, [f, "--valida"])
    check(rc != 0 and "falta puente=" in out + err,
          "un Jumper sin puente= es un error: hay que decir como esta puesto")

    # El dibujo: de las dos posiciones del puente, la que dice puente=
    vistos = []
    for puente in ("5V VCC", "VCC 3.3V", "no"):
        rc, out, placa, il, av = saludo_con_dibujos(sim, [ftdi(cp, puente)])
        svg = il[0][1] if rc == 0 and len(il) == 1 else b""
        vistos.append((b'id="JP1@5V-VCC"' in svg, b'id="JP1@VCC-3.3V"' in svg,
                       b'id="JP1.VCC"' in svg and b'id="U1"' in svg))
    check(vistos == [(True, False, True), (False, True, True), (False, False, True)],
          "la ventana recibe el dibujo con el puente donde esta -5V-VCC, VCC-3.3V o "
          "ninguno- y sin la otra posicion; lo demas, entero: %s" % vistos)


# ---------------------------------------------------------------------------
# C14
# ---------------------------------------------------------------------------
def destino_dibujado(svg):
    """El texto del rotulo VCP#destino de un dibujo, o None"""
    m = re.search(rb'id="VCP#destino"[^>]*>([^<]*)<', svg)
    return m.group(1).decode() if m else None


def c14_vcp(sim, cp):
    grupo("C14 El VCP del ST-LINK de la Nucleo, y la barra con el FT232RL")
    rc, out, err = corre(sim, ["placas/nucleo_f446re.xml", "--valida"])
    check(rc == 0 and "13 componentes, 171 nodos, 0 avisos" in out and
          "serie VCP: RFC 2217 en localhost:3355" in out,
          "la Nucleo lleva el VCP de su ST-LINK: un puente UART en la USART2, por RFC 2217 en "
          "el 3355; D0 y D1 se quedan al aire, que PA3 y PA2 son del VCP")
    rc, out, err = corre(sim, ["placas/nucleo_f446re.xml", "verif/fw/blinky446/blinky446.bin",
                               "50"], seg=30)
    check(rc == 0 and "la simulacion acaba a los 50 ms que se han pedido" in out and
          "simulados 50.000 ms" in out,
          "con el VCP escuchando y los ms dichos, la simulacion acaba a su hora")
    rc, out, err = corre(sim, ["placas/nucleo_f446re.xml", "verif/fw/vcp_demo/vcp_demo.bin",
                               "--ms=30", "--serie", "VCP=memoria"])
    check(rc == 0 and "serie VCP: en memoria (sin red)" in out and
          "[VCP] vcp_demo listo" in out,
          "y con --serie VCP=memoria, lo que manda la USART2 sale por la consola")

    nucleo = os.path.join(SRC, "placas", "nucleo_f446re.xml")
    dos = cp.escribe("dos_vcp.xml", """<sistema nombre="dos">
  <placa id="A" fichero="%s"/>
  <placa id="B" fichero="%s"/>
</sistema>
""" % (nucleo, nucleo))
    rc, out, err = corre(sim, [dos, "--valida"])
    check(rc == 0 and "[serie] B/VCP: el puerto 3355 es tambien el de A/VCP en su fichero; "
          "escucha en el 3356" in out and "serie B/VCP: RFC 2217 en localhost:3356" in out,
          "dos Nucleo en un sistema: el VCP de la segunda se corre al 3356, y se dice")
    rc, out, placa, il, av = saludo_con_dibujos(sim, [dos])
    textos = sorted((x[0].get("placas"), destino_dibujado(x[1])) for x in il)
    check(rc == 0 and textos == [("A", "RFC 2217 en localhost:3355"),
                                 ("B", "RFC 2217 en localhost:3356")],
          "y cada una recibe SU dibujo, con su puerto junto al ST-LINK: %s" % textos)
    rc, out, placa, il, av = saludo_con_dibujos(sim, ["placas/nucleo_f446re.xml", "--serie",
                                                      "VCP=tcp:4321"])
    check(rc == 0 and len(il) == 1 and destino_dibujado(il[0][1]) ==
          "TCP en crudo en localhost:4321" and b'id="VCP"' in il[0][1],
          "el dibujo dice el destino que ha quedado, aunque lo cambie --serie: \"%s\"" %
          (destino_dibujado(il[0][1]) if il else None))

    # El sistema de la barra, con el FT232RL en la USART1
    ej = "placas/nucleo_f446re_barra8ac_azul.xml"
    rc, out, err = corre(sim, [ej, "--valida"])
    check(rc == 0 and "3 placas: N (nucleo-f446re), B (barra8-anodo-comun-azul), "
          "F (ftdi-ft232rl)" in out and "1 MCU(s), 28 componentes, 175 nodos, 0 avisos" in out
          and "serie N/VCP: RFC 2217 en localhost:3355" in out and
          "serie F/U1: RFC 2217 en localhost:3356" in out,
          "%s lleva el FT232RL, y dos puertos serie: el VCP en el 3355 y el adaptador en el "
          "3356" % ej)
    with open(os.path.join(SRC, ej), encoding="utf-8") as fx:
        sis = fx.read()
    for de, a in (("nucleo_f446re.xml", nucleo),
                  ("barra8_anodo_comun_azul.xml",
                   os.path.join(SRC, "placas", "barra8_anodo_comun_azul.xml")),
                  ("ftdi_ft232rl.xml", ftdi(cp))):
        sis = sis.replace('fichero="%s"' % de, 'fichero="%s"' % a)
    rc, out, err = corre(sim, [cp.escribe("barra_ftdi.xml", sis), "--ms=60",
                               "--serie", "N/VCP=memoria"])
    check(rc == 0 and "[N/VCP] barra8_morpho: VCP del ST-LINK (USART2)" in out and
          "[F/U1] barra8_morpho: FT232RL (USART1)" in out and "[F/U1] D1" in out and
          "[F/U1] D2" in out,
          "el firmware saluda por los dos -la USART2 por el VCP, la USART1 por el FT232RL- y "
          "por el adaptador dice que LED se enciende")
    check("[F/U1] eco" in out and "serie F/U1: " in out and "5 hacia el MCU" in out,
          "y lo que teclea el adaptador vuelve por la USART1: el eco")
    rc, out, placa, il, av = saludo_con_dibujos(sim, [ej])
    fs = sorted(x[0].get("fichero") for x in il)
    check(rc == 0 and fs == ["barra8_azul.svg", "ftdi_ft232rl.svg", "nucleo_f446re.svg"],
          "y la ventana recibe los tres dibujos: %s" % fs)


# ---------------------------------------------------------------------------
def c15_giro(sim, cp):
    grupo("C15 El giro del dibujo: la pantalla montada a 90 y a 180 grados")
    tft = os.path.join(SRC, "placas", "tft_128x160.xml")
    sis = cp.escribe("giros.xml", """<sistema nombre="giros">
  <placa id="A" fichero="%s" giro="90"/>
  <placa id="B" fichero="%s" giro="180"/>
  <placa id="C" fichero="%s"/>
</sistema>
""" % (tft, tft, tft))
    rc, out, placa, il, av = saludo_con_dibujos(sim, [sis])
    check(rc == 0 and "dibujo A: tft_128x160.svg (6 kB, girado 90)" in out and
          "dibujo B: tft_128x160.svg (6 kB, girado 180)" in out and
          "dibujo C: tft_128x160.svg (6 kB)" in out,
          "el mismo dibujo en tres placas, girado 90, 180 y sin girar: tres dibujos, y la "
          "consola dice el giro")
    por = {x[0].get("placas"): x[1].decode("utf-8") for x in il}
    a, b, c = por.get("A", ""), por.get("B", ""), por.get("C", "")
    check(len(il) == 3 and 'viewBox="0 0 350 596" width="35mm" height="59.6mm"' in a and
          '<g transform="translate(350 0) rotate(90)">' in a and a.rstrip().endswith("</g>\n</svg>"),
          "a 90 grados: el viewBox y el tamano, de pie -35 x 59,6 mm-, y todo dentro de un "
          "grupo que lo gira un cuarto de vuelta a la derecha")
    check('viewBox="0 0 596 350" width="59.6mm" height="35mm"' in b and
          '<g transform="translate(596 350) rotate(180)">' in b,
          "a 180: el mismo tamano, y media vuelta")
    check(all('id="TFT"' in x and 'id="P1.VCC"' in x and 'id="P1.LED"' in x for x in (a, b, c))
          and "<g transform" not in c,
          "los ids, los de siempre en los tres: la ventana encuentra cada pieza donde ha "
          "quedado; y el de C, tal cual")
    mal = cp.escribe("giro_mal.xml", '<sistema nombre="m"><placa id="A" fichero="%s" '
                     'giro="45"/></sistema>' % tft)
    rc, out, err = corre(sim, [mal, "--valida"])
    check(rc != 0 and 'giro="45" no vale: es 0, 90, 180 o 270' in out + err,
          "giro=\"45\" es un error: un dibujo se gira de cuarto en cuarto de vuelta")
    # En la propia placa, y un dibujo sin viewBox
    cp.escribe("con_vb.svg", SVG % "LD")
    con = cp.escribe("con_vb.xml", MODULO % (' ilustracion="con_vb.svg" giro="270"', ""))
    rc, out, placa, il, av = saludo_con_dibujos(sim, [con])
    svg = il[0][1].decode("utf-8") if il else ""
    check(rc == 0 and "girado 270" in out and 'viewBox="0 0 10 10"' in svg and
          '<g transform="translate(0 10) rotate(270)">' in svg,
          "giro= tambien en la propia placa: 270 grados, tres cuartos de vuelta")
    cp.escribe("sin_vb.svg", '<svg xmlns="http://www.w3.org/2000/svg" width="10mm" '
               'height="10mm"><circle id="LD" cx="5" cy="5" r="2"/></svg>')
    sin = cp.escribe("sin_vb.xml", MODULO % (' ilustracion="sin_vb.svg" giro="90"', ""))
    rc, out, placa, il, av = saludo_con_dibujos(sim, [sin, "--verbose"])
    check(rc == 0 and "no se puede girar (la raiz <svg> no tiene viewBox): se manda como esta"
          in out and il and b"<g transform" not in il[0][1],
          "un dibujo sin viewBox no se puede girar: se dice, y se manda como esta")


# ---------------------------------------------------------------------------
# C16
# ---------------------------------------------------------------------------
MODULO_J = """<placa nombre="modulo"%s>
  <componente tipo="Conector" id="J" filas="1" columnas="2"/>
  <componente tipo="Led" id="LD" a_vss="si"><pin nombre="anodo" nodo="J.1"/></componente>
</placa>
"""
SISTEMA_DISP = """<sistema nombre="disp" lienzo="-20 -10 300 200">
  <!-- Lo que es para la ventana: donde va cada placa, a que escala, y las
       lineas en tramos rectos -->
  <placa id="A" fichero="m.xml" x="10" y="-5.5" escala="1.5" giro="90"/>
  <placa id="B" fichero="m.xml"/>
  <placa id="C" nombre="dentro" x="200" y="0" escala="0.5">
    <componente tipo="Conector" id="K" filas="1" columnas="2"/>
  </placa>
  <acopla a="A/J" b="C/K"/>
  <hilo a="A/J.2" b="B/J.1"/>
  <ruta linea="hilo A/J.2 B/J.1" eje="v" codos="40 12.5"/>
  <ruta linea="acople A/J C/K" codos="100"/>
</sistema>
"""


def c16_disposicion(sim, cp):
    grupo("C16 La disposicion de la ventana en el XML: posicion, escala, lienzo y rutas")
    cp.escribe("m.xml", MODULO_J % "")
    sis = cp.escribe("disp.xml", SISTEMA_DISP)
    rc, out, placa, il, av = saludo_con_dibujos(sim, [sis])
    t = placa.decode("utf-8") if placa else ""
    check(rc == 0 and "SIN MCU, 5 componentes, 3 nodos, 0 avisos" in out and
          "ventana: lienzo 300 x 200 mm; A en (10, -5.5) mm al 150 %; C en (200, 0) mm al "
          "50 %; 2 linea(s) en tramos rectos" in out,
          "un sistema con su disposicion se monta igual, sin avisos, y la consola dice lo "
          "que ha leido para la ventana")
    check('<sistema nombre="disp" lienzo="-20 -10 300 200">' in t and
          '<placa id="A" nombre="modulo" fichero="m.xml" giro="90" x="10" y="-5.5" '
          'escala="1.5" piezas="2">' in t and
          '<placa id="B" nombre="modulo" fichero="m.xml" piezas="2">' in t and
          '<placa id="C" nombre="dentro" x="200" y="0" escala="0.5" piezas="1">' in t,
          "T_PLACA lo cuenta: el lienzo en el <sistema>, y en cada <placa id> su sitio y su "
          "escala -nada en la que no los dice-, tambien en una placa escrita dentro")
    check('<ruta linea="hilo A/J.2 B/J.1" eje="v" codos="40 12.5"/>' in t and
          '<ruta linea="acople A/J C/K" eje="h" codos="100"/>' in t and
          t.index("<ruta") > t.index("<hilo"),
          "y las rutas, detras de los acoples y los hilos, con el eje -h si no se dice- y "
          "los codos en mm")
    # Una placa suelta: su escala y su lienzo, en la raiz
    suelta = cp.escribe("suelta.xml", MODULO_J % ' escala="2" lienzo="0 0 50 40"')
    rc, out, placa, il, av = saludo_con_dibujos(sim, [suelta])
    t = placa.decode("utf-8") if placa else ""
    check(rc == 0 and '<placa nombre="modulo" escala="2" lienzo="0 0 50 40">' in t and
          "ventana: lienzo 50 x 40 mm; la placa al 200 %" in out,
          "una placa suelta lleva en su raiz la escala y el lienzo, y T_PLACA los cuenta")
    # Lo que no vale
    malos = [
        (MODULO_J % ' x="3" y="4"', None,
         "x= e y= son la posicion de la placa en la ventana, y solo se dicen en su <placa id> "
         "de un sistema"),
        (None, '<placa id="A" fichero="m.xml" x="3"/>',
         "x= e y= van juntos"),
        (None, '<placa id="A" fichero="m.xml" x="3" y="tres"/>',
         'x="3" y="tres": son dos numeros, en mm'),
        (None, '<placa id="A" fichero="m.xml" escala="5"/>',
         'escala="5" no vale: es un numero de 0.25 a 4'),
        (MODULO_J % ' lienzo="0 0 -5 10"', None,
         'lienzo="0 0 -5 10" no vale: son cuatro numeros en mm'),
        (None, '<placa id="A" fichero="m.xml"/><ruta linea="hilo A/J.1 A/J.2" codos="1"/>',
         '<ruta linea="hilo A/J.1 A/J.2">: no hay esa linea. Las que hay: ninguna'),
        (None, '<placa id="A" fichero="m.xml"/><placa id="B" fichero="m.xml"/>'
               '<hilo a="A/J.2" b="B/J.1"/><ruta linea="hilo A/J.2 B/J.1" eje="d"/>',
         'eje="d" no vale: h o v'),
        (None, '<placa id="A" fichero="m.xml"/><placa id="B" fichero="m.xml"/>'
               '<hilo a="A/J.2" b="B/J.1"/><ruta linea="hilo A/J.2 B/J.1" codos="1 x"/>',
         'codos="1 x": son numeros en mm'),
        (None, '<placa id="A" fichero="m.xml"/><placa id="B" fichero="m.xml"/>'
               '<hilo a="A/J.2" b="B/J.1"/><ruta linea="hilo A/J.2 B/J.1" codos="1"/>'
               '<ruta linea="hilo A/J.2 B/J.1" codos="2"/>',
         '<ruta linea="hilo A/J.2 B/J.1">: repetida'),
    ]
    bien = []
    for k, (modulo, dentro, frase) in enumerate(malos):
        cp.escribe("m.xml", MODULO_J % "" if modulo is None else modulo)
        if dentro is None:
            f = cp.escribe("malo%d.xml" % k, modulo)
        else:
            f = cp.escribe("malo%d.xml" % k, '<sistema nombre="m">%s</sistema>' % dentro)
        rc, out, err = corre(sim, [f, "--valida"])
        bien.append(rc != 0 and frase in out + err)
    cp.escribe("m.xml", MODULO_J % "")
    check(all(bien),
          "y lo que no vale es un error que dice por que: una posicion en una placa suelta, "
          "x sin y, un numero que no lo es, una escala fuera de 0.25 a 4, un lienzo sin "
          "tamano, una ruta de una linea que no hay, un eje que no es h ni v, unos codos "
          "que no son numeros, y una ruta repetida (%s)" % bien)


# ---------------------------------------------------------------------------
# C17
# ---------------------------------------------------------------------------
MODULO_OCULTO = """<placa nombre="modulo">
  <nodo id="a"/>
  <componente tipo="Led" id="LD" a_vss="si"><pin nombre="anodo" nodo="a"/></componente>
  <componente tipo="Fuente" id="F" v="3.3"%s><pin nombre="pin" nodo="a"/></componente>
</placa>
"""


def c17_visible(sim, cp):
    grupo("C17 visible=\"no\": una pieza que no interesa ver en la ventana")
    f = cp.escribe("oculto.xml", MODULO_OCULTO % ' visible="no"')
    rc, out, placa, il, av = saludo_con_dibujos(sim, [f])
    t = placa.decode("utf-8") if placa else ""
    check(rc == 0 and '<componente tipo="Fuente" id="F" v="3.3" visible="no">' in t and
          '<componente tipo="Led" id="LD" a_vss="si">' in t and "0 avisos" in out,
          "T_PLACA lo lleva en la pieza que lo dice, y solo en ella; la placa se monta "
          "igual y sin avisos")
    rc2, out2, err2 = corre(sim, [cp.escribe("visible_si.xml", MODULO_OCULTO % ' visible="si"'),
                                  "--valida"])
    rc3, out3, err3 = corre(sim, [cp.escribe("oculto_sin.xml", MODULO_OCULTO % ""), "--valida"])
    check(rc2 == 0 and rc3 == 0 and out2.replace("visible_si", "x") ==
          out3.replace("oculto_sin", "x"),
          "visible=\"si\" es lo de siempre; y para la simulacion da igual: misma salida")
    sis = cp.escribe("sis_oculto.xml",
                     '<sistema nombre="s"><placa id="A" fichero="oculto.xml"/>'
                     '<placa id="B" fichero="oculto_sin.xml"/></sistema>')
    rc, out, placa, il, av = saludo_con_dibujos(sim, [sis])
    t = placa.decode("utf-8") if placa else ""
    check(rc == 0 and 'id="A/F" v="3.3" visible="no">' in t and
          'id="B/F" v="3.3">' in t,
          "en un sistema, va con la pieza de la placa que lo dice")
    rc, out, err = corre(sim, [cp.escribe("visible_mal.xml", MODULO_OCULTO % ' visible="tal"'),
                               "--valida"])
    check(rc != 0 and "F: visible debe ser si o no" in out + err,
          "visible=\"tal\" es un error, como conectada: solo si o no")


# ---------------------------------------------------------------------------
# C18
# ---------------------------------------------------------------------------
MODULO_ACODADO = """<placa nombre="modulo">
  <componente tipo="Conector" id="J" filas="2" columnas="1"%s/>
  <componente tipo="Led" id="LD" a_vss="si"><pin nombre="anodo" nodo="J.1"/></componente>
</placa>
"""


def c18_acodado(sim, cp):
    grupo("C18 Un conector acodado: los pines salen de lado (acodado=\"si\")")
    cp.escribe("acodado.xml", MODULO_ACODADO % ' acodado="si"')
    cp.escribe("derecho.xml", MODULO_ACODADO % "")
    sis = cp.escribe("sis_acodado.xml",
                     '<sistema nombre="s"><placa id="A" fichero="acodado.xml"/>'
                     '<placa id="B" fichero="derecho.xml"/>'
                     '<hilo a="A/J.2" b="B/J.2"/></sistema>')
    rc, out, placa, il, av = saludo_con_dibujos(sim, [sis])
    t = placa.decode("utf-8") if placa else ""
    check(rc == 0 and '<conector ref="A/J" filas="2" columnas="1" numeracion="zigzag" '
          'acodado="si"' in t and
          '<conector ref="B/J" filas="2" columnas="1" numeracion="zigzag"/>' in t,
          "T_PLACA dice que el conector de A es acodado, y del de B, derecho, no dice "
          "nada: es lo de siempre")
    rc, out, err = corre(sim, [cp.escribe("acodado_mal.xml", MODULO_ACODADO % ' acodado="tal"'),
                               "--valida"])
    check(rc != 0 and 'acodado="tal" no vale: si o no' in out + err,
          "acodado=\"tal\" es un error del conector: si o no")
    rc, out, err = corre(sim, ["placas/nucleo_f446re_servo.xml", "--valida"])
    check(rc == 0 and "0 avisos" in out,
          "el sistema del servo, con los conectores acodados de sus tres modulos, se "
          "monta igual")


# ---------------------------------------------------------------------------
# C19
# ---------------------------------------------------------------------------
PLACAS_TI = ("msp_exp432p401r", "msp_exp432e401y", "boostxl_edumkii")


def piezas_sin_dibujo(nombre, carpeta="placas", svg=None):
    """Las piezas visibles y los pines de conector del XML que el SVG no tiene.
    Con expresiones regulares y no con ElementTree: los comentarios de las
    placas llevan `--valida`, que un analizador estricto rechaza"""
    with open(os.path.join(SRC, carpeta, svg or nombre + ".svg"), encoding="utf-8") as f:
        ids = set(re.findall(r'id="([^"]+)"', f.read()))
    with open(os.path.join(SRC, carpeta, nombre + ".xml"), encoding="utf-8") as f:
        x = re.sub(r"<!--.*?-->", "", f.read(), flags=re.S)
    falta = []
    for tipo, id_, attrs in re.findall(r'<componente\s+tipo="(\w+)"\s+id="([^"]+)"([^>]*)>', x):
        if 'visible="no"' in attrs:
            continue
        if id_ not in ids:
            falta.append(id_)
        if tipo in ("Conector", "Jumper"):
            fi = re.search(r'filas="(\d+)"', attrs)
            n = (int(fi.group(1)) if fi else 1) * int(re.search(r'columnas="(\d+)"', attrs).group(1))
            m = re.search(r'nombres="([^"]+)"', attrs)
            nombres = m.group(1).split() if m else [str(k) for k in range(1, n + 1)]
            falta += ["%s.%s" % (id_, q) for q in nombres if "%s.%s" % (id_, q) not in ids]
    return falta


SIS_JUMPER = """<sistema nombre="j">
  <placa id="A" nombre="a">
    <componente tipo="Jumper" id="JP4" filas="2" columnas="2" puente="%s"/>
    <componente tipo="Conector" id="C" filas="1" columnas="1"/>
  </placa>
  %s
</sistema>
"""


def c19_ti(sim, cp):
    grupo("C19 Las placas de TI con su dibujo, los jumpers de varios puentes y <jumper ref>")
    esperado = {
        "msp_exp432p401r": ("placa 'msp-exp432p401r': 1 MCU(s), 23 componentes", "J101 1-2+3-4+5-6+7-8+9-10+"
                            "11-12+13-14+15-16+17-18+19-20, JP10 1-2, JP11 1-2, JP8 1-2, JP9 1-2)"),
        "msp_exp432e401y": ("placa 'msp-exp432e401y': 1 MCU(s), 32 componentes", "JP1 5-6, JP4 1-2+3-4, "
                            "JP5 1-2+3-4, JP6 1-2, JP7 1-2)"),
        "boostxl_edumkii": ("placa 'boostxl-edumkii': SIN MCU, 34 componentes", "J5 RGB-PWM)"),
    }
    for n in PLACAS_TI:
        rc, out, err = corre(sim, ["placas/%s.xml" % n, "--valida"])
        cab, dib = esperado[n]
        check(rc == 0 and cab in out and "0 avisos" in out and ("dibujo: %s.svg (" % n) in out and dib in out,
              "placas/%s.xml valida sin un aviso, con su dibujo y sus puentes" % n)
        f = piezas_sin_dibujo(n)
        check(not f, "%s.svg: cada pieza visible y cada pin de conector, con su id (faltan: %s)" % (n, f))

    # La STM32F3DISCOVERY (doc/analisis_stm32f303.md, S1): su dibujo, de
    # placas/dibuja_st.py, con JP3 puesto
    rc, out, err = corre(sim, ["placas/stm32f3discovery.xml", "--valida"])
    check(rc == 0 and "placa 'stm32f3discovery': 1 MCU(s), 26 componentes" in out and
          "0 avisos" in out and "dibujo: stm32f3discovery.svg (" in out and "JP3 1-2, " in out,
          "placas/stm32f3discovery.xml valida sin un aviso, con su dibujo y JP3 puesto")
    f = piezas_sin_dibujo("stm32f3discovery")
    check(not f, "stm32f3discovery.svg: cada pieza visible y cada pin de EXP1/EXP2, con su id (faltan: %s)" % f)
    # Y sus dos revisiones (S4): la E, la del fichero, con el I3G4250D y el
    # LSM303AGR; la D, por el <placa revision="D"> de un sistema
    check("revision: E" in out and "U3 LSM303AGR, U5 I3G4250D)" in out,
          "la revision E: el dibujo rotula U5 I3G4250D y U3 LSM303AGR")
    rc, out, err = corre(sim, ["placas/stm32f3discovery_d.xml", "--valida"])
    check(rc == 0 and "revision de D: D" in out and "U3 LSM303DLHC, U5 L3GD20)" in out and
          "0 avisos" in out,
          "placas/stm32f3discovery_d.xml: la revision D, con el L3GD20 y el LSM303DLHC")
    # S8: la aguja del rumbo, en la tabla de enlaces con observable=, que
    # llega en T_PLACA; y observable= sin giro ni angulo no vale
    rc, out, placa, il, av = saludo_con_dibujos(sim, ["placas/stm32f3discovery.xml"])
    r = ET.fromstring(placa) if placa else None
    en = [e.attrib for e in r.iter("enlace")] if r is not None else []
    check(rc == 0 and {"pieza": "MOV", "elemento": "MOV", "efecto": "angulo",
                       "observable": "rumbo"} in en and il and b'id="MOV"' in il[0][1],
          "la Discovery: MOV es la aguja del dibujo, con efecto=angulo y observable=rumbo en T_PLACA")
    f = cp.escribe("obs.xml", MODULO % ('', '<ilustracion><enlace pieza="LD" elemento="LD" '
                                         'efecto="brillo" observable="corriente"/></ilustracion>'))
    rc, out, err = corre(sim, [f, "--valida"])
    check(rc != 0 and "observable= solo vale con efecto=\"giro\", \"angulo\", \"display\", "
          "\"desplaza\" o \"pantalla\"" in out + err,
          "observable= con un efecto que no gira no se acepta, y se dice")
    # S7: la Discovery en el cargador, con el FT232RL en la USART1
    rc, out, err = corre(sim, ["placas/stm32f3discovery_boot0.xml", "--valida"])
    check(rc == 0 and "en total: 1 MCU(s), 32 componentes" in out and "0 avisos" in out and
          "JP1 VCC-3.3V" in out,
          "placas/stm32f3discovery_boot0.xml: la Discovery con BOOT0 a VDD y el FT232RL a 3,3 V")

    # Los dos sistemas: el J5 de la EDUMKII como sale de fabrica, y cambiado
    rc, out, err = corre(sim, ["placas/msp_exp432p401r_edumkii.xml", "--valida"])
    check(rc == 0 and "dibujo E: boostxl_edumkii.svg (" in out and "J5 RGB-PWM)" in out and
          "ventana: L en (0, 0) mm; E en (112, 42) mm" in out and "0 avisos" in out,
          "placas/msp_exp432p401r_edumkii.xml: las dos placas con su dibujo, donde van, y el J5 de fabrica")
    rc, out, err = corre(sim, ["placas/msp_exp432e401y_edumkii.xml", "--valida"])
    check(rc == 0 and "J5 PWM-LCD)" in out and "0 avisos" in out,
          "placas/msp_exp432e401y_edumkii.xml: el <jumper> del sistema pasa el J5 a la luz de la pantalla")
    rc, out, placa, il, av = saludo_con_dibujos(sim, ["placas/msp_exp432e401y_edumkii.xml"])
    edu = [d for (pl, d) in [(x[0].get("placas"), x[1]) for x in il] if pl and "E" in pl.split()]
    check(len(edu) == 1 and b'id="J5@PWM-LCD"' in edu[0] and b'id="J5@RGB-PWM"' not in edu[0],
          "y la ventana recibe el dibujo de la EDUMKII con el puente en PWM-LCD, sin el de fabrica")

    # Un Jumper con varios puentes: la posicion de CAN de JP4, y sus errores
    rc, out, err = corre(sim, [cp.escribe("j1.xml", SIS_JUMPER % ("1 2, 3 4", "")), "--valida"])
    check(rc == 0 and "3 nodos" in out,
          "un 2x2 con dos puentes son dos nodos, uno por puente (y el del conector, tres)")
    rc, out, err = corre(sim, [cp.escribe("j2.xml", SIS_JUMPER % ("1 2, 3 4", '<jumper ref="A/JP4" puente="1 3, 2 4"/>')), "--valida"])
    check(rc == 0 and "3 nodos" in out, "<jumper ref> lo pone en horizontal, otros dos puentes")
    for puente, extra, dice, que in (
            ("1 2, 2 4", "", "el pin 2 esta en dos puentes", "un pin en dos puentes"),
            ("1 2, 3", "", "varios separados por comas", "un puente de un pin solo"),
            ("1 4", "", "no estan uno al lado del otro", "dos pines en diagonal"),
            ("1 2", '<jumper ref="A/JP9" puente="1 2"/>', "no tiene ningun Jumper que se llame JP9",
             "<jumper> de una pieza que no esta"),
            ("1 2", '<jumper ref="A/C" puente="1 2"/>', "no tiene ningun Jumper que se llame C",
             "<jumper> de un conector, que no es un jumper"),
            ("1 2", '<jumper ref="B/JP4" puente="1 2"/>', "no hay ninguna placa 'B'", "<jumper> de otra placa"),
            ("1 2", '<jumper ref="A/JP4"/>', "<jumper> necesita ref=", "<jumper> sin puente"),
            ("1 2", '<jumper ref="A/JP4" puente="1 2" color="rojo"/>', "atributo desconocido: color",
             "<jumper> con un atributo de mas")):
        rc, out, err = corre(sim, [cp.escribe("je.xml", SIS_JUMPER % (puente, extra)), "--valida"])
        check(rc != 0 and dice in out + err, "%s: error que lo dice" % que)


def catalogo_de(sim, args):
    """(T_PLACA, T_CATALOGO) de un --valida con ventana"""
    v = Ventana()
    p = arranca(sim, args + ["--valida"], v.puerto)
    try:
        if not v.acepta():
            return None, None
        _, placa, cat, _ = saludo_hasta_listo(v, valida=True, version=2)
        resto_del_saludo(v)
        termina(p)
        return placa, cat
    finally:
        if p.poll() is None:
            p.kill()
        v.cierra()


def c20_rgb(sim, cp):
    grupo("C20 El LED RGB: una pieza, tres canales de color")
    COLORES = [("rojo", "#ff0000"), ("verde", "#00ff00"), ("azul", "#0000ff"),
               ("corriente_r", "#ff0000"), ("corriente_g", "#00ff00"), ("corriente_b", "#0000ff")]
    for fichero, id_, nodos in (
            ("placas/msp_exp432p401r.xml", "LED2", {"r": "P2.0", "g": "P2.1", "b": "P2.2"}),
            ("placas/msp_exp432p401r_edumkii.xml", "E/D1", None)):
        placa, cat = catalogo_de(sim, [fichero])
        if not check(placa is not None and cat is not None, "%s: saludo" % fichero):
            continue
        comps = {c.get("id"): c for c in ET.fromstring(placa).findall("componente")}
        c = comps.get(id_)
        pines = {x.get("nombre"): x.get("nodo") for x in c.findall("pin")} if c is not None else {}
        check(c is not None and c.get("tipo") == "RGBLed" and sorted(pines) == ["b", "g", "r"] and
              (nodos is None or pines == nodos),
              "%s: %s es un RGBLed con sus patillas r, g y b %s" % (fichero, id_, pines))
        pz = [x for x in ET.fromstring(cat).iter("pieza") if x.get("id") == id_]
        obs = [(o.get("nombre"), o.get("color")) for o in pz[0].findall("observable")] if pz else []
        check(obs == [("encendido", None)] + COLORES,
              "y el catalogo: encendido, sin color, el primero; y sus seis canales con color= %s" % obs)
        sueltos = [k for k in comps if re.search(r"LED2_|LED_[RGB]$", k)]
        check(not sueltos, "y ya no hay tres Led sueltos (%s)" % sueltos)


# ---------------------------------------------------------------------------
# C21
# ---------------------------------------------------------------------------
PLACAS_MOTORES = ("l298n", "motor_tt_encoder", "fuente_laboratorio")


def c21_motores(sim, cp):
    grupo("C21 El L298N, el motor con su encoder y la fuente, con su dibujo")
    esperado = {
        "l298n": ("placa 'l298n': SIN MCU, 10 componentes", "JA 5V-ENA, JB ENB-5V, JP5 REG-5V)"),
        "motor_tt_encoder": ("placa 'motor-tt-encoder': SIN MCU, 3 componentes", "(8 kB)"),
        "fuente_laboratorio": ("placa 'fuente-laboratorio': SIN MCU, 2 componentes", "kB)"),
    }
    for n in PLACAS_MOTORES:
        rc, out, err = corre(sim, ["placas/%s.xml" % n, "--valida"])
        cab, dib = esperado[n]
        check(rc == 0 and cab in out and "0 avisos" in out and ("dibujo: %s.svg (" % n) in out and
              dib in out, "placas/%s.xml valida sin un aviso, con su dibujo" % n)
        f = piezas_sin_dibujo(n)
        check(not f, "%s.svg: cada pieza visible y cada pin de conector, con su id (faltan: %s)"
              % (n, f))
    with open(os.path.join(SRC, "placas", "l298n.svg"), encoding="utf-8") as fh:
        svg = fh.read()
    check(all(('id="%s"' % x) in svg for x in ("JA@5V-ENA", "JB@ENB-5V", "JP5@REG-5V")),
          "los tres puentes del L298N son variantes del dibujo")
    with open(os.path.join(SRC, "placas", "motor_tt_encoder.svg"), encoding="utf-8") as fh:
        svg = fh.read()
    check('<g id="MOTOR">' in svg and svg.count('transform="rotate(') >= 24,
          "el disco del motor, con sus 24 ventanas, es el elemento MOTOR: el que gira")
    rc, out, placa, il, av = saludo_con_dibujos(
        sim, ["placas/nucleo_f446re_encoder_lcd_servo_2xmcc.xml"])
    l298 = [d for (pl, d) in [(x[0].get("placas"), x[1]) for x in il] if pl and "L" in pl.split()]
    check(rc == 0 and len(l298) == 1 and b'id="JA@5V-ENA"' not in l298[0] and
          b'id="JB@ENB-5V"' not in l298[0] and b'id="JP5@REG-5V"' not in l298[0],
          "en el sistema de los motores, la ventana recibe el L298N sin los puentes de ENA y "
          "ENB -llevan el PWM- ni el 5V-EN -la logica va al +5V de la Nucleo-")
    rc, out, err = corre(sim, ["placas/fuente_laboratorio.xml", "--valida"])
    rc2, out2, placa, il, av = saludo_con_dibujos(sim, ["placas/fuente_laboratorio.xml"])
    r = ET.fromstring(placa) if placa else None
    en = [e.attrib for e in r.iter("enlace")] if r is not None else []
    check(rc == 0 and {"pieza": "PSU", "elemento": "PSU", "efecto": "display",
                       "observable": "tension corriente"} in en,
          "la fuente: su display, con efecto=display y la tension y la corriente, una por "
          "fila, en T_PLACA")
    for enl, dice in (('efecto="angulo" observable="tension corriente"', "observable= es uno solo"),
                      ('efecto="pantallita"', "angulo, display, desplaza o ninguno")):
        f = cp.escribe("disp.xml", MODULO % ('', '<ilustracion><enlace pieza="LD" elemento="LD" '
                                              '%s/></ilustracion>' % enl))
        rc, out, err = corre(sim, [f, "--valida"])
        check(rc != 0 and dice in out + err,
              "%s no se acepta, y se dice" % enl)


PLACAS_ESP = ("esp32c3_devkitm1", "esp32c3_supermini", "esp32c3_y_f407", "esp32c6_devkitc1")


def c22_esp(sim, cp):
    grupo("C22 Las placas de Espressif con su dibujo (E13)")
    esperado = {
        "esp32c3_devkitm1": "placa 'esp32c3-devkitm-1': 1 MCU(s), 8 componentes",
        "esp32c3_supermini": "placa 'esp32c3-supermini': 1 MCU(s), 7 componentes",
        "esp32c3_y_f407": "placa 'esp32c3-y-f407': 2 MCU(s), 4 componentes",
        "esp32c6_devkitc1": "placa 'esp32c6-devkitc-1': 1 MCU(s), 9 componentes",
    }
    for n in PLACAS_ESP:
        rc, out, err = corre(sim, ["placas/%s.xml" % n, "--valida"])
        check(rc == 0 and esperado[n] in out and "0 avisos" in out and ("dibujo: %s.svg (" % n) in out,
              "placas/%s.xml valida sin un aviso, con su dibujo" % n)
        f = piezas_sin_dibujo(n)
        check(not f, "%s.svg: cada pieza visible y cada pin de conector, con su id (faltan: %s)" % (n, f))
    # La ventana recibe el dibujo de la C6 y sus tiras con los nombres del
    # chip: GPIOn, no Pxn
    rc, out, placa, il, av = saludo_con_dibujos(sim, ["placas/esp32c6_devkitc1.xml"])
    r = ET.fromstring(placa) if placa else None
    nodos = []
    if r is not None:
        for pz in r.iter("componente"):
            if pz.get("id") in ("J1", "J3"):
                nodos += [pt.get("nodo", "") for pt in pz.iter("pin")]
    check(rc == 0 and il and b'id="LED"' in il[0][1] and b'id="J3.11"' in il[0][1],
          "la DevKitC-1: T_ILUSTRACION lleva su dibujo, con el LED y la J3.11 (GPIO9, BOOT)")
    gpio = [x for x in nodos if re.search(r"GPIO\d+$", x)]
    pxn = [x for x in nodos if re.search(r"(^|[./])P[A-K]\d+$", x)]
    check(len(gpio) >= 20 and not pxn and any(x.endswith("GPIO8") for x in gpio),
          "en T_PLACA, los pines de J1 y J3 van a nodos GPIOn (%d), ninguno de la forma Pxn" % len(gpio))


def c23_msp430(sim, cp):
    grupo("C23 Las LaunchPad de MSP430 con su dibujo (G2ET y F5529LP) y el sistema de SLAA754")
    rc, out, err = corre(sim, ["placas/msp_exp430g2et.xml", "--valida"])
    check(rc == 0 and "placa 'msp-exp430g2et': 1 MCU(s), 15 componentes" in out and "0 avisos" in out and
          "dibujo: msp_exp430g2et.svg (" in out and "J8 1-2+3-4+5-6)" in out,
          "placas/msp_exp430g2et.xml valida sin un aviso, con su dibujo y sus puentes")
    f = piezas_sin_dibujo("msp_exp430g2et")
    check(not f, "msp_exp430g2et.svg: cada pieza visible y cada pin de conector, con su id (faltan: %s)" % f)
    rc, out, err = corre(sim, ["placas/msp_exp430f5529lp.xml", "--valida"])
    check(rc == 0 and "placa 'msp-exp430f5529lp': 1 MCU(s), 13 componentes" in out and "0 avisos" in out and
          "dibujo: msp_exp430f5529lp.svg (" in out,
          "placas/msp_exp430f5529lp.xml valida sin un aviso, con su dibujo (M4)")
    f = piezas_sin_dibujo("msp_exp430f5529lp")
    check(not f, "msp_exp430f5529lp.svg: cada pieza visible y cada pin de conector, con su id (faltan: %s)" % f)
    rc, out, err = corre(sim, ["placas/msp432_programa_g2553.xml", "--valida"])
    check(rc == 0 and "en total: 2 MCU(s), 40 componentes" in out and "0 avisos" in out,
          "placas/msp432_programa_g2553.xml (la P401R programa a la G2ET por SBW) valida")


# ---------------------------------------------------------------------------
# C24
# ---------------------------------------------------------------------------
def c24_logica(sim, cp):
    grupo("C24 Los chips de la serie 7400: una placa por chip, con el dibujo de su funcion (L2, L4 a L6)")
    carpeta = os.path.join(SRC, "placas", "logica")
    rc = subprocess.run([sys.executable, os.path.join(SRC, "biblioteca", "herramientas", "dibuja_logica.py"),
                         "--comprueba"], capture_output=True, text=True)
    check(rc.returncode == 0, "placas/logica esta al dia con funciones.xml (dibuja_logica.py --comprueba) %s"
          % (rc.stdout + rc.stderr).strip())
    fun = ET.parse(os.path.join(SRC, "biblioteca", "fuentes", "ti", "logica", "funciones.xml")).getroot()
    senales = {}
    for f in fun.findall("funcion"):
        n = []
        for g in f.findall("puerta"):
            n += [x.split(":")[0] for x in g.get("entradas").split()] + [g.get("salida").split(":")[0]]
            if g.get("oe"):
                n.append(g.get("oe").split(":")[0])
        # Las del nivel B (L4): sus entradas y sus salidas
        n += [e.get("nombre") for e in f.findall("entrada")] + [e.get("nombre") for e in f.findall("salida")]
        senales[f.get("ref")] = n
    placas = sorted(x[:-4] for x in os.listdir(carpeta) if x.endswith(".xml"))
    check(len(placas) == len(senales), "una placa por funcion: %d" % len(placas))
    mal_valida, mal_ids, mal_hilos = [], [], []
    for n in placas:
        rc, out, err = corre(sim, ["placas/logica/%s.xml" % n, "--valida"])
        if not (rc == 0 and ("placa '%s': SIN MCU, 2 componentes" % n) in out and "0 avisos" in out
                and ("dibujo: %s.svg (" % n) in out):
            mal_valida.append(n)
        f = piezas_sin_dibujo(n, os.path.join("placas", "logica"))
        if f:
            mal_ids.append("%s: %s" % (n, f))
        with open(os.path.join(carpeta, n + ".svg"), encoding="utf-8") as fh:
            ids = set(re.findall(r'id="([^"]+)"', fh.read()))
        # 74hc00, 74ls47 y, la serie 4000B (L6), cd4026b
        ref = re.sub(r"^cd(\d+)b$", r"\1", re.sub(r"^74[a-z]+", "", n))
        # (lo que no vale en un id se cambia, como en la ventana: QH' es QHp)
        falta = [s for s in senales.get(ref, ["?"]) if "U1.%s" % s.replace("'", "p") not in ids]
        if falta:
            mal_hilos.append("%s: %s" % (n, falta))
    check(not mal_valida, "cada placa valida sin un aviso, SIN MCU, con su dibujo (fallan: %s)" % mal_valida)
    check(not mal_ids, "cada dibujo tiene U1, J1 y las 14 patillas J1.n (faltan: %s)" % mal_ids)
    check(not mal_hilos, "y el hilo U1.<patilla> de cada patilla con senal, donde la ventana pintara "
          "su nivel (faltan: %s)" % mal_hilos)
    # El banco: el 74HC00 alimentado, con dos pulsadores y un LED
    rc, out, err = corre(sim, ["placas/logica_banco.xml", "--valida"])
    check(rc == 0 and "sistema 'logica-banco': 2 placas: U (74hc00), B (banco)" in out and
          "0 avisos" in out and "dibujo U: 74hc00.svg (" in out,
          "placas/logica_banco.xml: el chip y su banco, sin un aviso, con el dibujo del chip")
    rc, out, err = corre(sim, ["placas/logica_banco.xml", "--ms=20"])
    check(rc == 0 and "LED B/LD1 en B/y: encendido" in out,
          "y simulando: con 1A y 1B a 0, la NAND da 1 y el LED se enciende")
    placa, cat = catalogo_de(sim, ["placas/logica_banco.xml"])
    pz = [x for x in ET.fromstring(cat).iter("pieza") if x.get("id") == "U/U1"] if cat else []
    obs = [(o.get("nombre"), o.get("unidad")) for o in pz[0].findall("observable")] if pz else []
    check(len(obs) == 15 and obs[0] == ("1A", "nivel") and ("1Y", "nivel") in obs and
          [o[0] for o in obs[-3:]] == ["VCC", "fuera_de_rango", "sobretension"],
          "en el catalogo, U/U1 deja ver sus 12 patillas con unidad nivel, VCC y las dos alarmas")
    # L6: la familia de cada placa (familia_placa=) y el display de 7 segmentos
    check(os.path.exists(os.path.join(carpeta, "74ls47.xml")) and
          os.path.exists(os.path.join(carpeta, "cd4026b.xml")) and
          not os.path.exists(os.path.join(carpeta, "74hc47.xml")),
          "L6: el 47 solo en LS (74ls47.xml) y los de la serie 4000B como en sus hojas (cd4026b.xml)")
    rc = subprocess.run([sys.executable, os.path.join(SRC, "placas", "dibuja_display7.py"), "--comprueba"],
                        capture_output=True, text=True)
    check(rc.returncode == 0, "el display de 7 segmentos esta al dia (dibuja_display7.py --comprueba) %s"
          % (rc.stdout + rc.stderr).strip())
    for comun in ("catodo", "anodo"):
        rc, out, err = corre(sim, ["placas/display7_%s_comun_rojo.xml" % comun, "--valida"])
        check(rc == 0 and "SIN MCU, 9 componentes" in out and "0 avisos" in out and
              "dibujo: display7_rojo.svg (" in out,
              "placas/display7_%s_comun_rojo.xml: ocho LED y P1, sin un aviso, con su dibujo" % comun)
    f = piezas_sin_dibujo("display7_catodo_comun_rojo", svg="display7_rojo.svg")
    check(not f, "display7_rojo.svg: cada segmento (A-G, DP) y cada pin de P1, con su id (faltan: %s)" % f)
    rc, out, err = corre(sim, ["placas/logica_contador7.xml", "--valida"])
    check(rc == 0 and "4 placas: C (74hc4518), D (74hc4511), S (display7-catodo-comun-rojo), B (banco)" in out
          and "0 avisos" in out,
          "placas/logica_contador7.xml: el 4518, el 4511 y el display, sin un aviso")
    rc, out, err = corre(sim, ["placas/logica_contador7.xml", "--ms=40"])
    segs = dict(re.findall(r"LED S/([A-G]) entre \S+ y \S+: (encendido|apagado)", out))
    check(rc == 0 and segs == {"A": "encendido", "B": "encendido", "C": "encendido", "D": "encendido",
                               "E": "encendido", "F": "encendido", "G": "apagado"},
          "y simulando: el reset al encender (CR) pone la cuenta a 0, y el display dice 0 (%s)" % segs)


# ---------------------------------------------------------------------------
# C25
# ---------------------------------------------------------------------------
SIS_PRIMER = """<sistema nombre="p">
  <placa id="A" nombre="a">
    <componente tipo="Conector" id="J" filas="2" columnas="20"/>
  </placa>
  <placa id="B" nombre="b">
    <componente tipo="Conector" id="J" filas="2" columnas="10"/>
  </placa>
  %s
</sistema>
"""


def c25_primer_pin(sim, cp):
    grupo("C25 Conectores de distinto tamano (primer_pin) y el zocalo DIP")
    rc, out, err = corre(sim, ["placas/logica_zocalo.xml", "--valida"])
    check(rc == 0 and "3 placas: Z (zocalo-dip20), U (74hc00), B (banco)" in out and
          "[acopla] Z/ZIF con U/J1, desde el pin 1" in out and "0 avisos" in out,
          "placas/logica_zocalo.xml: el 74HC00 (DIP14) en un zocalo de 20, sin un aviso")
    rc, out, err = corre(sim, ["placas/logica_zocalo.xml", "--netlist"])
    check(rc == 0 and re.search(r"\[red\] B/F1\.pin U/J1\.14 U/U1\.14 Z/TIRA\.20 Z/ZIF\.20", out) and
          re.search(r"\[red\] U/J1\.8 U/U1\.8 Z/TIRA\.14 Z/ZIF\.14", out),
          "en U: la 14 del chip (VCC) es la 20 del zocalo, y la 8 del chip, la 14")
    rc, out, err = corre(sim, ["placas/logica_zocalo.xml", "--ms=20"])
    check(rc == 0 and "LED B/LD1 en B/y: encendido" in out,
          "y simulando, el banco cableado al zocalo: la NAND da 1 y el LED luce")
    placa, cat = catalogo_de(sim, ["placas/logica_zocalo.xml"])
    r = ET.fromstring(placa) if placa else None
    ac = r.findall("acopla") if r is not None else []
    zif = [c for c in r.iter("conector") if c.get("ref") == "Z/ZIF"] if r is not None else []
    check(len(ac) == 1 and ac[0].get("primer_pin") == "1" and ac[0].get("a") == "Z/ZIF" and
          ac[0].get("grande") == "Z/ZIF" and
          ac[0].get("ocupados") == "1 2 3 4 5 6 7 14 15 16 17 18 19 20" and
          zif and zif[0].get("numeracion") == "dip",
          "T_PLACA: el <acopla> con primer_pin=\"1\", el grande y los pines suyos que toca, y el conector del zocalo con numeracion=\"dip\"")
    for acopla, debe, que in (
            ('<acopla a="A/J" b="B/J" primer_pin="21"/>', None, "un IDC20 en la segunda mitad de un IDC40"),
            ('<acopla a="A/J" b="B/J"/>', "cabe con primer_pin 1, 3, 5", "sin primer_pin: dice donde cabe"),
            ('<acopla a="A/J" b="B/J" primer_pin="22"/>', "se sale", "con primer_pin=22, se sale"),
            ('<acopla a="A/J" b="B/J" primer_pin=""/>', "primer_pin vacio", "primer_pin vacio"),
            ('<acopla conectores="A/J B/J" primer_pin="1"/>', "no de una pila", "primer_pin en conectores=")):
        f = cp.escribe("primer.xml", SIS_PRIMER % acopla)
        rc, out, err = corre(sim, [f, "--valida"])
        if debe is None:
            check(rc == 0 and "desde el pin 21" in out, "%s: valida" % que)
        else:
            check(rc != 0 and debe in (out + err), "%s: error (%s)" % (que, debe))


# ---------------------------------------------------------------------------
# C26
# ---------------------------------------------------------------------------
SIS_GIRO = """<sistema nombre="g">
  <placa id="A" nombre="a">
    <componente tipo="Conector" id="J1" filas="2" columnas="5"/>
    <componente tipo="Conector" id="J2" columnas="4"/>
  </placa>
  <placa id="B" nombre="b">
    <componente tipo="Conector" id="J1" filas="2" columnas="5"/>
    <componente tipo="Conector" id="J2" columnas="4"/>
  </placa>
  <placa id="C" nombre="c">
    <componente tipo="Conector" id="J1" columnas="4"/>
  </placa>
  %s
</sistema>
"""


def c26_giro(sim, cp):
    grupo("C26 Una placa vista desde abajo: giro=\"180\" en el acople")
    f = cp.escribe("giro.xml", SIS_GIRO % '<acopla a="A/J1" b="B/J1" giro="180"/>\n'
                                        '  <acopla a="A/J2" b="B/J2" giro="180"/>')
    rc, out, err = corre(sim, [f, "--valida"])
    check(rc == 0 and "[acopla] A/J1 con B/J1, girado 180" in out and "[acopla] A/J2 con B/J2, girado 180" in out,
          "dos acoples entre A y B, los dos girados 180: valida, y lo dice")
    rc, out, err = corre(sim, [f, "--netlist"])
    check(rc == 0 and re.search(r"\[red\] A/J1\.1 B/J1\.10\b", out) and re.search(r"\[red\] A/J2\.1 B/J2\.4\b", out),
          "girado: el 1 del 2x5 sobre el 10, y el 1 de la tira de 4 sobre el 4")
    placa, cat = catalogo_de(sim, [f])
    r = ET.fromstring(placa) if placa else None
    ac = r.findall("acopla") if r is not None else []
    check(len(ac) == 2 and all(a.get("giro") == "180" for a in ac), "T_PLACA: los dos <acopla>, con giro=\"180\"")
    for acoples, debe, que in (
            ('<acopla a="A/J1" b="B/J1" giro="180"/>\n  <acopla a="A/J2" b="B/J2"/>',
             "todos los conectores entre dos placas van con el mismo giro",
             "uno girado y otro no entre las mismas placas"),
            ('<acopla a="A/J1" b="B/J1"/>\n  <acopla a="B/J2" b="A/J2" giro="180"/>',
             "entre las mismas placas A y B", "escritos en el otro orden, igual"),
            ('<acopla conectores="A/J2 B/J2 C/J1"/>\n  <acopla a="A/J1" b="B/J1" giro="180"/>',
             "sin girar", "una pila de A, B y C (sin girar) y un acople girado entre A y B"),
            ('<acopla a="A/J1" b="B/J1" giro="90"/>', "giro debe ser 0", "giro=\"90\""),
            ('<acopla conectores="A/J2 B/J2 C/J1" giro="180"/>', "no de una pila", "giro en una pila")):
        g = cp.escribe("giro_mal.xml", SIS_GIRO % acoples)
        rc, out, err = corre(sim, [g, "--valida"])
        check(rc != 0 and debe in (out + err), "%s: error (%s)" % (que, debe))
    g = cp.escribe("giro_ok.xml", SIS_GIRO % '<acopla a="A/J1" b="B/J1" giro="180"/>\n'
                                             '  <acopla a="A/J2" b="C/J1"/>')
    rc, out, err = corre(sim, [g, "--valida"])
    check(rc == 0, "girado entre A y B y sin girar entre A y C: cada par de placas, el suyo")
    g = cp.escribe("giro_dip.xml", '<sistema nombre="gz">\n  <placa id="Z" fichero="%s"/>\n'
                                   '  <placa id="U" fichero="%s"/>\n'
                                   '  <acopla a="Z/ZIF" b="U/J1" primer_pin="14" giro="180"/>\n</sistema>\n'
                   % (os.path.join(SRC, "placas", "zocalo_dip20.xml"), os.path.join(SRC, "placas", "logica", "74hc00.xml")))
    rc, out, err = corre(sim, [g, "--netlist"])
    check(rc == 0 and re.search(r"\[red\] U/J1\.1 U/U1\.1 Z/TIRA\.14 Z/ZIF\.14\b", out) and
          re.search(r"\[red\] U/J1\.8 U/U1\.8 Z/TIRA\.1 Z/ZIF\.1\b", out),
          "un 74HC00 girado 180 en el zocalo de 20, con su 1 en el 14: su 8 cae en el 1 (como en mcu-sim-build)")


SIS_BUSCAR = """<sistema nombre="mi-montaje">
  <placa id="N" fichero="nucleo_f446re"/>
  <placa id="T" fichero="tft_128x160.xml"/>
</sistema>
"""


def c27_buscar(sim, cp):
    grupo("C27 Las carpetas de busqueda: placas y sistemas por su nombre, sin ruta")
    placas = os.path.join(SRC, "placas")
    cat = os.path.join(cp.d, "catalogo")
    otra = os.path.join(cp.d, "otra")
    os.makedirs(cat, exist_ok=True)
    os.makedirs(otra, exist_ok=True)
    mi = os.path.join(cat, "mi_montaje.xml")
    with open(mi, "w", encoding="utf-8") as f:
        f.write(SIS_BUSCAR)
    rc, out, err = corre(sim, [mi, "--valida"])
    check(rc != 0 and 'fichero="nucleo_f446re">: no esta; se ha buscado en ' + cat in err and "--buscar" in err,
          "sin carpetas de busqueda, nucleo_f446re no esta junto al sistema: error, con donde se busco")
    rc, out, err = corre(sim, ["--buscar", placas, mi, "--valida"])
    check(rc == 0 and "sistema 'mi-montaje': 2 placas" in out,
          "--buscar placas: las dos placas por su nombre (una sin .xml)")
    rc, out, err = corre(sim, ["mi_montaje", "--buscar", cat, "--buscar=" + placas, "--valida"])
    check(rc == 0 and "sistema 'mi-montaje'" in out, "el sistema tambien por su nombre, y --buscar=CARPETA")
    env = dict(os.environ, MCU_SIM_BUSCAR=os.pathsep.join([cat, placas]))
    p = subprocess.run([sim, "mi_montaje", "--valida"], stdout=subprocess.PIPE, stderr=subprocess.PIPE,
                       timeout=60, cwd=SRC, env=env)
    check(p.returncode == 0, "o con MCU_SIM_BUSCAR, separadas por '%s'" % os.pathsep)
    # Dos del mismo nombre: vale el de la primera carpeta
    with open(os.path.join(otra, "nucleo_f446re.xml"), "w", encoding="utf-8") as f:
        f.write('<placa nombre="otra"><esto no cierra></placa>\n')
    rc, out, err = corre(sim, ["--buscar", otra, "--buscar", placas, mi, "--valida"])
    check(rc != 0 and os.path.join(otra, "nucleo_f446re.xml") in err,
          "con otra nucleo_f446re.xml en la primera carpeta, vale esa (rota: el error la nombra)")
    rc, out, err = corre(sim, ["--buscar", placas, "--buscar", otra, mi, "--valida"])
    check(rc == 0, "en el otro orden, la de placas/")
    # Junto al sistema, antes que la lista
    with open(os.path.join(cat, "nucleo_f446re.xml"), "w", encoding="utf-8") as f:
        f.write('<placa nombre="junto"><esto no cierra></placa>\n')
    rc, out, err = corre(sim, ["--buscar", placas, mi, "--valida"])
    check(rc != 0 and os.path.join(cat, "nucleo_f446re.xml") in err,
          "la de junto al sistema va antes que las carpetas de busqueda")
    os.remove(os.path.join(cat, "nucleo_f446re.xml"))
    rc, out, err = corre(sim, ["--buscar", cat, "no_hay_tal", "--valida"])
    check(rc != 0 and "no_hay_tal: no esta; se ha buscado en" in err, "una placa que no esta: donde se busco")
    rc, out, err = corre(sim, [mi, "--valida", "--buscar"])
    check(rc != 0 and "--buscar: falta la carpeta" in err, "--buscar sin carpeta: error")


def main():
    a = argparse.ArgumentParser(description="conectores y sistemas de placas")
    exe = "build/mcu-sim.exe" if os.name == "nt" else "build/mcu-sim"
    a.add_argument("--sim", default=exe)
    o = a.parse_args()
    sim = os.path.abspath(o.sim)
    if not os.path.exists(sim):
        print("  [FALLO] no esta %s: make -f Makefile.mcu-sim mcu-sim" % sim)
        return 2
    cp = Carpeta()
    try:
        c1_conector(sim, cp)
        c2_nucleo_y_shield(sim)
        c3_espejo(sim, cp)
        c4_dos_mcus(sim, cp)
        c5_t_placa(sim)
        c6_errores(sim, cp)
        c7_pila(sim, cp)
        c8_dibujable(sim)
        c9_alimentacion(sim, cp)
        c10_dibujos(sim, cp)
        c11_barra(sim, cp)
        c12_nombres_y_morpho(sim, cp)
        c13_ftdi(sim, cp)
        c14_vcp(sim, cp)
        c15_giro(sim, cp)
        c16_disposicion(sim, cp)
        c17_visible(sim, cp)
        c18_acodado(sim, cp)
        c19_ti(sim, cp)
        c20_rgb(sim, cp)
        c21_motores(sim, cp)
        c22_esp(sim, cp)
        c23_msp430(sim, cp)
        c24_logica(sim, cp)
        c25_primer_pin(sim, cp)
        c26_giro(sim, cp)
        c27_buscar(sim, cp)
    finally:
        cp.borra()
    return ventana.resumen("SISTEMA")


if __name__ == "__main__":
    sys.exit(main())
