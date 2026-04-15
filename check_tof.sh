#!/usr/bin/env bash
set -euo pipefail

cd "$(dirname "$0")"

usage() {
    cat <<'EOF'
Usage:
  ./check_tof.sh
  ./check_tof.sh --timeout SECONDS
  ./check_tof.sh --sleep SECONDS
  ./check_tof.sh --no-flash --cmd 'stop' --cmd 'dump_range 00ea 00ff' --timeout 4s

Builds the firmware, flashes it with picotool, waits for USB serial to come up,
then prints the Pico USB console.
EOF
}

timeout_seconds=""
sleep_seconds=""
tty_device="${TOF_TTY:-/dev/ttyACM0}"
do_flash=1
cmds=()

while [[ $# -gt 0 ]]; do
    case "$1" in
        --timeout)
            [[ $# -ge 2 ]] || { usage; exit 1; }
            timeout_seconds="$2"
            shift 2
            ;;
        --sleep)
            [[ $# -ge 2 ]] || { usage; exit 1; }
            sleep_seconds="$2"
            shift 2
            ;;
        --cmd)
            [[ $# -ge 2 ]] || { usage; exit 1; }
            cmds+=("$2")
            shift 2
            ;;
        --tty)
            [[ $# -ge 2 ]] || { usage; exit 1; }
            tty_device="$2"
            shift 2
            ;;
        --no-flash)
            do_flash=0
            shift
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

if [[ "$do_flash" -eq 1 ]]; then
    cmake --build build -j4
    picotool load -f -v -x build/i2c-tof.uf2
    timeout 5 udevadm wait /dev/ttyACM0
fi

if [[ ! -e "$tty_device" ]]; then
    echo "Missing $tty_device" >&2
    exit 1
fi

stty -F "$tty_device" raw -echo -echoe -echok -icanon -icrnl -inlcr -ixon -opost

if [[ -n "$timeout_seconds" ]]; then
    timeout "$timeout_seconds" cat "$tty_device" &
else
    cat "$tty_device" &
fi
reader_pid=$!

cleanup() {
    kill "$reader_pid" >/dev/null 2>&1 || true
}

trap cleanup INT TERM EXIT

for cmd in "${cmds[@]}"; do
    printf '%s\n' "$cmd" > "$tty_device"
    sleep 0.5
done

if [[ -n "$sleep_seconds" ]]; then
    sleep "$sleep_seconds"
fi

wait "$reader_pid"
