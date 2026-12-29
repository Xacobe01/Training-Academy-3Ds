// Tu fuerza, mes a mes: la linea o el pentagono arriba y el mes elegido abajo. Ver fuerza.h.
#include "rutinas.h"
#include "fuerza.h"
#include "ui.h"
#include <math.h>
static const Text MES[] = {TX_ENE, TX_FEB, TX_MAR_MES, TX_ABR, TX_MAY, TX_JUN, TX_JUL, TX_AGO, TX_SEP, TX_OCT, TX_NOV, TX_DIC};
static const Text MES_LARGO[] = {TX_ENERO, TX_FEBRERO, TX_MARZO, TX_ABRIL, TX_MAYO, TX_JUNIO, TX_JULIO, TX_AGOSTO, TX_SEPTIEMBRE, TX_OCTUBRE, TX_NOVIEMBRE, TX_DICIEMBRE};
#define PIZARRA RGB(30, 104, 82)
#define RELLENO RGB(255, 122, 56)
static int born;               // cuando empezo a dibujarse lo de arriba
static bool wasPent, fresh;
static float colX, num, part[FG_ABS]; // van solos hacia su sitio
void pForceEnter(void) { born = tick; fresh = true; wasPent = false; }
static int monthOf(int day) { int y, m, d; civilFromDay(day, &y, &m, &d); return m - 1; }
static const char *monthLow(int day, char b[24]) { // en medio de una frase; en ingles va siempre con mayuscula
    snprintf(b, 24, "%s", T(MES_LARGO[monthOf(day)]));
    if (lang == 0 && b[0] >= 'A' && b[0] <= 'Z') b[0] += 32;
    return b;
}
static float glide(float *v, float to, float near) {
    float d = to - *v;
    if (fresh || fabsf(d) < near) *v = to; else { *v += d * 0.22f; moving = true; }
    return *v;
}
static void dashed(float x0, float y0, float x1, float y1, float t, float dash, u32 c) {
    float dx = x1 - x0, dy = y1 - y0, len = sqrtf(dx * dx + dy * dy);
    for (float a = 0; a < len; a += dash * 1.8f) {
        float b = fminf(a + dash, len);
        line(x0 + dx * a / len, y0 + dy * a / len, x0 + dx * b / len, y0 + dy * b / len, t, c);
    }
}
static void star(float x, float y, float z) { C2D_DrawImageAtRotated(C2D_SpriteSheetGetImage(sheet, STAR), x, y, 0, 0, NULL, z, z); }

