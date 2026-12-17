#!/bin/sh
set -eu
cd "$(dirname "$0")"
BASE=$(cd "${FM1_BASE:-.vendor/fm1-base}" && pwd)
export AC79_SDK="${AC79_SDK:-$BASE/.toolchain/ac79-sdk}"
export FM1B_TOOLCHAIN=open FM1B_OPEN_UNITY_CFLAGS="-mllvm -enable-machine-outliner"
export PYTHONDONTWRITEBYTECODE=1
if [ -n "${FRIBIDI_LIB:-}" ]; then export DYLD_LIBRARY_PATH="$FRIBIDI_LIB"; fi
test "$(git -C "$BASE" rev-parse HEAD)" = 21a823bd65234a5150906ca42cd09bba7800af31
test "$(git -C "$BASE/bsp" rev-parse HEAD)" = 135fe4ba3ae1c7988a0c95e41eda4cf22d556844
git -C "$BASE" apply --reverse --check "$PWD/tools/rescan.patch"
mkdir -p build/app build/results dist
cp src/* build/app/
"${PYTHON:-python3}" "$BASE/tools/build.py" "$PWD/build/app" "$@"
