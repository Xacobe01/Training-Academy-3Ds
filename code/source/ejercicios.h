// El catalogo: cada ejercicio con su ficha, en los dos idiomas. ejercicios.c sale de catalogo/ejercicios.py.
#pragma once
#include "core.h"
typedef enum { CG_FREE, CG_MACHINE, CG_BODY, CG_CALIS, NCG } CatGroup; // pesas, maquinas, peso corporal y calistenia
typedef struct {
    char code[6];
    Equip eq;
    CatGroup group;
    int muscle;          // en muscleName
    bool timed, sides;
    const char *name[NLANG], *about[NLANG], *main[NLANG], *others[NLANG], *level[NLANG], *step[3][NLANG], *avoid[NLANG];
} Card;
extern const Card catalog[];
extern const char *const hevyNames[]; // por puesto en catalog
extern const int nCat, nMuscles;
extern const char *const muscleName[][NLANG];
void setOldNames(char *text);
const char *hevyName(const char *key);  // para llevarselo a Hevy: siempre en ingles, salvo los que no son del catalogo
const Card *cardFor(const char *key);   // con la clave de una serie: el codigo o el nombre
const Card *cardOf(const Exercise *e);  // tambien los que se guardan por su nombre; NULL si no tiene ficha
const char *artOf(const Exercise *e);   // codigo para dibujarlo; "" si no se sabe
const char *exName(const Exercise *e);  // como se enseña: en ingles, el nombre del catalogo si lo tiene
const char *keyName(const char *key);   // lo mismo, con la clave de una serie
