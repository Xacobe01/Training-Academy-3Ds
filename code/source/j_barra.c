// Carga la barra: te piden un peso y pones los discos de un lado; el otro se copia solo.
#include "juego.h"
#include "ui.h"
enum { BAR = 2000, MAX_ON = 6, GOOD = 50, BAD = 90, PENALTY = 180 };
static int left, points, solved, hard, wrongs, target, cur;
static int have[NDISC], nHave;      // los que hay para poner en esta barra
static int fixed[NDISC], nFixed;    // los que ya venian puestos: no se quitan
static int on[MAX_ON], nOn;         // los puestos, en orden
static int good, bad, badBy;        // cuadros que queda de «bien» o de «faltan», y cuanto falta (menos: sobra) por lado

static int side(void) { int s = 0; for (int i = 0; i < NDISC; i++) s += fixed[i] * DISC[i]; for (int i = 0; i < nOn; i++) s += DISC[on[i]]; return s; }
static void next(void) {
    // en que barra entra cada disco: primero 20, 10 y 5; despues los de los picos
    static const struct { int kg, from; } IN[] = {{2500, 2}, {2000, 0}, {1500, 3}, {1000, 0}, {500, 0}, {250, 2}, {125, 4}};
    int old = target;
    nHave = nOn = nFixed = cur = 0;
    memset(fixed, 0, sizeof fixed);
    for (int i = 0; i < NDISC; i++) for (int k = 0; k < 7; k++) if (DISC[i] == IN[k].kg && hard >= IN[k].from) have[nHave++] = i;
    if (hard >= 5) for (int k = 0; k < 2; k++) { int g = gameRnd(nHave); memmove(have + g, have + g + 1, (--nHave - g) * sizeof *have); } // faltan dos tipos
    if (hard >= 6) { nFixed = 1 + gameRnd(2); for (int i = 0; i < nFixed; i++) fixed[have[gameRnd(nHave)]]++; }
    do {
        int n = hard < 1 ? 1 + gameRnd(2) : hard < 4 ? 2 + gameRnd(2) : 3 + gameRnd(2), s = 0;
        if (n > MAX_ON - nFixed) n = MAX_ON - nFixed;
        for (int i = 0; i < NDISC; i++) s += fixed[i] * DISC[i];
        for (int i = 0; i < n; i++) s += DISC[have[gameRnd(nHave)]];
        target = BAR + 2 * s;
    } while (target == old);
}
static bool enter(const GameIn *g) {
    left = g->frames;
    points = solved = wrongs = good = bad = target = 0;
    hard = g->level - 1;
    next();
    return true;
}
static void leave(void) {}
static GameOut result(void) { return (GameOut){points, medalOf(points, 21, 42, 63)}; }

