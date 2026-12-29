// Las copias de todos los datos, en .zip sin comprimir. No depende de la consola: se prueba tambien en PC.
// datos.zip queda fuera de la carpeta de la app, para recuperarlo todo despues de desinstalarla.
#pragma once
#include <stdbool.h>
#include <stddef.h>

extern char copyDir[96];              // donde esta datos.zip
extern char copyOld[96];              // donde estaba cuando la app se llamaba «Big Training Academy»: solo se lee
#define MAX_COPIES 8

typedef struct {
    char path[160];                   // el archivo
    int day, mins;                    // cuando se hizo: dias desde 1970 y minutos del dia
    int profiles, sets;
    int format;                       // de los datos. Mayor que FORMAT: de una app mas nueva, no se puede recuperar
    bool monthly, before, wiped;      // de cada mes; la que se hizo antes de cambiar los datos, y antes de borrarlos
} CopyInfo;

typedef enum { CP_OK, CP_NONE /*no hay ninguna que valga*/, CP_FULL /*no cabe, o la tarjeta no deja escribir*/, CP_NEWER, CP_BAD } CopyResult;

void copyClock(int day, int mins);    // la hora de la consola: hay que decirla antes de hacer ninguna copia
void copyTouch(void);                 // ha cambiado algo; lo llama core.c en cada escritura
bool copyStale(void);                 // lo que hay en datos.zip ya no es lo ultimo
CopyResult copyMake(void);            // pone al dia datos.zip. Se comprueba antes de sustituir a la anterior
CopyResult copyKeep(const char *name); // otra copia, en la carpeta copias/, con ese nombre
bool copyBefore(const char *profile);  // la de antes de pasar los datos a la 0.9; profile: su carpeta, "" la primera
bool copyMonthly(void);               // una al mes; quedan las tres ultimas

bool copyLast(CopyInfo *c);           // la de datos.zip, de la carpeta de ahora o de la de antes, la mas nueva; false si no hay o no vale
int copyList(CopyInfo *c, int max);   // todas las que valen, la mas nueva primero
bool copyOffer(CopyInfo *c);          // antes de loadProfiles: la app esta vacia y hay una copia con datos
CopyResult copyRestore(const char *path); // lo que habia se guarda antes en copias/. Despues hay que volver a abrir los perfiles
bool copyResume(void);                // al arrancar: acaba la que un apagon dejo a medias. true si ha hecho algo
// Borra, con copia comprobada antes. profile: solo series.csv y tiempos.csv de su carpeta, "" la primera; NULL: todo.
// Un corte a medias lo acaba copyResume al abrir. datos.zip se aparta, para que no se ofrezca sola. Despues hay que volver a abrir los perfiles
CopyResult copyWipe(const char *profile);
CopyResult copyDated(const char *name); // copyKeep con la fecha y la hora detras
bool copySetAside(void);              // «Empezar de cero»: datos.zip se queda con su fecha en el nombre
