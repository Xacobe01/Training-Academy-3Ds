// Ajustes y recuperar datos: como se ven y que se pide. Lo que se pide lo hace ajustes.c.
#include "ajustes.h"
#include "ui.h"

static bool press(u32 key, bool touched) { return touched || (in.down & key); }
static Act act(int what, int i, int v) { return (Act){what, i, v}; }

// ---------- Ajustes ----------
enum { F_LANG, F_STEP, F_MUSIC, F_SFX, F_COPY, NF_ };
static int row, col;    // fila, y el boton de la ultima
void pSettingsEnter(void) { row = col = 0; }

void pSettingsTop(const SettingsView *s) {
    headBar(NULL, T(TX_AJUSTES), NULL, 0);
    card(12, 36, 374, 92, 9, 4, BOARD, CARD_E);
    text(F20, 26, 39, L, HOT, T(TX_TU_RUTINA));
    text(F16, 26, 62, L, INK, T(TX_PARA_CAMBIAR_LOS_EJERCICIOS));
    text(F16, 26, 79, L, INK, T(TX_ESTE_ARCHIVO_DE_LA_TARJETA_SD));
    textf(F20, 26, 99, L, INK, "%s/rutina.txt", strchr(dataDir, '/') ? strchr(dataDir, '/') + 1 : dataDir);
    card(12, 138, 374, 88, 9, 4, CARD, CARD_E);
    text(F20, 26, 141, L, HOT, T(TX_TUS_DATOS));
    textf(F16, 26, 164, L, INK, TN(TX_SERIES_GUARDADAS_EN_SERIES, nSets), nSets);
    text(F16, 26, 181, L, INK, T(TX_EN_LA_MISMA_CARPETA));
    text(F16, 26, 202, L, SOFT, T(TX_AJ_ULTIMA_COPIA));
    text(F16, 372, 202, R, s->copy[0] ? INK : HOT, s->copy[0] ? s->copy : T(TX_AJ_COPIA_NUNCA));
}

