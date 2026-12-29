// Los personajes: piel, pelo, ropa y premios. Ver personaje.h.
#include <math.h>
#include "personaje.h"
#define FIXED(r, g, b) ((u32)(r) | (u32)(g) << 8 | (u32)(b) << 16 | 255u << 24)
#define LEN(a) ((int)(sizeof(a) / sizeof *(a)))
#define SIDES for (int s = -1; s <= 1; s += 2)
static const u32 SKIN[] = {FIXED(250, 214, 180), FIXED(240, 188, 144), FIXED(222, 160, 110), FIXED(190, 122, 78), FIXED(150, 92, 58), FIXED(108, 66, 44)};
static const u32 HAIRC[] = {FIXED(50, 36, 38), FIXED(96, 58, 36), FIXED(158, 92, 44), FIXED(232, 184, 84), FIXED(196, 82, 36), FIXED(176, 176, 184), FIXED(214, 88, 146), FIXED(66, 138, 196)};
static const u32 SHIRT[] = {FIXED(214, 72, 52), FIXED(40, 128, 176), FIXED(52, 146, 84), FIXED(158, 52, 116), FIXED(86, 70, 186), FIXED(250, 132, 30), FIXED(66, 72, 92), FIXED(244, 240, 226)};
enum { HA_BALD, HA_SHAVED, HA_SHORT, HA_FRINGE, HA_BUN, HA_TAIL, HA_LONG, HA_AFRO, HA_MOHAWK, NHA };
enum { BE_NONE, BE_CHIN, BE_STACHE, BE_FULL, NBE };
enum { SH_PLAIN, SH_STRIPES, SH_TANK, SH_STAR, SH_GOLD, NSH };
enum { HE_NONE, HE_BAND, HE_GLASSES, HE_CAP, HE_PHONES, HE_SHADES, HE_CROWN, NHE };
enum { BO_NONE, BO_WRISTS, BO_BELT, BO_MEDAL, BO_CAPE, NBO };
static const u8 NEED_SHIRT[NSH] = {0, 0, 3, 12, 30}, NEED_HEAD[NHE] = {0, 0, 0, 5, 9, 16, 36}, NEED_BODY[NBO] = {0, 2, 7, 20, 25};
Who whoNow = {{3, HA_BALD, 0, BE_CHIN, SH_PLAIN, 5, 0, 0}};

int whoCount(WhoPart p) { static const u8 n[NWH] = {LEN(SKIN), NHA, LEN(HAIRC), NBE, NSH, LEN(SHIRT), NHE, NBO}; return n[p]; }
int whoNeeds(WhoPart p, int v) { return p == WH_SHIRT ? NEED_SHIRT[v] : p == WH_HEAD ? NEED_HEAD[v] : p == WH_BODY ? NEED_BODY[v] : 0; }
Who whoStart(int id) {
    static const Who W[] = {
        {{2, HA_SHORT, 0, BE_NONE, SH_PLAIN, 1, HE_NONE, 0}}, {{1, HA_BUN, 1, BE_NONE, SH_PLAIN, 3, HE_NONE, 0}}, {{4, HA_AFRO, 0, BE_NONE, SH_PLAIN, 2, HE_BAND, 0}},
        {{0, HA_TAIL, 4, BE_NONE, SH_STRIPES, 4, HE_NONE, 0}}, {{3, HA_SHAVED, 0, BE_FULL, SH_PLAIN, 0, HE_NONE, 0}}, {{0, HA_FRINGE, 3, BE_NONE, SH_STRIPES, 6, HE_GLASSES, 0}},
    };
    return W[(unsigned)id % LEN(W)];
}
void whoFix(Who *w, int medals) { for (int p = 0; p < NWH; p++) if (w->v[p] >= whoCount(p) || whoNeeds(p, w->v[p]) > medals) w->v[p] = 0; }
int whoNext(int medals, WhoPart *p, int *v) {
    int best = 0;
    for (int q = WH_SHIRT; q < NWH; q++) for (int k = 0; k < whoCount(q); k++) { int n = whoNeeds(q, k); if (n > medals && (!best || n < best)) { best = n; *p = q; *v = k; } }
    return best;
}
static u32 shirtOf(const Who *w) { return w->v[WH_SHIRT] == SH_GOLD ? FIXED(250, 200, 56) : SHIRT[w->v[WH_COLOR]]; }
u32 whoSwatch(int color) { return SHIRT[color]; }
u32 whoColor(const Who *w) { return shirtOf(w); }
Look whoLook(const Who *w) {
    u32 k = SKIN[w->v[WH_SKIN]];
    return (Look){k, mix(k, INK, 0.22f), w->v[WH_SHIRT] == SH_TANK ? k : shirtOf(w), RGB(70, 76, 96), HAIRC[w->v[WH_HAIRC]], false}; // con tirantes, los brazos van al aire
}

