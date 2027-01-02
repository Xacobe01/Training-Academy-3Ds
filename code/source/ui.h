// Piezas de dibujo, animacion y entrada que usan todas las pantallas y los juegos.
// Las funciones de textos y formas dibujan en la pantalla que este puesta.
#pragma once
#include "core.h"
#include "sfx.h"
#include "textos.h"
#include "tema.h"
#include <3ds.h>
#include <citro2d.h>
#include <math.h>
#include <stdarg.h>
#include <stdio.h>
#include <stdlib.h>
#include <string.h>

// ---------- Colores ----------
#define RGB(r, g, b) C2D_Color32(r, g, b, 255)
#define INK RGB(92, 40, 46)       // trazo y texto
#define SOFT (th->soft)     // texto secundario
#define HOT RGB(214, 62, 20)      // lo que hay que mirar
#define WHITE RGB(255, 255, 255)
#define CARD (th->card)   // papel
#define CARD_E (th->cardE)
#define SHADOW (th->shadow)
#define SUN (th->sun)     // elegido
#define SUN_E (th->sunE)
#define WARN RGB(226, 124, 16) // a medias entre el verde y el rojo: igual en todos los temas
#define PEND (th->pend)   // lo que falta, frente al verde de hecho
#define SUN_HI (th->sunHi)   // elegido, cuando late
#define LEAF RGB(46, 138, 76)     // hecho, confirmar
#define LEAF_E RGB(20, 84, 44)
#define BOARD (th->board)  // pizarra
#define TRACK (th->track)
#define SKY RGB(88, 158, 222)
#define CORAL RGB(240, 108, 76)
#define STEEL RGB(196, 202, 212)  // metal

// ---------- Texto ----------
enum { F13, F16, F20, F28, F46, F78, NF };
extern C2D_Font font[NF];
extern float fscale[NF], fbase[NF]; // fbase: de la parte de arriba de la linea a la base de las letras
extern C2D_TextBuf tbuf;
enum { L, C, R };
extern float tk; // escala del texto, para los numeros que botan
float textW(int f, const char *s);
void text(int f, float x, float y, int al, u32 col, const char *s);
void textf(int f, float x, float y, int al, u32 col, const char *fmt, ...);
// Recorta con un punto si no cabe.
void textFit(int f, float x, float y, int al, u32 col, const char *s, float max);

// ---------- Formas ----------
extern C2D_SpriteSheet sheet, sheetTop, sheetBot;
enum { M_A, M_B, M_BLINK, M_CURL, M_GOOD, I_DIARY, I_WEEK, I_PROG, I_SYNC, I_OK, T_T, T_R, T_A, T_N, PLATE, STAR, M_TALK, M_POINT, M_POINTT, N_3, N_2, N_1, N_YA, I_GAME, T_I2, T_N2, T_I3, T_G2, M_DOWN, N_GO, TAG };
void sprite(int i, float x, float y);
bool shapeInit(void);
bool shapeMat(const char *path);
void shapeExit(void);
void writeMark(float x, float y, float kx, float ky); // el lapiz y la flecha de arriba: ese numero se puede escribir
void rect(float x, float y, float w, float h, u32 c);
void rrect(float x, float y, float w, float h, float r, u32 c);
void outline(float x, float y, float w, float h, float r, float t, u32 line, u32 fill);
void disc(float cx, float cy, float r, u32 c);
void line(float x0, float y0, float x1, float y1, float t, u32 c);
void oval(float cx, float cy, float rx, float ry, u32 c);
void softBox(float x, float y, float w, float h, float r, u32 c); // repasa los lados rectos de un boton girado, para que no salgan dientes
void tri(float x0, float y0, float x1, float y1, float x2, float y2, u32 c); // con los bordes suaves; solo colores opacos
void flatTri(float x0, float y0, u32 c0, float x1, float y1, u32 c1, float x2, float y2, u32 c2);
enum { C2D_QUADS = 16384 }; // las piezas que caben en un cuadro
void tri3(float x0, float y0, u32 c0, float x1, float y1, u32 c1, float x2, float y2, u32 c2);

// ---------- Animacion ----------
extern int tick, sa; // cuadros desde que se abrio la app y desde que se entro en la pantalla
extern bool moving; // algo se mueve: hay que dibujar tambien el cuadro siguiente
extern int tT; // cambio de pantalla en marcha; 0 = quieto
extern float vx, hy, fy; // desplazamiento de la hoja, de la cabecera y del pie al cambiar de pantalla
float clamp01(float t);
float drop(float t); // lo que pesa arranca lento y cae rapido
float ease(float t);
float back(float t); // se pasa un poco y vuelve
u32 mix(u32 a, u32 b, float t);
u32 pulse(u32 a, u32 b);
void bodyView(void);
// Una franja del fondo.
void ground(C2D_SpriteSheet sh, float y0, float y1);
// Marco de lo elegido: se desliza de un sitio a otro.
void focus(float x, float y, float w, float h, float r);

