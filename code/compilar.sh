#!/bin/bash
# compilar.sh : compila la app con Docker (imagen devkitpro/devkitarm) y deja bigtrain.3dsx en esta carpeta.
# Builds the app with Docker (devkitpro/devkitarm image) and leaves bigtrain.3dsx in this folder.
set -e
cd "$(dirname "$0")"
LOG="$(mktemp)"
docker run --rm -v "$PWD":/c -w /c devkitpro/devkitarm sh -c 'make clean >/dev/null; make -j8 2>&1' > "$LOG" || { grep -E 'error|Error' "$LOG" | head -20; exit 1; }
grep -E 'warning' "$LOG" | head -20 || true
rm -f "$LOG"; ls -la bigtrain.3dsx
