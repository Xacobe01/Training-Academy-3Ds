// Torre de discos: el disco se balancea colgado de una cuerda y se suelta sobre la torre. Lo que sobresale la hace temblar.
// Solo: tres discos caidos y se acaba. Por turnos: un disco cada uno en la misma torre; a quien se le cae pierde una vida.
#include <math.h>
#include "juego.h"
#include "ui.h"
#include "personaje.h"
enum { MAXD = 96, HD = 14, FLOOR = 198, LIVES = 3, HANGY = 84, NEWT = 26, SAYT = 80, OUTT = 60 };
typedef enum { HANG, FALL, SLIP /*cae por un lado*/, OVER } St;
static int left, n, fallen, points, kind[MAXD], cur, nxt, st, age, sayT, sayAge, np, who_, lives[6], endT, last;
static float xs[MAXD], x, y, vy, vxs, rot, phase, shake, cam, camX;
static Text say; static u32 sayC; static const char *sayName; static bool wasTouch;
static float width(int i) { return 52 + 44 * sqrtf(DISC[i] / 2500.0f); }
static int draw_(void) { int k = gameRnd(n < 4 ? 3 : n < 10 ? 5 : 6); return k; } // al principio, solo los anchos
static void tell(Text t, u32 c, const char *name) { say = t; sayC = c; sayName = name; sayT = np > 1 ? 50 : SAYT; sayAge = 0; }
static float sway(int i) { return n ? shake * 11 * sinf(tick * (0.07f + 0.05f * shake)) * (i + 1) / n : 0; } // arriba se nota mas
static float topX(void) { return n ? xs[n - 1] + sway(n - 1) : 200; }
static float topW(void) { return n ? width(kind[n - 1]) : 128; }
static float hangX(void) { return 200 + camX + 84 * sinf(phase); } // la vista sigue a la torre tambien de lado: siempre queda al alcance
static void fresh(void) { st = HANG; age = 0; cur = nxt; nxt = draw_(); }
static bool enter(const GameIn *g) {
    left = g->frames; np = g->players;
    n = fallen = points = sayT = who_ = endT = 0; last = -1; shake = cam = camX = phase = 0; wasTouch = false;
    for (int i = 0; i < 6; i++) { lives[i] = i < np ? LIVES : 0; gameScore[i] = np; gameDone[i] = 0; }
    nxt = draw_(); fresh();
    return true;
}
static void leave(void) {}
static GameOut result(void) { return (GameOut){points, medalOf(points, 20, 50, 80)}; }
static int alive(void) { int k = 0; for (int i = 0; i < np; i++) k += lives[i] > 0; return k; }
static void turn(void) { if (np > 1) do who_ = (who_ + 1) % np; while (!lives[who_]); }
static void lost(void) { // un disco al suelo
    last = who_;
    if (np > 1) { if (--lives[who_] == 0) { gameScore[who_] = np - 1 - alive(); tell(TX_MJ_TO_FUERA, HOT, gameName[who_]); } else tell(TX_MJ_TO_CAE, HOT, NULL); if (alive() < 2) { endT = 150; turn(); tell(TX_MJ_TO_GANA, LEAF, gameName[who_]); sayT = 150; } }
    else { tell(TX_MJ_TO_CAE, HOT, NULL); if (++fallen >= 3) endT = 90; }
    cue(SFX_STACK, 1);
}
static bool update(void) {
    left--; age++; sayAge++;
    if (sayT) sayT--;
    if (endT && !--endT) return false;
    if (left <= 0 && np < 2) return false;
    bool pen = in.touching && !wasTouch && in.x >= 150 && in.y < 150;
    wasTouch = in.touching;
    shake = fmaxf(0, shake - 0.0011f);
    float want = fmaxf(0, n * HD - 62); cam += (want - cam) * 0.08f;
    camX += ((n ? xs[n - 1] - 200 : 0) - camX) * 0.04f;
    phase += 0.034f + (np > 1 ? 0.0017f * (n < 60 ? n : 60) : 0.0011f * (n < 26 ? n : 26)); // entre varios sigue acelerando: que no se eternice
    if (st == HANG) {
        x = hangX(); y = HANGY; vy = 0;
        if (!endT && age > NEWT && ((in.down & (KEY_A | KEY_DOWN)) || pen)) { st = FALL; age = 0; cue(SFX_UNDISC, 0.8f + 0.06f * cur); }
        return true;
    }
    if (st == OVER) return true;
    vy += 0.42f; y += vy;
    float land = FLOOR - n * HD - HD / 2.0f + cam;
    if (st == FALL && y >= land) {
        float d = x - topX(), e = fabsf(d) / (topW() / 2);
        if (e > 0.92f || n == MAXD) { st = SLIP; vxs = d > 0 ? 2.1f : -2.1f; vy = -2.4f; rot = 0; y = land; cue(SFX_EDGE, 1); return true; }
        xs[n] = x - sway(n ? n - 1 : 0); kind[n++] = cur;
        bool nail = e < 0.13f || (n == 1 && e < 0.4f);
        points += nail ? 3 : 2; if (points > 100) points = 100;
        if (nail) shake = fmaxf(0, shake - 0.3f); else if (e > 0.3f && n > 1) shake += (e - 0.3f) * 1.1f;
        cue(SFX_DISC, 0.72f + 0.107f * cur);
        if (shake >= 1) { shake = 0.4f; n--; x = xs[n]; st = SLIP; vxs = d > 0 ? 1.7f : -1.7f; vy = -1.5f; rot = 0; return true; }
        gameDone[who_]++;
        if (nail) tell(TX_MJ_BIEN, LEAF, NULL); else if (shake > 0.55f) tell(TX_MJ_TO_TIEMBLA, RGB(176, 108, 0), NULL); else if (e > 0.6f) tell(TX_MJ_TO_JUSTO, RGB(176, 108, 0), NULL);
        turn(); fresh();
    } else if (st == SLIP) {
        x += vxs; rot += vxs * 0.045f;
        if (y > 250) { lost(); if (endT) { st = OVER; age = 0; } else { turn(); fresh(); } }
    }
    return true;
}
// ---------- Dibujo ----------
static void plateAt(float cx, float cy, int k) { // tumbado, visto de canto
    float w = width(k); u32 c = discColor(k);
    outline(cx - w / 2, cy - HD / 2.0f, w, HD, 4, 2, INK, c);
    rect(cx - w / 2 + 6, cy - 3.5f, w - 12, 2, mix(c, WHITE, 0.55f));
    char b[8]; if (w > 60) { float q = textW(F13, fmtW(DISC[k], b)) + 8; rrect(cx - q / 2, cy - 5, q, 10, 3, c); text(F13, cx, cy - 8, C, discText(k), b); }
}
static void tumble(float cx, float cy, int k, float a) { // girando mientras cae
    float w = width(k) / 2, dx = cosf(a), dy = sinf(a);
    line(cx - dx * w, cy - dy * w, cx + dx * w, cy + dy * w, HD, INK);
    line(cx - dx * (w - 2), cy - dy * (w - 2), cx + dx * (w - 2), cy + dy * (w - 2), HD - 4, discColor(k));
}
static const Who *player(void) { return np > 1 ? &gameWho[who_] : &whoNow; }
static void top(void) {
    char b[48];
    float fl = FLOOR + cam;
    // la pared: marcas de altura cada cinco discos
    for (int i = 5; i < MAXD; i += 5) { float q = fl - i * HD; if (q < 30 || q > 214) continue; for (int k = 0; k < 9; k++) rect(118 + k * 19, q - 1, 9, 2, C2D_Color32(142, 94, 56, 90)); textf(F13, 112, q - 9, R, SOFT, "%d", i); }
    if (fl < 240) { rect(0, fl - 1, 400, 2, INK); rect(0, fl + 1, 400, 215 - fl > 0 ? 215 - fl : 0, RGB(222, 172, 96)); }
    // la plataforma de quien juega sube con la torre
    float py = 190 + 1.5f * sinf(tick * 0.05f) * clamp01(cam / 20);
    for (int s = -1; s <= 1; s += 2) { line(45 + s * 33, 26, 45 + s * 33, py, 4, INK); line(45 + s * 33, 26, 45 + s * 33, py, 1.8f, TRACK); }
    bool bad = st == SLIP || (st == OVER && np < 2);
    whoDraw(player(), bad ? FA_OOPS : st == OVER ? FA_WIN : say == TX_MJ_BIEN && sayT > 30 ? FA_WIN : shake > 0.5f || st == FALL ? FA_PUSH : FA_CALM, 45, py + 1, 0.86f, sayAge);
    outline(5, py, 80, 10, 4, 2, INK, STEEL);
    // la base y la torre
    if (fl < 260) outline(136 - camX, fl - 1, 128, 9, 3, 2, INK, RGB(104, 112, 130));
    for (int i = 0; i < n; i++) { float cy = fl - i * HD - HD / 2.0f; if (cy > 222) continue; plateAt(xs[i] + sway(i) - camX, cy, kind[i]); }
    if (shake > 0.45f && n) for (int s = -1; s <= 1; s += 2) for (int k = 0; k < 2; k++) { float cx = topX() - camX + s * (topW() / 2 + 8 + k * 6 + (tick / 5 % 2) * 2), cy = fl - n * HD + 8; line(cx, cy - 5, cx + s * 2, cy + 9, 2.2f, HOT); }
    // la cuerda, el gancho y el disco
    float hx = hangX() - camX, hyy = HANGY - 30;
    float up = st == HANG ? (1 - ease(clamp01(age / (float)NEWT))) * -86 : 0;
    line(200, 10, hx, hyy + up, 5, INK); line(200, 10, hx, hyy + up, 2.4f, RGB(206, 158, 92));
    disc(hx, hyy + up, 6.5f, INK); disc(hx, hyy + up, 4, SUN);
    if (st == HANG) {
        float w = width(cur) / 2 - 8;
        for (int s = -1; s <= 1; s += 2) line(hx, hyy + up + 5, hx + s * w, HANGY + up - 5, 2, INK);
        plateAt(hx, HANGY + up, cur);
    } else if (st == FALL) { plateAt(x - camX, y, cur); for (int k = -1; k <= 1; k++) line(x - camX + k * 22, y - 14, x - camX + k * 22, y - 14 - vy * 2.5f, 2, C2D_Color32(92, 40, 46, 90)); }
    else if (st == SLIP) tumble(x - camX, y, cur, rot);
    // lo que lleva
    card(336, 32, 56, 56, 9, 3, CARD, CARD_E);
    text(F13, 364, 35, C, SOFT, T(TX_MJ_TO_ALTO));
    float z = st == HANG && age < 14 && n && last != -2 ? 1 + 0.18f * sinf(age / 14.0f * 3.1416f) : 1; tk = z; textf(F28, 364, 50, C, INK, "%d", n); tk = 1;
    if (np > 1) { headBar(NULL, T(TX_MJ_TORRE), NULL, 0); }
    else { gameHead((left + 59) / 60, T(TX_MJ_TORRE), NULL); for (int i = 0; i < 3; i++) { float q = 388 - (2 - i) * 21; C2D_ViewReset(); disc(q - 2, 12.5f, 8.5f, INK); disc(q - 2, 12.5f, 6.5f, i < fallen ? HOT : CARD); bodyView(); } }
    if (sayT) { snprintf(b, sizeof b, T(say), sayName ? sayName : ""); gameSay(b, sayC, sayAge); }
    else if (np > 1 && st == HANG) { snprintf(b, sizeof b, T(TX_MJ_TO_TURNO), gameName[who_]); gameSay(b, whoColor(&gameWho[who_]), age); }
    animate();
}
static void bottom(void) {
    char b[24];
    card(10, 8, 130, 194, 10, 4, WHITE, CARD_E);
    if (np > 1) for (int i = 0; i < np; i++) { // quien juega y las vidas que le quedan
        float h = 30, q = 14 + i * h + (6 - np) * 4 * (i + 1) * 0.5f;
        if (i == who_) rrect(14, q, 122, 27, 7, SUN);
        textFit(F16, 20, q + 5, L, !lives[i] ? SOFT : INK, gameName[i], 62);
        for (int k = 0; k < LIVES; k++) { disc(95 + k * 16, q + 13.5f, 6.5f, lives[i] ? INK : CARD_E); disc(95 + k * 16, q + 13.5f, 4.8f, k < lives[i] ? whoColor(&gameWho[i]) : CARD); }
        if (!lives[i]) line(20, q + 15, 20 + fminf(62, textW(F16, gameName[i])), q + 15, 2, SOFT);
    } else { // la torre entera
        float h = n ? fminf(8, 158.0f / n) : 8;
        rect(24, 188, 102, 3, INK);
        float lo = 136, hi = 264; for (int i = 0; i < n; i++) { lo = fminf(lo, xs[i] - width(kind[i]) / 2); hi = fmaxf(hi, xs[i] + width(kind[i]) / 2); }
        float zz = fminf(0.62f, 114 / (hi - lo)), mid = (lo + hi) / 2;
        for (int i = 0; i < n; i++) { float w = width(kind[i]) * zz, cx = 75 + (xs[i] - mid) * zz; if (h > 4) { rect(cx - w / 2, 188 - (i + 1) * h, w, h, INK); rect(cx - w / 2 + 1, 188 - (i + 1) * h + 1, w - 2, h - 1, discColor(kind[i])); } else rect(cx - w / 2, 188 - (i + 1) * h, w, h, discColor(kind[i])); }
        snprintf(b, sizeof b, TN(TX_MJ_TO_DISCOS, n), n); text(F16, 75, 10, C, INK, b);
    }
    bool on = st == HANG && age > NEWT && !endT;
    btnKey = KEY_A; float g = confirmButton(on, 152, 8, 156, 134, 18, SUN, SUN_E);
    text(F28, 230 + g, 44 + g, C, on ? HOT : SOFT, T(TX_MJ_TO_SOLTAR)); keyTag(230 + g, 96 + g, "A", false);
    card(152, 152, 156, 50, 9, 3, CARD, CARD_E);
    text(F16, 164, 167, L, SOFT, T(TX_MJ_TO_LUEGO)); discFront(276, 177, 13 + 7 * sqrtf(DISC[nxt] / 2500.0f), nxt, F13);
    gameFoot(NULL, NULL);
}
const Game gameTower = {"torre", TX_MJ_TORRE, TX_MJ_TORRE_COMO, G_ACTION, 30, 120, 6, enter, update, top, bottom, result, leave};
