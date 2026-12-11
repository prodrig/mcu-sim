#!/usr/bin/env python3
# =============================================================================
# genera_logica.py — La tabla C++ de la pieza `Logica`: parts/logica_tabla.h
#
# Fase L1 de doc/analisis_logica_7400.md. Junta las dos fichas que viven en
# fuentes/ti/logica/ y las escribe como datos de C++, igual que
# genera_conectores.py escribe parts/perfiles_conector.h:
#
#   *.datos        la parte ELECTRICA de cada familia (L0). Las reglas con las
#                  que se pasa de las filas del datasheet al modelo son las de
#                  deriva_familias.py, que es quien escribe familias.modelo: se
#                  importan de alli, para que no haya dos copias que discrepen;
#   funciones.xml  la parte LOGICA: las puertas de cada funcion y su patillaje
#                  (nivel A), o una ecuacion por salida (nivel B, fase L4),
#                  que aqui se compila a notacion polaca inversa, con los
#                  biestables y los cerrojos del nivel C (fase L5).
#
# Ninguna de las dos se lee en tiempo de ejecucion: el simulador se compila con
# la tabla, y la tabla se versiona, como perfiles_conector.h.
#
#   python3 genera_logica.py [--comprueba]      (desde biblioteca/herramientas/)
#
# --comprueba no escribe: falla si parts/logica_tabla.h no esta al dia.
# =============================================================================
import os
import sys
import glob
import xml.dom.minidom as minidom

AQUI = os.path.dirname(os.path.abspath(__file__))
sys.path.insert(0, AQUI)
import deriva_familias as df  # noqa: E402

DIR = df.DIR
SALIDA = os.path.normpath(os.path.join(AQUI, "..", "..", "parts", "logica_tabla.h"))

TIPOS = {"and": "LogAnd", "nand": "LogNand", "or": "LogOr", "nor": "LogNor",
         "xor": "LogXor", "buf": "LogBuf", "not": "LogNot"}
UNA = {"buf", "not"}


def c(x):
    """Un float de C++."""
    s = ("%.6g" % x)
    if "e" not in s and "." not in s:
        s += ".0"
    return s + "f"


def umbral_cpp(texto):
    """`2`, `0.65*VCC` -> (abs, rel)."""
    t = texto.replace(" ", "")
    if "*VCC" in t:
        return 0.0, float(t.replace("*VCC", ""))
    return float(t), 0.0


def familia(d):
    fam = d["familia"][0]
    ttl = d["tecnologia"][0] == "TTL"
    vmin, vnom, vmax = (float(x) for x in d["vcc"])
    umb = df.umbrales(d)
    fijo = len(umb) == 1 and umb[0][0] == "*"
    filas_u = []
    for vc, vih, vil in umb:
        ha, hr = umbral_cpp(vih)
        la, lr = umbral_cpp(vil)
        filas_u.append((0.0 if vc == "*" else float(vc), ha, hr, la, lr))
    if ttl:
        baja = [(f[1], f[2]) for f in df.salida_ttl(d)[0]]
        _, caida, r_alta, _ = df.salida_ttl(d)
        alta = [(vnom, r_alta)]
    else:
        filas = df.salida_cmos(d)
        baja = [(f[1], f[2]) for f in filas if f[0] == "baja"]
        alta = [(f[1], f[2]) for f in filas if f[0] == "alta"]
        caida = 0.0
    r_ent, _ = df.entrada(d)
    ret = df.retardos(d)
    nota_tpd = "; ".join("%g V: %s" % (r[0], r[3]) for r in ret)
    vi = d["vi"][1]
    vi_max = -1.0 if vi == "VCC" else float(vi)
    return dict(nombre=fam, doc=d["documento"][0], ttl=ttl, vmin=vmin, vnom=vnom, vmax=vmax,
                vi_max=vi_max, fijo=fijo, umb=filas_u, baja=baja, alta=alta, caida=caida,
                r_ent=r_ent or 0.0, ret=ret, nota_tpd=nota_tpd)


