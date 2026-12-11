#!/bin/sh
# ===========================================================================
# ci/pasa_suites.sh [opciones extra de make...]
#
# Ejecuta las suites -las tres de siempre; desde la fase D1 del puente UART
# (P-14), `testserie`; desde la fase 1 de mcu-sim-gui (P-12), `testgui`; y
# las de los MSP432, `testp4` (T1) y `teste4` (T6); y la del STM32F303,
# `testf3` (S0-S3 de doc/analisis_stm32f303.md)-.
# Existe por un fallo del 2026-09-28 que costo la unica cosa que no se puede
# reconstruir: LA EVIDENCIA.
#
# Aquel dia macOS Intel se paso de los 30 minutos del trabajo, GitHub lo mato,
# y con el se llevo por delante los pasos que faltaban -incluido el
# `upload-artifact` que tiene `if: always()` justamente para esto-. Resultado:
# `gh run view --log` contesto «log not found» y nos quedamos sin saber si
# aquello fue lentitud uniforme o un cuelgue en un sitio. Al relanzarlo sin
# tocar nada paso en minutos, asi que la pregunta sigue abierta y no hay con
# que contestarla.
#
# LAS DOS COSAS QUE HACE, Y POR QUE
#
# 1. UN PRESUPUESTO PROPIO, mas corto que el limite del trabajo. Si se agota,
#    falla ESTA ETAPA en vez de morir EL TRABAJO, y entonces el paso de subir
#    artefactos si se ejecuta y nos quedamos con los tres .log y con el
#    desglose por grupos, que es lo que distingue «uniformemente lento» de
#    «colgado en T25».
#
#    Esto NO es aflojar el limite. El limite del trabajo sigue donde estaba;
#    lo que se gana es que, cuando se agote, quede el cuerpo.
#
# 2. SIN BUFER DE BLOQUE. Las comprobaciones salen por stdout y los avisos de
#    SC_REPORT por stderr; stdout con bufer de bloque y stderr sin el ordenan
#    el log al reves de como ocurrio. Eso ya costo un diagnostico falso: se
#    dijo «se cuelga en T24» -y se escribio en un commit y en I-24- cuando el
#    cuelgue estaba en T25 y T24 era solo lo ultimo que se VEIA. Con
#    `stdbuf -oL` aparecio donde estaba.
#
# EN macOS NO EXISTEN `timeout` NI `stdbuf`: son de GNU coreutils y BSD no los
# trae. Con `brew install coreutils` llegan como `gtimeout` y `gstdbuf`, y por
# eso aqui se buscan los dos nombres. Sin coreutils, el presupuesto lo pone
# ci/limita.pl, con el Perl de macOS; `stdbuf` no tiene sustituto. Si no esta ninguno se dice EN VOZ ALTA y
# se sigue sin presupuesto, que es peor pero honesto: una proteccion que se
# desactiva en silencio es peor que no tenerla.
#
# Variables:
#   SUITES_PRESUPUESTO   segundos para CADA suite (por omision 600)
# ===========================================================================
set -eu

cd "$(dirname "$0")/../src"

presupuesto="${SUITES_PRESUPUESTO:-600}"

if   command -v timeout  >/dev/null 2>&1; then LIMITA="timeout $presupuesto"
elif command -v gtimeout >/dev/null 2>&1; then LIMITA="gtimeout $presupuesto"
# Sin coreutils -macOS Intel en el CI desde diciembre de 2026, que Homebrew ya
# no da hecho para x86_64-, el de Perl, que si viene con macOS: mismo plazo,
# mismo 124, y mata al grupo entero (make y la suite). Ruta relativa a src/,
# que es donde se esta (el `cd` de arriba)
elif command -v perl >/dev/null 2>&1 && [ -f ../ci/limita.pl ]; then
    LIMITA="perl ../ci/limita.pl $presupuesto"
    echo "  [suites] sin timeout ni gtimeout: el presupuesto lo pone ci/limita.pl"
