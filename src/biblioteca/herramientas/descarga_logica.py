#!/usr/bin/env python3
# =============================================================================
# descarga_logica.py — Baja a doc/refs/logica/ los documentos de
# doc/analisis_logica_7400.md: los datasheets de TI del 00 de cada familia,
# de los que salen los .datos de fuentes/ti/logica/ (L0), y la pagina de
# Electronics Notes de la que salio la primera tabla; y las
# hojas de las funciones de los niveles A (L1), B (L4), C (L5) y D (L6), de
# las que sale el patillaje de funciones.xml, en funciones_L1/ ...
# funciones_L6/. doc/refs/ no se versiona
# (.gitignore); el indice esta en doc/fuentes.md §5.
#
#   python3 descarga_logica.py [CARPETA] [--solo-L4] [--solo-L5] [--solo-L6]
#
# Sin CARPETA, lo deja donde va (doc/refs/logica), se lance desde donde se
# lance. En Git Bash, una CARPETA con barras invertidas va entre comillas.
#
# CARPETA, por omision ../../../doc/refs/logica. --solo-L4, --solo-L5 y
# --solo-L6 bajan solo las hojas de esa fase (los niveles B, C y D: los
# displays de 7 segmentos y los contadores BCD); se pueden dar varias.
# Todas son de TI: Nexperia no deja bajar sus hojas fuera de un navegador.
#
# No sobrescribe lo que ya esta. Si un sitio rechaza la descarga, lo dice y
# sigue con los demas.
# =============================================================================
import os
import sys
import urllib.request

AQUI = os.path.dirname(os.path.abspath(__file__))
ARGS = [a for a in sys.argv[1:] if not a.startswith("--")]
# --solo-L4, --solo-L5 (se pueden dar los dos): solo las hojas de esa fase
SOLO = {a[len("--solo-"):] for a in sys.argv[1:] if a.startswith("--solo-")}
DESTINO = os.path.abspath(ARGS[0]) if ARGS else os.path.normpath(
    os.path.join(AQUI, "..", "..", "..", "doc", "refs", "logica"))
# En Git Bash, una ruta de Windows sin comillas pierde las barras invertidas
# (..\doc\refs -> ..docrefs): se para en vez de crear una carpeta rara
if ARGS and "/" not in ARGS[0] and "\\" not in ARGS[0] and ".." in ARGS[0]:
    sys.exit("La carpeta '%s' parece una ruta sin sus barras (en Git Bash, "
             "ponla entre comillas o con /). Sin carpeta, se usa %s"
             % (ARGS[0], os.path.normpath(os.path.join(
                 AQUI, "..", "..", "..", "doc", "refs", "logica"))))

TI = "https://www.ti.com/lit/ds/symlink/%s.pdf"


def _ti(fase, *partes):
    """Las hojas de TI de las funciones de una fase, en funciones_<fase>/.
    Una parte puede ser una tupla de alternativas, que se prueban en orden
    hasta que una baja (la HC si la hay; si no, la LS)."""
    docs = []
    for x in partes:
        alt = x if isinstance(x, tuple) else (x,)
        docs.append((fase, [("funciones_%s/%s.pdf" % (fase, a), TI % a) for a in alt]))
    return docs


def _uno(fase, nombre, url):
    return (fase, [(nombre, url)])


