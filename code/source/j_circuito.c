// Repite el circuito: el entrenador enseña una serie de ejercicios y se repite en orden. Cada acierto añade uno.
#include "juego.h"
#include "dib_ejercicios.h"
#include "ejercicios.h"
#include "ui.h"
enum { MOST = 24, FIRST = 3, LIVES = 3 };
static const char *const POOL[5][2] = {{"CA01", "CA11"}, {"BA18", "BA26"}, {"MA10", "MA01"}, {"CO01", "CO12"}, {"PO01", "PO13"}}; // uno de cada clase: el dibujo del boton no se confunde
static const u32 KEYS[4] = {KEY_X, KEY_Y, KEY_A, KEY_B};
static const char *const NAMES[4] = {"X", "Y", "A", "B"};
static const float TONE[4] = {1.0f, 1.26f, 1.5f, 1.88f};
static const Card *ex[4];
static int seq[MOST], len, at, lives, good_, left, t; // t: cuadros en este paso
static enum { SHOWING, PLAYING, RIGHT, WRONG } st;
static bool backwards;
static int lit, litT; // panel encendido y cuadros que le quedan

static int hold(void) { int h = 52 - 3 * (len - FIRST); return h < 24 ? 24 : h; }
static int want(void) { return seq[backwards ? len - 1 - at : at]; }
static void show(void) { st = SHOWING; at = 0; t = -30; backwards = good_ >= 6 && good_ % 2 == 0; }
static bool enter(const GameIn *g) {
    int pick_[5];
    for (int i = 0; i < 5; i++) pick_[i] = i;
    for (int i = 0; i < 4; i++) {
        int k = i + gameRnd(5 - i), s = pick_[i];
        pick_[i] = pick_[k];
        pick_[k] = s;
        ex[i] = NULL;
        const char *code = POOL[pick_[i]][gameRnd(2)];
        for (int c = 0; c < nCat; c++) if (!strcmp(catalog[c].code, code)) ex[i] = &catalog[c];
        if (!ex[i]) return false;
    }
    left = g->frames;
    lives = LIVES;
    good_ = litT = 0;
    lit = -1;
    len = FIRST;
    for (int i = 0; i < MOST; i++) seq[i] = gameRnd(4);
    show();
    return true;
}
static void leave(void) {}
static GameOut result(void) { return (GameOut){good_ > 10 ? 100 : good_ * 10, medalOf(good_, 3, 5, 7)}; }
static void light(int i, int frames) { lit = i; litT = frames; cue(SFX_PICK, TONE[i]); }
static void box(int i, float *x, float *y) { *x = 8 + i % 2 * 154; *y = 8 + i / 2 * 98; }
static bool update(void) {
    if (--left <= 0) return false;
    t++;
    if (litT) litT--;
    if (st == SHOWING) {
        int step = hold() + 10;
        if (t >= 0 && t % step == 0) {
            if (t / step == len) { st = PLAYING; t = 0; litT = 0; cue(SFX_OK, 1); return true; }
            light(seq[t / step], hold());
        }
        return true;
    }
    if (st != PLAYING) {
        if (t < 55) return true;
        if (!lives) return false;
        if (st == RIGHT && len < MOST) { len++; }
        show();
        return true;
    }
    int hit_ = -1;
    for (int i = 0; i < 4; i++) { float x, y; box(i, &x, &y); if (in.down & KEYS[i] || tap(x, y, 150, 94)) hit_ = i; }
    if (hit_ < 0) return true;
    if (hit_ == want()) {
        light(hit_, 16);
        if (++at == len) { good_++; st = RIGHT; t = 0; cue(SFX_EXERCISE, 1); if (good_ == 10) return false; }
    } else { lives--; st = WRONG; t = 0; litT = 0; lit = want(); cue(SFX_ERROR, 1); }
    return true;
}
static void top(void) {
    char b[24];
    snprintf(b, sizeof b, "%d", good_);
    gameHead((left + 59) / 60, T(TX_MJ_CIRCUITO), b);
    card(84, 36, 232, 104, 8, 4, BOARD, CARD_E);
    int now_ = st == SHOWING ? (litT ? lit : -1) : litT ? lit : -1;
    if (now_ >= 0) { int fr = artFrames(ex[now_]->code); artDraw(ex[now_]->code, 90, 42, NULL, artEnter(ex[now_]->code) + (fr ? (hold() - litT) * fr / (hold() + 1) % fr : 0)); }
    else text(F28, 200, 70, C, st == WRONG ? HOT : st == RIGHT ? LEAF_E : INK, T(st == SHOWING ? TX_MJ_CI_MIRA : st == RIGHT ? TX_MJ_BIEN : st == WRONG ? TX_MJ_CI_NO : backwards ? TX_MJ_CI_REVES : TX_MJ_CI_TU));
    float gap = len > 12 ? 300.0f / len : 24, x0 = 200 - (len - 1) * gap / 2; // por donde va
    int done = st == SHOWING ? (t < 0 ? 0 : t / (hold() + 10) + 1) : st == RIGHT ? len : at;
    for (int i = 0; i < len; i++) { disc(x0 + i * gap, 160, gap > 20 ? 9 : gap * 0.4f, INK); disc(x0 + i * gap, 160, (gap > 20 ? 9 : gap * 0.4f) - 2, i < done ? st == SHOWING ? SKY : LEAF : CARD); }
    if (st != SHOWING && backwards) text(F16, 200, 178, C, HOT, T(TX_MJ_CI_REVES));
    misses(LIVES - lives, LIVES);
    animate();
}
static void bottom(void) {
    gameFoot(NULL, NULL);
    for (int i = 0; i < 4; i++) {
        float x, y;
        box(i, &x, &y);
        bool on = (litT && lit == i) || (st == WRONG && lit == i && t / 8 % 2 == 0);
        card(x, y, 146, 90, 10, on ? 0 : 4, on ? SUN : plateC(i), on ? HOT : plateE(i));
        outline(x + 47, y + 6, 52, 49, 7, 2, on ? HOT : plateE(i), CARD); // hueco claro, para que se vea sobre cualquier color
        artIcon(ex[i]->code, x + 51, y + 9);
        u32 c = on ? INK : WHITE;
        keyTag(x + 17, y + 17, NAMES[i], !on);
        int f = textLines(F16, ex[i]->name[lang], 134) > 1 ? F13 : F16;
        float ty = y + (textLines(f, ex[i]->name[lang], 134) > 1 ? 56 : 60);
        textWrap(f, x + 73, ty, C, c, ex[i]->name[lang], 134, 14);
    }
}
const Game gameCircuit = {"circuito", TX_MJ_CIRCUITO, TX_MJ_CIRCUITO_COMO, G_HEAD, 40, 90, 1, enter, update, top, bottom, result, leave, .part = EP_MEMORY, .par = 30};
