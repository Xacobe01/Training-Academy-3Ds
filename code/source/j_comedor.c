// La cinta del comedor: cada alimento, a la bandeja de lo que mas aporta. En los dudosos valen dos.
#include "juego.h"
#include "ui.h"
enum { FLASH = 34, STUCK = 40 }; // STUCK: al fallar, la cinta se atasca; si no, saldria a cuenta darle a todo
static const u32 KEYS[4] = {KEY_X, KEY_Y, KEY_A, KEY_B};
static const char *const NAMES[4] = {"X", "Y", "A", "B"};
static const Text TRAY[4] = {TX_MJ_CO_PROTEINA, TX_MJ_CO_HIDRATOS, TX_MJ_CO_GRASA, TX_MJ_CO_FRUTA};
static int left, points, right_, streak, now_, was_, age, flash, stuck, went; // went: a que bandeja se ha ido el anterior; -1, se ha escapado
static bool ok_, carrying;
static u8 order[64];
static int dealt;
static float px, py, dx, dy; // donde esta la tarjeta, y por donde se ha cogido

static int time_(void) { int f = 330 - right_ * 8; return f < 150 ? 150 : f; } // lo que tarda en cruzar la cinta
static int seen; // cuadros desde el ultimo que se coloco
static void next(void) {
    if (dealt == nFoods) { // baraja de nuevo; los dudosos, solo despues de unos cuantos
        for (int i = nFoods - 1; i > 0; i--) { int k = gameRnd(i + 1), s = order[i]; order[i] = order[k]; order[k] = s; }
        dealt = 0;
    }
    for (int i = dealt; right_ < 8 && i < nFoods; i++) if (foods[order[i]].also < 0) { int s = order[i]; order[i] = order[dealt]; order[dealt] = s; break; }
    now_ = order[dealt++];
    age = 0;
    carrying = false;
    px = 330;
    py = 14;
}
static bool enter(const GameIn *g) {
    left = g->frames;
    points = right_ = streak = flash = stuck = 0;
    was_ = -1;
    for (int i = 0; i < nFoods; i++) order[i] = i;
    dealt = nFoods;
    next();
    return nFoods <= 64;
}
static void leave(void) {}
static GameOut result(void) { return (GameOut){points, medalOf(points, 32, 56, 80)}; }
static void box(int i, float *x, float *y) { *x = 8 + i % 2 * 154; *y = 76 + i / 2 * 64; }
static void drop_(int tray) {
    const Food *f = &foods[now_];
    ok_ = tray >= 0 && (tray == f->tray || tray == f->also);
    if (ok_) { points = points > 96 ? 100 : points + 4; right_++; streak++; } else {
        streak = 0;
        if (tray >= 0) { stuck = STUCK; points = points > 2 ? points - 2 : 0; }
    }
    was_ = now_;
    went = tray;
    flash = FLASH;
    seen = 0;
    cue(ok_ ? SFX_DISC : tray < 0 ? SFX_UNDISC : SFX_ERROR, ok_ ? 0.9f + 0.05f * (streak < 10 ? streak : 10) : 1);
    next();
}
static bool update(void) {
    if (--left <= 0 || points >= 100) return false;
    if (flash) flash--;
    if (seen < 999) seen++;
    if (stuck) { stuck--; return true; }
    age++;
    if (!carrying) { px = 330 - 450.0f * age / time_(); py = 14; }
    if (in.tap && hit(px, py, 112, 42)) { carrying = true; dx = in.x - px; dy = in.y - py; cue(SFX_PICK, 1); }
    else if (carrying && in.touching) { px = in.x - dx; py = in.y - dy; }
    else if (carrying) { // al soltarla: donde este el lapiz; si no es una bandeja, vuelve a la cinta
        carrying = false;
        for (int i = 0; i < 4; i++) { float x, y; box(i, &x, &y); if (hit(x, y, 150, 62)) { drop_(i); return true; } }
    }
    for (int i = 0; i < 4 && !carrying; i++) { float x, y; box(i, &x, &y); if (in.down & KEYS[i] || tap(x, y, 150, 60)) { drop_(i); return true; } }
    if (age >= time_() && !carrying) drop_(-1);
    else if (carrying && age > time_() + 240) { carrying = false; drop_(-1); } // no se puede guardar en la mano para siempre
    return true;
}
static void top(void) {
    char b[80], t[90];
    snprintf(b, sizeof b, "%d", points);
    gameHead((left + 59) / 60, T(TX_MJ_COMEDOR), b);
    const Food *f = &foods[now_];
    card(20, 40, 246, 74, 9, 4, BOARD, CARD_E);
    text(F16, 34, 45, L, HOT, T(TX_MJ_CO_QUE));
    textFit(textW(F28, f->name[lang]) > 218 ? F20 : F28, 34, 68, L, INK, f->name[lang], 218);
    if (was_ >= 0) {
        const Food *w = &foods[was_];
        card(20, 134, 246, 58, 9, 4, CARD, ok_ ? LEAF : HOT);
        textf(F16, 34, 139, L, ok_ ? LEAF_E : HOT, went < 0 ? T(TX_MJ_CO_ESCAPA) : "%s", w->name[lang]);
        if (w->also >= 0) snprintf(b, sizeof b, "%s · %s", T(TRAY[(int)w->tray]), T(TRAY[(int)w->also])); else snprintf(b, sizeof b, "%s", T(TRAY[(int)w->tray]));
        if (ok_) snprintf(t, sizeof t, "%s", b); else snprintf(t, sizeof t, T(TX_MJ_MU_ES), b);
        textFit(F16, 34, 162, L, INK, t, 220);
    }
    mascotReact(268, 64, ok_, was_ >= 0 ? seen : -1);
    animate();
}
static void food(float x, float y, const char *t, bool up) {
    card(x, y, 112, 40, 9, up ? 6 : 3, WHITE, up ? HOT : CARD_E);
    int f = textW(F16, t) > 100 ? F13 : F16;
    textFit(f, x + 56, y + (f == F13 ? 12 : 9), C, INK, t, 104);
}
static void bottom(void) {
    gameFoot(NULL, NULL);
    rect(0, 8, 320, 54, INK);
    rect(0, 11, 320, 48, STEEL);
    for (int i = 0; i < 9; i++) { float x = 320 - fmodf(age * 450.0f / time_(), 40) + (i - 8) * 40 + 0.01f; rect(x, 11, 3, 48, RGB(168, 176, 190)); }
    float snapX = px, snapY = py;
    for (int i = 0; i < 4; i++) {
        float x, y;
        box(i, &x, &y);
        bool on = flash && went == i, over = carrying && hit(x, y, 150, 62);
        card(x, y, 146, 56, 10, 4, on ? ok_ ? LEAF : HOT : over ? SUN : plateC(i), on ? ok_ ? LEAF_E : RGB(140, 34, 8) : over ? HOT : plateE(i));
        u32 c = over && !on ? INK : WHITE;
        keyTag(x + 17, over ? y + 43 : y + 28, NAMES[i], !over || on); // debajo del alimento que se posa
        if (over) { textFit(F16, x + 86, y + 33, C, c, T(TRAY[i]), 112); snapX = x + 17; snapY = y - 16; continue; } // el alimento se posa arriba y deja leer la bandeja
        int n = textLines(F16, T(TRAY[i]), 108);
        textWrap(F16, x + 86, y + 28 - n * 9, C, c, T(TRAY[i]), 108, 17);
    }
    static float sx, sy;
    if (carrying) { sx += (snapX - sx) * 0.45f; sy += (snapY - sy) * 0.45f; } else { sx = px; sy = py; }
    food(sx, sy, foods[now_].name[lang], carrying);
}
const Game gameFood = {"comedor", TX_MJ_COMEDOR, TX_MJ_COMEDOR_COMO, G_HEAD, 30, 60, 1, enter, update, top, bottom, result, leave};
