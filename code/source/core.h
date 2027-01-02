// Datos y calculos de la app. No depende de la consola: se prueba tambien en PC.
#pragma once
#include <stdbool.h>
#include <stddef.h>
#include "textos.h"

#define MAX_ROUTINES 12
#define MAX_KG 99900 // centesimas: lo mas que se lee de una rutina
#define MAX_EX 12
#define NAME_LEN 48
#define NDISC 7
#define MAX_SETS 15
#define TRY_SET 99         // la serie de prueba de antes de los bloques: cuenta como serie normal
#define NOTE_LEN 160 // con saltos de linea; en rutina.txt van como \n
#define DIARY_ITEMS 11 // las notas no cuentan, como en el video

typedef enum { EQ_BAR, EQ_MACHINE, EQ_DUMBBELL, EQ_PRIME, EQ_BODY, EQ_ASSIST, EQ_SINGLE, EQ_KETTLE, EQ_PLATE, NEQ } Equip; // ASSIST: la goma quita peso, menos es mejor; SINGLE: una sola mancuerna
#define MAX_SECS 3600

// De que manera se hace un ejercicio en un dia de calistenia. En rutina.txt va en una linea con # encima del ejercicio: las versiones
// de antes la toman por una nota y siguen viendo series normales.
typedef enum { FM_SETS, FM_EMOM, FM_CIRC, FM_LADDER, NFM } Format;
#define MAX_GROUP 4      // ejercicios en un mismo bloque
typedef struct {
    char name[NAME_LEN], note[NOTE_LEN];
    Equip eq;
    int sets, repMin, repMax, rirMin, rirMax; // RIR 0-4 = sin objetivo
    int nPlan, planW[MAX_SETS], planR[MAX_SETS]; // con que empezar cada serie si no hay marca anterior
    char code[6];          // el del catalogo; vacio en los escritos a mano
    bool timed, sides;     // se aguanta un tiempo: las reps son segundos; se hace por lados
    int bar, barW;         // BarKind, y lo que pesa
    Format fmt;
    int every;             // EMOM: minutos de cada turno (1 a 3); circuito: minutos en total; escalera: peldaños de cada una
    bool link;             // va en el mismo bloque que el de encima
} Exercise;

typedef struct { char name[NAME_LEN]; int n; Exercise ex[MAX_EX]; bool cali; } Routine; // cali: dia de calistenia

typedef struct { unsigned char n[3][NDISC]; } Pins; // [inicio, medio, final][disco]

enum { HANDS_OLD /*de antes de la 0.9*/, HANDS_NONE, HANDS_ONE, HANDS_TWO /*w es la suma de las dos*/, HANDS_ASIS }; // ASIS: solo al leer

typedef struct {
    int day;       // dias desde 1970-01-01
    char routine[NAME_LEN], ex[NAME_LEN];
    int set;       // desde 1
    int w;         // centesimas de kg. Con dos mancuernas, la suma; con barra, contandola
    int reps, rir;
    Pins pins;
    char code[6];  // del catalogo
    int secs;      // si es por tiempo; entonces reps vale 0
    int other;     // reps o segundos del otro lado; 0, igual que el primero
    int hands;     // HANDS_...
    int bar;       // lo que pesaba la barra, ya contado en w
} SetRec;

typedef struct {
    int day;
    int weight;    // centesimas de kg, -1 = vacio
    int cardio, recovery, type; // type: 0 entreno, 1 descanso
    char training[NAME_LEN];
    int feel, steps, water /*centilitros*/, diet, freeMeal, supps;
    char notes[128];
} Diary;

// Como salio un bloque. En bloques.csv; las repeticiones de cada turno van ademas en series.csv, como series.
typedef struct {
    int day;
    char routine[NAME_LEN], ex[NAME_LEN], code[6]; // ex: el primero del bloque
    Format fmt;
    int every, plan, reps; // plan y reps: las previstas y las hechas
    int full, of;          // turnos, vueltas o peldaños enteros, y de cuantos
    int extra, secs;       // circuito: repeticiones de la vuelta a medias; lo que duro
    bool paused;           // se paro el reloj: no vale como mejor marca
    char with[MAX_GROUP - 1][NAME_LEN]; // los demas ejercicios del bloque, como en exKey
} BlockRec;

