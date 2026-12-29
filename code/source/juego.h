// Base de los minijuegos: explicacion, cuenta atras, pausa, resultado, records y el Arcade.
// Cada juego va en su j_<codigo>.c y no guarda nada en la SD ni cambia de pantalla.
#pragma once
#include "preguntas.h"
#include "personaje.h"
#include <3ds.h>
#ifndef ACT
#define ACT
typedef struct { int what, i, v; } Act; // what: 0, nada
#endif

typedef enum { G_ACTION, G_HEAD, G_QUIZ, G_RHYTHM } GameKind; // decide el tema de musica y el color
typedef struct { u32 seed; int level, frames, players; bool rest, exam; } GameIn; // frames: lo que puede durar en total, a 60 por segundo
typedef enum { EP_FORCE, EP_RHYTHM, EP_MATH, EP_MEMORY, EP_KNOW, NEP } ExamPart;
typedef struct { int points, medal; } GameOut; // points: 0 a 100; medal: 0 ninguna, 1 bronce, 2 plata, 3 oro
typedef struct {
    const char *id;      // para los records: no cambia nunca
    Text name, how;      // nombre, y en una frase como se juega
    GameKind kind;
    int minSecs, maxSecs, maxPlayers;
    bool (*enter)(const GameIn *g);     // prepara todo; false si falta memoria
    bool (*update)(void);               // una vez por cuadro; false cuando acaba. Las teclas y los toques se miran aqui
    void (*top)(void), (*bottom)(void); // solo dibujan. Tambien durante la cuenta atras, antes del primer update
    GameOut (*result)(void);            // solo si ha llegado al final
    void (*leave)(void);                // se llama siempre, tambien si se corta
    bool (*ready)(void);                // NULL: siempre se puede. Si no, dice si ya hay datos para jugar...
    Text notYet;                        // ...y esto es lo que se enseña mientras no
    ExamPart part;                      // que mide en el examen
    int par;                            // puntos que en 20 segundos son un 100 en el examen; 0, no sale en el
    bool (*quiet)(void);                // NULL: nunca. Si no, dice si ahora hay que callar la musica
    bool fair;                          // los puntos ya van en proporcion al tiempo: en un descanso corto no se piden menos
} Game;
extern const Game *const games[]; // en el orden del Arcade
extern const int nGames;
// Varias personas en la misma partida (GameIn.players > 1). La fiesta pone quienes son; el juego, como han quedado
extern const char *gameName[6];
extern Who gameWho[6];
extern int gameScore[6], gameDone[6]; // para el podio: mas es mejor; y lo que se enseña al lado del nombre

// ---------- Para los juegos ----------
u32 gameRand(void);         // todo el azar sale de aqui
int gameRnd(int n);         // de 0 a n - 1
int medalOf(int points, int bronze, int silver, int gold); // lo que se pide con el tiempo entero: en un descanso corto baja solo
int gameSecs(const Game *g, int secs); // lo que se dice que dura: en las de preguntas, el minuto para pensar
// Lo que se recuerda de cada pregunta. La base lo guarda al salir del juego.
int quizLast(const char *id, bool *ok); // dia en que salio por ultima vez; 0, nunca
void quizMark(const char *id, bool ok);

// ---------- La partida (juego.c) ----------
typedef enum { GS_NONE, GS_INTRO, GS_COUNT, GS_PLAY, GS_PAUSE, GS_RESULT } GameStep;
enum { GAME_COUNT = 180, GAME_AGAIN = 60, GAME_CALM = 30 }; // cuadros del 3, 2, 1; los de la cuenta al repetir; y los que el resultado no hace caso, por si se seguia pulsando
typedef enum { GA_NADA, GA_EMPEZAR /*tambien «Otra vez» y saltar la cuenta*/, GA_PAUSA, GA_SEGUIR, GA_OTRO /*v: -1, 1; solo en la explicacion*/, GA_SALIR } GaWhat;
typedef struct { int best, medal; } GameBest; // best: -1, sin jugar
typedef struct {
    const Game *g;
    GameStep step;
    int age;               // cuadros desde que empezo este paso
    int secs;              // lo que durara como mucho
    GameOut out;           // GS_RESULT
    GameBest was;          // el record de antes
    bool record, first;    // GS_RESULT: lo ha superado; es la primera vez que se juega
    bool rest;             // se ha entrado desde el descanso
    bool noRoom;           // GS_INTRO: no habia memoria para empezar
    bool late;             // en el descanso: ya no da tiempo a otra partida; GA_EMPEZAR vuelve al descanso
    bool party;            // es el turno de alguien en la fiesta: ni record ni «Otro juego»
    bool exam;             // es una prueba del examen: ni record ni «Otro juego»
    bool notYet;           // GS_INTRO: aun no se puede jugar; g->notYet dice por que
} GameView;
extern int gameToday;      // lo pone main.c
extern u32 gameSeed;       // 0: al azar
GameView gameView(void);
void gamesLoad(void);      // records y preguntas del perfil abierto
void gamesForget(void);    // se abre otro perfil, o los datos son otros: lo de memoria ya no vale, y no se puede guardar encima
bool gamesDirty(void);
bool gamesSave(void);      // false: no se ha podido
GameBest gameBest(const char *id);
void gameOpen(int i, int frames, bool rest); // frames: 0, lo que dure el juego
void gameRoom(int frames); // en el descanso, lo que queda ahora: "Otra vez" ya no tiene lo de antes
int gameAny(int frames);    // uno al azar que quepa en ese rato; -1, ninguno
void gameDo(Act a);
void gameTick(void);       // un cuadro
void gamePause(void);      // tapa, HOME o START
void gameStop(void);       // se corta: ni nota ni record
bool gameOn(void);         // con una partida a medias