static void frame(int r, float y, float h) { card(8, y, 302, h, 9, 3, WHITE, row == r ? HOT : CARD_E); }
static int volume(int r, float y, const char *label, int v, bool sound) {
    char b[8];
    if (in.tap && hit(8, y, 302, 34)) row = r;
    frame(r, y, 34);
    textFit(F16, 18, y + 6, L, sound ? INK : SOFT, label, 122);
    if (slider(152, y + 10, 100, &v, 0, 100, 25, row == r)) row = r;
    if (v) snprintf(b, sizeof b, "%d %%", v); else snprintf(b, sizeof b, "%s", T(TX_APAGADO));
    text(F16, 302, y + 6, R, v ? INK : SOFT, b);
    return v;
}
Act pSettingsBottom(const SettingsView *s) {
    static const int STEP[] = {100, 125, 200, 250, 500};
    Act a = {0};
    char w[16];
    int was = row;
    if (in.rep & KEY_UP) row = (row + NF_ - 1) % NF_;
    if (in.rep & KEY_DOWN) row = (row + 1) % NF_;
    if (row != was) cue(SFX_MOVE, 1);
    was = row;
    // idioma
    if (in.tap && hit(8, 4, 302, 34)) row = F_LANG;
    frame(F_LANG, 4, 34);
    text(F16, 18, 10, L, INK, T(TX_AJ_IDIOMA));
    for (int i = 0; i < NLANG; i++) {
        bool to = pick(118 + i * 94, 8, 88, s->lang == (Lang)i, T(i == EN ? TX_AJ_INGLES : TX_AJ_ESPANOL));
        if (was == F_LANG && (in.down & (i ? KEY_RIGHT : KEY_LEFT))) { to = true; if (s->lang == (Lang)i) cue(SFX_EDGE, 1); }
        if (to && s->lang != (Lang)i) { a = act(AJ_IDIOMA, 0, i); cue(SFX_PICK, 1); }
    }
    // cuanto suma cada toque
    if (in.tap && hit(8, 41, 302, 47)) row = F_STEP;
    frame(F_STEP, 41, 47);
    text(F13, 18, 43, L, INK, T(TX_CADA_TOQUE_DE_Y_SUMA));
    int now = 0;
    for (int i = 0; i < 5; i++) if (STEP[i] == s->step) now = i;
    int to = now;
    if (was == F_STEP) {
        if (in.rep & KEY_RIGHT) to++;
        if (in.rep & KEY_LEFT) to--;
        if (to < 0 || to > 4) { to = now; if (in.down & (KEY_LEFT | KEY_RIGHT)) cue(SFX_EDGE, 1); }
    }
    for (int i = 0; i < 5; i++) {
        char b[24];
        snprintf(b, sizeof b, "%s kg", fmtW(STEP[i], w));
        if (pick(17 + i * 57, 59, 52, i == now, b)) to = i;
    }
    if (to != now) { a = act(AJ_PASO, 0, STEP[to]); cue(SFX_PICK, 0.9f + 0.05f * to); }
    // volumenes
    int v = volume(F_MUSIC, 91, T(TX_MUSICA), s->music, s->sound);
    if (v != s->music) a = act(AJ_MUSICA, 0, v);
    v = volume(F_SFX, 128, T(TX_EFECTOS_DE_SONIDO), s->sfx, s->sound);
    if (v != s->sfx) a = act(AJ_EFECTOS, 0, v);
    // copia de los datos
    if (in.tap && hit(8, 165, 302, 45)) row = F_COPY;
    frame(F_COPY, 165, 45);
    if (was == F_COPY && (in.down & (KEY_LEFT | KEY_RIGHT))) { int c = in.down & KEY_RIGHT ? (col < 2 ? col + 1 : 2) : col ? col - 1 : 0; cue(c == col ? SFX_EDGE : SFX_MOVE, 1); col = c; }
    if (s->sound || row == F_COPY) {
        textf(F13, 18, 168, L, SOFT, "%s: %s", T(TX_AJ_ULTIMA_COPIA), s->copy[0] ? s->copy : T(TX_AJ_COPIA_NUNCA));
        if (s->stale) text(F13, 300, 168, R, HOT, T(TX_AJ_FALTAN_CAMBIOS));
    } else text(F13, 18, 168, L, HOT, T(TX_FALTA_DSPFIRM_CDC_EN_LA_SD));
    for (int i = 0; i < 3; i++) {
        float x = 15 + i * 97;
        bool on = row == F_COPY && col == i;
        if (on) btnKey = KEY_A;
        float d = button(x, 186, 92, 20, 7, on ? SUN : CARD, on ? HOT : CARD_E);
        textFit(F13, x + d + 46, 187 + d, C, on ? HOT : INK, T(i == 2 ? TX_BO_TITULO : i ? TX_BO_RECUPERAR : TX_AJ_COPIAR_AHORA), 88);
        if (press(on ? KEY_A : 0, tap(x, 182, 92, 27))) { col = i; a = act(i == 2 ? AJ_BORRAR : i ? AJ_VER_COPIAS : AJ_COPIAR, 0, 0); cue(SFX_OK, 1); }
    }
    u32 k = in.down | footer((Hint[]){{"B", T(TX_ATRAS), KEY_B}, {"X", T(TX_TM_TEMA), KEY_X}}, 2);
    if (k & KEY_B) { a = act(AJ_ATRAS, 0, 0); cue(SFX_BACK, 1); }
    else if (k & KEY_X) { a = act(AJ_TEMA, 0, 0); cue(SFX_OK, 1); }
    return a;
}

