#!/bin/bash
# Configura, compila e prova. SDL3 (3.2 o più recente) è quella del sistema, o quella in tools/deps/sysroot se c'è.
#   engine/costruisci.sh            compila e lancia le prove, in più processi
#   engine/costruisci.sh --solo     compila e basta
set -euo pipefail
RADICE="$(cd "$(dirname "$0")/.." && pwd)"
SYSROOT="$RADICE/tools/deps/sysroot/usr"
LIBDIR="$SYSROOT/lib/x86_64-linux-gnu"
BUILD="$RADICE/engine/build"
ALTRE=()
[[ -d "$LIBDIR/cmake/SDL3" ]] && ALTRE=(-DCMAKE_PREFIX_PATH="$SYSROOT" -DCMAKE_BUILD_RPATH="$LIBDIR" -DCMAKE_EXE_LINKER_FLAGS="-Wl,--disable-new-dtags")
cmake -S "$RADICE/engine" -B "$BUILD" -G Ninja "${ALTRE[@]}" >/dev/null
cmake --build "$BUILD"
[[ "${1:-}" == "--solo" ]] || "$RADICE/engine/prove.sh"
