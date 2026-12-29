// Tu personaje: piel, pelo, ropa y premios. Ver personaje.h.
#include <math.h>
#include <stdio.h>
#include <stdlib.h>
#include <string.h>
#include "core.h"
#include "personaje.h"
#include "ui.h"
#define NUM RGB(28, 84, 140)
static const Text PART[NWH] = {TX_WH_PIEL, TX_WH_PELO, TX_WH_PELO_COLOR, TX_WH_BARBA, TX_WH_CAMISETA, TX_WH_COLOR, TX_WH_CABEZA, TX_WH_CUERPO};
static const Text HAIR[] = {TX_WH_CALVO, TX_WH_RAPADO, TX_WH_CORTO, TX_WH_FLEQUILLO, TX_WH_MONO, TX_WH_COLETA, TX_WH_MELENA, TX_WH_AFRO, TX_WH_CRESTA};
static const Text BEARD[] = {TX_WH_SIN_BARBA, TX_WH_PERILLA, TX_WH_BIGOTE, TX_WH_BARBA_ENTERA};
static const Text SHIRT[] = {TX_WH_LISA, TX_WH_RAYAS, TX_WH_TIRANTES, TX_WH_ESTRELLA, TX_WH_DORADA};
static const Text HEAD[] = {TX_WH_NADA, TX_WH_CINTA, TX_WH_GAFAS, TX_WH_GORRA, TX_WH_CASCOS, TX_WH_GAFAS_SOL, TX_WH_CORONA};
static const Text BODY[] = {TX_WH_NADA, TX_WH_MUNEQUERAS, TX_WH_CINTURON, TX_WH_MEDALLA, TX_WH_CAPA};
const char *whoName(WhoPart p, int v) {
    static const Text *const N[NWH] = {[WH_HAIR] = HAIR, [WH_BEARD] = BEARD, [WH_SHIRT] = SHIRT, [WH_HEAD] = HEAD, [WH_BODY] = BODY};
    return N[p] ? T(N[p][v]) : "";
}
// ---------- Lo guardado: personaje.csv, en cada perfil ----------
static const char *const COL[NWH] = {"piel", "pelo", "color_pelo", "barba", "camiseta", "color", "cabeza", "complemento"};
static bool changed;
static Who read(char *t, int id) { // un «parte;numero» por linea: si algun dia hay mas partes, lo viejo sigue valiendo
    Who w = whoStart(id);
    char *save;
    for (char *s = t ? strtok_r(t, "\r\n", &save) : NULL; s; s = strtok_r(NULL, "\r\n", &save)) {
        char *c = strpbrk(s, ";,\t");
        if (!c) continue;
        *c = 0;
        for (int p = 0; p < NWH; p++) if (!strcmp(s, COL[p]) && c[1] >= '0' && c[1] <= '9') { int v = atoi(c + 1); if (v < whoCount(p)) w.v[p] = v; }
    }
    free(t);
    return w;
}
static Who mine;    // el del perfil abierto, mientras juega otra persona
static bool guest;
void whoLoad(int id, int medals) {
    guest = changed = false;
    whoNow = read(dataText("personaje.csv"), id);
    whoFix(&whoNow, medals);
}
Who whoOf(int i) { return i == active ? guest ? mine : whoNow : read(profileText(i, "personaje.csv"), profiles[i].id); }
void whoGuest(const Who *w) {
    if (w) { if (!guest) mine = whoNow; guest = true; whoNow = *w; }
    else if (guest) { whoNow = mine; guest = false; }
}
bool whoDirty(void) { return changed && !dataLost; }
void whoForget(void) { changed = false; }
bool whoSave(void) {
    char b[200];
    int n = snprintf(b, sizeof b, "parte;numero\n");
    for (int p = 0; p < NWH; p++) n += snprintf(b + n, sizeof b - n, "%s;%d\n", COL[p], (guest ? mine : whoNow).v[p]);
    if (!dataSave("personaje.csv", b)) return false;
    changed = false;
    return true;
}
void whoSet(WhoPart p, int v) { if (whoNow.v[p] != v) { whoNow.v[p] = v; changed = true; } }
// ---------- Pantalla ----------
static List l;
static int tryP, tryV, since;  // premio que se esta probando sin tenerlo; tryP -1, ninguno. since: cuando cambio algo
static bool yes;               // el ultimo cambio vale: lo celebra
void pWhoEnter(void) { memset(&l, 0, sizeof l); listGo(&l, 0); tryP = -1; since = -999; yes = false; }
static void lock(float x, float y, u32 c) { // candado de 12x14
    for (int k = 0; k < 6; k++) { float a = 3.1416f + k * 0.5236f; line(x + 6 + 4 * cosf(a), y + 5 + 4 * sinf(a), x + 6 + 4 * cosf(a + 0.55f), y + 5 + 4 * sinf(a + 0.55f), 2, c); }
    rrect(x, y + 5, 12, 9, 2, c);
}
void pWhoTop(const WhoView *v) {
    char b[80];
    Who w = v->who;
    if (tryP >= 0) w.v[tryP] = tryV;
    snprintf(b, sizeof b, TN(TX_MJ_MEDALLAS, v->medals), v->medals);
    headBar(NULL, T(TX_WH_TITULO), b, HB_WHO);
    card(12, 34, 196, 176, 10, 4, BOARD, CARD_E);
    int f = tick - since;
    whoDraw(&w, yes && f < 80 ? FA_WIN : FA_CALM, 110, 200, 1, f);
    card(222, 34, 166, 46, 9, 3, CARD, CARD_E);
    textFit(textW(F28, v->name) > 146 ? F20 : F28, 304, textW(F28, v->name) > 146 ? 44 : 38, C, INK, v->name, 146);
    card(222, 92, 166, 118, 9, 3, CARD, CARD_E);
    WhoPart p; int k, need = whoNext(v->medals, &p, &k);
    if (need) {
        text(F13, 304, 96, C, SOFT, T(TX_WH_SIGUIENTE));
        Who n = {{v->who.v[WH_SKIN], v->who.v[WH_HAIR], v->who.v[WH_HAIRC], v->who.v[WH_BEARD], 0, v->who.v[WH_COLOR], 0, 0}};
        n.v[p] = k;
        whoDraw(&n, FA_CALM, 254, 202, 0.62f, 0);
        textWrap(F16, 330, 126, C, HOT, whoName(p, k), 104, 17);
        snprintf(b, sizeof b, TN(TX_WH_TE_FALTAN, need - v->medals), need - v->medals); textWrap(F13, 330, 168, C, INK, b, 96, 15);
    } else textWrap(F16, 304, 126, C, INK, T(TX_WH_TODOS), 146, 19);
    if (tryP >= 0) { // se lo esta probando
        snprintf(b, sizeof b, T(TX_WH_CERRADO), whoNeeds(tryP, tryV));
        float w2 = textW(F16, b) + 46;
        outline(200 - w2 / 2, 212, w2, 24, 12, 2, WHITE, INK);
        lock(214 - w2 / 2, 216, SUN); text(F16, 210, 214, C, WHITE, b);
    } else text(F13, 200, 217, C, INK, T(TX_WH_AYUDA));
    animate();
}
static void swatch(float cx, float cy, u32 c) { disc(cx, cy, 10, INK); disc(cx, cy, 8.2f, c); }
Act pWhoBottom(const WhoView *v) {
    Act a = {0};
    const float H = 36;
    int was = l.sel, touched = listStep(&l, NWH, 0, H, 0, 213), go = 0;
    if (touched >= 0) { if (touched != l.sel) cue(SFX_MOVE, 1); l.sel = touched; }
    for (int i = 0; i < NWH; i++) {
        float y = i * H - l.y + 4;
        if (y < -H || y > 213) continue;
        bool me = i == l.sel, tryMe = tryP == i;
        int val = tryMe ? tryV : v->who.v[i];
        if (me) focus(5, y - 3, 303, 35, 11);
        rrect(10, y + 2, 296, 29, 8, SHADOW); outline(8, y, 296, 29, 8, 2, CARD_E, me ? WHITE : CARD);
        textFit(F16, 20, y + 5, L, INK, T(PART[i]), 116);
        for (int k = 0; k < 2; k++) {
            float x = k ? 268 : 138, d = button(x, y + 3, 32, 21, 7, SKY, NUM), cx = x + d + 16, cy = y + d + 13.5f, s = k ? 5 : -5;
            tri(cx - s, cy - 6, cx - s, cy + 6, cx + s, cy, WHITE);
            if (l.moved <= 6 && tapRep(x - 6, y - 2, 44, 34)) { go = k ? 1 : -1; l.sel = i; }
        }
        if (i == WH_SKIN || i == WH_HAIRC || i == WH_COLOR) { Look q = whoLook(&v->who); swatch(219, y + 14, i == WH_SKIN ? q.skin : i == WH_HAIRC ? q.hair : whoSwatch(v->who.v[WH_COLOR])); }
        else {
            const char *n = whoName(i, val);
            float w = textW(F16, n), room = tryMe ? 76 : 90;
            textFit(w > room ? F13 : F16, tryMe ? 227 : 219, y + (w > room ? 7 : 5), C, tryMe ? SOFT : HOT, n, room);
            if (tryMe) lock(175, y + 7, SOFT);
        }
    }
    listBar(&l, NWH, H, 0, 213);
    u32 k = in.down | footer((Hint[]){{"L/R", T(TX_WH_CAMBIAR), 0}, {"B", T(TX_WH_LISTO), KEY_B}}, 2);
    if (in.rep & (KEY_LEFT | KEY_L)) go = -1;
    if (in.rep & (KEY_RIGHT | KEY_R)) go = 1;
    if (l.sel != was && tryP >= 0 && tryP != l.sel) tryP = -1; // lo que no es suyo se queda en la percha
    if (go) {
        int i = l.sel, n = whoCount(i), val = ((tryP == i ? tryV : v->who.v[i]) + go + n) % n;
        since = tick;
        yes = whoNeeds(i, val) <= v->medals;
        if (yes) { tryP = -1; cue(SFX_PICK, go > 0 ? 1.06f : 0.94f); return (Act){WO_CAMBIAR, i, val}; }
        tryP = i; tryV = val; cue(SFX_EDGE, 1);
        return a;
    }
    if (k & (KEY_A | KEY_B)) { cue(SFX_OK, 1); tryP = -1; return (Act){WO_LISTO, 0, 0}; }
    return a;
}
