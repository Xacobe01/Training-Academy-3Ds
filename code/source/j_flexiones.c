// Flexiones al compas: baja y sube cuando la flecha entra en el marco. Lleva el tiempo la cancion; sin sonido, los cuadros.
#include <math.h>
#include "juego.h"
#include "ui.h"
#include "musica.h"
#include "personaje.h"
enum { BEAT = 60000 / PUSHUP_BPM, BAR = 4 * BEAT, MAX = 110, NOTE = 45, WAIT = 60 };
enum { PERFECT = 55, FINE = 105, LATE = 165 }; // ms de margen, a cada lado
typedef enum { DOWN, UP, FAKE } Kind;
typedef enum { CLEAN, DOUBLE, HOLD, TRICK } Bar;
typedef struct { short beat; u8 kind, got; } Arrow; // got: 0 aun no, 1 dada, 2 perdida
typedef enum { V_NONE, V_MISS, V_WRONG_D, V_WRONG_U, V_FAKE, V_EARLY, V_LATE, V_FINE, V_PERFECT } Verdict;
static Arrow ar[MAX];
static u8 bar[32];
static int n, bars, score, most, streak;
static float ms;                  // por donde va la partida
static int base, lastPos, wait, lastTick; // compas en el que empezo a sonar la cancion; lo que se la espera
static Verdict verdict; static int noteT, oops, hitT; static bool hitUp;
static bool low, wasTouch;        // abajo, y si el lapiz ya estaba puesto
static float body, coachB;        // 0 arriba, 1 abajo: tu y el entrenador
static int pressT[2];

