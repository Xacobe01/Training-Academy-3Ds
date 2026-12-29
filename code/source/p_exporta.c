#include "exporta.h"
#include "bloques.h"
#include "qr.h"
#include "ui.h"
typedef enum { X_LIST, X_BOXES, X_CARDS, X_CODE, X_HELP } Step;
static Step step, from, helpFrom; // from: a donde se vuelve al dejar de compartir
static int sel, row, card_, days;
static Week w;
enum { MAXC = 40 };
static struct { int t, i, n, page; bool more; } cut[MAXC]; // cada tarjeta: que entreno, y de que fila a cual
static int nCut;
static Row rows[32];
static int rowsOf = -1;
static const Text NAME[NWEB] = {TX_EXP_TARJETAS, TX_EXP_ENTRENOS, TX_EXP_DIARIO, TX_EXP_TODO};
static const Text WHAT[NWEB] = {TX_EXP_TARJETAS_QUE, TX_EXP_ENTRENOS_QUE, TX_EXP_DIARIO_QUE, TX_EXP_TODO_QUE};
static bool has(int i) { return i == WEB_DIARY ? days > 0 : i == WEB_ALL ? days > 0 || nSets : nSets > 0; }
void pExportEnter(void) {
    step = X_LIST;
    sel = row = card_ = 0;
    days = webDays();
    webSel = (WebSel){0}; // el peso y las notas, apagados cada vez que se entra
    for (int i = 0; i < NWEB && !has(sel); i++) sel = i;
}
bool pExportShares(void) { return step == X_CODE || (step == X_HELP && helpFrom == X_CODE); }
bool pExportCoach(bool net) { return step == X_LIST || step == X_BOXES || (step == X_CODE && !net) || (step == X_CARDS && !w.nTrain); }
static bool pending(void) { return nSets && unfinished(&sets[nSets - 1]); } // hay un entreno en marcha: saldra al finalizarlo
void pExportSay(bool net) { speak(SAY_QUOTE, "%s", T(step == X_CODE && !net ? TX_DICE_SIN_WIFI_NO_HAY_PRESUMIR_LAS : step == X_CARDS && !pending() ? TX_DICE_VACIA : TX_DICE_LLEVATE_TUS_NUMEROS_AL_MOVIL)); }
static void load(int t) { if (rowsOf != t) { dayRows(&w.train[t], w.from, rows, 32); rowsOf = t; } }
static void openCards(void) {
    weekOf(webToday, &w);
    nCut = 0;
    card_ = 0;
    for (int t = 0; t < w.nTrain; t++) {
        rowsOf = -1;
        int n = dayRows(&w.train[t], w.from, rows, 32);
        for (int i = 0, p = 0; i < n && nCut < MAXC; p++) { int k = cardCut(rows, n, i); cut[nCut].t = t; cut[nCut].i = i; cut[nCut].n = k; cut[nCut].page = p; cut[nCut++].more = p || i + k < n; i += k; }
    }
    rowsOf = -1;
}
static void to(Step s) { step = s; if (pExportCoach(true)) pExportSay(true); }