// ---------- El examen (examen.c) ----------
// Cinco pruebas de 20 segundos, una de cada cosa, y la nota en kilos. Entre medias se juega en GAME, como siempre.
enum { EXAM_SECS = 20 };
typedef enum { ES_NONE, ES_INTRO, ES_NEXT /*la que viene; sigue sola*/, ES_PLAY, ES_RESULT } ExamStep;
typedef struct {
    ExamStep step;
    int age;          // cuadros en este paso
    int at, n;        // por que prueba va y cuantas son
    ExamPart order[NEP]; // cual es cada una
    const Game *g;    // la que toca
    int part[NEP];    // 0 a 100; -1, sin hacer
    int kg;           // ES_RESULT: la nota, en kilos enteros
    int best;         // la mejor de antes; -1, ninguna
    bool record;
    int strong, weak; // ES_RESULT: ExamPart
    Text title;       // ES_RESULT: que eres
} ExamView;
typedef enum { EA_NADA, EA_EMPEZAR /*empezar, seguir u otra vez*/, EA_SALIR } EaWhat;
ExamView examView(void);
void examOpen(void);
void examDo(Act a);
void examTick(void);           // un cuadro, tambien mientras se juega
void gameExam(int i);          // para examen.c: empieza esa prueba
void gameShared(int i, int n);    // para fiesta.c: ese juego con n personas a la vez, sin guardar nada
bool gameQuiet(void);            // la musica tiene que callar
void gameParty(int i, int secs); // para fiesta.c: empieza ese juego, con ese tiempo y sin guardar nada
bool gameKeep(const char *id, int points, int medal); // guarda si es la mejor; true si supera a otra
// En p_examen.c. Mientras ES_PLAY no se llaman: esta la pantalla del juego
void pExamTop(const ExamView *v);
Act pExamBottom(const ExamView *v);

// ---------- La fiesta (fiesta.c): varias personas en la misma consola. No guarda nada ----------
// Tira y afloja, dos a la vez; Relevos, de 2 a 6 por turnos; Torre de discos, de 2 a 6 en la misma torre, y Pausa a ciegas, dos a la vez. Al final, el podio.
typedef enum { PA_NONE, PA_PICK /*quien juega*/, PA_HOW /*como se juega entre varios*/, PA_TURN /*le toca a...*/, PA_PLAY /*se ve GAME*/, PA_TUG, PA_PODIUM } PartyStep;
PartyStep partyStep(void);
void partyOpen(void);
void partyTick(void);          // un cuadro, tambien mientras se juega
void partyPause(void);         // tapa o HOME
void pPartyTop(void);          // mientras PA_PLAY no se llaman: esta la pantalla del juego
void pPartyBottom(void);
bool partyMoves(void);         // hay que dibujar todos los cuadros

void award(float cx, float cy, int medal, int points, float z); // la medalla, con los puntos dentro; en p_arcade.c
void misses(int n, int of); // los fallos, arriba a la derecha de la pantalla de arriba: lleno, uno gastado
void star(float x, float y, float z, bool on);

// ---------- Pantallas, en p_arcade.c ----------
// ARCADE (rank 2), desde Inicio
typedef enum { AR_NADA, AR_JUGAR /*i*/, AR_ATRAS, AR_EXAMEN, AR_PERSONAJE, AR_FIESTA } ArWhat;
typedef struct { const GameBest *best; int medals; } ArcadeView; // best: uno por juego, como games[]
void pArcadeEnter(int sel);
void pArcadeTop(const ArcadeView *v);
Act pArcadeBottom(const ArcadeView *v);
// GAME (rank 7): explicacion, cuenta atras, pausa y resultado. En GS_COUNT va encima de lo que dibuja el juego; en GS_PLAY no se llama
void pGameTop(const GameView *v);
Act pGameBottom(const GameView *v);
// Cabecera de los juegos: reloj, nombre y lo que se ponga a la derecha (puntos, racha)
void gameHead(int secs, const char *name, const char *right);
// Pie de los juegos: un boton propio, o NULL, y START para la pausa, que tambien vale con el lapiz. En p_arcade.c.
void gameFoot(const char *key, const char *label);
void gameSay(const char *s, u32 color, int age); // aviso en la franja amarilla; age: cuadros desde que sale
