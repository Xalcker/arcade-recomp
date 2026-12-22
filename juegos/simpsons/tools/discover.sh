#!/usr/bin/env bash
# Ciclo de descubrimiento: ejecuta varios escenarios en modo descubrimiento,
# recompila con la cobertura nueva y repite hasta que no aparezca código nuevo.
#
# Uso, desde la raíz del monorepo:
#   bash juegos/simpsons/tools/discover.sh --rom-dir DIR [--set ID[,ID...]|all] [carpeta_build] [iteraciones_max]
#
#   --rom-dir   carpeta de las ROMs del set principal (obligatoria)
#   --set ID    versión(es) del juego a descubrir (ver src/machine/romsets.def). Por omisión, simpsons.
#               "all" toma todas las que el binario trae recompiladas (simpsons-cli --list-sets).
#   carpeta_build  la del build configurado con -DSIMPSONS_ROMS (por omisión, build/simpsons)
#
# La cobertura de cada versión va a juegos/simpsons/coverage/<ID>_cov.txt (la del set principal, a simpsons_cov.txt).
# Los escenarios de una iteración corren en paralelo, cada uno con su archivo temporal, y al final se
# anexan al archivo de la versión. Los sets de 2 jugadores solo usan los escenarios de 1 y 2 jugadores.
# Una versión nueva conviene sembrarla antes desde la principal para ahorrar iteraciones:
#   build/simpsons-recomp --rom-dir simpsons --seed simpsons ID --cov coverage/simpsons_cov.txt \
#       --seed-out coverage/ID_cov.txt
set -u
SETS="simpsons"
ROMDIR=""
POS=()
while [ $# -gt 0 ]; do
    case "$1" in
        --set) SETS="$2"; shift 2 ;;
        --rom-dir) ROMDIR="$2"; shift 2 ;;
        *) POS+=("$1"); shift ;;
    esac
done
if [ -z "$ROMDIR" ]; then
    echo "Falta --rom-dir DIR (la carpeta de las ROMs del set simpsons)." >&2
    exit 2
fi
BUILD="${POS[0]:-build/simpsons}"
MAX="${POS[1]:-8}"
CLI="$BUILD/simpsons-cli"
[ -x "$CLI.exe" ] && CLI="$CLI.exe"
ROMARG=(--rom-dir "$ROMDIR")
JOBS="${JOBS:-10}"

if [ "$SETS" = "all" ]; then
    SETS=$("$CLI" "${ROMARG[@]}" --list-sets | awk '$2 == "ROM" && $3 == "compilado" { printf "%s%s", sep, $1; sep = "," }')
fi
IFS=',' read -r -a SETLIST <<< "$SETS"

SCENARIOS4=(
    "--frames 12000"
    "--frames 30000 --autoplay --players 1"
    "--frames 30000 --autoplay --players 2"
    "--frames 30000 --autoplay --players 3"
    "--frames 30000 --autoplay --players 4"
    # modo de prueba (F2): menús recorridos al azar con varias semillas
    "--frames 30000 --service-at 300 --test-walk 4"
    "--frames 30000 --service-at 300 --test-walk 6"
    "--frames 30000 --service-at 300 --test-walk 9"
    "--frames 30000 --service-at 300 --test-walk 15"
)
SCENARIOS2=(
    "--frames 12000"
    "--frames 30000 --autoplay --players 1"
    "--frames 30000 --autoplay --players 2"
    "--frames 30000 --service-at 300 --test-walk 4"
    "--frames 30000 --service-at 300 --test-walk 6"
    "--frames 30000 --service-at 300 --test-walk 9"
    "--frames 30000 --service-at 300 --test-walk 15"
)

COVDIR="$(cd "$(dirname "$0")/.." && pwd)/coverage"
TMP="$(mktemp -d)"
trap 'rm -rf "$TMP"' EXIT

covfile() { if [ "$1" = "simpsons" ]; then echo "$COVDIR/simpsons_cov.txt"; else echo "$COVDIR/$1_cov.txt"; fi; }

for ((it = 1; it <= MAX; it++)); do
    cmake --build "$BUILD" || exit 1
    total=0
    for set in "${SETLIST[@]}"; do
        case "$set" in *2p*) SC=("${SCENARIOS2[@]}") ;; *) SC=("${SCENARIOS4[@]}") ;; esac
        i=0
        pids=()
        for sc in "${SC[@]}"; do
            i=$((i + 1))
            # shellcheck disable=SC2086
            ( "$CLI" "${ROMARG[@]}" --set "$set" --mode discover --cov "$TMP/$set.$i.cov" $sc > "$TMP/$set.$i.out" 2>&1 ) &
            pids+=($!)
            if [ $((i % JOBS)) -eq 0 ]; then wait "${pids[@]}"; pids=(); fi
        done
        [ ${#pids[@]} -gt 0 ] && wait "${pids[@]}"
        stotal=0
        i=0
        for sc in "${SC[@]}"; do
            i=$((i + 1))
            n=$(sed -n 's/^entradas nuevas de cobertura: \([0-9]*\).*/\1/p' "$TMP/$set.$i.out")
            n=${n:-0}
            echo "iteración $it [$set $sc]: $n entradas nuevas"
            stotal=$((stotal + n))
            [ -f "$TMP/$set.$i.cov" ] && cat "$TMP/$set.$i.cov" >> "$(covfile "$set")"
            rm -f "$TMP/$set.$i.cov"
        done
        echo "iteración $it [$set]: $stotal entradas nuevas"
        total=$((total + stotal))
    done
    echo "iteración $it: $total entradas nuevas en total"
    if [ "$total" -eq 0 ]; then
        echo "La cobertura convergió."
        exit 0
    fi
done
echo "Se alcanzó el máximo de iteraciones; vuelve a ejecutar para seguir."
