// La ficha de un ejercicio. Ver rutinas.h.
#include "rutinas.h"
#include "ui.h"
#include "iso.h"
static bool isoOn, flat; // la ficha ensena la vista isometrica; flat: con X se ha pasado a la normal
void artPlay(const char *code, float x, float y, const ArtLoad *l, int reps) {
    static const char *who;
    static int from, seen;
    if (!code) { who = NULL; return; }
    if (who != code || tick - seen > 90) { who = code; from = tick; }
    seen = tick;
    int f = tick - from, en = artEnter(code), n = artFrames(code);
    if (artMoves(code) && (!reps || f < en + n * reps)) moving = true; else f = en + n - 1;
    (isoOn && isoHas(code) ? isoDraw : artDraw)(code, x, y, l, f < en ? f : en + (f - en) % n);
}

static const char *LG(const char *const s[NLANG]) { return s[lang]; }
static int page;
void pCardEnter(void) { page = 0; flat = false; artPlay(NULL, 0, 0, NULL, 0); }
// El texto de la ficha empieza por mayuscula, y aqui va detras de dos puntos.
static void after(char *b, size_t n, Text t, const char *s) {
    char q[200];
    snprintf(q, sizeof q, "%s", s);
    if (q[0] >= 'A' && q[0] <= 'Z') q[0] += 32;
    else if ((u8)q[0] == 0xC3 && (u8)q[1] >= 0x80 && (u8)q[1] <= 0x9E) q[1] += 32;
    snprintf(b, n, T(t), q);
}
void pCardTop(const CardView *v) {
    const Card *c = v->card;
    char b[240];
    headBar(NULL, LG(c->name), NULL, 0);
    card(12, 34, 232, 104, 9, 4, BOARD, CARD_E);
    isoOn = !flat;
    if (v->art[0]) artPlay(v->art, 18, 40, NULL, 3);
    isoOn = false;
    card(254, 34, 132, 104, 9, 4, CARD, CARD_E);
    artBody(262, 40, 1.12f, 1u << c->muscle, false); artBody(322, 40, 1.12f, 1u << c->muscle, true);
    card(12, 148, 374, 76, 9, 4, CARD, CARD_E);
    if (page == 0) { textWrap(F16, 26, 154, L, INK, LG(c->about), 346, 19); textFit(F13, 26, 203, L, HOT, LG(c->level), 340); }
    else { after(b, sizeof b, TX_FI_EVITA, LG(c->avoid)); textWrap(F16, 26, 154, L, HOT, b, 346, 19); }
}
Act pCardBottom(const CardView *v) {
    Act a = {0};
    const Card *c = v->card;
    char b[2][240];
    int to = page;
    if (pick(9, 5, 148, page == 0, T(TX_FI_COMO))) to = 0;
    if (pick(163, 5, 148, page == 1, T(TX_FI_TRABAJA))) to = 1;
    if (in.down & (KEY_LEFT | KEY_L)) to = 0;
    if (in.down & (KEY_RIGHT | KEY_R)) to = 1;
    if (to != page) { page = to; cue(SFX_MOVE, 1); } else if (in.down & (KEY_LEFT | KEY_RIGHT | KEY_L | KEY_R)) cue(SFX_EDGE, 1);
    float end = v->pick ? 168 : 207;
    card(9, 35, 300, end - 38, 9, 3, CARD, CARD_E);
    if (page == 0) {
        int f = F16, n = 0;
        for (int i = 0; i < 3; i++) n += textLines(F16, LG(c->step[i]), 252);
        if (n * 17 + 18 > end - 44) { f = F13; n = 0; for (int i = 0; i < 3; i++) n += textLines(F13, LG(c->step[i]), 252); }
        float lh = f == F16 ? 17 : 15, gap = fminf(16, (end - 46 - n * lh) / 3), y = 39 + gap / 2;
        for (int i = 0; i < 3; i++) {
            disc(27, y + lh / 2 + 1, 9, HOT); textf(F13, 27, y + lh / 2 - 7, C, WHITE, "%d", i + 1);
            y += textWrap(f, 44, y, L, INK, LG(c->step[i]), 252, lh) * lh + gap;
        }
    } else {
        after(b[0], sizeof b[0], TX_FI_MUSCULOS, LG(c->main)); after(b[1], sizeof b[1], TX_FI_TAMBIEN, LG(c->others));
        float y = 46;
        y += textWrap(F20, 22, y, L, HOT, b[0], 276, 23) * 23 + 10;
        textWrap(F16, 22, y, L, INK, b[1], 276, 19);
    }
    if (v->pick) {
        btnKey = KEY_A;
        float d = button(30, 175, 258, 32, 14, LEAF, LEAF_E);
        text(F20, 159 + d, 179 + d, C, WHITE, T(TX_FI_ELEGIR));
        if (tap(26, 172, 266, 40) || (in.down & KEY_A)) { a.what = FI_ELEGIR; cue(SFX_OK, 1); }
    }
    Hint hs[3] = {{"B", T(TX_ATRAS), KEY_B}};
    int nh = 1;
    if (isoHas(v->art)) hs[nh++] = (Hint){"X", T(TX_FI_VISTA), KEY_X};
    if (v->more) hs[nh++] = (Hint){"Y", T(TX_BK_OTRO), KEY_Y};
    u32 k = in.down | footer(hs, nh);
    if (v->more && (k & KEY_Y)) { cue(SFX_PAGE, 1); return (Act){FI_OTRO, 0, 0}; }
    if ((k & KEY_X) && isoHas(v->art)) { flat = !flat; cue(SFX_PAGE, 1); animate(); }
    if ((k & KEY_B) && !a.what) { a.what = FI_ATRAS; cue(SFX_BACK, 1); }
    return a;
}
