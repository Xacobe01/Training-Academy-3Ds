// Dias de calistenia: el bloque en marcha, elegir formato y sus numeros. Ver bloques.h.
#include "bloques.h"
#include "ui.h"
#include "iso.h"
#define NUM RGB(28, 84, 140)
#define RED_E RGB(140, 34, 8)

// ---------- Piezas ----------
static C2D_Font fHuge; // cifras de unos 100 pixeles: se leen de lejos
static C2D_SpriteSheet icons;
static bool loaded;
static void load(void) {
    if (loaded) return;
    loaded = true;
    fHuge = C2D_FontLoad("romfs:/f150.bcfnt");
    icons = C2D_SpriteSheetLoad("romfs:/bloques.t3x");
    if (icons) C3D_TexSetFilter(C2D_SpriteSheetGetImage(icons, 0).tex, GPU_NEAREST, GPU_NEAREST);
}
static float hugeW(const char *s) {
    C2D_Text t; float w = 0;
    if (!fHuge) return textW(F78, s);
    C2D_TextFontParse(&t, fHuge, tbuf, s);
    float k = C2D_FontGetInfo(fHuge)->tglp->cellHeight / 30.0f;
    C2D_TextGetDimensions(&t, k, k, &w, NULL);
    return w;
}
static void huge(float cx, float cy, float z, u32 c, const char *s) { // cy: el medio de las cifras
    if (!fHuge) { text(F78, cx, cy - 67, C, c, s); return; }
    C2D_Text t;
    float w = hugeW(s) * z, k = C2D_FontGetInfo(fHuge)->tglp->cellHeight / 30.0f * z;
    C2D_TextFontParse(&t, fHuge, tbuf, s);
    C2D_TextOptimize(&t);
    C2D_DrawText(&t, C2D_WithColor | C2D_AtBaseline, roundf(cx - w / 2), roundf(cy + 46 * z), 0, k, k, c);
}
void tile(int f, float x, float y) { load(); if (icons) C2D_DrawImageAt(C2D_SpriteSheetGetImage(icons, f), roundf(x), roundf(y), 0, NULL, 1, 1); }
int blkTile(const Exercise *e) { return e->fmt == FM_EMOM ? FT_EMOM : e->fmt == FM_CIRC ? FT_CIRC : e->fmt == FM_LADDER ? FT_LADDER : e->timed ? FT_HOLD : FT_SETS; }
static const Text FNAME[NFT] = {TX_BK_FMT_EMOM, TX_BK_FMT_CIRC, TX_BK_FMT_LADDER, TX_BK_FMT_SETS, TX_BK_FMT_HOLD};
static void sign(float cx, float cy, bool plus) { rect(cx - 6, cy - 1.5f, 12, 3, WHITE); if (plus) rect(cx - 1.5f, cy - 6, 3, 12, WHITE); }
static void check(float x, float y) { line(x - 4.5f, y + 0.5f, x - 1, y + 4, 2.6f, WHITE); line(x - 1, y + 4, x + 5, y - 3.5f, 2.6f, WHITE); disc(x - 1, y + 4, 1.3f, WHITE); }
static void clockText(int s, char *b, size_t n) { snprintf(b, n, "%d:%02d", s / 60, s % 60); }
static void clockCard(const char *s, u32 col, u32 fill, u32 edge) { card(10, 32, 252, 130, 10, 4, fill, edge); huge(136, 97, fminf(1, 230 / hugeW(strlen(s) > 4 ? "00:00" : "0:00")), col, s); }
static void sideCard(const char *n, const char *under) { card(272, 32, 116, 130, 10, 4, BOARD, CARD_E); huge(330, 84, fminf(0.72f, 100 / hugeW(n)), INK, n); textFit(F20, 330, 131, C, INK, under, 106); }
static void nameCard(const char *name, const char *right) {
    card(10, 170, 378, 38, 9, 3, CARD, CARD_E);
    float w = 0;
    if (right && *right) { int f = textW(F20, right) <= 150 ? F20 : F16; w = fminf(textW(f, right), 150); textFit(f, 374, f == F20 ? 175 : 178, R, HOT, right, 150); }
    bool big = textW(F28, name) <= 346 - w;
    textFit(big ? F28 : F20, 24, big ? 170 : 175, L, INK, name, 346 - w);
}
static void track(const Work *k) { // hechos, el de ahora y los que faltan. En la escalera, cada una es un punto
    int per = k->fmt == FM_LADDER ? k->ex[0].every : 1, n = k->rounds / per, at = k->round / per;
    float gap = n > 1 ? fminf(58, 356.0f / (n - 1)) : 0, x0 = 200 - gap * (n - 1) / 2, y = 225, r0 = gap && gap < 24 ? gap / 2 - 1 : 10;
    for (int i = 0; i < n; i++) {
        bool done = i < at, here = i == at && k->state != WK_DONE, bad = false;
        for (int q = i * per; q < (i + 1) * per; q++) bad |= k->state == WK_DONE ? q < k->round && k->reps[q] < k->goal[q] : q < k->round + (here && per == 1) && k->miss[q];
        float x = x0 + gap * i, r = here ? r0 + 2 : r0;
        if (i < n - 1 && gap > 36) for (int q = 0; q < 3; q++) disc(x + gap * (0.36f + 0.14f * q), y, 2.5f, done ? LEAF : PEND);
        disc(x + 1.5f, y + 1.5f, r, SHADOW); disc(x, y, r, here ? HOT : bad ? RED_E : done ? LEAF_E : CARD_E);
        disc(x, y, r - 2, bad ? HOT : done ? LEAF : here ? SUN : CARD);
        if (r0 < 8) continue; // muchos: solo el color
        if (done && !bad) check(x, y); else textf(F16, x, y - 11, C, bad ? WHITE : here ? HOT : SOFT, "%d", i + 1);
    }
}
static void kgText(const Exercise *e, int w, char *b, size_t n) {
    char t[16];
    if (!w) { b[0] = 0; return; }
    snprintf(b, n, "%s%s kg", e->eq == EQ_ASSIST ? "-" : e->eq == EQ_BODY ? "+" : "", fmtW(w, t));
}
static void bigButton(float x, float y, float w, float h, u32 f, u32 e, u32 c, const char *s, const char *key, bool onColor, u32 bit) {
    btnKey = bit;
    float d = button(x, y, w, h, 16, f, e);
    int z = h > 60 ? F28 : F20;
    if (textW(z, s) > w - 50) z = z == F28 ? F20 : F16;
    keyText(z, x + w / 2 + d, y + h / 2 - (z == F28 ? 19 : z == F20 ? 14 : 11) + d, c, s, key, onColor);
    btnKey = 0;
}
static void stairs(const Work *k, float x, float y, float w, float h) { // los peldaños de esta escalera
    int n = k->ex[0].every, base = k->round / n * n;
    float g = n > 3 ? 3 : 6, sw = fminf(82, (w - g * (n - 1)) / n), low = n > 1 ? fminf(h / 2, 44) : h;
    x += (w - sw * n - g * (n - 1)) / 2;
    for (int i = 0; i < n; i++) {
        float q = n > 1 ? low + (h - low) * i / (n - 1) : h, bx = x + i * (sw + g);
        bool done = base + i < k->round, on = base + i == k->round, bad = done && k->miss[base + i];
        rrect(bx + 3, y + h - q + 3, sw, q, 7, SHADOW);
        outline(bx, y + h - q, sw, q, 7, 2.5f, on ? HOT : bad ? RED_E : done ? LEAF_E : CARD_E, on ? SUN : bad ? CORAL : done ? LEAF : CARD);
        float cx = bx + sw / 2, cy = y + h - q / 2;
        if (done && !bad) { line(cx - 9, cy + 1, cx - 2, cy + 8, 5, WHITE); line(cx - 2, cy + 8, cx + 10, cy - 7, 5, WHITE); disc(cx - 2, cy + 8, 2.5f, WHITE); }
        else textf(F28, cx, cy - 19, C, on ? HOT : bad ? WHITE : SOFT, "%d", k->goal[base + i]);
    }
}
static void mini(const char *code, float x, float y, float z) { C3D_Mtx was; C2D_ViewSave(&was); C2D_ViewTranslate(x, y); C2D_ViewScale(z, z); artDraw(code, 0, 0, NULL, artFrames(code) / 2); C2D_ViewRestore(&was); }
// Fila con menos, valor y mas: -1, 1 o 0.
static float rowH = 30; // con cuatro ejercicios en un circuito, mas bajas
static int stepRow(float y, const char *label, const char *val, bool sel, bool kg) {
    int r = 0;
    if (sel) focus(6, y - 3, 306, rowH + 6, 11);
    card(9, y, 300, rowH, 9, 2, WHITE, CARD_E);
    y += (rowH - 30) / 2;
    if (textW(F16, label) <= 138) text(F16, 20, y + 6, L, INK, label); else if (textW(F13, label) <= 138) text(F13, 20, y + 8, L, INK, label); else text2(F13, 20, y + (rowH < 30 ? 1.5f : 2), L, INK, label, 138, rowH < 30 ? 10 : 11.5f);
    for (int i = 0; i < 2; i++) {
        float x = i ? 262 : 164, d = button(x, y + 3, 40, 22, 7, SKY, NUM);
        sign(x + d + 20, y + d + 14, i);
        if (kg ? tapHold(x - 4, y - 1, 48, 32) : tapRep(x - 4, y - 1, 48, 32)) r = i ? 1 : -1;
    }
    int f = textW(F20, val) > 52 ? F16 : F20;
    textFit(f, 233, y + (f == F16 ? 6 : 3), C, HOT, val, 56);
    if (kg && tap(207, y - 1, 53, 32)) return 2;
    if (sel && (in.rep & (KEY_LEFT | KEY_RIGHT))) r = in.rep & KEY_RIGHT ? 1 : -1;
    return r;
}

