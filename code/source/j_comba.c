// Comba turbo: salta cuando la cuerda va a pasar. Acelera, cambia de ritmo y pide dobles. Tres fallos y fuera.
#include <math.h>
#include "juego.h"
#include "ui.h"
#include "personaje.h"
enum { AIR = 24, AIR2 = 42, GAP = 16, TRIP = 70, SAYT = 70, NEAR = 5, SOON = 8, LATE = 5, REST = 4 }; // cuadros en el aire: toque y mantenido; entre las dos pasadas de un doble. SOON y LATE: lo que se perdona por pronto y por tarde; REST: con los pies en el suelo, o no se perdona
static int left, total, turn, turns, period, jumps, lives, score, air, airT, tripT, sayT, sayAge, gold, passes; // turn: cuadros de esta vuelta
static Text say;
static bool dbl, nextDbl, good, holding;
static bool saved, bounce; // pulsado un pelin antes de caer: salta al tocar el suelo. bounce: este salto ya salio asi, y dos seguidos no valen
static int extra, due, feet; // toques de mas en el ultimo salto, cuadros que la cuerda espera en los pies y cuadros en el suelo: a quien machaca no se le perdona nada
static float ropeB; // angulo de la cuerda para dibujar, en vueltas

static void announce(Text t) { say = t; sayT = SAYT; sayAge = 0; }
static int speedOf(int n) { // de 1 a 1,7 vueltas por segundo, y de vez en cuando un tramo lento
    int b = 60 - n * 3 / 5;
    if (b < 36) b = 36;
    if (n > 20 && n / 8 % 3 == 2) b += 12;
    return b;
}
static bool enter(const GameIn *g) {
    left = total = g->frames;
    turn = turns = jumps = score = air = airT = tripT = sayT = gold = passes = 0;
    lives = 3; period = speedOf(0) + 20; // la primera, con tiempo
    dbl = nextDbl = false; good = true; holding = saved = bounce = false; extra = due = 0; feet = REST; ropeB = 0;
    return true;
}
static void leave(void) {}
static GameOut result(void) { int p = (int)(score * 2300L / total); if (p > 100) p = 100; return (GameOut){p, medalOf(p, 40, 70, 90)}; }
static void trip(void) {
    lives--; tripT = TRIP; air = 0; passes = 0; nextDbl = saved = bounce = false; extra = due = 0; feet = REST;
    announce(TX_MJ_CB_ENREDO); cue(SFX_ERROR, 1);
}
static void jump(void) {
    int d = period - turn;
    air = AIR2; airT = extra = 0; bounce = saved; saved = false;
    good = d >= AIR / 2 - NEAR && d <= AIR / 2 + NEAR;
    cue(SFX_LIFT, 1.1f);
}
static bool update(void) {
    if (--left <= 0) return false;
    if (sayT) { sayT--; sayAge++; }
    if (gold) gold--;
    bool held = (in.held & KEY_A) || (in.touching && in.y < 213), press = held && !holding;
    holding = held;
    if (tripT) { if (--tripT == 0) { if (!lives) return false; turn = 0; turns++; dbl = false; period = speedOf(turns) + 14; } return true; }
    if (air) { // en el aire; mantener alarga el salto
        int len = held && air == AIR2 ? AIR2 : AIR;
        if (press) saved = ++extra == 1 && !bounce && len - airT <= SOON;
        if (++airT >= len) { air = feet = 0; if (saved) jump(); }
        else if (!held && airT < AIR) air = AIR;
    } else if (press) jump();
    else feet++;
    if (++turn == period || (dbl && turn == period + GAP)) { // la cuerda pasa por debajo
        if (!air || (airT < 2 && !due)) {
            if (turn == period && feet >= REST && due < LATE) { due++; turn--; return true; } // un pelin tarde: aun vale
            trip(); return true;
        }
        due = 0;
        passes++;
        bool last = !dbl || passes == 2;
        if (last) { jumps++; int k = (good ? 2 : 1) + (dbl ? 1 : 0); score += k; if (good || dbl) gold = 24; cue(dbl ? SFX_SAVE : SFX_PICK, 0.95f + 0.02f * (jumps % 16)); }
        if (last) {
            int was = period;
            turn = passes = 0; turns++; period = speedOf(turns);
            dbl = nextDbl;
            nextDbl = !dbl && turns > 7 && gameRnd(6) == 0;
            if (dbl) period += 14;
            if (nextDbl) announce(TX_MJ_CB_DOBLE);
            else if (!dbl && period - was > 8 && turns > 20) announce(TX_MJ_CB_LENTO);
            else if (turns % 12 == 0) announce(TX_MJ_CB_RAPIDO);
        }
    }
    return true;
}

