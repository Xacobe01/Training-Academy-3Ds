// Como se carga cada ejercicio: la ficha de su maquina y los discos que lleva cada serie. Lo incluye core.h.
#pragma once

#define MAX_WEIGHTS 40
#define MAX_MACHINES (MAX_ROUTINES * MAX_EX)

typedef enum { LOAD_STACK, LOAD_CABLE, LOAD_DISCS } LoadKind; // placas con pasador, polea con placas, discos
typedef enum { MQ_NONE, MQ_DECLINE, MQ_PUSHDOWN, MQ_LEGPRESS, MQ_LEGEXT, MQ_LEGCURL, MQ_ABDUCT, MQ_GLUTE, MQ_PULLDOWN, MQ_ROW, MQ_REARFLY, MQ_CRUNCH, NMQ } MachineArt; // su dibujo
typedef struct {
    char ex[NAME_LEN];     // ejercicio al que pertenece
    MachineArt art;
    LoadKind kind;
    int n, w[MAX_WEIGHTS]; // pesos que existen, de menor a mayor. n = 0: van de step en step
    int step;
    int extra;             // pesa suelta que se suma a cualquiera de ellos; 0 = no tiene
    int empty;             // lo que pesa sin carga. Solo se enseña, no se suma
    bool side;             // los kilos apuntados son los de un lado; si no, el total
    int bars;              // solo con discos: 1, o 2 si tiene una abajo y otra arriba
} Machine;                 // los pesos, en centesimas de kg

// Fichas: maquinas.txt, en la carpeta de la app. Son de todos los perfiles, porque el gimnasio es el mismo.
const Machine *machineOf(const char *ex);       // NULL si no tiene ficha: funciona como siempre
bool putMachine(const Machine *m);              // la cambia o la crea, y la guarda en el momento
bool dropMachine(const char *ex);               // la quita
Machine newMachine(const char *ex);             // para empezar una
char *weightsText(const Machine *m, char *buf, size_t n);  // "4 9 14" o "cada 2,5"
bool parseWeights(const char *s, Machine *m);              // lo contrario; false si no se entiende, y no la toca

// Para dibujar la pila: cuantas placas tiene y cuantas se levantan con ese peso (0 = ninguna). Sin lista, 20 o las que hagan falta.
int stackSize(const Machine *m, int w);
int stackPos(const Machine *m, int w, bool *extra); // extra: lleva puesta la pesa suelta

// El siguiente peso que se puede poner, hacia arriba (1) o hacia abajo (-1). El mismo si no hay mas.
int nextWeight(const Exercise *e, int w, int dir);

// Pesos propios: los que no salen con + y -, guardados para otras veces en pesos.txt, en la carpeta de la app y para todos los perfiles.
// Mancuernas, kettlebells y discos sueltos son los del gimnasio y valen en todos sus ejercicios; los demas, solo en el suyo.
// Los kilos van como en las series: en mancuernas, la suma de las dos. No tocan ninguna serie.
#define MAX_OWN 24 // en cada lista
typedef enum { OWN_BELLS, OWN_KETTLE, OWN_PLATE, OWN_ONE, OWN_MACHINE } OwnFor;
typedef enum { OWN_OK, OWN_FULL, OWN_FAIL } OwnResult; // FAIL: no se ha podido escribir
OwnFor ownFor(const Exercise *e);
bool usualWeight(const Exercise *e, int w);      // ya sale con + y - sin guardarlo
int ownList(const Exercise *e, int out[MAX_OWN]); // de menor a mayor
bool ownHas(const Exercise *e, int w);
OwnResult ownPut(const Exercise *e, int w);
bool ownDrop(const Exercise *e, int w);

// Discos. En SetRec.pins:
//   prime    [inicio, medio, final] de un brazo
//   barra    [un lado]
//   maquina  [abajo, arriba] de un lado
int loadBars(const Exercise *e);                         // cuantas de esas barras usa; 0 si no lleva discos
int loadWeight(const Exercise *e, const Pins *p);        // kilos que se apuntan con esos discos puestos
bool loadFits(const Exercise *e, int w, const Pins *p);  // false si esos discos no hacen ese peso
void moveLoad(const Exercise *e, int w, Pins *p);        // llega a w cambiando los menos discos posibles
void fixLoad(const Exercise *e, SetRec *r);              // si la serie no trae sus discos, los calcula
int barRoom(const Exercise *e, int bar);                 // discos que caben en esa barra o pin
void normalSplit(Pins *p);                               // prime: el mismo peso, 25 al inicio y 75 en medio

// ---------- La barra de cada ejercicio ----------
typedef enum { BAR_UNSET /*sin elegir: vale la de Ajustes de antes*/, BAR_OFF /*no contarla*/, BAR_OLYMPIC, BAR_SHORT, BAR_EZ, BAR_CURL, BAR_HEX, BAR_SMITH, NBARS } BarKind;
extern const int BAR_KG[NBARS];                 // con lo que sale cada una; se corrige de medio en medio kilo
int barOf(const Exercise *e);                   // lo que pesa la suya, 0 si no se cuenta
BarKind barGuess(const Exercise *e);            // la que se ofrece primero, segun el ejercicio
const SetRec *barAsk(const Exercise *e);        // una serie suya sin barra apuntada: hay que preguntar si la llevaba. NULL, no hay que preguntar
Exercise withBar(const Exercise *e, int w);      // el mismo con otra barra: la de una serie ya apuntada
bool barChoose(Exercise *e, BarKind kind, int w, bool had); // had: los kilos de antes ya la llevaban. Lo guarda todo