// Los bloques de un dia, arriba: icono, ejercicio, formato y numeros.
static void rowText(const Routine *r, int i, char *b, size_t n) {
    const Exercise *e = &r->ex[i];
    char x[16], y[16];
    if (e->fmt) { blkText(e, blockLen(r, i), b, n); return; }
    if (e->timed) { fmtSecs(e->repMin, x); fmtSecs(e->repMax, y); } else { snprintf(x, sizeof x, "%d", e->repMin); snprintf(y, sizeof y, "%d", e->repMax); }
    snprintf(b, n, e->repMin == e->repMax ? "%d × %s" : "%d × %s-%s", e->sets, x, y);
}
void blockRows(const Routine *r, float y, float dy) {
    char b[64];
    for (int i = 0; i < r->n; i += blockLen(r, i), y += dy) {
        const Exercise *e = &r->ex[i];
        int n = blockLen(r, i);
        rowText(r, i, b, sizeof b);
        if (dy < 30) { // muchos: un renglon cada uno, sin icono
            textMore(F13, 24, y, INK, exName(e), n - 1, 190); textFit(F13, 376, y, R, HOT, b, 160);
            continue;
        }
        tile(blkTile(e), 20, y);
        float w = textW(F16, b);
        textMore(F16, 58, y - 2, INK, exName(e), n - 1, 306 - w);
        text(F13, 58, y + 14, L, SOFT, T(FNAME[blkTile(e)]));
        text(F16, 376, y + 4, R, HOT, b);
    }
}