def pin(texto):
    n, p = texto.split(":")
    return n, int(p)


# --- Las ecuaciones del nivel B --------------------------------------------
# Los codigos de operacion, por encima de cualquier operando
OPS = {"!": 250, "*": 251, "+": 252, "^": 253}
OP0, OP1 = 254, 255
NOMBRE_OP = {250: "LogOpNo", 251: "LogOpY", 252: "LogOpO", 253: "LogOpXo", 254: "LogOp0", 255: "LogOp1"}


def fichas(texto):
    t, i = [], 0
    while i < len(texto):
        ch = texto[i]
        if ch.isspace():
            i += 1
        elif ch in "!*+^()":
            t.append(ch)
            i += 1
        elif ch.isalnum() or ch == "_":
            j = i
            while j < len(texto) and (texto[j].isalnum() or texto[j] == "_"):
                j += 1
            t.append(texto[i:j])
            i = j
        else:
            raise ValueError("caracter que no vale: %r" % ch)
    return t


def compila(texto, simbolo):
    """La expresion, en polaca inversa: una lista de codigos. `simbolo(nombre)`
    da el operando de un nombre, o lanza ValueError. Precedencia: ! > * > ^ > +"""
    t = fichas(texto)
    pos = [0]

    def mira():
        return t[pos[0]] if pos[0] < len(t) else None

    def toma(x=None):
        v = mira()
        if v is None or (x is not None and v != x):
            raise ValueError("se esperaba %s y hay %s" % (x or "algo", v or "el final"))
        pos[0] += 1
        return v

    def primario():
        v = mira()
        if v == "!":
            toma()
            return primario() + [OPS["!"]]
        if v == "(":
            toma()
            r = o()
            toma(")")
            return r
        v = toma()
        if v in ("0", "1"):
            return [OP1 if v == "1" else OP0]
        if v in OPS or v in "()":
            raise ValueError("se esperaba un nombre y hay %s" % v)
        return [simbolo(v)]

    def binario(sig, op):
        def f():
            r = sig()
            while mira() == op:
                toma()
                r = r + sig() + [OPS[op]]
            return r
        return f
    y = binario(primario, "*")
    xo = binario(y, "^")
    o = binario(xo, "+")
    r = o()
    if mira() is not None:
        raise ValueError("sobra %s" % mira())
    if len(r) > 250:
        raise ValueError("demasiado larga")
    return r


