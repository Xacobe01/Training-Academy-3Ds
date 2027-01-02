// El cuerpo y las piezas de los dibujos de lado: ejercicios, personajes y juegos.
// Se dibuja en unidades propias: bodyAt pone el origen y la escala, y todo lo demas va en esas unidades.
#pragma once
#include "ui.h"
typedef struct { float x, y; } P2;
typedef struct { u32 skin, skinD, shirt, pants, hair; bool beard; } Look; // hair 0: calvo
extern Look COACH; // su ropa la pone el tema
#define MQ_STEEL RGB(150, 158, 172)
#define MQ_STEELD RGB(104, 112, 130)
#define MQ_PAD RGB(104, 84, 168)
enum { UARM = 15, FARM = 14, THIGH = 21, SHIN = 20 };
enum { FACE_BACK = 900, FACE_FRONT = 901 }; // direccion de la cabeza: de espaldas y de frente. FACE_FRONT + 90: de frente, con la coronilla a la derecha

void bodyAt(float x, float y, float scale, const Look *l);
void bodyShift(float dx); // mueve el origen, en unidades
P2 mqPolar(P2 o, float r, float deg);          // 0 = derecha, 90 = abajo
P2 mqLerp2(P2 a, P2 b, float t);
P2 mqJoint(P2 a, P2 b, float l1, float l2, float side); // codo o rodilla entre a y b; side, a que lado se dobla
// Formas en unidades del dibujo
void uDisc(float x, float y, float r, u32 c);
void uLine(float x0, float y0, float x1, float y1, float t, u32 c);
void uRect(float x, float y, float w, float h, u32 c);
void uBox(float x, float y, float w, float h, float r, u32 c);
void uOutline(float x, float y, float w, float h, float r, float t, u32 line, u32 fill);
void uTri(P2 a, P2 b, P2 d, u32 c);
void mqCap(P2 a, P2 b, float w, u32 c);
void mqTube(P2 a, P2 b, float w, u32 c);
void mqCable(P2 a, P2 b);
void mqPulley(P2 c);
void mqRoller(P2 c, float r);
void mqGround(float x0, float x1, float y);
// Partes del cuerpo
void mqArm(P2 sh, P2 el, P2 ha);
void mqArmTo(P2 sh, P2 ha, float side);
void mqLeg(P2 hip, P2 kn, P2 an, float toe);   // toe: hacia donde mira la punta del pie
void mqLegTo(P2 hip, P2 an, float side, float toe);
void mqTorso(P2 hip, P2 mid, P2 sh);
void mqHead(P2 sh, P2 c, float dir);           // dir: hacia donde mira, en grados, o FACE_...