else
    LIMITA=""
    echo "  [suites] AVISO: no hay timeout ni gtimeout; SIN presupuesto" >&2
    echo "  [suites]        en macOS se arregla con: brew install coreutils" >&2
fi

if   command -v stdbuf  >/dev/null 2>&1; then BUFER="stdbuf -oL -eL"
elif command -v gstdbuf >/dev/null 2>&1; then BUFER="gstdbuf -oL -eL"
else
    BUFER=""
    echo "  [suites] AVISO: no hay stdbuf ni gstdbuf; el log puede salir" >&2
    echo "  [suites]        desordenado si algo falla" >&2
fi

mkdir -p build
fallos=0

# `testserie` y `testgui` van las ULTIMAS a proposito: son las mas nuevas y
# las mas baratas (segundos), y si algun dia se colgaran no deberian llevarse
# por delante el log de las tres que tienen historia. `testp4`, el del
# MSP432P401R (doc/analisis_msp432.md, T1), detras de todas por lo mismo, y
# `teste4`, el del MSP432E401Y (T6), detras; y `testf3`, el del STM32F303
# (S0-S3), detras; y `testrv`, el del nucleo RISC-V (E1-E2 del plan de los
# ESP32); `testc3`, el del ESP32-C3 (E3), y `testc6`, el del ESP32-C6 (E9); y
# `test430`, el del nucleo MSP430 (M1 de doc/analisis_msp430.md), y
# `testg2`, el del MSP430G2553 (M3), `testf5`, el del F5529 (M4), y
# `testfr2`, el del FR2433 (M6), y `testfr4`, `testfr2311`, `testfr2355` y
# `testfr2476`, los del FR4133, el FR2311, el FR2355 y el FR2476 (M7), y
# `testfr5`, las FR5xx/FR6xx (M8), la ultima.
for s in test407 test446 test417 testserie testgui testp4 teste4 testf3 testrv testc3 testc6 test430 testg2 testf5 testfr2 testfr4 testfr2311 testfr2355 testfr2476 testfr5; do
    echo "  [suites] $s (presupuesto ${presupuesto}s)"

    # El `echo $?` dentro del subshell es como se recoge el estado a traves de
    # la tuberia: `pipefail` no es POSIX y esto tiene que correr igual en el
    # `sh` de Ubuntu, en el de macOS -que es viejo- y en el de MSYS2.
    #
    # El `set +e` de dentro NO sobra: sin el, el `set -e` heredado aborta el
    # subshell en cuanto `make` falla y el `echo $?` no llega a escribirse.
    # Lo aprendi probandolo con un presupuesto de 5 segundos: el `timeout`
    # mataba a make y el script se quedaba sin codigo que leer.
    rm -f build/.rc
    ( set +e; $LIMITA $BUFER make -f Makefile.mcu-sim "$s" "$@" 2>&1; echo $? > build/.rc ) \
        | tee "build/$s.log"
    rc=$(cat build/.rc 2>/dev/null || echo 125)

    if [ "$rc" = "124" ]; then
        echo "  [FALLO] $s agoto su presupuesto de ${presupuesto}s" >&2
        echo "          build/$s.log tiene hasta donde llego: el desglose por" >&2
        echo "          grupos dice si iba lento o si se quedo parado en uno." >&2
        fallos=1
        # Y se para aqui. Si una suite agota su presupuesto, seguir con las
        # otras dos puede comerse el limite del TRABAJO, y entonces GitHub lo
        # mata y perdemos los .log -que es exactamente el fallo del 2026-09-28
        # que este fichero existe para no repetir-.
        echo "  [suites] no sigo con las demas: hay que salir vivo para que" >&2
        echo "           el paso de subir artefactos llegue a ejecutarse." >&2
        break
    elif [ "$rc" != "0" ]; then
        echo "  [FALLO] $s termino con codigo $rc" >&2
        fallos=1
    fi
done

rm -f build/.rc
exit $fallos
