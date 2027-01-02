// Medallas, logros, experiencia, nivel y rangos. Todo sale de las series: no se guarda nada mas que lo que ya se ha enseñado
// (logros.txt). Sin consola: se prueba tambien en PC. Las reglas, escritas aparte y comparadas con esto: tests/simula.py.
#pragma once
#include "ejercicios.h"

typedef enum { LT_COMMON, LT_UNCOMMON, LT_RARE, LT_EPIC, LT_LEGEND, NTIER } Tier;
typedef enum { // que mide cada familia; los de una misma familia van seguidos en general[]
    LG_DAYS, LG_WEEKS, LG_TONS, LG_RECORDS, LG_KINDS, LG_PULLUPS, LG_PUSHUPS, LG_PLANK, LG_BENCH, LG_SQUAT, LG_DEAD, LG_PRESS, // los cuatro ultimos, en centesimas de tu peso
    LG_FIRST,                    // primera vez de un ejercicio dificil: code
    LG_BACK, LG_EARLY, LG_LADDER, LG_EMOM, LG_FULL, LG_GAMES, NFAMILY
} Family;
typedef struct { Family f; int n; Tier tier; const char *code; const char *id; } General; // id: como va en logros.txt; no cambiarlo nunca
extern const General general[];
extern const int nGeneral;
extern const int tierXp[NTIER];
typedef enum { LE_FIRST, LE_USUAL, LE_VETERAN, LE_STRONGER, LE_MUCH, NEXTRA } ExLogro; // Estreno, Habitual, Veterano, Mas fuerte, Mucho mas fuerte

// Hay que llamarla antes de preguntar nada, tambien en cada cuadro: si no ha cambiado ninguna serie no hace nada; si solo ha cambiado
// el ultimo dia, rehace ese dia; si ha cambiado otro, todo. Devuelve true si algo ha cambiado.
bool logroSync(void);

typedef struct { int xp, level, into, need; int rank /*0 a 9*/, step /*0 a 2*/; } Level; // into de need: lo que llena el borde
Level levelNow(void);
Level levelAt(int xp);
int rankFrom(int rank, int step);   // nivel en el que empieza
int xpOf(int kind);                 // de donde viene: 0 series, 1 semanas, 2 records, 3 logros generales, 4 logros de ejercicio
int xpDay(void);                    // lo ganado el ultimo dia con series
int xpDayOf(int kind);              // lo mismo, por lo que lo dio
int recordsTotal(void);

int generalDay(int i);              // dia en que se gano; -1, aun no
int generalHave(int i);             // lo que se lleva, en las unidades de general[i].n
bool weightMissing(void);           // no hay ningun peso en el diario: los de «veces tu peso» lo piden

int exLogros(void);                 // ejercicios hechos alguna vez
typedef struct { const char *key; const Card *card; int days, sets, gain /*% de mejora desde el principio*/; int got[NEXTRA] /*dia, o -1*/, xp[NEXTRA]; } ExView;
ExView exLogro(int i);
int exLogroAt(const char *key);     // su puesto, o -1

typedef enum { MEDAL_NONE, MEDAL_WEIGHT, MEDAL_REPS, MEDAL_SECS } Medal;
Medal setMedal(const SetRec *s);     // si es la serie que da la medalla de su ejercicio en el ultimo dia con series. Una por ejercicio y dia
int medalsDay(void);                // las del ultimo dia
const SetRec *exMedal(const char *key); // la serie que dio medalla a ese ejercicio el ultimo dia, o NULL
int medalBefore(const SetRec *s);   // la marca que bate: kilos, segundos, o las repeticiones que habia con ese peso o mas
int bigJump(const SetRec *s);       // pesa mas de un 30 % mas que nunca: preguntar antes de guardarla. Devuelve el tope de antes; 0, no

// Lo que aun no se ha enseñado. general: puesto en general[]; si es -1, es el logro which del ejercicio key.
typedef struct { int general; char key[NAME_LEN]; ExLogro which; } News;
int logroNews(News *out, int max);  // cuantos hay en total
int levelSeen(void);                // el ultimo nivel enseñado
bool logroFirst(void);              // nunca se ha enseñado nada y ya hay cosas ganadas: una sola pantalla
void logroTold(const News *n, int k); // ya se han enseñado: no vuelven a salir. Queda por escribir
bool logroOwes(void);               // hay algo enseñado sin escribir
bool logroKeep(void);               // lo escribe. Para la imagen 0,1 s: con todo quieto
bool logroSeen(void);               // todo lo ganado hasta ahora queda enseñado. false si no se ha podido guardar
bool logroFull(int day);            // ha acabado un entreno con todas las series. Se guarda al momento
void logroGold(bool all);           // oro en todos los minijuegos