// ---------- La linea ----------
static void chart(const ForceView *v) {
    char b[80], w[24];
    int end = v->from + 12 < v->n ? v->from + 12 : v->n, slots = end - v->from < 6 ? 6 : end - v->from;
    int days = lroundf(v->m[v->n - 1].value) - 100;
    card(12, 32, 374, 186, 10, 4, CARD, CARD_E);
    if (v->n == 1) snprintf(b, sizeof b, T(TX_FO_EMPIEZAS), monthLow(v->m[0].day, w));
    else if (!days) snprintf(b, sizeof b, "%s", T(TX_FO_IGUAL));
    else snprintf(b, sizeof b, T(days > 0 ? TX_FO_MAS : TX_FO_MENOS), abs(days));
    text(F16, 24, 37, L, HOT, b);
    text(F13, 376, 39, R, SOFT, T(TX_FO_PRIMER_100));
    float lo = 100, hi = 100;
    for (int i = v->from; i < end; i++) { lo = fminf(lo, v->m[i].value); hi = fmaxf(hi, v->m[i].value); }
    int a = (int)floorf((lo - 2) / 10) * 10, z = (int)ceilf((hi + 4) / 10) * 10; // con aire: el numero va encima del punto
    if (z - a < 30) z = a + 30;
    int step = z - a <= 50 ? 10 : z - a <= 100 ? 20 : z - a <= 250 ? 50 : 100;
    a = (int)floorf((float)a / step) * step; z = (int)ceilf((float)z / step) * step;
    const float X = 52, W = 322, Y0 = 74, Y1 = 190;
    #define PX(i) (X + W / slots * ((i) - v->from + 0.5f))
    #define PY(q) (Y1 - (Y1 - Y0) * ((q) - a) / (z - a))
    float sx = glide(&colX, PX(v->sel), 0.5f), sw = fminf(30, W / slots - 2);
    rrect(sx - sw / 2, 58, sw, 154, 7, BOARD);
    for (int q = a; q <= z; q += step) {
        rect(X - 4, PY(q) - (q == 100 ? 1 : 0.5f), W + 4, q == 100 ? 2 : 1, q == 100 ? SUN_E : TRACK);
        textf(F13, 44, PY(q) - 8, R, q == 100 ? INK : SOFT, "%d", q);
    }
    int m0 = monthOf(v->m[v->from].day);
    for (int i = v->from; i < v->from + slots; i++) {
        text(F13, PX(i), 194, C, i == v->sel ? HOT : i < v->n ? INK : CARD_E, T(MES[(m0 + i - v->from) % 12]));
        if (i >= v->n) disc(PX(i), Y1, 2, CARD_E);
    }
    // entra de izquierda a derecha en algo mas de medio segundo
    float t = clamp01((tick - born) / 36.0f), edge = v->from + (end - 1 - v->from) * ease(t);
    if (t < 1) moving = true;
    int p = -1;
    for (int i = v->from; i < end; i++) {
        if (!v->m[i].any) continue;
        if (p >= 0 && edge > p) {
            float k = clamp01((edge - p) / (i - p)), x0 = PX(p), y0 = PY(v->m[p].value), x1 = x0 + (PX(i) - x0) * k, y1 = y0 + (PY(v->m[i].value) - y0) * k;
            if (i - p > 1 || i == v->n - 1) dashed(x0, y0, x1, y1, 3, 5, SKY); else line(x0, y0, x1, y1, 3, SKY);
        }
        p = i;
    }
    for (int i = v->from; i < end; i++) {
        const ForceMonth *m = &v->m[i];
        float x = PX(i), y = PY(m->value);
        if (!m->any) { if (i == v->sel) textFit(F13, x, 168, C, SOFT, T(TX_FO_VACIO), 40); continue; }
        if (i > edge + 0.01f) continue;
        if (i == v->best && v->n > 1) star(x, y, 0.62f);
        else { disc(x, y, 6, INK); disc(x, y, 4, m->few || v->n == 1 ? WHITE : SKY); } // hueco: con pocos ejercicios
        if (i == v->sel || i == v->best || !i) textf(i == v->sel ? F16 : F13, x, y - (i == v->sel ? 27 : 24), C, i == v->sel ? HOT : INK, "%ld", lroundf(m->value));
    }
}