// ---------- Borrar datos ----------
enum { HOLD_MS = 2000 };
static int what;            // 0, los entrenos; 1, todo
static u64 since;           // desde cuando se mantiene pulsado; 0, no
static bool byPen;
void pEraseEnter(void) { what = 0; since = 0; }
void pEraseTop(const EraseView *v) {
    char b[260];
    headBar(NULL, T(TX_BO_TITULO), NULL, 0);
    card(12, 36, 374, 112, 9, 4, BOARD, CARD_E);
    text(F20, 26, 40, L, HOT, T(what ? TX_BO_CERO : TX_BO_ENTRENOS));
    if (what) snprintf(b, sizeof b, "%s", T(TX_BO_CERO_QUE)); else snprintf(b, sizeof b, T(TX_BO_ENTRENOS_QUE), v->who);
    textWrap(F16, 26, 68, L, INK, b, 346, 18);
    if (!what) textf(F13, 26, 126, L, SOFT, TN(TX_BO_SERIES, v->sets), v->sets);
    card(12, 160, 374, 60, 9, 4, CARD, CARD_E);
    textWrap(F16, 26, 170, L, INK, T(TX_BO_COPIA), 346, 18);
}
Act pEraseBottom(const EraseView *v) {
    if (v->working) {
        const char *s = T(TX_BO_HACIENDO);
        card(20, 56, 278, 96, 12, 4, WHITE, CARD_E);
        textWrap(F16, 160, 104 - textLines(F16, s, 250) * 9.0f, C, INK, s, 250, 18);
        return (Act){0};
    }
    Act a = {0};
    int to = what;
    if (!since && (in.down & (KEY_UP | KEY_DOWN))) to = in.down & KEY_DOWN ? 1 : 0;
    for (int i = 0; i < 2; i++) {
        float y = 14 + i * 56, d = button(20, y, 278, 46, 12, i == what ? SUN : CARD, i == what ? HOT : CARD_E);
        textFit(F20, 159 + d, y + 9 + d, C, i == what ? HOT : INK, T(i ? TX_BO_CERO : TX_BO_ENTRENOS), 262);
        if (tap(20, y, 278, 50)) to = i;
    }
    if (to != what) { what = to; since = 0; cue(SFX_PICK, 1); } else if (!since && (in.down & (KEY_UP | KEY_DOWN))) cue(SFX_EDGE, 1);
    // Mantener: la barra se llena. Al soltar o salirse, vuelve a cero.
    bool pen = tap(20, 140, 278, 54), key = in.down & KEY_A;
    if (pen || key) { since = osGetTime(); byPen = pen; cue(SFX_PICK, 0.8f); }
    if (since && !(byPen ? in.touching && hit(20, 140, 278, 54) : (in.held & KEY_A) != 0)) { since = 0; cue(SFX_BACK, 1); }
    u64 ms = since ? osGetTime() - since : 0; // si el reloj se atrasa saldria enorme
    if (ms > HOLD_MS + 1000) { since = 0; ms = 0; }
    float t = clamp01(ms / (float)HOLD_MS);
    outline(20, 140, 278, 50, 16, 2, HOT, WHITE);
    if (t > 0.02f) rrect(23, 143, fmaxf(28, 272 * t), 44, 13, CORAL);
    keyText(F20, 159, 151, t > 0.5f ? INK : HOT, T(TX_BO_MANTEN), "A", false);
    if (since) animate();
    if (t >= 1) { since = 0; a = act(what ? BO_CERO : BO_ENTRENOS, 0, 0); cue(SFX_OK, 0.8f); }
    if (press(KEY_B, footer((Hint[]){{"B", T(TX_CANCELAR), KEY_B}}, 1)) && !a.what && !since) { a = act(BO_ATRAS, 0, 0); cue(SFX_BACK, 1); }
    return a;
}

// ---------- Recuperar datos ----------
enum { SHOWN = 4 };
static int sel, from, btn;  // copia elegida, la primera que se ve y el boton elegido
static bool asking;         // ¿Empezar de cero?
void pRestoreEnter(int at) { sel = at; from = btn = 0; asking = false; }
static bool choosing(const RestoreView *r) { return r->state == RC_ELEGIR || r->state == RC_PERDIDAS; }
static bool newer(const RestoreView *r) { return sel < r->n && r->copies[sel].format > FORMAT; }

