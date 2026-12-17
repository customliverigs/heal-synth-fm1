#!/bin/bash
set -eu
cd "$(dirname "$0")"
mkdir -p build
./build.sh --host >build/host.log 2>&1 || { tail -45 build/host.log;exit 1; }
run_suite(){
    build/app/build/host/heal_host tests/"$1".txt build/results >"build/$1.log" 2>&1 || { cat "build/$1.log";exit 1; }
    tail -1 "build/$1.log"
}
for t in defaults play views recall link demo fold routes; do run_suite "$t";done
python3 - <<'PY'
from pathlib import Path
flash=bytearray(b'\xff'*(1024*1024))
flash[0xd4100]=flash[0xd7000]=12
Path('build/foreign.bin').write_bytes(flash)
PY
FM1B_FLASH="$PWD/build/foreign.bin" run_suite protect
python3 tests/audio.py