// ---------- Entrada ----------
typedef struct { u32 down, rep, held; bool tap, touching, release; int x, y, frames, side, sideT; } Input; // side: izquierda (-1) o derecha (1), y los cuadros que lleva pulsada
extern Input in;
bool hit(float x, float y, float w, float h);
extern bool tapHit, repHit; // en este cuadro se ha tocado algo que responde
bool tap(float x, float y, float w, float h);
bool tapRep(float x, float y, float w, float h);
// El peso, al mantener pulsado, acelera: 10, 15 y 20 pasos por segundo.
bool faster(int frames);
bool tapHold(float x, float y, float w, float h);
// Tarjeta de papel con borde y sombra dura. Las que son botones se hunden al tocarlas.
float card(float x, float y, float w, float h, float r, float sh, u32 fill, u32 edge);
extern u32 btnKey; // tecla que tambien hunde el proximo boton
float button(float x, float y, float w, float h, float r, u32 fill, u32 edge);
// Boton de confirmar: apagado y plano mientras no responde.
float confirmButton(bool on, float x, float y, float w, float h, float r, u32 fill, u32 edge);
// Cada entreno tiene su color.
u32 plateC(int i);
u32 plateE(int i);
float plate(int i, float x, float y, float w, float h);
typedef struct { const char *key, *label; u32 bit; } Hint;
// Pie con los botones. Tambien se pueden tocar: devuelve la tecla tocada.
u32 footer(const Hint *h, int n);

// ---------- Discos, mancuernas y medallas ----------
u32 discColor(int i); // los de competicion; los dos pequeños, propios
u32 discText(int i);
void discFront(float x, float y, float r, int i, int f); // de frente, con sus kilos
// Disco visto de canto.
void slab(float x, float cy, float h, int i);
void drawBar(float cx, float cy, float half, const int n[NDISC]);
void drawStack(float cx, float cy, int w);
// Rangos de las mancuernas: bronce hasta 10 kg, plata hasta 30 y oro hasta 50.
extern const Text RANK[3];
u32 rankC(int i);
u32 rankE(int i);
int medalRank(int points);
// Medalla del resumen: los puntos del entreno. z: tamano, para que caiga de golpe.
void medal(float cx, float cy, int points, float z);
void dumbbell(float cx, float bottom, int w);
// Balanza con una mancuerna por mano, dentro de una pizarra de 220x116. last: marca anterior, 0 si no hay.
void drawBalance(float x, float y, int w, int last);
void thousands(char b[24], double v);
const char *discsText(const Pins *p, int pin, char *b, size_t n); // 6×25+15: solo en pantalla

// ---------- Botones pequeños ----------
// Boton pequeño con su tecla, para lo que no cabe abajo.
float keyW(const char *key);
void keyTag(float cx, float cy, const char *key, bool onColor); // la letra de un boton: pastilla granate, o blanca sobre un color
void keyText(int f, float cx, float y, u32 col, const char *s, const char *key, bool onColor); // texto de un boton grande y su tecla detras
float arrowButton(float x, float y, float w, float h, float s, bool right, bool on); // sin on, apagado y en su sitio
bool chip(float x, float y, float w, const char *key, const char *label);
bool pick(float x, float y, float w, bool on, const char *label);

// ---------- Cabecera ----------
enum { HB_TIMER = 1, HB_NAME = 2, HB_BATTERY = 4, HB_WHO = 8 }; // reloj del entreno, nombre del perfil, bateria, y el nombre solo si hay mas de un perfil
void headBar(const char *left, const char *mid, const char *right, int with);
void timerTag(float right, float y);
void nameTag(float cx, float y, float max); // el nombre del perfil abierto, en su color
extern u8 battery;
long long now(void); // hora local de la consola

// ---------- Entrenador (main.c) ----------
void mascot(float x, float y);
void mascotReact(float x, float y, bool ok, int f); // celebra o niega con la cabeza; f: cuadros desde el acierto o el fallo. Luego, como mascot
void bubble(void);
enum { SAY_QUOTE, SAY_TIP, SAY_FACT }; // frase suelta, consejo o dato
void speak(int kind, const char *fmt, ...); // caben tres renglones: unas 80 letras

// ---------- Para las pantallas en su propio archivo ----------
void animate(void);              // pide otro cuadro
void cue(Sfx s, float pitch);    // el sonido de lo que se acaba de hacer, solo en la pantalla de abajo. Sin el, se deduce como siempre
extern int cueT;                 // lo lee feedback: cuadro, sonido y tono del ultimo cue
extern Sfx cueS;
extern float cueP;

// ---------- Piezas de las pantallas nuevas ----------
// Parrafo de letra f con renglones de como mucho w. y: arriba del primero; lh: de renglon a renglon. Devuelve cuantos salen.
int textWrap(int f, float x, float y, int al, u32 col, const char *s, float w, float lh);
int text2(int f, float x, float y, int al, u32 col, const char *s, float w, float lh); // hasta dos renglones, partido por palabras; dice cuantos
void textMore(int f, float x, float y, u32 col, const char *s, int more, float max); // «nombre +3»: si no cabe se corta el nombre, nunca el +3
int textLines(int f, const char *s, float w); // cuantos renglones ocuparia, sin dibujarlo
// Barra que se arrastra, de lo a hi con paradas cada step. true si *v ha cambiado. sel: elegida, y la mueven izquierda y derecha.
bool slider(float x, float y, float w, int *v, int lo, int hi, int step, bool sel);

// Lista que corre: cruceta, lapiz con inercia y toque al levantar. sel: la elegida; desde lo (0, o -1 si encima hay algo que elegir).
typedef struct { float y, v; int sel, py, moved; bool drag, follow; } List;
int listStep(List *l, int n, int lo, float rowH, float y0, float y1); // la fila tocada, o -1
void listGo(List *l, int sel);     // elegida desde fuera: la lista va a ella
void listBar(const List *l, int n, float rowH, float y0, float y1);
void coachIn(float cx, float y, float h); // el entrenador quieto, de alto h: donde un ejercicio no tiene dibujo
void stripe(float y0, float y1);   // fondo por encima de las filas que asoman, en la pantalla de abajo