// ---------- Donde va cada disco ----------
static float radius(int i) { return 21 + 13 * sqrtf(DISC[i] / 2500.0f); }
static void place(int k, float *x, float *y) {
    int first = nHave > 4 ? (nHave + 1) / 2 : nHave == 4 ? 4 : nHave, row = k >= first, n = row ? nHave - first : first, c = row ? k - first : k;
    float gap = n > 3 ? 74 : 94;
    *x = 160 + (c - (n - 1) / 2.0f) * gap;
    *y = nHave <= 4 ? 88 : row ? 131 : 59;
}
static void put(int k) {
    if (nOn + nFixed == MAX_ON) { cue(SFX_EDGE, 1); return; }
    on[nOn++] = have[k];
    cue(SFX_DISC, 0.72f + 0.107f * have[k]);
}
static void check(void) {
    badBy = (target - BAR) / 2 - side();
    if (!badBy) { good = GOOD; points = points > 93 ? 100 : points + 7; solved++; hard++; wrongs = 0; cue(SFX_SAVE, 1); }
    else {
        bad = BAD;
        left = left > PENALTY ? left - PENALTY : 0;
        if (++wrongs == 2) { wrongs = 0; if (hard) hard--; }
        cue(SFX_ERROR, 1);
    }
}
static bool update(void) {
    if (left <= 0 || (points >= 100 && !good)) return false;
    left--;
    if (bad) bad--;
    if (good) { if (!--good) next(); return true; }
    u32 k = in.down;
    if (in.rep & KEY_RIGHT) { cur = (cur + 1) % nHave; cue(SFX_MOVE, 1); }
    if (in.rep & KEY_LEFT) { cur = (cur + nHave - 1) % nHave; cue(SFX_MOVE, 1); }
    if (in.rep & (KEY_UP | KEY_DOWN)) { // el mas cercano de la otra fila
        float x, y, a, b, d = 1e9f;
        int to = cur;
        place(cur, &x, &y);
        for (int i = 0; i < nHave; i++) { place(i, &a, &b); if (b != y && fabsf(a - x) < d) { d = fabsf(a - x); to = i; } }
        if (to != cur) { cur = to; cue(SFX_MOVE, 1); }
    }
    for (int i = 0; i < nHave; i++) {
        float x, y, r = radius(have[i]) + 4;
        place(i, &x, &y);
        if (tap(x - r, y - r, 2 * r, 2 * r)) { cur = i; put(i); return true; }
    }
    if (k & KEY_A) put(cur);
    else if (k & KEY_B || tap(232, 172, 80, 34)) { if (nOn) { nOn--; cue(SFX_UNDISC, 0.72f + 0.107f * on[nOn]); } else cue(SFX_EDGE, 1); }
    else if (k & KEY_X || tap(12, 172, 208, 34)) check();
    return true;
}
static void top(void) {
    char b[80], w[16], w2[16], w3[16];
    snprintf(b, sizeof b, "%d", solved);
    gameHead((left + 59) / 60, T(TX_MJ_BARRA), b);
    card(20, 36, 360, 58, 8, 4, BOARD, CARD_E);
    text(F16, 36, 43, L, HOT, T(TX_MJ_BA_PON));
    textf(F16, 36, 65, L, INK, T(TX_MJ_BA_YA), fmtW(BAR, w));
    textf(F46, 366, 36, R, INK, "%s kg", fmtW(target, w));
    int n[NDISC];
    memcpy(n, fixed, sizeof n);
    for (int i = 0; i < nOn; i++) n[on[i]]++;
    drawBar(200, 142, 160, n);
    if (hard < 4) { fmtW(BAR, w); fmtW(side(), w2); fmtW(BAR + 2 * side(), w3); snprintf(b, sizeof b, side() ? "%s + %s + %s = %s kg" : "%s kg", w, w2, w2, w3); text(F20, 200, 184, C, INK, b); }
    if (good || bad) {
        if (good) snprintf(b, sizeof b, "%s", T(TX_MJ_BIEN)); else snprintf(b, sizeof b, T(badBy > 0 ? TX_MJ_BA_FALTAN : TX_MJ_BA_SOBRAN), fmtW(abs(badBy), w));
        float t = good ? (GOOD - good) / 10.0f : (BAD - bad) / 10.0f, bw = textW(F20, b) + 34, y = 214 + 26 * (1 - back(clamp01(t)));
        outline(200 - bw / 2, y, bw, 25, 12, 2, WHITE, good ? LEAF : HOT);
        text(F20, 200, y - 1, C, WHITE, b);
    }
    animate();
}
static void bottom(void) {
    text(F13, 160, 5, C, SOFT, T(nFixed ? TX_MJ_BA_PUESTOS : TX_MJ_BA_COMO));
    for (int i = 0; i < nHave; i++) {
        float x, y, r = radius(have[i]);
        place(i, &x, &y);
        disc(x + 3, y + 3, r, SHADOW);
        if (i == cur) disc(x, y, r + 5, HOT);
        discFront(x, y, r, have[i], F16);
    }
    float g = button(12, 172, 208, 34, 12, LEAF, LEAF_E);
    keyText(F20, 116 + g, 175 + g, WHITE, T(TX_MJ_BA_LISTO), "X", true);
    g = button(232, 172, 76, 34, 12, CARD, CARD_E);
    text(F16, 270 + g, 178 + g, C, nOn ? INK : SOFT, T(TX_MJ_BA_QUITAR));
    gameFoot("X", T(TX_LISTO));
}
const Game gameBarbell = {"barra", TX_MJ_BARRA, TX_MJ_BARRA_COMO, G_HEAD, 30, 60, 1, enter, update, top, bottom, result, leave, .part = EP_MATH, .par = 35};
