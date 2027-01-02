// Otro peso: se escribe con el lapiz o con la cruceta. Ver pesos.h.
#include "pesos.h"
#include "ui.h"
static Exercise ex;
static const char *art;
static int was_, at, at0, nList, list[MAX_OWN], from; // was_: el de antes; at: tecla elegida, de 0 a 12; from: primer guardado a la vista
static char typed[8];
static bool keep, usual, mine;   // keep: se guardara
static bool over;              // pasa de MAX_KG entre las dos: no se puede poner, porque al abrir no se leeria
static int val, reach;           // val: -1 sin escribir; reach: a lo que llegan los discos, -1 si da igual
enum { K_DOT = 9, K_ZERO, K_BACK, K_OK, SHOWN = 6 };
static int unit(void) { return ex.eq == EQ_DUMBBELL ? 2 : 1; } // se escribe lo que pesa una
static void look_(void) {
    int v;
    nList = ownList(&ex, list);
    val = *typed && parseDec(typed, &v) ? v * unit() : -1;
    over = val > MAX_KG;
    if (over) val = -1;
    usual = val >= 0 && usualWeight(&ex, val);
    mine = val >= 0 && ownHas(&ex, val);
    reach = -1;
    if (val >= 0 && loadBars(&ex)) {
        Pins p = {0};
        moveLoad(&ex, val, &p);
        int w = loadWeight(&ex, &p);
        if (w != val) reach = w;
    }
}
void pPadEnter(const Exercise *e, int w, const char *a) {
    ex = *e;
    was_ = w;
    art = a;
    at = at0 = 4;
    from = 0;
    *typed = 0;
    keep = true;
    look_();
    artPlay(NULL, 0, 0, NULL, 0);
}
static void kilos(int w, char *b, size_t n) {
    char t[16];
    snprintf(b, n, "%s%s kg", w && ex.eq == EQ_ASSIST ? "-" : w && ex.eq == EQ_BODY ? "+" : "", fmtW(w, t));
}
static Text whatFor(void) {
    const Machine *m = ex.eq == EQ_MACHINE ? machineOf(ex.name) : NULL;
    if (ex.eq == EQ_PRIME) return TX_PE_BRAZO;
    if (ex.eq == EQ_DUMBBELL) return TX_PE_CADA_UNA;
    if (ex.eq == EQ_SINGLE) return TX_PE_UNA;
    if (ex.eq == EQ_BODY) return TX_PE_LASTRE;
    if (ex.eq == EQ_ASSIST) return TX_PE_GOMA;
    if (ex.eq == EQ_BAR && barOf(&ex)) return TX_PE_BARRA;
    return m && m->side ? TX_PE_LADO : TX_PE_PESO;
}
void pPadTop(void) {
    static const Text WHERE[] = {TX_PE_EN_MANCUERNAS, TX_PE_EN_KETTLEBELLS, TX_PE_EN_DISCOS, TX_PE_EN_EJERCICIO, TX_PE_EN_MAQUINA};
    char b[160], w[24], x[16];
    bool two = ex.eq == EQ_DUMBBELL;
    int v = val >= 0 ? val : was_;
    headBar(NULL, exName(&ex), NULL, 0);
    card(12, 34, 232, 104, 9, 4, BOARD, CARD_E);
    if (art && art[0]) artPlay(art, 18, 40, NULL, 2); else coachIn(128, 37, 98);
    card(254, 34, 132, 104, 9, 4, CARD, CARD_E);
    textFit(F13, 320, 40, C, SOFT, T(whatFor()), 122);
    kilos(v / unit(), w, sizeof w);
    textFit(F20, 320, 54, C, val >= 0 ? HOT : INK, w, 122);
    if (two) {
        text(F13, 320, 84, C, SOFT, T(TX_PE_LAS_DOS));
        kilos(v, w, sizeof w);
        textFit(F20, 320, 98, C, val >= 0 ? HOT : INK, w, 122);
    } else if (val >= 0) {
        text(F13, 320, 84, C, SOFT, T(TX_PE_ANTES));
        kilos(was_, w, sizeof w);
        textFit(F16, 320, 99, C, INK, w, 122);
    }
    card(12, 148, 374, 76, 9, 4, CARD, CARD_E);
    float y = 155;
    if (ex.eq == EQ_BAR && val >= 0 && val < barOf(&ex)) { snprintf(b, sizeof b, T(TX_PE_MENOS), fmtW(barOf(&ex), x)); y += 19 * textWrap(F16, 26, y, L, HOT, b, 346, 19); }
    else if (reach >= 0) { char z[16]; snprintf(b, sizeof b, T(TX_PE_NO_SALE), fmtW(reach, x), fmtW(val, z)); y += 19 * textWrap(F16, 26, y, L, HOT, b, 346, 19); }
    int f = y > 180 ? F13 : F16;
    textWrap(f, 26, y, L, INK, T(usual ? TX_PE_YA_SALE : mine ? TX_PE_YA_GUARDADO : WHERE[ownFor(&ex)]), 346, f == F13 ? 15 : 19);
}
static void type(int k) {
    size_t n = strlen(typed);
    char *dot = strpbrk(typed, ",.");
    if (k == K_BACK) { if (n) { typed[n - 1] = 0; cue(SFX_PICK, 0.8f); } else cue(SFX_EDGE, 1); return; }
    if (k == K_DOT) {
        if (dot) { cue(SFX_EDGE, 1); return; }
        if (!n) typed[n++] = '0';
        typed[n++] = lang == EN ? '.' : ',';
    } else {
        int d = k == K_ZERO ? 0 : "789456123"[k] - '0';
        if (dot ? strlen(dot) > 2 : n >= 3) { cue(SFX_EDGE, 1); return; } // 999,99 como mucho
        if (n == 1 && typed[0] == '0') n = 0;
        typed[n++] = '0' + d;
    }
    typed[n] = 0;
    cue(SFX_PICK, 1);
}
static void fill_(int w) { snprintf(typed, sizeof typed, "%s", fmtW(w / unit(), (char[16]){0})); }
Act pPadBottom(void) {
    Act a = {0};
    char b[64], w[24];
    int hitK = -1, was = at;
    bool go = false, flip = false;
    for (int i = 0; i < 12; i++) { // el teclado
        float x = 8 + i % 3 * 50, y = 6 + i / 3 * 42;
        if (at == i) focus(x - 3, y - 3, 52, 44, 10);
        float d = button(x, y, 46, 36, 8, i == K_BACK ? SKY : WHITE, i == K_BACK ? RGB(32, 88, 150) : CARD_E);
        if (i == K_BACK) { // flecha de borrar
            line(x + 15 + d, y + 18 + d, x + 33 + d, y + 18 + d, 3, WHITE);
            tri(x + 11 + d, y + 18 + d, x + 20 + d, y + 11 + d, x + 20 + d, y + 25 + d, WHITE);
        } else textf(F20, x + 23 + d, y + 4 + d, C, INK, "%c", i == K_DOT ? lang == EN ? '.' : ',' : i == K_ZERO ? '0' : "789456123"[i]);
        if (i == K_BACK ? tapRep(x - 2, y - 3, 50, 42) : tap(x - 2, y - 3, 50, 42)) { hitK = i; at = i; }
    }
    // lo escrito; sin nada, el de ahora en gris
    card(164, 6, 146, 42, 9, 3, WHITE, HOT);
    if (*typed) snprintf(w, sizeof w, "%s", typed); else fmtW(was_ / unit(), w);
    float tw = textW(F28, w), x0 = 237 - (tw + 24) / 2;
    text(F28, x0, 9, L, *typed ? INK : SOFT, w);
    text(F16, x0 + tw + 5, 20, L, SOFT, "kg");
    if (*typed && tick / 30 % 2 == 0) rect(x0 + tw + 1, 14, 2, 26, HOT);
    if (*typed) animate();
    // guardarlo, o quitar el que ya lo esta
    bool can = !over && val > 0 && !usual && !mine;
    if (mine) {
        btnKey = KEY_X;
        float d = button(164, 56, 146, 34, 9, CARD, HOT);
        btnKey = 0;
        text2(F13, 172 + d, (textLines(F13, T(TX_PE_QUITAR), 108) > 1 ? 58 : 65) + d, L, HOT, T(TX_PE_QUITAR), 108, 14);
        keyTag(294 + d, 73 + d, "X", false);
        if (tap(162, 53, 150, 40)) flip = true;
    } else {
        bool on = keep && (can || val < 0);
        if (can || val < 0) outline(166, 63, 20, 20, 5, 2, on ? LEAF_E : CARD_E, on ? LEAF : WHITE);
        if (on) { line(171, 73, 175, 78, 2.5f, WHITE); line(175, 78, 182, 68, 2.5f, WHITE); }
        if (can || val < 0) text2(F13, 193, 58, L, INK, T(TX_PE_GUARDAR), 88, 14); else text2(F13, 166, 64, L, SOFT, T(TX_PE_YA_CORTO), 144, 14);
        if (can || val < 0) { keyTag(298, 73, "X", false); if (tap(162, 53, 150, 40)) flip = true; }
    }
    // los guardados
    text(F13, 166, 94, L, SOFT, T(nList ? TX_PE_GUARDADOS : TX_PE_NINGUNO));
    if (from >= nList) from = 0;
    for (int i = from; i < nList && i < from + SHOWN; i++) {
        float x = 164 + (i - from) % 3 * 50, y = 111 + (i - from) / 3 * 29;
        if (pick(x, y, 46, list[i] == val, fmtW(list[i] / unit(), b))) { fill_(list[i]); cue(SFX_PICK, 1); look_(); }
    }
    if (nList > SHOWN) {
        snprintf(b, sizeof b, "%d/%d", from / SHOWN + 1, (nList + SHOWN - 1) / SHOWN);
        arrowButton(282, 92, 26, 17, 4, true, true);
        text(F13, 276, 94, R, SOFT, b);
        if (tap(250, 88, 62, 24)) { from = from + SHOWN < nList ? from + SHOWN : 0; cue(SFX_PAGE, 1); }
    }
    // ponerlo
    bool on = val >= 0;
    if (at == K_OK) focus(5, 172, 308, 38, 14);
    btnKey = KEY_START;
    float d = confirmButton(on, 8, 175, 302, 32, 14, LEAF, LEAF_E);
    btnKey = 0;
    if (on) { kilos(val, w, sizeof w); snprintf(b, sizeof b, T(TX_PE_PONER), w); } else if (over) snprintf(b, sizeof b, T(TX_PE_TOPE), fmtW(MAX_KG / unit(), w)); else snprintf(b, sizeof b, "%s", T(TX_PE_ESCRIBE));
    if (on) keyText(F20, 159 + d, 177 + d, WHITE, b, "START", true); else textFit(F16, 159, 180, C, over ? HOT : SOFT, b, 280);
    if (tap(4, 172, 310, 41)) go = true;
    // botones
    Hint hs[3] = {{"B", T(TX_ATRAS), KEY_B}, {"Y", T(TX_PE_BORRAR), KEY_Y}, {"L/R", T(TX_PE_GUARDADOS), KEY_R}};
    u32 k = in.down | footer(hs, nList ? 3 : 2), r = in.rep;
    if (r & KEY_LEFT) at = at == K_OK ? at : at % 3 ? at - 1 : at + 2;
    if (r & KEY_RIGHT) at = at == K_OK ? at : at % 3 < 2 ? at + 1 : at - 2;
    if (r & KEY_DOWN) { if (at < K_DOT) at += 3; else if (at < K_OK) { at0 = at; at = K_OK; } }
    if (r & KEY_UP) at = at == K_OK ? at0 : at >= 3 ? at - 3 : at;
    if (hitK < 0 && at != was) cue(SFX_MOVE, 1); else if (hitK < 0 && (in.down & (KEY_UP | KEY_DOWN | KEY_LEFT | KEY_RIGHT))) cue(SFX_EDGE, 1);
    if (in.down & KEY_A) { if (at == K_OK) go = true; else hitK = at; }
    if ((k & KEY_Y) && hitK < 0) hitK = K_BACK;
    if (hitK >= 0) { type(hitK); look_(); animate(); }
    if ((k & (KEY_L | KEY_R)) && nList) { // de guardado en guardado
        int i = 0;
        while (i < nList && list[i] != val) i++;
        i = i == nList ? (k & KEY_R ? 0 : nList - 1) : (i + (k & KEY_R ? 1 : nList - 1)) % nList;
        fill_(list[i]);
        from = i / SHOWN * SHOWN;
        cue(SFX_PICK, 1);
        look_();
        animate();
    }
    if ((in.down & KEY_X) || flip) {
        if (mine) { a = (Act){PD_QUITAR, 0, val}; cue(SFX_ERASE, 1); return a; }
        if (can || val < 0) { keep = !keep; cue(SFX_PICK, keep ? 1 : 0.8f); animate(); } else cue(SFX_EDGE, 1);
    }
    if (k & KEY_B) { cue(SFX_BACK, 1); return (Act){PD_ATRAS, 0, 0}; }
    if (go || (in.down & KEY_START)) {
        if (!on) { cue(SFX_EDGE, 1); return a; }
        cue(SFX_OK, 1);
        return (Act){PD_PONER, keep && can, val};
    }
    return a;
}
void pPadDropped(void) { keep = false; look_(); } // quitado: el peso sigue escrito, y no se vuelve a guardar sin querer