typedef struct { int step, bar, music, sfx, rest, lang, given, tuned; char theme[12]; } Settings; // theme: la clave de tema.c, vacia con el original. // tuned: ya se le ha preguntado si la quiere por bloques; given: ya no hay que ofrecerle la rutina nueva; centesimas de kg; volumen de 0 a 100; segundos de descanso; -1, el idioma de la consola
// bar: la unica que habia en Ajustes antes de la 0.9. Vale para los ejercicios sin barra elegida

#define MAX_PROFILES 6
typedef struct { int id; char name[NAME_LEN]; } Person;

extern const int DISC[NDISC];
extern Routine routines[MAX_ROUTINES];
// El entreno r tal como se hace ese dia: la rutina, o lo que se cambio solo para ese dia (hoy.txt). Todo lo que cuenta series pregunta aqui.
Routine *planOf(int day, int r);
bool planChanged(int day, int r);                   // ese dia no es como la rutina: al acabar se pregunta
bool planFit(int day, int r, Routine *q);           // arregla q para que no quite nada ya hecho; false si no cabe o repite un ejercicio
bool sameExercise(const Exercise *a, const Exercise *b);
int lastDone(int day, const char *routine, const char *key); // hasta que serie se ha llegado
bool planPut(int day, int r, const Routine *q);     // lo guarda, pasado por planFit. false: no cabe o no se ha podido guardar, y todo sigue igual
extern int nRoutines;
extern SetRec *sets;
extern int nSets;
extern Settings cfg;
#define FORMAT 2           // de los archivos de datos; se apunta en datos.txt
extern int dataFormat;     // el de los del perfil abierto; 1, de antes de la 0.9
extern bool dataLost;      // una version vieja ha vuelto a escribir series.csv sin las columnas nuevas: ofrecer la copia
// Para lo que guarda sus propios archivos en la carpeta del perfil (los juegos). El texto se suelta con free.
char *dataText(const char *name); // NULL si no esta
char *profileText(int i, const char *name); // igual, de otro perfil y sin abrirlo: solo leer
bool dataSave(const char *name, const char *text);
bool acceptLost(void);     // seguir sin recuperarla
extern char loadNote[2][160]; // que contar despues de abrir los datos; vacio si nada
extern Lang systemLang;    // el de la consola
extern char baseDir[96];   // carpeta de la app
extern char dataDir[128];  // carpeta del perfil abierto
extern Person profiles[MAX_PROFILES];
extern int nProfiles, active;

// Fechas
int dayFromCivil(int y, int m, int d);
void civilFromDay(int day, int *y, int *m, int *d);
int weekday(int day);              // 0 = lunes
int weekStart(int day);

// Archivos. Devuelven false si no se pudo leer o escribir.
bool loadAll(char *err, size_t n);
bool saveSettings(void);

// Perfiles: cada persona tiene su carpeta. El primero usa la carpeta de la app,
// que es donde estaban los datos antes de que hubiera perfiles.
bool loadProfiles(const char *firstName, char *err, size_t n);
bool openProfile(int i, char *err, size_t n);   // si falla, sigue abierto el anterior
bool addProfile(const char *name);              // no lo abre
bool renameProfile(int i, const char *name);
bool removeProfile(int i);                      // sale de la lista; sus archivos se quedan en la SD
bool flushData(void);                           // reintenta lo que no se pudo guardar
bool tidyData(void);                            // deja una sola linea por dato en los archivos del perfil abierto
void tidyProfiles(void);                        // lo mismo con todos; solo al salir, cambia lo que hay en memoria
bool parseRoutines(const char *text, char *err, size_t n);
// Deja estas rutinas en vez de las que hay, en memoria y en rutina.txt, sin tocar las notas ni las lineas que no cambian.
// from: cual era cada una en routines, o -1 si es nueva. Con otro nombre, su historial la sigue. Quitar una no lo borra.
enum { PUT_OK, PUT_LATE /*la rutina esta guardada; el historial, solo en memoria*/, PUT_FAIL /*no ha cambiado nada*/, PUT_NOT_MINE /*rutina.txt tiene un error*/ };
int putRoutines(const Routine *list, int n, const int *from);
void cleanName(char *s);
extern const char *factoryPlan, *factoryGear;            // rutina.txt y maquinas.txt con los que empieza la version personal; NULL, los de ejemplo
bool plansMine(void);                                  // las rutinas de memoria son las de rutina.txt
const Routine *factoryDay(void);                       // la que se ofrece por bloques, con el formato de cada ejercicio; NULL si no hay

