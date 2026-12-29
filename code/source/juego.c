#include "juego.h"
#include "core.h"
#include <math.h>
#include <stdio.h>
#include <stdlib.h>
#include <string.h>

extern const Game gamePullup, gamePushup, gamePlank, gameRope, gameZone, gameCrazy, gameBarbell, gameMuscle, gameCircuit, gameFood, gameMyth, gameOdd, gameBurn, gameYou, gameTower, gameBlind;
const Game *const games[] = {&gamePullup, &gamePushup, &gamePlank, &gameRope, &gameZone, &gameCrazy, &gameBarbell, &gameMuscle, &gameCircuit, &gameFood, &gameMyth, &gameOdd, &gameBurn, &gameYou, &gameTower, &gameBlind};
const int nGames = sizeof games / sizeof *games;

int gameToday;
const char *gameName[6];
Who gameWho[6];
int gameScore[6], gameDone[6];
static int players = 1;
u32 gameSeed;
static u32 rnd = 1;
u32 gameRand(void) { rnd ^= rnd << 13; rnd ^= rnd >> 17; rnd ^= rnd << 5; return rnd; }
int gameRnd(int n) { return n > 0 ? gameRand() / 7 % n : 0; }
static float ease_ = 1; // en un descanso corto se piden menos puntos
int medalOf(int p, int bronze, int silver, int gold) { return p >= gold * ease_ ? 3 : p >= silver * ease_ ? 2 : p >= bronze * ease_ ? 1 : 0; }

// ---------- Lo guardado: juegos.csv y preguntas.csv, en cada perfil ----------
// Una linea por juego con lo mejor que se ha hecho. Las que no se conocen (de otra version) se conservan.
typedef struct { char id[16]; int day, points, medal; } Rec;
typedef struct { char id[16]; int day; bool ok; } Asked;
enum { MAX_REC = 64, MAX_ASKED = 512 };
static Rec rec[MAX_REC];
static Asked asked[MAX_ASKED];
static int nRec, nAsked;
static bool recDirty, askedDirty;