// ---------- El bloque en marcha ----------
static int offer; // para que el boton de bajar no salga de golpe debajo del dedo
void pWorkEnter(void) { load(); offer = 0; }
static void title(const Work *k, int round, char *b, size_t n) {
    int per = k->ex[0].every;
    if (k->fmt == FM_CIRC) snprintf(b, n, T(TX_BK_CIRC_DE), per);
    else if (k->fmt == FM_LADDER) snprintf(b, n, T(TX_BK_ESCALERA_DE), round / per + 1, k->rounds / per);
    else snprintf(b, n, T(per == 1 ? TX_BK_MINUTO_DE : TX_BK_TURNO_DE), round + 1, k->rounds);
}
static void circTop(const WorkView *v, int s) { // el tiempo que queda, las vueltas y los ejercicios
    const Work *k = v->k;
    char q[16];
    bool last = s <= 3 && !k->stop;
    int laps = k->round / k->n;
    clockText(s, q, sizeof q);
    card(10, 32, 252, 100, 10, 4, last ? HOT : WHITE, last ? RED_E : CARD_E);
    huge(136, 82, fminf(0.8f, 232 / hugeW(strlen(q) > 4 ? "00:00" : "0:00")), k->stop ? SOFT : last ? WHITE : INK, q);
    card(272, 32, 116, 100, 10, 4, BOARD, CARD_E);
    snprintf(q, sizeof q, "%d", laps);
    huge(330, 71, 0.52f, INK, q);
    text(F16, 330, 107, C, INK, T(laps == 1 ? TX_BK_VUELTA : TX_BK_VUELTAS));
    float w = (378 - 6.0f * (k->n - 1)) / k->n, z = fminf(0.5f, (w - 14) / 220);
    for (int i = 0; i < k->n; i++) {
        const Exercise *e = &k->ex[i];
        const char *art = artOf(e);
        float x = 10 + i * (w + 6);
        bool small = textW(F16, exName(e)) > w - 8, two = small && textW(F13, exName(e)) > w - 6;
        card(x, 142, w, 88, 9, 3, CARD, CARD_E);
        if (art[0]) mini(art, x + w / 2 - 110 * z + (k->n > 1 ? 6 : 0), (two ? 145 : 151) + (0.5f - z) * 92, z);
        if (e->timed) snprintf(q, sizeof q, "%d s", k->goal[i]); else snprintf(q, sizeof q, "%d", k->goal[i]);
        text(F28, x + 9, 142, L, HOT, q);
        if (two) text2(F13, x + w / 2, 200, C, INK, exName(e), w - 6, 12);
        else text(small ? F13 : F16, x + w / 2, small ? 206 : 204, C, INK, exName(e));
    }
}
static bool sec(const Work *k) { return k->ex[0].timed; }
static void heading(const WorkView *v, const char *mid) {
    char l[16];
    snprintf(l, sizeof l, "%d/%d", v->at, v->blocks);
    headBar(l, mid, NULL, HB_TIMER);
}
void pWorkTop(const WorkView *v) {
    const Work *k = v->k;
    char b[96], q[64];
    int s = (wkLeft(k, v->now) + 999) / 1000, i = k->state == WK_DONE ? 0 : wkEx(k, k->round);
    const Exercise *e = &k->ex[i];
    if (k->state == WK_DONE) {
        int reps, full, n = wkDone(k, &reps, &full);
        heading(v, T(k->fmt == FM_CIRC ? TX_BK_ACABADO_CIRC : k->fmt == FM_LADDER ? TX_BK_ACABADA_ESC : TX_BK_ACABADO));
        card(12, 32, 246, 108, 10, 4, BOARD, CARD_E);
        textMore(F16, 24, 36, INK, exName(e), k->n - 1, 222);
        if (k->fmt == FM_CIRC) {
            snprintf(b, sizeof b, "%d", full);
            text(F46, 24, 52, L, INK, b); text(F20, 24 + textW(F46, b) + 8, 77, L, SOFT, T(full == 1 ? TX_BK_VUELTA : TX_BK_VUELTAS));
            bool all = true;
            for (int q = 0; q < k->n; q++) all &= !k->ex[q].timed;
            if (all) textf(F16, 24, 112, L, HOT, T(TX_BK_EN_TOTAL), reps);
            mascot(264, 62);
            bubble();
            return;
        }
        snprintf(b, sizeof b, "%d", reps);
        text(F46, 24, 52, L, INK, b); textf(F20, 24 + textW(F46, b) + 8, 77, L, SOFT, T(sec(k) ? TX_BK_DE_SEGS : TX_BK_DE_REPS), k->plan);
        textf(F16, 24, 112, L, HOT, T(k->fmt == FM_LADDER ? TX_BK_COMPLETOS_P : k->ex[0].every == 1 ? TX_BK_COMPLETOS : TX_BK_COMPLETOS_T), full, k->rounds);
        (void)n;
        mascot(264, 62);
        bubble();
        track(k);
        return;
    }
    title(k, k->round, b, sizeof b);
    heading(v, k->stop ? T(TX_MJ_PAUSA) : b);
    if (k->fmt == FM_CIRC && k->state == WK_RUN) { circTop(v, s); return; }
    char right[NOTE_LEN];
    kgText(e, k->w[i], right, sizeof right);
    if (!*right) noteAt(e, wkSet(k, k->round) - 1, right, sizeof right);
    if (k->fmt == FM_LADDER && k->state == WK_RUN) {
        card(10, 32, 210, 130, 10, 4, BOARD, CARD_E);
        stairs(k, 22, 46, 186, 98);
        card(230, 32, 158, 130, 10, 4, k->stop ? CARD : WHITE, CARD_E);
        snprintf(q, sizeof q, "%d", k->goal[k->round]);
        huge(309, 86, 0.8f, k->stop ? SOFT : INK, q);
        text(F20, 309, 133, C, INK, "reps");
    } else if (k->state == WK_PLACE && !wkResting(k)) {
        card(10, 32, 252, 130, 10, 4, BOARD, CARD_E);
        const char *art = artOf(e);
        if (!art[0]) coachIn(136, 44, 104);
        else {
            ArtLoad l = {.up = k->w[i], .down = k->w[i]};
            int en = artEnter(art), n = artFrames(art), f = k->stop || !n ? en : en + (int)((PLACE_MS - wkLeft(k, v->now)) * 60 / 1000) % n;
            (isoHas(art) ? isoDraw : artDraw)(art, 26, 50, &l, f);
        }
        card(272, 32, 116, 130, 10, 4, s <= 3 ? HOT : WHITE, s <= 3 ? RED_E : CARD_E);
        snprintf(q, sizeof q, "%d", s);
        text(F16, 330, 36, C, s <= 3 ? WHITE : SOFT, T(TX_BK_EMPIEZA_EN));
        huge(330, 104, fminf(0.8f, 100 / hugeW(q)), s <= 3 ? WHITE : INK, q);
    } else {
        clockText(s, q, sizeof q);
        bool last = s <= 3 && !k->stop;
        clockCard(q, k->stop ? SOFT : last ? WHITE : INK, last ? HOT : WHITE, last ? RED_E : CARD_E);
        snprintf(q, sizeof q, "%d", k->goal[k->round]);
        sideCard(q, k->fmt == FM_LADDER ? T(TX_BK_Y_AHORA) : e->timed ? T(TX_CA_SEGUNDOS) : "reps");
    }
    if (k->fmt == FM_CIRC && k->n > 1) snprintf(right, sizeof right, "+%d", k->n - 1);
    nameCard(exName(e), right);
    if (k->fmt != FM_CIRC) track(k);
}
static void nextCard(const WorkView *v) {
    const Work *k = v->k;
    char b[96], a[NOTE_LEN], c[NOTE_LEN];
    int q = k->round + 1, s = (wkLeft(k, v->now) + 999) / 1000;
    bool last = q >= k->rounds, change = false;
    const Exercise *e = &k->ex[last ? 0 : wkEx(k, q)];
    a[0] = 0;
    if (!last) {
        noteAt(e, wkSet(k, q) - 1, a, sizeof a);
        if (wkSet(k, q) > 1) noteAt(e, wkSet(k, q) - 2, c, sizeof c); else strcpy(c, a);
        change = k->n > 1 || strcmp(a, c) || k->goal[q] != k->goal[k->round];
        if (k->n == 1 && !strcmp(a, c)) a[0] = 0;
    }
    bool hot = change && (k->n == 1 || s <= 10); // si cambia algo, que se vea
    card(8, 8, 302, 74, 10, 3, hot ? SUN : CARD, hot ? HOT : CARD_E);
    text(F16, 22, 12, L, hot ? HOT : SOFT, T(TX_BK_DESPUES));
    if (!last) textf(F13, 298, 14, R, hot ? INK : SOFT, T(k->ex[0].every == 1 ? TX_BK_MINUTO : TX_BK_TURNO), q + 1);
    if (last) snprintf(b, sizeof b, "%s", T(TX_BK_ULTIMO));
    else if (k->n > 1 && !e->timed) snprintf(b, sizeof b, "%d × %s", k->goal[q], exName(e));
    else if (k->n > 1) snprintf(b, sizeof b, "%s · %d s", exName(e), k->goal[q]);
    else if (k->goal[q] != k->goal[k->round]) snprintf(b, sizeof b, e->timed ? "%d s" : T(TX_REPS), k->goal[q]);
    else snprintf(b, sizeof b, T(e->timed ? TX_BK_OTROS_SEG : TX_BK_OTRAS), k->goal[q]);
    int f = textW(F28, b) <= 276 ? F28 : textW(F20, b) <= 276 ? F20 : F16;
    textFit(f, 22, f == F28 ? 29 : f == F20 ? 34 : 37, L, INK, b, 276);
    if (*a) snprintf(b, sizeof b, "%.90s", a);
    else if (v->next) snprintf(b, sizeof b, T(TX_BK_AL_ACABAR), v->next);
    else snprintf(b, sizeof b, "%s", T(TX_BK_AL_ACABAR_FIN));
    textFit(F13, 22, 62, L, hot ? INK : SOFT, b, 276);
}
static bool bienButton(const WorkView *v) {
    btnKey = KEY_A;
    float o = confirmButton(!v->calm, 40, 162, 238, 40, 18, pulse(SUN, SUN_HI), SUN_E);
    btnKey = 0;
    keyText(F20, 159 + o, 168 + o, v->calm ? SOFT : HOT, T(TX_BK_BIEN), "A", false);
    return !v->calm && (tap(36, 159, 246, 48) || (in.down & KEY_A));
}
static Act circDone(const WorkView *v) { // las vueltas, y hasta donde llego en la ultima. sel: 0, vueltas; 1.., ejercicio
    const Work *k = v->k;
    Act a = {0};
    char b[24];
    int n = k->n, sel = k->sel > n ? 0 : k->sel, from = k->laps * n;
    float gap = n > 3 ? 26.5f : 32;
    snprintf(b, sizeof b, "%d", k->laps);
    int d = stepRow(6, T(TX_BK_VUELTAS_ENTERAS), b, sel == 0, false);
    if (d) a = (Act){BK_VUELTAS, 0, d};
    text(F13, 20, 39, L, SOFT, T(TX_BK_A_MEDIAS));
    if (n > 3) rowH = 24;
    for (int i = 0; i < n; i++) {
        snprintf(b, sizeof b, T(TX_BK_DE_N), k->reps[from + i], k->goal[from + i]);
        d = stepRow(57 + i * gap, exName(&k->ex[i]), b, sel == i + 1, false);
        if (d) a = (Act){BK_REPS, i + 1, d * (k->ex[i].timed ? 5 : 1)};
    }
    rowH = 30;
    bool ok = bienButton(v);
    u32 key = in.down | footer((Hint[]){{"L/R", T(TX_BK_CAMBIAR_TURNO), 0}, {"< >", T(TX_BK_CAMBIAR), 0}, {"B", T(TX_VOLVER), KEY_B}}, v->back ? 3 : 2);
    if (v->back && (key & KEY_B)) return (Act){BK_ATRAS, 0, 0};
    (void)key;
    if (a.what) { cue(SFX_PICK, a.v > 0 ? 1.06f : 0.94f); return a; }
    if (ok) { cue(SFX_OK, 1); return (Act){BK_BIEN, 0, 0}; }
    if (in.rep & (KEY_UP | KEY_DOWN | KEY_L | KEY_R)) { // como en el EMOM: L y R eligen, izquierda y derecha cambian
        int to = sel + (in.rep & (KEY_DOWN | KEY_R) ? 1 : -1);
        if (to < 0 || to > n) { cue(SFX_EDGE, 1); return a; }
        cue(SFX_MOVE, 1);
        return (Act){BK_ELEGIR, to, 0};
    }
    return a;
}
static Act doneBottom(const WorkView *v) {
    const Work *k = v->k;
    if (k->fmt == FM_CIRC) return circDone(v);
    int per = k->fmt == FM_LADDER ? k->ex[0].every : 0;
    Act a = {0};
    char b[48], t[16];
    int n = k->round, cols = n > 15 ? 10 : 5, rows = (n + cols - 1) / cols;
    float w = cols == 10 ? 27 : 55, gx = cols == 10 ? 30 : 60.5f, h = rows > 2 ? 32 : 43, gy = rows > 2 ? 37 : 51;
    if (n > 30) { h = 15; gy = 18; }
    for (int i = 0; i < n; i++) {
        float x = 10 + i % cols * gx, y = 9 + i / cols * gy;
        bool sel = i == k->sel, bad = k->reps[i] < k->goal[i] || k->miss[i];
        if (sel) focus(x - 4, y - 4, w + 8, h + 8, 11);
        card(x, y, w, h, n > 30 ? 4 : 8, 2, sel ? WHITE : CARD, CARD_E);
        if (h > 40) { if (per) textf(F13, x + w / 2, y + 1, C, SOFT, T(TX_BK_DE_N), k->reps[i], k->goal[i]); else textf(F13, x + w / 2, y + 1, C, SOFT, T(TX_BK_MIN), i + 1); textf(F20, x + w / 2, y + 14, C, bad ? HOT : INK, "%d", k->reps[i]); }
        else if (n > 30) textf(F13, x + w / 2, y - 1, C, bad ? HOT : INK, "%d", k->reps[i]);
        else { if (cols == 5) textf(F13, x + 5, y, L, SOFT, "%d", i + 1); textf(F20, x + w / 2 + (cols == 5 ? 5 : 0), y + 2, C, bad ? HOT : INK, "%d", k->reps[i]); }
        if (tap(x - 2, y - 3, gx, gy)) { a = (Act){BK_ELEGIR, i, 0}; cue(SFX_MOVE, 1); }
    }
    snprintf(b, sizeof b, T(k->ex[0].every == 1 ? TX_BK_MINUTO : TX_BK_TURNO), k->sel + 1);
    if (per) snprintf(b, sizeof b, T(TX_BK_PELDANO_N), k->sel / per + 1, k->sel % per + 1);
    if (k->n > 1) snprintf(b, sizeof b, "%d · %.40s", k->sel + 1, exName(&k->ex[wkEx(k, k->sel)]));
    snprintf(t, sizeof t, "%d", k->reps[k->sel]);
    int d = stepRow(121, b, t, false, false);
    if (in.rep & (KEY_LEFT | KEY_RIGHT)) d = in.rep & KEY_RIGHT ? 1 : -1;
    if (d && !a.what) { a = (Act){BK_REPS, 0, d}; cue(SFX_PICK, d > 0 ? 1.06f : 0.94f); }
    bool ok = bienButton(v);
    Hint hs[5] = {{"L/R", T(TX_BK_CAMBIAR_TURNO), 0}, {"< >", T(TX_BK_CAMBIAR), 0}, {"X", T(TX_BK_TODAS), KEY_X}};
    int nh = 3;
    if (k->round < k->rounds) hs[nh++] = (Hint){"Y", T(TX_SEGUIR), KEY_Y};
    if (v->back) hs[nh++] = (Hint){"B", T(TX_VOLVER), KEY_B};
    u32 key = in.down | footer(hs, nh);
    if (v->back && (key & KEY_B)) return (Act){BK_ATRAS, 0, 0};
    if (a.what) return a;
    if (ok) { cue(SFX_OK, 1); return (Act){BK_BIEN, 0, 0}; }
    if (in.rep & (KEY_L | KEY_R | KEY_UP | KEY_DOWN)) {
        int by = in.rep & (KEY_UP | KEY_DOWN) ? cols : 1, to = k->sel + (in.rep & (KEY_R | KEY_DOWN) ? by : -by);
        if (to < 0 || to >= n) { cue(SFX_EDGE, 1); return a; }
        cue(SFX_MOVE, 1);
        return (Act){BK_ELEGIR, to, 0};
    }
    if ((key & KEY_X) && !v->calm) { cue(SFX_PICK, 1); return (Act){BK_TODAS, 0, 0}; }
    if ((key & KEY_Y) && k->round < k->rounds && !v->calm) { cue(SFX_OK, 1); return (Act){BK_SEGUIR, 0, 0}; }
    return a;
}
Act pWorkBottom(const WorkView *v) {
    const Work *k = v->k;
    char b[64];
    if (k->state == WK_DONE) return doneBottom(v);
    if (k->stop) {
        bool any = k->round > 0 || k->state == WK_RUN;
        bigButton(8, 14, 302, 84, LEAF, LEAF_E, WHITE, T(TX_BK_SEGUIR), "A", true, KEY_A);
        bigButton(48, 116, 222, 44, CARD, CARD_E, INK, T(any && k->round ? TX_BK_ACABAR : TX_BK_SALIR), "X", false, KEY_X);
        textWrap(F13, 159, 172, C, SOFT, T(TX_BK_PAUSA_NOTA), 290, 16);
        u32 key = in.down | footer((Hint[]){{"START", T(TX_BK_SEGUIR), KEY_START}}, 1);
        if ((key & (KEY_A | KEY_START)) || tap(8, 14, 302, 88)) { cue(SFX_OK, 1); return (Act){BK_SEGUIR, 0, 0}; }
        if ((key & KEY_X) || tap(48, 116, 222, 48)) { cue(SFX_BACK, 1); return (Act){BK_ACABAR, 0, 0}; }
        return (Act){0};
    }
    if (wkResting(k)) {
        animate();
        card(8, 8, 302, 112, 10, 3, BOARD, CARD_E);
        stairs(k, 20, 20, 278, 84);
        bigButton(56, 134, 206, 44, pulse(SUN, SUN_HI), SUN_E, HOT, T(TX_BK_EMPEZAR_YA), "A", false, KEY_A);
        textFit(F13, 159, 188, C, SOFT, T(TX_BK_SUENA), 290);
        u32 key = in.down | footer((Hint[]){{"START", T(TX_MJ_PAUSA_BOTON), KEY_START}}, 1);
        if (key & KEY_START) { cue(SFX_OK, 1); return (Act){BK_PAUSA, 0, 0}; }
        if (!v->calm && ((key & KEY_A) || tap(56, 132, 206, 50))) return (Act){BK_YA, 0, 0};
        return (Act){0};
    }
    if (k->state == WK_PLACE) {
        animate();
        int kgs = 0, which = 0, d = 0; // solo el primero con kilos: los demas, en la rutina
        for (int i = 0; i < k->n && !kgs; i++) if (usesKg(&k->ex[i])) { kgs = 1; which = i; }
        card(8, 8, 302, kgs ? 56 : 74, 10, 3, CARD, CARD_E);
        tile(blkTile(&k->ex[0]), 18, kgs ? 21 : 30);
        text(F20, 56, kgs ? 11 : 14, L, INK, T(FNAME[blkTile(&k->ex[0])]));
        if (k->round && k->fmt == FM_LADDER) snprintf(b, sizeof b, T(TX_BK_SIGUES_PELDANO), k->round / k->ex[0].every + 1);
        else if (k->round) snprintf(b, sizeof b, T(TX_BK_SIGUES_EN), k->round + 1); else blkText(k->ex, k->n, b, sizeof b);
        textFit(F16, 56, kgs ? 36 : 42, L, HOT, b, 244);
        if (kgs) {
            char w[24];
            kgText(&k->ex[which], k->w[which], w, sizeof w);
            d = stepRow(76, T(k->ex[which].eq == EQ_ASSIST ? TX_BK_GOMA : TX_BK_KILOS), *w ? w : "0 kg", true, true);
        }
        bigButton(8, kgs ? 118 : 94, 302, kgs ? 64 : 84, pulse(SUN, SUN_HI), SUN_E, HOT, T(TX_BK_EMPEZAR_YA), "A", false, KEY_A);
        char note[NOTE_LEN] = "";
        if (kgs) noteAt(&k->ex[wkEx(k, k->round)], wkSet(k, k->round) - 1, note, sizeof note); // arriba su sitio es de los kilos
        textFit(F13, 159, 188, C, *note ? INK : SOFT, *note ? note : T(k->fmt == FM_EMOM ? TX_BK_NO_TOQUES : TX_BK_SUENA), 290);
        u32 key = in.down | footer((Hint[]){{"B", T(TX_MAPA), KEY_B}, {"START", T(TX_MJ_PAUSA_BOTON), KEY_START}, {"Y", T(TX_PE_TITULO), KEY_Y}}, kgs ? 3 : 2);
        if (kgs && (d == 2 || (key & KEY_Y))) { cue(SFX_OK, 1); return (Act){BK_KG_TECLADO, which, 0}; }
        if (d) { cue(SFX_WEIGHT, d > 0 ? 1.06f : 0.94f); return (Act){BK_KG, which, d}; }
        if (key & KEY_B) { cue(SFX_BACK, 1); return (Act){BK_ATRAS, 0, 0}; }
        if (key & KEY_START) { cue(SFX_OK, 1); return (Act){BK_PAUSA, 0, 0}; }
        if (!v->calm && ((key & KEY_A) || tap(8, kgs ? 118 : 94, 302, kgs ? 68 : 88))) return (Act){BK_YA, 0, 0};
        return (Act){0};
    }
    if (k->fmt == FM_CIRC) {
        snprintf(b, sizeof b, T(TX_BK_VUELTA_HECHA), k->round / k->n + 1);
        bigButton(8, 8, 302, 150, LEAF, LEAF_E, WHITE, b, "A", true, KEY_A);
        textWrap(F16, 159, 169, C, INK, T(TX_BK_CIRC_NOTA), 290, 18);
        u32 key = in.down | footer((Hint[]){{"START", T(TX_MJ_PAUSA_BOTON), KEY_START}}, 1);
        if (key & KEY_START) { cue(SFX_OK, 1); return (Act){BK_PAUSA, 0, 0}; }
        if (!v->calm && ((key & KEY_A) || tap(8, 8, 302, 154))) return (Act){BK_VUELTA, 0, 0};
        return (Act){0};
    }
    if (k->fmt == FM_LADDER) {
        int per = k->ex[0].every, q = k->round + 1;
        char r[16];
        bigButton(8, 8, 302, 112, LEAF, LEAF_E, WHITE, T(TX_BK_PELDANO_HECHO), "A", true, KEY_A);
        bigButton(56, 134, 206, 40, CARD, CARD_E, INK, T(TX_BK_NO_LLEGO), "B", false, KEY_B);
        clockText(cfg.rest, r, sizeof r);
        if (q >= k->rounds) snprintf(b, sizeof b, "%s", T(TX_BK_LUEGO_FIN));
        else if (q % per) snprintf(b, sizeof b, T(TX_BK_LUEGO_PELDANO), RUNG_MS / 1000, q % per + 1);
        else snprintf(b, sizeof b, T(TX_BK_LUEGO_ESCALERA), r, q / per + 1);
        textFit(F13, 159, 188, C, SOFT, b, 290);
        u32 key = in.down | footer((Hint[]){{"START", T(TX_MJ_PAUSA_BOTON), KEY_START}}, 1);
        if (key & KEY_START) { cue(SFX_OK, 1); return (Act){BK_PAUSA, 0, 0}; }
        if (v->calm) return (Act){0};
        if ((key & KEY_B) || tap(56, 132, 206, 46)) return (Act){BK_CORTO, 0, 0};
        if ((key & KEY_A) || tap(8, 8, 302, 116)) return (Act){BK_PASO, 0, 0};
        return (Act){0};
    }
    nextCard(v);
    bool bad = k->miss[k->round], last = k->round == k->rounds - 1;
    int less = wkLower(k);
    if (!less) offer = 0; else if (offer < 30) { offer++; animate(); }
    float h = less ? 48 : 84;
    bigButton(8, 94, 302, h, bad ? CORAL : CARD, bad ? RED_E : CARD_E, bad ? WHITE : INK, T(bad ? TX_BK_APUNTADO : TX_BK_NO_LLEGO), "A", bad, KEY_A);
    if (less) {
        snprintf(b, sizeof b, T(TX_BK_BAJAR), less);
        bigButton(48, 150, 222, 34, LEAF, LEAF_E, WHITE, b, "X", true, KEY_X);
    }
    textFit(F13, 159, less ? 191 : 188, C, SOFT, T(bad ? TX_BK_LUEGO_CORRIGES : TX_BK_NO_TOQUES), 290);
    Hint hs[2] = {{"START", T(TX_MJ_PAUSA_BOTON), KEY_START}, {"Y", T(TX_BK_YA_ESTA), KEY_Y}}; // en el ultimo no hay a que esperar
    u32 key = in.down | footer(hs, last ? 2 : 1);
    if (key & KEY_START) { cue(SFX_OK, 1); return (Act){BK_PAUSA, 0, 0}; }
    if (last && (key & KEY_Y)) { cue(SFX_OK, 1); return (Act){BK_HECHO, 0, 0}; }
    if (less && offer >= 30 && ((key & KEY_X) || tap(48, 148, 222, 40))) { cue(SFX_OK, 1); return (Act){BK_BAJAR, 0, 0}; }
    if (!v->calm && ((key & KEY_A) || tap(8, 94, 302, h))) { cue(bad ? SFX_BACK : SFX_PICK, 0.8f); return (Act){BK_FALLO, 0, 0}; }
    return (Act){0};
}