// ---------- Cabeza ----------
static u32 red(u32 c, float k) { return mix(c, RGB(226, 62, 34), k); }
// Casquete: el trozo de circulo de radio r que queda por encima de la cuerda, con medio angulo half.
static void dome(float cx, float cy, float r, float half, u32 c) {
    enum { N = 9 };
    float my = cy - r * cosf(half), x0 = 0, y0 = 0;
    for (int i = 0; i <= N; i++) {
        float a = -half + 2 * half * i / N, x = cx + r * sinf(a), y = cy - r * cosf(a);
        if (i) C2D_DrawTriangle(cx, my + 0.5f, c, x0, y0, c, x, y, c, 0);
        x0 = x; y0 = y;
    }
}
static void lump(float x, float y, float r, u32 c) { disc(x, y, r + 2, INK); disc(x, y, r, c); }
static void strand(float x0, float y0, float x1, float y1, float w, u32 c) {
    for (int k = 0; k < 2; k++) { float g = k ? 0 : 4; u32 q = k ? c : INK; line(x0, y0, x1, y1, w + g, q); disc(x0, y0, (w + g) / 2, q); disc(x1, y1, (w + g) / 2, q); }
}
void whoBack(float cx, float cy, float r, const Who *w) {
    u32 h = HAIRC[w->v[WH_HAIRC]];
    switch (w->v[WH_HAIR]) {
    case HA_BUN: if (w->v[WH_HEAD] != HE_CROWN) lump(cx, cy - r * 1.28f, r * 0.42f, h); break;
    case HA_TAIL: strand(cx + r * 0.75f, cy - r * 0.65f, cx + r * 1.38f, cy - r * 0.2f, r * 0.5f, h); strand(cx + r * 1.38f, cy - r * 0.2f, cx + r * 1.32f, cy + r * 0.75f, r * 0.42f, h); break;
    case HA_LONG: outline(cx - r * 1.2f - 2, cy - r * 0.75f, r * 2.4f + 4, r * 2.15f, r * 0.55f, 2, INK, h); break;
    case HA_AFRO: SIDES lump(cx + s * r * 0.85f, cy - r * 0.1f, r * 0.55f, h); lump(cx, cy - r * 0.42f, r * 1.22f, h); SIDES disc(cx + s * r * 0.8f, cy - r * 0.15f, r * 0.53f, h); break;
    case HA_MOHAWK: if (w->v[WH_HEAD] != HE_CROWN) strand(cx, cy - r * 1.3f, cx, cy - r * 0.6f, r * 0.5f, h); break;
    default: break;
    }
}
// La cara del entrenador, la misma que lleva en el resto de la app (art/dibujos.py), aqui con formas para poder moverla.
void whoCoach(float cx, float cy, float r) {
    const float k = r / 31;
    const u32 black = FIXED(40, 30, 32), light = FIXED(226, 140, 92);
#define E(X, Y, RX, RY, c) oval(cx + (X) * k, cy + (Y) * k, (RX) * k, (RY) * k, c)
#define B(X, Y, W, H, q, c) rrect(cx + (X) * k, cy + (Y) * k, (W) * k, (H) * k, (q) * k, c)
#define N(X0, Y0, X1, Y1, w, c) line(cx + (X0) * k, cy + (Y0) * k, cx + (X1) * k, cy + (Y1) * k, (w) * k, c)
    E(0, -6, 34, 36, INK); B(-32, -8, 64, 44, 20, INK);
    E(0, -6, 31.4f, 33.4f, COACH.skinD); B(-29.4f, -8, 58.8f, 41.4f, 18, COACH.skinD);
    E(-2, -8, 29, 32, COACH.skin); B(-28, -8, 54, 38, 18, COACH.skin);
    E(-11, -25, 9, 6, light);
    E(0, 23, 16, 14, black); B(-15, 22, 30, 16, 7, black); // la perilla, con sus puntas
    for (int i = -1; i <= 1; i++) tri(cx + (i * 11 - 7) * k, cy + 34 * k, cx + (i * 11 + 7) * k, cy + 34 * k, cx + i * 11 * k, cy + (i ? 42 : 46) * k, black);
    E(0, 22, 11.5f, 8.5f, COACH.skin);
    SIDES { N(s * 8, 25, s * 4, 21.5f, 3, black); }
    N(-4, 21.8f, 4, 21.8f, 3, black);
    SIDES N(s * 7.5f, 8, s * 4, 14, 3, black);
    E(0, 7, 6, 6, COACH.skin); E(-1.5f, 5, 2.8f, 2.8f, light); // nariz
    bool blink = tick % 190 < 6;
    SIDES {
        if (blink) N(s * 15 - 7, -2, s * 15 + 7, -2, 3, black);
        else { E(s * 15, -3, 8.6f, 6, black); E(s * 15, -2.2f, 6.4f, 3.7f, WHITE); E(s * 14.4f, -3, 3.1f, 3.1f, black); }
        N(s * 5, -8, s * 12, -12, 5, black); N(s * 12, -12, s * 25, -9, 5, black);
    }
#undef E
#undef B
#undef N
}
void whoFace(float cx, float cy, float r, const Who *w, Mood m, float strain, int f) {
    int hair = w->v[WH_HAIR], beard = w->v[WH_BEARD], top = w->v[WH_HEAD];
    u32 skin = red(SKIN[w->v[WH_SKIN]], strain * 0.45f), h = HAIRC[w->v[WH_HAIRC]], dark = mix(skin, INK, 0.3f);
    bool blink = m == FA_CALM && tick % 190 < 6;
    SIDES { disc(cx + s * r, cy + r * 0.12f, r * 0.22f + 2, INK); disc(cx + s * r, cy + r * 0.12f, r * 0.22f, skin); }
    outline(cx - r - 2, cy - r - 2, 2 * r + 4, 2 * r + 6, r + 1, 2, INK, skin);
    if (hair == HA_BALD || hair == HA_MOHAWK) rrect(cx - r * 0.6f, cy - r * 0.8f, r * 0.45f, r * 0.18f, r * 0.09f, mix(skin, WHITE, 0.35f));
    // pelo
    if (hair == HA_SHAVED) dome(cx, cy, r, 1.12f, mix(h, skin, 0.45f));
    else if (hair != HA_BALD && hair != HA_MOHAWK) {
        float a = hair == HA_FRINGE ? 1.32f : hair == HA_SHORT ? 1.12f : 1.2f, q = r * 1.06f;
        dome(cx, cy, q + 2, a + 0.04f, INK); dome(cx, cy - 1, q, a, h);
        if (hair == HA_FRINGE) { for (int k = -1; k <= 1; k++) lump(cx + k * r * 0.5f, cy - r * 0.36f, r * 0.23f, h); dome(cx, cy - 2, q, a - 0.02f, h); }
        else if (hair == HA_LONG || hair == HA_TAIL) C2D_DrawTriangle(cx - r * 0.16f, cy - q * cosf(a) + 1, skin, cx + r * 0.16f, cy - q * cosf(a) + 1, skin, cx, cy - r * 0.62f, skin, 0); // la raya
        else if (hair == HA_SHORT) { C2D_DrawTriangle(cx - r * 0.95f, cy - r * 0.46f, h, cx - r * 0.72f, cy - r * 0.46f, h, cx - r * 0.93f, cy - r * 0.12f, h, 0); C2D_DrawTriangle(cx + r * 0.95f, cy - r * 0.46f, h, cx + r * 0.72f, cy - r * 0.46f, h, cx + r * 0.93f, cy - r * 0.12f, h, 0); } // patillas
    }
    u32 b = hair == HA_BALD && beard ? HAIRC[w->v[WH_HAIRC]] : mix(h, INK, 0.35f);
    // boca y barba
    float my = cy + r * 0.56f;
    if (beard == BE_FULL) { outline(cx - r * 0.86f, cy + r * 0.26f, r * 1.72f, r * 0.84f, r * 0.42f, 2, INK, h); }
    else if (beard == BE_CHIN) rrect(cx - r * 0.42f, cy + r * 0.34f, r * 0.84f, r * 0.72f, r * 0.26f, h);
    if (beard == BE_STACHE || beard == BE_FULL) SIDES { line(cx, cy + r * 0.32f, cx + s * r * 0.42f, cy + r * 0.44f, r * 0.2f, b); disc(cx + s * r * 0.42f, cy + r * 0.44f, r * 0.1f, b); }
    if (m == FA_PUSH || (m == FA_CALM && strain > 0.5f)) { // aprieta los dientes
        outline(cx - r * 0.34f, my - r * 0.16f, r * 0.68f, r * 0.34f, 3, 1.5f, INK, WHITE);
        for (int i = -1; i <= 1; i++) rect(cx + i * r * 0.16f - 0.5f, my - r * 0.13f, 1, r * 0.28f, INK);
    } else if (m == FA_WIN) { // risa abierta
        dome(cx, my - r * 0.2f, -r * 0.46f, 1.5f, INK); dome(cx, my - r * 0.17f, -r * 0.36f, 1.35f, RGB(206, 60, 60)); rect(cx - r * 0.3f, my - r * 0.17f, r * 0.6f, r * 0.1f, WHITE);
    } else if (m == FA_OOPS) { // boca torcida y la lengua fuera
        line(cx - r * 0.3f, my + r * 0.06f, cx + r * 0.3f, my - r * 0.08f, r * 0.13f, INK);
        rrect(cx + r * 0.02f, my - r * 0.01f, r * 0.24f, r * 0.34f, r * 0.11f, INK); rrect(cx + r * 0.06f, my + r * 0.01f, r * 0.16f, r * 0.27f, r * 0.08f, RGB(236, 112, 112));
    } else { line(cx - r * 0.2f, my, cx + r * 0.2f, my, r * 0.11f, beard == BE_FULL || beard == BE_CHIN ? skin : INK); }
    if (beard != BE_STACHE && beard != BE_FULL) { line(cx - r * 0.09f, cy + r * 0.27f, cx + r * 0.09f, cy + r * 0.27f, r * 0.1f, dark); }
    // ojos
    SIDES {
        float ex = cx + s * r * 0.42f, ey = cy - r * 0.02f, e = r * 0.2f;
        if (top == HE_SHADES) continue;
        if (blink) line(ex - e, ey, ex + e, ey, 2, INK);
        else if (m == FA_WIN) { line(ex - e, ey + e * 0.4f, ex, ey - e * 0.5f, 2.4f, INK); line(ex, ey - e * 0.5f, ex + e, ey + e * 0.4f, 2.4f, INK); } // ojos cerrados de gusto
        else if (m == FA_OOPS) { float a = f * 0.18f + s; disc(ex, ey, e * 1.25f + 1.2f, INK); disc(ex, ey, e * 1.25f, WHITE); disc(ex + cosf(a) * e * 0.55f, ey + sinf(a) * e * 0.55f, e * 0.5f, INK); } // le dan vueltas
        else { disc(ex, ey, e + 1.2f, INK); disc(ex, ey, e, WHITE); disc(ex - s, ey + (m == FA_PUSH ? -1.2f : 0.4f), e * 0.52f, INK); }
        float up = m == FA_WIN ? -r * 0.08f : m == FA_OOPS ? -r * 0.1f : 0, in_ = m == FA_PUSH ? r * 0.14f : m == FA_OOPS ? -r * 0.12f : 0;
        if (hair != HA_FRINGE || m == FA_PUSH) line(cx + s * r * 0.18f, cy - r * 0.32f + up + in_, cx + s * r * 0.68f, cy - r * 0.38f + up, r * 0.13f, b);
    }
    // lo que lleva en la cabeza
    float q = r * 1.06f;
    switch (top) {
    case HE_BAND: // cinta de rizo
        outline(cx - r * 1.02f - 1, cy - r * 0.72f, r * 2.04f + 2, r * 0.32f, r * 0.12f, 1.8f, INK, HOT); rect(cx - r * 0.96f, cy - r * 0.6f, r * 1.92f, r * 0.07f, WHITE); break;
    case HE_GLASSES: SIDES { float gx = cx + s * r * 0.42f; for (int k = 0; k < 14; k++) { float a = k * 0.4488f, z = r * 0.34f; line(gx + z * cosf(a), cy + z * sinf(a), gx + z * cosf(a + 0.46f), cy + z * sinf(a + 0.46f), 2, INK); } line(cx + s * r * 0.76f, cy - 1, cx + s * r, cy - r * 0.08f, 2, INK); } line(cx - r * 0.09f, cy - 1, cx + r * 0.09f, cy - 1, 2, INK); break;
    case HE_SHADES: SIDES { rrect(cx + s * r * 0.44f - r * 0.4f, cy - r * 0.26f, r * 0.8f, r * 0.5f, r * 0.17f, INK); line(cx + s * r * 0.44f - r * 0.18f, cy + r * 0.06f, cx + s * r * 0.44f + r * 0.02f, cy - r * 0.14f, 2, SKY); line(cx + s * r * 0.8f, cy - r * 0.12f, cx + s * r, cy - r * 0.1f, 3, INK); } line(cx - r * 0.12f, cy - r * 0.12f, cx + r * 0.12f, cy - r * 0.12f, 3, INK); break;
    case HE_CAP: { // la visera, de frente
        dome(cx, cy, q + 3.5f, 1.2f, INK); dome(cx, cy - 1, q + 1.5f, 1.16f, RGB(40, 128, 176));
        outline(cx - r * 0.86f, cy - r * 0.6f, r * 1.72f, r * 0.3f, r * 0.15f, 2, INK, RGB(24, 84, 124)); disc(cx, cy - r * 0.86f, r * 0.17f, WHITE); break; }
    case HE_PHONES: // los cascos
        for (int k = 0; k < 10; k++) { float a = 3.05f + k * 0.319f; line(cx + (q + 4) * cosf(a), cy + (q + 4) * sinf(a), cx + (q + 4) * cosf(a + 0.34f), cy + (q + 4) * sinf(a + 0.34f), 7, INK); }
        for (int k = 0; k < 10; k++) { float a = 3.05f + k * 0.319f; line(cx + (q + 4) * cosf(a), cy + (q + 4) * sinf(a), cx + (q + 4) * cosf(a + 0.34f), cy + (q + 4) * sinf(a + 0.34f), 3.4f, SUN); }
        SIDES outline(cx + s * (q + 3) - r * 0.24f, cy - r * 0.26f, r * 0.48f, r * 0.76f, r * 0.2f, 2, INK, HOT); break;
    case HE_CROWN: {
        float y = cy - r * 0.62f, t = cy - r * 1.42f, u = r * 0.36f;
        for (int p = 0; p < 2; p++) { float g = p ? 0 : 2.6f; u32 c = p ? SUN : INK;
            for (int k = -1; k <= 1; k++) C2D_DrawTriangle(cx + k * u * 1.35f - u * 0.85f - g, y, c, cx + k * u * 1.35f + u * 0.85f + g, y, c, cx + k * u * 1.6f, t - g * 1.6f + (k ? 3 : 0), c, 0);
            rrect(cx - r * 0.8f - g, y - 3 - g, r * 1.6f + 2 * g, r * 0.3f + 2 * g, 3, c); }
        for (int k = -1; k <= 1; k++) disc(cx + k * r * 0.45f, y - 3 + r * 0.15f, r * 0.08f, k ? SKY : HOT);
        break; }
    default: break;
    }
    if (strain > 0.6f) SIDES { float a = (tick * 2 + (s > 0 ? 20 : 0)) % 44 / 44.0f; disc(cx + s * (r + 6 + a * 12), cy - r * 0.4f + a * a * 26, 2.6f, SKY); } // sudor
}

