// Medallas, logros y nivel: lo que se ve. Las cuentas, en logros.h; los dibujos, en gfx/logros.t3s.
#pragma once
#include "logros.h"
#include <stdbool.h>
bool lgInit(void); // carga las insignias
void lgFree(void);

// ---------- Avisos, encima de la pantalla de arriba ----------
typedef enum { AV_EMOM, AV_CIRC, AV_LADDER, AV_SETS } AvWhere;
// Tras guardar: mira si esas series dan medalla y si hay logros sin enseñar. true si sale algo. Cada ejercicio, una medalla al dia.
bool popFire(const SetRec *const *s, int n, AvWhere w, bool logros);
bool popOn(void);      // aun se esta viendo
bool popMedal(void);   // lo ultimo lleva medalla
bool popBegun(void);   // ya ha empezado a verse
void popSkip(void);    // se acaba ya
void popStop(void);    // se cambia de pantalla: el logro que no ha salido queda para la siguiente
void popDraw(bool stay); // stay: al acabar se queda en pequeño en la tarjeta (descanso)

// ---------- Inicio y Progreso ----------
void lgHomeName(const char *name);
void lgHomeMedal(void);
void lgMini(float cx, float y, const char *key); // las cinco insignias de un ejercicio, pequeñas

// ---------- Pantallas ----------
typedef enum { LG_NADA, LG_SALIR, LG_LOGROS, LG_SEGUIR, LG_ATRAS } LgAct;
void lgEnter(bool again);  // Logros, con sus tres pestañas. again: por donde se dejo
void lgTop(void);
LgAct lgBottom(const char *back_);
void wonEnter(void);       // Lo que has ganado
void wonTop(void);
LgAct wonBottom(void);
void newEnter(void);       // la pantalla unica al actualizar
void newTop(void);
LgAct newBottom(void);
bool lgBusy(void);         // una de estas dos se esta moviendo: no es momento de escribir en la SD