// ---------- TRY: una serie al maximo antes de empezar ----------
void pTryTop(const Exercise *e, int best, int f) {
    char b[16];
    const char *art = artOf(e);
    load();
    headBar(NULL, T(TX_PR_TITULO), NULL, HB_TIMER);
    card(10, 32, 252, 130, 10, 4, BOARD, CARD_E);
    if (art[0]) { ArtLoad l = {0}; int en = artEnter(art), n = artFrames(art); (isoHas(art) ? isoDraw : artDraw)(art, 26, 50, &l, n ? en + f % n : en); }
    else coachIn(136, 44, 104);
    snprintf(b, sizeof b, "%d", best);
    if (best) sideCard(b, T(TX_PR_MEJOR)); else { card(272, 32, 116, 130, 10, 4, BOARD, CARD_E); textWrap(F16, 330, 80, C, SOFT, T(TX_BK_SIN_MARCA), 100, 18); }
    nameCard(exName(e), "");
}
Act pTryBottom(int reps, bool calm) {
    char b[16];
    int d = 0;
    animate();
    card(8, 8, 302, 104, 10, 3, CARD, CARD_E);
    text(F16, 159, 13, C, INK, T(TX_PR_CUANTAS));
    snprintf(b, sizeof b, "%d", reps);
    huge(159, 72, 0.55f, HOT, b);
    for (int i = 0; i < 2; i++) {
        float x = i ? 236 : 22;
        btnKey = i ? KEY_RIGHT : KEY_LEFT;
        float o = button(x, 48, 60, 48, 10, SKY, NUM);
        btnKey = 0;
        sign(x + 30 + o, 72 + o, i);
        if (tapRep(x - 4, 44, 68, 56)) d = i ? 1 : -1;
    }
    if (in.rep & (KEY_LEFT | KEY_RIGHT)) d = in.rep & KEY_RIGHT ? 1 : -1;
    btnKey = KEY_A;
    float o = confirmButton(!calm, 40, 122, 238, 42, 18, pulse(SUN, SUN_HI), SUN_E);
    btnKey = 0;
    keyText(F20, 159 + o, 129 + o, calm ? SOFT : HOT, T(TX_APUNTAR), "A", false);
    textWrap(F13, 159, 174, C, SOFT, T(TX_PR_LUEGO), 290, 15);
    u32 key = in.down | footer((Hint[]){{"< >", T(TX_BK_CAMBIAR), 0}, {"B", T(TX_PR_NO), KEY_B}}, 2);
    if (d) { cue(SFX_PICK, d > 0 ? 1.06f : 0.94f); return (Act){BK_REPS, 0, d}; }
    if (calm) return (Act){0};
    if (key & KEY_B) { cue(SFX_BACK, 1); return (Act){BK_ATRAS, 0, 0}; }
    if ((key & KEY_A) || tap(36, 120, 246, 50)) { cue(SFX_OK, 1); return (Act){BK_BIEN, 0, 0}; }
    return (Act){0};
}

