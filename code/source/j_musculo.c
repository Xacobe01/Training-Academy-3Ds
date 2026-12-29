// ¿Que musculo es?: sale un ejercicio y se toca en el cuerpo lo que mas trabaja.
#include "juego.h"
#include "cuerpo.h"
#include "dib_ejercicios.h"
#include "ejercicios.h"
#include "ui.h"
enum { SHOW = 80, HINT = 180 };
// Donde esta cada musculo, en unidades de artBody desde el centro. En el orden de muscleName; Cuerpo entero no se pregunta.
static const struct { u8 view; float x, y; int hard; } AT[] = { // view: 1 de frente, 2 de espaldas, 3 los dos
    {2, 4, 33, 0}, {1, 4.6f, 28, 0}, {3, 12.8f, 25.5f, 0}, {1, 2.5f, 38, 0}, {1, 6.4f, 53, 0}, {2, 15.2f, 32.5f, 1}, {1, 15.3f, 33, 0}, {0, 0, 0, 9},
    {2, 4.6f, 46, 1}, {2, 6, 55.5f, 1}, {3, 6.9f, 67.5f, 1}, {3, 18.3f, 43, 2}, {2, 0, 23, 2}, {2, 2.2f, 40, 2}, {1, 3.3f, 51, 2}};
enum { N = sizeof AT / sizeof *AT };
static const float SC = 2.3f;
static int left, points, asked, streak, card_, sel, show, hint, last[6];
static bool ok_, half, touching;
static unsigned maybe; // con la pista, los tres que quedan

