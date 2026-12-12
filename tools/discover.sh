#!/usr/bin/env bash
# Ciclo de descubrimiento: ejecuta varios escenarios en modo descubrimiento,
# recompila con la cobertura nueva y repite hasta que no aparezca código nuevo.
# Uso: tools/discover.sh [carpeta_build] [iteraciones_max]
set -u
BUILD="${1:-build}"
MAX="${2:-8}"
CLI="$BUILD/simpsons-cli"
[ -x "$CLI.exe" ] && CLI="$CLI.exe"

SCENARIOS=(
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

for ((it = 1; it <= MAX; it++)); do
    cmake --build "$BUILD" || exit 1
    total=0
    for sc in "${SCENARIOS[@]}"; do
        # shellcheck disable=SC2086
        n=$("$CLI" --mode discover $sc | sed -n 's/^entradas nuevas de cobertura: \([0-9]*\).*/\1/p')
        n=${n:-0}
        echo "iteración $it [$sc]: $n entradas nuevas"
        total=$((total + n))
    done
    echo "iteración $it: $total entradas nuevas en total"
    if [ "$total" -eq 0 ]; then
        echo "La cobertura convergió."
        exit 0
    fi
done
echo "Se alcanzó el máximo de iteraciones; vuelve a ejecutar para seguir."
