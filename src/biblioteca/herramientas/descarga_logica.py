#!/usr/bin/env python3
# =============================================================================
# descarga_logica.py — Baja a doc/refs/logica/ los documentos de la fase L0
# de doc/analisis_logica_7400.md: los datasheets de TI de los que salen los
# .datos de fuentes/ti/logica/, las hojas HC de las funciones del nivel A (el
# patillaje de funciones.xml, en funciones/) y la pagina de Electronics Notes
# de la que salio la primera tabla. doc/refs/ no se versiona (.gitignore); el indice esta en
# doc/fuentes.md §5.
#
#   python3 descarga_logica.py [CARPETA] [--solo-L5]  (por omision, ../../../doc/refs/logica)
#
# --solo-L5 baja solo las hojas del nivel C (fase L5).
#
# No sobrescribe lo que ya esta. Si un sitio rechaza la descarga, lo dice y
# sigue con los demas.
# =============================================================================
import os
import sys
import urllib.request

AQUI = os.path.dirname(os.path.abspath(__file__))
ARGS = [a for a in sys.argv[1:] if not a.startswith("--")]
SOLO_L5 = "--solo-L5" in sys.argv
DESTINO = ARGS[0] if ARGS else os.path.normpath(
    os.path.join(AQUI, "..", "..", "..", "doc", "refs", "logica"))

TI = "https://www.ti.com/lit/ds/symlink/%s.pdf"
DOCUMENTOS = [
    ("sn74ls00.pdf", TI % "sn74ls00"),      # SDLS025D
    ("sn74als00a.pdf", TI % "sn74als00a"),  # SDAS187A
    ("sn74hc00.pdf", TI % "sn74hc00"),      # SCLS181H
    ("sn74hct00.pdf", TI % "sn74hct00"),    # SCLS062F
    ("sn74ac00.pdf", TI % "sn74ac00"),      # SCAS524G
    ("sn74act00.pdf", TI % "sn74act00"),    # SCAS523F
    ("sn74ahc00.pdf", TI % "sn74ahc00"),    # SCLS227M
    ("sn74lvc00a.pdf", TI % "sn74lvc00a"),  # SCAS279U
    # Las hojas de las funciones del nivel A (L1): el patillaje de funciones.xml
] + [("funciones/sn74hc%s.pdf" % f, TI % ("sn74hc%s" % f)) for f in (
    "02", "03", "04", "05", "08", "10", "11", "14", "20", "27", "32", "86", "125", "126", "132")] + [
    # Las del nivel B (L4): las de TI y, donde su texto no da el patillaje
    # limpio, la «Pin description» de la de Nexperia
] + [("funciones/sn74hc%s.pdf" % f, TI % ("sn74hc%s" % f)) for f in (
    "42", "85", "138", "139", "151", "153", "157", "244", "245", "541")] + [
    ("funciones/cd74hc280.pdf", TI % "cd74hc280"),
    ("funciones/cd74hc283.pdf", TI % "cd74hc283"),
    ("funciones/sn74ls283.pdf", TI % "sn74ls283"),
] + [("funciones/nexperia_74hc_hct%s.pdf" % f,
      "https://assets.nexperia.com/documents/data-sheet/74HC_HCT%s.pdf" % f) for f in (
    "85", "139", "151", "153", "157", "244", "245", "280", "541")] + [
    ("funciones/nexperia_74hc158.pdf", "https://assets.nexperia.com/documents/data-sheet/74HC158.pdf"),
] + [
] + [
    # Las del nivel C (L5): TI y, para el patillaje, Nexperia
] + [("funciones/sn74hc%s.pdf" % f, TI % ("sn74hc%s" % f)) for f in (
    "74", "112", "164", "165", "174", "273", "373", "374", "573", "574", "595", "161", "163",
    "393")] + [
    ("funciones/cd74hc4017.pdf", TI % "cd74hc4017"),
] + [("funciones/nexperia_74hc_hct%s.pdf" % f,
      "https://assets.nexperia.com/documents/data-sheet/74HC_HCT%s.pdf" % f) for f in (
    "74", "112", "164", "165", "174", "273", "373", "374", "573", "574", "595", "163", "393",
    "4017")] + [
    ("funciones/nexperia_74hc161.pdf", "https://assets.nexperia.com/documents/data-sheet/74HC161.pdf"),
] + [
    ("electronics-notes_7400-families.html",
     "https://www.electronics-notes.com/articles/electronic_components/"
     "logic-ic-families-technologies/7400-series-families-technologies-summary.php"),
]


def main():
    os.makedirs(DESTINO, exist_ok=True)
    mal = 0
    # --solo-L5: las hojas del nivel C, nada mas (para bajarlas a otra carpeta)
    docs = [d for d in DOCUMENTOS if not SOLO_L5 or any(
        x in d[0] for x in ("hc74.", "hct74.", "112", "164", "165", "174", "273", "373", "374", "573",
                            "574", "595", "161", "163", "393", "4017"))]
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