// ---------- Tarjetas, como las del movil pero en corto: para mirarlas o hacerles una foto ----------
static void sign_(float x, float y, int s) { for (int i = 0; i < 6; i++) if (s > 0) rect(x + 5 - i, y + i * 1.5f, 1 + 2 * i, 1.5f, LEAF_E); else rect(x + i, y + i * 1.5f, 11 - 2 * i, 1.5f, HOT); }
static void tHead(const char *a, const char *b, const char *c) {
    rect(0, 0, 400, 240, CARD);
    rect(0, 0, 400, 43, SUN);
    rect(0, 43, 400, 2, INK);
    textFit(F20, 10, 0, L, INK, a, c ? 372 - textW(F20, c) : 380);
    textFit(F13, 10, 24, L, INK, b, c ? 372 - textW(F20, c) : 380);
    if (c) text(F20, 390, 9, R, INK, c);
}
static void hollow(float x, float y, float z, float h) { rect(x, y, z, h, INK); rect(x + 1.5f, y + 1.5f, z - 3, h - 3, WHITE); }
static void summary(void) {
    char b[200], d[96];
    snprintf(b, sizeof b, "%s · %s", profiles[active].name, datesLong(w.from, w.to, d));
    tHead(T(TX_SE_SEMANA), b, NULL);
    for (int i = 0; i < 3; i++) {
        float x = 8 + i * 129;
        outline(x, 49, 126, 40, 7, 1.5f, CARD_E, WHITE);
        if (i == 1) snprintf(b, sizeof b, "%s", w.secs ? hours(w.secs, d) : "-"); else snprintf(b, sizeof b, "%d", i ? w.sets : w.days);
        text(F20, x + 8, 46, L, INK, b);
        text(F13, x + 118, 52, R, INK, i == 0 ? TN(TX_SE_DIA, w.days) : T(i == 1 ? TX_SE_EN_TOTAL : TX_SE_SERIES));
        textFit(F13, x + 8, 70, L, i == 2 && w.touches ? INK : SOFT, weekAvg(&w, i, b, sizeof b), 112);
    }
    text(F13, 10, 90, L, HOT, T(TX_SE_POR_MUSCULO));
    int most = 1, n = w.nMus > 10 ? 9 : w.nMus;
    for (int i = 0; i < n; i++) if (w.did[i] + w.day[i] > most) most = w.did[i] + w.day[i];
    float unit = fminf(6, 68.0f / most);
    for (int i = 0; i < n; i++) {
        float y = 103 + i * 12.2f, x = 80, p = w.did[i] * unit, q = w.day[i] * unit;
        if (p && p < 3) p = 3;
        if (q && q < 5) q = 5;
        textFit(F13, 10, y, L, INK, w.mus[i] < 0 ? T(TX_SE_OTROS) : muscleName[w.mus[i]][lang], 67);
        if (p) rect(x, y + 5, p, 8, INK);
        if (q) hollow(x + p - (p ? 1.5f : 0), y + 5, q, 8);
        if (w.day[i] && w.did[i]) snprintf(b, sizeof b, "%d+%d", w.did[i], w.day[i]); else snprintf(b, sizeof b, w.day[i] ? "+%d" : "%d", w.did[i] + w.day[i]);
        text(F13, x + p + q + 4, y, L, INK, b);
    }
    if (n < w.nMus) textf(F13, 10, 103 + n * 12.2f, L, SOFT, T(TX_Y_MAS), w.nMus - n);
    rect(178, 94, 1.5f, 142, TRACK);
    float y = 92;
    if (w.touches) {
        rect(188, 97, 10, 8, INK);
        text(F13, 202, 92, L, INK, T(TX_ENTRENO));
        hollow(268, 97, 10, 8);
        textFit(F13, 282, 92, L, INK, T(TX_EX_LINEA), 110);
        y = 109;
    }
    const Trend *top[3];
    int k = weekTop(&w, top);
    text(F13, 188, y, L, HOT, T(w.compared ? TX_SE_SUBE_Y_BAJA : TX_SE_SIN_COMPARAR_T));
    if (!w.compared) y += 14 + 13 * textWrap(F13, 188, y + 14, L, INK, T(TX_SE_SIN_COMPARAR_AUN), 204, 13);
    else if (!k) { text(F13, 188, y + 14, L, INK, T(TX_SE_TODO_IGUAL)); y += 30; }
    else {
        text(F13, 390, y, R, SOFT, weekRest(&w, b, sizeof b));
        for (int i = 0; i < k; i++) {
            y += 14;
            changeText(top[i], false, b, sizeof b);
            sign_(188, y + 5, top[i]->sign);
            text(F13, 390, y, R, INK, b);
            textFit(F13, 203, y, L, INK, keyName(top[i]->key), 180 - textW(F13, b));
        }
        y += 16;
    }
    if (weekMissing(&w, 0, b, sizeof b)) {
        text(F13, 188, y, L, HOT, T(TX_SE_SIN_HACER));
        y += 14;
        char *q = w.nPart ? strrchr(b, ':') : NULL, name[NAME_LEN * 2] = "";
        if (q && textW(F13, b) > 204) { // lo que se corta es el nombre, no cuantas faltan
            snprintf(name, sizeof name, "%.*s", (int)(q - b), b);
            text(F13, 392, y, R, INK, q + 1);
            textFit(F13, 188, y, L, INK, name, 200 - textW(F13, q + 1));
        } else textFit(F13, 188, y, L, INK, b, 204);
        y += 13;
        if (weekMissing(&w, 1, b, sizeof b) && (y < 187 || (!w.walk && !w.mob))) { textFit(F13, 188, y, L, INK, b, 204); y += 13; }
        y += 3;
    }
    if (w.walk || w.mob) {
        text(F13, 188, y, L, HOT, T(TX_SE_APARTE));
        textFit(F13, 188, y + 14, L, INK, weekApart(&w, b, sizeof b), 206);
    }
}
static int least(const SetRec *s) { int v = s->secs ? s->secs : s->reps; return s->other && s->other < v ? s->other : v; }
static void setsLine(const Row *r, char *b, size_t n) {
    size_t k = 0;
    b[0] = 0;
    for (int i = 0; i < r->n && k < n; i++) {
        const SetRec *s = r->set[i];
        char v[24], q[24];
        if (s->secs) fmtSecs(least(s), q); else snprintf(q, sizeof q, "%d", least(s));
        k += s->w ? snprintf(b + k, n - k, "%s%s×%s", i ? "  " : "", fmtW(s->w, v), q) : snprintf(b + k, n - k, "%s%s%s", i ? " · " : "", q, i == r->n - 1 && !s->secs ? " reps" : "");
    }
}
static void dayCard(int c) {
    static const Text D[] = {TX_LUNES, TX_MARTES, TX_MIERCOLES, TX_JUEVES, TX_VIERNES, TX_SABADO, TX_DOMINGO};
    const Train *t = &w.train[cut[c].t];
    char b[200], q[64];
    load(cut[c].t);
    const Session *s = sessionOn(t->day, t->routine);
    int k = snprintf(b, sizeof b, "%s, %s", T(D[weekday(t->day)]), dateLong(t->day, false, q));
    if (cut[c].more) snprintf(b + k, sizeof b - k, " (%d)", cut[c].page + 1);
    tHead(t->routine, b, s && s->secs > 0 ? hours(s->secs, q) : NULL);
    const Row *r = rows + cut[c].i;
    int n = cut[c].n;
    bool blocks = false;
    for (int i = cut[c].i; i < 32 && i < cut[c].i + n; i++) blocks |= rows[i].block != NULL;
    dayExtra(t->day, b, sizeof b);
    bool extra = b[0] != 0;
    if (extra || !blocks) textFit(F13, 10, 223, L, extra ? INK : SOFT, extra ? b : T(TX_SE_PIE_KILOS), 384);
    else if (n < CARD_BLOCKS) textFit(F13, 10, 223, L, SOFT, T(TX_SE_PIE_CASILLAS), 384);
    float h = blocks ? n < CARD_BLOCKS ? 47 : 43 : n > 5 ? 25 : 35;
    for (int i = 0; i < n; i++, r++) {
        float y = 49 + i * h;
        if (i) rect(10, y - 1, 380, 1, TRACK);
        if (!blocks) {
            int f = n > 5 ? F13 : F16;
            float y2 = y + (n > 5 ? 10 : 15), z;
            if (n > 5) y -= 1;
            if (!r->c.was || !r->c.sign) { text(f, 390, y - 1, R, SOFT, T(r->c.was ? TX_SE_IGUAL : TX_SE_SIN_COMPARAR)); z = textW(f, T(r->c.was ? TX_SE_IGUAL : TX_SE_SIN_COMPARAR)); }
            else {
                snprintf(b, sizeof b, "%s %s", T(r->c.sign > 0 ? TX_SE_SUBE : TX_SE_BAJA), changeText(&r->c, false, q, sizeof q));
                text(f, 390, y - 1, R, r->c.sign > 0 ? LEAF_E : HOT, b);
                z = textW(f, b) + 16;
                sign_(390 - z + 2, y + (n > 5 ? 4 : 6), r->c.sign);
            }
            textFit(f, 10, y - 1, L, INK, keyName(r->key), 370 - z);
            z = 0;
            if (r->of > r->n) { snprintf(b, sizeof b, T(TX_SE_N_DE_SERIES), r->n, r->of); text(f, 390, y2, R, INK, b); z = textW(f, b) + 10; }
            setsLine(r, b, sizeof b);
            if (f == F16 && textW(F16, b) > 380 - z) textFit(F13, 10, y2 + 2, L, SOFT, b, 380 - z); else textFit(f, 10, y2, L, SOFT, b, 380 - z);
            continue;
        }
        int boxes = r->block ? r->boxes ? r->of : 0 : r->of > r->n ? r->of : r->n;
        char name[MAX_GROUP * NAME_LEN];
        size_t z = snprintf(name, sizeof name, "%s", keyName(r->key));
        if (r->block) for (int g = 0; g < MAX_GROUP - 1 && r->block->with[g][0] && z < sizeof name; g++) z += snprintf(name + z, sizeof name - z, " + %s", keyName(r->block->with[g]));
        if (r->block) blockDone(r->block, q, sizeof q); else snprintf(q, sizeof q, T(TX_SE_N_DE_SERIES), r->n, boxes);
        text(F16, 390, y - 1, R, INK, q);
        textFit(F16, 10, y - 1, L, INK, name, 370 - textW(F16, q));
        if (r->block) { blockText(r->block, q, sizeof q); snprintf(b, sizeof b, "%s: %s", T(r->block->fmt == FM_EMOM ? TX_BK_FMT_EMOM : r->block->fmt == FM_CIRC ? TX_BK_FMT_CIRC : TX_BK_FMT_LADDER), q); }
        else snprintf(b, sizeof b, "%s", T(TX_SE_N_SERIES_DE));
        float each = boxes > 15 ? 9 : 14, x0 = 390 - boxes * each;
        textFit(F13, 10, y + 22, L, SOFT, b, x0 - 18);
        for (int g = 0; g < boxes; g++) {
            float x = roundf(x0 + g * each), yy = y + 21, e = each - 2;
            bool bad = r->block ? r->bad >> g & 1 : g >= r->n;
            outline(x, yy, e, 16, 3, 1.5f, INK, bad ? WHITE : INK);
            float m = x + e / 2, v = e < 12 ? 1.6f : 2.5f;
            if (bad) { line(m - v, yy + 5, m + v, yy + 11, 1.8f, HOT); line(m + v, yy + 5, m - v, yy + 11, 1.8f, HOT); }
            else { line(m - v - 0.5f, yy + 8, m - v / 2, yy + 11, 1.8f, WHITE); line(m - v / 2, yy + 11, m + v + 0.5f, yy + 5, 1.8f, WHITE); }
        }
    }
}

