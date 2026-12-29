// A la barra: manten pulsado para subir y suelta en la zona verde. El agarre se gasta; colgado sin pulsar, se recupera.
#include <math.h>
#include "juego.h"
#include "personaje.h"
#include "ui.h"
#include "cuerpo.h"
enum { FALL = 16, OFF = 180, NOTE = 50, HOP = 24, BENDS = 15 };
typedef enum { HANG, RISE, DROP, LOOSE } State;
static State st;
static int left, total, reps, streak, score, t0;  // t0: cuadros en este estado
static float h, from, speed, grip, zone, half;    // altura de 0 a 1; zona verde: centro y media altura
static int note, noteT, puff;                     // aviso de la ultima: 0 corta, 1 pasada, 2 buena, 3 perfecta
static float bent;                                // cuanto se dobla ahora la barra
static bool armed;                                // ha soltado desde la ultima: no vale dejarlo pulsado

static void deal(void) { // la siguiente: mas estrecha y mas rapida, y desde la sexta, nunca igual
    float k = clamp01(reps / 30.0f);
    half = 0.105f - 0.055f * k;
    speed = 1 / (52 - 22 * k);
    zone = 0.78f;
    if (reps > 5) { speed *= 0.86f + gameRnd(29) / 100.0f; zone = 0.70f + gameRnd(17) / 100.0f; }
}
static bool enter(const GameIn *g) {
    left = total = g->frames;
    reps = streak = score = t0 = noteT = puff = 0;
    st = HANG;
    h = bent = 0; grip = 1; armed = false;
    deal();
    return true;
}
static void leave(void) {}
static int points(void) { // 125 aciertos en un minuto son 100; con menos tiempo, en proporcion
    int p = total > 0 ? (int)(score * 2880L / total) : 0;
    return p > 100 ? 100 : p;
}
static GameOut result(void) { int p = points(); return (GameOut){p, medalOf(p, 25, 45, 70)}; }
static void to(State s) { st = s; t0 = 0; from = h; }
static void let(void) {
    float d = fabsf(h - zone);
    note = h < zone - half ? 0 : h > zone + half ? 1 : d < half * 0.4f ? 3 : 2;
    noteT = NOTE;
    score += note;
    grip -= note == 3 ? 0.05f : note == 2 ? 0.075f : note == 1 ? 0.15f : 0.08f;
    if (note) reps++;
    streak = note >= 2 ? streak + 1 : 0;
    if (note == 3) cue(SFX_SAVE, 1 + 0.02f * (streak < 12 ? streak : 12)); else cue(note == 2 ? SFX_PICK : note ? SFX_ERROR : SFX_EDGE, 1);
    to(DROP);
}
static bool update(void) {
    if (--left <= 0) return false;
    bool press = (in.held & KEY_A) || (in.touching && in.y < 213);
    if (!press) armed = true;
    if (noteT) noteT--;
    t0++;
    if (st == HANG) {
        if (t0 > 14 && grip < 1) grip = fminf(1, grip + 0.0065f); // colgado y quieto
        if (press && armed) { armed = false; deal(); to(RISE); cue(SFX_LIFT, 0.8f + speed * 12); }
    } else if (st == RISE) {
        h = fminf(1, h + speed);
        grip -= h >= 1 ? 0.012f : 0.0012f;
        if (!press) let();
    } else if (st == DROP) {
        h = from * (1 - drop(clamp01(t0 / (float)FALL)));
        if (t0 >= FALL) { h = 0; to(HANG); }
    } else if (t0 >= OFF) { grip = 0.7f; to(HANG); cue(SFX_PIN, 1); }
    if (grip <= 0 && st != LOOSE) { grip = 0; streak = 0; noteT = 0; to(LOOSE); h = 0; cue(SFX_STACK, 1); } // from guarda la altura: cae desde ahi
    return true;
}

