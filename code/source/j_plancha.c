// Plancha imposible: la cadera se va sola; corrige para seguir en la franja verde mientras se te sube el gimnasio encima.
#include <math.h>
#include <string.h>
#include "juego.h"
#include "ui.h"
#include "personaje.h"
typedef enum { G_PLATE, G_CAT, G_LADY, G_PIGEON, G_BAG, G_BALL, G_PHONE, G_BELL, NGUEST } Guest;
enum { LOG = 100, FALLT = 80, SAYT = 150 };
static const Text SAY[NGUEST] = {TX_MJ_PL_DISCO, TX_MJ_PL_GATO, TX_MJ_PL_SENORA, TX_MJ_PL_PALOMA, TX_MJ_PL_MOCHILA, TX_MJ_PL_BALON, TX_MJ_PL_MOVIL, TX_MJ_PL_PESA};
static int left, total, inside, every, came, sayT, fallT, order[NGUEST];
static bool moved;                 // sin tocar nada, el arranque ya daba puntos en las partidas cortas
static float p, v, stam, seed;      // cadera: 1 arriba, -1 abajo; aguante
static float trail[LOG]; static int nTrail;
static int since[NGUEST];           // cuadros desde que llego; -1, no esta
static const float BAND = 0.32f;

static bool enter(const GameIn *g) {
    left = total = g->frames;
    inside = came = sayT = fallT = nTrail = 0; moved = false;
    every = total / 6 < 300 ? 300 : 600; // cada 10 segundos; en los ratos cortos, cada 5
    p = v = 0; stam = 1; seed = gameRnd(628) / 100.0f;
    for (int i = 0; i < NGUEST; i++) { order[i] = i; since[i] = -1; }
    for (int i = NGUEST - 1; i > 0; i--) { int j = gameRnd(i + 1), t = order[i]; order[i] = order[j]; order[j] = t; }
    for (int i = 0; i < NGUEST; i++) if (order[i] == G_CAT && i % 3 != 2) { int j = gameRnd(2) * 3 + 2; order[i] = order[j]; order[j] = G_CAT; break; } // el gato es largo: siempre en las piernas
    return true;
}
static void leave(void) {}
static GameOut result(void) { int k = total && moved ? (int)(inside * 104L / total) : 0; if (k > 100) k = 100; return (GameOut){k, medalOf(k, 40, 65, 85)}; }
static float noise(float t) { return sinf(t * 0.021f + seed) + 0.7f * sinf(t * 0.047f + 2 * seed) + 0.4f * sinf(t * 0.091f + 3); }
static bool update(void) {
    if (--left <= 0) return false;
    if (fallT) { v = fminf(v, 0) - 0.004f; p = fmaxf(-1.3f, p + v); if (p <= -1.3f) v = 0; return --fallT > 0; }
    int t = total - left;
    if (sayT) sayT--;
    for (int i = 0; i < NGUEST; i++) if (since[i] >= 0) since[i]++;
    if (t % every == every / 2 && came < NGUEST) { // visita
        int g = order[came++];
        if (came > 3) since[order[came - 4]] = -1; // el mas antiguo se baja
        since[g] = 0; sayT = SAYT;
        v -= g == G_LADY || g == G_PHONE ? 0 : g == G_CAT || g == G_PIGEON ? 0.009f : 0.016f;
        cue(g == G_CAT || g == G_PIGEON || g == G_LADY ? SFX_MOVE : SFX_LAND, 1);
    }
    float hard = 0.55f + 0.75f * clamp01(t / 3000.0f), a = noise(t) * 0.00044f * hard + p * 0.00010f;
    if (since[G_CAT] >= 0) a += 0.0003f * sinf(since[G_CAT] * 0.05f);
    if (since[G_BALL] >= 0 && since[G_BALL] % 80 == 20) { v -= 0.007f; cue(SFX_MOVE, 0.8f); }
    if (since[G_PHONE] >= 0 && since[G_PHONE] % 120 < 40) a += since[G_PHONE] % 4 < 2 ? 0.0016f : -0.0014f;
    bool pen = in.touching && in.y >= 8 && in.y < 205;
    bool up = (in.held & (KEY_UP | KEY_X)) || (pen && in.y < 106), dn = (in.held & (KEY_DOWN | KEY_B)) || (pen && in.y >= 106);
    moved |= up || dn;
    a += (up - dn) * 0.0009f;
    v = (v + a) * 0.965f;
    p += v;
    if (p > 1) { p = 1; v = 0; }
    if (p < -1) { p = -1; v = 0; }
    bool ok = fabsf(p) <= BAND;
    if (ok) { inside++; stam = fminf(1, stam + 0.0011f); } else stam -= 0.003f;
    if (t % 3 == 0) { if (nTrail == LOG) memmove(trail, trail + 1, (LOG - 1) * sizeof *trail); else nTrail++; trail[nTrail - 1] = p; }
    if (stam <= 0) { stam = 0; fallT = FALLT; sayT = 0; cue(SFX_STACK, 1); }
    return true;
}

