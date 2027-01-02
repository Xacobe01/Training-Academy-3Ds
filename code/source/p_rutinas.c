// Tus rutinas, una rutina, un ejercicio de ella y el catalogo. Solo dibujan y dicen que se ha pedido. Ver rutinas.h.
#include "bloques.h"
#include "ui.h"
#define NUM RGB(28, 84, 140)
static const char *LG(const char *const s[NLANG]) { return s[lang]; }
static const Text MAT[NEQ] = {[EQ_BAR] = TX_MAT_BARRA, [EQ_MACHINE] = TX_MAT_MAQUINA, [EQ_DUMBBELL] = TX_MAT_MANCUERNAS, [EQ_PRIME] = TX_MAT_MAQUINA, [EQ_BODY] = TX_MAT_CORPORAL, [EQ_ASSIST] = TX_MAT_GOMA, [EQ_SINGLE] = TX_MAT_MANCUERNA, [EQ_KETTLE] = TX_MAT_KETTLEBELL, [EQ_PLATE] = TX_MAT_DISCO};

// ---------- Piezas ----------
// Aviso o pregunta a toda la pantalla. yes NULL: solo «Vale». 1 si, -1 no, 0 aun nada.
static int askSide;
static const char *askNo; // el de la izquierda, si no es «Cancelar»: entonces devuelve 2
static int question(const char *msg, const char *yes) {
    int n = textLines(F16, msg, 258), r = 0;
    float h = 84 + 18 * n, y = (210 - h) / 2;
    card(16, y, 286, h, 12, 4, WHITE, HOT);
    textWrap(F16, 159, y + 14, C, INK, msg, 258, 18);
    if (yes && (in.down & (KEY_LEFT | KEY_RIGHT))) { int to = in.down & KEY_RIGHT ? 1 : 0; cue(to == askSide ? SFX_EDGE : SFX_MOVE, 1); askSide = to; }
    for (int i = 0; i < (yes ? 2 : 1); i++) { // a la izquierda, no hacer nada: es la elegida al salir
        float x = yes ? 26 + i * 137 : 94;
        bool on = !yes || askSide == i;
        u32 f = i ? HOT : LEAF, e = i ? RGB(132, 30, 6) : LEAF_E;
        if (on) { focus(x - 4, y + h - 58, 137, 46, 17); btnKey = KEY_A; }
        float d = button(x, y + h - 54, 129, 38, 14, on ? f : CARD, on ? e : CARD_E);
        textFit(F16, x + d + 64, y + h - 45 + d, C, on ? WHITE : INK, !yes ? T(TX_RU_VALE) : i ? yes : askNo ? askNo : T(TX_CANCELAR), 118);
        if (tap(x, y + h - 54, 129, 40) || (on && (in.down & KEY_A))) { r = i ? 1 : askNo ? 2 : -1; cue(r > 0 ? SFX_OK : SFX_BACK, 1); }
    }
    if (((in.down | footer((Hint[]){{"B", T(TX_ATRAS), KEY_B}}, 1)) & KEY_B) && !r) { r = -1; cue(SFX_BACK, 1); }
    return r;
}
static void sign(float cx, float cy, bool plus, u32 c) { rect(cx - 6, cy - 1.5f, 12, 3, c); if (plus) rect(cx - 1.5f, cy - 6, 3, 12, c); }
// Fila con «menos», valor y «mas». Devuelve -1 o 1.
static int stepper(float y, const char *label, const char *val, bool sel) {
    int r = 0;
    if (sel) focus(6, y - 3, 306, 36, 11);
    card(9, y, 300, 30, 9, 2, WHITE, CARD_E);
    textFit(F16, 20, y + 6, L, INK, label, 136);
    for (int i = 0; i < 2; i++) {
        float x = i ? 262 : 164, d = button(x, y + 3, 40, 22, 7, SKY, NUM);
        sign(x + d + 20, y + d + 14, i, WHITE);
        if (tapRep(x - 4, y - 1, 48, 32)) r = i ? 1 : -1;
    }
    text(F20, 233, y + 3, C, HOT, val);
    if (sel && (in.rep & (KEY_LEFT | KEY_RIGHT))) r = in.rep & KEY_RIGHT ? 1 : -1;
    return r;
}
static void arrow(float cx, float cy, int dir, u32 c) { tri(cx - 7, cy + 4 * dir * -1, cx + 7, cy + 4 * dir * -1, cx, cy + 5 * dir, c); }
// La fila elegida, al moverla: dos flechas para el lapiz.
static int carryArrows(float y) {
    int r = 0;
    for (int i = 0; i < 2; i++) {
        float x = 232 + i * 38, d = button(x, y, 34, 26, 8, SKY, NUM);
        arrow(x + d + 17, y + d + 13, i ? 1 : -1, WHITE);
        if (tapRep(x - 2, y - 5, 38, 36)) r = i ? 1 : -1;
    }
    if (in.rep & KEY_UP) r = -1;
    if (in.rep & KEY_DOWN) r = 1;
    in.rep &= ~(u32)(KEY_UP | KEY_DOWN); in.down &= ~(u32)(KEY_UP | KEY_DOWN);
    return r;
}

