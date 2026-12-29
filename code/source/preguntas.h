// Preguntas de los juegos, en los dos idiomas. preguntas.c sale de preguntas/preguntas.csv.
#pragma once
#include "textos.h"
#include <stdbool.h>
#include <stddef.h>
typedef enum { Q_MYTH, Q_ODD /*el intruso*/ } QuizKind;
typedef struct {
    const char *id; // no cambia nunca: con el se recuerda cuales se han fallado
    unsigned char kind, level;
    bool truth;     // Q_MYTH
    const char *text[NLANG], *why[NLANG];
    const char *opt[4]; // Q_ODD: codigos del catalogo; el ultimo es el que no pega
} Question;
extern const Question questions[];
extern const int nQuestions;
typedef struct { bool organ; int x10; const char *name[NLANG]; } Burn; // actividad: veces mas que estar sentado; organo: calorias por kilo y dia. No se mezclan
extern const Burn burns[];
extern const int nBurns;
typedef struct { signed char tray, also; const char *name[NLANG]; } Food; // 0 proteina, 1 hidratos, 2 grasa buena, 3 fruta y verdura; also: la otra que vale, o -1
extern const Food foods[];
extern const int nFoods;
