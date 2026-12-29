// El examen: cinco pruebas de 20 segundos, de cinco cosas distintas, y la nota en kilos. Cada prueba es un juego del Arcade.
#include "juego.h"
#include "core.h"
#include <string.h>
enum { NEXT_FOR = 150, SEE_FOR = 150 }; // cuadros que se ve cada prueba antes de empezar sola; y los que el resultado no hace caso, hasta que la barra esta arriba
static ExamView e;
static int game[NEP];    // que juego toca en cada una
static void step(ExamStep s) { e.step = s; e.age = 0; }
static int kilos(int note) { return 20 + (note * 180 + 250) / 500 * 5; } // de 20 a 200, de cinco en cinco
ExamView examView(void) { return e; }

static void deal(void) { // un juego al azar de cada cosa
    static int was[NEP] = {-1, -1, -1, -1, -1};
    static u32 r;
    if (!r) r = gameSeed ? gameSeed : (u32)osGetTime() | 1;
    e.n = 0;
    for (int p = 0; p < NEP; p++) {
        int pick = -1, n = 0, last = -1;
        for (int i = 0; i < nGames; i++) {
            const Game *g = games[i];
            if (!g->par || (int)g->part != p || (g->ready && !g->ready())) continue;
            if (i == was[p]) { last = i; continue; }
            r = r * 1664525u + 1013904223u;
            if ((r >> 16) % ++n == 0) pick = i;
        }
        if (pick < 0) pick = last;
        e.part[p] = -1;
        if (pick < 0) continue;
        was[p] = pick;
        game[e.n] = pick;
        e.order[e.n++] = p;
    }
}
void examOpen(void) {
    memset(&e, 0, sizeof e);
    int best = gameBest("examen").best;
    e.best = best < 0 ? -1 : kilos(best);
    deal();
    step(ES_INTRO);
}
static void next(void) { e.g = games[game[e.at]]; step(ES_NEXT); }
static void grade(void) {
    static const Text WHAT[NEP] = {TX_EX_TORO, TX_EX_PULMON, TX_EX_POLEA, TX_EX_ELEFANTE, TX_EX_RATON};
    int sum = 0;
    e.strong = e.weak = e.order[0];
    for (int i = 0; i < e.n; i++) {
        int p = e.order[i];
        sum += e.part[p];
        if (e.part[p] > e.part[e.strong]) e.strong = p;
        if (e.part[p] <= e.part[e.weak]) e.weak = p;
    }
    int note = e.n ? sum / e.n : 0;
    e.kg = kilos(note);
    e.title = note < 25 ? TX_EX_CALENTANDO : WHAT[e.strong];
    e.record = gameKeep("examen", note, medalOf(note, 35, 60, 80));
    step(ES_RESULT);
}
void examDo(Act a) {
    if (e.step == ES_RESULT && e.age < SEE_FOR) return;
    if (a.what == EA_SALIR) step(ES_NONE);
    else if (a.what == EA_EMPEZAR) {
        if (e.step == ES_INTRO) next();
        else if (e.step == ES_NEXT && e.age > 15) { step(ES_PLAY); gameExam(game[e.at]); }
        else if (e.step == ES_RESULT) { examOpen(); next(); }
    }
}
void examTick(void) {
    e.age++;
    if (e.step == ES_NEXT && e.age >= NEXT_FOR) examDo((Act){EA_EMPEZAR});
    if (e.step != ES_PLAY) return;
    GameView v = gameView();
    if (v.step == GS_NONE || v.step == GS_INTRO) { gameStop(); step(ES_NONE); } // ha salido, o no habia memoria
    else if (v.step == GS_RESULT) {
        int n = v.out.points * 100 / v.g->par;
        e.part[e.order[e.at]] = n > 100 ? 100 : n;
        gameStop();
        if (++e.at < e.n) next(); else grade();
    }
}
