// Crear y cambiar rutinas, el catalogo, la ficha y la serie por tiempo.
// rutinas.c hace lo que se pide; p_rutinas.c, p_ficha.c y p_tiempo.c dibujan y dicen que se ha pedido. No cambian datos.
#pragma once
#ifdef __3DS__
#include "dib_ejercicios.h"
#endif
#include "ejercicios.h"
#ifndef ACT
#define ACT
typedef struct { int what, i, v; } Act; // what: 0, nada
#endif

// ---------- ROUTS: tus rutinas (rank 2) ----------
typedef enum { RU_NADA, RU_ABRIR /*i*/, RU_NUEVA /*v: 1, de calistenia*/, RU_COPIAR /*i*/, RU_BORRAR /*i, ya confirmado en la misma pantalla*/, RU_MOVER /*i; v: -1 sube, 1 baja*/, RU_ATRAS } RuWhat;
typedef struct {
    int n;                  // hasta MAX_ROUTINES (12)
    const Routine *r;
    int live;               // la del entreno en marcha: no se puede abrir ni borrar. -1, ninguna
    int sel;                // la elegida: si cambia sola (nueva, movida, borrada), la lista va a ella
    bool cali;              // se viene de la pestaña de calistenia
} RoutsView;
void pRoutsEnter(int sel);
void pRoutsTop(const RoutsView *v);
Act pRoutsBottom(const RoutsView *v);

// ---------- EDIT: una rutina (rank 3). Lo cambiado se guarda al salir ----------
typedef enum { ED_NADA, ED_NOMBRE, ED_MAS /*al catalogo*/, ED_ABRIR /*i*/, ED_MOVER /*i, v*/, ED_QUITAR /*i, ya confirmado*/, ED_ATRAS, ED_HECHO /*i: no se puede quitar*/ } EdWhat;
typedef struct {
    const Routine *r;       // hasta MAX_EX (12)
    int sets, mins;         // series en total y minutos que se calculan
    int muscles[4], count[4], nm; // los que mas trabaja (en muscleName) y con cuantos ejercicios
    int sel;
    int blocks, reps;       // de calistenia: cada fila es un bloque, y sel e i van por bloques
    bool circ;              // tiene un circuito: sus repeticiones no estan en reps
    int day;                // el entreno en marcha de ese dia, que se cambia solo para hoy; -1, una rutina
} EditView;
void pEditEnter(int sel);
void pEditTop(const EditView *v);
Act pEditBottom(const EditView *v);

// ---------- ITEM: un ejercicio de la rutina (rank 5) ----------
typedef enum {
    IT_NADA, IT_SERIES /*v: -1, 1*/, IT_MIN /*v: -1, 1; reps o segundos*/, IT_MAX /*v*/,
    IT_UNA_A_UNA,           // pone o quita kilos y reps propios de cada serie
    IT_KG /*i: serie, v: -1, 1*/, IT_REPS /*i, v*/, IT_KG_TECLADO /*i*/, IT_IGUALAR /*i: las de detras, como esta*/,
    IT_NOTA, IT_FICHA, IT_LISTO, IT_ATRAS /*con fresh, no se añade*/
} ItWhat;
typedef struct {
    const Exercise *e;      // e->nPlan > 0: cada serie lleva lo suyo, en planW y planR
    const Card *card;       // NULL, sin ficha
    bool fresh;             // recien elegido del catalogo: el boton dice «Añadir a la rutina»; si no, «Listo»
    bool today;             // solo para el entreno de hoy
} ItemView;
void pItemEnter(void);
void pItemTop(const ItemView *v);
Act pItemBottom(const ItemView *v);

// ---------- CATAL: elegir ejercicio (rank 4) ----------
typedef enum { CA_NADA, CA_GRUPO /*v: CatGroup, o -1 todos*/, CA_MUSCULO /*v: en muscleName, o -1 todos*/, CA_BUSCAR, CA_LIMPIAR, CA_VER /*i: puesto en la lista; abre la ficha*/, CA_ELEGIR /*i*/, CA_ATRAS } CaWhat;
typedef struct {
    int n;                  // los que salen
    const short *list;      // puesto en catalog
    int group, muscle;      // -1, todos
    const char *search;     // "" sin buscar
    const bool *has;        // por puesto en catalog: ya esta en la rutina
} CatView;
void pCatEnter(void);       // al volver de la ficha no se llama: la lista sigue donde estaba
void pCatTop(const CatView *v);
Act pCatBottom(const CatView *v);

