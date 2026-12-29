// En la zona: alterna izquierda y derecha al ritmo que piden. No gana quien corre mas, sino quien clava el esfuerzo.
#include <math.h>
#include "juego.h"
#include "ui.h"
#include "personaje.h"
enum { GRACE = 100, FEET = 40 };
static int left, total, inside, counted, goal, goalT, goalAge, last, sinceStep, steps, badT, okT, stage;
static float rate, eff, run, half;  // pasos por segundo; esfuerzo, de 0 a 4; giro de las piernas; media zona
static bool wasTouch;
static int pressT[2];
// Cada zona, un paso por segundo de ancho: suave 1 a 2, moderado 2 a 3, fuerte 3 a 4. El maximo no se pide nunca.
static void pickGoal(void) {
    int g; do g = gameRnd(3); while (g == goal);
    goal = g; goalAge = 0; stage++;
    goalT = 660 - stage * 45; if (goalT < 330) goalT = 330;
    half = 0.5f - 0.03f * stage; if (half < 0.32f) half = 0.32f;
}
static bool enter(const GameIn *g) {
    left = total = g->frames;
    inside = counted = steps = badT = okT = stage = 0; sinceStep = 99; last = -1; goal = 1; wasTouch = false;
    rate = eff = run = 0; pressT[0] = pressT[1] = 0;
    pickGoal(); goal = 0;
    return true;
}
static void leave(void) {}
static int points(void) { int p = counted ? (int)(inside * 106L / counted) : 0; return p > 100 ? 100 : p; }
static GameOut result(void) { int p = points(); return (GameOut){p, medalOf(p, 45, 68, 86)}; }
static float middle(void) { return goal + 0.5f; }
static bool update(void) {
    if (--left <= 0) return false;
    bool pen = in.touching && !wasTouch && in.y >= 82 && in.y < 210;
    wasTouch = in.touching;
    int foot = in.down & (KEY_L | KEY_LEFT) || (pen && in.x < 160) ? 0 : in.down & (KEY_R | KEY_RIGHT | KEY_A) || (pen && in.x >= 160) ? 1 : -1;
    for (int k = 0; k < 2; k++) if (pressT[k]) pressT[k]--;
    if (badT) badT--;
    sinceStep++;
    if (foot >= 0) {
        pressT[foot] = 7;
        if (foot == last) { badT = FEET; cue(SFX_EDGE, 1); }
        else {
            if (sinceStep < 90) rate += (60.0f / sinceStep - rate) * (steps < 3 ? 0.6f : 0.35f); else rate = 1;
            last = foot; sinceStep = 0; steps++;
            cue(SFX_MOVE, foot ? 1.12f : 0.94f);
        }
    }
    float now = sinceStep > 1 ? fminf(rate, 72.0f / sinceStep) : rate; // si dejas de pisar, baja
    if (sinceStep > 72) rate = now = fmaxf(0, 1 - (sinceStep - 72) / 60.0f);
    eff += (fmaxf(0, fminf(4, now - 1)) - eff) * 0.07f;
    float turnTo = (steps + (steps ? fminf(1, sinceStep * rate / 60) : 0)) * 3.1416f; // entre pisada y pisada sigue al ritmo que lleva
    run += fmaxf(0, (turnTo - run) * 0.22f);
    goalAge++;
    bool ok = fabsf(eff - middle()) <= half && now > 1.05f;
    if (goalAge > GRACE) { counted++; if (ok) inside++; }
    okT = ok ? okT + 1 : 0;
    if (--goalT <= 0 && left > 240) { pickGoal(); cue(SFX_PAGE, 1); }
    return true;
}

