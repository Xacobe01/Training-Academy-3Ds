// El Arcade y lo comun a todos los juegos: explicacion, cuenta atras, pausa y resultado. Ver juego.h.
#include <math.h>
#include "juego.h"
#include "personaje.h"
#include "ui.h"
static u32 kindC(int k) { return plateC((const u8[]){0, 4, 2, 3}[k]); }
static u32 kindE(int k) { return plateE((const u8[]){0, 4, 2, 3}[k]); }
static const Text KIND[] = {TX_MJ_FUERZA, TX_MJ_CABEZA, TX_MJ_QUIZ, TX_MJ_RITMO};
void star(float x, float y, float z, bool on) {
    C2D_ImageTint t;
    C2D_PlainImageTint(&t, C2D_Color32(40, 20, 24, 255), on ? 0 : 0.62f);
    C2D_DrawImageAtRotated(C2D_SpriteSheetGetImage(sheet, STAR), x, y, 0, 0, &t, z, z);
}
// La medalla de un juego, con sus puntos. m: 0 sin medalla, 1 bronce, 2 plata, 3 oro.
void award(float cx, float cy, int m, int points, float z) {
    u32 in_ = m ? rankC(m - 1) : TRACK, ed = m ? rankE(m - 1) : SOFT;
    if (m) for (int s = -1; s <= 1; s += 2) tri3(cx + s * 4 * z, cy + 14 * z, HOT, cx + s * 26 * z, cy + 16 * z, HOT, cx + s * 18 * z, cy + 43 * z, SUN_E);
    disc(cx, cy, 33 * z, INK); disc(cx, cy, 31 * z, ed); disc(cx, cy, 26 * z, in_);
    if (z < 1.05f) textf(points > 99 ? F20 : F28, cx, cy - (points > 99 ? 15 : 20), C, INK, "%d", points);
}
void misses(int n, int of) { for (int i = 0; i < of; i++) { float x = 380 - (of - 1 - i) * 21; disc(x, 43, 8.5f, INK); disc(x, 43, 6.5f, i < n ? HOT : CARD); } } // lleno es siempre un fallo
static void arrowTo(float cx, float cy, float s, u32 c) { tri(cx - s, cy - 8, cx - s, cy + 8, cx + s, cy, c); }