// ---------- El pentagono ----------
#define CX 199.0f
#define CY 137.0f
#define RAD 76.0f
static void corner(int g, float r, float *x, float *y) { float a = g * 1.2566371f; *x = CX + r * sinf(a); *y = CY - r * cosf(a); }
static void penta(float r, float dx, float dy, u32 c) {
    for (int g = 0; g < FG_ABS; g++) {
        float x0, y0, x1, y1;
        corner(g, r - 1.236f, &x0, &y0); corner((g + 1) % FG_ABS, r - 1.236f, &x1, &y1);
        C2D_DrawTriangle(CX + dx, CY + dy, c, x0 + dx, y0 + dy, c, x1 + dx, y1 + dy, c, 0);
        line(x0 + dx, y0 + dy, x1 + dx, y1 + dy, 2, c); // el borde, suave
    }
}
static void shape(const ForceView *v) {
    static const Text NAME[] = {TX_FG_PECHO, TX_FG_ESPALDA, TX_FG_PIERNA, TX_FG_BRAZOS, TX_FG_HOMBRO};
    static const float LX[] = {199, 330, 316, 82, 68}, LY[] = {36, 78, 186, 186, 78};
    const u32 col[] = {plateC(0), plateC(4), plateC(2), plateC(3), plateC(1)};
    const ForceMonth *m = &v->m[v->sel];
    char b[48];
    float most = 120, x[FG_ABS], y[FG_ABS];
    int known = 0, top = -1;
    for (int i = 0; i < v->n; i++) for (int g = 0; g < FG_ABS; g++) if (v->m[i].has[g]) most = fmaxf(most, v->m[i].part[g]);
    most = ceilf(most / 10) * 10; // el borde es el maximo de todos los meses: la figura crece de verdad al pasar de mes
    for (int g = 0; g < FG_ABS; g++) if (m->has[g]) { known++; if (m->did[g] && (top < 0 || m->part[g] > m->part[top])) top = g; }
    float t = ease(clamp01((tick - born) / 30.0f));
    if (t < 1) moving = true;
    penta(RAD + 4, 4, 5, INK); penta(RAD + 4, 0, 0, INK); penta(RAD + 2, 0, 0, WHITE); penta(RAD - 1, 0, 0, PIZARRA);
    for (int g = 0; g < FG_ABS; g++) { // el 100, a media altura
        float to = m->has[g] ? fmaxf(6, RAD * (0.5f + 0.5f * (m->part[g] - 100) / (most - 100))) : 0;
        corner(g, glide(&part[g], to, 0.4f) * t, &x[g], &y[g]);
    }
    if (known > 2) {
        for (int g = 0; g < FG_ABS; g++) { int h = (g + 1) % FG_ABS; C2D_DrawTriangle(CX, CY, RELLENO, x[g], y[g], RELLENO, x[h], y[h], RELLENO, 0); }
    }
    for (int g = 0; g < FG_ABS; g++) {
        float x0, y0, x1, y1, ex, ey;
        corner(g, RAD * 0.5f, &x0, &y0); corner((g + 1) % FG_ABS, RAD * 0.5f, &x1, &y1); corner(g, RAD - 1, &ex, &ey);
        if (m->has[g]) line(CX, CY, ex, ey, 1, C2D_Color32(255, 255, 255, 120)); else dashed(CX, CY, ex, ey, 1.5f, 5, WHITE);
        line(x0, y0, x1, y1, 2, WHITE);
    }
    if (known > 2) for (int g = 0; g < FG_ABS; g++) { int h = (g + 1) % FG_ABS; line(x[g], y[g], x[h], y[h], 3, SUN); }
    for (int g = 0; g < FG_ABS; g++) {
        if (m->has[g]) {
            if (g == top && m->part[g] > 100.5f) star(x[g], y[g], 0.6f);
            else { disc(x[g], y[g], 5, INK); disc(x[g], y[g], 3.4f, m->did[g] ? SUN : WHITE); }
            snprintf(b, sizeof b, "%s %ld", T(NAME[g]), lroundf(m->part[g]));
        } else snprintf(b, sizeof b, "%s", T(NAME[g]));
        float w = textW(F16, b) + 18;
        rrect(LX[g] - w / 2 + 2, LY[g] + 2, w, 20, 10, SHADOW);
        rrect(LX[g] - w / 2, LY[g], w, 20, 10, m->has[g] ? col[g] : SOFT);
        text(F16, LX[g], LY[g], C, WHITE, b);
        if (!m->has[g] || !m->did[g]) { // la de pecho, al lado: debajo esta la punta
            const char *q = T(m->has[g] ? TX_FO_ESTE_MES_NO : TX_FO_AUN_SIN);
            if (!g) text(F13, LX[0] + w / 2 + 8, LY[0] + 2, L, INK, q);
            else text(F13, LX[g], g == 2 || g == 3 ? LY[g] - 17 : LY[g] + 21, C, INK, q);
        }
    }
    // la leyenda
    const char *first = T(TX_FO_PRIMER_100), *mon = T(MES_LARGO[monthOf(m->day)]);
    b[0] = 0;
    if (m->has[FG_ABS]) snprintf(b, sizeof b, "%s %ld", T(TX_FG_ABDOMINALES), lroundf(m->part[FG_ABS]));
    float w1 = textW(F13, first), w2 = textW(F13, mon), w3 = b[0] ? textW(F13, b) + 16 : 0, w = 20 + w1 + 16 + 20 + w2 + w3 + 24, q = 200 - w / 2;
    rrect(q, 217, w, 19, 9, CARD);
    q += 12; outline(q, 222, 14, 9, 2, 1.5f, INK, WHITE); text(F13, q + 20, 218, L, INK, first);
    q += 20 + w1 + 16; outline(q, 222, 14, 9, 2, 1.5f, INK, RELLENO); text(F13, q + 20, 218, L, INK, mon);
    if (b[0]) text(F13, q + 20 + w2 + 16, 218, L, HOT, b);
}
void pForceTop(const ForceView *v) {
    char b[32];
    if (v->pent != wasPent) { wasPent = v->pent; born = tick; fresh = true; }
    snprintf(b, sizeof b, TN(TX_FO_MESES, v->n), v->n);
    headBar(NULL, T(TX_FO_TITULO), v->n ? b : NULL, HB_WHO);
    if (!v->n) { card(40, 80, 318, 84, 10, 4, CARD, CARD_E); textWrap(F16, 199, 103, C, INK, T(TX_FO_AUN_NADA), 290, 19); return; }
    if (v->pent) shape(v); else chart(v);
}

