// Elegir tema: abajo la lista, cada uno con sus colores; arriba, su portada. No cambia nada hasta aceptar.
#include "ajustes.h"
#include "ui.h"

static int sel;
void pThemeEnter(int on) { sel = on; }
int pThemeLooking(void) { return sel; }

void pThemeTop(int on) {
    headBar(NULL, T(TX_TM_TITULO), NULL, 0);
    rrect(71, 37, 264, 162, 8, SHADOW);
    outline(68, 34, 264, 162, 8, 2, CARD_E, CARD);
    C2D_Image *im = themeSampleImg();
    if (im) C2D_DrawImageAt(*im, 72, 38, 0, NULL, 1, 1);
    outline(40, 202, 320, 30, 9, 2, CARD_E, CARD);
    textFit(F16, 200, 207, C, INK, T(THEMES[sel].about), 304);
}
Act pThemeBottom(int on) {
    Act a = {0};
    int cols = NTEMAS > 3 ? 2 : 1, to = sel, was = sel;
    float w = cols == 2 ? 143 : 294, h = cols == 2 ? 44 : 56;
    if (in.rep & (KEY_UP | KEY_DOWN | KEY_LEFT | KEY_RIGHT)) {
        int d = in.rep & KEY_DOWN ? cols : in.rep & KEY_UP ? -cols : cols == 1 ? 0 : in.rep & KEY_RIGHT ? (sel % cols < cols - 1 ? 1 : 0) : sel % cols ? -1 : 0;
        if (d && sel + d >= 0 && sel + d < NTEMAS) to = sel + d; else if (in.down) cue(SFX_EDGE, 1);
    }
    for (int i = 0; i < NTEMAS; i++) {
        const Theme *t = &THEMES[i];
        float x = 12 + i % cols * (w + 8), y = 8 + i / cols * (h + 6);
        bool me = i == sel;
        float d = button(x, y, w, h, 12, me ? t->sun : t->card, me ? HOT : t->cardE);
        textFit(cols == 2 ? F16 : F20, x + 14 + d, y + d + (cols == 2 ? 4 : 6), L, me ? HOT : INK, T(t->name), w - 28);
        for (int k = 0; k < 5; k++) { // sus colores
            float cx = x + d + 20 + k * 15, cy = y + d + h - (cols == 2 ? 12 : 15);
            disc(cx, cy, 6, INK);
            disc(cx, cy, 4.6f, k == 0 ? t->sun : k == 1 ? t->board : t->plate[k - 2]);
        }
        if (i == on) text(F13, x + w - 12 + d, y + d + h - (cols == 2 ? 20 : 24), R, INK, T(TX_TM_ES_ESTE));
        if (tap(x, y, w, h + 2)) to = i;
    }
    if (to != was) { sel = to; cue(SFX_PICK, 1); animate(); }
    if (sel != on) btnKey = KEY_A;
    float d = confirmButton(sel != on, 50, 162, 218, 42, 19, LEAF, LEAF_E);
    if (sel != on) keyText(F20, 159 + d, 169 + d, WHITE, T(TX_TM_PONER), "A", true); else textFit(F20, 159 + d, 169 + d, C, SOFT, T(TX_TM_YA), 204);
    if ((in.down & KEY_A) || tap(50, 162, 218, 42)) {
        if (sel != on) { a = (Act){TE_PONER, sel, 0}; cue(SFX_OK, 1); } else cue(SFX_ERROR, 1);
    }
    if ((in.down | footer((Hint[]){{"B", T(TX_ATRAS), KEY_B}}, 1)) & KEY_B && !a.what) { a.what = TE_ATRAS; cue(SFX_BACK, 1); }
    return a;
}
