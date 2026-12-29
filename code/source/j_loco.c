// Circuito loco: pruebas de pocos segundos con dos botones. Sale una palabra y hay que entenderla sobre la marcha.
#include <math.h>
#include "juego.h"
#include "ui.h"
#include "personaje.h"
typedef enum { T_BALANCE, T_CATCH, T_BOX, T_DODGE, T_CURL, T_SORT, NTEST } Test;
enum { READ = 56, WON = 34, LOST = 56, LIVES = 3, MOVE = 30, FLY = 78, HOWMANY = 9 }; // HOWMANY: las que hay que hacer en ¡Curl! y ¡Guarda!
static const Text WORD[NTEST] = {TX_MJ_LO_BARRA, TX_MJ_LO_PESA, TX_MJ_LO_CAJON, TX_MJ_LO_ESQUIVA, TX_MJ_LO_CURL, TX_MJ_LO_GUARDA};
static const Text LABEL[NTEST][2] = {{TX_MJ_LO_IZQ, TX_MJ_LO_DER}, {TX_MJ_LO_IZQ, TX_MJ_LO_DER}, {TX_MJ_LO_BAJO, TX_MJ_LO_ALTO}, {TX_MJ_LO_AGACHA, TX_MJ_LO_SALTA}, {TX_MJ_LO_IZQ, TX_MJ_LO_DER}, {TX_MJ_LO_PEQUE, TX_MJ_LO_GRANDE}};
static enum { S_READ, S_PLAY, S_WON, S_LOST } st;
static int left, total, t, order[NTEST], at, done, passed, lives, best; // t: cuadros en este paso; best: las que caben sin fallar
static bool wasTouch;
static int pressT[2];
// lo que use cada prueba
static float ang, spin, pushy;       // barra: inclinacion de -1 a 1
static int lane, want, itemT, item, act, actT, prev, prevT; // carril; lo que toca y desde cuando; ultimo gesto; lo que se acaba de guardar

static float fast(int n) { float v = 1 + 0.045f * n; return v > 1.8f ? 1.8f : v; }
static int span(int n) { return (int)(420 / fast(n)); }
static Test now_(void) { return order[at]; }
static void shuffle(void) {
    int last = order[NTEST - 1];
    for (int i = NTEST - 1; i > 0; i--) { int j = gameRnd(i + 1), s = order[i]; order[i] = order[j]; order[j] = s; }
    if (done && order[0] == last) { order[0] = order[3]; order[3] = last; }
    at = 0;
}
static void next(void) { itemT = 0; item++; want = gameRnd(now_() == T_CATCH ? 3 : 2); if (now_() == T_CATCH && want == lane) want = (want + 1 + gameRnd(2)) % 3; }
static void begin(void) {
    st = S_READ; t = 0;
    ang = spin = 0; pushy = gameRnd(2) ? 1 : -1; lane = 1; item = 0; act = -1; actT = 99; prev = -1; prevT = 99;
    next();
}
static bool enter(const GameIn *g) {
    left = total = g->frames;
    done = passed = 0; lives = LIVES; wasTouch = false; pressT[0] = pressT[1] = 0;
    for (int i = 0; i < NTEST; i++) order[i] = i;
    shuffle(); begin();
    best = 0;
    for (int f = 0; (f += READ + span(best) + WON) < total;) best++;
    if (!best) best = 1;
    return true;
}
static void leave(void) {}
static GameOut result(void) { int p = passed * 100 / best; if (p > 100) p = 100; return (GameOut){p, medalOf(p, 35, 60, 90)}; }
static void end(bool ok) { st = ok ? S_WON : S_LOST; t = 0; if (ok) passed++; else lives--; cue(ok ? SFX_SAVE : SFX_ERROR, 1); }
static bool update(void) {
    if (--left <= 0) return false;
    bool pen = in.touching && !wasTouch && in.y < 210;
    wasTouch = in.touching;
    int k = in.down & (KEY_L | KEY_LEFT) || (pen && in.x < 160) ? 0 : in.down & (KEY_R | KEY_RIGHT | KEY_A) || (pen && in.x >= 160) ? 1 : -1;
    for (int i = 0; i < 2; i++) if (pressT[i]) pressT[i]--;
    if (k >= 0) pressT[k] = 8;
    t++;
    if (st == S_READ) { if (t >= READ) { st = S_PLAY; t = 0; } return true; }
    if (st != S_PLAY) {
        if (t < (st == S_WON ? WON : LOST)) return true;
        if (!lives) return false;
        done++;
        if (++at == NTEST) shuffle();
        begin(); cue(SFX_PAGE, 1);
        return true;
    }
    float v = fast(done);
    actT++; itemT++; prevT++;
    int need = 0; // cuadros hasta que lo que viene llega
    switch (now_()) {
    case T_BALANCE: {
        bool l = (in.held & (KEY_L | KEY_LEFT)) || (in.touching && in.y < 210 && in.x < 160), r = (in.held & (KEY_R | KEY_RIGHT | KEY_A)) || (in.touching && in.y < 210 && in.x >= 160);
        if (t % 50 == 0) pushy = gameRnd(2) ? 1 : -1;
        spin += (ang * 0.0016f + pushy * 0.0008f) * v + (r - l) * 0.0017f;
        spin *= 0.97f; ang += spin;
        if (fabsf(ang) >= 1) { end(false); return true; }
        break; }
    case T_CATCH:
        need = (int)(92 / v);
        if (k >= 0) { int was = lane; lane += k ? 1 : -1; if (lane < 0) lane = 0; if (lane > 2) lane = 2; cue(lane == was ? SFX_EDGE : SFX_MOVE, 1); }
        if (itemT >= need) { if (lane != want) { end(false); return true; } prev = want; prevT = 0; cue(SFX_LAND, 1); next(); }
        break;
    case T_BOX: case T_DODGE:
        need = (int)(FLY / v);
        if (k >= 0 && actT >= MOVE - 6) { act = k; actT = 0; cue(k || now_() == T_BOX ? SFX_LIFT : SFX_MOVE, k ? 1.2f : 1); }
        if (itemT == need) { if (act != want || actT > MOVE - 4) { end(false); return true; } prev = want; cue(SFX_PICK, 1); }
        if (itemT >= need + 18) next();
        break;
    case T_CURL: case T_SORT:
        need = (int)(62 / v);
        if (k >= 0 && itemT > 5) { act = k; actT = 0; if (k != want) { end(false); return true; } prev = want; prevT = 0; cue(now_() == T_CURL ? SFX_PIN : SFX_DISC, 1 + 0.03f * (item % 10)); if (item == HOWMANY) { end(true); return true; } next(); }
        else if (itemT >= need) { end(false); return true; }
        break;
    default: break;
    }
    if (t >= span(done)) end(true);
    return true;
}