static bool cells(char *l, char *f[], int n) {
    for (int i = 0; i < n; i++) {
        f[i] = l;
        l += strcspn(l, ";,\t\r");
        if (*l) *l++ = 0;
        if (!*f[i]) return false;
    }
    return true;
}
static int dayOf(const char *s) { int y, m, d; return sscanf(s, "%d-%d-%d", &y, &m, &d) == 3 && y > 2000 && y < 2101 && m > 0 && m < 13 && d > 0 && d < 32 ? dayFromCivil(y, m, d) : 0; }
static Rec *recOf(const char *id) { for (int i = 0; i < nRec; i++) if (!strcmp(rec[i].id, id)) return &rec[i]; return NULL; }
static Asked *askedOf(const char *id) { for (int i = 0; i < nAsked; i++) if (!strcmp(asked[i].id, id)) return &asked[i]; return NULL; }
void gamesForget(void) {
    nRec = nAsked = 0;
    recDirty = askedDirty = false;
}
void gamesLoad(void) {
    gamesForget();
    char *t = dataText("juegos.csv"), *f[4], *save;
    for (char *l = t ? strtok_r(t, "\n", &save) : NULL; l; l = strtok_r(NULL, "\n", &save)) {
        if (!cells(l, f, 4) || !dayOf(f[1]) || strlen(f[0]) > 15) continue;
        int points = atoi(f[2]), medal = atoi(f[3]);
        if (points < 0 || points > 100 || medal < 0 || medal > 3) continue;
        Rec *r = recOf(f[0]);
        if (!r && nRec == MAX_REC) break;
        if (!r) { r = &rec[nRec++]; memset(r, 0, sizeof *r); strcpy(r->id, f[0]); r->points = -1; }
        if (medal > r->medal) r->medal = medal;
        if (points > r->points) { r->points = points; r->day = dayOf(f[1]); }
    }
    free(t);
    t = dataText("preguntas.csv");
    for (char *l = t ? strtok_r(t, "\n", &save) : NULL; l; l = strtok_r(NULL, "\n", &save)) {
        if (!cells(l, f, 3) || !dayOf(f[1]) || strlen(f[0]) > 15) continue;
        Asked *a = askedOf(f[0]);
        if (!a && nAsked == MAX_ASKED) break;
        if (!a) { a = &asked[nAsked++]; strcpy(a->id, f[0]); }
        a->day = dayOf(f[1]);
        a->ok = atoi(f[2]);
    }
    free(t);
}
static int dated(char *b, size_t n, int day) { int y, m, d; civilFromDay(day, &y, &m, &d); return snprintf(b, n, "%04d-%02d-%02d", y, m, d); }
bool gamesSave(void) {
    bool ok = true;
    char day[16];
    if (!recDirty && !askedDirty) return true;
    size_t max = 64 + 64 * MAX_ASKED;
    char *b = malloc(max);
    if (!b) return false;
    if (recDirty) {
        int n = sprintf(b, "juego;fecha;puntos;medalla\n");
        for (int i = 0; i < nRec; i++) { dated(day, sizeof day, rec[i].day); n += snprintf(b + n, max - n, "%s;%s;%d;%d\n", rec[i].id, day, rec[i].points, rec[i].medal); }
        if (dataSave("juegos.csv", b)) recDirty = false; else ok = false;
    }
    if (askedDirty) {
        int n = sprintf(b, "pregunta;fecha;acierto\n");
        for (int i = 0; i < nAsked; i++) { dated(day, sizeof day, asked[i].day); n += snprintf(b + n, max - n, "%s;%s;%d\n", asked[i].id, day, asked[i].ok); }
        if (dataSave("preguntas.csv", b)) askedDirty = false; else ok = false;
    }
    free(b);
    return ok;
}
bool gamesDirty(void) { return (recDirty || askedDirty) && !dataLost; }
GameBest gameBest(const char *id) { const Rec *r = recOf(id); return r ? (GameBest){r->points, r->medal} : (GameBest){-1, 0}; }
int quizLast(const char *id, bool *ok) { const Asked *a = askedOf(id); if (ok) *ok = a && a->ok; return a ? a->day : 0; }
void quizMark(const char *id, bool ok) {
    Asked *a = askedOf(id);
    if (!a && nAsked == MAX_ASKED) return;
    if (!a) { a = &asked[nAsked++]; snprintf(a->id, sizeof a->id, "%s", id); }
    a->day = gameToday;
    a->ok = ok;
    askedDirty = true;
}