// ---------- Arriba ----------
static void code(const char *address) {
    static u8 m[QR_N][QR_N];
    static char of[QR_MAX + 1];
    if (strcmp(of, address)) { snprintf(of, sizeof of, "%s", address); if (!qrMake(address, m)) memset(m, 0, sizeof m); }
    rect(0, 0, 400, 240, WHITE);
    for (int y = 0; y < QR_N; y++) for (int x = 0; x < QR_N; x++) if (m[y][x]) {
        int k = 1;
        while (x + k < QR_N && m[y][x + k]) k++;
        rect(125 + x * 6, 24 + y * 6, k * 6, 6, RGB(0, 0, 0));
        x += k;
    }
    textFit(F28, 200, 199, C, INK, address, 392);
}
void pExportTop(bool net, const char *address) {
    char b[96];
    if (step == X_CODE && net) { code(address); return; }
    if (step == X_CARDS && w.nTrain) { if (card_) dayCard(card_ - 1); else summary(); return; }
    if (step == X_HELP) {
        static const Text P[] = {TX_EXP_PASO_1, TX_EXP_PASO_2, TX_EXP_PASO_3, TX_EXP_PASO_4, TX_EXP_PASO_5};
        headBar(NULL, T(TX_EXP_COMO), NULL, 0);
        card(8, 32, 382, 200, 10, 4, WHITE, CARD_E);
        float y = 38;
        for (int i = 0; i < 5; i++) {
            int n = textLines(F16, T(P[i]), 330);
            disc(28, y + 12, 11, HOT);
            textf(F16, 28, y + 1, C, WHITE, "%d", i + 1);
            textWrap(F16, 48, y + (n > 1 ? 0 : 1), L, INK, T(P[i]), 330, 18);
            y += n > 1 ? 43 : 34;
        }
        return;
    }
    headBar(NULL, step == X_LIST ? T(TX_EXP_EXPORTAR) : T(NAME[webSel.what]), NULL, 0);
    card(12, 32, 246, 108, 10, 4, BOARD, CARD_E);
    if (step == X_CODE) {
        text(F20, 24, 36, L, HOT, T(TX_NO_HAY_WIFI));
        text(F16, 24, 64, L, INK, T(TX_ACTIVALA_LO_INTENTO_CADA_POCO));
        text(F16, 24, 94, L, INK, T(TX_TAMBIEN_TIENES_LOS_DATOS_EN));
        text(F16, 24, 112, L, INK, T(TX_LA_SD_EN_3DS_BIGTRAIN));
    } else if (step == X_CARDS) {
        bool wait = pending();
        if (wait) textWrap(F20, 24, 36, L, HOT, T(TX_EXP_EN_MARCHA), 224, 24); else textFit(F20, 24, 36, L, HOT, T(TX_EXP_VACIA), 224);
        datesLong(w.from, w.to, b);
        if (b[0] == 'd') b[0] = 'D';
        textFit(F16, 24, wait ? 104 : 64, L, INK, b, 226);
        const SetRec *s = nSets && !wait ? &sets[nSets - 1] : NULL; // el ultimo entreno, que ya no entra
        if (s) { char d[48]; text(F16, 24, 94, L, SOFT, T(TX_EXP_VACIA_ULTIMO)); snprintf(b, sizeof b, "%s, %s", s->routine, dateLong(s->day, false, d)); textFit(F16, 24, 112, L, INK, b, 226); }
    } else if (!has(WEB_ALL)) {
        text(F20, 24, 36, L, HOT, T(TX_EXP_SIN_NADA));
        textWrap(F16, 24, 66, L, INK, T(TX_EXP_SIN_NADA_L), 226, 19);
    } else {
        int i = step == X_LIST ? sel : (int)webSel.what;
        text(F20, 24, 36, L, HOT, T(NAME[i]));
        textWrap(F16, 24, 64, L, INK, T(WHAT[i]), 226, 18);
    }
    mascot(264, 62);
    bubble();
}