// ---------- Dibujo ----------
static void bell(float x, float y, float z) { outline(x - 9 * z, y - 21 * z, 18 * z, 18 * z, 8 * z, 4 * z, INK, CARD); disc(x, y, 14 * z, INK); disc(x, y, 11.6f * z, CORAL); disc(x - 4 * z, y - 4 * z, 3 * z, mix(CORAL, WHITE, 0.5f)); }
static void weight(float x, float y, bool big, float a) { // mancuerna: pequena azul, grande roja
    float w = big ? 25 : 15, h = big ? 15 : 8.5f, dx = cosf(a), dy = sinf(a);
    u32 c = big ? HOT : SKY;
    line(x - dx * w, y - dy * w, x + dx * w, y + dy * w, big ? 8 : 6, INK); line(x - dx * w, y - dy * w, x + dx * w, y + dy * w, big ? 5 : 3.4f, STEEL);
    for (int s = -1; s <= 1; s += 2) { float cx = x + s * dx * w * 0.86f, cy = y + s * dy * w * 0.86f; for (int j = 0; j < 2; j++) line(cx - dy * (h - j * 2), cy + dx * (h - j * 2), cx + dy * (h - j * 2), cy - dx * (h - j * 2), big ? 12 - j * 4 : 9 - j * 4, j ? c : INK); }
}
static void scene(void) {
    Test k = now_();
    bool lost = st == S_LOST, won = st == S_WON;
    Mood m = lost ? FA_OOPS : won ? FA_WIN : FA_CALM;
    float v = fast(done), G = 206;
    if (k == T_BALANCE) {
        float a = (lost ? (ang > 0 ? 1 : -1) * (1 + fminf(1, t / 14.0f)) : ang) * 0.42f, y = 86, dx = cosf(a), dy = sinf(a);
        whoPose(&whoNow, lost || won ? m : FA_PUSH, fabsf(ang) * 0.8f, 200, G, 1, 0, 3, (P2){-20 * dx, -50 - 20 * dy}, (P2){20 * dx, -50 + 20 * dy});
        line(200 - 148 * dx, y - 148 * dy, 200 + 148 * dx, y + 148 * dy, 8, INK); line(200 - 146 * dx, y - 146 * dy, 200 + 146 * dx, y + 146 * dy, 4.5f, STEEL);
        for (int s = -1; s <= 1; s += 2) for (int i = 0; i < 2; i++) for (int j = 0; j < 2; j++) {
            float d = s * (112 + i * 14), h = (i ? 18 : 26) - j * 2, cx = 200 + d * dx, cy = y + d * dy;
            line(cx + dy * h, cy - dx * h, cx - dy * h, cy + dx * h, 12 - j * 4, j ? i ? RGB(246, 190, 40) : discColor(1) : INK);
        }
        return;
    }
    if (k == T_CATCH) {
        static float x = 200;
        if (st == S_READ && t < 3) x = 200;
        x += (100 + lane * 100 - x) * 0.35f;
        float f = clamp01(itemT * v / 92), y = lost ? fminf(192, 74 + t * t * 0.6f) : 26 + 48 * f * f, ix = 100 + want * 100;
        if (!won) rrect(ix - 8 - 16 * f, 206, 16 + 32 * f, 6, 3, SHADOW);
        bool have = prevT < 32 && !lost; // la coge en alto con las dos manos, la baja al pecho y la deja
        float q = have ? ease(clamp01((prevT - 4) / 12.0f)) * (1 - ease(clamp01((prevT - 24) / 8.0f))) : 0, dip = have && prevT < 22 ? 8 * sinf(prevT / 22.0f * 3.1416f) : 0;
        P2 h = {have ? 13 : 16, lost ? 4 : -50 + 58 * q};
        whoPose(&whoNow, m, 0, x, G, 0.98f, 0, dip, (P2){-h.x, h.y}, h);
        if (have) bell(x, (prevT < 24 ? 74 + 76 * q : 150) + dip * 1.15f, 1 - clamp01((prevT - 23) / 6.0f));
        if (!won && st != S_READ) bell(ix, y, 1); else if (st == S_READ) bell(ix, 30, 1);
        return;
    }
    if (k == T_BOX || k == T_DODGE) {
        float d = actT < MOVE ? sinf(actT / (float)MOVE * 3.1416f) : 0, up = k == T_BOX ? (act ? 58 : 32) * d : act ? 44 * d : 0, sq = k == T_DODGE && !act ? 15 * fminf(1, 1.6f * d) : 0;
        if (act < 0) up = sq = 0;
        float dt = itemT - FLY / v, x = 110 - dt * 3.9f * v;
        if (st == S_READ) x = 330;
        bool big = want;
        if (k == T_BOX) {
            whoPose(&whoNow, m, 0, 110, G, 0.92f, lost ? 0 : up, 0, (P2){-20, 10 - 14 * d}, (P2){20, 10 - 14 * d});
            float h = big ? 48 : 24;
            if (lost) x = 158;
            if (x > -40 && x < 440 && !won) { outline(x - 20, G - h, 40, h, 4, 2, INK, RGB(222, 160, 84)); line(x - 14, G - h + 7, x + 14, G - h + 7, 2, RGB(150, 92, 44)); if (big) line(x - 14, G - h + 27, x + 14, G - h + 27, 2, RGB(150, 92, 44)); }
        } else {
            whoPose(&whoNow, m, 0, 110, G, 0.92f, lost ? 0 : up, lost ? 0 : sq, (P2){-20, 10 - 10 * d}, (P2){20, 10 - 10 * d});
            float y = big ? 186 : 104; // want 1: viene por abajo y se salta
            if (lost) { x = 150 + t * 3; y -= 20 * sinf(fminf(1, t / 30.0f) * 3.1416f); }
            if (x > -30 && x < 440 && !won) { for (int i = 1; i <= 2 && !lost; i++) line(x + 18 + i * 12, y - 8 + i * 5, x + 32 + i * 12, y - 8 + i * 5, 2.5f, C2D_Color32(178, 128, 62, 150)); disc(x, y, 16, INK); disc(x, y, 13.6f, SUN_E); line(x - 13, y, x + 13, y, 2, INK); line(x, y - 13, x, y + 13, 2, INK); }
        }
        return;
    }
    if (k == T_CURL) {
        float c[2] = {0, 0};
        if (prevT < 22 && prev >= 0) c[prev] = sinf(prevT / 22.0f * 3.1416f);
        P2 h[2]; for (int i = 0; i < 2; i++) h[i] = (P2){(i ? 1 : -1) * (15 + 3 * c[i]), 25 - 24 * c[i]};
        whoPose(&whoNow, lost || won ? m : FA_PUSH, 0.2f + 0.5f * fmaxf(c[0], c[1]), 200, G, 1.05f, 0, 0, h[0], h[1]);
        for (int i = 0; i < 2; i++) { bodyShift(0); weight(200 + h[i].x * 1.24f, G + (-55 + h[i].y) * 1.24f, false, 0); }
        if (st == S_PLAY || st == S_READ) { float b = 4 * fabsf(sinf(tick * 0.15f)), x = want ? 268 : 132, y = 128 - b; disc(x, y, 21, INK); disc(x, y, 18.6f, want ? CORAL : SKY); tri(x + (want ? -12 : 12), y - 9, x + (want ? -12 : 12), y + 9, x + (want ? 12 : -12), y, WHITE); }
        return;
    }
    // guardar mancuernas: a la izquierda las pequenas, a la derecha las grandes
    for (int s = 0; s < 2; s++) { float x = s ? 330 : 70; outline(x - 46, 132, 92, 8, 3, 2, INK, STEEL); outline(x - 46, 172, 92, 8, 3, 2, INK, STEEL); for (int j = -1; j <= 1; j += 2) outline(x + j * 44 - 4, 118, 8, 90, 3, 2, INK, RGB(104, 112, 130)); weight(x - (s ? 0 : 20), s ? 119 : 124, s, 0); if (!s) weight(x + 20, 124, s, 0); weight(x, s ? 159 : 164, s, 0); }
    float reach = prevT < 16 ? sinf(prevT / 16.0f * 3.1416f) : 0;
    whoPose(&whoNow, m, 0, 200, G, 0.95f, 0, 0, (P2){-17 - (prev == 0 ? 8 : 0) * reach, prev == 0 ? 8 - 10 * reach : 8}, (P2){17 + (prev == 1 ? 8 : 0) * reach, prev == 1 ? 8 - 10 * reach : 8});
    if (prevT < 16) { float f = prevT / 16.0f; weight(200 + (prev ? 130 : -130) * f, 160 - 60 * f * (1 - f) - 36 * f, prev, f * 6.28f); }
    if (!won) { float f = st == S_READ ? 1 : clamp01(itemT / 7.0f), dy = lost ? fminf(38, t * t * 0.3f) : 0; weight(200, 160 - 14 * (1 - f) + dy, want, lost ? t * 0.05f : 0); }
}
static void top(void) {
    char b[32];
    rect(0, 176, 400, 38, RGB(222, 172, 96)); rect(0, 175, 400, 2, INK);
    scene();
    // el tiempo de esta prueba y los fallos
    float f = st == S_PLAY ? 1 - t / (float)span(done) : st == S_READ ? 1 : 0;
    outline(20, 36, 86, 13, 6.5f, 1.5f, INK, TRACK);
    if (f > 0.1f) rrect(22, 38, 82 * f, 9, 4.5f, f < 0.3f ? HOT : SUN_E);
    misses(LIVES - lives, LIVES);
    snprintf(b, sizeof b, TN(TX_MJ_LO_PASADAS, passed), passed);
    gameHead((left + 59) / 60, T(TX_MJ_LOCO), b);
    const char *w = T(WORD[now_()]);
    if (st == S_READ) { // la palabra, enorme
        float z = back(clamp01(t / 12.0f)), wd = textW(F28, w) + 44;
        if (z > 0.05f) { outline(200 - wd * z / 2, 53 - 23 * z, wd * z, 46 * z, 14 * z, 3, WHITE, HOT); tk = z; text(F28, 200, 53 - 17 * z, C, WHITE, w); tk = 1; }
        if (done && done % NTEST == 0) gameSay(T(TX_MJ_LO_RAPIDO), RGB(176, 108, 0), t);
    } else if (st == S_PLAY) gameSay(w, HOT, 99);
    else gameSay(T(st == S_WON ? TX_MJ_LO_BIEN : TX_MJ_LO_MAL), st == S_WON ? LEAF : HOT, t);
    animate();
}
static void bottom(void) {
    for (int k = 0; k < 2; k++) {
        float x = k ? 164 : 10, d = pressT[k] || (in.touching && in.y < 210 && (in.x >= 160) == k) ? 5 : 0, s = k ? 1 : -1, cx = x + 73, cy = 86 + d;
        u32 f = k ? CORAL : SKY, e = k ? RGB(158, 48, 26) : RGB(28, 84, 140);
        rrect(x + 4, 15, 146, 188, 14, SHADOW);
        outline(x, 11 + d, 146, 188, 14, 3, e, f);
        tri(cx - s * 30, cy - 40, cx - s * 30, cy + 40, cx + s * 38, cy, WHITE);
        text(F16, cx, 146 + d, C, WHITE, T(LABEL[now_()][k]));
        keyTag(cx, 177 + d, k ? "R" : "L", true);
    }
    gameFoot(NULL, NULL);
}
const Game gameCrazy = {"loco", TX_MJ_LOCO, TX_MJ_LOCO_COMO, G_ACTION, 30, 90, 1, enter, update, top, bottom, result, leave, .fair = true};