def funciones():
    d = minidom.parse(os.path.join(DIR, "funciones.xml"))
    out, err = [], []
    for f in d.getElementsByTagName("funcion"):
        ref = f.getAttribute("ref")
        n = int(f.getAttribute("patillas"))
        nombres = [""] * (n + 1)
        usado = {}

        def pon(nombre, p, que):
            if not 1 <= p <= n:
                err.append("%s: la patilla %d de %s no existe" % (ref, p, nombre))
                return
            if p in usado:
                err.append("%s: la patilla %d es %s y %s" % (ref, p, usado[p], nombre))
                return
            usado[p] = nombre
            nombres[p] = nombre

        vcc, gnd = int(f.getAttribute("vcc")), int(f.getAttribute("gnd"))
        pon("VCC", vcc, "alimentacion")
        pon("GND", gnd, "masa")
        for p in f.getAttribute("nc").split():
            usado[int(p)] = "NC"
        nivel = f.getAttribute("nivel") or "A"
        puertas, ecuaciones, internas = [], [], []
        especiales, electricas = [], []
        if nivel in ("B", "C"):
            # Las patillas y las internas, con su operando: la patilla, o
            # patillas + 1 + k
            sim, es_salida = {}, {}

            def simbolo(nm):
                if nm not in sim:
                    raise ValueError("%s no es una entrada ni una interna declarada antes" % nm)
                if nm in es_salida and not es_salida[nm]:
                    raise ValueError("%s es una salida: para leerla, bidir=\"si\"" % nm)
                return sim[nm]
            for e in f.getElementsByTagName("entrada"):
                nm, p = e.getAttribute("nombre"), int(e.getAttribute("patilla"))
                pon(nm, p, "")
                sim[nm] = p
            for s_ in f.getElementsByTagName("salida"):
                nm, p = s_.getAttribute("nombre"), int(s_.getAttribute("patilla"))
                pon(nm, p, "")
                if s_.getAttribute("bidir") == "si":
                    sim[nm] = p
                    es_salida[nm] = True
                else:
                    es_salida[nm] = False
            ELEM = ("interna", "biestable", "cerrojo", "salida")
            hijos = [e for e in f.childNodes if e.nodeType == e.ELEMENT_NODE and e.tagName in ELEM]
            # Los biestables y los cerrojos son ESTADO: se pueden nombrar antes
            # de declararse. Su sitio, el de su orden entre las internas
            k = 0
            for e in hijos:
                if e.tagName == "salida":
                    continue
                if e.tagName != "interna":
                    nm = e.getAttribute("nombre")
                    if nm in sim:
                        err.append("%s: %s ya es otra cosa" % (ref, nm))
                    sim[nm] = n + 1 + k
                k += 1
            for e in hijos:
                nm = e.getAttribute("nombre")
                t = e.tagName
                tipo = {"interna": 0, "salida": 0, "cerrojo": 3}.get(t)
                if t == "biestable":
                    fl = e.getAttribute("flanco") or "sube"
                    if fl not in ("sube", "baja"):
                        err.append("%s: %s: flanco es sube o baja" % (ref, nm))
                    tipo = 1 if fl == "sube" else 2
                try:
                    val = compila(e.getAttribute("valor"), simbolo)
                    hab = compila(e.getAttribute("habilita"), simbolo) if e.getAttribute("habilita") and t == "salida" else []
                    rel = compila(e.getAttribute("reloj") if t == "biestable" else e.getAttribute("habilita"),
                                  simbolo) if t in ("biestable", "cerrojo") else []
                    bor = compila(e.getAttribute("borra"), simbolo) if e.getAttribute("borra") else []
                    pon_ = compila(e.getAttribute("pone"), simbolo) if e.getAttribute("pone") else []
                except ValueError as ex:
                    err.append("%s: %s: %s" % (ref, nm, ex))
                    continue
                if t != "salida" and (bor or pon_ or rel) and nivel != "C":
                    err.append("%s: %s: el estado es del nivel C" % (ref, nm))
                obs = e.getAttribute("observable") == "si"
                if t == "salida":
                    # Lo electrico de la salida, de la FUNCION (L6): abierta (solo
                    # tira a masa) y con pull-up por dentro, en ohmios
                    ab = e.getAttribute("abierta")
                    pu = e.getAttribute("pullup")
                    if ab not in ("", "si", "no"):
                        err.append("%s: %s: abierta es si o no" % (ref, nm))
                    if ab == "si" or pu:
                        try:
                            pr = float(pu) if pu else 0.0
                        except ValueError:
                            pr = -1.0
                        if pr < 0 or (pu and pr <= 0):
                            err.append("%s: %s: pullup son ohmios, mas que 0" % (ref, nm))
                        especiales.append((int(e.getAttribute("patilla")), ab == "si", max(pr, 0.0)))
                    ecuaciones.append(dict(dest=int(e.getAttribute("patilla")), val=val, hab=hab,
                                           bidir=e.getAttribute("bidir") == "si", tipo=0, rel=[], bor=[],
                                           pon=[], obs=False))
                    continue
                if t == "interna":
                    if nm in sim:
                        err.append("%s: la interna %s ya es otra cosa" % (ref, nm))
                    sim[nm] = n + 1 + len(internas)
                dest = n + 1 + len(internas)
                if sim[nm] != dest:
                    err.append("%s: %s: el orden de las internas no cuadra" % (ref, nm))
                internas.append(nm)
                ecuaciones.append(dict(dest=dest, val=val, hab=[], bidir=False, tipo=tipo, rel=rel,
                                       bor=bor, pon=pon_, obs=obs))
            if n + len(internas) >= 250:
                err.append("%s: demasiadas patillas e internas" % ref)
            # <electrica familias salidas r_baja r_alta caida>: lo de la hoja de
            # ESA funcion en esas familias (el 47 en LS absorbe 24 mA con 0,5 V)
            pat = {s_.getAttribute("nombre"): int(s_.getAttribute("patilla"))
                   for s_ in f.getElementsByTagName("salida")}
            for el in f.getElementsByTagName("electrica"):
                fams = el.getAttribute("familias")
                if not fams:
                    err.append("%s: <electrica> sin familias=" % ref)
                vals = []
                for k_ in ("r_baja", "r_alta", "caida"):
                    t_ = el.getAttribute(k_)
                    try:
                        vals.append(float(t_) if t_ else -1.0)
                    except ValueError:
                        err.append("%s: <electrica> %s=%s no es un numero" % (ref, k_, t_))
                        vals.append(-1.0)
                if all(v < 0 for v in vals):
                    err.append("%s: <electrica> sin r_baja, r_alta ni caida" % ref)
                for nm_ in el.getAttribute("salidas").split():
                    if nm_ not in pat:
                        err.append("%s: <electrica>: %s no es una salida" % (ref, nm_))
                        continue
                    electricas.append((fams, pat[nm_], vals[0], vals[1], vals[2]))
        for g in f.getElementsByTagName("puerta"):
            tipo = g.getAttribute("tipo")
            if tipo not in TIPOS:
                err.append("%s: tipo de puerta desconocido: %s" % (ref, tipo))
                continue
            ent = [pin(x) for x in g.getAttribute("entradas").split()]
            if tipo in UNA and len(ent) != 1:
                err.append("%s: un %s tiene una entrada" % (ref, tipo))
            if tipo not in UNA and not 2 <= len(ent) <= 8:
                err.append("%s: una %s tiene de 2 a 8 entradas" % (ref, tipo))
            sal = pin(g.getAttribute("salida"))
            for nm, p in ent + [sal]:
                pon(nm, p, "")
            oe, oe_bajo = 0, False
            if g.getAttribute("oe"):
                nm, oe = pin(g.getAttribute("oe"))
                pon(nm, oe, "")
                oe_bajo = g.getAttribute("oe_activo") == "bajo"
                if g.getAttribute("oe_activo") not in ("bajo", "alto"):
                    err.append("%s: oe_activo es bajo o alto" % ref)
            puertas.append((TIPOS[tipo], [p for _, p in ent], sal[1], oe, oe_bajo))
        for p in range(1, n + 1):
            if p not in usado:
                err.append("%s: la patilla %d no es de nada (si no se conecta, nc=)" % (ref, p))
        out.append(dict(ref=ref, titulo=f.getAttribute("titulo"), hoja=f.getAttribute("hoja"),
                        n=n, vcc=vcc, gnd=gnd, nombres=nombres,
                        oc=f.getAttribute("salida") == "oc", schmitt=f.getAttribute("schmitt") == "si",
                        puertas=puertas, ecuaciones=ecuaciones, internas=internas,
                        especiales=especiales, electricas=electricas))
    return out, err


