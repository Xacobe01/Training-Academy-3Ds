#!/bin/bash
# Genera las fuentes de la consola a partir de los TTF. Solo hace falta si se cambian.
cd "$(dirname "$0")"
g() { mkbcfnt -s "$2" -w fonts/chars.txt -o "romfs/$1.bcfnt" "fonts/Fredoka-$3.ttf" >/dev/null; }
g f13 10 Media; g f16 12 Media; g f20 15 Negrita; g f28 21 Negrita; g f46 31 Negrita
mkbcfnt -s 53 -w fonts/cifras.txt -o romfs/f78.bcfnt fonts/Fredoka-Negrita.ttf >/dev/null # solo cifras: el reloj de las series por tiempo
mkbcfnt -s 100 -w fonts/cifras.txt -o romfs/f150.bcfnt fonts/Fredoka-Negrita.ttf >/dev/null # el reloj de los bloques
