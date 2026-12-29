// Un jugador para cada juego nuevo; se compila cuatro veces, con -DBOT=1..4, porque los juegos repiten nombres.
#include <assert.h>
#include "../source/juego.h"
extern void frame(u32 keys), touch(int x, int y), lift(void);
extern const GameView *gameNow(void);
#if BOT == 1
#include "../source/j_quiz.c"
int botQuiz(int each, int wait_) { // acierta "each" de cada diez
    int hits = 0, seen = 0;
    char was[160] = "";
    while (gameOn() && gameNow()->step == GS_PLAY) {
        if (read) { assert(q.why[0]); frame(since > MINREAD + 5 ? KEY_A : 0); continue; }
        if (strcmp(was, q.text)) { strcpy(was, q.text); seen++; }
        assert(q.n >= 2 && q.n <= 4 && q.right < q.n && q.text[0] && !strstr(q.text, "%"));
        for (int i = 0; i < q.n; i++) { assert(q.opt[i][0]); for (int k = 0; k < i; k++) assert(strcmp(q.opt[i], q.opt[k])); }
        for (int f = 0; f < wait_ && gameNow()->step == GS_PLAY; f++) frame(0);
        if (gameNow()->step != GS_PLAY) break;
        int go = gameRnd(10) < each ? q.right : (q.right + 1) % q.n;
        while (sel != go) frame(two() ? KEY_RIGHT : KEY_DOWN);
        hits += go == q.right;
        frame(KEY_A);
    }
    return hits;
}
void showYou(void) { for (int k = 0; k < KINDS - 1; k++) for (int t = 0; t < 60; t++) { Ask a = {0}; if (ask(&a, k, gameRnd(exerciseCount()))) { printf("  %s", a.text); for (int i = 0; i < a.n; i++) printf(" | %s", a.opt[i]); printf(" -> %s\n", a.why); break; } } }
#elif BOT == 2
#include "../source/j_musculo.c"
int botMuscle(int each, int wait_, bool pen, bool clue) {
    while (gameNow()->step == GS_PLAY) {
        if (show) { frame(0); continue; }
        for (int f = 0; f < wait_ && gameNow()->step == GS_PLAY; f++) frame(0);
        if (gameNow()->step != GS_PLAY) break;
        int m = catalog[card_].muscle;
        assert(AT[m].view);
        if (clue) { frame(KEY_X); if (gameNow()->step != GS_PLAY) break; assert(can(m) && __builtin_popcount(maybe) == 3); }
        if (gameRnd(10) >= each) do m = gameRnd(N); while (!can(m) || m == catalog[card_].muscle);
        if (pen) {
            int k = AT[m].view >> 1;
            touch(cx(AT[m].view == 3 ? 0 : k) + AT[m].x * SC, 9 + (AT[m].y + 1) * SC);
            assert(sel == m);
            lift();
        } else { int turns = 0; do { frame(KEY_RIGHT); assert(++turns < 20); } while (sel != m && gameNow()->step == GS_PLAY); if (gameNow()->step == GS_PLAY) frame(KEY_A); }
    }
    return asked;
}
#elif BOT == 3
#include "../source/j_circuito.c"
int botCircuit(int failAt, int pace) { // falla en la vuelta failAt; -1, nunca
    int backs = 0;
    while (gameNow()->step == GS_PLAY) {
        if (st != PLAYING) { frame(0); continue; }
        if (!at) backs += backwards;
        for (int f = 0; f < pace && gameNow()->step == GS_PLAY; f++) frame(0);
        if (gameNow()->step == GS_PLAY) frame(KEYS[good_ == failAt ? (want() + 1) % 4 : want()]);
    }
    assert(lives >= 0 && len <= MOST);
    return good_ * 10 + backs;
}
#else
#include "../source/j_comedor.c"
int botFood(int each, int wait_, bool pen) {
    while (gameNow()->step == GS_PLAY) {
        for (int f = 0; f < wait_ && gameNow()->step == GS_PLAY; f++) frame(0);
        if (gameNow()->step != GS_PLAY) break;
        assert(now_ >= 0 && now_ < nFoods);
        int t = foods[now_].tray;
        if (gameRnd(10) >= each) do t = gameRnd(4); while (t == foods[now_].tray || t == foods[now_].also);
        if (pen && px < 300 && px > -80) { float x, y; box(t, &x, &y); int was = dealt, w = now_; touch((int)px + 20, 30); assert(carrying); touch(x + 60, y + 30); assert(now_ == w); lift(); assert(dealt != was); }
        else frame(KEYS[t]);
    }
    return right_;
}
#endif