// ---------- Dibujo ----------
static void rope(float x, float gy, float z, float th, float up, u32 c) { // de mano a mano, que suben con el salto; por abajo, siempre hasta el suelo. th en vueltas: 0 abajo, 0,5 arriba
    enum { N = 14 };
    float k = cosf(th * 6.2832f), hy = gy - up - 45 * z, H = k > 0 ? (46 * z + up) * k : 100 * z * k, W = 27 * z, px = 0, py = 0;
    for (int j = 0; j < 2; j++) for (int i = 0; i <= N; i++) {
        float s = i / (float)N, a = sinf(s * 3.1416f), qx = x + (s * 2 - 1) * W * (1 + 0.45f * a), qy = hy + H * powf(fmaxf(0, a), 0.6f);
        if (i) line(px, py, qx, qy, j ? 2.2f * z : 4.6f * z, j ? c : INK);
        px = qx; py = qy;
    }
}
static void skipper(const Who *w, float x, float gy, float z, float th, float up, Mood m, u32 c) {
    float f = th - floorf(th);
    bool behind = f < 0.5f; // sube por la espalda y baja por delante
    if (behind) rope(x, gy, z, th, up, c);
    whoJump(w, m, x, gy, z, 0, up);
    if (!behind) rope(x, gy, z, th, up, c);
}
static float hopOf(int t, int n, float h) { float k = t / (float)n; return k <= 0 || k >= 1 ? 0 : 4 * h * k * (1 - k); }
static void top(void) {
    char b[24];
    rect(0, 176, 400, 38, RGB(222, 172, 96)); rect(0, 175, 400, 2, INK);
    for (int s = 0; s < 2; s++) { // los de fondo, que tambien se enredan
        const Who w = whoStart(s ? 2 : 5);
        int n = s ? 52 : 64, c = (tick + s * 97) % (n * 9), t = c % n;
        bool bad = c / n == 7 || c / n == 8;
        skipper(&w, s ? 330 : 70, 190, 0.74f, bad ? 0.06f : t / (float)n, bad ? 0 : hopOf((t + 11) % n, 22, 12), bad ? FA_OOPS : FA_SKIP, s ? LEAF : SKY);
    }
    float th = tripT ? 0.05f : !turns && turn < 20 ? 0.5f : dbl && turn > period ? (turn - period) / (float)GAP : dbl && turn > period - GAP ? 1 - (period - turn) / (float)GAP * 0.5f : dbl ? 0.5f * turn / (period - GAP) : turn / (float)period;
    int dur = air == AIR2 && airT > AIR / 2 && holding ? AIR2 : AIR;
    static float up;
    float want = air ? hopOf(airT, dur, dur == AIR2 ? 34 : 22) : 0;
    up += (want - up) * 0.6f;
    skipper(&whoNow, 200, 207, 1.02f, th, up, tripT ? FA_OOPS : FA_SKIP, HOT);
    snprintf(b, sizeof b, TN(TX_MJ_CB_SALTOS, jumps), jumps);
    gameHead((left + 59) / 60, T(TX_MJ_COMBA), b);
    misses(3 - lives, 3);
    if (sayT) gameSay(T(say), say == TX_MJ_CB_ENREDO ? HOT : say == TX_MJ_CB_DOBLE ? LEAF : RGB(176, 108, 0), sayAge);
    animate();
}
static void bottom(void) {
    const float X = 160, Y = 100, R = 74;
    enum { N = 48 };
    float d = holding && !tripT ? 4 : 0, end = dbl ? period + GAP : period;
    disc(X + 4, Y + 9, R + 14, SHADOW); disc(X, Y + 3 + d * 0.5f, R + 14, tripT ? CARD_E : SUN_E); disc(X, Y + d, R + 11, tripT ? TRACK : SUN);
    // el anillo: donde va la cuerda, y en verde cuando hay que pulsar
    float from = (period - AIR + 3) / end, mid0 = (period - AIR / 2 - NEAR) / end, mid1 = (period - AIR / 2 + NEAR) / end, at = turn / end;
    for (int i = 0; i < N; i++) {
        float t = (i + 0.5f) / N, a = i * 6.2832f / N - 1.5708f, a2 = a + 6.2832f / N + 0.02f;
        bool zone = t >= from && t * end <= period - 2, best = t >= mid0 && t <= mid1, holdz = dbl && t * end > period - 2;
        u32 c = tripT ? CARD_E : best ? LEAF : zone ? RGB(150, 206, 120) : holdz ? CORAL : t <= at ? HOT : RGB(250, 236, 170);
        line(X + R * cosf(a), Y + d + R * sinf(a), X + R * cosf(a2), Y + d + R * sinf(a2), best ? 12 : 9, c);
    }
    if (!tripT) { float a = at * 6.2832f - 1.5708f; disc(X + R * cosf(a), Y + d + R * sinf(a), 10, INK); disc(X + R * cosf(a), Y + d + R * sinf(a), 7.5f, WHITE); }
    disc(X, Y + d, 52, INK); disc(X, Y + d, 49.5f, gold ? RGB(190, 228, 160) : CARD);
    const char *w = T(dbl ? TX_MJ_CB_MANTEN : TX_MJ_CB_SALTA);
    bool wide = textW(F28, w) > 86;
    textFit(wide ? F20 : F28, X, Y + d - (wide ? 13 : 18), C, tripT ? SOFT : HOT, w, 90);
    gameFoot("A", T(TX_MJ_CB_SALTAR));
}
const Game gameRope = {"comba", TX_MJ_COMBA, TX_MJ_COMBA_COMO, G_ACTION, 30, 60, 1, enter, update, top, bottom, result, leave, .part = EP_RHYTHM, .par = 75, .fair = true};