// ---------- Abajo ----------
static bool arrow(float x, float y, bool right, bool on) {
    arrowButton(x, y, 24, 30, 5, right, on);
    return tapRep(x - 5, y - 10, 34, 50);
}
static void change(float y, const char *name, const char *val, float up, bool room) { // room: hay sitio para el nombre en dos renglones
    float w = textW(F16, val);
    if (room) { textWrap(F13, 20, y + (textLines(F13, name, 136 - w) > 1 ? -1 : 6), L, INK, name, 136 - w, 13); text(F16, 164, y + 4, R, up > 0 ? LEAF : up < 0 ? HOT : SOFT, val); return; }
    textFit(F16, 20, y, L, INK, name, 144 - w - 8);
    text(F16, 164, y, R, up > 0 ? LEAF : up < 0 ? HOT : SOFT, val);
}
Act pForceBottom(const ForceView *v) {
    Act a = {0};
    char b[96], w[24];
    if (!v->n) {
        sprite(M_A, 94, 40);
        if ((in.down | footer((Hint[]){{"B", T(TX_ATRAS), KEY_B}}, 1)) & KEY_B) { a.what = FO_ATRAS; cue(SFX_BACK, 1); }
        return a;
    }
    const ForceMonth *m = &v->m[v->sel];
    int now = lroundf(m->value), d = v->sel ? now - (int)lroundf(m[-1].value) : 0, go = 0;
    // el mes y su numero
    card(9, 6, 164, 86, 9, 3, CARD, CARD_E);
    text(F16, 91, 10, C, HOT, T(MES_LARGO[monthOf(m->day)]));
    if (arrow(14, 33, false, v->sel > 0)) go = -1;
    if (arrow(144, 33, true, v->sel < v->n - 1)) go = 1;
    glide(&num, m->value, 0.4f);
    if (m->any) textf(F28, 91, 31, C, INK, "%ld", lroundf(num)); else { int f = textW(F20, T(TX_FO_SIN_ENTRENOS)) > 98 ? F16 : F20; textFit(f, 91, f == F20 ? 37 : 40, C, INK, T(TX_FO_SIN_ENTRENOS), 98); }
    if (!m->any) snprintf(b, sizeof b, "%s", T(TX_FO_NI_SUBE));
    else if (!v->sel) snprintf(b, sizeof b, "%s", T(TX_FO_PARTIDA));
    else if (m->few) snprintf(b, sizeof b, "%s", T(TX_FO_POCOS));
    else if (!d) snprintf(b, sizeof b, "%s", T(v->sel == v->n - 1 ? TX_FO_IGUAL_VA : TX_FO_IGUAL_MES));
    else snprintf(b, sizeof b, T(v->sel == v->n - 1 ? TX_FO_EN_CURSO : TX_FO_RESPECTO), d);
    textFit(F13, 91, 71, C, SOFT, b, 150);
    // lo que mas cambio
    card(9, 101, 164, 106, 9, 3, CARD, CARD_E);
    if (m->any && (m->nTop || m->held[0])) {
        text(F13, 20, 105, L, SOFT, T(TX_FO_CAMBIO));
        int rows = m->nTop + (m->held[0] != 0); bool room = rows < 4;
        float y = room ? 121 : 123, H = rows < 3 ? 38 : room ? 28 : 20;
        for (int i = 0; i < m->nTop; i++, y += H) { int p = lroundf(m->top[i].pct); snprintf(b, sizeof b, p ? "%+d %%" : "%d %%", p); change(y, keyName(m->top[i].key), b, p, room); }
        if (m->held[0]) { snprintf(b, sizeof b, "+%d s", m->heldSecs); change(y, keyName(m->held), b, 1, room); }
    } else {
        if (!m->any) snprintf(b, sizeof b, "%s", T(TX_FO_SIGUE));
        else if (v->n == 1) snprintf(b, sizeof b, T(TX_FO_ENTRENA), monthLow(m->day + 31, w));
        else snprintf(b, sizeof b, "%s", T(TX_FO_VIENE));
        int n = textLines(F16, b, 142);
        textWrap(F16, 91, 154 - n * 9, C, INK, b, 142, 18);
    }
    // el entrenador
    int k = tick % 223 < 7 ? M_BLINK : v->happy ? M_GOOD : M_POINT;
    float hop = v->happy && tick - born < 60 ? 6 * fabsf(sinf((tick - born) * 0.105f)) : 0;
    if (hop > 0) moving = true;
    rrect(212, 203, 66, 7, 3, SHADOW);
    C2D_DrawImageAt(C2D_SpriteSheetGetImage(sheet, k), 180, 74 - hop, 0, NULL, 0.96f, 0.96f);
    card(181, 6, 128, 62, 9, 3, CARD, CARD_E);
    tri(236, 67, 256, 67, 246, 78, CARD_E); tri(239, 65, 253, 65, 246, 74, CARD);
    int f = textLines(F16, v->says, 115) > 3 ? F13 : F16, n = textLines(f, v->says, 115), lh = f == F16 ? 17 : 14;
    textWrap(f, 245, 36 - n * lh / 2.0f, C, INK, v->says, 115, lh);
    fresh = false;
    u32 q = in.down | footer((Hint[]){{"Y", T(v->pent ? TX_FO_VER_LINEA : TX_FO_VER_PENTAGONO), KEY_Y}, {"B", T(TX_ATRAS), KEY_B}}, 2);
    if (in.rep & (KEY_LEFT | KEY_L)) go = -1;
    if (in.rep & (KEY_RIGHT | KEY_R)) go = 1;
    if (q & KEY_B) { cue(SFX_BACK, 1); return (Act){FO_ATRAS, 0, 0}; }
    if (q & KEY_Y) { cue(SFX_PICK, 1); return (Act){FO_CAMBIAR, 0, 0}; }
    if (!go) return a;
    if (v->sel + go < 0 || v->sel + go >= v->n) { if (in.down | in.tap) cue(SFX_EDGE, 1); return a; }
    cue(SFX_MOVE, go > 0 ? 1.05f : 0.95f);
    return (Act){FO_MES, 0, go};
}
