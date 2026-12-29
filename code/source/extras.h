// «Durante el dia»: ejercicios sueltos que se apuntan con un toque en el diario. extras.c lleva la cuenta (se prueba en PC); p_extras.c dibuja.
#pragma once
#include "ejercicios.h"
#define NQUICK 11
typedef enum { XU_REPS, XU_SECS, XU_MIN, XU_SIDE /*reps por lado*/ } XUnit;
const char *extraName(const char *code);        // en el idioma de la app
const char *extraHow(const char *code);         // como se hace, en una frase
XUnit extraUnit(const char *code);
int extraTouch(const char *code);               // lo que suma un toque
bool extraMobility(const char *code);           // de los suaves: ni caminar ni con ficha en el catalogo
bool extraWalk(const char *code);
char *extraAmt(const char *code, int total, bool brief, char b[32]); // "30", "1:15", "10 min", "3 por lado"; brief: sin «por lado»
// La botonera: los once de siempre, los mas usados primero. Uno del catalogo ocupa el sitio del menos usado que tambien este en el.
extern char quick[NQUICK][6];
void quickOrder(void);
int quickAdd(const char *code);                 // en que boton queda; -1, en ninguno
int extrasOn(int day, const Extra *out[], int max); // de lo ultimo tocado a lo primero; devuelve cuantos hay
void extraLine(int day, int max, char *b, size_t n); // "Cuello 6 por lado, Flexiones 30 y 3 mas"
bool extraAdd(int day, const char *code);       // un toque
bool extraUndo(int day);                        // quita el ultimo toque de esta visita; false si no hay
bool extraCanUndo(int day);
const char *extraUndone(void);                  // de cual era
void extraForget(void);                         // al cambiar de perfil o entrar: ya no se deshace
const char *extraCode(const char *key);           // el codigo de lo apuntado de ese ejercicio; NULL si no hay nada
bool extraFix(int day, const char *code, int dir); // de 1 en 1; los segundos, de 5 en 5. dir 0: quitar

// ---------- La pestaña del diario (p_extras.c) ----------
typedef enum { XA_NADA, XA_OTRO, XA_ATRAS, XA_DIA /*v: -1, 1*/, XA_TAB /*v: -1 la de la izquierda, 1 la siguiente*/ } XWhat;
typedef struct { int what, v; } XAct;
extern bool xEdit;                              // corrigiendo: las pestañas no se tocan
void pExtraEnter(void);
void pExtraPick(const char *code);              // elegido en el catalogo: se queda señalado
void pExtraTop(int day);
XAct pExtraBottom(int day);
// ---------- Progreso (p_extras.c), dentro de su tarjeta ----------
void extraIcon(float x, float y);               // las dos barritas de la lista
char *extraLast(const char *code, int today, char b[48]);
void pProgBars(const char *code, int today);
void pProgBoth(const char *code, int today, SetRec **h, const int *val, int n, const char *best, void (*tag)(int v, char b[24]));