static const char *restoreSays(const RestoreView *r) {
    switch (r->state) {
    case RC_PERDIDAS: return T(TX_COPIA_COLUMNAS_PERDIDAS);
    case RC_TRABAJANDO: return T(TX_COPIA_RECUPERANDO);
    case RC_HECHO: return T(TX_COPIA_RECUPERADA);
    case RC_FALLO: return T(TX_COPIA_FALLO);
    case RC_MAS_NUEVA: return T(TX_COPIA_MAS_NUEVA);
    default: return newer(r) ? T(TX_COPIA_MAS_NUEVA) : sel < r->n && r->copies[sel].wiped ? T(TX_COPIA_ANTES_BORRAR) : T(r->n ? TX_COPIA_ENCONTRADA : TX_AJ_COPIA_NUNCA);
    }
}
void pRestoreTop(const RestoreView *r) {
    headBar(NULL, T(TX_AJ_RECUPERAR), NULL, 0);
    card(12, 38, 246, 98, 9, 4, BOARD, CARD_E);
    if (sel < r->n) { // lo que trae la copia elegida
        const CopyInfo *c = &r->copies[sel];
        char b[64];
        snprintf(b, sizeof b, T(TX_COPIA_FECHA), r->date[sel]);
        bool big = textW(F20, b) <= 230;
        textFit(big ? F20 : F16, 135, big ? 43 : 47, C, HOT, b, 230);
        rect(28, 71, 214, 1.5f, SOFT);
        textf(F20, 135, 76, C, INK, TN(TX_COPIA_PERFILES, c->profiles), c->profiles);
        textf(F20, 135, 103, C, INK, TN(TX_COPIA_SERIES, c->sets), c->sets);
    } else text(F20, 135, 74, C, SOFT, T(TX_AJ_COPIA_NUNCA));
    mascot(264, 62);
    // el texto sale entero de golpe: al recuperar, la app se para y no podria escribirlo letra a letra
    rrect(15, 153, 246, 66, 9, SHADOW);
    tri(256, 159, 256, 177, 273, 159, CARD_E);
    outline(12, 150, 246, 66, 9, 2, CARD_E, CARD);
    tri(255, 161, 255, 173, 268, 161, CARD);
    const char *s = restoreSays(r);
    textWrap(F16, 23, 183 - textLines(F16, s, 226) * 9.0f - 1, L, INK, s, 226, 18);
}

