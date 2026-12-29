// Los ultimos 7 dias, contando hoy, para las tarjetas: se calculan al abrirlas y no se guardan. Sin nada de la consola: se prueba en PC.
#pragma once
#include "extras.h"
#define WMUS 32
typedef struct { const char *key; int sign; const SetRec *was, *now; } Trend; // sign: 1 sube, -1 baja, 0 igual. was: lo habitual; NULL, sin comparar
typedef struct { const char *routine; int day; } Train;
typedef struct {
    int from, to;                    // el primer y el ultimo dia
    int days, secs, sets;            // sin lo de los bloques de calistenia
    int avgDays, avgSecs, avgSets;   // por diez, y por semana, de las cuatro anteriores; -1, sin media
    int touches;                     // series de «Durante el dia» que cuentan para algun musculo
    int nMus, mus[WMUS], did[WMUS], day[WMUS]; // mus: en muscleName, o -1 los que no tienen ficha. did, del entreno; day, durante el dia
    int walk, mob;                   // minutos y veces
    int blocks, mins[2], rungs[2], laps; // calistenia: cuantos bloques, y minutos y peldaños hechos y previstos
    int nUp, nDown;
    Trend up[3], down[3];           // los tres que mas
    bool compared;                   // hay alguno con que comparar
    int nPart, partDone, partOf; const char *part; // ejercicios a medias, y el primero
    int nOff; const char *off;       // rutinas que no salieron, y la primera
    int nTrain; Train train[14];     // los entrenos, por orden
} Week;
void weekOf(int today, Week *w);
bool unfinished(const SetRec *s);       // esa serie es de un entreno que aun no se ha acabado
Trend changeOf(const char *key, const char *routine, int from, int to, int weekFrom); // la mejor serie de [from, to) frente a lo habitual antes de weekFrom. routine NULL: todas
char *changeText(const Trend *c, bool whole, char *b, size_t n); // «+1 rep», «+10 kg»; whole: «40 kg: de 10 a 11 reps»
char *hours(int secs, char b[24]);      // «3 h 39»
char *weekAvg(const Week *w, int i, char *b, size_t n);
int weekTop(const Week *w, const Trend *o[3]);   // las tres subidas y bajadas que se enseñan
char *weekRest(const Week *w, char *b, size_t n); // «y suben 3 más»
char *weekMissing(const Week *w, int i, char *b, size_t n); // NULL si no hay
char *weekApart(const Week *w, char *b, size_t n); // caminar y movilidad
// Un dia. Cada tarjeta lleva como mucho CARD_ROWS filas; el resto sigue en otra.
enum { CARD_ROWS = 7, CARD_BLOCKS = 4 };
typedef struct {
    const char *key;
    int n, of;                       // series hechas y las de la rutina (0, no se sabe)
    const SetRec *set[MAX_SETS];
    Trend c;
    const BlockRec *block;           // o un bloque
    unsigned bad;                    // turnos que se quedaron cortos, si se sabe
    bool boxes;                      // se puede enseñar turno a turno
} Row;
int dayRows(const Train *t, int weekFrom, Row *r, int max);
int cardCut(const Row *r, int n, int i); // cuantas filas caben en la tarjeta que empieza en la i
bool dayCali(const Row *r, int n);   // hay algun bloque
