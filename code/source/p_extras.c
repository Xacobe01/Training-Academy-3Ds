// La pestaña «Extras» del diario. Ver extras.h.
#include "extras.h"
#include "dib_ejercicios.h"
#include "ui.h"
bool xEdit;
static int cur, row, popAt = -1, popT; // boton elegido (NQUICK, «Otro…») y fila al corregir
static char shown[6];                  // el que se ve arriba
static void show(const char *code) { if (strcmp(shown, code)) { snprintf(shown, sizeof shown, "%s", code); artPlay(NULL, 0, 0, NULL, 0); } }
void pExtraEnter(void) { quickOrder(); extraForget(); xEdit = false; cur = row = 0; shown[0] = 0; show(quick[0]); }
void pExtraPick(const char *code) { int i = quickAdd(code); cur = i < 0 ? NQUICK : i; popAt = i; popT = tick + 14; show(code); }
void pExtraTop(int day) {
    char b[48];
    const Extra *e[32];
    int n = extrasOn(day, e, 32);
    static const Text D[] = {TX_LUNES, TX_MARTES, TX_MIERCOLES, TX_JUEVES, TX_VIERNES, TX_SABADO, TX_DOMINGO}, M[] = {TX_ENE, TX_FEB, TX_MAR_MES, TX_ABR, TX_MAY, TX_JUN, TX_JUL, TX_AGO, TX_SEP, TX_OCT, TX_NOV, TX_DIC};
    int y, m, d;
    civilFromDay(day, &y, &m, &d);
    snprintf(b, sizeof b, "%s, %d %s", T(D[weekday(day)]), d, T(M[m - 1]));
    headBar(NULL, b, NULL, 0);
    card(10, 33, 146, 199, 8, 3, WHITE, CARD_E);
    text(F20, 83, 34, C, HOT, T(TX_EX_TITULO));
    if (!n) textWrap(F16, 83, 98, C, SOFT, T(TX_EX_VACIO), 124, 20);
    int f = n > 8 ? F13 : F16, fit = n > 11 ? 10 : n;
    for (int i = 0; i < fit; i++) {
        float yy = 62 + i * (n > 8 ? 15 : 20);
        extraAmt(e[i]->code, e[i]->total, false, b);
        if (lang == EN && textW(f, extraName(e[i]->code)) + textW(f, b) > 124) extraAmt(e[i]->code, e[i]->total, true, b); // «per side», solo si cabe entero
        text(f, 148, yy, R, HOT, b);
        textFit(f, 18, yy, L, INK, extraName(e[i]->code), 124 - textW(f, b));
    }
    if (fit < n) textf(F13, 18, 62 + fit * 15, L, SOFT, T(TX_Y_MAS), n - fit);
    card(164, 33, 226, 199, 8, 3, SUN, SUN_E);
    const char *name = extraName(shown), *how = extraHow(shown);
    textFit(textW(F20, name) > 212 ? F16 : F20, 277, textW(F20, name) > 212 ? 37 : 34, C, INK, name, 212);
    artPlay(shown, 167, 62, NULL, 3);
    int big = textLines(F16, how, 208) <= 3 ? F16 : F13;
    textWrap(big, 277, 160, C, INK, how, 210, big == F16 ? 19 : 15);
}
static XAct fix(int day) {
    char b[32];
    const Extra *e[32];
    int n = extrasOn(day, e, 32), act = 9, who = -1; // act: 0 quitar, -1 y 1
    if (n > 32) n = 32;
    if (row >= n) row = n - 1;
    int from = row > 3 ? row - 3 : 0;
    for (int r = 0; r < 4 && from + r < n; r++) {
        const char *c = e[from + r]->code;
        float y = 42 + r * 39;
        outline(12, y, 296, 36, 7, 2, from + r == row ? HOT : CARD_E, WHITE);
        textFit(F16, 20, y + 7, L, INK, extraName(c), 100);
        for (int k = 0; k < 2; k++) {
            float x = k ? 220 : 122, a = button(x, y + 4, 34, 26, 5, SUN, SUN_E);
            text(F20, x + 17, y + 3 + a, C, INK, k ? "+" : "-");
            if (tapRep(x - 3, y, 40, 36)) { act = k ? 1 : -1; who = from + r; }
        }
        bool small = textW(F16, extraAmt(c, e[from + r]->total, false, b)) > 56;
        text(small ? F13 : F16, 188, y + (small ? 9 : 7), C, HOT, b);
        float a = button(260, y + 4, 44, 26, 5, CARD, CARD_E);
        text(F13, 282, y + 8 + a, C, INK, T(TX_EX_QUITAR));
        if (tap(256, y, 52, 36)) { act = 0; who = from + r; }
    }
    if (n > from + 4) textf(F13, 160, 198, C, SOFT, TN(TX_EX_ABAJO, n - from - 4), n - from - 4);
    u32 k = in.down | footer((Hint[]){{"X", T(TX_EX_QUITAR), KEY_X}, {"B", T(TX_EX_HECHO), KEY_B}}, 2);
    if (in.rep & KEY_DOWN && row < n - 1) row++;
    if (in.rep & KEY_UP && row > 0) row--;
    if (in.rep & KEY_LEFT) { act = -1; who = row; }
    if (in.rep & KEY_RIGHT) { act = 1; who = row; }
    if (k & KEY_X) { act = 0; who = row; }
    if (row < n) show(e[row < 0 ? 0 : row]->code);
    if (who >= 0) {
        char code[6];
        strcpy(code, e[row = who]->code);
        show(code);
        extraFix(day, code, act);
        cue(!act || !extraGet(day, code).total ? SFX_ERASE : SFX_PICK, act < 0 ? 0.9f : 1);
        if (!extrasOn(day, e, 32)) { xEdit = false; show(quick[cur = 0]); }
    }
    if (k & KEY_B) xEdit = false;
    return (XAct){XA_NADA, 0};
}
static void add(int day, int i) { extraAdd(day, quick[i]); show(quick[i]); popAt = i; popT = tick + 14; cue(SFX_PICK, 1); }
XAct pExtraBottom(int day) {
    const Extra *e[1];
    int n = extrasOn(day, e, 1);
    if (xEdit && n) return fix(day);
    xEdit = false;
    XAct r = {XA_NADA, 0};
    char b[32];
    for (int i = 0; i <= NQUICK; i++) {
        float x = 11 + i % 3 * 100, y = 42 + i / 3 * 39;
        const char *c = i < NQUICK ? quick[i] : "";
        int v = i < NQUICK ? extraGet(day, c).total : 0;
        bool s = cur == i;
        outline(x, y, 98, 36, 7, s ? 2.5f : 1.5f, s ? HOT : v ? LEAF_E : CARD_E, v ? BOARD : WHITE);
        if (i == NQUICK) { text(F16, x + 49, y + 7, C, INK, T(TX_EX_OTRO)); if (tap(x, y, 100, 39)) { cur = i; r.what = XA_OTRO; } continue; }
        textFit(F13, x + 49, y + 1, C, INK, extraName(c), 90);
        XUnit u = extraUnit(c);
        if (v) {
            textf(F13, x + 8, y + 17, L, INK, "+%d", extraTouch(c));
            float z = popAt == i && popT > tick ? sinf((popT - tick) / 14.0f * 3.1416f) * 3 : 0;
            if (z) moving = true;
            text(F16, x + 90, y + 14 - z, R, HOT, extraAmt(c, v, true, b));
        } else textf(F13, x + 49, y + 17, C, SOFT, u == XU_MIN ? "+%d min" : u == XU_SECS ? "+%d s" : "+%d", extraTouch(c));
        if (tap(x, y, 100, 39)) { cur = i; add(day, i); }
    }
    if (n) text(F13, 160, 198, C, LEAF_E, T(TX_GUARDADO_PUEDES_CERRAR_Y));
    Hint h[4] = {{"A", T(TX_EX_ANADIR), KEY_A}};
    int nh = 1;
    if (cur == NQUICK) h[0].label = T(TX_EX_BUSCAR);
    if (extraCanUndo(day)) h[nh++] = (Hint){"Y", T(TX_EX_DESHACER), KEY_Y};
    if (n) h[nh++] = (Hint){"X", T(TX_RE_CORREGIR), KEY_X};
    if (nh == 1) { h[nh++] = (Hint){"L/R", T(TX_PIE_DIA), KEY_L}; }
    h[nh++] = (Hint){"B", T(TX_SALIR), KEY_B};
    u32 k = in.down | footer(h, nh);
    if (k & KEY_B) return (XAct){XA_ATRAS, 0};
    if (k & (KEY_L | KEY_R)) return (XAct){XA_DIA, k & KEY_L ? -1 : 1};
    if (in.rep & KEY_RIGHT) { if (cur % 3 == 2) { if (in.down & KEY_RIGHT) return (XAct){XA_TAB, 1}; } else cur++; }
    if (in.rep & KEY_LEFT) { if (cur % 3 == 0) { if (in.down & KEY_LEFT) return (XAct){XA_TAB, -1}; } else cur--; }
    if (in.rep & KEY_DOWN) cur = (cur + 3) % (NQUICK + 1);
    if (in.rep & KEY_UP) cur = (cur + NQUICK - 2) % (NQUICK + 1);
    if (in.rep & (KEY_RIGHT | KEY_LEFT | KEY_DOWN | KEY_UP) && cur < NQUICK) show(quick[cur]);
    if (k & KEY_A) { if (cur < NQUICK) add(day, cur); else r.what = XA_OTRO; }
    if ((k & KEY_Y) && extraUndo(day)) { for (int i = 0; i < NQUICK; i++) if (!strcmp(quick[i], extraUndone())) cur = i; show(extraUndone()); cue(SFX_UNDISC, 1); }
    if ((k & KEY_X) && n) { xEdit = true; row = 0; }
    return r;
}
// ---------- Progreso ----------
static const Text MES[] = {TX_ENE, TX_FEB, TX_MAR_MES, TX_ABR, TX_MAY, TX_JUN, TX_JUL, TX_AGO, TX_SEP, TX_OCT, TX_NOV, TX_DIC};
static void dayTag(float x, float y, int al, int day) { int y_, m, d; civilFromDay(day, &y_, &m, &d); textf(F13, x, y, al, SOFT, "%d %s", d, T(MES[m - 1])); }
static void bar(float x, float base, float w, float h, bool last) { // hueca: durante el dia
    if (h < 5) { rect(x - w / 2, base - h, w, h, INK); return; }
    outline(x - w / 2, base - h, w, h, fminf(2.5f, w / 3), w < 7 ? 1.5f : 2, INK, last ? SUN : WHITE);
}
void extraIcon(float x, float y) { bar(x - 9, y + 19, 6, 7, false); bar(x - 1, y + 19, 6, 12, false); }
char *extraLast(const char *code, int today, char b[48]) { // «Hoy 6», o el ultimo dia que se hizo
    char a[32];
    int i = extrasFrom(today + 1) - 1, y, m, d;
    b[0] = 0;
    while (i >= 0 && (extras[i].total <= 0 || strcmp(extras[i].code, code))) i--;
    if (i < 0) return b;
    civilFromDay(extras[i].day, &y, &m, &d);
    extraAmt(code, extras[i].total, true, a);
    if (extras[i].day == today) snprintf(b, 48, T(TX_EX_HOY), a); else snprintf(b, 48, "%d %s: %s", d, T(MES[m - 1]), a);
    return b;
}
static int span(const char *code, int from, int to, int *v, int *sum) { // total de cada dia; devuelve el mayor
    int hi = 0;
    memset(v, 0, (to - from + 1) * sizeof *v);
    for (int i = extrasFrom(from); i < nExtras && extras[i].day <= to; i++) if (!strcmp(extras[i].code, code)) v[extras[i].day - from] = extras[i].total;
    for (int d = from; d <= to; d++) { if (v[d - from] > hi) hi = v[d - from]; if (d > to - 7) *sum += v[d - from]; }
    return hi;
}
void pProgBars(const char *code, int today) { // solo durante el dia
    char a[32], b[48];
    int v[14], sum = 0, hi = span(code, today - 13, today, v, &sum);
    float up = vx != 0 ? 0 : ease(clamp01(sa / 24.0f));
    if (up < 1) moving = true;
    if (v[13]) { extraAmt(code, v[13], false, a); textf(F16, 24, 71, L, INK, T(TX_EX_HOY_ES), a); }
    else text(F16, 24, 71, L, INK, extraLast(code, today, b));
    extraAmt(code, sum, false, a);
    textf(F16, 374, 71, R, LEAF_E, T(TX_EX_7_DIAS), a);
    for (int i = 0; i < 14; i++) if (v[i]) {
        float x = 48 + i * 23.4f, h = fmaxf(3, 86.0f * v[i] / hi) * up;
        bar(x, 198, 16, h, i == 13);
        text(F13, x, 182 - h, C, INK, extraUnit(code) == XU_MIN || (extraUnit(code) == XU_SECS && v[i] < 100) ? (snprintf(a, sizeof a, "%d", v[i]), a) : extraAmt(code, v[i], true, a));
    }
    rect(30, 198, 338, 1.5f, INK);
    dayTag(30, 209, L, today - 13);
    text(F13, 199, 209, C, SOFT, T(extraUnit(code) == XU_MIN ? TX_EX_CADA_DIA_MIN : TX_EX_CADA_DIA));
    dayTag(368, 209, R, today);
}
void pProgBoth(const char *code, int today, SetRec **h, const int *val, int n, const char *best, void (*tag)(int v, char b[24])) { // el entreno, con su linea; debajo, lo del dia
    char a[32], b[24];
    int from = today - 20;
    if (n > 3 && h[n - 4]->day < from) from = h[n - 4]->day; else if (n && n <= 3 && h[0]->day < from) from = h[0]->day;
    if (from < today - 59) from = today - 59;
    int days = today - from, i0 = 0, lo = 1 << 30, hi = -(1 << 30), v[60], sum = 0;
    while (i0 < n && h[i0]->day < from) i0++;
    if (i0 == n && n) i0 = n - 1; // hace mas de dos meses: al borde
    for (int i = i0; i < n; i++) { if (val[i] < lo) lo = val[i]; if (val[i] > hi) hi = val[i]; }
    float step = 292.0f / days, up = vx != 0 ? 0 : ease(clamp01(sa / 30.0f)), tip = 72 + 300 * up;
    if (up < 1) moving = true;
    line(24, 82, 42, 82, 4, SKY); disc(33, 82, 5, INK); disc(33, 82, 3, WHITE);
    text(F13, 48, 74, L, INK, T(TX_EX_MEJOR_SERIE));
    text(F16, 374, 71, R, HOT, best);
    for (int i = 0; i < 2; i++) rect(64, 98 + i * 42, 308, 1, TRACK);
    tag(hi, b); text(F13, 58, 90, R, SOFT, b);
    if (lo != hi) { tag(lo, b); text(F13, 58, 132, R, SOFT, b); }
    float px = 0, py = 0;
    for (int p = 0; p < 2; p++) for (int i = i0; i < n; i++) {
        float x = 72 + (h[i]->day < from ? 0 : h[i]->day - from) * step, y = lo == hi ? 119 : 140 - 42.0f * (val[i] - lo) / (hi - lo);
        if (!p && i > i0 && px < tip) { float k = x > tip ? (tip - px) / (x - px) : 1; line(px, py, px + (x - px) * k, py + (y - py) * k, 4, SKY); }
        if (p && x <= tip) { disc(x, y, i == n - 1 ? 7 : 5, INK); disc(x, y, i == n - 1 ? 5 : 3, i == n - 1 ? SUN : WHITE); }
        px = x; py = y;
    }
    for (float x = 24; x < 372; x += 8) rect(x, 152, 4, 1.5f, CARD_E);
    bar(29, 170, 8, 11, false);
    text(F13, 48, 156, L, INK, T(TX_EX_TOTAL));
    int top = span(code, from, today, v, &sum);
    char l[48];
    if (v[days]) { extraAmt(code, v[days], true, a); snprintf(l, sizeof l, T(TX_EX_HOY_ES), a); } else extraLast(code, today, l);
    text(F16, 374, 153, R, LEAF_E, l);
    float w = fmaxf(3, fminf(10, step * 0.7f));
    for (int i = 0; i <= days; i++) if (v[i]) bar(72 + i * step, 210, w, fmaxf(2, 32.0f * v[i] / top) * up, i == days);
    rect(64, 210, 308, 1.5f, INK); rect(64, 178, 308, 1, TRACK);
    if (top) text(F13, 58, 170, R, SOFT, extraAmt(code, top, true, a));
    text(F13, 58, 202, R, SOFT, "0");
    dayTag(64, 211, L, from); dayTag(372, 211, R, today);
}