static void put(int beat, Kind k) { if (n < MAX && beat < bars * 4) ar[n++] = (Arrow){beat, k, 0}; }
static void compose(void) { // el primer compas solo suena; luego tres tramos, cada uno mas dificil
    n = 0;
    bar[0] = CLEAN;
    for (int b = 1; b < bars; b++) {
        int part = (b - 1) * 3 / (bars - 1), r = gameRnd(10), at = b * 4;
        Bar k = part == 0 ? CLEAN : part == 1 ? (r < 4 ? HOLD : r < 6 ? DOUBLE : CLEAN) : r < 5 ? DOUBLE : r < 9 ? TRICK : CLEAN;
        if (part && bar[b - 1] == k && k != DOUBLE) k = k == CLEAN ? DOUBLE : CLEAN; // no dos iguales seguidos
        if (b == bars - 1 && k == HOLD) k = CLEAN;
        bar[b] = k;
        if (k == HOLD) { // baja en este y sube al empezar el siguiente
            put(at, DOWN); put(at + 4, UP); put(at + 6, DOWN); put(at + 7, UP);
            bar[++b] = HOLD;
        } else if (k == DOUBLE) { put(at, DOWN); put(at + 1, UP); put(at + 2, DOWN); put(at + 3, UP); }
        else if (k == TRICK) { int f = gameRnd(2); put(at, DOWN); if (f) put(at + 1, FAKE); put(at + 2, UP); if (!f) put(at + 3, FAKE); }
        else { put(at, DOWN); put(at + 2, UP); }
    }
    most = 0;
    for (int i = 0; i < n; i++) if (ar[i].kind != FAKE) most += 3;
}
static bool enter(const GameIn *g) {
    bars = g->frames / (BAR * 60 / 1000);
    if (bars > PUSHUP_LEN / BAR) bars = PUSHUP_LEN / BAR;
    if (bars < 4) bars = 4;
    score = streak = noteT = oops = hitT = 0;
    ms = 0; base = 0; lastPos = -1; wait = WAIT; lastTick = tick;
    low = wasTouch = false; body = coachB = 0; pressT[0] = pressT[1] = 0;
    compose();
    return true;
}
static void leave(void) {}
static int points(void) { return score <= 0 ? 0 : most ? (score * 100 + most / 2) / most : 0; }
static GameOut result(void) { int p = points(); return (GameOut){p, medalOf(p, 45, 70, 88)}; }
static void say(Verdict v) { verdict = v; noteT = NOTE; }
static void clockStep(void) { // la cancion manda: se corrige poco a poco para que las flechas no den tirones
    int p = musicPos();
    if (tick - lastTick > 30) { ms = (int)ms / BAR * BAR; lastPos = -1; wait = WAIT; } // vuelve de la pausa: repite el compas
    lastTick = tick;
    if (p >= 0 && (lastPos < 0 || p < lastPos - 500)) { base = (int)ms / BAR * BAR; ms = base + p; wait = 0; } // acaba de empezar
    else if (wait) { wait--; }
    else {
        ms += 1000 / 60.0f;
        if (p >= 0) { float e = base + p - ms; ms += fabsf(e) > 200 ? e : e * 0.15f; }
    }
    if (p >= 0) lastPos = p;
}
static void press(bool up) {
    pressT[up] = 8;
    low = !up;
    int best = -1; float d = LATE + 1;
    for (int i = 0; i < n; i++) if (!ar[i].got) { float e = fabsf(ms - ar[i].beat * BEAT); if (e < d) { d = e; best = i; } }
    if (best < 0) { // no tocaba nada
        if (streak) streak = 0;
        cue(SFX_EDGE, up ? 1.1f : 0.9f);
        return;
    }
    Arrow *a = &ar[best];
    if (a->kind == FAKE || a->kind != (up ? UP : DOWN)) {
        a->got = 2; streak = 0; oops = 36;
        if (a->kind == FAKE) score -= 2;
        say(a->kind == FAKE ? V_FAKE : a->kind == UP ? V_WRONG_U : V_WRONG_D);
        cue(SFX_ERROR, 1);
        return;
    }
    int g = d <= PERFECT ? 3 : d <= FINE ? 2 : 1;
    a->got = 1; score += g; streak++; hitT = 16; hitUp = up;
    say(g == 3 ? V_PERFECT : g == 2 ? V_FINE : ms < a->beat * BEAT ? V_EARLY : V_LATE);
    cue(g == 3 ? SFX_PICK : SFX_MOVE, up ? 1.25f : 0.95f);
}
static bool update(void) {
    clockStep();
    if (ms >= bars * BAR) return false;
    if (noteT) noteT--;
    if (oops) oops--;
    if (hitT) hitT--;
    for (int k = 0; k < 2; k++) if (pressT[k]) pressT[k]--;
    bool pen = in.touching && !wasTouch && in.y >= 88 && in.y < 210;
    wasTouch = in.touching;
    if (in.down & (KEY_L | KEY_R | KEY_DOWN) || (pen && in.x < 160)) press(false);
    else if (in.down & (KEY_A | KEY_UP) || (pen && in.x >= 160)) press(true);
    bool want = false;
    for (int i = 0; i < n; i++) {
        float e = ms - ar[i].beat * BEAT;
        if (ar[i].kind != FAKE && e >= -60) want = ar[i].kind == DOWN; // el entrenador, clavado
        if (!ar[i].got && e > LATE) { ar[i].got = 2; if (ar[i].kind != FAKE) { streak = 0; oops = 30; say(V_MISS); } }
    }
    body += ((low ? 1 : 0) - body) * 0.3f;
    coachB += ((want ? 1 : 0) - coachB) * 0.3f;
    return true;
}