// ---------- ARCADE ----------
enum { COLS = 3, PAGE = 9 };
static int at, page;
static float px; // las paginas se deslizan
static float dragX;
static bool dragging;
static int fromX;
#define CELLS (nGames + 1) // la ultima casilla es la fiesta
static int pages(void) { return (CELLS + PAGE - 1) / PAGE; }
void pArcadeEnter(int sel) { at = sel < 0 || sel >= CELLS ? 0 : sel; page = at / PAGE; px = page * 320; dragX = 0; dragging = false; }
void pArcadeTop(const ArcadeView *v) {
    char b[48];
    snprintf(b, sizeof b, TN(TX_MJ_MEDALLAS, v->medals), v->medals);
    headBar(NULL, T(TX_MINIJUEGOS), b, HB_WHO);
    if (at == nGames) { // la fiesta
        card(12, 34, 248, 126, 10, 4, BOARD, CARD_E);
        text(F16, 26, 40, L, HOT, T(TX_FT_CLASE));
        text(F28, 26, 56, L, INK, T(TX_FT_FIESTA));
        textWrap(F16, 26, 92, L, INK, T(TX_FT_COMO), 224, 17);
        const Who other = whoStart(2);
        whoDraw(&other, FA_WIN, 362, 206, 0.8f, sa + 20);
        whoDraw(&whoNow, FA_WIN, 306, 208, 0.95f, sa);
        animate();
        return;
    }
    const Game *g = games[at];
    int best = v->best[at].best;
    card(12, 34, 248, 126, 10, 4, BOARD, CARD_E);
    text(F16, 26, 40, L, kindE(g->kind), T(KIND[g->kind]));
    textFit(textW(F28, T(g->name)) > 222 ? F20 : F28, 26, textW(F28, T(g->name)) > 222 ? 62 : 56, L, INK, T(g->name), 222);
    textWrap(F16, 26, 92, L, INK, T(g->how), 224, 17);
    card(12, 170, 248, 40, 9, 3, CARD, CARD_E);
    for (int i = 0; i < 3; i++) star(32 + i * 22, 190, 0.75f, i < v->best[at].medal);
    if (best < 0) snprintf(b, sizeof b, "%s", T(TX_MJ_SIN_JUGAR)); else snprintf(b, sizeof b, T(TX_MJ_RECORD), best);
    text(F16, 248, 180, R, best < 0 ? SOFT : HOT, b);
    snprintf(b, sizeof b, T(TX_MJ_DURA), gameSecs(g, g->maxSecs));
    text(F13, 136, 216, C, INK, b);
    whoDraw(&whoNow, sa % 300 < 80 ? FA_WIN : FA_CALM, 330, 206, 1, sa % 300); // quien va a jugar
    animate();
}
static void cell(int i, float x, float y, const GameBest *b) {
    const Game *g = games[i];
    const char *n = T(g->name);
    float d = card(x, y, 94, 58, 8, 3, kindC(g->kind), kindE(g->kind));
    int f = textLines(F16, n, 84) > 2 ? F13 : F16, l = textLines(f, n, 84);
    textWrap(f, x + 47 + d, y + d + (l > 1 ? 2 : 10), C, WHITE, n, 84, f == F16 ? 16 : 14);
    for (int k = 0; k < 3; k++) star(x + 27 + k * 20 + d, y + 46 + d, 0.58f, k < b->medal);
}
static void party(float x, float y) {
    float d = card(x, y, 94, 58, 8, 3, SUN, SUN_E);
    text(F20, x + 47 + d, y + 6 + d, C, HOT, T(TX_FT_FIESTA));
    for (int i = 0; i < 4; i++) { float cx = x + 20 + i * 18 + d, cy = y + 43 + d; disc(cx, cy, 7, INK); disc(cx, cy, 5.5f, plateC(i)); }
}
Act pArcadeBottom(const ArcadeView *v) {
    int was = at, pg = pages(), touched = -1;
    bool go = false;
    if (page * 320 != px) { px += (page * 320 - px) * 0.3f; if (fabsf(page * 320 - px) < 1) px = page * 320; else moving = true; }
    float ox = -px + dragX;
    for (int p = 0; p < pg; p++) {
        if (fabsf(p * 320 + ox) >= 320) continue;
        for (int k = 0; k < PAGE && p * PAGE + k < CELLS; k++) {
            int i = p * PAGE + k;
            float x = 10 + k % COLS * 102 + p * 320 + ox, y = 7 + k / COLS * 65;
            if (i == at) { if (!dragX && px == page * 320) focus(x - 4, y - 4, 102, 66, 12); btnKey = KEY_A; }
            if (i == nGames) party(x, y); else cell(i, x, y, &v->best[i]);
        }
    }
    btnKey = 0;
    if (pg > 1) for (int p = 0; p < pg; p++) disc(160 + (p - (pg - 1) / 2.0f) * 14, 206, p == page ? 4 : 3, p == page ? HOT : CARD_E);
    float e = pg * 7 + 8; // al lado, hacia donde hay mas; tambien se toca
    if (page + 1 < pg) tri(160 + e, 200, 160 + e, 212, 160 + e + 8, 206, HOT);
    if (pg > 1 && page > 0) tri(160 - e, 200, 160 - e, 212, 160 - e - 8, 206, HOT);
    if (in.tap && in.y < 213) { dragging = true; fromX = in.x; dragX = 0; }
    if (dragging && in.touching) { // con el lapiz se pasa de pagina arrastrando
        float d = in.x - fromX;
        if (pg > 1 && (fabsf(d) > 6 || dragX)) { dragX = (page == 0 && d > 0) || (page == pg - 1 && d < 0) ? d * 0.3f : d; if (!dragX) dragX = 0.1f; }
        moving = true;
    } else if (dragging) {
        dragging = false;
        if (dragX) {
            int to = page + (dragX < -50) - (dragX > 50);
            if (to < 0 || to >= pg) to = page;
            px -= dragX; dragX = 0;
            if (to != page) { page = to; at = page * PAGE; cue(SFX_PAGE, 1); return (Act){0}; }
        } else if (pg > 1 && in.y >= 199 && in.x > 110 && in.x < 210) {
            int to = page + (in.x >= 160 ? 1 : -1);
            if (to >= 0 && to < pg) { page = to; at = page * PAGE; cue(SFX_PAGE, 1); }
            return (Act){0};
        } else for (int k = 0; k < PAGE && page * PAGE + k < CELLS; k++) {
            float x = 10 + k % COLS * 102, y = 7 + k / COLS * 65;
            if (in.x >= x - 4 && in.x < x + 98 && in.y >= y - 4 && in.y < y + 62) touched = page * PAGE + k;
        }
        moving = true;
    }
    if (touched >= 0) { if (touched == at) go = true; else { at = touched; cue(SFX_MOVE, 1); return (Act){0}; } }
    if (in.rep & KEY_RIGHT) { if (at % COLS == COLS - 1 && at / PAGE + 1 < pg) { at = (at / PAGE + 1) * PAGE + at % PAGE - (COLS - 1); if (at >= CELLS) at = CELLS - 1; } else if (at + 1 < CELLS && at % COLS < COLS - 1) at++; }
    if (in.rep & KEY_LEFT) { if (at % COLS) at--; else if (at / PAGE) at = at - PAGE + COLS - 1; }
    if ((in.rep & KEY_DOWN) && at % PAGE + COLS < PAGE && at + COLS < CELLS) at += COLS;
    if ((in.rep & KEY_UP) && at % PAGE >= COLS) at -= COLS;
    if (in.down & (KEY_L | KEY_R) && pg > 1) { int p = at / PAGE + (in.down & KEY_R ? 1 : -1); if (p >= 0 && p < pg) at = p * PAGE; }
    int now = at / PAGE;
    if (at != was) { cue(now != page ? SFX_PAGE : SFX_MOVE, 1); page = now; moving = true; }
    else if (in.down & (KEY_LEFT | KEY_RIGHT | KEY_UP | KEY_DOWN | KEY_L | KEY_R)) cue(SFX_EDGE, 1);
    u32 q = in.down | footer((Hint[]){{"A", T(TX_FI_ELEGIR), KEY_A}, {"X", T(TX_EX_EXAMEN), KEY_X}, {"Y", T(TX_WH_BOTON), KEY_Y}, {"B", T(TX_ATRAS), KEY_B}}, 4);
    if (q & KEY_Y) { cue(SFX_OK, 1); return (Act){AR_PERSONAJE, 0, 0}; }
    if (q & KEY_X) { cue(SFX_OK, 1); return (Act){AR_EXAMEN, 0, 0}; }
    if (q & KEY_B) { cue(SFX_BACK, 1); return (Act){AR_ATRAS, 0, 0}; }
    if (go || (q & KEY_A)) { cue(SFX_OK, 1); return (Act){at == nGames ? AR_FIESTA : AR_JUGAR, at, 0}; }
    return (Act){0};
}