// Series. Donde se pide un ejercicio, ex es su clave: el codigo del catalogo, o el nombre si no tiene.
const char *exKey(const Exercise *e);
const char *setKey(const SetRec *s);
const char *nameOf(const char *key);
int exerciseCount(void);           // ejercicios distintos con series, de 0 a este
const char *exerciseKey(int id);
int exerciseId(int set);           // el de sets[set]
SetRec *findSet(int day, const char *routine, const char *ex, int set);
bool putSet(const SetRec *r);      // guarda en el momento
bool deleteSet(SetRec *r);
SetRec *previousMark(int day, const char *ex, int set);
bool doneIn(int day, const char *routine, const char *ex); // si ese ejercicio ya se hizo en esa rutina antes de day
SetRec *lastMark(const char *ex);                // mejor serie del ultimo dia que se hizo
SetRec *bestBefore(int day, const char *ex);     // mejor serie de todos los dias anteriores
int lastTrainDay(int day);                       // ultimo dia con series antes de ese, -1 si no hay
int setScore(const SetRec *s);                   // para comparar series: peso estimado a una repeticion
bool isRecord(const SetRec *s, int day);          // supera a todas las de antes de ese dia, y hay alguna
bool outdone(const SetRec *s, const SetRec *by); // by la iguala o la mejora
int firstOf(int day);                            // primera serie de ese dia o posterior; van en orden de fecha
int setsDone(int day, const Routine *r, const Exercise *e); // en un bloque acabado, todas
int blockFirst(const Routine *r, int i);         // el primer ejercicio del bloque de i
int blockLen(const Routine *r, int first);
void fixBlocks(Routine *r);                      // lo que no cuadra pasa a series normales
bool inBlock(const SetRec *s);                          // esa serie se hizo en un EMOM, un circuito o una escalera
const BlockRec *findBlock(int day, const char *routine, const char *key);
const BlockRec *lastBlock(int day, const char *routine, const char *key); // el ultimo de antes de ese dia
bool putBlock(const BlockRec *b);
bool planWeight(const char *routine, const char *key, int w); // los kilos de un bloque, cambiados al hacerlo
int plannedSets(const Routine *r);
int routineSetsDone(int day, const Routine *r);
bool trained(int day, const char *routine);
int weekTrainings(int start);
int routineIndex(const char *name);              // -1 si no esta en rutina.txt
int dayRoutines(int day, const char *out[], int max); // entrenos distintos de ese dia, tal como se guardaron
typedef struct { int days, sets, secs, by[MAX_ROUTINES]; double vol; } Totals; // by: dias de cada rutina
void dataTouched(int day);                       // ha cambiado algo de ese dia que cuenta para los logros; 0, todo
int dataChanged(void);                           // el primer dia que ha cambiado desde la ultima vez que se pregunto; INT_MAX, nada
Totals totals(int from, int to);                 // de from a to, sin contar to
int weekStreak(int today);                       // semanas seguidas con algun entreno; la actual cuenta si ya hay
int leftHalf(int day, int r);                       // series hechas de un entreno a medias; 0 si no lo hay, esta completo o se finalizo a mano
int nextRoutine(int today);
int pinsTotal(const Pins *p);
int pinTotal(const Pins *p, int pin);
int platesPerSide(int side, int count[NDISC]); // devuelve lo que no se puede cargar

// Progreso: mejor serie de cada dia, de antiguo a reciente. Devuelve cuantos dias.
int exerciseNames(const char *out[], int max); // los que tienen series, del mas reciente al mas antiguo
int exerciseHistory(const char *ex, SetRec **out, int max);
const Exercise *findExercise(const char *name);
const Exercise *exerciseOf(const SetRec *s); // el de su rutina, o el que mas se le parece
double setVolume(const SetRec *r);              // kg x reps

#include "carga.h"

// Mancuernas: de 1 en 1 hasta 10, de 2 en 2 hasta 30 y de 5 en 5 hasta 50.
#define NDUMB 24
int dumbbellAt(int i);                          // i de 0 a NDUMB-1, centesimas de kg
int dumbbellStep(int w, int dir);               // la siguiente mancuerna que existe
int dumbbellRank(int w);                        // 0 bronce, 1 plata, 2 oro

