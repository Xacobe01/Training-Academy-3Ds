// Pausa a ciegas: aguantar abajo en la sentadilla los segundos que piden, sin reloj. Cinco rondas.
// Dos a la vez: uno con la cruceta y otro con A; gana la ronda quien mas se acerca.
// Mientras se aguanta nada late ni se mueve a compas, ni sale el tiempo: seria una pista. Sin musica en esos segundos.
#include <math.h>
#include "juego.h"
#include "ui.h"
#include "personaje.h"
enum { ROUNDS = 5, ASKT = 24, SHOWT = 170, TOWEL = 14, SWEEP = 46, EXTRA = 360 };
typedef enum { ASK, HOLD, SHOW } St;
static int left, np, rnd_, goal[ROUNDS], got[2][ROUNDS], st, age, heldT[2], wins[2], win_, upT[2];
static bool down_[2], done_[2]; static float pts, sq[2];
static bool enter(const GameIn *g) {
    left = g->frames; np = g->players > 1 ? 2 : 1; rnd_ = st = age = 0; pts = 0; win_ = -1;
    static const int BASE[ROUNDS] = {4, 6, 5, 8, 7};
    for (int i = 0; i < ROUNDS; i++) { goal[i] = BASE[i]; got[0][i] = got[1][i] = -1; }
    for (int i = ROUNDS - 1; i > 1; i--) { int j = 1 + gameRnd(i), t = goal[i]; goal[i] = goal[j]; goal[j] = t; }
    for (int s = 0; s < 2; s++) { heldT[s] = wins[s] = upT[s] = 0; sq[s] = 0; down_[s] = done_[s] = false; }
    return true;
}
static void leave(void) {}
static bool quiet(void) { return st == HOLD; }
static GameOut result(void) { int p = lroundf(pts); if (p > 100) p = 100; return (GameOut){p, medalOf(p, 40, 65, 88)}; }
// Cada mitad, del color de la camiseta de su dueño; si es el mismo, los de Tira y afloja
static u32 sideC(int s) { u32 a = whoColor(&gameWho[0]), b = whoColor(&gameWho[1]); return a == b ? plateC(s ? 4 : 3) : s ? b : a; }
static int err(int s) { return abs(got[s][rnd_] - goal[rnd_] * 60); }
static bool holding(int s) {
    if (np > 1) return in.held & (s ? KEY_A : KEY_UP | KEY_DOWN | KEY_LEFT | KEY_RIGHT);
    return (in.held & KEY_A) || (in.touching && in.y >= 60 && in.y < 206);
}
static void show(void) {
    st = SHOW; age = 0;
    if (np > 1) { win_ = err(0) < err(1) ? 0 : err(1) < err(0) ? 1 : -1; if (win_ >= 0) wins[win_]++; }
    else { float e = err(0) / (goal[rnd_] * 60.0f); pts += 20 * clamp01(1 - fmaxf(0, e - 0.02f) / 0.33f); }
}
static bool update(void) {
    left--; age++;
    if (left <= 0 && st == ASK && np < 2) return false;
    for (int s = 0; s < np; s++) { float to = down_[s] ? 13 : 0; sq[s] += (to - sq[s]) * 0.22f; if (upT[s]) upT[s]--; }
    if (st == ASK) {
        bool all = age > ASKT;
        for (int s = 0; s < np; s++) all &= holding(s);
        if (all) { st = HOLD; age = 0; for (int s = 0; s < np; s++) { down_[s] = true; done_[s] = false; heldT[s] = 0; } cue(SFX_LIFT, 0.9f); }
    } else if (st == HOLD) {
        bool all = true;
        for (int s = 0; s < np; s++) if (!done_[s]) {
            heldT[s]++;
            if (!holding(s) || heldT[s] > goal[rnd_] * 60 + EXTRA) { done_[s] = true; down_[s] = false; got[s][rnd_] = heldT[s]; cue(SFX_MOVE, 1); }
            else all = false;
        }
        if (all) show();
    } else {
        if (age == TOWEL + SWEEP) cue(np > 1 || err(0) < 24 ? SFX_SAVE : err(0) < 60 ? SFX_PICK : SFX_EDGE, 1);
        if (age >= SHOWT) { if (++rnd_ >= ROUNDS) { rnd_ = ROUNDS - 1; for (int s = 0; s < 2; s++) gameScore[s] = gameDone[s] = wins[s]; return false; } st = ASK; age = 0; win_ = -1; cue(SFX_PAGE, 1); }
    }
    return true;
}
// ---------- Dibujo ----------
static const char *secs(int f, char *b) { int d = (f * 10 + 30) / 60; sprintf(b, "%d%c%d s", d / 10, lang ? '.' : ',', d % 10); return b; }
static void hand(float cx, float cy, float r, float s, float w, u32 c) { float a = s / 12 * 6.2832f; line(cx, cy, cx + r * sinf(a), cy - r * cosf(a), w, c); }
static void wedge(float cx, float cy, float r, float s, u32 c) { int n = (int)(s * 2.5f) + 1; for (int i = 0; i < n; i++) { float a = s / 12 * 6.2832f * i / n, b = s / 12 * 6.2832f * (i + 1) / n; tri3(cx, cy, c, cx + r * sinf(a), cy - r * cosf(a), c, cx + r * sinf(b), cy - r * cosf(b), c); } }
static void clock_(float cx, float cy) { // 12 segundos por vuelta. La toalla lo tapa mientras se aguanta
    const float R_ = 40;
    disc(cx + 3, cy + 3, R_, SHADOW); disc(cx, cy, R_, INK); disc(cx, cy, R_ - 3, WHITE);
    wedge(cx, cy, R_ - 7, goal[rnd_], SUN);
    for (int i = 0; i < 12; i++) { float a = i * 0.5236f; line(cx + 31 * sinf(a), cy - 31 * cosf(a), cx + 35 * sinf(a), cy - 35 * cosf(a), i % 3 ? 1.5f : 3, INK); }
    if (st == SHOW) for (int s = np - 1; s >= 0; s--) {
        float t = fminf(got[s][rnd_] / 60.0f, 11.8f) * ease(clamp01((age - TOWEL) / (float)SWEEP));
        hand(cx, cy, np > 1 ? 32 - s * 6 : 31, t, 6, INK); hand(cx, cy, np > 1 ? 31 - s * 6 : 30, t, 3, np > 1 ? sideC(s) : HOT);
    } else hand(cx, cy, 30, 0, 4, HOT);
    disc(cx, cy, 4.5f, INK);
    // la toalla: cae al empezar y sale volando al acabar
    float in_ = st == HOLD ? back(clamp01(age / (float)TOWEL)) : st == SHOW ? 1 - clamp01(age / (float)TOWEL) : 0;
    if (st == ASK || (st == SHOW && age >= TOWEL)) return;
    float x = cx + (st == SHOW ? (1 - in_) * 120 : 0), y = cy - 45 - (1 - in_) * (st == SHOW ? 70 : 96);
    outline(x - 46, y, 92, 88, 7, 2.5f, INK, SKY); rect(x - 43, y + 66, 86, 5, WHITE); rect(x - 43, y + 74, 86, 3, WHITE);
    line(x - 20, y + 8, x - 22, y + 50, 2, RGB(58, 122, 186)); line(x + 16, y + 6, x + 20, y + 46, 2, RGB(58, 122, 186));
    for (int i = 0; i < 9; i++) rect(x - 40 + i * 9.6f, y + 87, 4, 5, INK);
    text(F28, x, y + 14, C, WHITE, "?");
}
static void squatter(int s, float x) {
    const Who *w = np > 1 ? &gameWho[s] : &whoNow;
    bool res = st == SHOW && age > TOWEL + SWEEP, good = np > 1 ? win_ == s : err(0) < 48;
    if (res) { whoDraw(w, good ? FA_WIN : FA_OOPS, x, 204, 0.95f, age - TOWEL - SWEEP); return; }
    float k = sq[s] / 13;
    P2 l = {-13 + 9 * k, 20 - 13 * k}, r = {13 - 9 * k, 20 - 13 * k}; // de los lados a juntarlas delante del pecho
    whoPose(w, down_[s] ? FA_PUSH : FA_CALM, down_[s] ? 0.3f : 0, x, 204, 0.95f, 0, sq[s], l, r);
}
static void top(void) {
    char b[48], w[16];
    rect(0, 176, 400, 38, th->gym); rect(0, 175, 400, 2, INK);
    float cx = 200, cy = 84;
    if (np > 1) {
        squatter(0, 62); squatter(1, 338);
        clock_(cx, cy);
        for (int s = 0; s < 2; s++) {
            float x = s ? 310 : 8;
            outline(x, 32, 82, 22, 9, 2, INK, sideC(s)); textFit(F16, x + 41, 33, C, WHITE, gameName[s], 74);
        }
        card(132, 136, 136, 66, 9, 3, CARD, CARD_E);
        if (st == SHOW && age > TOWEL + SWEEP) for (int s = 0; s < 2; s++) { float x = 166 + s * 68; text(F13, x, 140, C, SOFT, gameName[s]); text(F20, x, 160, C, win_ == s ? LEAF : HOT, secs(got[s][rnd_], w)); }
        else { textFit(F16, 200, 142, C, SOFT, T(TX_MJ_PC_AGUANTA), 126); textf(F28, 200, 160, C, HOT, "%d s", goal[rnd_]); }
    } else {
        squatter(0, 66);
        clock_(cx - 26, cy);
        rrect(292, 204, 78, 8, 4, SHADOW);
        sprite(st == HOLD ? M_BLINK : st == ASK ? (age / 9 % 2 && age < 60 ? M_POINTT : M_POINT) : age > TOWEL + SWEEP && err(0) < 48 ? M_GOOD : M_A, 264, 72); // mientras, cierra los ojos y cuenta
        card(112, 138, 154, 64, 9, 3, CARD, CARD_E);
        if (st == SHOW && age > TOWEL + SWEEP / 2) { int e = err(0); float z = 1 + 0.2f * sinf(clamp01((age - TOWEL - SWEEP) / 14.0f) * 3.1416f); snprintf(b, sizeof b, T(TX_MJ_PC_SEG), goal[rnd_]); text(F16, 189, 141, C, SOFT, b); tk = z; text(F28, 189, 160, C, e < 24 ? LEAF : e < 60 ? RGB(176, 108, 0) : HOT, secs(got[0][rnd_], w)); tk = 1; }
        else { textFit(F16, 189, 141, C, SOFT, T(TX_MJ_PC_AGUANTA), 132); snprintf(b, sizeof b, T(TX_MJ_PC_SEG), goal[rnd_]); textFit(textW(F28, b) > 140 ? F20 : F28, 189, textW(F28, b) > 140 ? 165 : 160, C, HOT, b, 140); }
    }
    snprintf(b, sizeof b, T(TX_MJ_PC_RONDA), rnd_ + 1);
    headBar(T(TX_MJ_PAUSA_C), NULL, b, 0); // sin reloj arriba: seria hacer trampa
    if (st == HOLD) gameSay(T(TX_MJ_PC_CONTANDO), SOFT, age);
    else if (st == SHOW && age > TOWEL + SWEEP) {
        int a = age - TOWEL - SWEEP;
        if (np > 1) { if (win_ < 0) snprintf(b, sizeof b, "%s", T(TX_FT_IGUALES)); else snprintf(b, sizeof b, T(TX_MJ_PC_GANA), gameName[win_]); gameSay(b, LEAF, a); }
        else { int e = err(0); gameSay(T(e < 24 ? TX_MJ_BIEN : e < 48 ? TX_MJ_PC_CERCA : got[0][rnd_] < goal[rnd_] * 60 ? TX_MJ_PC_PRONTO : TX_MJ_PC_TARDE), e < 48 ? LEAF : HOT, a); }
    }
    animate();
}
static void cross(float x, float y, float r, u32 c) { for (int i = 0; i < 4; i++) { float dx = i == 0 ? -1 : i == 1, dy = i == 2 ? -1 : i == 3; tri(x + dx * r, y + dy * r, x + dx * r * 0.3f - dy * r * 0.5f, y + dy * r * 0.3f - dx * r * 0.5f, x + dx * r * 0.3f + dy * r * 0.5f, y + dy * r * 0.3f + dx * r * 0.5f, c); } }
static void bottom(void) {
    char b[48];
    if (np > 1) {
        for (int s = 0; s < 2; s++) {
            float x = s ? 164 : 10, cx = x + 73, d = down_[s] ? 4 : 0;
            rrect(x + 4, 12, 146, 192, 12, SHADOW);
            outline(x, 8 + d, 146, 192, 12, 3, mix(sideC(s), INK, 0.55f), down_[s] ? mix(sideC(s), INK, 0.18f) : sideC(s));
            textFit(F20, cx, 16 + d, C, WHITE, gameName[s], 130);
            disc(cx, 92 + d, 36, INK); disc(cx, 92 + d, 33, down_[s] ? SUN : CARD);
            if (s) text(F46, cx, 64 + d, C, INK, "A"); else cross(cx, 92 + d, 26, INK);
            textFit(F20, cx, 134 + d, C, WHITE, T(done_[s] && st == HOLD ? TX_MJ_PC_ESPERA : TX_MJ_PC_MANTEN), 134);
            for (int k = 0; k < ROUNDS; k++) star(cx - 44 + k * 22, 178 + d, 0.62f, k < wins[s]);
        }
        gameFoot(NULL, NULL);
        return;
    }
    for (int i = 0; i < ROUNDS; i++) { // las cinco rondas, con lo que se fue cada una
        float x = 10 + i * 60.5f; bool now_ = i == rnd_, has = got[0][i] >= 0 && (i < rnd_ || (st == SHOW && age > TOWEL + SWEEP));
        int e = got[0][i] - goal[i] * 60;
        card(x, 7, 56, 42, 8, 3, has ? (abs(e) < 24 ? LEAF : abs(e) < 60 ? SUN : HOT) : now_ ? SUN : CARD, has ? (abs(e) < 24 ? LEAF_E : abs(e) < 60 ? SUN_E : WARN) : now_ ? SUN_E : CARD_E);
        u32 c = has && (abs(e) < 24 || abs(e) >= 60) ? WHITE : INK;
        textf(F16, x + 28, has ? 7 : 16, C, c, "%d s", goal[i]);
        if (has) { int q = (abs(e) * 10 + 30) / 60; textf(F16, x + 28, 25, C, c, q ? "%s%d%c%d" : "0", e < 0 ? "-" : "+", q / 10, lang ? '.' : ',', q % 10); }
    }
    bool on = st == ASK && age > ASKT, h = st == HOLD;
    float d = h ? 5 : 0;
    rrect(24, 68, 280, 134, 20, SHADOW);
    outline(20, 62 + d, 280, 134, 20, 4, h ? LEAF_E : on ? SUN_E : CARD_E, h ? LEAF : on ? SUN : CARD);
    if (h) snprintf(b, sizeof b, T(TX_MJ_PC_SUELTA), goal[rnd_]); else snprintf(b, sizeof b, "%s", T(TX_MJ_PC_MANTEN));
    text(F28, 160, 96 + d, C, h ? WHITE : on ? HOT : SOFT, b);
    keyTag(160, 154 + d, "A", h);
    gameFoot(NULL, NULL);
}
const Game gameBlind = {"pausa", TX_MJ_PAUSA_C, TX_MJ_PAUSA_C_COMO, G_RHYTHM, 60, 60, 2, enter, update, top, bottom, result, leave, .quiet = quiet};