// ---------- GAME ----------
void gameHead(int secs, const char *name, const char *right) {
    char b[12];
    headBar(NULL, name, right, 0);
    if (secs < 0) secs = 0;
    bool hurry = secs <= 10;
    snprintf(b, sizeof b, "%d:%02d", secs / 60, secs % 60);
    float up = hurry && secs ? 1.5f * fabsf(sinf(tick * 0.1f)) : 0;
    C2D_ViewReset();
    outline(8, 2 - up, 68, 21, 10.5f, 1.5f, hurry ? HOT : INK, WHITE);
    disc(20, 12.5f - up, 7, INK); disc(20, 12.5f - up, 5.5f, hurry ? HOT : SUN);
    float a = tick * 0.105f;
    line(20, 12.5f - up, 20 + 4 * sinf(a), 12.5f - up - 4 * cosf(a), 1.5f, INK);
    text(F16, 31, 2.5f - up, L, hurry ? HOT : INK, b);
    bodyView();
}
void gameSay(const char *s, u32 color, int age) {
    float w = textW(F20, s) + 34, y = 214 + 26 * (1 - back(clamp01(age / 9.0f)));
    outline(200 - w / 2, y, w, 25, 12, 2, WHITE, color);
    text(F20, 200, y - 1, C, WHITE, s);
}
void gameFoot(const char *key, const char *label) {
    Hint h[2] = {{key, label, 0}, {"START", T(TX_MJ_PAUSA_BOTON), KEY_START}};
    if (footer(key ? h : h + 1, key ? 2 : 1) & KEY_START) gamePause();
}
static void shade(float w) { C2D_ViewReset(); rect(0, 0, w, 240, C2D_Color32(92, 40, 46, 120)); bodyView(); }
void pGameTop(const GameView *v) {
    static GameStep was; // el paso de la ultima vez: un cuadro de la consola puede ser varios del juego
    bool in_ = was != v->step;
    was = v->step;
    const Game *g = v->g;
    char b[64];
    if (v->step == GS_COUNT) {
        int n = v->age / 60, t = v->age % 60;
        if (n > 2) n = 2;
        shade(400);
        float z = t < 10 ? 2.1f - 1.2f * t / 10 : t < 18 ? 0.9f + 0.1f * (t - 10) / 8 : t > 51 ? (60 - t) / 9.0f : 1;
        C2D_DrawImageAtRotated(C2D_SpriteSheetGetImage(sheet, N_3 + n), 200, 128, 0, n & 1 ? 0.06f : -0.06f, NULL, z, z);
        animate();
        return;
    }
    headBar(NULL, T(v->step == GS_PAUSE ? TX_MJ_PAUSA : g->name), NULL, 0);
    if (v->step == GS_INTRO) {
        float d = 14 * (1 - back(clamp01(v->age / 14.0f)));
        if (v->age < 14) moving = true;
        card(12, 34 + d, 248, 126, 10, 4, BOARD, CARD_E);
        text(F16, 26, 40 + d, L, kindE(g->kind), T(KIND[g->kind]));
        int f = textLines(F20, T(g->how), 224) > 3 ? F16 : F20;
        textWrap(f, 26, 62 + d, L, INK, T(g->how), 224, f == F20 ? 23 : 18);
        card(12, 170, 248, 40, 9, 3, CARD, CARD_E);
        snprintf(b, sizeof b, T(TX_MJ_DURA), v->secs); text(F16, 24, 180, L, INK, b);
        if (v->was.best < 0) snprintf(b, sizeof b, "%s", T(TX_MJ_SIN_JUGAR)); else snprintf(b, sizeof b, T(TX_MJ_RECORD), v->was.best);
        text(F16, 248, 180, R, v->was.best < 0 ? SOFT : HOT, b);
        rrect(292, 204, 78, 8, 4, SHADOW);
        sprite(tick % 223 < 7 ? M_BLINK : v->age / 9 % 2 && v->age < 90 ? M_POINTT : M_POINT, 264, 72);
        animate();
    } else if (v->step == GS_PAUSE) {
        card(12, 60, 248, 96, 10, 4, BOARD, CARD_E);
        bool big_ = textW(F28, T(g->name)) <= 212;
        textFit(big_ ? F28 : F20, 136, big_ ? 74 : 79, C, INK, T(g->name), 224);
        rrect(120, 116, 10, 28, 3, HOT); rrect(142, 116, 10, 28, 3, HOT);
        rrect(292, 204, 78, 8, 4, SHADOW);
        sprite(tick % 223 < 7 ? M_BLINK : M_A, 264, 72);
        animate();
    } else if (v->step == GS_RESULT) {
        int m = v->out.medal, t = v->age;
        float up = ease(clamp01((t - 6) / 40.0f)), fall = clamp01((t - 48) / 12.0f);
        if (in_) speak(SAY_QUOTE, "%s", T(m == 3 ? TX_MJ_DI_ORO : m == 2 ? TX_MJ_DI_PLATA : m ? TX_MJ_DI_BRONCE : TX_MJ_DI_NADA));
        card(12, 34, 246, 104, 10, 4, BOARD, CARD_E);
        int n = lroundf(v->out.points * up);
        snprintf(b, sizeof b, TN(TX_MJ_PUNTOS, n), n);
        textFit(textW(F28, b) > 142 ? F20 : F28, 108, 42, L, INK, b, 142);
        if (t > 60) {
            if (v->record) {
                float w = textW(F20, T(TX_MJ_NUEVO_RECORD)) + 24, z = back(clamp01((t - 60) / 14.0f));
                rrect(108, 78 + 6 * (1 - z), w, 25, 12, HOT); text(F20, 108 + w / 2, 77 + 6 * (1 - z), C, WHITE, T(TX_MJ_NUEVO_RECORD));
                snprintf(b, sizeof b, T(TX_MJ_ANTES), v->was.best); text(F16, 110, 108, L, SOFT, b);
            } else if (!v->first && v->was.best > 0) { snprintf(b, sizeof b, T(TX_MJ_RECORD), v->was.best); text(F16, 110, 82, L, HOT, b); }
            for (int i = 0; i < 3 && !v->record; i++) star(118 + i * 24, 120, 0.8f, i < m);
        }
        if (fall > 0) award(60, 78, m, v->out.points, 1 + 0.9f * (1 - ease(fall)));
        else disc(60, 78, 33, C2D_Color32(92, 40, 46, 40));
        if (m == 3) mascotReact(264, 62, true, t < 132 ? t % 66 : t); else mascot(264, 62); // con oro lo celebra desde el principio
        bubble();
        animate();
    }
}
static bool big(float y, float h, const char *s, bool sel, u32 key, bool on) {
    if (sel) focus(26, y - 4, 268, h + 8, 20);
    if (key) btnKey = key;
    float d = confirmButton(on, 30, y, 260, h, 17, SUN, HOT);
    text(F28, 160 + d, y + h / 2 - 17 + d, C, on ? HOT : SOFT, s);
    btnKey = 0;
    return tap(28, y - 2, 264, h + 5);
}
static bool small(float x, float y, float w, const char *s, bool sel) {
    if (sel) focus(x - 4, y - 4, w + 8, 38, 13);
    if (sel) btnKey = KEY_A;
    float d = button(x, y, w, 30, 10, CARD, CARD_E);
    textFit(F16, x + w / 2 + d, y + 6 + d, C, INK, s, w - 8);
    btnKey = 0;
    return tap(x - 2, y - 3, w + 4, 37);
}
static int pick_; // 0 el boton grande; 1 y 2, los de abajo
Act pGameBottom(const GameView *v) {
    static GameStep step;
    Act a = {0};
    if (v->step == GS_COUNT) {
        shade(320);
        float w = textW(F16, T(TX_MJ_EMPEZAR_YA)) + 40;
        float d = button(160 - w / 2, 174, w, 32, 14, CARD, CARD_E);
        text(F16, 160 + d, 181 + d, C, INK, T(TX_MJ_EMPEZAR_YA));
        step = v->step; pick_ = 0;
        if (tap(0, 0, 320, 213) || (in.down & (KEY_A | KEY_START))) { a.what = GA_EMPEZAR; }
        return a;
    }
    if (step != v->step) { step = v->step; pick_ = 0; }
    if (v->step == GS_INTRO) {
        bool go = big(56, 92, T(TX_MJ_JUGAR), true, KEY_A, true);
        if (v->noRoom || v->late || v->notYet) textWrap(F16, 160, 10, C, HOT, T(v->noRoom ? TX_MJ_SIN_SITIO : v->late ? TX_MJ_TARDE : v->g->notYet), 280, 18);
        int d = 0;
        if (v->rest) { // en el descanso se puede cambiar de juego
            for (int s = -1; s <= 1; s += 2) {
                float x = s < 0 ? 30 : 250, g = button(x, 164, 40, 34, 9, SKY, RGB(28, 84, 140));
                arrowTo(x + 20 + g, 181 + g, 6 * s, WHITE);
                if (tap(x - 6, 158, 52, 46)) d = s;
            }
            text(F16, 160, 172, C, INK, T(TX_MJ_OTRO_JUEGO));
            if (in.down & (KEY_LEFT | KEY_L)) d = -1;
            if (in.down & (KEY_RIGHT | KEY_R)) d = 1;
        }
        u32 q = in.down | footer((Hint[]){{"A", T(TX_FI_ELEGIR), KEY_A}, {"B", T(TX_MJ_SALIR), KEY_B}}, 2);
        if (d) { cue(SFX_PAGE, d > 0 ? 1.05f : 0.95f); return (Act){GA_OTRO, 0, d}; }
        if (q & KEY_B) { cue(SFX_BACK, 1); a.what = GA_SALIR; }
        else if (go || (q & (KEY_A | KEY_START))) { cue(SFX_OK, 1); a.what = GA_EMPEZAR; }
        return a;
    }
    bool pause = v->step == GS_PAUSE, calm = !pause && v->age < GAME_CALM;
    int was = pick_, hitB = -1;
    if (big(40, 84, T(pause ? TX_MJ_SEGUIR : TX_MJ_OTRA), pick_ == 0, pick_ ? 0 : KEY_A, !calm)) hitB = 0;
    bool two = pause || v->rest; // en el Arcade, «Otro juego» es volver a la lista: sobra «Salir»
    if (small(two ? 30 : 98, 150, 124, T(pause ? TX_MJ_OTRA : TX_MJ_OTRO_JUEGO), pick_ == 1)) hitB = 1;
    if (two && small(166, 150, 124, T(TX_MJ_SALIR), pick_ == 2)) hitB = 2;
    if ((in.rep & KEY_DOWN) && !pick_) pick_ = 1;
    if (in.rep & KEY_UP) pick_ = 0;
    if ((in.rep & KEY_RIGHT) && pick_ == 1 && two) pick_ = 2;
    if ((in.rep & KEY_LEFT) && pick_ == 2) pick_ = 1;
    if (pick_ != was) cue(SFX_MOVE, 1); else if (in.down & (KEY_UP | KEY_DOWN | KEY_LEFT | KEY_RIGHT)) cue(SFX_EDGE, 1);
    u32 q = in.down | footer((Hint[]){{"A", T(TX_FI_ELEGIR), KEY_A}, {"B", T(pause ? TX_MJ_SEGUIR : TX_MJ_SALIR), KEY_B}}, 2);
    if (calm) return a;
    if (q & KEY_A) hitB = pick_;
    if (pause && ((q & KEY_B) || (v->age > 1 && (q & KEY_START)))) hitB = 0; // el START que abre la pausa no la cierra
    if (!pause && (q & KEY_B)) hitB = 2;
    if (hitB < 0) return a;
    cue(hitB == 2 ? SFX_BACK : SFX_OK, 1);
    if (hitB == 0) a.what = pause ? GA_SEGUIR : GA_EMPEZAR;
    else if (hitB == 1) a.what = pause ? GA_EMPEZAR : v->rest ? GA_OTRO : GA_SALIR;
    else a.what = GA_SALIR;
    if (a.what == GA_OTRO) a.v = 1;
    return a;
}
