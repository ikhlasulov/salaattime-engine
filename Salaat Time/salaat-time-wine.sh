#!/usr/bin/env bash
set -euo pipefail

HERE="$(cd -- "$(dirname -- "${BASH_SOURCE[0]}")" && pwd)"
WINE_BIN="${WINE:-wine}"

if [[ "$WINE_BIN" == */* ]]; then
    if [[ ! -x "$WINE_BIN" ]]; then
        echo "Wine executable not found: $WINE_BIN" >&2
        exit 1
    fi
elif ! command -v "$WINE_BIN" >/dev/null 2>&1; then
    echo "Wine not found. Install Wine or set WINE=/path/to/wine." >&2
    exit 1
fi

# Avoid Mono/Gecko install prompts in a fresh prefix.
export WINEDLLOVERRIDES="${WINEDLLOVERRIDES:+${WINEDLLOVERRIDES},}mscoree,mshtml="

# The application uses VB6/ActiveX controls. They stay in this folder, but
# must be registered in the current Wine prefix so COM can find them.
for file in MSCOMCTL.OCX MSCOMCT2.OCX tabctl32.ocx MSSTDFMT.DLL SalaatTime.dll; do
    if ! output="$("$WINE_BIN" regsvr32 /s "$HERE/$file" 2>&1)"; then
        printf '%s\n' "$output" >&2
        echo "Failed to register $file in the current Wine prefix." >&2
        exit 1
    fi
done

cd "$HERE"
exec "$WINE_BIN" "$HERE/SalaatTime.exe" "$@"
