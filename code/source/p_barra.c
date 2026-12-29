// Elegir la barra de un ejercicio. Ver p_barra.h.
#include "p_barra.h"
#include "ui.h"

static const Text NAME[NBARS] = {TX_BARRA_ELEGIR_FILA, TX_BARRA_NO_CONTAR, TX_BARRA_OLIMPICA, TX_BARRA_OLIMPICA_CORTA, TX_BARRA_Z, TX_BARRA_CURL, TX_BARRA_HEXAGONAL, TX_BARRA_GUIAS};
enum { P_WEIGHT = 6, P_OFF, P_OK, MINW = 50, MAXW = 5000 }; // 0 a 5, las barras
static BarKind kind;
static int kg, at, side;    // peso, donde esta el cursor y la respuesta elegida
static bool asking;

void barLabel(char *s, size_t n, BarKind k, int w) {
    char q[16];
    if (k == BAR_UNSET || k == BAR_OFF) snprintf(s, n, "%s", T(NAME[k]));
    else snprintf(s, n, "%s · %s kg", T(NAME[k]), fmtW(w, q));
}
void pBarEnter(BarKind now, int w, BarKind guess) {
    kind = now == BAR_UNSET ? guess : now;
    kg = now == BAR_UNSET || now == BAR_OFF ? BAR_KG[kind] : w;
    at = kind >= BAR_OLYMPIC ? kind - BAR_OLYMPIC : P_OFF;
    side = 0; asking = false;
}
// La barra de lado, de w de ancho. Solo formas, para que se distingan de un vistazo.
static void bar(BarKind k, float cx, float cy, float w, float t, u32 c) {
    float h = w / 2, s = t * 1.9f, g = w * 0.2f, in_ = h - g; // s: las mangas, mas gruesas
    if (k == BAR_HEX) {
        float a = in_ * 0.92f, b = w * 0.07f;
        const float X[] = {-a, -a * 0.5f, a * 0.5f, a, a * 0.5f, -a * 0.5f}, Y[] = {0, -b, -b, 0, b, b};
        for (int i = 0; i < 6; i++) { int j = (i + 1) % 6; line(cx + X[i], cy + Y[i], cx + X[j], cy + Y[j], t, c); }
        in_ = a;
    } else if (k == BAR_EZ) { // solo el centro va en zigzag
        const float X[] = {-1, -0.62f, -0.38f, -0.13f, 0.13f, 0.38f, 0.62f, 1}, Y[] = {0, 0, 1, -0.6f, -0.6f, 1, 0, 0};
        for (int i = 0; i < 7; i++) line(cx + X[i] * in_, cy + Y[i] * w * 0.055f, cx + X[i + 1] * in_, cy + Y[i + 1] * w * 0.055f, t, c);
    } else line(cx - in_, cy, cx + in_, cy, t, c);
    if (k == BAR_CURL) s = t; // corta y lisa: no tiene mangas gruesas, solo topes
    for (int d = -1; d <= 1; d += 2) {
        line(cx + d * in_, cy, cx + d * h, cy, s, c);
        rect(cx + d * in_ - 1, cy - s, 2, 2 * s, c);
        if (k == BAR_SMITH) rect(cx + d * (in_ - t * 2) - t / 2, cy - w * 0.065f, t, w * 0.13f, c); // las guias
    }
}
static const float LONG[NBARS] = {0, 0, 1, 0.84f, 0.66f, 0.66f, 0.9f, 1}; // largo de cada una junto a la olimpica

void pBarTop(const BarView *b) {
    char s[64], w[16];
    headBar(NULL, b->name, NULL, 0);
    card(12, 38, 374, 120, 9, 4, BOARD, CARD_E);
    if (kind >= BAR_OLYMPIC) bar(kind, 199, 86, 320 * LONG[kind], 6, INK);
    text(F20, 199, kind >= BAR_OLYMPIC ? 124 : 84, C, INK, T(NAME[kind]));
    card(12, 170, 374, 50, 9, 4, CARD, CARD_E);
    if (kind >= BAR_OLYMPIC) { snprintf(s, sizeof s, "%s kg", fmtW(kg, w)); text(F28, 199, 176, C, HOT, s); }
    else text(F28, 199, 176, C, SOFT, "0 kg");
}