// ---------- La partida ----------
static GameView v;
static int at, limit;  // que juego y cuantos cuadros hay; limit 0: los suyos
static bool entered;
static void step(GameStep s) { v.step = s; v.age = 0; }
GameView gameView(void) { return v; }
bool gameOn(void) { return entered; }
static int most(void) { int f = v.g->maxSecs * 60; return limit && limit < f ? limit : f; }
static bool fits(int i) { return !limit || (games[i]->minSecs * 60 <= limit && (!games[i]->ready || games[i]->ready())); }
int gameSecs(const Game *g, int secs) { return g->kind == G_QUIZ && secs > 60 ? 60 : secs; }
static void out(void) {
    if (entered) v.g->leave();
    entered = false;
}
static void open(int i) {
    out();
    at = i;
    v = (GameView){.g = games[i], .rest = v.rest, .was = gameBest(games[i]->id), .step = GS_INTRO};
    v.secs = gameSecs(v.g, most() / 60);
    v.notYet = v.g->ready && !v.g->ready();
}
void gameOpen(int i, int frames, bool rest) {
    out();
    players = 1;
    limit = frames;
    v.rest = rest;
    open(i);
}
void gameRoom(int frames) {
    if (!v.g || !v.rest || v.step == GS_PLAY || v.step == GS_COUNT) return;
    limit = frames;
    v.late = v.g->minSecs * 60 > frames;
    if (v.step == GS_INTRO) v.secs = gameSecs(v.g, most() / 60);
}
int gameAny(int frames) { // no repite el ultimo si hay otro
    static int was = -1;
    static u32 r;
    int n = 0, pick = -1, old = limit;
    if (!r) r = gameSeed ? gameSeed : (u32)osGetTime() | 1;
    limit = frames;
    for (int i = 0; i < nGames; i++) if (i != was && fits(i)) { r = r * 1664525u + 1013904223u; if ((r >> 16) % ++n == 0) pick = i; }
    if (pick < 0 && was >= 0 && fits(was)) pick = was;
    limit = old;
    if (pick >= 0) was = pick;
    return pick;
}
static void start(void) {
    out();
    if (v.late) { gameStop(); return; }
    if (v.notYet) return;
    rnd = gameSeed ? gameSeed : (u32)osGetTime() * 2654435761u;
    if (!rnd) rnd = 1;
    v.was = gameBest(v.g->id);
    v.record = v.first = false;
    int full = (v.g->kind == G_QUIZ ? 80 : v.g->maxSecs) * 60; // en las de preguntas, lo que se suele tardar leyendo las respuestas
    ease_ = !v.exam && !v.g->fair && most() < full ? fmaxf(0.3f, most() / (float)full) : 1;
    GameIn in = {.seed = rnd, .level = 1, .frames = most(), .players = players, .rest = v.rest, .exam = v.exam};
    entered = v.g->enter(&in);
    v.noRoom = !entered;
    if (!entered) v.g->leave();
    step(entered ? GS_COUNT : GS_INTRO);
}
bool gameKeep(const char *id, int points, int medal) {
    int was = gameBest(id).best;
    Rec *r = recOf(id);
    if (r && medal > r->medal) { r->medal = medal; recDirty = true; } // en un descanso corto se gana con menos puntos: la medalla se queda aunque no sea la mejor marca
    if (points <= was) return false;
    if (!r && nRec < MAX_REC) { r = &rec[nRec++]; memset(r, 0, sizeof *r); strcpy(r->id, id); }
    if (r) { r->day = gameToday; r->points = points; if (medal > r->medal) r->medal = medal; recDirty = true; }
    return was >= 0;
}
void gameExam(int i) {
    gameOpen(i, EXAM_SECS * 60, false);
    v.exam = true;
    start();
}
void gameParty(int i, int secs) {
    gameOpen(i, secs * 60, false);
    v.exam = v.party = true;
    start();
}
void gameShared(int i, int n) {
    gameOpen(i, 0, false);
    players = n;
    v.exam = v.party = true;
    start();
}
bool gameQuiet(void) { return v.step == GS_PLAY && v.g->quiet && v.g->quiet(); }
static void finish(void) {
    v.out = v.g->result();
    out();
    if (v.out.points < 0) v.out.points = 0;
    if (v.out.points > 100) v.out.points = 100;
    v.first = v.was.best < 0;
    v.record = !v.exam && gameKeep(v.g->id, v.out.points, v.out.medal);
    step(GS_RESULT);
}
void gameStop(void) { out(); step(GS_NONE); }
void gamePause(void) { if (v.step == GS_PLAY || v.step == GS_COUNT) step(GS_PAUSE); }
void gameDo(Act a) {
    if (v.step == GS_RESULT && v.age < GAME_CALM) return;
    if (a.what == GA_EMPEZAR) {
        if (v.step == GS_COUNT) step(GS_PLAY);
        else if (v.exam && !v.party && v.step == GS_PAUSE) { gameStop(); examOpen(); } // repetir solo una prueba no vale: se vuelve a empezar
        else if (v.step == GS_INTRO || v.step == GS_RESULT || v.step == GS_PAUSE) {
            bool again = v.step != GS_INTRO && !v.exam; // «Otra vez»: ya se sabe a que se juega
            start();
            if (again && v.step == GS_COUNT) v.age = GAME_COUNT - GAME_AGAIN;
        }
    } else if (a.what == GA_PAUSA) gamePause();
    else if (a.what == GA_SEGUIR && v.step == GS_PAUSE) step(GS_COUNT); // otra vez 3, 2, 1: da tiempo a colocarse
    else if (a.what == GA_OTRO && (v.step == GS_INTRO || v.step == GS_RESULT)) {
        for (int k = 1, i = at; k <= nGames; k++) if (fits(i = (i + (a.v < 0 ? nGames - 1 : 1)) % nGames)) { open(i); break; }
    } else if (a.what == GA_SALIR) gameStop();
}
void gameTick(void) {
    v.age++;
    if (v.step == GS_COUNT && v.age >= GAME_COUNT) step(GS_PLAY);
    else if (v.step == GS_PLAY && !v.g->update()) finish();
}