// ---------- Dibujo ----------
static void pushup(float x, const Who *w, float d, Mood m, float strain, float nod) { // w NULL: el entrenador. x: la punta de los pies; mira a la izquierda
    const float S = 1.32f, gy = 199, R = 24;
    Look l = w ? whoLook(w) : COACH;
    rrect(x - 88 * S, gy - 3, 92 * S, 7, 3, SHADOW);
    P2 an = {-3, -5}, sh; sh.y = -34 + 18 * d; sh.x = an.x - sqrtf(62 * 62 - (sh.y - an.y) * (sh.y - an.y));
    P2 hip = mqLerp2(sh, an, 0.36f), ha = {-62, -3}, el = mqJoint(sh, ha, 15.5f, 15.5f, -1), kn = mqLerp2(hip, an, 0.5f);
    float hx = x + (sh.x - 13) * S, hy = gy + (sh.y - 9 + nod) * S;
    bodyAt(x, gy, S, &l);
    P2 far = {ha.x + 8, ha.y - 1};
    mqArm(sh, mqJoint(sh, far, 15.5f, 15.5f, -1), far);
    mqLeg((P2){hip.x + 3, hip.y}, (P2){kn.x + 3, kn.y - 1}, (P2){an.x + 4, an.y - 1}, 115);
    mqLeg(hip, kn, an, 115);
    if (w) { whoSide(hip, sh, w); whoBack(hx, hy, R, w); whoFace(hx, hy, R, w, m, strain, tick); }
    else { mqTorso(hip, mqLerp2(hip, sh, 0.5f), sh); whoCoach(hx, hy - 1, R); }
    bodyAt(x, gy, S, &l);
    P2 a = {sh.x + 4, sh.y + 2};
    el = mqJoint(a, ha, 15.5f, 15.5f, -1);
    mqArm(a, el, ha); if (w) whoHand(el, ha, w);
}
static void noteSign(float x, float y, float z, u32 c) { // corchea
    disc(x, y, 4.6f * z, c); line(x + 3.6f * z, y, x + 3.6f * z, y - 17 * z, 2.2f * z, c); line(x + 3.6f * z, y - 17 * z, x + 10 * z, y - 12 * z, 2.6f * z, c);
}
static void top(void) {
    char b[16];
    float ph = fmodf(ms, BEAT) / BEAT, hop = (1 - ph) * (1 - ph); // cada golpe, un bote
    rect(0, 176, 400, 38, RGB(222, 172, 96)); rect(0, 175, 400, 2, INK);
    static const struct { short x, y; } P[] = {{24, 62}, {118, 88}, {280, 62}, {372, 84}};
    for (int i = 0; i < 4; i++) noteSign(P[i].x, P[i].y - (i % 2 == (int)(ms / BEAT) % 2 ? 9 * hop : 0), 1 + (streak >= 8 ? 0.25f * hop : 0), i % 2 ? HOT : streak >= 8 ? SUN_E : LEAF);
    pushup(186, NULL, coachB, FA_CALM, 0, 1.4f * hop);
    pushup(384, &whoNow, body, oops ? FA_OOPS : body > 0.5f ? FA_PUSH : streak >= 12 ? FA_WIN : FA_CALM, body * 0.4f, 1.4f * hop);
    int at = ms / BAR;
    static const Text SAY[] = {TX_MJ_FL_SENCILLA, TX_MJ_FL_DOBLE, TX_MJ_FL_PAUSA, TX_MJ_FL_AMAGO};
    int next = fmodf(ms, BAR) > BAR - BEAT && at + 1 < bars ? at + 1 : at; // avisa un golpe antes
    Text s = next == 0 ? TX_MJ_FL_ESCUCHA : bar[next] == HOLD && next && bar[next - 1] == HOLD ? TX_MJ_FL_DOBLE : SAY[bar[next]];
    static Text was; static int since;
    if (s != was) { was = s; since = tick; }
    float z = back(clamp01((tick - since) / 10.0f)), w = textW(F16, T(s)) + 30;
    card(200 - w / 2, 36 - 14 * (1 - z), w, 26, 9, 3, s == TX_MJ_FL_DOBLE ? SUN : s == TX_MJ_FL_AMAGO ? CORAL : CARD, CARD_E);
    text(F16, 200, 39 - 14 * (1 - z), C, INK, T(s));
    snprintf(b, sizeof b, "%d", points());
    gameHead((bars * BAR - (int)ms + 999) / 1000, T(TX_MJ_FLEXIONES), b);
    if (noteT) {
        static const Text N[] = {0, TX_MJ_FL_PERDIDA, TX_MJ_FL_ERA_BAJAR, TX_MJ_FL_ERA_SUBIR, TX_MJ_FL_PICASTE, TX_MJ_FL_PRONTO, TX_MJ_FL_TARDE, TX_MJ_FL_BIEN, TX_MJ_FL_CLAVADA};
        const char *q = T(N[verdict]);
        float bw = textW(F20, q) + 34, k = back(clamp01((NOTE - noteT) / 8.0f)), y = 214 + 26 * (1 - k);
        outline(200 - bw / 2, y, bw, 25, 12, 2, WHITE, verdict >= V_FINE ? LEAF : verdict >= V_EARLY ? RGB(176, 108, 0) : HOT);
        text(F20, 200, y - 1, C, WHITE, q);
    } else if (streak >= 5) textf(F16, 200, 216, C, INK, T(TX_MJ_RACHA), streak);
    animate();
}
#define BLUE_E RGB(28, 84, 140)
static void arrow(float x, float y, float r, int kind, bool dead) {
    u32 f = dead || kind == FAKE ? TRACK : kind == UP ? SUN : SKY, c = dead || kind == FAKE ? SOFT : kind == UP ? INK : WHITE;
    disc(x, y, r + 2, dead ? CARD_E : INK); disc(x, y, r, f);
    float s = kind == UP ? -1 : 1, q = r * 0.52f;
    tri(x - q, y - s * q * 0.7f, x + q, y - s * q * 0.7f, x, y + s * q, c);
    if (kind == FAKE) { line(x - q * 1.3f, y - q * 1.3f, x + q * 1.3f, y + q * 1.3f, 3.4f, HOT); line(x + q * 1.3f, y - q * 1.3f, x - q * 1.3f, y + q * 1.3f, 3.4f, HOT); }
}
static void bottom(void) {
    const float X = 64, Y = 43, PX = 36.0f / BEAT; // el marco, y lo que corre un ms
    card(10, 8, 298, 70, 9, 4, WHITE, CARD_E);
    float ph = fmodf(ms, BEAT) / BEAT, hop = (1 - ph) * (1 - ph);
    line(22, Y, 298, Y, 3, TRACK);
    for (int k = ms / BEAT; k <= (int)(ms / BEAT) + 7; k++) { float x = X + (k * BEAT - ms) * PX; if (x > 20 && x < 300) rect(x - 1, Y - (k % 4 ? 5 : 11), 2, k % 4 ? 10 : 22, TRACK); }
    float g = 1.5f * hop + (hitT ? 3 * hitT / 16.0f : 0);
    outline(X - 18 - g, Y - 27 - g, 36 + 2 * g, 54 + 2 * g, 9, 3, hitT && verdict >= V_FINE ? LEAF : HOT, hitT ? RGB(226, 240, 200) : BOARD);
    for (int i = n - 1; i >= 0; i--) {
        float x = X + (ar[i].beat * BEAT - ms) * PX;
        if (ar[i].got == 1 || x < 26 || x > 292) continue;
        arrow(x, Y, 12, ar[i].kind, ar[i].got == 2);
    }
    if (hitT) { float k = 1 - hitT / 16.0f; arrow(X, Y - 14 * k, 12 * (1 + 0.35f * k) * (1 - k * k), hitUp ? UP : DOWN, false); }
    for (int k = 0; k < 2; k++) {
        float x = k ? 164 : 10, d = pressT[k] || (in.touching && in.y >= 88 && in.y < 206 && (in.x >= 160) == k) ? 4 : 0;
        rrect(x + 4, 94, 146, 110, 14, SHADOW);
        outline(x, 90 + d, 146, 110, 14, 3, k ? SUN_E : BLUE_E, k ? SUN : SKY);
        text(F28, x + 73, 112 + d, C, k ? INK : WHITE, T(k ? TX_MJ_FL_SUBE : TX_MJ_FL_BAJA));
        if (k) keyTag(x + 73, 164 + d, "A", false); else { keyTag(x + 60, 164 + d, "L", true); keyTag(x + 86, 164 + d, "R", true); }
    }
    gameFoot(NULL, NULL);
}
const Game gamePushup = {"flexiones", TX_MJ_FLEXIONES, TX_MJ_FLEXIONES_COMO, G_RHYTHM, 30, 60, 1, enter, update, top, bottom, result, leave, .part = EP_RHYTHM, .par = 85, .fair = true};