static Act restoreAsk(void) {
    const char *s = T(TX_COPIA_DE_CERO_SEGURO);
    card(20, 30, 278, 150, 12, 4, WHITE, HOT);
    textWrap(F16, 160, 78 - textLines(F16, s, 250) * 9.0f, C, INK, s, 250, 18);
    if (in.down & (KEY_LEFT | KEY_RIGHT)) { int b = in.down & KEY_RIGHT ? 1 : 0; cue(b == btn ? SFX_EDGE : SFX_MOVE, 1); btn = b; }
    Act a = {0};
    for (int i = 0; i < 2; i++) {
        float x = 30 + i * 133;
        bool on = btn == i;
        if (on) { btnKey = KEY_A; }
        float d = button(x, 124, 125, 40, 16, i ? on ? HOT : CARD : on ? LEAF : CARD, i ? HOT : on ? LEAF_E : CARD_E);
        textFit(F16, x + d + 62, 133 + d, C, on ? WHITE : INK, T(i ? TX_COPIA_DE_CERO : TX_CANCELAR), 116);
        if (press(on ? KEY_A : 0, tap(x, 124, 125, 40))) {
            asking = false; btn = 0;
            if (i) a = act(RC_DE_CERO, 0, 0);
            cue(i ? SFX_OK : SFX_BACK, 1);
        }
    }
    if (press(KEY_B, footer((Hint[]){{"B", T(TX_CANCELAR), KEY_B}}, 1)) && asking) { asking = false; btn = 0; cue(SFX_BACK, 1); }
    return a;
}
Act pRestoreBottom(const RestoreView *r) {
    if (!choosing(r)) {
        if (r->state == RC_TRABAJANDO) { // un solo dibujo, y la app se para
            const char *s = restoreSays(r);
            card(20, 56, 278, 96, 12, 4, WHITE, CARD_E);
            textWrap(F16, 160, 104 - textLines(F16, s, 250) * 9.0f, C, INK, s, 250, 18);
            return (Act){0};
        }
        btnKey = KEY_A; // el resultado lo cuenta el entrenador, arriba
        float d = button(60, 78, 198, 52, 24, LEAF, LEAF_E);
        keyText(F20, 159 + d, 90 + d, WHITE, T(TX_SIGUIENTE_A), "A", true);
        if (press(KEY_A, tap(60, 78, 198, 52))) { cue(SFX_OK, 1); return act(RC_SEGUIR, 0, 0); }
        return (Act){0};
    }
    if (asking) return restoreAsk();
    Act a = {0};
    if (sel >= r->n) sel = r->n ? r->n - 1 : 0;
    // las copias; con lista larga, la ventana sigue a la elegida
    int n = r->n, was = sel, rows = n < SHOWN ? n : SHOWN, stop = n + (r->first ? 1 : 0); // al final de la lista, «Empezar de cero»
    int cur = btn ? n : sel;
    if (in.rep & (KEY_UP | KEY_DOWN)) {
        int to = cur + (in.rep & KEY_DOWN ? 1 : -1);
        if (to < 0 || to >= stop) { if (in.down & (KEY_UP | KEY_DOWN)) cue(SFX_EDGE, 1); }
        else { btn = to == n; if (!btn) sel = to; cue(SFX_MOVE, 1); }
        if (sel == from && from) from--; // se ve siempre la copia siguiente
        if (sel == from + SHOWN - 1 && sel < n - 1) from++;
    }
    if (sel < from) from = sel;
    if (sel >= from + SHOWN) from = sel - SHOWN + 1;
    float h = n == 1 ? 44 : 27, y0 = n == 1 ? 40 : 6 + (SHOWN - rows) * 14;
    if (!n) { card(40, 40, 240, 60, 12, 4, WHITE, CARD_E); text(F16, 160, 60, C, SOFT, T(TX_AJ_COPIA_NUNCA)); }
    for (int i = from; i < from + rows; i++) {
        const CopyInfo *c = &r->copies[i];
        float y = y0 + (i - from) * 30;
        bool s = i == sel, dim = c->format > FORMAT;
        char b[32];
        card(16, y, n > SHOWN ? 274 : 286, h, 8, 2, s ? SUN : CARD, s ? HOT : CARD_E);
        const char *end = strrchr(c->path, '/');
        const char *kind = end && !strcmp(end + 1, "datos.zip") ? T(TX_COPIA_DE_ULTIMA) : c->monthly ? T(TX_COPIA_DE_MES) : c->wiped ? T(TX_COPIA_DE_BORRAR) : c->before ? T(TX_COPIA_DE_ANTES) : "";
        textFit(F16, 28, y + h / 2 - 11, L, dim ? SOFT : INK, r->date[i], 160);
        snprintf(b, sizeof b, TN(TX_COPIA_SERIES, c->sets), c->sets);
        float x = 36 + textW(F16, r->date[i]);
        textFit(F13, x, y + h / 2 - 8, L, SOFT, kind, (n > SHOWN ? 272 : 284) - textW(F16, b) - x);
        text(F16, n > SHOWN ? 280 : 292, y + h / 2 - 11, R, s ? HOT : SOFT, b);
        if (tap(16, y, 286, h + 2)) { sel = i; btn = 0; if (sel != was) cue(SFX_PICK, 1); }
    }
    if (n > SHOWN) {
        float k = 117.0f * SHOWN / n;
        rrect(298, 6, 8, 117, 4, TRACK);
        rrect(298, 6 + (117 - k) * from / (n - SHOWN), 8, k, 4, SUN_E);
    }
    if (n) {
        bool ok = !newer(r), on = ok && !btn;
        float d = on ? confirmButton(true, 30, 130, 258, 40, 18, LEAF, LEAF_E) : ok ? button(30, 130, 258, 40, 18, LEAF, LEAF_E) : confirmButton(false, 30, 130, 258, 40, 18, LEAF, LEAF_E);
        if (on) keyText(F20, 159 + d, 136 + d, WHITE, T(TX_COPIA_RECUPERAR), "A", true); else textFit(F20, 159 + d, 136 + d, C, ok ? WHITE : SOFT, T(TX_COPIA_RECUPERAR), 240);
        if (press(!btn ? KEY_A : 0, tap(30, 130, 258, 40))) {
            if (ok) { a = act(RC_RECUPERAR, sel, 0); cue(SFX_OK, 1); } else cue(SFX_ERROR, 1);
        }
    }
    if (r->first) {
        bool on = btn || !n;
        if (on) btnKey = KEY_A;
        float d = button(60, 178, 198, 28, 13, on ? SUN : CARD, on ? HOT : CARD_E);
        textFit(F16, 159 + d, 181 + d, C, on ? HOT : INK, T(TX_COPIA_DE_CERO), 186);
        if (press(on ? KEY_A : 0, tap(60, 176, 198, 32)) && !a.what) { asking = true; btn = 0; cue(SFX_OK, 1); }
    }
    u32 k = r->first ? footer((Hint[]){{"A", "", KEY_A}}, 0) : footer((Hint[]){{"B", T(TX_ATRAS), KEY_B}}, 1);
    if (!r->first && press(KEY_B, k & KEY_B)) { a = act(RC_ATRAS, 0, 0); cue(SFX_BACK, 1); }
    return a;
}
