#!/bin/sh
# Run in an extracted, trusted source folder. Compiles and executes local code.
set -eu
cd "$(dirname "$0")"
mkdir -p out/logs
check() {
  log="$1"
  shift
  printf '%s ... ' "$log"
  if "$@" >"out/logs/$log.log" 2>&1; then
    echo PASS
  else
    cat "out/logs/$log.log"
    exit 1
  fi
}
check build ./build.sh
check panel python3 checks/panel.py
check scoring python3 bowl/test.py
check compile-mixer gcc -O2 -Wall -Wextra -Werror audio/check.c -o out/audio-check
check mixer out/audio-check
check engine ./doom/smoke.sh
check ramp python3 monitor64.py --test
check monitor python3 monitor64.py --smoke
check causal python3 checks/causal.py
check pointer python3 checks/pointer.py
check play python3 checks/play.py
check live python3 -u checks/live.py
check sound python3 audio/probe.py
check pc python3 pc/probe.py
check lanes python3 bowl/probe.py
echo 'See out/logs and the new guest capture under out/captures/.'
