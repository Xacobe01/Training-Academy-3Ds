// Los personajes de los minijuegos: uno por perfil. Dibujos propios, hechos con las piezas de cuerpo.c.
#pragma once
#include "cuerpo.h"
#include "textos.h"
// Lo que se guarda de cada perfil: un numero por casilla, de 0 a whoCount(casilla) - 1.
typedef enum { WH_SKIN, WH_HAIR, WH_HAIRC, WH_BEARD, WH_SHIRT, WH_COLOR, WH_HEAD, WH_BODY, NWH } WhoPart;
typedef struct { u8 v[NWH]; } Who;
typedef enum { FA_CALM, FA_PUSH /*esfuerzo*/, FA_WIN /*exito*/, FA_OOPS /*ridiculo*/, FA_SKIP /*a la comba: cara tranquila y brazos abiertos*/ } Mood;
extern Who whoNow;                  // el del perfil abierto; lo pone main.c y lo usan los juegos

int whoCount(WhoPart p);
int whoNeeds(WhoPart p, int v);     // medallas que hacen falta; 0, abierto desde el principio
Who whoStart(int id);               // el de salida, distinto para cada perfil
void whoFix(Who *w, int medals);    // arregla numeros que no existen y quita lo que no se ha ganado
int whoNext(int medals, WhoPart *p, int *v); // medallas del siguiente premio; 0 si ya estan todos

Look whoLook(const Who *w);         // para bodyAt: el cuerpo, con su piel y su camiseta
u32 whoSwatch(int color);           // un color de camiseta suelto
u32 whoColor(const Who *w);         // el color de su camiseta, para marcadores y carteles
void whoBack(float cx, float cy, float r, const Who *w);  // el pelo de detras: antes que el cuerpo
void whoFace(float cx, float cy, float r, const Who *w, Mood m, float strain, int f); // cabeza de frente, en pixeles. strain: 0 a 1, lo roja que se pone
void whoCoach(float cx, float cy, float r); // la cara del entrenador
void whoTorso(P2 hip, P2 sh, const Who *w);   // tronco de frente con el dibujo de la camiseta y lo que lleve puesto, en unidades
void whoCape(P2 hip, P2 sh, const Who *w, int f); // la capa, si la lleva: antes que el cuerpo
void whoSide(P2 hip, P2 sh, const Who *w);    // tronco tumbado, de lado: flexiones, plancha
void whoHand(P2 elbow, P2 hand, const Who *w); // las munequeras, despues de mqArm
// Entero y de frente, con los pies en (x, y). z: 1 mide unos 128 pixeles. f: cuadros desde que empezo el gesto
// Con las manos donde se quiera: L y R, desde el centro de los hombros y en unidades. up: pixeles del suelo; squat: lo que se agacha
void whoPose(const Who *w, Mood face, float strain, float x, float y, float z, float up, float squat, P2 hl, P2 hr);
void whoJump(const Who *w, Mood m, float x, float y, float z, int f, float up); // igual, con los pies a up pixeles del suelo
void whoDraw(const Who *w, Mood m, float x, float y, float z, int f);

// ---------- WHO: vestirlo. Bloque 5 ----------
#ifndef ACT
#define ACT
typedef struct { int what, i, v; } Act; // what: 0, nada
#endif
typedef enum { WO_NADA, WO_CAMBIAR /*i: casilla, v: valor*/, WO_LISTO } WoWhat;
typedef struct { const char *name; Who who; int medals; } WhoView;
void whoLoad(int id, int medals);   // lee personaje.csv del perfil abierto y lo deja en whoNow; si no hay, el de salida
Who whoOf(int i);                   // el de otro perfil, por su sitio en la lista: para la fiesta
void whoGuest(const Who *w);        // pone a otra persona en whoNow sin tocar lo guardado; NULL, vuelve el del perfil
bool whoDirty(void);                // hay cambios sin guardar
void whoForget(void);               // se abre otro perfil: lo de memoria no se puede guardar encima del suyo
bool whoSave(void);                 // false: no se ha podido
void whoSet(WhoPart p, int v);
void pWhoEnter(void);
void pWhoTop(const WhoView *v);
Act pWhoBottom(const WhoView *v);
const char *whoName(WhoPart p, int v); // «Gorra», «Con estrella»; vacio si es un color
