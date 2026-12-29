// La barra de cada ejercicio: elegirla y preguntar si los kilos de antes la llevaban. Solo dibuja y dice que se ha pedido.
#pragma once
#include "core.h"
#ifndef ACT
#define ACT
typedef struct { int what, i, v; } Act; // what: 0, nada
#endif
typedef enum { BR_NADA, BR_ELEGIR /*i: BarKind, v: lo que pesa, en centesimas; los kilos de antes ya la llevaban, o no hay que preguntar*/, BR_SUMAR /*igual, pero los de antes eran solo los discos*/, BR_ATRAS } BrWhat;
typedef struct {
    const char *name;   // el ejercicio
    const SetRec *ask;  // barAsk: hay que preguntar por los kilos de antes. NULL, no
} BarView;
void pBarEnter(BarKind now, int w, BarKind guess); // la que tiene y lo que pesa; con BAR_UNSET se ofrece guess
Act pBarBottom(const BarView *b);                  // ocupa toda la pantalla de abajo
void pBarTop(const BarView *b);                    // la barra elegida, en grande, en la pantalla de arriba
void barLabel(char *s, size_t n, BarKind k, int w); // «Barra Z · 10 kg», para la fila de la serie