def genera():
    fams = [familia(df.lee(fn)) for fn in sorted(glob.glob(os.path.join(DIR, "*.datos")))]
    funcs, err = funciones()
    if err:
        sys.exit("\n".join("ERROR " + e for e in err))
    s = []
    w = s.append
    w("// =============================================================================")
    w("// logica_tabla.h — Las familias y las funciones de la pieza `Logica`")
    w("//")
    w("// GENERADO por biblioteca/herramientas/genera_logica.py: no se edita a mano.")
    w("// Sale de biblioteca/fuentes/ti/logica/ (los .datos de cada familia y")
    w("// funciones.xml); las reglas, en doc/analisis_logica_7400.md §3.1 y §5.")
    w("// `make biblioteca-logica` lo regenera y `make biblioteca-comprueba` mira que")
    w("// este al dia.")
    w("// =============================================================================")
    w("#ifndef STM32_PARTS_LOGICA_TABLA_H")
    w("#define STM32_PARTS_LOGICA_TABLA_H")
    w("")
    w("namespace stm32 {")
    w("")
    w("// Un umbral a una VCC: VIH = vih_abs + vih_rel * VCC, y lo mismo VIL.")
    w("struct UmbralLogica { float vcc, vih_abs, vih_rel, vil_abs, vil_rel; };")
    w("// Una resistencia de salida a una VCC.")
    w("struct RoutLogica { float vcc, r; };")
    w("// Los retardos a una VCC, en s: de 0 a 1 (tPLH) y de 1 a 0 (tPHL).")
    w("struct RetardoLogica { float vcc, tplh, tphl; };")
    w("")
    w("struct FamiliaLogica {")
    w("    const char* nombre;        // \"HC\"")
    w("    const char* doc;           // el datasheet de TI del 00: \"SCLS181H\"")
    w("    bool  ttl;                 // entradas que cargan y salida alta que no llega a VCC")
    w("    float vcc_min, vcc_nom, vcc_max;")
    w("    float vi_max;              // < 0: VCC (no tolera); si no, el maximo con cualquier VCC")
    w("    bool  umbral_fijo;         // una sola fila, la misma con cualquier VCC")
    w("    const UmbralLogica* umbrales; unsigned n_umbrales;")
    w("    const RoutLogica* baja;    unsigned n_baja;")
    w("    const RoutLogica* alta;    unsigned n_alta;")
    w("    float caida;               // TTL: el nivel alto es VCC - caida")
    w("    float r_entrada;           // TTL: Thevenin de la entrada, a VCC - 0,7 V")
    w("    const RetardoLogica* retardos; unsigned n_retardos;   // por VCC, se interpola")
    w("};")
    w("")
    w("enum TipoPuerta { LogAnd, LogNand, LogOr, LogNor, LogXor, LogBuf, LogNot };")
    w("")
    w("struct PuertaLogica {")
    w("    TipoPuerta    tipo;")
    w("    unsigned char ent[8];      // patillas de las entradas")
    w("    unsigned char n_ent;")
    w("    unsigned char sal;         // patilla de la salida")
    w("    unsigned char oe;          // patilla de la habilitacion; 0: no tiene")
    w("    bool          oe_bajo;     // activa a nivel bajo")
    w("};")
    w("")
    w("// Una ecuacion del nivel B (fase L4), en notacion polaca inversa: cada codigo")
    w("// es un operando -1..patillas, el nivel de una patilla; patillas + 1 + k, el")
    w("// de la interna k- o una operacion, sobre los tres valores 0, 1 y X.")
    w("enum : unsigned char { LogOpNo = 250, LogOpY, LogOpO, LogOpXo, LogOp0, LogOp1 };")
    w("struct EcuacionLogica {")
    w("    unsigned char destino;     // la patilla de la salida, o patillas + 1 + k")
    w("    const unsigned char* valor; unsigned char n_valor;")
    w("    const unsigned char* habilita; unsigned char n_habilita;   // 0: siempre")
    w("    bool bidir;                // la patilla tambien se lee (A1 de un 245)")
    w("    // Nivel C (fase L5): el ESTADO. tipo 0, combinacional; 1, biestable por")
    w("    // flanco de subida de `reloj`; 2, de bajada; 3, cerrojo transparente con")
    w("    // `reloj` a 1. borra y pone, asincronos y activos a 1 (pone manda)")
    w("    unsigned char tipo;")
    w("    const unsigned char* reloj; unsigned char n_reloj;")
    w("    const unsigned char* borra; unsigned char n_borra;")
    w("    const unsigned char* pone;  unsigned char n_pone;")
    w("    bool observable;           // un estado que se ve: la casilla U1.<nombre>")
    w("};")
    w("")
    w("// Lo electrico de una salida que es de la FUNCION (fase L6): abierta -solo")
    w("// tira a masa- y con pull-up por dentro (ohmios; 0, sin el). Y lo de la")
    w("// hoja de esa funcion en unas familias (\"LS\", \"LS HC\", \"*\"): la R a")
    w("// nivel bajo y a nivel alto y la caida del alto (< 0: la de la familia)")
    w("struct SalidaEspLogica { unsigned char pin; bool abierta; float pullup; };")
    w("struct ElectricaLogica { const char* familias; unsigned char pin; float r_baja, r_alta, caida; };")
    w("")
    w("struct FuncionLogica {")
    w("    const char* ref;           // \"00\"")
    w("    const char* titulo;")
    w("    const char* hoja;          // de donde sale el patillaje")
    w("    unsigned    patillas;")
    w("    const char* const* nombre; // nombre[1..patillas]; \"\" = sin conectar (NC)")
    w("    unsigned    vcc, gnd;      // patillas")
    w("    bool        abierta;       // salida de colector o drenador abierto")
    w("    bool        schmitt;       // entradas Schmitt")
    w("    const PuertaLogica* puertas; unsigned n_puertas;")
    w("    // Nivel B: las ecuaciones, en orden -las internas antes de usarse-")
    w("    const EcuacionLogica* ecuaciones; unsigned n_ecuaciones; unsigned n_internas;")
    w("    const char* const* internas;  // sus nombres, para los que se ven")
    w("    // Nivel D (fase L6): lo electrico de algunas salidas")
    w("    const SalidaEspLogica* especiales; unsigned n_especiales;")
    w("    const ElectricaLogica* electricas; unsigned n_electricas;")
    w("};")
    w("")
    for F in fams:
        k = F["nombre"]
        w("// %s (%s), tpd: %s" % (k, F["doc"], F["nota_tpd"]))
        w("inline const UmbralLogica kUmb%s[] = {%s};" % (k, ", ".join(
            "{%s, %s, %s, %s, %s}" % tuple(c(x) for x in u) for u in F["umb"])))
        w("inline const RoutLogica kBaja%s[] = {%s};" % (k, ", ".join(
            "{%s, %s}" % (c(a), c(b)) for a, b in F["baja"])))
        w("inline const RoutLogica kAlta%s[] = {%s};" % (k, ", ".join(
            "{%s, %s}" % (c(a), c(b)) for a, b in F["alta"])))
        w("inline const RetardoLogica kRet%s[] = {%s};" % (k, ", ".join(
            "{%s, %s, %s}" % (c(r[0]), c(r[1]), c(r[2])) for r in F["ret"])))
    w("")
    w("inline const FamiliaLogica kFamiliasLogica[] = {")
    for F in fams:
        k = F["nombre"]
        w("    {\"%s\", \"%s\", %s, %s, %s, %s, %s, %s, kUmb%s, %d, kBaja%s, %d, kAlta%s, %d, %s, %s, "
          "kRet%s, %d}," % (
            k, F["doc"], "true" if F["ttl"] else "false", c(F["vmin"]), c(F["vnom"]), c(F["vmax"]),
            c(F["vi_max"]), "true" if F["fijo"] else "false", k, len(F["umb"]), k, len(F["baja"]),
            k, len(F["alta"]), c(F["caida"]), c(F["r_ent"]), k, len(F["ret"])))
    w("};")
    w("inline constexpr unsigned kNFamiliasLogica = %d;" % len(fams))
    w("")
    for F in funcs:
        r = F["ref"]
        w("// 74xx%s: %s (patillaje de la hoja %s)" % (r, F["titulo"], F["hoja"]))
        w("inline const char* const kNom%s[] = {\"\", %s};" % (r, ", ".join(
            "\"%s\"" % x for x in F["nombres"][1:])))
        ps = []
        for tipo, ent, sal, oe, oe_bajo in F["puertas"]:
            ps.append("{%s, {%s}, %d, %d, %d, %s}" % (tipo, ", ".join(str(e) for e in ent), len(ent),
                                                       sal, oe, "true" if oe_bajo else "false"))
        if ps:
            w("inline const PuertaLogica kPue%s[] = {" % r)
            for p in ps:
                w("    %s," % p)
            w("};")

        def cod(lista):
            return ", ".join(NOMBRE_OP.get(x, str(x)) for x in lista)
        if F["ecuaciones"]:
            if F["internas"]:
                w("// internas: %s" % ", ".join("%d %s" % (F["n"] + 1 + k, nm)
                                               for k, nm in enumerate(F["internas"])))
            for k, E in enumerate(F["ecuaciones"]):
                for clave, pref in (("val", "Val"), ("hab", "Hab"), ("rel", "Rel"), ("bor", "Bor"),
                                    ("pon", "Pon")):
                    if E[clave]:
                        w("inline const unsigned char k%s%s_%d[] = {%s};" % (pref, r, k, cod(E[clave])))
            if F["internas"]:
                w("inline const char* const kInt%s[] = {%s};" % (r, ", ".join(
                    "\"%s\"" % x for x in F["internas"])))
            w("inline const EcuacionLogica kEcu%s[] = {" % r)
            for k, E in enumerate(F["ecuaciones"]):
                def arr(clave, pref):
                    return ("k%s%s_%d" % (pref, r, k)) if E[clave] else "nullptr", len(E[clave])
                partes = [str(E["dest"]), "%s, %d" % arr("val", "Val"), "%s, %d" % arr("hab", "Hab"),
                          "true" if E["bidir"] else "false", str(E["tipo"]),
                          "%s, %d" % arr("rel", "Rel"), "%s, %d" % arr("bor", "Bor"),
                          "%s, %d" % arr("pon", "Pon"), "true" if E["obs"] else "false"]
                w("    {%s}," % ", ".join(partes))
            w("};")
        if F["especiales"]:
            w("inline const SalidaEspLogica kEsp%s[] = {%s};" % (r, ", ".join(
                "{%d, %s, %s}" % (p, "true" if a else "false", c(pu)) for p, a, pu in F["especiales"])))
        if F["electricas"]:
            w("inline const ElectricaLogica kEle%s[] = {%s};" % (r, ", ".join(
                "{\"%s\", %d, %s, %s, %s}" % (fa, p, c(a), c(b_), c(d_))
                for fa, p, a, b_, d_ in F["electricas"])))
    w("")
    w("inline const FuncionLogica kFuncionesLogica[] = {")
    for F in funcs:
        r = F["ref"]
        w("    {\"%s\", \"%s\", \"%s\", %d, kNom%s, %d, %d, %s, %s, %s, %d, %s, %d, %d, %s, %s, %d, %s, %d}," % (
            r, F["titulo"], F["hoja"], F["n"], r, F["vcc"], F["gnd"], "true" if F["oc"] else "false",
            "true" if F["schmitt"] else "false", ("kPue%s" % r) if F["puertas"] else "nullptr",
            len(F["puertas"]), ("kEcu%s" % r) if F["ecuaciones"] else "nullptr",
            len(F["ecuaciones"]), len(F["internas"]), ("kInt%s" % r) if F["internas"] else "nullptr",
            ("kEsp%s" % r) if F["especiales"] else "nullptr", len(F["especiales"]),
            ("kEle%s" % r) if F["electricas"] else "nullptr", len(F["electricas"])))
    w("};")
    w("inline constexpr unsigned kNFuncionesLogica = %d;" % len(funcs))
    w("")
    w("} // namespace stm32")
    w("#endif // STM32_PARTS_LOGICA_TABLA_H")
    return "\n".join(s) + "\n"


if __name__ == "__main__":
    texto = genera()
    if "--comprueba" in sys.argv:
        viejo = open(SALIDA, encoding="utf-8").read() if os.path.exists(SALIDA) else ""
        if viejo != texto:
            sys.exit("parts/logica_tabla.h no esta al dia: python3 genera_logica.py")
        print("parts/logica_tabla.h al dia")
    else:
        with open(SALIDA, "w", encoding="utf-8", newline="\n") as fh:
            fh.write(texto)
        print("parts/logica_tabla.h: %d familias, %d funciones" % (
            texto.count("kUmb") // 2, texto.count("kNom") // 2))