// ---------- Cuerpo ----------
static P2 add(P2 a, float x, float y) { return (P2){a.x + x, a.y + y}; }
void whoTorso(P2 hip, P2 sh, const Who *w) {
    int st = w->v[WH_SHIRT], bo = w->v[WH_BODY];
    u32 c = shirtOf(w), skin = SKIN[w->v[WH_SKIN]];
    P2 a = add(sh, -7, 1), b = add(sh, 7, 1), lo = add(hip, 0, -1);
    mqCap(sh, lo, 19, INK); mqCap(a, b, 14, INK);
    mqCap(sh, lo, 16, c); mqCap(a, b, 11, st == SH_TANK ? skin : c);
    if (st == SH_TANK) { uBox(sh.x - 7, sh.y + 1, 14, 9, 2, c); SIDES uLine(sh.x + s * 4.8f, sh.y - 4, sh.x + s * 5, sh.y + 3, 3.4f, c); }
    if (st == SH_STRIPES) for (int k = 0; k < 3; k++) uRect(sh.x - 8, sh.y + 5 + k * 6.5f, 16, 2.6f, mix(c, WHITE, 0.75f));
    if (st == SH_STAR || st == SH_GOLD) { // estrella hecha con tres rombos
        P2 m = add(sh, 0, 9);
        u32 e = st == SH_GOLD ? HOT : SUN;
        for (int k = 0; k < 5; k++) { P2 t = mqPolar(m, 6.4f, -90 + k * 72), u = mqPolar(m, 2.8f, -90 + k * 72 - 40), v = mqPolar(m, 2.8f, -90 + k * 72 + 40); uTri(t, u, v, e); }
        uDisc(m.x, m.y, 2.8f, e);
    }
    if (bo == BO_BELT) { uOutline(hip.x - 10.5f, hip.y - 7, 21, 8, 2, 1.3f, INK, RGB(130, 78, 40)); uOutline(hip.x - 3.5f, hip.y - 7.5f, 7, 9, 1.5f, 1.3f, INK, SUN); }
    if (bo == BO_MEDAL) { SIDES uLine(sh.x + s * 5, sh.y - 4, sh.x, sh.y + 10, 2.6f, HOT); uDisc(sh.x, sh.y + 12.5f, 5.2f, INK); uDisc(sh.x, sh.y + 12.5f, 4, SUN); uDisc(sh.x, sh.y + 12.5f, 2.2f, SUN_E); }
}
void whoCape(P2 hip, P2 sh, const Who *w, int f) {
    if (w->v[WH_BODY] != BO_CAPE) return;
    float fl = 2.5f * sinf(f * 0.07f);
    for (int p = 0; p < 2; p++) { float g = p ? 0 : 1.8f; u32 c = p ? RGB(196, 40, 52) : INK;
        P2 a = add(sh, -10 - g, -2 - g), b = add(sh, 10 + g, -2 - g), d = add(hip, 17 + fl + g, 15 + g), e = add(hip, -17 + fl - g, 15 + g);
        uTri(a, b, d, c); uTri(a, d, e, c); }
}
void whoSide(P2 hip, P2 sh, const Who *w) {
    int st = w->v[WH_SHIRT], bo = w->v[WH_BODY];
    u32 c = shirtOf(w);
    float dx = hip.x - sh.x, dy = hip.y - sh.y, n = sqrtf(dx * dx + dy * dy);
    P2 u = {dx / n, dy / n}, up = dx > 0 ? (P2){u.y, -u.x} : (P2){-u.y, u.x}; // a lo largo, y hacia la espalda
#define AT(a, b) add(sh, u.x * (a) + up.x * (b), u.y * (a) + up.y * (b))
    if (bo == BO_CAPE) for (int p = 0; p < 2; p++) { // echada por la espalda
        float g = p ? 0 : 1.8f, fl = 2.5f * sinf(tick * 0.09f);
        u32 k = p ? RGB(196, 40, 52) : INK;
        P2 a = AT(-5 - g, 3), b = AT(-3 - g, 11 + g), d = AT(n + 11 + g, 15 + fl + g), e = AT(n + 9 + g, 4 - g);
        uTri(a, b, d, k); uTri(a, d, e, k);
    }
    mqCap(sh, hip, 19, INK); mqCap(sh, hip, 16, c);
    if (st == SH_TANK) { P2 a = AT(-1, -5.5f), b = AT(-1, 5.5f); uLine(a.x, a.y, b.x, b.y, 3.4f, mix(c, INK, 0.25f)); }
    if (st == SH_STRIPES) for (int k = 0; k < 3; k++) { P2 a = AT(5 + k * 6.5f, -7.8f), b = AT(5 + k * 6.5f, 7.8f); uLine(a.x, a.y, b.x, b.y, 2.6f, mix(c, WHITE, 0.75f)); }
    if (st == SH_STAR || st == SH_GOLD) {
        P2 m = AT(11, 1);
        u32 e = st == SH_GOLD ? HOT : SUN;
        for (int k = 0; k < 5; k++) { P2 t = mqPolar(m, 6, -90 + k * 72), a = mqPolar(m, 2.6f, -130 + k * 72), b = mqPolar(m, 2.6f, -50 + k * 72); uTri(t, a, b, e); }
        uDisc(m.x, m.y, 2.6f, e);
    }
    if (bo == BO_BELT) { P2 a = AT(n - 3, -9), b = AT(n - 3, 9); uLine(a.x, a.y, b.x, b.y, 7.5f, INK); a = AT(n - 3, -8); b = AT(n - 3, 8); uLine(a.x, a.y, b.x, b.y, 5, RGB(130, 78, 40)); }
    if (bo == BO_MEDAL) { P2 a = AT(-2, -6), b = {a.x + 1.5f * sinf(tick * 0.08f), a.y + 10}; uLine(a.x, a.y, b.x, b.y, 2.6f, HOT); uDisc(b.x, b.y, 5, INK); uDisc(b.x, b.y, 3.8f, SUN); }
#undef AT
}
void whoHand(P2 el, P2 ha, const Who *w) {
    if (w->v[WH_BODY] != BO_WRISTS) return;
    P2 a = mqLerp2(el, ha, 0.52f), b = mqLerp2(el, ha, 0.78f);
    mqCap(a, b, 9.5f, INK); mqCap(a, b, 6.8f, WHITE); mqCap(mqLerp2(a, b, 0.4f), mqLerp2(a, b, 0.6f), 6.8f, HOT);
}
void whoDraw(const Who *w, Mood m, float x, float y, float z, int f) { whoJump(w, m, x, y, z, f, 0); }
void whoJump(const Who *w, Mood m, float x, float y, float z, int f, float up) {
    Look l = whoLook(w);
    const float S = 1.18f * z, R = 16.5f; // la cabeza, grande
    float br = sinf(tick * 0.06f), hop = up / z, lean = 0, squat = 0, strain = m == FA_PUSH ? 0.8f : 0;
    if (m == FA_WIN) { float t = f % 40 / 40.0f; hop += 34 * t * (1 - t); squat = f % 40 > 35 || f % 40 < 3 ? 2 : 0; }
    else if (m == FA_OOPS) lean = 4 * sinf(f * 0.12f);
    else if (m == FA_PUSH) { squat = 7; lean = 0.7f * sinf(tick * 0.9f); }
    float sw = fminf(16, hop * 0.6f);
    rrect(x - (24 - sw) * z, y - 3 * z, (48 - 2 * sw) * z, 6 * z, 3 * z, SHADOW);
    bodyAt(x, y - hop * z, S, &l);
    P2 hip = {lean * 0.5f, -34 + squat}, sh = {lean, hip.y - 21 + 0.4f * br}, hd = {lean * 1.5f, sh.y - 7 - R};
    float hx = x + hd.x * S, hy = y - hop * z + hd.y * S, r = R * S;
    whoCape(hip, sh, w, f + tick);
    whoBack(hx, hy, r, w);
    bodyAt(x, y - hop * z, S, &l);
    SIDES { P2 h = {hip.x + s * 5, hip.y}, an = {s * (m == FA_PUSH ? 12 : m == FA_OOPS ? 9 : 7), -5}; mqLeg(h, m == FA_OOPS ? (P2){s * 2.5f + lean * 0.3f, -19} : mqJoint(h, an, 15, 15, -s), an, 90 - s * 45); }
    if (m != FA_WIN) SIDES { // brazos por delante o a los lados
        P2 a = add(sh, s * 8.5f, 2), ha = m == FA_PUSH ? add(sh, s * 16, 1) : m == FA_OOPS ? add(sh, s * (19 + 2 * sinf(f * 0.2f + s)), 16) : m == FA_SKIP ? add(sh, s * 23, 16) : add(sh, s * (13.5f + 0.4f * br), 25), el = m == FA_PUSH ? add(sh, s * 18, 13) : mqJoint(a, ha, 13, 13, m == FA_OOPS ? s : -s);
        mqArm(a, el, ha); whoHand(el, ha, w);
    }
    whoTorso(hip, sh, w);
    if (m == FA_WIN) SIDES { P2 a = add(sh, s * 8.5f, 2), el = add(sh, s * 21, -5), ha = add(sh, s * (24 + 2 * sinf(f * 0.3f)), -20); mqArm(a, el, ha); whoHand(el, ha, w); } // puños arriba
    whoFace(hx, hy, r, w, m == FA_SKIP ? FA_CALM : m, strain, f);
}
void whoPose(const Who *w, Mood face, float strain, float x, float y, float z, float up, float squat, P2 hl, P2 hr) {
    Look l = whoLook(w);
    const float S = 1.18f * z, R = 16.5f;
    float hop = up / z, sw = fminf(16, hop * 0.6f);
    rrect(x - (24 - sw) * z, y - 3 * z, (48 - 2 * sw) * z, 6 * z, 3 * z, SHADOW);
    P2 hip = {0, -34 + squat}, sh = {0, hip.y - 21 + 0.4f * sinf(tick * 0.06f)}, hand[2] = {add(sh, hl.x, hl.y), add(sh, hr.x, hr.y)}, el[2];
    float hx = x, hy = y - up + (sh.y - 7 - R) * S;
    bodyAt(x, y - up, S, &l);
    whoCape(hip, sh, w, tick);
    whoBack(hx, hy, R * S, w);
    bodyAt(x, y - up, S, &l);
    SIDES { P2 h = {hip.x + s * 5, hip.y}, an = {s * (7 + squat * 0.3f), hop > 3 ? -9 : -5}; mqLeg(h, mqJoint(h, an, 15, 15, -s), an, 90 - s * 45); }
#define FRONT(k) (hand[k].y < sh.y || fabsf(hand[k].x - sh.x) < 13) // por delante del cuerpo
    for (int k = 0; k < 2; k++) { int s = k ? 1 : -1; P2 a = add(sh, s * 8.5f, 2); float dx = hand[k].x - a.x, dy = hand[k].y - a.y; float n = fmaxf(14, sqrtf(dx * dx + dy * dy) / 2 + 0.6f); el[k] = mqJoint(a, hand[k], n, n, hand[k].y < sh.y ? s : -s); if (!FRONT(k)) { mqArm(a, el[k], hand[k]); whoHand(el[k], hand[k], w); } }
    whoTorso(hip, sh, w);
    for (int k = 0; k < 2; k++) if (FRONT(k)) { mqArm(add(sh, (k ? 1 : -1) * 8.5f, 2), el[k], hand[k]); whoHand(el[k], hand[k], w); }
    whoFace(hx, hy, R * S, w, face, strain, tick);
    bodyAt(x, y - up, S, &l);
}