// Mientras se lleva una fila, la lista la sigue sin hacer caso a botones ni lapiz: eso es de las flechas.
static void carryView(List *l, int n, float rowH, float y0) {
    u32 rep = in.rep, down = in.down; bool t = in.tap;
    in.rep = in.down = 0; in.tap = false; l->follow = true;
    listStep(l, n, -1, rowH, y0, 213);
    in.rep = rep; in.down = down; in.tap = t;
}
// ---------- ROUTS ----------
// Al mover una fila, las dos se cruzan deslizandose: cuanto le falta a la fila k por llegar, en filas.
typedef struct { int t, dir, to; } Swap;
enum { SWAP = 11 };
static float swapOff(const Swap *s, int k) {
    int f = tick - s->t;
    if (!s->dir || f >= SWAP || (k != s->to && k != s->to - s->dir)) return 0;
    moving = true;
    float left = powf(0.68f, f + 1); // el mismo paso que lleva focus()
    return k == s->to ? -s->dir * left : s->dir * left;
}
static struct { List l; int last, ask; bool carry; Swap sw; } ru; // ask: 1 borrar, 2 en marcha, 3 la unica, 4 lleno, 5 que clase de dia
void pRoutsEnter(int sel) { memset(&ru, 0, sizeof ru); listGo(&ru.l, sel); ru.last = sel; }
void pRoutsTop(const RoutsView *v) {
    char b[48];
    headBar(NULL, T(TX_MIS_RUTINAS), NULL, HB_WHO);
    card(12, 34, 246, 106, 9, 4, BOARD, CARD_E);
    int i = ru.l.sel;
    if (i < 0 || i >= v->n) {
        text(F16, 26, 42, L, HOT, T(TX_RU_LO_QUE_TIENES));
        textf(F28, 26, 62, L, INK, TN(TX_N_RUTINAS, v->n), v->n);
        snprintf(b, sizeof b, T(TX_RU_DE), v->n, MAX_ROUTINES);
        for (int k = 0; k < MAX_ROUTINES; k++) disc(32 + k * 18, 118, 6, k < v->n ? plateC(k) : TRACK);
    } else {
        const Routine *r = &v->r[i];
        textFit(textW(F20, r->name) > 218 ? F16 : F20, 26, 38, L, INK, r->name, 218);
        int n = r->cali ? blkCount(r) : r->n, show = n > 4 ? 3 : n;
        if (r->cali) { char q[32]; snprintf(q, sizeof q, TN(TX_BK_BLOQUES, n), n); textf(F13, 26, 61, L, HOT, T(TX_BK_BLOQUES_MIN), q, dayMins(r)); }
        else textf(F13, 26, 61, L, HOT, TN(TX_EJERCICIOS_SERIES, n), n, plannedSets(r));
        for (int k = 0; k < show; k++) { int at = r->cali ? blkAt(r, k) : k; textf(F13, 38, 78 + k * 14, R, HOT, "%d", k + 1); textMore(F13, 44, 78 + k * 14, INK, exName(&r->ex[at]), r->cali ? blockLen(r, at) - 1 : 0, 202); }
        if (show < n) textf(F13, 44, 78 + show * 14, L, SOFT, "+%d", n - show);
    }
    bubble();
    mascot(262, 72);
}
Act pRoutsBottom(const RoutsView *v) {
    Act a = {0};
    char b[160];
    if (ru.last != v->sel) { if (ru.carry) ru.sw = (Swap){tick, v->sel > ru.last ? 1 : -1, v->sel}; ru.last = v->sel; listGo(&ru.l, v->sel); }
    if (ru.l.sel >= v->n) ru.l.sel = v->n - 1;
    int i = ru.l.sel;
    if (ru.ask) {
        const Text t[] = {0, TX_RU_BORRAR_PREGUNTA, TX_RU_EN_MARCHA, TX_RU_COACH_UNA, TX_RU_COACH_LLENO, TX_BK_QUE_DIA};
        if (ru.ask == 1) snprintf(b, sizeof b, T(t[1]), v->r[i < 0 ? 0 : i].name); else snprintf(b, sizeof b, "%s", T(t[ru.ask]));
        askNo = ru.ask == 5 ? T(TX_BK_NORMAL) : NULL;
        int r = question(b, ru.ask == 1 ? T(TX_BORRAR) : ru.ask == 5 ? T(TX_BK_CALISTENIA) : NULL);
        askNo = NULL;
        if (ru.ask == 5) { if (r > 0) a = (Act){RU_NUEVA, 0, r == 1}; }
        else if (r == 1 && i >= 0) a = (Act){RU_BORRAR, i, 0};
        if (r) ru.ask = 0;
        return a;
    }
    const float Y0 = 47, H = 42;
    int step = 0, touched = -1;
    if (i < 0) ru.carry = false;
    if (ru.carry) carryView(&ru.l, v->n, H, Y0);
    float yc = Y0 + i * H - ru.l.y;
    if (!ru.carry) { touched = listStep(&ru.l, v->n, -1, H, Y0, 213); i = ru.l.sel; }
    for (int q = 0; q < v->n; q++) { // la elegida, la ultima: al moverla pasa por encima
        int k = i < 0 ? q : q == v->n - 1 ? i : q < i ? q : q + 1;
        float off = swapOff(&ru.sw, k), y = Y0 + (k + off) * H - ru.l.y + 4;
        u32 col = plateC(k), edge = plateE(k);
        if (off) { int from = k == ru.sw.to ? k - ru.sw.dir : k + ru.sw.dir; col = mix(col, plateC(from), fabsf(off)); edge = mix(edge, plateE(from), fabsf(off)); }
        if (y < Y0 - H || y > 213) continue;
        if (k == i) { focus(5, y - off * H - 4, 303, 42, 9); if (!ru.carry) btnKey = KEY_A; }
        rrect(10, y + 3, 296, 34, 6, SHADOW); outline(8, y, 296, 34, 6, 2, edge, col);
        disc(22, y + 17, 5, edge); disc(22, y + 17, 2.5f, CARD);
        bool mine = ru.carry && k == i;
        textFit(textW(F20, v->r[k].name) > (mine ? 186 : 190) ? F16 : F20, 34, y + (textW(F20, v->r[k].name) > 190 ? 8 : 5), L, WHITE, v->r[k].name, 190);
        if (k == v->live) textFit(F13, 296, y + 9, R, SUN, T(TX_EN_MARCHA), 66);
        else if (!mine && v->r[k].cali) { int n = blkCount(&v->r[k]); textf(F13, 296, y + 9, R, CARD, TN(TX_BK_BLOQUES, n), n); }
        else if (!mine) textf(F13, 296, y + 9, R, CARD, TN(TX_N_EJERCICIOS, v->r[k].n), v->r[k].n);
    }
    btnKey = 0;
    if (ru.carry && yc > Y0 - 10) step = carryArrows(yc + 8 + swapOff(&ru.sw, i) * H);
    else if (ru.carry) ru.carry = false;
    listBar(&ru.l, v->n, H, Y0, 213);
    stripe(0, Y0);
    bool full = v->n >= MAX_ROUTINES;
    if (ru.carry) { card(9, 6, 300, 34, 9, 2, CARD, CARD_E); textFit(F16, 159, 14, C, HOT, T(TX_RU_MOVIENDO), 280); }
    else {
        if (i < 0) { focus(26, 3, 266, 40, 17); btnKey = KEY_A; }
        float d = button(30, 6, 258, 33, 14, full ? TRACK : LEAF, full ? CARD_E : LEAF_E);
        text(F20, 159 + d, 11 + d, C, full ? SOFT : WHITE, T(TX_RU_NUEVA));
        if (tap(26, 2, 266, 42) || (i < 0 && (in.down & KEY_A))) { if (full) { ru.ask = 4; cue(SFX_EDGE, 1); } else { ru.ask = 5; askSide = v->cali; cue(SFX_OK, 1); } }
    }
    u32 k;
    if (ru.carry) k = footer((Hint[]){{"A", T(TX_LISTO), KEY_A}}, 1);
    else if (i < 0) k = footer((Hint[]){{"B", T(TX_ATRAS), KEY_B}}, 1);
    else k = footer((Hint[]){{"A", T(TX_RU_ABRIR), KEY_A}, {"Y", T(TX_RU_MOVER), KEY_Y}, {"R", T(TX_RU_COPIAR), KEY_R}, {"X", T(TX_BORRAR), KEY_X}, {"B", T(TX_ATRAS), KEY_B}}, 5);
    k |= in.down;
    if (a.what || ru.ask) return a;
    if (ru.carry) {
        if (step) { if (i + step >= 0 && i + step < v->n) { a = (Act){RU_MOVER, i, step}; cue(SFX_PICK, 1); } else cue(SFX_EDGE, 1); }
        else if (k & (KEY_A | KEY_B | KEY_Y)) { ru.carry = false; cue(SFX_OK, 1); }
        return a;
    }
    if (touched >= 0) { if (touched == i) k |= KEY_A; else { ru.l.sel = touched; cue(SFX_MOVE, 1); return a; } }
    if (k & KEY_B) { a.what = RU_ATRAS; cue(SFX_BACK, 1); return a; }
    if (i < 0) return a;
    if ((k & (KEY_A | KEY_X)) && i == v->live) { ru.ask = 2; cue(SFX_EDGE, 1); }
    else if (k & KEY_A) { a = (Act){RU_ABRIR, i, 0}; cue(SFX_OK, 1); }
    else if (k & KEY_X) { ru.ask = v->n > 1 ? 1 : 3; askSide = 0; cue(SFX_PICK, 0.8f); }
    else if (k & KEY_R) { if (full) { ru.ask = 4; cue(SFX_EDGE, 1); } else { a = (Act){RU_COPIAR, i, 0}; cue(SFX_OK, 1); } }
    else if (k & KEY_Y) { if (v->n > 1) { ru.carry = true; listGo(&ru.l, i); cue(SFX_PICK, 1); } else cue(SFX_EDGE, 1); }
    return a;
}