# (fase, [(fichero, direccion), ...alternativas]). Todo de TI: Nexperia
# contesta 403 a lo que no baja un navegador, asi que sus hojas no se piden.
DOCUMENTOS = [
    # Las del 00 de cada familia (L0): la ficha electrica
    _uno("L0", "sn74ls00.pdf", TI % "sn74ls00"),      # SDLS025D
    _uno("L0", "sn74als00a.pdf", TI % "sn74als00a"),  # SDAS187A
    _uno("L0", "sn74hc00.pdf", TI % "sn74hc00"),      # SCLS181H
    _uno("L0", "sn74hct00.pdf", TI % "sn74hct00"),    # SCLS062F
    _uno("L0", "sn74ac00.pdf", TI % "sn74ac00"),      # SCAS524G
    _uno("L0", "sn74act00.pdf", TI % "sn74act00"),    # SCAS523F
    _uno("L0", "sn74ahc00.pdf", TI % "sn74ahc00"),    # SCLS227M
    _uno("L0", "sn74lvc00a.pdf", TI % "sn74lvc00a"),  # SCAS279U
    _uno("L0", "electronics-notes_7400-families.html",
         "https://www.electronics-notes.com/articles/electronic_components/"
         "logic-ic-families-technologies/7400-series-families-technologies-summary.php"),
] + _ti(  # Las funciones del nivel A (L1): el patillaje de funciones.xml
    "L1", *("sn74hc" + f for f in (
        "02", "03", "04", "05", "08", "10", "11", "14", "20", "27", "32", "86", "125", "126",
        "132"))
) + _ti(  # Las del nivel B (L4); el 85 en HC es la CD74HC85
    "L4", *("sn74hc" + f for f in (
        "42", "138", "139", "151", "153", "157", "158", "244", "245", "541")),
    "cd74hc85", "cd74hc280", "cd74hc283", "sn74ls283"
) + _ti(  # Las del nivel C (L5); la del 573 es la SN74HC573A
    "L5", *("sn74hc" + f for f in (
        "74", "112", "164", "165", "174", "273", "373", "374", "573a", "574", "595", "161",
        "163", "393")),
    "cd74hc4017"
) + _ti(  # Las del nivel D (L6, analisis §18): 7 segmentos y contadores BCD
    "L6",
    # Decodificadores de 7 segmentos: el LS47 y el LS48 en una hoja; el
    # LS247 y el LS248, con el 6 y el 9 con cola, en otra
    "sn74ls47", "sn74ls247", "cd74hc4511", "cd4511b", "cd74hc4543", "cd4543b",
    # Contadores BCD y de decadas. El SN74HC160 y el HC162 de TI ya no
    # tienen hoja, y el LS160A y el LS162A no tienen pagina propia: estan en
    # la hoja de los 160 a 163 (SDLS060), que se baja como la del LS161A
    "sn74ls90", "cd74hc390", "sn74ls161a",
    "cd74hc190", "cd74hc192", ("cd74hc4518", "cd4518b"), "cd4510b", "cd4029b",
    # Contador y decodificador en uno (el 4026 y el 4033 comparten hoja)
    "cd4026b",
    # La familia CD4000B, para su ficha electrica como las de L0
    "cd4001b"
)


def main():
    os.makedirs(DESTINO, exist_ok=True)
    mal = 0
    print("en", DESTINO)
    docs = [alt for fase, alt in DOCUMENTOS if not SOLO or fase in SOLO]
    for alternativas in docs:
        hay = [n for n, _ in alternativas
               if os.path.exists(os.path.join(DESTINO, n))
               and os.path.getsize(os.path.join(DESTINO, n)) > 0]
        if hay:
            print("ya esta   ", hay[0])
            continue
        for k, (nombre, url) in enumerate(alternativas):
            ruta = os.path.join(DESTINO, nombre)
            os.makedirs(os.path.dirname(ruta), exist_ok=True)
            otra = " (se prueba la siguiente)" if k + 1 < len(alternativas) else ""
            req = urllib.request.Request(url, headers={"User-Agent": "Mozilla/5.0 (mcu-sim)"})
            try:
                with urllib.request.urlopen(req, timeout=60) as r:
                    datos = r.read()
            except Exception as e:  # noqa: BLE001 - se informa y se sigue
                print("FALLA     ", nombre, "-", e, otra)
                continue
            if nombre.endswith(".pdf") and not datos.startswith(b"%PDF"):
                print("FALLA     ", nombre, "- no es un PDF (¿una pagina de aviso?)", otra)
                continue
            with open(ruta, "wb") as fh:
                fh.write(datos)
            print("bajado    ", nombre, "(%d kB)" % (len(datos) // 1024))
            break
        else:
            mal += 1
    print("en", DESTINO)
    sys.exit(1 if mal else 0)


if __name__ == "__main__":
    main()