// ---------- FORMAT: de que manera ----------
static const int LIST[] = {FT_EMOM, FT_CIRC, FT_LADDER, FT_SETS, FT_HOLD};
enum { NLIST = sizeof LIST / sizeof *LIST };
static int fSel, fSaid, fMins[NEXAMPLE];
static bool fDay; // elegir con que se empieza un dia nuevo, con la misma pantalla
static void peek(int i, Routine *r) { Routine was = ruWork; int at = ruAt; bool dirty = ruDirty; exampleDay(i); *r = ruWork; ruWork = was; ruAt = at; ruDirty = dirty; }
void pFormatEnter(bool day) { load(); fSaid = -1; if (fSel >= NLIST || day || fDay) fSel = 0; fDay = day; for (int i = 0; day && i < NEXAMPLE; i++) { static Routine r; peek(i, &r); fMins[i] = dayMins(&r); } }
static const int DAYTILE[1 + NEXAMPLE] = {FT_SETS, FT_EMOM, FT_LADDER, FT_CIRC};
static void dayTop(void) {
    static Routine r;
    if (fSaid != fSel) {
        fSaid = fSel;
        if (fSel) peek(fSel - 1, &r);
        speak(SAY_QUOTE, "%s", T(fSel ? TX_EJ_AVISO : TX_EJ_VACIO_F));
    }
    headBar(NULL, T(TX_EJ_TITULO), NULL, 0);
    card(12, 32, 246, 108, 10, 4, BOARD, CARD_E);
    if (!fSel) { text(F20, 24, 34, L, INK, T(TX_EJ_VACIO)); textWrap(F16, 24, 64, L, INK, T(TX_BK_VACIO), 224, 18); }
    else for (int i = 0, k = 0; i < r.n; i += blockLen(&r, i), k++) {
        char t[64];
        int n = blockLen(&r, i);
        float y = 38 + k * 25;
        rowText(&r, i, t, sizeof t);
        if (k) rect(24, y - 5, 222, 1, CARD_E);
        textFit(F13, 248, y, R, HOT, t, 118);
        textMore(F13, 22, y, INK, exName(&r.ex[i]), n - 1, 222 - fminf(118, textW(F13, t)));
    }
    mascot(264, 62);
    bubble();
}
void pFormatTop(void) {
    static const Text LONG[NFT] = {TX_BK_FMT_EMOM_L, TX_BK_FMT_CIRC_L, TX_BK_FMT_LADDER_L, TX_BK_FMT_SETS_L, TX_BK_FMT_HOLD_L}, SAYS[NFT] = {TX_BK_FMT_EMOM_F, TX_BK_FMT_CIRC_F, TX_BK_FMT_LADDER_F, TX_BK_FMT_SETS_F, TX_BK_FMT_HOLD_F};
    if (fDay) { dayTop(); return; }
    int f = LIST[fSel];
    if (fSaid != f) { fSaid = f; speak(SAY_QUOTE, "%s", T(SAYS[f])); }
    headBar(NULL, T(TX_BK_ANADIR_BLOQUE), NULL, 0);
    card(12, 32, 246, 108, 10, 4, BOARD, CARD_E);
    textFit(textW(F28, T(FNAME[f])) <= 222 ? F28 : F20, 24, 34, L, INK, T(FNAME[f]), 222);
    textWrap(F16, 24, 68, L, INK, T(LONG[f]), 224, 17);
    mascot(264, 62);
    bubble();
}
Act pFormatBottom(void) {
    static const Text SHORT[NFT] = {TX_BK_FMT_EMOM_C, TX_BK_FMT_CIRC_C, TX_BK_FMT_LADDER_C, TX_BK_FMT_SETS_C, TX_BK_FMT_HOLD_C};
    int go = -1;
    const int n = fDay ? 1 + NEXAMPLE : NLIST;
    for (int i = 0; i < n; i++) {
        float y = 7 + i * 41;
        int f = fDay ? DAYTILE[i] : LIST[i];
        const char *name = T(fDay ? i ? exampleName[i - 1] : TX_EJ_VACIO : FNAME[f]), *about = T(fDay ? i ? exampleAbout[i - 1] : TX_EJ_VACIO_L : SHORT[f]);
        char line[64];
        if (fDay && i) { snprintf(line, sizeof line, about, fMins[i - 1]); about = line; }
        if (i == fSel) { focus(5, y - 3, 304, 41, 11); btnKey = KEY_A; }
        float d = button(8, y, 298, 35, 9, i == fSel ? WHITE : CARD, CARD_E);
        btnKey = 0;
        tile(f, 14 + d, y + 4 + d);
        textFit(F16, 52 + d, y + d, L, INK, name, 250); textFit(F13, 52 + d, y + 17 + d, L, SOFT, about, 250);
        if (tap(8, y - 2, 298, 40)) { if (i == fSel) go = i; else { fSel = i; cue(SFX_MOVE, 1); } }
    }
    u32 k = in.down | footer((Hint[]){{"A", T(TX_BK_ELEGIR), KEY_A}, {"B", T(TX_ATRAS), KEY_B}}, 2);
    if (k & KEY_B) { cue(SFX_BACK, 1); return (Act){FR_ATRAS, 0, 0}; }
    if ((k & KEY_A) || go >= 0) { cue(SFX_OK, 1); return (Act){FR_ELEGIR, fDay ? fSel : LIST[fSel], 0}; }
    if (in.rep & (KEY_UP | KEY_DOWN)) { fSel = (fSel + (in.rep & KEY_DOWN ? 1 : n - 1)) % n; cue(SFX_MOVE, 1); }
    return (Act){0};
}