// ---------- EDIT ----------
static struct { List l; int last, ask, top; bool carry; Swap sw; } ed; // sel -1: los dos botones de arriba; top: cual. ask: 1 quitar, 2 lleno
void pEditEnter(int sel) { memset(&ed, 0, sizeof ed); listGo(&ed.l, sel); ed.last = sel; ed.top = 1; }
void pEditTop(const EditView *v) {
    char t[16];
    headBar(NULL, v->r->name, NULL, 0);
    card(12, 34, 374, 190, 9, 4, BOARD, CARD_E);
    if (!v->r->n) { textWrap(F20, 199, 100, C, INK, T(v->r->cali ? TX_BK_DIA_VACIO : TX_RU_VACIA), 320, 24); return; }
    text(F16, 26, 41, L, HOT, T(TX_ED_ASI_VA));
    snprintf(t, sizeof t, "%d min", v->mins);
    if (v->r->cali) {
        const Text l[] = {TX_BK_BLOQUES, TX_BK_REPETICIONES, TX_ED_TIEMPO};
        for (int i = 0; i < 3; i++) { textFit(F13, 26, 66 + i * 50, L, SOFT, T(i != 1 ? l[i] : !v->reps ? TX_ED_EJERCICIOS : v->circ ? TX_BK_REPS_SIN : l[i]), 200); if (i == 2) text(F28, 26, 178, L, INK, t); else textf(F28, 26, 78 + i * 50, L, INK, "%d", !i ? v->blocks : v->reps ? v->reps : v->r->n); }
    } else {
        text(F13, 26, 66, L, SOFT, T(TX_ED_SERIES_TOTAL)); textf(F28, 26, 78, L, INK, "%d", v->sets);
        text(F13, 26, 113, L, SOFT, T(TX_ED_TIEMPO)); text(F28, 26, 125, L, INK, t);
    }
    unsigned mask = 0;
    int max = 1;
    for (int i = 0; i < v->r->n; i++) { const Card *c = cardOf(&v->r->ex[i]); if (c) mask |= 1u << c->muscle; }
    for (int i = 0; i < v->nm; i++) if (v->count[i] > max) max = v->count[i];
    for (int i = 0; !v->r->cali && i < v->nm && i < 4; i++) { // una casilla por ejercicio
        float y = 162 + i % 2 * 28, x = 26 + i / 2 * 116;
        textFit(F13, x, y, L, INK, LG(muscleName[v->muscles[i]]), 104);
        int n = v->count[i] > 8 ? 8 : v->count[i];
        for (int k = 0; k < n; k++) rrect(x + k * 12, y + 17, 10, 6, 2, HOT);
    }
    artBody(252, 72, 1.3f, mask, false); artBody(318, 72, 1.3f, mask, true);
}
// Lo que pide el ejercicio: «4 × 8-10 · 40 kg».
static void goal(const Exercise *e, char *b, size_t n) {
    enum { MAX_PLAN = 1 << 20 };
    char lo[16], hi[16], w[16], w2[16];
    if (e->timed) { fmtSecs(e->repMin, lo); fmtSecs(e->repMax, hi); } else { snprintf(lo, sizeof lo, "%d", e->repMin); snprintf(hi, sizeof hi, "%d", e->repMax); }
    int k = snprintf(b, n, e->repMin == e->repMax ? "%d × %s" : "%d × %s-%s", e->sets, lo, hi);
    int a = MAX_PLAN, z = 0;
    for (int i = 0; i < e->nPlan; i++) { if (e->planW[i] < a) a = e->planW[i]; if (e->planW[i] > z) z = e->planW[i]; }
    if (z && e->eq == EQ_ASSIST) k += snprintf(b + k, n - k, a == z ? T(TX_IT_GOMA) : T(TX_IT_GOMA_DE), fmtW(a, w), fmtW(z, w2));
    else if (z) k += snprintf(b + k, n - k, a == z ? " · %s%s kg" : " · %s%s-%s kg", e->eq == EQ_BODY ? "+" : "", fmtW(a, w), fmtW(z, w2));
    if (e->sides) snprintf(b + k, n - k, " · %s", T(TX_IT_POR_LADO));
}
static void pencil(float x, float y, u32 c) { line(x, y + 9, x + 8, y + 1, 4, c); tri(x - 3, y + 12, x - 1.6f, y + 7.4f, x + 1.6f, y + 10.6f, c); }
Act pEditBottom(const EditView *v) {
    Act a = {0};
    char b[160];
    const Routine *r = v->r;
    const int n = r->cali ? v->blocks : r->n;
#define ROW(k) (r->cali ? blkAt(r, k) : (k)) // el ejercicio de esa fila
    if (ed.last != v->sel) { if (ed.carry) ed.sw = (Swap){tick, v->sel > ed.last ? 1 : -1, v->sel}; ed.last = v->sel; listGo(&ed.l, v->sel); }
    if (ed.l.sel >= n) ed.l.sel = n - 1;
    int i = ed.l.sel, step = 0, touched = -1;
    if (ed.ask) {
        if (ed.ask == 1 && i >= 0 && ruBegun(ROW(i))) snprintf(b, sizeof b, T(TX_EE_QUITAR_RESTO), exName(&r->ex[ROW(i)]));
        else if (ed.ask == 1 && i >= 0 && blockLen(r, ROW(i)) > 1) snprintf(b, sizeof b, "%s", T(TX_BK_QUITAR_BLOQUE));
        else if (ed.ask == 1) snprintf(b, sizeof b, T(v->day ? TX_EE_QUITAR_HOY : TX_ED_QUITAR_PREGUNTA), exName(&r->ex[i < 0 ? 0 : ROW(i)])); else snprintf(b, sizeof b, "%s", T(TX_ED_LLENA));
        int q = question(b, ed.ask == 1 ? T(TX_QUITAR) : NULL);
        if (q == 1 && i >= 0) a = (Act){ED_QUITAR, i, 0};
        if (q) ed.ask = 0;
        return a;
    }
    const float Y0 = 44, H = 52;
    if (i < 0) ed.carry = false;
    if (ed.carry) carryView(&ed.l, n, H, Y0);
    if (!ed.carry) { touched = listStep(&ed.l, n, -1, H, Y0, 213); i = ed.l.sel; }
    float yc = Y0 + i * H - ed.l.y;
    for (int q = 0; q < n; q++) {
        int k = i < 0 ? q : q == n - 1 ? i : q < i ? q : q + 1;
        const Exercise *e = &r->ex[ROW(k)];
        float off = swapOff(&ed.sw, k), y = Y0 + (k + off) * H - ed.l.y + 4;
        if (y < Y0 - H || y > 213) continue;
        if (k == i) focus(5, y - off * H - 4, 303, 52, 11);
        rrect(10, y + 3, 296, 44, 8, SHADOW); outline(8, y, 296, 44, 8, 2, CARD_E, k == i ? WHITE : CARD);
        const char *art = artOf(e);
        static const char *const ANY[NEQ] = {[EQ_BAR] = "BA00", [EQ_MACHINE] = "MP00", [EQ_DUMBBELL] = "MA00", [EQ_PRIME] = "MD00", [EQ_BODY] = "CO00", [EQ_ASSIST] = "CA00", [EQ_SINGLE] = "MA00", [EQ_KETTLE] = "KD00", [EQ_PLATE] = "KD07"};
        if (r->cali) tile(blkTile(e), 20, y + 8);
        else artIcon(art[0] ? art : ANY[e->eq], 13, y); // escrito a mano: solo el aparato
        bool mine = ed.carry && k == i;
        const char *nm = exName(e);
        char two[2 * NAME_LEN + 8];
        int len = blockLen(r, ROW(k));
        if (len > 1) { if (len == 2) snprintf(two, sizeof two, "%s + %s", nm, exName(e + 1)); else snprintf(two, sizeof two, "%s +%d", nm, len - 1); nm = two; }
        textFit(textW(F16, nm) > (mine ? 160 : 236) ? F13 : F16, 64, y + 5, L, INK, nm, mine ? 162 : 236);
        if (e->fmt) { int z = snprintf(b, sizeof b, "%s · ", T(e->fmt == FM_EMOM ? TX_BK_FMT_EMOM : e->fmt == FM_CIRC ? TX_BK_FMT_CIRC : TX_BK_FMT_LADDER)); blkText(e, len, b + z, sizeof b - z); } else goal(e, b, sizeof b);
        int did = v->day < 0 ? 0 : setsDone(v->day, r, e);
        if (did || (v->day >= 0 && e->fmt && ruBegun(ROW(k)))) { // en el entreno de hoy, lo que se lleva
            char g[160];
            snprintf(g, sizeof g, "%s", b);
            int z = e->fmt ? snprintf(b, sizeof b, "%s", T(TX_EE_EMPEZADO)) : snprintf(b, sizeof b, T(TX_EE_HECHAS), did, e->sets);
            snprintf(b + z, sizeof b - z, "%s", g);
        }
        textFit(F13, 64, y + 24, L, did >= e->sets ? LEAF_E : HOT, b, mine ? 160 : 236);
    }
    if (ed.carry && yc > Y0 - 12) step = carryArrows(yc + 13 + swapOff(&ed.sw, i) * H); else ed.carry = false;
    listBar(&ed.l, n, H, Y0, 213);
    stripe(0, Y0);
    bool full = r->n >= MAX_EX;
    if (ed.carry) { card(9, 6, 300, 32, 9, 2, CARD, CARD_E); textFit(F16, 159, 13, C, HOT, T(TX_ED_MOVIENDO), 280); }
    else {
        if (i < 0 && (in.down & (KEY_LEFT | KEY_RIGHT))) { int to = in.down & KEY_RIGHT ? 1 : 0; cue(to == ed.top ? SFX_EDGE : SFX_MOVE, 1); ed.top = to; }
        if (i < 0) { if (ed.top) focus(195, 3, 117, 38, 15); else focus(5, 3, 188, 38, 11); }
        if (i < 0 && !ed.top) btnKey = KEY_A;
        float d = button(9, 7, 180, 29, 8, CARD, CARD_E);
        if (v->day >= 0) textFit(F16, 99 + d, 13 + d, C, INK, T(TX_EE_HOY), 164);
        else { pencil(22 + d, 14 + d, HOT); bool big = textW(F16, r->name) <= 144; textFit(big ? F16 : F13, 36 + d, (big ? 13 : 15) + d, L, INK, r->name, 144); }
        if (v->day < 0 && (tap(7, 3, 184, 38) || (i < 0 && !ed.top && (in.down & KEY_A)))) { a.what = ED_NOMBRE; cue(SFX_OK, 1); }
        if (i < 0 && ed.top) btnKey = KEY_A;
        d = button(199, 7, 109, 29, 13, full ? TRACK : LEAF, full ? CARD_E : LEAF_E);
        textFit(F16, 253 + d, 13 + d, C, full ? SOFT : WHITE, T(r->cali ? TX_BK_MAS_BLOQUE : TX_ED_EJERCICIO), 100);
        if (tap(195, 3, 117, 38) || (i < 0 && ed.top && (in.down & KEY_A))) { if (full) { ed.ask = 2; cue(SFX_EDGE, 1); } else { a.what = ED_MAS; cue(SFX_OK, 1); } }
    }
    u32 k;
    if (ed.carry) k = footer((Hint[]){{"A", T(TX_LISTO), KEY_A}}, 1);
    else if (i < 0) k = footer((Hint[]){{"B", T(TX_LISTO), KEY_B}}, 1);
    else k = footer((Hint[]){{"A", T(TX_RU_ABRIR), KEY_A}, {"Y", T(TX_RU_MOVER), KEY_Y}, {"X", T(TX_QUITAR), KEY_X}, {"B", T(TX_LISTO), KEY_B}}, 4);
    k |= in.down;
    if (a.what || ed.ask) return a;
    if (ed.carry) {
        if (step) { if (i + step >= 0 && i + step < n) { a = (Act){ED_MOVER, i, step}; cue(SFX_PICK, 1); } else cue(SFX_EDGE, 1); }
        else if (k & (KEY_A | KEY_B | KEY_Y)) { ed.carry = false; cue(SFX_OK, 1); }
        return a;
    }
    if (touched >= 0) { if (touched == i) k |= KEY_A; else { ed.l.sel = touched; cue(SFX_MOVE, 1); return a; } }
    if (k & KEY_B) { a.what = ED_ATRAS; cue(SFX_BACK, 1); return a; }
    if (i < 0) return a;
    if (k & KEY_A) { a = (Act){ED_ABRIR, i, 0}; cue(SFX_OK, 1); }
    else if ((k & KEY_X) && ruBegun(ROW(i)) && (r->ex[ROW(i)].fmt || lastDone(v->day, r->name, exKey(&r->ex[ROW(i)])) >= r->ex[ROW(i)].sets)) a = (Act){ED_HECHO, i, 0};
    else if (k & KEY_X) { ed.ask = 1; askSide = 0; cue(SFX_PICK, 0.8f); }
    else if (k & KEY_Y) { if (n > 1) { ed.carry = true; listGo(&ed.l, i); cue(SFX_PICK, 1); } else cue(SFX_EDGE, 1); }
    return a;
}
#undef ROW

