#!/usr/bin/env bash
D=${1:-/dev/ttyACM0}
stty -F "$D" raw -echo -echoe -echok -icanon -icrnl -inlcr -ixon -opost
cat "$D"
