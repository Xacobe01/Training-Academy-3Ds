// Dias de calistenia: el reloj de un bloque en marcha, y los bloques al montar la rutina. Sin nada de la consola: se prueba en PC.
#pragma once
#include "rutinas.h"

// ---------- El bloque en marcha ----------
#define WK_ROUNDS 160      // un circuito puede dar 40 vueltas de cuatro ejercicios
enum { PLACE_MS = 10000, RUNG_MS = 15000 /*entre peldaños*/ };
typedef enum { WK_PLACE /*10 s para colocarse; en la escalera, tambien lo que se espera entre peldaños*/, WK_RUN /*en la escalera, sin reloj*/, WK_DONE /*se corrige y se da por bueno*/ } WorkState;
enum { WE_COUNT = 1 /*3, 2, 1*/, WE_GO = 2 /*empieza un turno*/, WE_END = 4, WE_DRAW = 8 };
typedef struct {
    Format fmt;
    int n;                 // ejercicios que se alternan
    Exercise ex[MAX_GROUP];
    int w[MAX_GROUP], now[MAX_GROUP]; // kilos, y repeticiones que se piden a partir de ahora
    bool wSet;             // ha cambiado los kilos aqui
    WorkState state;
    int wait;              // lo que dura WK_PLACE
    long long t0;          // empezo el turno, o a colocarse
    long long stop;        // parado desde; 0, en marcha
    bool paused;           // se ha parado alguna vez
    int rounds, round;     // turnos en total, y el de ahora (desde 0) o cuantos se han hecho si ya ha acabado
    int goal[WK_ROUNDS], reps[WK_ROUNDS];
    bool miss[WK_ROUNDS];  // «no he llegado»
    int laps;              // circuito acabado: vueltas enteras; los n turnos de despues son la vuelta a medias
    int plan;              // repeticiones previstas al empezar; en un circuito, 0
    int from;              // con que turno se empezo: los de antes ya estaban apuntados
    int said;              // ultimo segundo del que se ha avisado
    int sel;               // al corregir, el turno elegido
    int ms;                // lo que ha durado, sin contar lo parado
} Work;
void wkOpen(Work *k, const Routine *r, int first);
int wkEx(const Work *k, int round);    // que ejercicio toca en ese turno
int wkSet(const Work *k, int round);   // y que serie suya es, desde 1
int wkLen(const Work *k);              // lo que dura el turno, en milisegundos
int wkLeft(const Work *k, long long now); // milisegundos que faltan para que acabe lo de ahora
void wkPlace(Work *k, long long now);  // a colocarse (tambien para seguir uno a medias)
void wkGo(Work *k, long long now);     // sin esperar mas
int wkTick(Work *k, long long now);    // WE_...
void wkPause(Work *k, long long at);
void wkResume(Work *k, long long now);
void wkStop(Work *k, long long now, bool count); // acabar aqui. count: el turno de ahora esta hecho
void wkRung(Work *k, long long now, bool ok); // escalera: peldaño hecho, o no he llegado
bool wkLap(Work *k);                   // circuito: una vuelta mas; false, no caben
void wkLaps(Work *k, int laps);        // y al corregir, cuantas fueron
bool wkResting(const Work *k);         // entre peldaños o entre escaleras
void wkMiss(Work *k);                  // no he llegado; otra vez, si
int wkLower(const Work *k);            // tras dos fallos seguidos, a cuantas bajar; 0, nada
void wkTake(Work *k);                  // las que quedan, con una menos
int wkDone(const Work *k, int *reps, int *full); // turnos hechos, sus repeticiones y los que se cumplieron
void noteAt(const Exercise *e, int done, char *b, size_t n); // el renglon de la nota que toca

// ---------- Montar el dia ----------
int blkCount(const Routine *r);
int blkAt(const Routine *r, int b);    // primer ejercicio del bloque b
int blkOf(const Routine *r, int i);    // en que bloque esta
void blkMove(int b, int d);            // en ruWork
void blkRemove(int b);
int blkSecs(const Routine *r, int first); // lo que se tarda, sin el descanso de despues
int blkReps(const Routine *r, int first);
int blocksDone(int day, const Routine *r); // enteros
const Exercise *tryDue(int day, const Routine *r); // la escalera de la que toca hacer antes una serie al maximo: una de cada cuatro veces, y solo en el dia que trae la version personal
int dayMins(const Routine *r);         // con 1:30 entre bloques