// Tiempo de los entrenos (tiempos.csv). secs < 0: en marcha.
typedef struct { int day, start /*segundos desde las 0:00*/, last /*hasta la ultima serie*/, secs; char routine[NAME_LEN]; } Session;
#define MAX_REST (3 * 3600)        // tanto rato sin apuntar nada: el entreno se dejo sin cerrar
Session *runningSession(void);
bool startSession(const char *routine, long long now); // now: segundos desde 1970, hora local. Cierra la anterior
bool endSession(long long now);
bool dropSession(void);            // no se llego a hacer nada: no queda apuntado
bool touchSession(long long now);  // se acaba de apuntar una serie
bool closeForgotten(long long now); // true si habia una sin cerrar: cuenta hasta su ultima serie
int elapsed(const Session *s, long long now);
// Como ha ido un entreno frente a la vez anterior que se hizo el mismo.
typedef enum { P_NONE, P_NEW, P_WORSE, P_SAME, P_BETTER } PerfState; // sin hacer, sin comparacion, menos, igual, mas
typedef struct { PerfState state; bool record; int dw, dreps; SetRec *best, *prev; } Perf;
Perf perfOf(int day, int before, const char *routine, const Exercise *e); // before: dia anterior, -1 si no hay
int perfPoints(int day, int before, const Routine *r);                    // de 0 a 100
float routineVolume(int day, const Routine *r);
const Session *sessionOn(int day, const char *routine);  // la ultima de ese dia; NULL si no hay
const Session *sessionAt(int i);                        // de 0 en adelante, por orden de fecha; NULL al acabar
const BlockRec *blockAt(int i);                         // igual, los bloques
Session *lastSession(const char *routine);              // la ultima terminada
char *fmtTime(int secs, char *buf); // "7:05", "1:02:33"

// Serie con mas peso de un ejercicio en un dia, o de siempre con day < 0. NULL si no hay.
SetRec *bestSet(const char *ex, int day);
int lastDay(const char *routine, int before);           // ultimo dia de ese entreno antes de before, -1 si no hay

// El historial que trae dentro la version personal. text: «perfil;Ana» y, por orden de fecha, cada entreno
// (T;fecha;entreno;hora;segundos) con sus series detras (S;ejercicio;codigo;el del catalogo;serie;kg;reps;segundos;mancuernas).
int historyOwner(const char *text);              // en que perfil entra: el que se llama asi; si no hay, el primero
bool historyDue(int i);                          // aun no ha entrado en ese perfil
int addHistory(const char *text);                // en el perfil abierto. Cuantos entrenos han entrado; -1 si no se ha podido guardar

// Diario
Diary diaryGet(int day);
bool diaryPut(const Diary *d);
bool diaryLater(const Diary *d);   // vale desde ya, pero no va a la SD hasta diaryFlush
bool diaryPending(void);
bool diaryFlush(void);
int diaryFirst(void);              // el primer dia apuntado; -1, ninguno
int diaryCount(const Diary *d);
typedef struct { int i, kg; } WeightAt; // kg: centesimas; 0, no hay ninguno
WeightAt weightStart(void);
int weightOn(WeightAt *w, int day);

// Lo hecho durante el dia (extras.csv), aparte de los entrenos: no cuenta para marcas, fuerza ni rutinas.
typedef struct { int day; char code[6]; bool late; int total /*reps, segundos o minutos; 0, quitado*/, taps /*un toque, una serie*/; } Extra;
extern Extra *extras;              // por orden de fecha. Puede haber alguno con total 0: saltarlo
extern int nExtras;
int extrasFrom(int day);           // el primero de ese dia o posterior
Extra extraGet(int day, const char *code); // con total 0 si no hay
bool extraPut(const Extra *e, bool keep); // vale desde ya, pero no va a la SD hasta extrasFlush. keep: sin pasar al ultimo puesto del dia
bool extrasPending(void);
bool extrasFlush(void);

// Texto
char *fmtMark(const SetRec *r, char *buf, size_t n); // "20 kg × 8", "8 reps", "-15 kg × 5"
char *fmtSecs(int secs, char *buf); // "42 s", "1:15"
char *fmtW(int centi, char *buf);  // 2250 -> "22,5"; en ingles, "22.5"
bool parseDec(const char *s, int *centi);
char *pinText(const Pins *p, int pin, char *buf, size_t n);
