#!/usr/bin/env bash
set -euo pipefail

cd "$(dirname "$0")"

usage() {
    cat <<'EOF'
Usage:
  ./check_tof.sh
  ./check_tof.sh --timeout SECONDS

Builds the firmware, flashes it with picotool, waits for USB serial to come up,
then prints the Pico USB console.
EOF
}

timeout_seconds=""

while [[ $# -gt 0 ]]; do
    case "$1" in
        --timeout)
            [[ $# -ge 2 ]] || { usage; exit 1; }
            timeout_seconds="$2"
            shift 2
            ;;
        -h|--help)
            usage
            exit 0
            ;;
        *)
            usage
            exit 1
            ;;
    esac
done

cmake -S . -B build
cmake --build build -j4
picotool load -f -v -x build/i2c-tof.uf2

sleep 3

if [[ ! -e /dev/ttyACM0 ]]; then
    echo "Missing /dev/ttyACM0" >&2
    exit 1
fi

if [[ -n "$timeout_seconds" ]]; then
    exec timeout "$timeout_seconds" cat /dev/ttyACM0
fi

stty -F /dev/ttyACM0 raw -echo -echoe -echok -icanon -icrnl -inlcr -ixon -opost
exec cat /dev/ttyACM0