// ---------- NUMS: los numeros de un bloque ----------
// Se cambia una copia: hasta que no se da por buena, la rutina sigue como estaba.
typedef struct { int n, at; Exercise ex[MAX_GROUP]; } Nums; // at: el primero en ruWork; -1, bloque nuevo
extern Nums nu;
extern bool nuToday;                    // el bloque nuevo es solo para el entreno de hoy
enum { NR_EVERY, NR_TOTAL, NR_LADDERS, NR_RUNGS, NR_REPS, NR_KG };
typedef struct { int what, i; } NumRow;
int nuRows(NumRow *r);                 // las filas que tiene
void nuNew(Format f);
void nuOpen(int first);
bool nuAdd(const Exercise *e);         // false: no caben mas
void nuDrop(int i);
void nuStep(NumRow r, int d);
void nuWeight(int i, int w); // kilos escritos
bool nuPut(void);                      // a la rutina; false si no cabe
bool nuHas(const Exercise *e);
int rungsMost(const Exercise *e);      // hasta que peldaño: la mitad de su mejor marca, y nunca mas de 5
bool usesKg(const Exercise *e);        // con su material, elegir kilos tiene sentido
void blkText(const Exercise *ex, int n, char *b, size_t size); // «9 min · 4 por minuto»

// ---------- Como ha ido cada bloque ----------
typedef struct {
    int done, of;          // series, turnos o peldaños enteros, y de cuantos; en un circuito, vueltas y 0
    int reps, plan;        // hechas y previstas; plan 0: no hay con que comparar
    bool secs, any;        // reps son segundos; se ha hecho algo
} BlockDone;
BlockDone blkDone(int day, const Routine *r, int first);
int dayPoints(int day, const Routine *r); // de 0 a 100: lo hecho de lo previsto, bloque a bloque

// ---------- Dias preparados ----------
enum { NEXAMPLE = 3 };
extern const Text exampleName[NEXAMPLE], exampleAbout[NEXAMPLE];
void exampleDay(int i);                // en ruWork, sin guardar
void toBlocks(const Routine *r, const Routine *model, Routine *out); // model dice el formato de cada ejercicio; los numeros salen de r
const char *giftName(void);            // a los perfiles de antes de la 0.8: la rutina que se les ofrece, o NULL
int takeGift(bool yes);                // PUT_...
const Routine *tuneDay(int today, Routine *after); // la suya que puede ir por bloques, y como quedaria; NULL, nada que preguntar
int takeTune(int today, bool yes);     // con copia de todo antes. PUT_FAIL: no se ha cambiado nada

// ---------- Pantallas (p_bloques.c) ----------
typedef struct {
    const Work *k;
    int at, blocks;        // que bloque del dia es
    long long now;
    const char *next;      // el bloque de despues; NULL si es el ultimo
    bool calm;             // recien acabado: todavia no se da por bueno
    bool back;             // se ha abierto ya acabado: se puede salir sin cambiar nada
} WorkView;
typedef enum { BK_NADA, BK_YA, BK_ATRAS, BK_KG /*v*/, BK_KG_TECLADO /*i*/, BK_FALLO, BK_BAJAR, BK_PAUSA, BK_SEGUIR, BK_ACABAR, BK_HECHO /*el ultimo turno, sin esperar*/, BK_ELEGIR /*i*/, BK_REPS /*v*/, BK_TODAS, BK_BIEN, BK_PASO /*peldaño hecho*/, BK_CORTO /*no he llegado al peldaño*/, BK_VUELTA, BK_VUELTAS /*v*/ } BkWhat;
void pTryTop(const Exercise *e, int best, int f); // f: cuadros que lleva
Act pTryBottom(int reps, bool calm);  // BK_REPS, BK_BIEN o BK_ATRAS: hoy no
void pWorkEnter(void);
void pWorkTop(const WorkView *v);
Act pWorkBottom(const WorkView *v);
enum { FT_EMOM, FT_CIRC, FT_LADDER, FT_SETS, FT_HOLD, NFT }; // los dibujos, y el orden de la lista
int blkTile(const Exercise *e);
void tile(int f, float x, float y);    // icono de 28x28
void blockRows(const Routine *r, float y, float dy); // los bloques de un dia, en la pantalla de arriba
typedef enum { FR_NADA, FR_ELEGIR /*i*/, FR_ATRAS } FrWhat;
void pFormatEnter(bool day);            // day: con que se empieza un dia nuevo: i, 0 vacio y luego los de ejemplo
void pFormatTop(void);
Act pFormatBottom(void);
typedef enum { NU_NADA, NU_TECLADO /*i: la fila de los kilos*/, NU_CAMBIA /*i: fila, v*/, NU_OTRO, NU_QUITAR /*i: ejercicio*/, NU_LISTO, NU_ATRAS } NuWhat;
void pNumsEnter(void);
void pNumsTop(void);
Act pNumsBottom(void);