// ---------- ITEM ----------
static int itAt;            // fila elegida. Todas igual: series, minimo, maximo, como, boton. Una a una: series, como, cada serie, boton
static List itL;
void pItemEnter(void) { itAt = 0; memset(&itL, 0, sizeof itL); artPlay(NULL, 0, 0, NULL, 0); }
void pItemTop(const ItemView *v) {
    const Exercise *e = v->e;
    char b[64];
    headBar(NULL, exName(e), NULL, 0);
    card(12, 34, 232, 104, 9, 4, BOARD, CARD_E);
    const char *art = artOf(e);
    if (art[0]) artPlay(art, 18, 40, NULL, 2); else coachIn(128, 37, 98);
    card(254, 34, 132, 104, 9, 4, CARD, CARD_E);
    if (v->card) {
        const Card *c = v->card;
        text(F13, 320, 39, C, SOFT, T(TX_CA_MUSCULO_PRINCIPAL)); textFit(F16, 320, 53, C, INK, LG(muscleName[c->muscle]), 122);
        text(F13, 320, 74, C, SOFT, T(TX_CA_MATERIAL)); textFit(F16, 320, 88, C, INK, T(MAT[c->eq]), 122);
        textFit(F13, 320, 113, C, HOT, LG(c->level), 122);
    }
    card(12, 148, 374, 76, 9, 4, CARD, CARD_E);
    goal(e, b, sizeof b);
    if (e->note[0]) { textFit(F20, 26, 153, L, HOT, b, 340); textWrap(F13, 26, 177, L, INK, e->note, 346, 15); }
    else if (e->nPlan > 0) { textFit(F20, 26, 153, L, HOT, b, 340); textWrap(F13, 26, 179, L, SOFT, T(TX_IT_AYUDA_KG), 346, 15); }
    else { textFit(F28, 199, 164, C, HOT, b, 340); }
}
static void downCopy(float x, float y, u32 c) { rect(x, y, 12, 2.5f, c); rect(x + 4.7f, y + 3, 2.6f, 5, c); tri(x + 1, y + 7, x + 11, y + 7, x + 6, y + 13, c); }
Act pItemBottom(const ItemView *v) {
    Act a = {0};
    const Exercise *e = v->e;
    char b[32];
    bool one = e->nPlan > 0;
    int n = one ? e->sets : 0, last = one ? 2 + n : 4, d;
    if (itAt > last) itAt = last;
    int was = itAt;
    const float Y0 = 65, Y1 = 170, H = 35;
    int row = one && itAt >= 2 && itAt < last ? itAt - 2 : -1;
    if (one) { // la lista se mueve con la fila elegida, pero la cruceta la lleva esta pantalla
        u32 rep = in.rep, down = in.down;
        in.rep &= ~(u32)(KEY_UP | KEY_DOWN); in.down &= ~(u32)(KEY_UP | KEY_DOWN);
        int t = listStep(&itL, n, 0, H, Y0, Y1);
        in.rep = rep; in.down = down;
        if (t >= 0) { float px = in.x; if (px < 50 || px > 306) { itAt = 2 + t; cue(SFX_MOVE, 1); } }
        for (int k = 0; k < n; k++) {
            float y = Y0 + k * H - itL.y + 4;
            if (y < Y0 - H || y > Y1) continue;
            bool me = k == row, live = y > Y0 - 8 && y < Y1 - 20 && itL.moved <= 6;
            if (me) focus(5, y - 4, 304, 35, 10);
            outline(8, y, 298, 27, 8, 1.5f, CARD_E, me ? WHITE : CARD);
            textf(F16, 24, y + 4, C, HOT, "%d", k + 1);
            for (int q = 0; q < 2; q++) {
                float x = q ? 168 : 38, mid = q ? 215 : 100, x2 = q ? 234 : 134;
                int go = 0;
                for (int z = 0; z < 2; z++) { float bx = z ? x2 : x; float o = button(bx, y + 3, 28, 19, 6, SKY, NUM); sign(bx + 14 + o, y + 12.5f + o, z, WHITE); if (live && (q ? tapRep(bx - 3, y, 34, 27) : tapHold(bx - 3, y, 34, 27))) go = z ? 1 : -1; }
                if (q) { if (e->timed) fmtSecs(e->planR[k], b); else snprintf(b, sizeof b, "× %d", e->planR[k]); }
                else snprintf(b, sizeof b, "%s%s kg", e->planW[k] && e->eq == EQ_ASSIST ? "-" : e->planW[k] && e->eq == EQ_BODY ? "+" : "", fmtW(e->planW[k], (char[16]){0}));
                textFit(F16, mid, y + 4, C, INK, b, q ? 40 : 68);
                if (!q && live && tap(66, y, 66, 27)) { a = (Act){IT_KG_TECLADO, k, 0}; itAt = 2 + k; cue(SFX_PICK, 1); }
                if (go) { a = (Act){q ? IT_REPS : IT_KG, k, go}; itAt = 2 + k; cue(q ? SFX_PICK : SFX_WEIGHT, 1); }
            }
            if (k < n - 1) {
                float o = button(272, y + 3, 28, 19, 6, CARD, CARD_E); downCopy(280 + o, y + 6 + o, SOFT);
                if (live && tap(269, y, 34, 27)) { a = (Act){IT_IGUALAR, k, 0}; itAt = 2 + k; cue(SFX_OK, 1); }
            }
        }
        listBar(&itL, n, H, Y0, Y1);
        stripe(0, Y0); stripe(Y1, 213);
    }
    snprintf(b, sizeof b, "%d", e->sets);
    if ((d = stepper(one ? 4 : 6, T(TX_SERIES_V2), b, itAt == 0))) { a = (Act){IT_SERIES, 0, d}; itAt = 0; }
    if (!one) {
        if (e->timed) fmtSecs(e->repMin, b); else snprintf(b, sizeof b, "%d", e->repMin);
        if ((d = stepper(46, T(e->timed ? TX_IT_SEG_DE : TX_IT_REPS_DE), b, itAt == 1))) { a = (Act){IT_MIN, 0, d}; itAt = 1; }
        if (e->timed) fmtSecs(e->repMax, b); else snprintf(b, sizeof b, "%d", e->repMax);
        if ((d = stepper(86, T(e->timed ? TX_IT_SEG_A : TX_IT_REPS_A), b, itAt == 2))) { a = (Act){IT_MAX, 0, d}; itAt = 2; }
    }
    if (a.what && cueT != tick) cue(SFX_PICK, a.v > 0 ? 1.06f : 0.94f);
    float yp = one ? 39 : 128;
    int pk = one ? 1 : 3;
    if (itAt == pk) focus(6, yp - 3, 306, 32, 10);
    if (pick(9, yp, 146, !one, T(TX_IT_TODAS_IGUAL)) || (itAt == pk && one && (in.down & KEY_LEFT))) { itAt = pk; if (one) { a.what = IT_UNA_A_UNA; cue(SFX_PICK, 1); } }
    if (pick(161, yp, 146, one, T(TX_IT_UNA_A_UNA)) || (itAt == pk && !one && (in.down & KEY_RIGHT))) { if (!one) { a.what = IT_UNA_A_UNA; itAt = 1; cue(SFX_PICK, 1); } else itAt = pk; }
    if (row < 0 && itAt != pk) btnKey = KEY_A; // con A se acepta desde cualquier fila que no use la A para otra cosa
    if (itAt == last) focus(26, 172, 266, 39, 17);
    float o = button(30, 175, 258, 32, 14, LEAF, LEAF_E);
    const char *ok = T(!v->fresh ? TX_LISTO : v->today ? TX_EE_ANADIR_HOY : TX_IT_ANADIR);
    if (row < 0 && itAt != pk) keyText(F20, 159 + o, 179 + o, WHITE, ok, "A", true); else textFit(F20, 159 + o, 179 + o, C, WHITE, ok, 246);
    bool done = tap(26, 172, 266, 40) || (row < 0 && itAt != pk && (in.down & KEY_A));
    u32 k;
    if (row >= 0) k = footer((Hint[]){{"L/R", T(e->timed ? TX_CA_SEGUNDOS : TX_CA_REPS), 0}, {"A", T(TX_KILOS), KEY_A}, {"Y", T(TX_IT_IGUALAR), KEY_Y}}, 3);
    else k = footer((Hint[]){{"X", T(TX_FI_FICHA), KEY_X}, {"Y", T(TX_IT_NOTA), KEY_Y}, {"B", T(v->fresh ? TX_CANCELAR : TX_ATRAS), KEY_B}}, 3);
    k |= in.down;
    if (a.what) return a;
    if (done) { a.what = IT_LISTO; cue(SFX_OK, 1); return a; }
    if (k & KEY_B) { a.what = IT_ATRAS; cue(SFX_BACK, 1); return a; }
    if (row >= 0) {
        if (in.rep & (KEY_LEFT | KEY_RIGHT)) { a = (Act){IT_KG, row, in.rep & KEY_RIGHT ? 1 : -1}; cue(SFX_WEIGHT, 1); return a; }
        if (in.rep & (KEY_L | KEY_R)) { a = (Act){IT_REPS, row, in.rep & KEY_R ? 1 : -1}; cue(SFX_PICK, 1); return a; }
        if (k & KEY_A) { a = (Act){IT_KG_TECLADO, row, 0}; cue(SFX_PICK, 1); return a; }
        if (k & KEY_Y) { if (row < n - 1) { a = (Act){IT_IGUALAR, row, 0}; cue(SFX_OK, 1); } else cue(SFX_EDGE, 1); return a; }
    } else {
        if ((k & KEY_X) && v->card) { a.what = IT_FICHA; cue(SFX_OK, 1); return a; }
        if (k & KEY_Y) { a.what = IT_NOTA; cue(SFX_OK, 1); return a; }
        if ((k & KEY_A) && itAt == pk) { a.what = IT_UNA_A_UNA; if (!one) itAt = 1; else itAt = 3; cue(SFX_PICK, 1); return a; }
    }
    if ((in.rep & KEY_DOWN) && itAt < last) itAt++;
    if ((in.rep & KEY_UP) && itAt > 0) itAt--;
    if (itAt != was) { if (one && itAt >= 2 && itAt < last) { if (in.touching) itL.sel = itAt - 2; else listGo(&itL, itAt - 2); } if (cueT != tick) cue(SFX_MOVE, 1); }
    else if (in.down & (KEY_UP | KEY_DOWN)) cue(SFX_EDGE, 1);
    return a;
}

