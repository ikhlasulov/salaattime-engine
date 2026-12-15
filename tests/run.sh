#!/usr/bin/env bash
# Build the DLL and run the regression probe.
#
# Linux: requires mingw-w64 (or zig) and Wine.
# Windows: use MinGW and run dllhost.exe directly; this script is for Wine.
#
# Usage: tests/run.sh
#        WINE=/path/to/wine WINEPREFIX=/path/to/prefix tests/run.sh

set -euo pipefail

SCRIPT_DIR="$(cd "$(dirname "${BASH_SOURCE[0]}")" && pwd)"
ROOT="$(cd "$SCRIPT_DIR/.." && pwd)"
BUILD_DIR="${BUILD_DIR:-$ROOT/build}"

DLL="$BUILD_DIR/SalaatTime.dll"
HOST="$BUILD_DIR/dllhost.exe"

"$ROOT/build.sh"

if command -v zig >/dev/null 2>&1; then
    CC=(zig cc)
    TARGET=(-target x86-windows-gnu)
elif command -v i686-w64-mingw32-gcc >/dev/null 2>&1; then
    CC=(i686-w64-mingw32-gcc)
    TARGET=()
else
    echo "ERROR: no 32-bit Windows cross-compiler found." >&2
    exit 1
fi

echo "Building test host..."
"${CC[@]}" "${TARGET[@]}" -O2 -Wno-cast-function-type -o "$HOST" "$SCRIPT_DIR/dllhost.c"

WINE="${WINE:-wine}"
if ! command -v "$WINE" >/dev/null 2>&1; then
    echo "Wine not found. Build succeeded; run on Windows:" >&2
    echo "  dllhost.exe SalaatTime.dll <case>" >&2
    exit 1
fi

CASES=(
    makkah_m6
    tromso_winter
    tromso_noext
    custom_10_20
    custom_12_13
    jakarta_asr
    cairo_qibla
    newyork_qibla
    y2038_edge
    y2038_after
    y2039
    y2100
    leap_2028
    nonleap_2027
    yearend_2026
    newyear_2027
)

fail=0
for c in "${CASES[@]}"; do
    if ! "$WINE" "$HOST" "$DLL" "$c"; then
        fail=1
    fi
done

if [[ "$fail" -ne 0 ]]; then
    echo "=== FAIL ===" >&2
    exit 1
fi

echo "=== All ${#CASES[@]} cases passed ==="