// ---------- Dibujo ----------
static P2 on(P2 sh, P2 hip, float t, float up) { float dx = hip.x - sh.x, dy = hip.y - sh.y, n = sqrtf(dx * dx + dy * dy); return (P2){sh.x + dx * t + up * dy / n, sh.y + dy * t - up * dx / n}; } // punto de la espalda
static void guest(int g, P2 at, int f) { // apoyado en at; llega cayendo
    float in_ = (1 - drop(clamp01(f / 16.0f))) * -60, x = at.x, y = at.y + in_, b = sinf(tick * 0.09f);
    switch (g) {
    case G_PLATE: uOutline(x - 13, y - 6, 26, 6, 2, 1.4f, INK, discColor(1)); uRect(x - 3, y - 7.5f, 6, 2, INK); break;
    case G_BAG: uOutline(x - 9, y - 19, 18, 19, 6, 1.4f, INK, plateC(3)); uOutline(x - 6, y - 10, 12, 8, 2.5f, 1.2f, INK, RGB(196, 84, 150)); uBox(x - 3, y - 22, 6, 4, 2, INK); break;
    case G_BELL: uOutline(x - 5.5f, y - 20, 11, 11, 5, 3, INK, CARD); uDisc(x, y - 7, 8.4f, INK); uDisc(x, y - 7, 7, CORAL); break;
    case G_CAT: { u32 c = RGB(112, 116, 134);
        for (int k = 0; k < 2; k++) mqCap((P2){x + 10, y - 5}, (P2){x + 17, y - 13 + 2 * b}, k ? 2.6f : 5, k ? c : INK);
        uOutline(x - 11, y - 11, 23, 11, 5.5f, 1.4f, INK, c);
        for (int s = -1; s <= 1; s += 2) { uTri((P2){x - 11 + s * 4 - 3.6f, y - 14}, (P2){x - 11 + s * 4 + 3.6f, y - 14}, (P2){x - 11 + s * 5.4f, y - 23}, INK); uTri((P2){x - 11 + s * 4 - 2.1f, y - 15}, (P2){x - 11 + s * 4 + 2.1f, y - 15}, (P2){x - 11 + s * 5.1f, y - 20}, c); }
        uDisc(x - 11, y - 12, 7.6f, INK); uDisc(x - 11, y - 12, 6.3f, c);
        for (int s = -1; s <= 1; s += 2) uLine(x - 11 + s * 2.6f - 1.4f, y - 12.5f, x - 11 + s * 2.6f + 1.4f, y - 12.5f, 1.3f, INK);
        uDisc(x - 11, y - 10, 1, CORAL); break; }
    case G_PIGEON: { float n = tick % 50 < 10 ? 2 : 0; u32 c = RGB(150, 160, 184);
        for (int s = -1; s <= 1; s += 2) uLine(x + s * 2, y, x + s * 2, y - 5, 1.3f, HOT);
        uTri((P2){x + 5, y - 10}, (P2){x + 6, y - 4}, (P2){x + 15, y - 7}, INK);
        uOutline(x - 8, y - 13, 16, 9.5f, 4.7f, 1.3f, INK, c); uDisc(x - 7 - n, y - 15, 5, INK); uDisc(x - 7 - n, y - 15, 3.8f, RGB(84, 150, 130)); uDisc(x - 8 - n, y - 16, 1, WHITE); uTri((P2){x - 11 - n, y - 16}, (P2){x - 11 - n, y - 13}, (P2){x - 15 - n, y - 14}, SUN_E); break; }
    case G_BALL: { int c = f % 80; float h = f < 16 ? 0 : 26 * (1 - (c - 20 < 0 ? (c + 60) : (c - 20)) / 40.0f) * ((c - 20 < 0 ? (c + 60) : (c - 20)) / 40.0f); y -= fmaxf(0, h); uDisc(x, y - 8, 9, INK); uDisc(x, y - 8, 7.5f, SUN_E); uLine(x - 7, y - 8, x + 7, y - 8, 1.2f, INK); uLine(x, y - 15, x, y - 1, 1.2f, INK); break; }
    case G_PHONE: { bool z = f % 120 < 40; float q = z ? (tick % 4 < 2 ? 1 : -1) : 0; uOutline(x - 9 + q, y - 5, 18, 5, 1.5f, 1.3f, INK, RGB(66, 72, 92)); if (z) for (int s = -1; s <= 1; s += 2) for (int k = 0; k < 2; k++) uLine(x + s * (12 + k * 4), y - 5, x + s * (14 + k * 4), y - 10, 1.5f, HOT); break; }
    default: break;
    }
}
static void top(void) {
    char b[24];
    const float X = 338, S = 1.95f, gy = 196, R = 27;
    rect(0, 176, 400, 38, RGB(222, 172, 96)); rect(0, 175, 400, 2, INK);
    if (since[G_LADY] >= 0) { // la que espera tu sitio
        static const Who LADY = {{1, 4, 5, 0, 1, 4, 2, 0}};
        int f = since[G_LADY];
        float x = 446 - 72 * ease(clamp01(f / 40.0f));
        whoDraw(&LADY, FA_CALM, x, 186, 0.8f, f);
        if (f > 40 && f % 240 < 130) { float w = textW(F13, T(TX_MJ_PL_QUEDA)) + 16; outline(390 - w, 62, w, 20, 8, 2, INK, WHITE); tri(364, 80, 376, 80, 374, 89, WHITE); text(F13, 390 - w / 2, 64, C, INK, T(TX_MJ_PL_QUEDA)); }
    }
    Look l = whoLook(&whoNow);
    rrect(X - 98 * S, gy - 3, 100 * S, 8, 4, SHADOW);
    float tr = stam < 0.45f && !fallT ? 0.35f * sinf(tick * 1.3f) : 0;
    P2 an = {-3, -5}, sh = {-64, fallT ? -12 + 3 * fmaxf(-1.3f, p) : -19 + tr}, el = {-65, -3}, ha = {-79, -3}, hip = {-41, -15 - 13 * fmaxf(-1, p) + tr};
    if (hip.y > -9) hip.y = -9;
    if (fallT) { el = (P2){-72, -4}; ha = (P2){-84, -3}; }
    P2 kn = mqLerp2(hip, an, 0.5f);
    float hx = X + (sh.x - 12) * S, hy = gy + (sh.y - 7) * S, strain = fallT ? 0 : 1 - stam;
    bodyAt(X, gy, S, &l);
    mqLeg((P2){hip.x + 2, hip.y}, (P2){kn.x + 2, kn.y - 1}, (P2){an.x + 3, an.y - 1}, 115);
    mqLeg(hip, kn, an, 115);
    whoSide(hip, sh, &whoNow);
    static const float AT[3] = {0.95f, 0.3f, 2}; // cintura, hombros y piernas: separados, para que no se tapen
    for (int k = came > 3 ? came - 3 : 0; k < came; k++) if (order[k] != G_LADY) {
        float t = AT[k % 3];
        P2 at = t < 2 ? on(sh, hip, t, t > 0.9f ? 8 : 8.5f) : (P2){hip.x + 28, hip.y - 4.5f + (an.y - hip.y) * 0.74f};
        guest(order[k], at, since[order[k]]);
    }
    whoBack(hx, hy, R, &whoNow);
    whoFace(hx, hy, R, &whoNow, fallT ? FA_OOPS : stam < 0.8f ? FA_PUSH : FA_CALM, strain, tick);
    bodyAt(X, gy, S, &l);
    mqArm((P2){sh.x + 2, sh.y + 2}, el, ha); whoHand(el, ha, &whoNow);
    card(12, 36, 92, 40, 8, 3, CARD, CARD_E);
    text(F13, 58, 38, C, SOFT, T(TX_MJ_PL_AGUANTE));
    outline(20, 56, 76, 13, 6.5f, 1.5f, INK, TRACK);
    if (stam > 0.03f) rrect(22, 58, fmaxf(9, 72 * stam), 9, 4.5f, stam < 0.35f ? (tick / 8 % 2 ? WHITE : HOT) : stam < 0.65f ? SUN_E : LEAF);
    snprintf(b, sizeof b, T(TX_MJ_PL_DENTRO), inside / 60);
    gameHead((left + 59) / 60, T(TX_MJ_PLANCHA), b);
    if (fallT) gameSay(T(TX_MJ_PL_CAE), HOT, FALLT - fallT);
    else if (sayT) gameSay(T(SAY[order[came - 1]]), RGB(176, 108, 0), SAYT - sayT);
    animate();
}
static void bottom(void) {
    const float Y = 106, H = 84;
    bool pen = in.touching && in.y >= 8 && in.y < 205, up = (in.held & (KEY_UP | KEY_X)) || (pen && in.y < Y), dn = (in.held & (KEY_DOWN | KEY_B)) || (pen && in.y >= Y);
    card(10, 8, 298, 194, 10, 4, WHITE, CARD_E);
    rrect(16, Y - BAND * H, 286, 2 * BAND * H, 6, fabsf(p) <= BAND ? RGB(190, 228, 160) : RGB(222, 232, 206));
    line(20, Y, 298, Y, 1.5f, LEAF);
    for (int k = 0; k < 2; k++) { // las dos mitades son botones
        bool h = k ? dn : up; float y = k ? 184 : 28, s = k ? 5 : -5;
        if (h) rrect(16, k ? 146 : 13, 286, 52, 8, mix(WHITE, SUN, 0.6f));
        tri(28, y - s * 0.8f, 42, y - s * 0.8f, 35, y + s, HOT);
        text(F16, 50, y - 11, L, h ? INK : SOFT, T(k ? TX_MJ_PL_ABAJO : TX_MJ_PL_ARRIBA));
    }
    float px = 0, py = 0, x0 = 226 - nTrail * 2;
    for (int i = 0; i < nTrail; i += 2) { float x = x0 + i * 2, y = Y - fmaxf(-1, trail[i]) * H; if (i) line(px, py, x, y, 3, SKY); px = x; py = y; }
    float y = Y - fmaxf(-1, p) * H;
    if (nTrail) line(px, py, 226, y, 3, SKY);
    disc(226, y, 13, INK); disc(226, y, 11, fabsf(p) <= BAND ? SUN : HOT); disc(226, y, 3.5f, INK);
    gameFoot(NULL, NULL);
}
const Game gamePlank = {"plancha", TX_MJ_PLANCHA, TX_MJ_PLANCHA_COMO, G_ACTION, 30, 60, 1, enter, update, top, bottom, result, leave, .part = EP_FORCE, .par = 85, .fair = true};