// ---------- CATAL ----------
static List caL;
static const Text GROUP[NCG + 1] = {TX_CA_TODOS, TX_CA_LIBRE, TX_CA_MAQUINA, TX_CA_CORPORAL, TX_CA_CALISTENIA};
void pCatEnter(void) { memset(&caL, 0, sizeof caL); artPlay(NULL, 0, 0, NULL, 0); }
void pCatTop(const CatView *v) {
    char b[24];
    b[0] = 0;
    if (v->n) snprintf(b, sizeof b, T(TX_RU_DE), caL.sel + 1, v->n);
    headBar(NULL, T(TX_CATALOGO), b, 0);
    if (!v->n) { bubble(); mascot(262, 72); return; }
    const Card *c = &catalog[v->list[caL.sel < v->n ? caL.sel : 0]];
    card(12, 34, 232, 104, 9, 4, BOARD, CARD_E);
    artPlay(c->code, 18, 40, NULL, 2);
    card(254, 34, 132, 104, 9, 4, CARD, CARD_E);
    text(F13, 320, 37, C, SOFT, T(TX_CA_MUSCULO_PRINCIPAL)); textFit(F16, 320, 50, C, HOT, LG(muscleName[c->muscle]), 122);
    text(F13, 320, 69, C, SOFT, T(TX_CA_MATERIAL)); textFit(F16, 320, 82, C, INK, T(MAT[c->eq]), 122);
    text(F13, 320, 101, C, SOFT, T(TX_CA_SE_APUNTA));
    textFit(F16, 320, 114, C, INK, T(c->timed ? TX_CA_SEGUNDOS : c->eq == EQ_ASSIST ? TX_CA_GOMA_REPS : c->eq == EQ_BODY ? TX_CA_REPS : TX_CA_KILOS_REPS), 122);
    card(12, 148, 374, 76, 9, 4, CARD, CARD_E);
    textFit(textW(F20, LG(c->name)) > 346 ? F16 : F20, 26, 153, L, INK, LG(c->name), 346);
    textWrap(F16, 26, 177, L, SOFT, LG(c->about), 346, 18);
}
Act pCatBottom(const CatView *v) {
    Act a = {0};
    char b[64], q[32];
    const float Y0 = 57, H = 50;
    static int g0 = -2, m0 = -2; static char s0[NAME_LEN];
    if (g0 != v->group || m0 != v->muscle || strcmp(s0, v->search)) { g0 = v->group; m0 = v->muscle; snprintf(s0, sizeof s0, "%s", v->search); caL.y = caL.v = 0; caL.sel = 0; caL.follow = true; }
    int touched = listStep(&caL, v->n, 0, H, Y0, 213), i = caL.sel;
    for (int k = 0; k < v->n; k++) {
        float y = Y0 + k * H - caL.y + 4;
        if (y < Y0 - H || y > 213) continue;
        const Card *c = &catalog[v->list[k]];
        if (k == i) focus(5, y - 4, 303, 50, 11);
        rrect(10, y + 3, 296, 42, 8, SHADOW); outline(8, y, 296, 42, 8, 2, CARD_E, k == i ? WHITE : CARD);
        artIcon(c->code, 13, y - 1);
        const char *nm = LG(c->name);
        bool has = v->has && v->has[v->list[k]];
        textFit(textW(F16, nm) > 236 ? F13 : F16, 64, y + 4, L, INK, nm, 236);
        text(F13, 64, y + 23, L, SOFT, LG(muscleName[c->muscle]));
        if (has) { float w = textW(F13, T(TX_CA_YA_ESTA)) + 14; rrect(296 - w, y + 22, w, 15, 7.5f, LEAF); text(F13, 296 - w / 2, y + 21, C, WHITE, T(TX_CA_YA_ESTA)); }
    }
    listBar(&caL, v->n, H, Y0, 213);
    stripe(0, Y0);
    static const float GX[] = {5, 55, 113, 179, 243}, GW[] = {47, 55, 63, 61, 72};
    int to = v->group;
    for (int k = 0; k <= NCG; k++) if (pick(GX[k], 3, GW[k], v->group == k - 1, T(GROUP[k]))) { to = k - 1; if (to == v->group) cue(SFX_EDGE, 1); }
    if (in.rep & KEY_RIGHT) to = to < NCG - 1 ? to + 1 : -1;
    if (in.rep & KEY_LEFT) to = to < 0 ? NCG - 1 : to - 1;
    if (to != v->group) { a = (Act){CA_GRUPO, 0, to}; cue(SFX_MOVE, 1); }
    // musculo y buscar
    snprintf(b, sizeof b, T(TX_CA_MUSCULO), v->muscle < 0 ? T(TX_CA_MUSCULO_TODOS) : LG(muscleName[v->muscle]));
    int go = 0;
    for (int k = 0; k < 2; k++) { float x = k ? 172 : 5, d = button(x, 32, 22, 21, 6, SKY, NUM); tri(x + d + (k ? 8 : 14), 37 + d, x + d + (k ? 8 : 14), 48 + d, x + d + (k ? 15 : 7), 42.5f + d, WHITE); if (tapRep(x - 3, 29, 30, 27)) go = k ? 1 : -1; }
    outline(29, 32, 140, 21, 6, 2, v->muscle < 0 ? CARD_E : HOT, v->muscle < 0 ? CARD : SUN); textFit(F13, 99, 34, C, v->muscle < 0 ? INK : HOT, b, 130);
    if (in.rep & KEY_R) go = 1;
    if (in.rep & KEY_L) go = -1;
    if (go && !a.what) { int m = v->muscle + go; a = (Act){CA_MUSCULO, 0, m < -1 ? nMuscles - 1 : m >= nMuscles ? -1 : m}; cue(SFX_MOVE, 1); }
    bool find = v->search[0];
    float d = button(200, 32, 113, 21, 7, find ? SUN : CARD, find ? HOT : CARD_E);
    if (find) { snprintf(q, sizeof q, "%.20s", v->search); textFit(F13, 209 + d, 34 + d, L, HOT, q, 78); line(296 + d, 38 + d, 304 + d, 46 + d, 2.5f, HOT); line(304 + d, 38 + d, 296 + d, 46 + d, 2.5f, HOT); }
    else { disc(213 + d, 41 + d, 5, SOFT); disc(213 + d, 41 + d, 3, CARD); line(216 + d, 44 + d, 220 + d, 48 + d, 2.5f, SOFT); textFit(F13, 262 + d, 34 + d, C, INK, T(TX_CA_BUSCAR), 76); }
    if (tap(198, 29, 88, 27)) { a.what = CA_BUSCAR; cue(SFX_PICK, 1); }
    else if (tap(286, 29, 30, 27)) { a.what = find ? CA_LIMPIAR : CA_BUSCAR; cue(find ? SFX_BACK : SFX_PICK, 1); }
    u32 k = v->n ? footer((Hint[]){{"A", T(TX_FI_ELEGIR), KEY_A}, {"X", T(TX_FI_FICHA), KEY_X}, {"Y", T(TX_CA_BUSCAR), KEY_Y}, {"B", T(TX_ATRAS), KEY_B}}, 4) : footer((Hint[]){{"Y", T(TX_CA_BUSCAR), KEY_Y}, {"B", T(TX_ATRAS), KEY_B}}, 2);
    k |= in.down;
    if (a.what) return a;
    if (touched >= 0) { if (touched == i) k |= KEY_A; else { caL.sel = touched; cue(SFX_MOVE, 1); return a; } }
    if (k & KEY_B) { a.what = find ? CA_LIMPIAR : CA_ATRAS; cue(SFX_BACK, 1); }
    else if (k & KEY_Y) { a.what = CA_BUSCAR; cue(SFX_PICK, 1); }
    else if (v->n && (k & KEY_X)) { a = (Act){CA_VER, i, 0}; cue(SFX_OK, 1); }
    else if (v->n && (k & KEY_A)) { a = (Act){CA_ELEGIR, i, 0}; cue(SFX_OK, 1); }
    return a;
}