// ---------- Abajo ----------
static ExportAct share(void) { from = step; step = X_CODE; return XA_SHARE; }
static void help(void) { helpFrom = step; step = X_HELP; }
static void box(int i, float x, float y, float z, Text t, bool *on, bool *hitIt) {
    if (row == i) focus(x - 3, y - 3, z + 6, 32, 9);
    card(x, y, z, 26, 7, 2, *on ? WHITE : CARD, CARD_E);
    outline(x + 7, y + 5, 16, 16, 4, 2, INK, *on ? LEAF : WHITE);
    if (*on) { line(x + 11, y + 13, x + 14, y + 16.5f, 2.6f, WHITE); line(x + 14, y + 16.5f, x + 20, y + 9, 2.6f, WHITE); }
    textFit(F16, x + 30, y + 3, L, INK, T(t), z - 36);
    if (tap(x, y - 2, z, 30)) { row = i; *hitIt = true; }
    if (row == i && *hitIt) { *on = !*on; *hitIt = false; animate(); }
}
static bool sendButton(float y, int i) { // el boton verde, que tambien se elige con la cruceta
    if (row == i) focus(36, y - 4, 246, 52, 18);
    float o = button(40, y, 238, 44, 16, LEAF, LEAF_E);
    if (row == i) keyText(F20, 159 + o, y + 8 + o, WHITE, T(TX_EXP_PASAR), "A", true); else text(F20, 159 + o, y + 8 + o, C, WHITE, T(TX_EXP_PASAR));
    return tap(36, y - 4, 246, 52) || (row == i && (in.down & KEY_A));
}
ExportAct pExportBottom(bool net, int visits) {
    char b[96];
    u32 k = in.down;
    if (step == X_HELP) {
        card(8, 30, 302, 96, 10, 4, WHITE, CARD_E);
        text(F20, 159, 36, C, HOT, T(TX_EXP_NO_ABRE));
        textWrap(F16, 159, 68, C, INK, T(TX_EXP_NO_ABRE_L), 280, 19);
        if (helpFrom == X_CODE) text(F13, 159, 140, C, SOFT, net ? T(TX_ESPERANDO_AL_MOVIL) : T(TX_BUSCANDO_LA_WIFI));
        if ((k | footer((Hint[]){{"B", T(TX_VOLVER), KEY_B}}, 1)) & (KEY_B | KEY_X)) step = helpFrom;
        return XA_NONE;
    }
    if (step == X_CODE) {
        card(8, 8, 302, 122, 10, 4, WHITE, CARD_E);
        textFit(F16, 159, 13, C, INK, T(net ? TX_EXP_MISMA_WIFI : TX_EXP_FALTA_WIFI), 290);
        textFit(F20, 159, 38, C, HOT, T(net ? TX_EXP_APUNTA : TX_EXP_SALDRA), 284);
        rect(24, 72, 270, 1, CARD_E);
        snprintf(b, sizeof b, T(TX_EXP_VE_SOLO), T(NAME[webSel.what]));
        textFit(F13, 159, 78, C, INK, b, 290);
        text(F13, 159, 94, C, INK, T(TX_EXP_CUALQUIERA));
        text(F13, 159, 110, C, INK, T(TX_EXP_SE_CORTA));
        card(40, 144, 238, 44, 9, 3, net ? BOARD : CARD, CARD_E);
        if (net && visits) { snprintf(b, sizeof b, TN(TX_EXP_ENVIADO, visits), visits); textFit(F20, 159, 150, C, LEAF_E, b, 228); }
        else text(F20, 159, 150, C, INK, T(net ? TX_ESPERANDO_AL_MOVIL : TX_BUSCANDO_LA_WIFI));
        k |= footer((Hint[]){{"X", T(TX_EXP_AYUDA), KEY_X}, {"B", T(TX_EXP_DEJAR), KEY_B}}, 2);
        if (k & KEY_X) help();
        else if (k & KEY_B) { to(from); return XA_STOP; }
        return XA_NONE;
    }
    if (step == X_LIST) {
        bool go = k & KEY_A;
        if (in.rep & KEY_DOWN) sel = (sel + 1) % NWEB;
        if (in.rep & KEY_UP) sel = (sel + NWEB - 1) % NWEB;
        for (int i = 0; i < NWEB; i++) {
            float y = 9 + i * 49;
            bool on = has(i);
            if (i == sel) focus(7, y - 3, 306, 48, 11);
            card(10, y, 300, 42, 9, 3, on ? WHITE : CARD, CARD_E);
            text(F20, 22, y - 1, L, on ? INK : SOFT, T(NAME[i]));
            if (!on) snprintf(b, sizeof b, "%s", T(i == WEB_DIARY ? TX_EXP_SIN_DIARIO : i == WEB_ALL ? TX_EXP_SIN_NADA : TX_EXP_SIN_ENTRENOS));
            else if (i == WEB_SETS) snprintf(b, sizeof b, TN(TX_COPIA_SERIES, nSets), nSets);
            else if (i == WEB_DIARY) snprintf(b, sizeof b, TN(TX_EXP_DIAS, days), days);
            else snprintf(b, sizeof b, "%s", T(i ? TX_EXP_TODO_L : TX_EXP_7_DIAS));
            text(F13, 22, y + 22, L, SOFT, b);
            if (on) arrowButton(270, y + 7, 30, 26, 5, true, true);
            if (tap(8, y, 304, 45)) { sel = i; go = true; }
        }
        int none = !has(WEB_ALL); // sin nada que mandar no hay nada que elegir
        k |= footer((Hint[]){{"A", T(TX_EXP_ELEGIR), KEY_A}, {"X", T(TX_EXP_AYUDA), KEY_X}, {"B", T(TX_ATRAS), KEY_B}} + none, 3 - none);
        if (k & KEY_X) help();
        else if (k & KEY_B) return XA_OUT;
        else if (go || (k & KEY_A)) {
            if (!has(sel)) { cue(SFX_ERROR, 1); return XA_NONE; }
            webSel.what = sel;
            if (sel == WEB_SETS) return share();
            if (sel == WEB_CARDS) { openCards(); row = 3; to(X_CARDS); } else { row = 2; step = X_BOXES; }
        }
        return XA_NONE;
    }
    if (step == X_CARDS && !w.nTrain) {
        card(8, 30, 302, 84, 10, 3, CARD, CARD_E);
        textWrap(F16, 159, 40, C, INK, T(TX_EXP_VACIA_L), 284, 19);
        float o = button(40, 134, 238, 44, 16, SUN, SUN_E);
        keyText(F20, 159 + o, 142 + o, HOT, T(TX_EXP_ENTRENAR), "A", false);
        bool go = tap(40, 134, 238, 44) || (k & KEY_A);
        k |= footer((Hint[]){{"X", T(TX_EXP_AYUDA), KEY_X}, {"B", T(TX_ATRAS), KEY_B}}, 2);
        if (k & KEY_X) help(); else if (k & KEY_B) to(X_LIST); else if (go) return XA_TRAIN;
        return XA_NONE;
    }
    bool cards = step == X_CARDS, on = row < (cards ? 3 : 2) && (k & KEY_A), go;
    int last = cards ? 3 : 2;
    if (in.rep & KEY_DOWN) row = cards && row < 2 ? 2 : row < 2 ? 2 : last;
    if (in.rep & KEY_UP) row = row == last && cards ? 2 : 0;
    if (cards) {
        int n = nCut + 1, was = card_;
        if (row < 2 && (in.rep & (KEY_LEFT | KEY_RIGHT))) row = !row;
        else if (in.rep & KEY_LEFT) card_--;
        else if (in.rep & KEY_RIGHT) card_++;
        if (in.rep & KEY_L) card_--;
        if (in.rep & KEY_R) card_++;
        arrowButton(8, 6, 44, 38, 9, false, was > 0);
        arrowButton(266, 6, 44, 38, 9, true, was < n - 1);
        if (was > 0 && tapRep(4, 2, 56, 46)) card_--;
        if (was < n - 1 && tapRep(258, 2, 58, 46)) card_++;
        card_ = card_ < 0 ? 0 : card_ >= n ? n - 1 : card_;
        if (card_ != was) { cue(SFX_MOVE, 1); animate(); }
        static const Text D[] = {TX_LUNES, TX_MARTES, TX_MIERCOLES, TX_JUEVES, TX_VIERNES, TX_SABADO, TX_DOMINGO};
        if (card_) { int y, m, d, t = w.train[cut[card_ - 1].t].day; civilFromDay(t, &y, &m, &d); snprintf(b, sizeof b, "%s %d", T(D[weekday(t)]), d); } else snprintf(b, sizeof b, "%s", T(TX_RESUMEN));
        textFit(F20, 159, 3, C, INK, b, 200);
        textf(F13, 159, 27, C, SOFT, T(TX_EXP_TARJETA_DE), card_ + 1, n);
        text(F16, 12, 48, L, HOT, T(TX_EXP_ANADIR_T));
        box(0, 8, 70, 146, TX_EXP_MI_PESO, &webSel.weight, &on);
        box(1, 162, 70, 148, TX_EXP_MIS_NOTAS, &webSel.notes, &on);
        box(2, 8, 102, 302, TX_EXP_SENTI, &webSel.feel, &on);
        go = sendButton(140, 3);
        text(F13, 159, 190, C, SOFT, T(TX_EXP_FOTO));
    } else {
        if (row < 2 && (in.rep & (KEY_LEFT | KEY_RIGHT))) row = !row;
        text(F16, 12, 8, L, HOT, T(TX_EXP_ANADIR));
        box(0, 8, 34, 146, TX_EXP_MI_PESO, &webSel.weight, &on);
        box(1, 162, 34, 148, TX_EXP_MIS_NOTAS, &webSel.notes, &on);
        text(F13, 12, 68, L, INK, T(TX_EXP_APAGADAS));
        if (webSel.what == WEB_ALL) textWrap(F13, 12, 86, L, SOFT, T(TX_EXP_COPIA_DOS), 296, 15);
        go = sendButton(140, 2);
    }
    if (cards) k |= footer((Hint[]){{"L", T(TX_ANTES), KEY_L}, {"R", T(TX_DESPUES), KEY_R}, {"X", T(TX_EXP_AYUDA), KEY_X}, {"B", T(TX_ATRAS), KEY_B}}, 4);
    else k |= footer((Hint[]){{"X", T(TX_EXP_AYUDA), KEY_X}, {"B", T(TX_ATRAS), KEY_B}}, 2);
    if (cards && !(in.down & KEY_L) && (k & KEY_L) && card_) { card_--; animate(); }
    if (cards && !(in.down & KEY_R) && (k & KEY_R) && card_ < nCut) { card_++; animate(); }
    if (k & KEY_X) help();
    else if (k & KEY_B) { webSel.weight = webSel.notes = webSel.feel = false; to(X_LIST); }
    else if (go) return share();
    return XA_NONE;
}