// ---------- NUMS: los numeros ----------
static List nl;
static int nWho; // de que ejercicio es la fila elegida
void pNumsEnter(void) { load(); memset(&nl, 0, sizeof nl); nWho = nu.n - 1; NumRow r[2 + 2 * MAX_GROUP]; int n = nuRows(r); for (int i = 0; i < n; i++) if (nu.n > 1 && r[i].what == NR_REPS && r[i].i == nWho) listGo(&nl, i); artPlay(NULL, 0, 0, NULL, 0); }
void pNumsTop(void) {
    char b[64], w[24];
    if (nWho >= nu.n) nWho = 0;
    const Exercise *e = &nu.ex[nWho], *p = &nu.ex[0];
    snprintf(b, sizeof b, nu.at < 0 ? T(TX_BK_NUEVO) : "%s", T(FNAME[blkTile(p)]));
    headBar(NULL, b, NULL, 0);
    card(10, 34, 232, 116, 9, 3, BOARD, CARD_E);
    const char *art = artOf(e);
    ArtLoad l = {.up = e->nPlan ? e->planW[0] : 0, .down = e->nPlan ? e->planW[0] : 0};
    if (art[0]) artPlay(art, 16, 46, &l, 2); else coachIn(126, 40, 104);
    card(252, 34, 136, 116, 9, 3, CARD, CARD_E);
    const SetRec *best = bestSet(exKey(e), -1);
    if (best) {
        int top = e->timed ? best->secs : best->reps;
        text(F16, 320, 38, C, SOFT, T(TX_BK_MEJOR));
        if (best->w) { textFit(F20, 320, 60, C, INK, fmtMark(best, b, sizeof b), 126); } else { snprintf(b, sizeof b, e->timed ? "%d s" : T(TX_REPS), top); text(F28, 320, 56, C, INK, b); }
        if (top > 1) { text(F16, 320, 96, C, SOFT, T(TX_BK_MITAD)); textf(F20, 320, 114, C, HOT, "%d", top / 2); }
    } else textWrap(F16, 320, 80, C, SOFT, T(TX_BK_SIN_MARCA), 124, 18);
    card(10, 160, 378, 48, 9, 3, CARD, CARD_E);
    kgText(e, e->nPlan ? e->planW[0] : 0, w, sizeof w);
    text(F20, 374, 160, R, HOT, w);
    textFit(F20, 24, 160, L, INK, exName(e), 340 - textW(F20, w));
    if (p->fmt == FM_LADDER) {
        int most = rungsMost(p), sum = 0;
        for (int s = 0; s < p->nPlan; s++) sum += p->planR[s];
        if (nl.sel == 1 && best && most < 5 && p->every >= most) text(F16, 24, 183, L, SOFT, T(TX_BK_TOPE_MITAD));
        else textf(F16, 24, 183, L, HOT, T(TX_BK_REPS_ESCALERA), sum, p->sets);
        return;
    }
    int reps = 0, mins = p->every * p->sets * nu.n;
    bool all = true;
    for (int i = 0; i < nu.n; i++) { all &= !nu.ex[i].timed; for (int s = 0; s < nu.ex[i].sets; s++) reps += s < nu.ex[i].nPlan ? nu.ex[i].planR[s] : nu.ex[i].repMax; }
    if (p->fmt == FM_CIRC && all) textf(F16, 24, 183, L, HOT, T(TX_BK_REPS_VUELTA), reps);
    else if (p->fmt == FM_CIRC) textf(F16, 24, 183, L, HOT, T(TX_BK_TOTAL_MIN), p->every);
    else if (all) textf(F16, 24, 183, L, HOT, T(TX_BK_TOTAL_REPS), reps, mins); else textf(F16, 24, 183, L, HOT, T(TX_BK_TOTAL_MIN), mins);
}
bool nuToday;
Act pNumsBottom(void) {
    Act a = {0};
    NumRow r[2 + 2 * MAX_GROUP];
    char b[24], l[64];
    int n = nuRows(r), was = nl.sel;
    const float Y0 = 4, Y1 = 152, H = 36;
    { // la cruceta mueve la fila; el toque no abre nada
        listStep(&nl, n, 0, H, Y0, Y1);
        if (nl.sel != was) cue(SFX_MOVE, 1);
    }
    for (int i = 0; i < n; i++) {
        float y = Y0 + i * H - nl.y + 4;
        if (y < Y0 - H || y > Y1) continue;
        const Exercise *e = &nu.ex[r[i].i];
        if (r[i].what == NR_EVERY) { snprintf(b, sizeof b, "%d min", e->every); snprintf(l, sizeof l, "%s", T(TX_BK_CADA)); }
        else if (r[i].what == NR_TOTAL) { snprintf(b, sizeof b, "%d min", e->fmt == FM_CIRC ? e->every : e->every * e->sets * nu.n); snprintf(l, sizeof l, "%s", T(TX_BK_DURANTE)); }
        else if (r[i].what == NR_LADDERS) { snprintf(b, sizeof b, "%d", e->sets / e->every); snprintf(l, sizeof l, "%s", T(TX_BK_ESCALERAS)); }
        else if (r[i].what == NR_RUNGS) { snprintf(b, sizeof b, "%d", e->every); snprintf(l, sizeof l, "%s", T(TX_BK_PELDANOS)); }
        else if (r[i].what == NR_REPS) { int v = e->nPlan ? e->planR[0] : e->repMax; if (e->timed) fmtSecs(v, b); else snprintf(b, sizeof b, "%d", v); snprintf(l, sizeof l, "%s", nu.n > 1 ? exName(e) : T(e->timed ? TX_BK_SEGS : TX_BK_REPS)); }
        else { char w[16]; snprintf(b, sizeof b, "%s kg", fmtW(e->nPlan ? e->planW[0] : 0, w)); snprintf(l, sizeof l, "%s", T(e->eq == EQ_ASSIST ? TX_BK_GOMA : TX_BK_KILOS)); }
        bool live = y > Y0 - 10 && y < Y1 - 18;
        Input keep = in;
        if (!live) in.tap = in.touching = false;
        int d = stepRow(y, l, b, i == nl.sel, r[i].what == NR_KG);
        if (!live) in = keep;
        if (d == 2 && !a.what) { a = (Act){NU_TECLADO, i, 0}; nl.sel = i; cue(SFX_OK, 1); }
        else if (d && !a.what) { a = (Act){NU_CAMBIA, i, d}; nl.sel = i; cue(r[i].what == NR_KG ? SFX_WEIGHT : SFX_PICK, d > 0 ? 1.06f : 0.94f); }
    }
    nWho = r[nl.sel].what >= NR_REPS ? r[nl.sel].i : nWho < nu.n ? nWho : 0;
    listBar(&nl, n, H, Y0, Y1);
    stripe(Y1 + 4, 213);
    bigButton(40, 164, 238, 38, LEAF, LEAF_E, WHITE, T(nu.at >= 0 ? TX_LISTO : nuToday ? TX_EE_ANADIR_HOY : TX_BK_ANADIR_BLOQUE), "A", true, KEY_A);
    bool ok = tap(36, 160, 246, 46) || (in.down & KEY_A);
    Hint hs[4];
    int nh = 0;
    bool more = nu.n < MAX_GROUP && nu.ex[0].fmt != FM_LADDER;
    if (more) hs[nh++] = (Hint){"X", T(TX_BK_OTRO), KEY_X};
    if (nu.n > 1) hs[nh++] = (Hint){"Y", T(TX_QUITAR), KEY_Y};
    hs[nh++] = (Hint){"B", T(TX_ATRAS), KEY_B};
    bool kilos = r[nl.sel].what == NR_KG;
    if (kilos) hs[nh++] = (Hint){"START", T(TX_PE_TITULO), KEY_START};
    u32 k = in.down | footer(hs, nh);
    if (a.what) return a;
    if (kilos && (k & KEY_START)) { cue(SFX_OK, 1); return (Act){NU_TECLADO, nl.sel, 0}; }
    if (ok) { cue(SFX_OK, 1); return (Act){NU_LISTO, 0, 0}; }
    if (k & KEY_B) { cue(SFX_BACK, 1); return (Act){NU_ATRAS, 0, 0}; }
    if ((k & KEY_X) && more) { cue(SFX_OK, 1); return (Act){NU_OTRO, 0, 0}; }
    if ((k & KEY_Y) && nu.n > 1) { cue(SFX_ERASE, 1); return (Act){NU_QUITAR, nWho, 0}; }
    return a;
}
