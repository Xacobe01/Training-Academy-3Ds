// Tu fuerza, mes a mes. El primer mes vale 100. Se calcula siempre desde las series: no se guarda nada.
#pragma once
#include "ejercicios.h"
#ifndef ACT
#define ACT
typedef struct { int what, i, v; } Act; // what: 0, nada
#endif
typedef enum { FG_CHEST, FG_BACK, FG_LEGS, FG_ARMS, FG_SHOULDERS, FG_ABS /*no tiene punta en el pentagono*/, NFG } ForceGroup;
#define MAX_MONTHS 120
typedef struct { char key[NAME_LEN]; float pct; } Change; // cuanto ha cambiado desde la ultima vez que se hizo, en %
typedef struct {
    int day;             // el dia 1
    bool any;            // hay algo que cuente. Si no, value es el de antes
    bool few;            // solo coinciden uno o dos ejercicios con los de antes
    float value;
    bool has[NFG];       // ese grupo se ha hecho alguna vez
    bool did[NFG];       // y este mes tambien
    float part[NFG];     // 100, el primer mes que se hizo
    Change top[3];       // los que mas han cambiado, de mas a menos
    int nTop;
    char held[NAME_LEN]; // el de aguantar que mas ha mejorado, y cuantos segundos; vacio, ninguno
    int heldSecs;
} ForceMonth;
int forceMonths(int today, ForceMonth *out, int max); // los ultimos max, de antiguo a reciente, con los vacios; el ultimo es el mes en curso
int forceMost(const ForceMonth *m, int n);            // el del mejor valor
int weightAt(int day);                                  // peso del diario mas cercano, en centesimas; 0, ninguno

// ---------- FORCE (rank 3), desde Progreso. La dibuja p_fuerza.c ----------
typedef enum { FO_NADA, FO_MES /*v: -1, 1*/, FO_IR /*i: el mes tocado*/, FO_CAMBIAR /*linea o pentagono*/, FO_ATRAS } FoWhat;
typedef struct {
    int n;               // 0: aun no hay series
    const ForceMonth *m;
    int sel, best;       // el mes elegido y el mejor
    int from;            // el primero de los 12 que se ven
    bool pent;           // arriba, el pentagono
    const char *says;    // la frase del entrenador, abajo
    bool happy;
} ForceView;
void pForceEnter(void);
void pForceTop(const ForceView *v);
Act pForceBottom(const ForceView *v);