static bool also(const Card *c, int m) { // esta entre los que ayudan
    char a[200], b[40];
    snprintf(a, sizeof a, "%s", c->others[ES]);
    snprintf(b, sizeof b, "%s", muscleName[m][ES]);
    for (char *p = a; *p; p++) if (*p >= 'A' && *p <= 'Z') *p |= 32;
    b[0] |= 32;
    return strstr(a, b) != NULL;
}
static void next(void) {
    int top_ = asked < 4 ? 0 : asked < 8 ? 1 : 2, m, tries = 0;
    do m = gameRnd(N); while (AT[m].hard > top_ || !AT[m].view || (asked && m == catalog[card_].muscle)); // primero el musculo: si no, casi todo seria espalda
    bool again;
    do {
        card_ = gameRnd(nCat);
        again = false;
        for (int i = 0; i < 6; i++) again |= last[i] == card_ + 1;
    } while (catalog[card_].muscle != m || (again && ++tries < 5000) || (top_ < 2 && !artMoves(catalog[card_].code) && ++tries < 5000));
    memmove(last + 1, last, sizeof last - sizeof *last);
    last[0] = card_ + 1;
    maybe = 0;
}
static bool enter(const GameIn *g) {
    left = g->frames;
    points = asked = streak = show = hint = 0;
    sel = -1;
    touching = false;
    memset(last, 0, sizeof last);
    next();
    return true;
}
static void leave(void) {}
static GameOut result(void) { return (GameOut){points, medalOf(points, 30, 54, 78)}; }
static bool can(int m) { return AT[m].view && (!maybe || maybe >> m & 1); }
static void answer(void) {
    if (sel < 0) { cue(SFX_EDGE, 1); return; }
    const Card *c = &catalog[card_];
    ok_ = sel == c->muscle;
    half = !ok_ && also(c, sel);
    points += ok_ ? 6 : half ? 3 : 0;
    if (points > 100) points = 100;
    streak = ok_ ? streak + 1 : 0;
    asked++;
    show = SHOW;
    cue(ok_ ? SFX_SAVE : half ? SFX_PICK : SFX_ERROR, 1);
}
static float cx(int back) { return back ? 243 : 77; }
static int near(int x, int y) {
    int best = -1;
    float d = 26 * 26;
    for (int m = 0; m < N; m++) for (int k = 0; k < 4; k++) {
        int back_ = k > 1;
        if (!can(m) || !(AT[m].view >> back_ & 1)) continue;
        float a = cx(back_) + (k & 1 ? -1 : 1) * AT[m].x * SC - x, b = 9 + (AT[m].y + 1) * SC - y;
        if (a * a + b * b < d) { d = a * a + b * b; best = m; }
    }
    return best;
}
static bool update(void) {
    if (--left <= 0) return false;
    if (show) { if (!--show) { if (points >= 100) return false; next(); sel = -1; } return true; }
    if (in.tap && in.y < 206 && (in.x < 132 || in.x > 188)) touching = true;
    if (touching && in.touching) { int m = near(in.x, in.y); if (m != sel && m >= 0) cue(SFX_MOVE, 1); if (m >= 0) sel = m; }
    else if (touching) { touching = false; if (near(in.x, in.y) >= 0) answer(); return true; } // cuenta al levantar el lapiz: se puede corregir
    int d = in.rep & (KEY_RIGHT | KEY_DOWN) ? 1 : in.rep & (KEY_LEFT | KEY_UP) ? -1 : 0;
    if (d) {
        static const u8 ORDER[] = {2, 1, 6, 11, 3, 4, 14, 10, 12, 5, 0, 13, 8, 9}; // de arriba abajo, primero de frente
        int i = 0, n = sizeof ORDER;
        while (i < n && ORDER[i] != sel) i++;
        if (i == n) i = d > 0 ? n - 1 : 0;
        do i = (i + d + n) % n; while (!can(ORDER[i]));
        sel = ORDER[i];
        cue(SFX_MOVE, 1);
    }
    if (in.down & KEY_A || tap(136, 150, 48, 44)) answer();
    else if ((in.down & KEY_X || tap(136, 60, 48, 44)) && !maybe) { // la pista cuesta tres segundos
        maybe = 1u << catalog[card_].muscle;
        while (__builtin_popcount(maybe) < 3) { int m = gameRnd(N); if (AT[m].view) maybe |= 1u << m; }
        sel = -1;
        left = left > HINT ? left - HINT : 1;
        cue(SFX_OK, 1);
    }
    return true;
}
static void top(void) {
    char b[16];
    const Card *c = &catalog[card_];
    snprintf(b, sizeof b, "%d", points);
    gameHead((left + 59) / 60, T(TX_MJ_MUSCULO), b);
    card(20, 36, 360, 44, 8, 4, BOARD, CARD_E);
    text(textW(F20, c->name[lang]) > 340 ? F16 : F20, 200, 44, C, INK, c->name[lang]);
    card(84, 92, 232, 104, 8, 4, CARD, CARD_E);
    artPlay(c->code, 90, 98, NULL, 0);
    if (show) {
        char t[80];
        if (ok_) snprintf(t, sizeof t, "%s", T(TX_MJ_BIEN)); else snprintf(t, sizeof t, T(half ? TX_MJ_MU_CASI : TX_MJ_MU_ES), muscleName[c->muscle][lang]);
        float w = textW(F20, t) + 34, y = 208 + 32 * (1 - back(clamp01((SHOW - show) / 10.0f)));
        outline(200 - w / 2, y, w, 25, 12, 2, WHITE, ok_ ? LEAF : half ? SUN_E : HOT);
        text(F20, 200, y - 1, C, WHITE, t);
    }
    animate();
}
static void bottom(void) {
    gameFoot(NULL, NULL);
    unsigned on = show ? 1u << catalog[card_].muscle : sel >= 0 ? 1u << sel : 0;
    for (int k = 0; k < 2; k++) artBody(cx(k) - 24 * SC, 9, SC, on, k);
    if (!show) for (int m = 0; m < N; m++) for (int k = 0; k < 4; k++) { // un punto donde se puede tocar
        if (!can(m) || m == sel || !(AT[m].view >> (k > 1) & 1) || (AT[m].x == 0 && k & 1)) continue;
        float x = cx(k > 1) + (k & 1 ? -1 : 1) * AT[m].x * SC, y = 9 + (AT[m].y + 1) * SC;
        disc(x, y, maybe ? 6 : 3.5f, maybe ? SUN_E : CARD_E);
    }
    float g = button(136, 60, 48, 44, 10, maybe ? TRACK : SKY, maybe ? CARD_E : RGB(32, 88, 150));
    text(F20, 160 + g, 61 + g, C, maybe ? SOFT : WHITE, "?");
    if (maybe) text(F13, 160 + g, 85 + g, C, SOFT, "X"); else keyTag(160 + g, 93 + g, "X", true);
    g = button(136, 150, 48, 44, 10, sel >= 0 && !show ? LEAF : TRACK, sel >= 0 && !show ? LEAF_E : CARD_E);
    if (sel >= 0 && !show) keyTag(160 + g, 172 + g, "A", true); else text(F13, 160 + g, 164 + g, C, SOFT, "A");
    int m = show ? catalog[card_].muscle : sel;
    if (m >= 0) { const char *t = muscleName[m][lang]; float w = textW(F16, t) + 24; rrect(160 - w / 2, 116, w, 22, 11, show && !ok_ ? HOT : INK); text(F16, 160, 117, C, WHITE, t); }
    text(F13, 8, 6, L, SOFT, T(TX_MJ_MU_FRENTE));
    text(F13, 312, 6, R, SOFT, T(TX_MJ_MU_ESPALDA));
}
const Game gameMuscle = {"musculo", TX_MJ_MUSCULO, TX_MJ_MUSCULO_COMO, G_HEAD, 30, 60, 1, enter, update, top, bottom, result, leave};