static Act question(const BarView *b) {
    char w[16], s[96];
    card(16, 20, 286, 170, 12, 4, WHITE, HOT);
    textWrap(F16, 159, 28, C, HOT, T(TX_BARRA_ANTES_TITULO), 262, 18);
    snprintf(s, sizeof s, T(TX_BARRA_ANTES_EJEMPLO), fmtW(b->ask->w, w));
    textWrap(F16, 159, 74, C, INK, s, 262, 18);
    if (in.down & (KEY_LEFT | KEY_RIGHT)) { int to = in.down & KEY_RIGHT ? 1 : 0; cue(to == side ? SFX_EDGE : SFX_MOVE, 1); side = to; }
    Act a = {0};
    for (int i = 0; i < 2; i++) {
        float x = 26 + i * 137;
        bool on = side == i;
        if (on) btnKey = KEY_A;
        float d = button(x, 126, 129, 50, 16, on ? LEAF : CARD, on ? LEAF_E : CARD_E);
        textFit(F16, x + d + 64, 140 + d, C, on ? WHITE : INK, T(i ? TX_BARRA_ANTES_NO : TX_BARRA_ANTES_SI), 120);
        if (tap(x, 126, 129, 50) || (on && (in.down & KEY_A))) { a = (Act){i ? BR_SUMAR : BR_ELEGIR, kind, kg}; cue(SFX_OK, 1); }
    }
    if (((in.down | footer((Hint[]){{"B", T(TX_ATRAS), KEY_B}}, 1)) & KEY_B) && !a.what) { asking = false; cue(SFX_BACK, 1); }
    return a;
}
static void choose(BarKind k) { if (k != kind) { kind = k; kg = BAR_KG[k]; } }
Act pBarBottom(const BarView *b) {
    if (asking) return question(b);
    Act a = {0};
    char w[16], s[24];
    int was = at, heavy = kg;
    bool on = kind >= BAR_OLYMPIC, done = false;
    // cruceta: dos columnas de barras; debajo, el peso; al final, dos botones
    if (at < P_WEIGHT) {
        if ((in.rep & KEY_RIGHT) && at % 2 == 0) at++;
        if ((in.rep & KEY_LEFT) && at % 2) at--;
        if (in.rep & KEY_DOWN) at = at < 4 ? at + 2 : on ? P_WEIGHT : at % 2 ? P_OK : P_OFF;
        else if ((in.rep & KEY_UP) && at > 1) at -= 2;
    } else if (at == P_WEIGHT) {
        if (in.rep & KEY_RIGHT) kg += 50;
        if (in.rep & KEY_LEFT) kg -= 50;
        if (in.rep & KEY_DOWN) at = P_OK;
        if (in.rep & KEY_UP) at = 4;
    } else {
        if ((in.rep & KEY_RIGHT) && at == P_OFF) at = P_OK;
        if ((in.rep & KEY_LEFT) && at == P_OK) at = P_OFF;
        if (in.rep & KEY_UP) at = on ? P_WEIGHT : at == P_OK ? 5 : 4;
    }
    if (at != was) cue(SFX_MOVE, 1);
    else if (at != P_WEIGHT && (in.down & (KEY_UP | KEY_DOWN | KEY_LEFT | KEY_RIGHT))) cue(SFX_EDGE, 1);
    textFit(F16, 159, 1, C, INK, T(TX_BARRA_QUE_USAS), 300);
    for (int i = 0; i < 6; i++) {
        BarKind k = BAR_OLYMPIC + i;
        float x = 9 + i % 2 * 154, y = 22 + i / 2 * 41;
        bool me = kind == k;
        if (at == i) { focus(x - 3, y - 3, 154, 41, 10); btnKey = KEY_A; }
        float d = button(x, y, 148, 35, 8, me ? SUN : CARD, me ? HOT : CARD_E);
        bar(k, x + d + 74, y + d + 9, 116 * LONG[k], 2.5f, me ? INK : SOFT);
        textFit(F13, x + d + 9, y + d + 16, L, me ? HOT : INK, T(NAME[k]), 86);
        textf(F13, x + d + 139, y + d + 16, R, me ? HOT : SOFT, "%s kg", fmtW(me ? kg : BAR_KG[k], w));
        if (tap(x, y, 148, 38) || (at == i && (in.down & KEY_A))) {
            if (me && at == i && (in.down & KEY_A)) done = true; // ya elegida: otra A la confirma
            else { choose(k); at = i; cue(SFX_PICK, 1); }
        }
    }
    on = kind >= BAR_OLYMPIC;
    // la suya puede pesar otra cosa
    if (at == P_WEIGHT) focus(6, 144, 306, 32, 10);
    card(9, 147, 300, 26, 8, 2, on ? WHITE : TRACK, CARD_E);
    textFit(F13, 19, 151, L, on ? INK : SOFT, T(TX_BARRA_PESO_TUYA), 130);
    for (int i = 0; i < 2 && on; i++) {
        float x = i ? 268 : 156, d = button(x, 148, 36, 21, 7, SKY, RGB(28, 84, 140));
        rect(x + d + 12, 157 + d, 12, 3, WHITE);
        if (i) rect(x + d + 16.5f, 152.5f + d, 3, 12, WHITE);
        if (tapHold(x - 4, 144, 44, 30)) { kg += i ? 50 : -50; at = P_WEIGHT; }
    }
    kg = kg < MINW ? MINW : kg > MAXW ? MAXW : kg;
    if (kg != heavy && kind >= BAR_OLYMPIC && at == P_WEIGHT) cue(SFX_WEIGHT, 0.8f + kg / 5000.0f);
    else if (at == P_WEIGHT && was == at && (in.down & (KEY_LEFT | KEY_RIGHT))) cue(SFX_EDGE, 1);
    if (on) { snprintf(s, sizeof s, "%s kg", fmtW(kg, w)); text(F20, 230, 146, C, INK, s); }
    // no contarla, o listo
    if (at == P_OFF) { focus(6, 177, 154, 34, 12); btnKey = KEY_A; }
    float d = button(9, 180, 148, 27, 9, on ? CARD : SUN, on ? CARD_E : HOT);
    textFit(F13, 83 + d, 185 + d, C, on ? INK : HOT, T(TX_BARRA_NO_CONTAR), 140);
    if (tap(9, 178, 148, 32) || (at == P_OFF && (in.down & KEY_A))) {
        if (kind == BAR_OFF && (in.down & KEY_A)) done = true;
        else { choose(BAR_OFF); at = P_OFF; cue(SFX_PICK, 0.8f); }
    }
    if (at == P_OK) { focus(160, 177, 154, 34, 14); btnKey = KEY_A; }
    d = button(163, 180, 148, 27, 13, LEAF, LEAF_E);
    text(F16, 237 + d, 183 + d, C, WHITE, T(TX_LISTO));
    if (tap(163, 178, 148, 32) || (at == P_OK && (in.down & KEY_A))) done = true;
    if ((in.down | footer((Hint[]){{"B", T(TX_ATRAS), KEY_B}}, 1)) & KEY_B) { cue(SFX_BACK, 1); return (Act){BR_ATRAS, 0, 0}; }
    if (done) {
        cue(SFX_OK, 1);
        if (b->ask && kind >= BAR_OLYMPIC) { asking = true; side = 0; }
        else a = (Act){BR_ELEGIR, kind, kind >= BAR_OLYMPIC ? kg : 0};
    }
    return a;
}
