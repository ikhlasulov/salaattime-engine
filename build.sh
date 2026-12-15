#!/usr/bin/env bash
# Build the 32-bit SalaatTime.dll.
#
# Usage: ./build.sh
#
# Requires one of:
#   - zig (zig cc)
#   - i686-w64-mingw32-gcc (MinGW-w64 cross-compiler)
#
# The DLL is always 32-bit: the VB6 application cannot load a 64-bit DLL.

set -euo pipefail

SCRIPT_DIR="$(cd "$(dirname "${BASH_SOURCE[0]}")" && pwd)"
BUILD_DIR="${BUILD_DIR:-$SCRIPT_DIR/build}"

echo "=== Building SalaatTime.dll (32-bit) ==="
echo "Build dir: $BUILD_DIR"

mkdir -p "$BUILD_DIR"

# Compiler selection. A plain host gcc is not enough: it produces a Linux
# shared object, not a Windows PE DLL.
if command -v zig >/dev/null 2>&1; then
    CC=(zig cc)
    TARGET=(-target x86-windows-gnu)
    echo "Using zig cc (x86-windows-gnu)"
elif command -v i686-w64-mingw32-gcc >/dev/null 2>&1; then
    CC=(i686-w64-mingw32-gcc)
    TARGET=()
    echo "Using i686-w64-mingw32-gcc"
else
    echo "ERROR: no 32-bit Windows cross-compiler found." >&2
    echo "Install zig or mingw-w64 (i686-w64-mingw32-gcc) and retry." >&2
    exit 1
fi

CFLAGS=(
    -O2
    -std=c11
    -Wall -Wextra
    -m32
    -I"$SCRIPT_DIR/src"
    -I"$SCRIPT_DIR/itl/prayertime"
    -I"$SCRIPT_DIR/itl/hijri"
    -DHAVE_CONFIG_H
    -DM_PI=3.14159265358979323846
    -DSALAAT_BUILD_DLL
)

# Optional debug trace: TRACE=1 ./build.sh
if [[ "${TRACE:-0}" == "1" ]]; then
    CFLAGS+=(-DSALAAT_TRACE)
    echo "Debug trace enabled"
fi

ITL_SOURCES=(
    "$SCRIPT_DIR/itl/prayertime/prayer.c"
    "$SCRIPT_DIR/itl/prayertime/astro.c"
    "$SCRIPT_DIR/itl/hijri/hijri.c"
    "$SCRIPT_DIR/itl/hijri/umm_alqura.c"
)

WRAPPER_SOURCE="$SCRIPT_DIR/src/wrapper.c"
OUTPUT_DLL="$BUILD_DIR/SalaatTime.dll"

for src in "$WRAPPER_SOURCE" "${ITL_SOURCES[@]}"; do
    if [[ ! -f "$src" ]]; then
        echo "ERROR: source not found: $src" >&2
        exit 1
    fi
done

echo "Compiling..."
"${CC[@]}" "${TARGET[@]}" "${CFLAGS[@]}" \
    -shared -o "$OUTPUT_DLL" \
    "$WRAPPER_SOURCE" "${ITL_SOURCES[@]}" \
    -Wl,--kill-at \
    -lm

echo "=== Build complete ==="
echo "Output: $OUTPUT_DLL"
ls -l "$OUTPUT_DLL"

if command -v objdump >/dev/null 2>&1; then
    echo "Exports:"
    objdump -p "$OUTPUT_DLL" | grep -E "getPrayer|getNorthQibla|DllCanUnloadNow|DllGetClassObject|DllRegisterServer|DllUnregisterServer" || true
fi