// ---------- Dibujo ----------
#define CX 200.0f
static u32 red(u32 c, float k) { return mix(c, RGB(226, 62, 34), k); }
static void top(void) {
    char b[48];
    const float by = 77, gy = 206, S = 1.24f; // barra, suelo y escala
    rect(0, 176, 400, 38, RGB(222, 172, 96)); rect(0, 175, 400, 2, INK);
    float strain = clamp01((1 - grip) * 0.9f + (st == RISE ? h * 0.35f : 0)), bend = streak >= BENDS ? 3 + fminf(5, (streak - BENDS) * 0.4f) + 1.5f * h : 0;
    bent += (bend - bent) * 0.3f; bend = bent;
    for (int s = -1; s <= 1; s += 2) outline(CX + s * 104 - 5, by - 8, 10, gy - by + 4, 3, 2, INK, MQ_STEELD);
    // el cuerpo: de brazos estirados a la barbilla por encima de la barra
    float t = fminf(1.12f, h / 0.72f), arms = 33, sway = st == HANG ? 1.5f * sinf(tick * 0.05f) : 0;
    Look me = whoLook(&whoNow);
    me.skin = red(me.skin, strain * 0.45f); me.skinD = red(me.skinD, strain * 0.45f);
    float sy = arms - (arms - 3) * t, cx = sway, off = 0, hx = 19; // en unidades, desde la barra
    if (st == LOOSE) { float d = clamp01(t0 / 14.0f), u = clamp01((t0 - OFF + 16) / 16.0f); float s0 = arms - (arms - 3) * fminf(1.12f, from / 0.72f); sy = t0 < 20 ? s0 + (arms + 5 - s0) * d * d : arms + 5 * (1 - ease(u)); off = d * (1 - u); cx = 0; }
    bodyAt(CX, by + bend, S, &me);
    float hy = sy + 25;
    float hr = 17 + 4 * strain;
    whoCape((P2){cx, hy}, (P2){cx, sy + 2}, &whoNow, tick);
    whoBack(CX + cx * S, by + bend + (sy - 16) * S, hr, &whoNow);
    if (off > 0) rrect(CX - 30, gy - 8, 60, 7, 3, RGB(178, 128, 62));
    for (int s = -1; s <= 1; s += 2) {
        float bk = (1 - off) * (3 + 3 * fminf(1, t)); // encogidas hacia atras al subir
        mqLeg((P2){cx + s * 5.5f, hy}, (P2){cx + s * 7, hy + 17}, (P2){cx + s * (5.5f + off), hy + 31 - bk}, 90 - s * 25);
    }
    whoTorso((P2){cx, hy}, (P2){cx, sy + 2}, &whoNow);
    P2 hd = {cx, sy - 16};
    mqCap((P2){cx, sy - 2}, (P2){cx, sy - 6}, 9, INK); mqCap((P2){cx, sy - 2}, (P2){cx, sy - 6}, 6, me.skinD);
    // la barra, que se comba con la racha
    float yb = by + bend;
    for (int s = -1; s <= 1; s += 2) { line(CX + s * 108, by, CX + s * 24, yb, 8, INK); }
    line(CX - 25, yb, CX + 25, yb, 8, INK);
    for (int s = -1; s <= 1; s += 2) line(CX + s * 107, by, CX + s * 24, yb, 4.5f, MQ_STEEL);
    line(CX - 25, yb, CX + 25, yb, 4.5f, MQ_STEEL);
    whoFace(CX + hd.x * S, yb + hd.y * S, hr + (st == RISE ? 1.2f * sinf(tick * 0.8f) * strain : 0), &whoNow, st == LOOSE ? FA_OOPS : st == RISE || strain > 0.5f ? FA_PUSH : FA_CALM, strain, tick);
    bodyAt(CX, yb, S, &me);
    for (int s = -1; s <= 1; s += 2) {
        P2 a = {cx + s * 11, sy + 1}, ha = {s * hx, 0};
        if (off > 0) { float w = 5 * sinf(tick * 0.6f + s) * (t0 > 14); ha = mqLerp2(ha, (P2){cx + s * (22 + w), sy + 14 - w}, off); } // sacude las manos
        P2 e = mqJoint(a, ha, 17, 17, off > 0.5f ? -s : s);
        mqArm(a, e, ha); whoHand(e, ha, &whoNow);
    }
    snprintf(b, sizeof b, TN(TX_MJ_DO_REPS, reps), reps);
    gameHead((left + 59) / 60, T(TX_MJ_DOMINADAS), b);
    // subida: la marca y la zona verde
    card(12, 36, 56, 130, 8, 3, CARD, CARD_E);
    text(F13, 40, 38, C, SOFT, T(TX_MJ_DO_SUBIDA));
    outline(31, 57, 18, 102, 5, 2, INK, TRACK);
    float y0 = 157, hh = 98;
    rect(33, y0 - (zone + half) * hh, 14, 2 * half * hh, LEAF);
    rect(33, y0 - (zone + half * 0.4f) * hh, 14, 0.8f * half * hh, RGB(120, 214, 110));
    outline(26, y0 - h * hh - 4, 28, 8, 3, 2, INK, st == RISE ? HOT : SOFT);
    card(332, 36, 56, 62, 8, 3, CARD, CARD_E);
    text(F13, 360, 38, C, SOFT, T(TX_MJ_DO_RACHA));
    textf(F28, 360, 54, C, streak >= BENDS ? HOT : INK, "%d", streak);
    if (noteT && note == 3) for (int i = 0; i < 5; i++) { // estrellas de la perfecta, por encima de la cabeza
        float a = -2.6f + i * 0.515f, d = 34 + (NOTE - noteT) * 0.5f, z = 0.55f * noteT / NOTE;
        C2D_DrawImageAtRotated(C2D_SpriteSheetGetImage(sheet, STAR), CX + d * cosf(a) * 1.5f, yb - 14 + d * sinf(a) * 0.8f, 0, tick * 0.06f, NULL, z, z);
    }
    if (noteT || st == LOOSE) {
        static const Text N[] = {TX_MJ_DO_CORTA, TX_MJ_DO_PASADA, TX_MJ_DO_BUENA, TX_MJ_DO_PERFECTA};
        const char *q = T(st == LOOSE ? TX_MJ_DO_CAE : N[note]);
        float bw = textW(F20, q) + 34, z = back(clamp01((st == LOOSE ? t0 : NOTE - noteT) / 10.0f)), y = 214 + 26 * (1 - z);
        outline(200 - bw / 2, y, bw, 25, 12, 2, WHITE, st == LOOSE || !note ? HOT : note == 1 ? RGB(176, 108, 0) : LEAF);
        text(F20, 200, y - 1, C, WHITE, q);
    }
    animate();
}
static void bottom(void) {
    text(F16, 12, 8, L, INK, T(TX_MJ_DO_AGARRE));
    float x = 20 + textW(F16, T(TX_MJ_DO_AGARRE)), w = 304 - x;
    outline(x, 9, w, 18, 9, 2, INK, TRACK);
    if (grip > 0.02f) rrect(x + 2, 11, fmaxf(14, (w - 4) * grip), 14, 7, grip < 0.25f && tick / 8 % 2 ? WHITE : grip < 0.25f ? HOT : grip < 0.5f ? SUN_E : LEAF);
    bool push = st == RISE, lost = st == LOOSE;
    float d = push ? 5 : 0;
    rrect(66, 45, 188, 126, 62, SHADOW);
    rrect(61, 38 + d, 188, 126, 62, lost ? CARD_E : HOT);
    rrect(65, 42 + d, 180, 118, 58, lost ? TRACK : push && fabsf(h - zone) <= half ? RGB(150, 214, 110) : SUN);
    if (lost) {
        text(F20, 155, 72, C, SOFT, T(TX_MJ_DO_SACUDE));
        textf(F28, 155, 98, C, HOT, "%d", (OFF - t0 + 59) / 60);
    } else {
        text(F28, 155, 60 + d, C, HOT, T(TX_MJ_DO_ARRIBA));
        textWrap(F16, 155, 98 + d, C, INK, T(TX_MJ_DO_COMO), 150, 17);
    }
    textFit(F13, 160, 186, C, SOFT, T(TX_MJ_DO_AVISO), 308);
    gameFoot("A", T(TX_MJ_DO_MANTEN));
}
const Game gamePullup = {"dominadas", TX_MJ_DOMINADAS, TX_MJ_DOMINADAS_COMO, G_ACTION, 30, 60, 1, enter, update, top, bottom, result, leave, .part = EP_FORCE, .par = 45, .fair = true};