// ---------- CARD: la ficha (rank 8) ----------
typedef enum { FI_NADA, FI_ELEGIR, FI_ATRAS, FI_OTRO /*el siguiente del mismo bloque*/ } FiWhat;
typedef struct { const Card *card; const char *art; bool pick, more; } CardView; // pick: se puede elegir; durante el entreno, solo leer
void pCardEnter(void);
void pCardTop(const CardView *v);
Act pCardBottom(const CardView *v);

// ---------- HOLD: serie por tiempo (rank 7) ----------
typedef enum { HD_READY, HD_PLACE /*5 s para colocarse*/, HD_RUN, HD_SWITCH /*5 s para cambiar de lado*/, HD_DONE /*se corrige y se apunta*/ } HoldState;
typedef enum { HO_NADA, HO_EMPEZAR, HO_PARAR, HO_SECS /*i: lado, v: -1, 1*/, HO_KG /*v*/, HO_KG_TECLADO, HO_SECS_TECLADO /*i*/, HO_APUNTAR, HO_REPETIR, HO_BORRAR, HO_SERIE /*v: -1, 1*/, HO_FICHA, HO_ATRAS } HoWhat;
typedef struct {
    const Exercise *e;
    const char *art;
    HoldState state;
    int side;               // 0, 1: el que se hace ahora
    int ms;                 // lo que falta (PLACE, SWITCH) o lo que llevas (RUN)
    int secs[2];            // lo hecho en cada lado
    int w;                  // lastre o goma
    int lo, hi;             // objetivo, en segundos
    const SetRec *last, *best; // NULL si no hay
    int set;
    bool saved, calm;       // ya apuntada; aun no hace caso al boton de apuntar
    int at, blocks;         // en un dia de calistenia, que bloque es; blocks 0, en los demas
} HoldView;
void pHoldEnter(void);
void pHoldTop(const HoldView *v);
Act pHoldBottom(const HoldView *v);

// ---------- Lo que hacen (rutinas.c). Se prueba tambien en PC ----------
// La rutina que se esta cambiando es una copia: ruSave la guarda. Los que guardan devuelven PUT_... de core.h.
extern Routine ruWork;
extern int ruAt;            // cual es en routines; -1, nueva y aun sin guardar
extern bool ruDirty;        // hay cambios sin guardar
bool ruTaken(const char *name, int but);        // ya hay otra con ese nombre
bool ruName(const char *name);                  // false: vacio o repetido. Vale para la nueva y para cambiarlo
void ruNew(const char *name);
void ruOpen(int i);
void ruOpenDay(int day, int i);                 // el entreno de ese dia: ruSave lo guarda solo para el
extern int ruDay;                               // ese dia; -1, es la rutina
int ruKeepDay(int day, int i);                  // lo cambiado ese dia, a la rutina
bool ruBegun(int i);                            // en el entreno de ese dia ya se ha hecho algo del ejercicio i de ruWork, o de su bloque
int ruSave(void);                               // sin ejercicios no guarda nada, y devuelve PUT_OK
int ruCopy(int i, int *at);
int ruRemove(int i);
int ruMove(int i, int d);
void ruStats(EditView *v);
bool ruHas(const Exercise *e);
void ruExMove(int i, int d);
void ruExRemove(int i);
Exercise ruFromCard(const Card *c);             // si el usuario ya lo hace con otro nombre, sale con el suyo y sigue su historial
void ruItemEnter(const Exercise *e);
void ruItem(Exercise *e, Act a);                // IT_SERIES a IT_REPS y IT_IGUALAR
int catFind(short *list, bool *has, int group, int muscle, const char *search); // ordenados por nombre
