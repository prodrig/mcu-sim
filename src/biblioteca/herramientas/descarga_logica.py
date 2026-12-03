#!/usr/bin/env python3
# =============================================================================
# descarga_logica.py — Baja a doc/refs/logica/ los documentos de
# doc/analisis_logica_7400.md: los datasheets de TI del 00 de cada familia,
# de los que salen los .datos de fuentes/ti/logica/ (L0), y la pagina de
# Electronics Notes de la que salio la primera tabla; y las
# hojas HC de las funciones de los niveles A (L1), B (L4) y C (L5), de las
# que sale el patillaje de funciones.xml, en funciones_L1/, funciones_L4/ y
# funciones_L5/. doc/refs/ no se versiona
# (.gitignore); el indice esta en doc/fuentes.md §5.
#
#   python3 descarga_logica.py [CARPETA] [--solo-L4] [--solo-L5]
#
# CARPETA, por omision ../../../doc/refs/logica. --solo-L4 y --solo-L5 bajan
# solo las hojas de esa fase (los niveles B y C); se pueden dar las dos.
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
DESTINO = ARGS[0] if ARGS else os.path.normpath(
    os.path.join(AQUI, "..", "..", "..", "doc", "refs", "logica"))

TI = "https://www.ti.com/lit/ds/symlink/%s.pdf"


def _ti(fase, *partes):
    """Las hojas de TI de las funciones de una fase, en funciones_<fase>/."""
    return [(fase, "funciones_%s/%s.pdf" % (fase, x), TI % x) for x in partes]


# (fase, fichero, direccion). Todo de TI: Nexperia contesta 403 a lo que no
# baja un navegador, asi que sus hojas no se piden.
DOCUMENTOS = [
    # Las del 00 de cada familia (L0): la ficha electrica
    ("L0", "sn74ls00.pdf", TI % "sn74ls00"),      # SDLS025D
    ("L0", "sn74als00a.pdf", TI % "sn74als00a"),  # SDAS187A
    ("L0", "sn74hc00.pdf", TI % "sn74hc00"),      # SCLS181H
    ("L0", "sn74hct00.pdf", TI % "sn74hct00"),    # SCLS062F
    ("L0", "sn74ac00.pdf", TI % "sn74ac00"),      # SCAS524G
    ("L0", "sn74act00.pdf", TI % "sn74act00"),    # SCAS523F
    ("L0", "sn74ahc00.pdf", TI % "sn74ahc00"),    # SCLS227M
    ("L0", "sn74lvc00a.pdf", TI % "sn74lvc00a"),  # SCAS279U
    ("L0", "electronics-notes_7400-families.html",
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
)


def main():
    os.makedirs(DESTINO, exist_ok=True)
    mal = 0
    docs = [(n, u) for fase, n, u in DOCUMENTOS if not SOLO or fase in SOLO]
    for nombre, url in docs:
        ruta = os.path.join(DESTINO, nombre)
        os.makedirs(os.path.dirname(ruta), exist_ok=True)
        if os.path.exists(ruta) and os.path.getsize(ruta) > 0:
            print("ya esta   ", nombre)
            continue
        req = urllib.request.Request(url, headers={"User-Agent": "Mozilla/5.0 (mcu-sim)"})
        try:
            with urllib.request.urlopen(req, timeout=60) as r:
                datos = r.read()
        except Exception as e:  # noqa: BLE001 - se informa y se sigue
            print("FALLA     ", nombre, "-", e)
            mal += 1
            continue
        if nombre.endswith(".pdf") and not datos.startswith(b"%PDF"):
            print("FALLA     ", nombre, "- no es un PDF (¿una pagina de aviso?)")
            mal += 1
            continue
        with open(ruta, "wb") as fh:
            fh.write(datos)
        print("bajado    ", nombre, "(%d kB)" % (len(datos) // 1024))
    print("en", DESTINO)
    sys.exit(1 if mal else 0)


if __name__ == "__main__":
    main()
