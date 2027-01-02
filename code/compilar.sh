#!/bin/bash
# ./compilar.sh : deja bigtrain.3dsx, con rutinas de ejemplo. Hace falta Docker con devkitpro/devkitarm.
# ./compilar.sh limpia : lo mismo, en bigtrain-limpia.3dsx.
# ./compilar.sh personal CARPETA : bigtrain-personal.3dsx, con tus datos dentro: hevy/historial.txt, rutinas/rutinas.txt, rutinas/maquinas.txt y rutinas/nombres.txt.
set -e
cd "$(dirname "$0")"
MIO='romfs/historial.txt romfs/rutinas.txt romfs/maquinas.txt romfs/nombres.txt'
rm -f $MIO
trap 'rm -f $MIO' EXIT
case "$1" in
  personal) P="${2:?falta la carpeta con tus datos}"; cp "$P/hevy/historial.txt" "$P/rutinas/rutinas.txt" "$P/rutinas/maquinas.txt" "$P/rutinas/nombres.txt" romfs/ ;;
  limpia|'') ;;
  *) echo "compilar.sh [limpia | personal CARPETA]"; exit 1 ;;
esac
LOG=$(mktemp)
docker run --rm -v "$PWD":/c -w /c devkitpro/devkitarm sh -c 'make clean >/dev/null; mkdir -p build; make -j8 2>&1' > "$LOG" || { grep -E 'error|Error' "$LOG" | head -20; exit 1; }
grep -E 'warning' "$LOG" | head -20 || true
rm -f "$LOG"
[ -z "$1" ] || mv bigtrain.3dsx "bigtrain-$1.3dsx"
ls -la bigtrain*.3dsx
