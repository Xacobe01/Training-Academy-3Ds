// Serie por tiempo: colocarse, aguantar, cambiar de lado y apuntar. Ver rutinas.h.
#include "rutinas.h"
#include "ui.h"
#include "iso.h"
#define NUM RGB(28, 84, 140)
static int at, shown = -1, popT; // fila elegida al corregir; ultimo segundo que se vio, para que bote
void pHoldEnter(void) { at = 0; shown = -1; popT = 0; }
static void clockText(int s, char *b, size_t n) { if (s < 60) snprintf(b, n, "%d", s); else snprintf(b, n, "%d:%02d", s / 60, s % 60); }
static int left(const HoldView *v) { return (v->ms + 999) / 1000; }
// El dibujo sigue lo que pasa: entra en la postura al colocarse, aguanta mientras corre y se queda quieto al parar.
static void pose(const HoldView *v) {
    if (!v->art[0]) { coachIn(128, 37, 98); return; } // escrito a mano, fuera del catalogo
    ArtLoad l = {.up = v->w, .other = v->side == 1};
    int en = artEnter(v->art), n = artFrames(v->art), f = 0;
    if (v->state == HD_PLACE || v->state == HD_SWITCH) f = en ? (int)(en * clamp01((3000 - v->ms) / 2000.0f)) : 0;
    else if (v->state == HD_RUN) f = en + (n ? v->ms * 60 / 1000 % n : 0);
    else f = en;
    if (f >= en + n) f = en + n - 1;
    (v->state != HD_RUN && v->state != HD_DONE && isoHas(v->art) ? isoDraw : artDraw)(v->art, 18, 40, &l, f); // al colocarse, la isometrica; durante la serie, la normal
}
void pHoldTop(const HoldView *v) {
    char b[64], q[16], p[16];
    snprintf(b, sizeof b, T(TX_SERIE_DE_V2), v->set, v->e->sets, "");
    snprintf(q, sizeof q, "%d/%d", v->at, v->blocks);
    headBar(v->blocks ? q : NULL, exName(v->e), NULL, HB_TIMER);
    card(12, 34, 232, 104, 9, 4, BOARD, CARD_E);
    pose(v);
    card(254, 34, 132, 104, 9, 4, CARD, CARD_E);
    text(F13, 320, 39, C, SOFT, T(TX_ULTIMA_VEZ)); text(F16, 320, 54, C, INK, v->last ? fmtMark(v->last, b, sizeof b) : "-");
    text(F13, 320, 86, C, SOFT, T(TX_TU_MAXIMO)); text(F20, 320, 101, C, HOT, v->best ? fmtMark(v->best, b, sizeof b) : "-");
    bool run = v->state == HD_RUN, wait = v->state == HD_PLACE || v->state == HD_SWITCH;
    card(12, 148, 374, 76, 9, 4, run ? SUN : CARD, run ? HOT : CARD_E);
    if (run || wait) {
        int s = run ? v->ms / 1000 : left(v);
        textFit(F28, 30, 155, L, run ? HOT : INK, T(run ? TX_HO_AGUANTA : v->state == HD_SWITCH ? TX_HO_CAMBIA : TX_HO_COLOCATE), 236);
        if (v->e->sides) text(F16, 30, 192, L, SOFT, T((v->side == 1) != (v->state == HD_SWITCH && v->side == 0) ? TX_HO_LADO_2 : TX_HO_LADO_1));
        else if (run && s >= v->lo) text(F16, 30, 192, L, LEAF, T(TX_HO_HECHO));
        clockText(s, b, sizeof b); text(F46, 366, 156, R, run ? s >= v->lo ? LEAF : HOT : INK, b);
    } else {
        fmtSecs(v->lo, q); fmtSecs(v->hi, p);
        char r[40]; if (v->lo == v->hi) snprintf(r, sizeof r, "%s", q); else snprintf(r, sizeof r, "%s - %s", q, p);
        snprintf(b, sizeof b, T(TX_HO_OBJETIVO), r); textFit(F20, 199, 156, C, HOT, b, 340);
        snprintf(b, sizeof b, T(v->set > v->e->sets ? TX_EE_DE_MAS : TX_SERIE_DE), v->set, v->e->sets); text(F20, 199, 187, C, INK, b);
    }
}
static void sign(float cx, float cy, bool plus) { rect(cx - 6, cy - 1.5f, 12, 3, WHITE); if (plus) rect(cx - 1.5f, cy - 6, 3, 12, WHITE); }
// Fila que se corrige: etiqueta, menos, valor y mas. i de la fila; devuelve -1, 1, o 2 si se toca el valor.
static int fix(float y, const char *label, const char *val, int i, bool kg) {
    int r = 0;
    if (at == i) focus(6, y - 3, 306, 38, 11);
    card(9, y, 300, 32, 9, 2, WHITE, CARD_E);
    textFit(F16, 20, y + 7, L, INK, label, 122);
    for (int k = 0; k < 2; k++) {
        float x = k ? 264 : 146, d = button(x, y + 4, 40, 23, 7, SKY, NUM);
        sign(x + d + 20, y + d + 15.5f, k);
        if (kg ? tapHold(x - 4, y - 1, 48, 34) : tapRep(x - 4, y - 1, 48, 34)) r = k ? 1 : -1;
    }
    textFit(F20, 225, y + 4, C, HOT, val, 74);
    if (tap(190, y, 72, 32)) r = 2;
    if (at == i && (in.rep & (KEY_LEFT | KEY_RIGHT))) r = in.rep & KEY_RIGHT ? 1 : -1;
    if (r) { at = i; cue(kg && r != 2 ? SFX_WEIGHT : SFX_PICK, r > 0 ? 1.06f : 0.94f); }
    return r;
}
static bool loaded(const HoldView *v) { return v->w > 0 || v->e->eq != EQ_BODY || (v->e->nPlan > 0 && v->e->planW[0] > 0); }
static Act kgRow(const HoldView *v, float y, int i) {
    char w[16], b[24];
    snprintf(b, sizeof b, "%s%s kg", v->w && v->e->eq == EQ_ASSIST ? "-" : v->w && v->e->eq == EQ_BODY ? "+" : "", fmtW(v->w, w));
    int r = fix(y, T(TX_KILOS), b, i, true);
    return r == 2 ? (Act){HO_KG_TECLADO, 0, 0} : r ? (Act){HO_KG, 0, r} : (Act){0};
}
static Act runBottom(const HoldView *v) {
    bool run = v->state == HD_RUN;
    int s = run ? v->ms / 1000 : left(v);
    char b[16];
    if (s != shown) { if (shown >= 0) popT = 10; shown = s; }
    if (popT) { popT--; moving = true; }
    animate();
    float cx = 160, cy = 100, r = 84, part = run ? clamp01(v->ms / 1000.0f / (v->hi > 0 ? v->hi : 1)) : clamp01(v->ms / 5000.0f);
    disc(cx + 3, cy + 4, r + 10, SHADOW); disc(cx, cy, r + 10, INK); disc(cx, cy, r + 8, CARD);
    for (int i = 0; i < 60; i++) { // un aro de sesenta rayas que se llena hasta el objetivo
        float a = (i * 6 - 90) * 0.0174533f, c = cosf(a), n = sinf(a);
        bool on = i < part * 60, mark = run && v->lo < v->hi && i == v->lo * 60 / v->hi;
        line(cx + c * (mark ? r - 16 : r - 10), cy + n * (mark ? r - 16 : r - 10), cx + c * (r + 3), cy + n * (r + 3), mark ? 5 : 4, mark ? LEAF : on ? (run ? (s >= v->lo ? LEAF : HOT) : SKY) : TRACK);
    }
    clockText(s, b, sizeof b);
    float w = textW(F78, b);
    tk = fminf(1, 138 / w) * (1 + 0.08f * popT / 10);
    text(F78, cx, cy - 67 + 38.5f * (1 - fminf(1, 138 / w)), C, run ? s >= v->lo ? LEAF : HOT : INK, b);
    tk = 1;
    const char *q = T(run ? TX_HO_PARAR : v->state == HD_SWITCH ? TX_HO_LADO_2 : TX_HO_COLOCATE);
    textFit(textW(F20, q) > 100 ? F16 : F20, cx, cy + 34, C, run ? INK : SOFT, q, 118);
    u32 any = in.down & (KEY_A | KEY_B | KEY_X | KEY_Y | KEY_L | KEY_R | KEY_UP | KEY_DOWN | KEY_LEFT | KEY_RIGHT);
    if (run) { // se llega cansado: vale cualquier boton o tocar donde sea
        footer((Hint[]){{"A", T(TX_HO_PARAR), KEY_A}}, 1);
        if (v->ms > 1000 && (any || tap(0, 0, 320, 240))) { cue(SFX_OK, 1); return (Act){HO_PARAR, 0, 0}; }
    } else if ((in.down | footer((Hint[]){{"B", T(TX_CANCELAR), KEY_B}}, 1)) & KEY_B) { cue(SFX_BACK, 1); return (Act){HO_ATRAS, 0, 0}; }
    return (Act){0};
}
Act pHoldBottom(const HoldView *v) {
    if (v->state != HD_READY && v->state != HD_DONE) return runBottom(v);
    Act a = {0};
    char b[32];
    shown = -1;
    bool done = v->state == HD_DONE;
    int n = 0, r, was = at, sec = done ? v->e->sides ? 2 : 1 : 0;
    bool kg = done ? loaded(v) || v->e->eq == EQ_ASSIST : true; // antes de empezar siempre se puede poner lastre
    float y = 8;
    for (int i = 0; i < sec; i++, y += 42, n++) {
        fmtSecs(v->secs[i], b);
        r = fix(y, T(sec == 1 ? TX_CA_SEGUNDOS : i ? TX_HO_LADO_2 : TX_HO_LADO_1), b, n, false);
        if (r) a = r == 2 ? (Act){HO_SECS_TECLADO, i, 0} : (Act){HO_SECS, i, r};
    }
    if (!done) { // que serie
        snprintf(b, sizeof b, v->set > v->e->sets ? "%d" : T(TX_RU_DE), v->set, v->e->sets);
        r = fix(y, T(TX_SERIE_V3), b, n++, false); y += 42;
        if (r && r != 2) a = (Act){HO_SERIE, 0, r};
    }
    int kgAt = kg ? n : -1;
    if (kg) { Act q = kgRow(v, y, n++); if (q.what) a = q; y += 42; }
    if (at > n) at = n;
    float h = done ? 44 : 78, by = done ? 158 : 112;
    bool on = !(done && v->calm);
    if (at == n) focus(26, by - 4, 268, h + 8, 20);
    float d = confirmButton(on, 30, by, 260, h, 17, done ? LEAF : SUN, done ? LEAF_E : HOT);
    keyText(F28, 160 + d, by + h / 2 - 17 + d, !on ? SOFT : done ? WHITE : HOT, T(done ? TX_HO_APUNTAR : TX_HO_EMPEZAR), "A", done);
    bool go = tap(26, by - 3, 268, h + 6) || (in.down & KEY_A);
    Hint hs[4];
    int nh = 0;
    if (done) hs[nh++] = (Hint){"Y", T(TX_HO_REPETIR), KEY_Y};
    if (!done || v->saved) hs[nh++] = (Hint){"X", T(done ? TX_BORRAR : TX_FI_FICHA), KEY_X};
    hs[nh++] = (Hint){"B", T(TX_ATRAS), KEY_B};
    if (at == kgAt) hs[nh++] = (Hint){"START", T(TX_PE_TITULO), KEY_START};
    u32 k = in.down | footer(hs, nh);
    if (a.what) return a;
    if (at == kgAt && (k & KEY_START)) { cue(SFX_OK, 1); return (Act){HO_KG_TECLADO, 0, 0}; }
    if (go && on) { cue(SFX_OK, 1); return (Act){done ? HO_APUNTAR : HO_EMPEZAR, 0, 0}; }
    if (k & KEY_B) { cue(SFX_BACK, 1); return (Act){HO_ATRAS, 0, 0}; }
    if (done && (k & KEY_Y)) { cue(SFX_PICK, 1); return (Act){HO_REPETIR, 0, 0}; }
    if (done && v->saved && (k & KEY_X)) { cue(SFX_PICK, 0.8f); return (Act){HO_BORRAR, 0, 0}; }
    if (!done && (k & KEY_X)) { cue(SFX_OK, 1); return (Act){HO_FICHA, 0, 0}; }
    if (!done && (in.down & (KEY_L | KEY_R))) { cue(SFX_MOVE, 1); return (Act){HO_SERIE, 0, in.down & KEY_R ? 1 : -1}; }
    if ((in.rep & KEY_DOWN) && at < n) at++;
    if ((in.rep & KEY_UP) && at > 0) at--;
    if (at != was) cue(SFX_MOVE, 1); else if (in.down & (KEY_UP | KEY_DOWN)) cue(SFX_EDGE, 1);
    return a;
}
