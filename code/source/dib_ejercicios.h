// Los dibujos de los ejercicios: el entrenador haciendo la repeticion en un hueco de 220x92, con el suelo en y = 88.
#pragma once
#include "ui.h"
typedef struct {
    int n, sel; // placas de la pila y cuantas se levantan
    bool extra; // lleva puesta la pesa suelta
    int down, up; // centesimas de kilo en total, abajo y arriba (o en la barra, en las dos mancuernas, de goma o de lastre)
    u32 cDown, cUp; // color del disco mas grande de cada una
    bool other; // el segundo lado, en los de una pierna o un brazo
} ArtLoad;
bool artMoves(const char *code);  // false: dibujo general, quieto
int artEnter(const char *code);   // cuadros de entrada en la postura; 0 en los que repiten
int artFrames(const char *code);  // cuadros de una repeticion, a 60 por segundo
void artDraw(const char *code, float x, float y, const ArtLoad *l, int f);
void artIcon(const char *code, float x, float y); // el aparato, en 44x44, para las listas
// La figura con lo que se trabaja en rojo. mask: un bit por musculo, en el orden de muscleName. 48x82, de frente o de espaldas.
void artBody(float x, float y, float scale, unsigned mask, bool back);
// La animacion en una pantalla: reps repeticiones y se para, para no gastar. code NULL: la proxima empieza de nuevo. Con reps 0 no para (p_ficha.c).
void artPlay(const char *code, float x, float y, const ArtLoad *l, int reps);
void artTime(const char *code, int f, float *t, float *e); // para la vista isometrica
