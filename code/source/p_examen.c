// El examen: presentacion, la prueba que viene y la nota, que la levanta tu personaje.
#include <math.h>
#include "juego.h"
#include "ui.h"
#include "core.h"
#include "personaje.h"
static const Text PART[NEP] = {TX_EX_FUERZA, TX_EX_RITMO, TX_EX_CALCULO, TX_EX_MEMORIA, TX_EX_SABER};
#define FIXED(r, g, b) ((u32)(r) | (u32)(g) << 8 | (u32)(b) << 16 | 255u << 24)
static const u32 COL[NEP] = {FIXED(190, 80, 48), FIXED(158, 46, 112), FIXED(24, 124, 170), FIXED(76, 58, 176), FIXED(36, 124, 72)};
enum { GRAB = 40, PRESS = 100, LOCK = 118 }; // cuadros del resultado: la coge, cuenta los kilos y la sube
static void floorBand(void) { rect(0, 176, 400, 38, RGB(222, 172, 96)); rect(0, 175, 400, 2, INK); }
static void badge(int p, float x, float y, bool done, bool now) { // una prueba: su color, y dentro su dibujo
    float r = now ? 19 + 1.2f * sinf(tick * 0.12f) : 16;
    disc(x, y + 2, r + 2, SHADOW); disc(x, y, r + 2, INK); disc(x, y, r, done || now ? COL[p] : TRACK);
    u32 c = done || now ? WHITE : SOFT;
    float z = r / 16;
    if (p == EP_FORCE) { line(x - 8 * z, y, x + 8 * z, y, 3, c); for (int s = -1; s <= 1; s += 2) { rrect(x + s * 6 * z - 2, y - 7 * z, 4, 14 * z, 1.5f, c); rrect(x + s * 10 * z - 1.5f, y - 4 * z, 3, 8 * z, 1, c); } }
    else if (p == EP_RHYTHM) { disc(x - 3 * z, y + 6 * z, 4 * z, c); line(x, y + 6 * z, x, y - 8 * z, 2.4f, c); line(x, y - 8 * z, x + 7 * z, y - 4 * z, 3, c); }
    else if (p == EP_MATH) { line(x - 9 * z, y - 4 * z, x - 1 * z, y - 4 * z, 2.6f, c); line(x - 5 * z, y - 8 * z, x - 5 * z, y, 2.6f, c); line(x + 1 * z, y + 3 * z, x + 9 * z, y + 3 * z, 2.6f, c); line(x + 1 * z, y + 7 * z, x + 9 * z, y + 7 * z, 2.6f, c); }
    else if (p == EP_MEMORY) for (int k = 0; k < 4; k++) rrect(x - 8 * z + k % 2 * 9 * z, y - 8 * z + k / 2 * 9 * z, 7 * z, 7 * z, 2, k == 1 ? mix(c, COL[p], 0.55f) : c);
    else text(F28, x, y - 17, C, c, "?");
}
static void lifter(const ExamView *v) { // la barra sube del pecho a los brazos estirados, y tiembla segun pesa
    int f = v->age;
    float up = f < PRESS ? 0 : back(clamp01((f - PRESS) / (float)(LOCK - PRESS))), hard = clamp01(v->kg / 200.0f), shake = f > GRAB && f < LOCK ? (0.5f + hard) * sinf(tick * 1.1f) : 0;
    bool won = f >= LOCK + 6;
    const float S = 1.12f, X = 200, G = 204, R = 18.5f;
    Look l = whoLook(&whoNow);
    float sq = f < PRESS ? 7 : 7 * (1 - up) + (f < LOCK + 12 && f > LOCK ? 2 : 0);
    P2 hip = {0, -34 + sq}, sh = {shake * 0.4f, hip.y - 21};
    float by = sh.y + 3 - 33 * up, hx = X + sh.x * S, hy = G + (sh.y - 7 - R / S) * S;
    rrect(X - 30, G - 3, 60, 7, 3, SHADOW);
    bodyAt(X, G, S, &l);
    whoCape(hip, sh, &whoNow, tick);
    whoBack(hx, hy, R, &whoNow);
    bodyAt(X, G, S, &l);
    for (int s = -1; s <= 1; s += 2) { P2 h = {hip.x + s * 5, hip.y}, an = {s * 9, -5}; mqLeg(h, mqJoint(h, an, 15, 15, -s), an, 90 - s * 45); }
    whoTorso(hip, sh, &whoNow);
    whoFace(hx, hy, R, &whoNow, won ? FA_WIN : f > GRAB ? FA_PUSH : FA_CALM, won ? 0 : f > GRAB ? 0.4f + 0.6f * hard : 0, tick);
    // la barra pasa por delante: los discos son los de su nota
    float y = G + by * S + shake;
    int kg = v->kg - 20, k = 0;
    static const struct { u8 kg, h; u32 c; } D[] = {{50, 74, FIXED(214, 60, 48)}, {40, 74, FIXED(52, 104, 200)}, {30, 66, FIXED(246, 190, 40)}, {20, 56, FIXED(48, 146, 84)}, {10, 42, FIXED(244, 240, 226)}, {5, 32, FIXED(66, 72, 92)}}; // kilos entre los dos lados
    int nd = 0;
    for (int i = 0, q = kg; i < 6; i++) while (q >= D[i].kg) { q -= D[i].kg; nd++; }
    float ends = 96 + nd * 11;
    line(X - ends, y, X + ends, y, 7, INK); line(X - ends + 1.5f, y, X + ends - 1.5f, y, 4, STEEL);
    for (int i = 0; i < 6; i++) while (kg >= D[i].kg) {
        kg -= D[i].kg;
        for (int s = -1; s <= 1; s += 2) outline(X + s * (84 + k * 11) - 5.5f, y - D[i].h / 2.0f, 11, D[i].h, 3, 1.8f, INK, D[i].c);
        k++;
    }
    for (int s = -1; s <= 1; s += 2) outline(X + s * (84 + k * 11) - 3, y - 6, 6, 12, 2, 1.5f, INK, STEEL);
    bodyAt(X, G, S, &l);
    for (int s = -1; s <= 1; s += 2) {
        P2 a = {sh.x + s * 8.5f, sh.y + 2}, ha = {s * 20, (y - G) / S}, el = mqJoint(a, ha, 17, 17, s);
        mqArm(a, el, ha); whoHand(el, ha, &whoNow);
    }
}
void pExamTop(const ExamView *v) {
    char b[40] = "";
    if (v->step == ES_NEXT) snprintf(b, sizeof b, T(TX_EX_PRUEBA), v->at + 1, v->n);
    headBar(NULL, T(TX_EX_EXAMEN), b, HB_WHO);
    if (v->step == ES_INTRO) {
        card(14, 36, 250, 104, 10, 4, BOARD, CARD_E);
        textWrap(F16, 28, 46, L, INK, T(TX_EX_COMO), 224, 18);
        card(14, 150, 250, 56, 10, 4, CARD, CARD_E);
        if (v->best >= 0) textf(F20, 139, 165, C, HOT, T(TX_EX_MEJOR), v->best);
        else text(F20, 139, 165, C, SOFT, T(TX_MJ_SIN_JUGAR));
        whoDraw(&whoNow, v->age % 260 < 80 ? FA_PUSH : FA_CALM, 328, 206, 1, v->age);
    } else if (v->step == ES_NEXT) {
        int p = v->order[v->at];
        float z = back(clamp01(v->age / 14.0f));
        for (int i = 0; i < v->n; i++) { // las cinco en fila, y por donde vas
            float x = 200 + (i - (v->n - 1) / 2.0f) * 58;
            if (i) line(x - 38, 58, x - 20, 58, 3, i <= v->at ? HOT : TRACK);
            badge(v->order[i], x, 58, i < v->at, i == v->at);
        }
        card(40 + 380 * (1 - z), 90, 320, 116, 10, 4, BOARD, CARD_E);
        float x = 200 + 380 * (1 - z);
        text(F16, x, 98, C, COL[p], T(PART[p]));
        textFit(F28, x, 114, C, INK, T(v->g->name), 300);
        textWrap(F16, x, 152, C, INK, T(v->g->how), 290, 18);
    } else {
        floorBand();
        lifter(v);
        float k = ease(clamp01((v->age - GRAB) / (float)(PRESS - GRAB)));
        int kg = v->age < GRAB ? 0 : (int)(v->kg * k / 5) * 5;
        card(134, 34, 132, 46, 10, 4, CARD, CARD_E);
        tk = v->age > PRESS && v->age < PRESS + 14 ? 1 + 0.2f * sinf((v->age - PRESS) / 14.0f * 3.1416f) : 1;
        textf(F28, 200, 39, C, HOT, "%d kg", kg);
        tk = 1;
        if (v->record && v->age > LOCK + 10) {
            const char *q = T(TX_EX_TU_MEJOR);
            float w = textW(F20, q) + 34, z = back(clamp01((v->age - LOCK - 10) / 10.0f));
            outline(200 - w / 2, 214 + 26 * (1 - z), w, 25, 12, 2, WHITE, HOT); text(F20, 200, 213 + 26 * (1 - z), C, WHITE, q);
        }
    }
    animate();
}
Act pExamBottom(const ExamView *v) {
    bool go = false, done = v->step == ES_RESULT;
    if (done) {
        card(10, 8, 186, 194, 9, 4, WHITE, CARD_E);
        for (int i = 0; i < v->n; i++) {
            int p = v->order[i];
            float y = 21 + i * 36, k = ease(clamp01((v->age - 10 - i * 8) / 30.0f)), w = 84 * v->part[p] / 100.0f * k;
            text(F16, 20, y, L, INK, T(PART[p]));
            outline(96, y + 2, 90, 16, 8, 1.5f, INK, TRACK);
            if (v->part[p] > 0) rrect(98, y + 4, fmaxf(12, w + 2), 12, 6, COL[p]);
        }
        card(204, 8, 106, 118, 9, 4, BOARD, CARD_E);
        bool warm = v->title == TX_EX_CALENTANDO;
        if (!warm) text(F13, 257, 14, C, SOFT, T(TX_EX_ERES));
        float z = back(clamp01((v->age - LOCK) / 16.0f));
        if (z > 0) { tk = z; textWrap(F20, 257, warm ? 42 : 31, C, INK, T(v->title), 98 / fmaxf(z, 0.3f), 20); tk = 1; if (!warm) C2D_DrawImageAtRotated(C2D_SpriteSheetGetImage(sheet, STAR), 257, 108, 0, 0, NULL, 0.95f * z, 0.95f * z); }
        card(204, 136, 106, 66, 9, 4, CARD, CARD_E);
        text(F13, 257, 144, C, SOFT, T(TX_EX_FLOJEAS));
        text(F20, 257, 162, C, HOT, T(PART[v->weak]));
    } else {
        btnKey = KEY_A;
        float g = button(40, 58, 240, 82, 16, SUN, SUN_E);
        text(F28, 160 + g, 81 + g, C, HOT, T(v->step == ES_INTRO ? TX_MJ_JUGAR : TX_MJ_EMPEZAR_YA));
        go = tap(40, 58, 240, 82);
        if (v->step == ES_NEXT) { // empieza sola: lo que queda
            outline(60, 160, 200, 14, 7, 2, INK, TRACK);
            float w = 196 * (1 - clamp01(v->age / 150.0f));
            if (w > 10) rrect(62, 162, w, 10, 5, HOT);
        }
    }
    u32 k = in.down | footer((Hint[]){{"A", T(done ? TX_MJ_OTRA : v->step == ES_NEXT ? TX_MJ_EMPEZAR_YA : TX_MJ_JUGAR), KEY_A}, {"B", T(TX_MJ_SALIR), KEY_B}}, 2);
    return k & KEY_B ? (Act){EA_SALIR, 0, 0} : go || k & KEY_A ? (Act){EA_EMPEZAR, 0, 0} : (Act){0};
}