// ---------- Dibujo ----------
static const u32 *zoneC(void) { static u32 c[4]; c[0] = SKY; c[1] = LEAF; c[2] = SUN_E; c[3] = HOT; return c; }
static const Text ZONE[4] = {TX_MJ_ZO_SUAVE, TX_MJ_ZO_MODERADO, TX_MJ_ZO_FUERTE, TX_MJ_ZO_MAXIMO};
static void heart(float x, float y, float r, u32 c) { for (int s = -1; s <= 1; s += 2) disc(x + s * r * 0.5f, y - r * 0.25f, r * 0.58f, c); tri(x - r * 1.02f, y, x + r * 1.02f, y, x, y + r * 1.05f, c); }
static void top(void) {
    char b[32];
    const float X = 196, G = 180, S = 1.2f, R = 20;
    rect(0, 176, 400, 38, RGB(222, 172, 96)); rect(0, 175, 400, 2, INK);
    // la cinta
    rrect(112, 200, 186, 6, 3, SHADOW);
    outline(108, 184, 190, 14, 6, 2, INK, RGB(104, 112, 130));
    for (int i = 0; i < 7; i++) { float x = 118 + fmodf(i * 26 + 1000 - fmodf(run * 13, 182), 182) ; if (x < 288) rect(x, 187, 8, 3, STEEL); }
    line(284, 188, 296, 100, 9, INK); line(284, 188, 296, 100, 5.5f, STEEL); outline(280, 92, 38, 15, 4, 2, INK, SKY); line(276, 128, 292, 128, 7, INK); line(276, 128, 292, 128, 4, STEEL);
    if (eff > 1.2f) for (int i = 0; i < 3; i++) { float k = fmodf(tick * (2 + eff) + i * 37, 80); line(126 - k, 96 + i * 22, 126 - k - 16, 96 + i * 22, 2.5f, C2D_Color32(178, 128, 62, 130)); }
    // corriendo hacia la derecha, con la cara de frente
    Look l = whoLook(&whoNow);
    static float sp; sp += ((sinceStep > 66 ? 0.05f : 0.6f + eff * 0.13f) - sp) * 0.12f;
    float bob = 2.2f * fabsf(sinf(run)) * sp, ln = 2 + 1.6f * eff;
    P2 hip = {0, -36 - bob}, sh = {ln, hip.y - 20};
    float hx = X + (sh.x + 1.5f) * S, hy = G + (sh.y - 7 - R / S) * S;
    whoCape(hip, sh, &whoNow, tick * 2);
    bodyAt(X, G, S, &l);
    whoBack(hx, hy, R, &whoNow);
    bodyAt(X, G, S, &l);
    for (int k = 1; k >= 0; k--) { // la pierna y el brazo de atras, primero
        float a = run + (k ? 3.1416f : 0), sw = sinf(a), lift = fmaxf(0, cosf(a));
        float th = 90 - 44 * sp * sw - 16 * sp * lift, kn = th + (12 + 70 * lift * sp + 14 * fmaxf(0, -sw) * sp);
        P2 q = mqPolar(hip, 17, th), f = mqPolar(q, 16, kn);
        if (f.y > -3) f.y = -3;
        P2 as = {sh.x + (k ? 3 : -3), sh.y + 2}, e = mqPolar(as, 13, 92 + 58 * sp * sw), h = mqPolar(e, 12, 92 + 58 * sp * sw - 40 - 45 * sp);
        if (k) mqArm(as, e, h);
        mqLeg(hip, q, f, kn - 90);
        if (!k) { whoTorso(hip, sh, &whoNow); mqArm(as, e, h); whoHand(e, h, &whoNow); }
    }
    whoFace(hx, hy, R, &whoNow, badT ? FA_OOPS : okT > 60 ? (eff > 2 ? FA_PUSH : FA_WIN) : eff > 1.8f ? FA_PUSH : FA_CALM, clamp01(eff / 4), tick);
    // pulso y objetivo
    int bpm = 88 + (int)(eff * 26);
    static float beat; beat += bpm / 3600.0f; if (beat > 1) beat -= 1;
    card(12, 34, 84, 84, 9, 3, CARD, CARD_E);
    text(F13, 54, 36, C, SOFT, T(TX_MJ_ZO_PULSO));
    heart(54, 70, 14 + 3 * (1 - beat) * (1 - beat), HOT);
    textf(F20, 54, 90, C, INK, "%d", bpm);
    float z = goalAge < 14 ? 1 + 0.2f * sinf(goalAge / 14.0f * 3.1416f) : 1;
    card(306, 34, 84, 48, 9, 3, goalAge < GRACE && goalAge / 10 % 2 ? SUN : CARD, CARD_E);
    text(F13, 348, 36, C, SOFT, T(TX_MJ_ZO_OBJETIVO));
    tk = z; textFit(F16, 348, 56, C, goal == 0 ? RGB(28, 84, 140) : goal == 1 ? LEAF_E : RGB(176, 96, 0), T(ZONE[goal]), 78); tk = 1;
    snprintf(b, sizeof b, T(TX_MJ_ZO_DENTRO), inside / 60);
    gameHead((left + 59) / 60, T(TX_MJ_ZONA), b);
    static Text was; static int age;
    Text s = badT ? TX_MJ_ZO_CAMBIA : okT ? TX_MJ_ZO_AHI : eff < middle() ? TX_MJ_ZO_MAS : TX_MJ_ZO_MENOS;
    if (s != was) { was = s; age = 0; } else age++;
    gameSay(T(s), s == TX_MJ_ZO_AHI ? LEAF : s == TX_MJ_ZO_MENOS || s == TX_MJ_ZO_CAMBIA ? HOT : RGB(176, 108, 0), age);
    animate();
}
static void bottom(void) {
    const float X0 = 20, W = 69.5f;
    const u32 *c = zoneC();
    card(10, 8, 298, 66, 9, 4, WHITE, CARD_E);
    for (int i = 0; i < 4; i++) {
        textFit(F13, X0 + (i + 0.5f) * W, 11, C, i == goal ? INK : SOFT, T(ZONE[i]), W - 4);
        rrect(X0 + i * W + 1, 30, W - 2, 18, 4, i == goal ? c[i] : mix(c[i], WHITE, 0.65f));
    }
    float zx = X0 + (middle() - half) * W, zw = 2 * half * W; // lo que cuenta, cada vez mas estrecho
    outline(zx - 1, 27, zw + 2, 24, 6, 2.5f, INK, c[goal]);
    float x = X0 + fminf(3.95f, eff) * W;
    if (x < X0 + 5) x = X0 + 5;
    tri(x - 10, 69, x + 10, 69, x, 44, INK); tri(x - 6, 66.5f, x + 6, 66.5f, x, 50, okT ? SUN : WHITE);
    for (int k = 0; k < 2; k++) {
        bool next = last < 0 ? k == 0 : last != k;
        float px = k ? 164 : 10, d = pressT[k] ? 4 : 0;
        u32 f = k ? CORAL : SKY, e = k ? RGB(158, 48, 26) : RGB(28, 84, 140);
        rrect(px + 4, 90, 146, 114, 14, SHADOW);
        outline(px, 86 + d, 146, 114, 14, 3, e, next ? f : mix(f, WHITE, 0.45f));
        text(F28, px + 73, 110 + d, C, WHITE, T(k ? TX_MJ_ZO_DER : TX_MJ_ZO_IZQ));
        keyTag(px + 73, 164 + d, k ? "R" : "L", true);
    }
    gameFoot(NULL, NULL);
}
const Game gameZone = {"zona", TX_MJ_ZONA, TX_MJ_ZONA_COMO, G_ACTION, 30, 60, 1, enter, update, top, bottom, result, leave, .part = EP_RHYTHM, .par = 80, .fair = true};
