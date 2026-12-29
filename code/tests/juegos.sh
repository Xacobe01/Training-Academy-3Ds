#!/bin/bash
# Los juegos, en PC. Desde la carpeta del codigo: bash tests/juegos.sh
T=$(mktemp -d); G="gcc -Itests/falso -g -w -O1 -fsanitize=address,undefined"
for i in 1 2 3 4; do $G -DBOT=$i -c tests/bots.c -o $T/b$i.o || exit 1; done
gcc -Itests/falso -w -o $T/d tests/test_dominadas.c source/textos.c -lm -Wl,--unresolved-symbols=ignore-all -no-pie && $T/d || exit 1
gcc -Itests/falso -w -o $T/f tests/test_flexiones.c source/textos.c -lm -Wl,--unresolved-symbols=ignore-all -no-pie && $T/f || exit 1
for i in 1 2 3 4; do $G -DJUEGO=$i -o $T/a tests/test_accion.c source/textos.c -lm -Wl,--unresolved-symbols=ignore-all -no-pie && $T/a || exit 1; done
for i in 1 2; do $G -DJUEGO=$i -o $T/n tests/test_nuevos.c source/textos.c -lm -Wl,--unresolved-symbols=ignore-all -no-pie && $T/n || exit 1; done
$G -o $T/p tests/test_fiesta.c source/textos.c -lm -Wl,--unresolved-symbols=ignore-all -no-pie && $T/p || exit 1
$G -o $T/j tests/test_juegos.c source/j_dominadas.c source/j_{flexiones,plancha,comba,zona,loco,torre,pausa}.c source/examen.c $T/b?.o source/{preguntas,bloques,core,copias,textos,rutinas,ejercicios}.c -lm -Wl,--unresolved-symbols=ignore-all -no-pie && $T/j
