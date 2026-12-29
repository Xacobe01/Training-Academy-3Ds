// Los de calistenia en vista isometrica. El cuerpo es un esqueleto en tres dimensiones (x: su lado, y: hacia donde mira, z: arriba) que se proyecta y se pinta con las piezas de siempre.
#include <math.h>
#include <string.h>
#include "cuerpo.h"
#include "iso.h"
#ifdef __3DS__
#include "isocapa.h"
#endif
typedef struct { float x, y, z; } P3;
#define V(...) ((P3){__VA_ARGS__})
static float cx, cy; // donde cae el punto 0,0,0
float isoZoom = 1;
static float ca = 0.7071f, sa_ = 0.7071f; // la camara: en diagonal por delante, salvo donde se ve mejor mas de frente
#define SE 0.5f            // 30 grados desde arriba: por cada 2 de ancho, 1 de alto
#define CE 0.866f
static P2 pr(P3 p) { return (P2){cx - ca * p.x + sa_ * p.y, cy + (sa_ * p.x + ca * p.y) * SE - p.z * CE}; }
static float near_(P3 p) { return (sa_ * p.x + ca * p.y) * CE + p.z * SE; } // mas grande, mas cerca
static P3 ad(P3 a, float x, float y, float z) { return V(a.x + x, a.y + y, a.z + z); }
static P3 mx(P3 a, P3 b, float t) { return V(a.x + (b.x - a.x) * t, a.y + (b.y - a.y) * t, a.z + (b.z - a.z) * t); }
static P3 su(P3 a, P3 b) { return V(a.x - b.x, a.y - b.y, a.z - b.z); }
static P3 mu(P3 a, float k) { return V(a.x * k, a.y * k, a.z * k); }
static P3 pl(P3 a, P3 b) { return V(a.x + b.x, a.y + b.y, a.z + b.z); }
static float dt(P3 a, P3 b) { return a.x * b.x + a.y * b.y + a.z * b.z; }
static P3 un(P3 a) { float n = sqrtf(dt(a, a)); return mu(a, n > 0.001f ? 1 / n : 0); }
static P3 cr(P3 a, P3 b) { return V(a.y * b.z - a.z * b.y, a.z * b.x - a.x * b.z, a.x * b.y - a.y * b.x); }
static float smooth(float t) { t = clamp01(t); return t * t * (3 - 2 * t); }
// Codo o rodilla: huesos de largo fijo, doblados hacia pole.
static P3 joint(P3 a, P3 b, float l1, float l2, P3 pole) {
    P3 d = su(b, a); float n = sqrtf(dt(d, d)); if (n > l1 + l2 - 0.01f) n = l1 + l2 - 0.01f;
    d = un(d); pole = un(su(pole, mu(d, dt(pole, d))));
    float u = (n * n + l1 * l1 - l2 * l2) / (2 * n), h = sqrtf(fmaxf(0, l1 * l1 - u * u)) * clamp01((l1 + l2 - n) / (0.06f * (l1 + l2))); // casi estirado, recto del todo
    return pl(a, pl(mu(d, u), mu(pole, h)));
}
static void quad(P3 a, P3 b, P3 c, P3 d, u32 col) { uTri(pr(a), pr(b), pr(c), col); uTri(pr(a), pr(c), pr(d), col); P2 p = pr(a), q = pr(c); uLine(p.x, p.y, q.x, q.y, 1.5f, col); } // la raya tapa la junta
static void tube(P3 a, P3 b, float w, u32 c) { mqTube(pr(a), pr(b), w, c); }
#define MAT RGB(238, 216, 156)
#define MAT_S RGB(196, 160, 100)
static void mat(float x0, float x1, float y0, float y1) { // el suelo, con su canto
    P3 a = V(x0, y0, 0), b = V(x1, y0, 0), c = V(x1, y1, 0), d = V(x0, y1, 0);
    #define DN(p) ad(p, 0, 0, -3.5f)
    quad(b, c, DN(c), DN(b), RGB(212, 158, 72)); quad(d, c, DN(c), DN(d), RGB(190, 134, 56));
    mqCap(pr(DN(b)), pr(DN(c)), 1.6f, INK); mqCap(pr(DN(c)), pr(DN(d)), 1.6f, INK); mqCap(pr(b), pr(DN(b)), 1.6f, INK); mqCap(pr(c), pr(DN(c)), 1.6f, INK); mqCap(pr(d), pr(DN(d)), 1.6f, INK);
    quad(a, b, c, d, MAT);
    mqCap(pr(a), pr(b), 1.6f, INK); mqCap(pr(b), pr(c), 1.6f, INK); mqCap(pr(c), pr(d), 1.6f, INK); mqCap(pr(d), pr(a), 1.6f, INK);
}
static void shade(P3 a, P3 b, float w) { a.z = b.z = 0; mqCap(pr(a), pr(b), w, MAT_S); }
static void arm(P3 s, P3 e, P3 h) { mqArm(pr(s), pr(e), pr(h)); }
static void leg(P3 hip, P3 kn, P3 an, P3 toe) { // como mqLeg, con el pie en su sitio
    P2 h = pr(hip), k = pr(kn), a = pr(an), t = pr(toe);
    mqCap(h, k, 12.5f, INK); mqCap(k, a, 10.5f, INK); mqCap(a, t, 8, INK);
    mqCap(k, a, 7.5f, COACH.pants); mqCap(h, k, 9.5f, COACH.pants); mqCap(a, t, 5, WHITE);
}
static void torso(P3 hl, P3 hr, P3 sl, P3 sr) { // caderas y hombros: el tronco tiene ancho
    P3 h = mx(hl, hr, 0.5f), s = mx(sl, sr, 0.5f);
    for (int i = 0; i < 2; i++) {
        float g = i ? 0 : 3; u32 c = i ? COACH.shirt : INK;
        mqCap(pr(hl), pr(sl), 10 + g, c); mqCap(pr(hr), pr(sr), 10 + g, c); mqCap(pr(h), pr(s), 13 + g, c); mqCap(pr(sl), pr(sr), 10.5f + g, c); mqCap(pr(hl), pr(hr), 10 + g, c);
    }
}
// Cabeza: una bola con la cara en su sitio. f, hacia donde mira; u, la coronilla. Lo que queda detras no se pinta.
static void head(P3 neck, P3 c, P3 f, P3 u) {
    f = un(f); u = un(su(u, mu(f, dt(u, f)))); P3 r = cr(f, u);
    P2 n0 = pr(neck), q = pr(c);
    uLine(n0.x, n0.y, q.x, q.y, 9, INK); uLine(n0.x, n0.y, q.x, q.y, 6, COACH.skinD);
    #define AT(a, b, d, R) pl(c, mu(un(pl(mu(f, a), pl(mu(r, b), mu(u, d)))), R))
    #define FRONT(p) (near_(p) - near_(c))
    for (int s = -1; s <= 1; s += 2) { P3 e = AT(-0.1f, s, -0.1f, 9.3f); if (FRONT(e) < 0) { P2 p = pr(e); uDisc(p.x, p.y, 3.6f, INK); uDisc(p.x, p.y, 2.2f, COACH.skinD); } }
    P3 no = AT(1, 0, -0.12f, 10); P2 pn = pr(no);
    float dx = pn.x - q.x, dy = pn.y - q.y; bool prof = dx * dx + dy * dy > 72; // la nariz asoma solo casi de perfil
    if (prof) uDisc(pn.x, pn.y, 3.4f, INK);
    uDisc(q.x, q.y, 10.5f, INK); uDisc(q.x, q.y, 9, COACH.skin);
    if (prof) uDisc(pn.x, pn.y, 2, COACH.skin);
    P2 b0 = pr(AT(1, -0.34f, -0.72f, 8)), b1 = pr(AT(1, 0.34f, -0.72f, 8)); // perilla y boca
    if (FRONT(AT(1, 0, -0.72f, 8)) > 0) { mqCap(b0, b1, 6.2f, INK); mqCap(pr(AT(1, -0.2f, -0.62f, 8.4f)), pr(AT(1, 0.2f, -0.62f, 8.4f)), 1.7f, COACH.skin); }
    for (int s = -1; s <= 1; s += 2) {
        P3 e = AT(1, s * 0.46f, 0.08f, 8), w0 = AT(1, s * 0.18f, 0.28f, 8.4f), w1 = AT(1, s * 0.8f, 0.58f, 8.6f);
        if (FRONT(e) > 0) { P2 p = pr(e); uBox(p.x - 1.2f, p.y - 1.5f, 2.4f, 3, 1.2f, INK); }
        if (FRONT(w0) > 0 && FRONT(w1) > -1) { P2 a = pr(w0), b = pr(w1); uLine(a.x, a.y, b.x, b.y, 2, INK); }
        P3 o = AT(-0.1f, s, -0.1f, 9); if (FRONT(o) > 0) { P2 p = pr(o); uDisc(p.x, p.y, 2.3f, COACH.skinD); }
    }
}

// ---------- El cuerpo ----------
// i = 1 es el lado de x positiva, el que queda mas cerca. Las piezas se pintan de lejos a cerca; bias acerca una a mano.
typedef struct { P3 sh, hip, hd, look, up, lat, lath, H[2], A[2], ep[2], kp[2], toe[2]; float sz, bias[6]; } Body;
enum { ARM0, ARM1, LEG0, LEG1, TRUNK, HEAD };
static bool flip; // el otro lado: solo cambia el aparato de la bandera
static const float Q[2] = {-1, 1};
#define EACH for (int i = 0; i < 2; i++)
static Body stand_(void) { // valores de salida
    Body b; memset(&b, 0, sizeof b);
    b.look = V(0.45f, 1, 0); b.up = V(0, 0, 1); b.lat = b.lath = V(1, 0, 0);
    EACH { b.ep[i] = V(Q[i] * 0.5f, -1, 0); b.kp[i] = V(0, 1, 0); b.toe[i] = V(0, 6, -4); }
    return b;
}
static void body(const Body *b) {
    P3 S[2], E[2], HI[2], K[2]; float d[6]; int o[6] = {0, 1, 2, 3, 4, 5};
    EACH {
        S[i] = ad(pl(b->sh, mu(b->lat, Q[i] * 10)), 0, 0, b->sz); HI[i] = pl(b->hip, mu(b->lath, Q[i] * 5));
        E[i] = joint(S[i], b->H[i], 17.5f, 17, b->ep[i]); K[i] = joint(HI[i], b->A[i], 20, 19, b->kp[i]);
        d[ARM0 + i] = near_(mx(E[i], mx(S[i], b->H[i], 0.5f), 0.5f)); d[LEG0 + i] = near_(K[i]);
    }
    d[TRUNK] = near_(mx(b->sh, b->hip, 0.5f)); d[HEAD] = near_(b->hd);
    for (int i = 0; i < 6; i++) d[i] += b->bias[i];
    for (int i = 1; i < 6; i++) for (int j = i; j && d[o[j]] < d[o[j - 1]]; j--) { int t = o[j]; o[j] = o[j - 1]; o[j - 1] = t; }
    for (int i = 0; i < 6; i++) switch (o[i]) {
        case ARM0: case ARM1: arm(S[o[i]], E[o[i]], b->H[o[i]]); break;
        case LEG0: case LEG1: { int k = o[i] - LEG0; leg(HI[k], K[k], b->A[k], pl(b->A[k], b->toe[k])); break; }
        case TRUNK: torso(HI[0], HI[1], S[0], S[1]); break;
        default: head(mx(b->sh, b->hd, 0.2f), b->hd, b->look, b->up);
    }
}
static void shadow(const Body *b) { // en el suelo, debajo de todo
    shade(b->sh, b->hip, 14); shade(b->hd, b->sh, 12);
    EACH shade(b->hip, b->A[i], 7);
}
static void fist(P3 h) { P2 p = pr(h); uDisc(p.x, p.y, 4.8f, INK); uDisc(p.x, p.y, 3.4f, COACH.skin); } // los dedos, por encima de lo que se agarra
static void fists(const Body *b) { EACH fist(b->H[i]); }

// ---------- El aparato ----------
// No se mueve: en la consola se pinta una vez en una imagen (isocapa.c) y cada cuadro solo la pone. front: lo que va por delante del cuerpo.
enum { ST_NONE, ST_BAR, ST_LOW, ST_PAR, ST_RINGS, ST_PLT, ST_CHAIR, ST_WALL, ST_BENCH, ST_NORDIC, ST_POLE };
typedef struct { const char *code; u8 pose, var, stage; float h, z, cx, cy, az; signed char x0, x1, y0, y1; } Iso;
#define PAD_C RGB(110, 76, 190)
static void box(float x0, float x1, float y0, float y1, float z0, float z1, u32 topc, u32 c) { // caja con sus tres caras a la vista
    P3 a = V(x0, y0, z1), b = V(x1, y0, z1), d = V(x1, y1, z1), e = V(x0, y1, z1);
    #define LO(p) V((p).x, (p).y, z0)
    quad(b, d, LO(d), LO(b), mix(c, INK, 0.12f)); quad(e, d, LO(d), LO(e), mix(c, INK, 0.28f)); quad(a, b, d, e, topc);
    P3 v[][2] = {{a, b}, {b, d}, {d, e}, {e, a}, {b, LO(b)}, {d, LO(d)}, {e, LO(e)}, {LO(b), LO(d)}, {LO(d), LO(e)}};
    for (int i = 0; i < 9; i++) mqCap(pr(v[i][0]), pr(v[i][1]), 1.6f, INK);
}
static void ring(P3 c, float in) { // la anilla, girada hacia quien mira. in: cuanto se mete hacia dentro. Rayas que se pisan, para que el borde salga redondo
    float fw = sqrtf(1 - in * in);
    for (int j = 0; j < 2; j++) for (int i = 0; i < 28; i++) {
        float p = i * 0.2244f, q = p + 0.41f, m0 = 10 * cosf(p), n0 = 10 * cosf(q);
        P2 m = pr(ad(c, -in * m0, fw * m0, 10 * sinf(p))), n = pr(ad(c, -in * n0, fw * n0, 10 * sinf(q)));
        uLine(m.x, m.y, n.x, n.y, j ? 3.2f : 6.4f, j ? STEEL : INK);
    }
}
static void strap(P3 h) { P2 a = pr(ad(h, 0, 0, 20)), b = {a.x, -5}; uLine(a.x, a.y, b.x, b.y, 4, INK); uLine(a.x, a.y, b.x, b.y, 1.6f, SUN); }
static void stage(const Iso *s, bool front) {
    float h = s->h;
    bool turn = flip && s->stage == ST_POLE; if (!front) mat(turn ? -s->x1 : s->x0, turn ? -s->x0 : s->x1, s->y0, s->y1);
    switch (s->stage) {
    case ST_BAR: case ST_LOW: { float w = s->stage == ST_BAR ? 45 : 34;
        if (!front) { for (int q = -1; q <= 1; q += 2) tube(V(q * w, -10, 1.5f), V(q * w, 9, 1.5f), 4, MQ_STEELD); tube(V(-w, 0, 2), V(-w, 0, h + 6), 5, MQ_STEEL); }
        else { tube(V(-w - 4, 0, h), V(w + 4, 0, h), 3.5f, MQ_STEEL); tube(V(w, 0, 2), V(w, 0, h + 6), 5, MQ_STEEL); }
        break; }
    case ST_PAR: case ST_PLT: { float x = s->stage == ST_PAR ? 16 : 15, y = s->stage == ST_PAR ? 24 : 12, q = front ? x : -x, w = s->stage == ST_PAR ? 4.5f : 3.5f;
        tube(V(q, -y + 4, 0), V(q, -y + 4, h), w, MQ_STEELD); tube(V(q, y - 4, 0), V(q, y - 4, h), w, MQ_STEELD); tube(V(q, -y - 3, h), V(q, y + 3, h), w, MQ_STEEL); break; }
    case ST_RINGS: { P3 c = V(front ? 16 : -16, 0, h); strap(ad(c, 0, 0, -10)); ring(c, front ? 0.35f : 0.5f); break; }
    case ST_CHAIR:
        if (!front) { tube(V(-20, -16, 1.5f), V(20, -16, 1.5f), 4, MQ_STEELD); tube(V(0, -20, 1.5f), V(0, 14, 1.5f), 4, MQ_STEELD); tube(V(0, -17, 2), V(0, -17, h + 26), 5, MQ_STEEL); box(-9, 9, -15, -11, h - 6, h + 26, PAD_C, PAD_C); tube(V(-16, -17, h - 3), V(16, -17, h - 3), 4, MQ_STEEL); }
        { float q = front ? 16 : -16; tube(V(q, -17, h - 3), V(q, 16, h - 3), 5, PAD_C); tube(V(q, 15, h - 4), V(q, 15, h + 9), 3, MQ_STEEL); }
        break;
    case ST_WALL: if (!front) { P3 a = V(-28, -14, 0), b = V(28, -14, 0), c = V(28, -14, 100), d = V(-28, -14, 100); quad(a, b, c, d, RGB(250, 232, 190)); mqCap(pr(a), pr(b), 1.6f, INK); mqCap(pr(b), pr(c), 1.6f, INK); mqCap(pr(c), pr(d), 1.6f, INK); mqCap(pr(d), pr(a), 1.6f, INK); } break;
    case ST_BENCH: if (!front) { shade(V(0, -30, 0), V(0, 36, 0), 13); for (int q = -1; q <= 1; q += 2) { tube(V(-8, q * 26 + 4, 0), V(-8, q * 26 + 4, h - 5), 4, MQ_STEELD); tube(V(8, q * 26 + 4, 0), V(8, q * 26 + 4, h - 5), 4, MQ_STEELD); } box(-12, 12, -36, 42, h - 6, h, mix(PAD_C, WHITE, 0.15f), PAD_C); } break;
    case ST_NORDIC: if (!front) box(-13, 13, -10, 9, 0, 4, mix(PAD_C, WHITE, 0.15f), PAD_C);
        else { tube(V(-15, -20, 0), V(-15, -20, 14), 4, MQ_STEELD); tube(V(-15, -20, 14), V(15, -20, 14), 7, PAD_C); tube(V(15, -20, 0), V(15, -20, 14), 4, MQ_STEELD); } break;
    case ST_POLE: if (!front) { tube(V(-12, 0, 1.5f), V(12, 0, 1.5f), 4, MQ_STEELD); tube(V(0, -12, 1.5f), V(0, 12, 1.5f), 4, MQ_STEELD); tube(V(0, 0, 0), V(0, 0, h), 5, MQ_STEEL); } break;
    default: break;
    }
}

// ---------- Las posturas ----------
enum { PO_PULL, PO_ROW, PO_MUSCLE, PO_DIP, PO_LSIT, PO_CHAIR, PO_LEGS, PO_LEVER, PO_BACK, PO_CAT, PO_LPULL, PO_PUSH, PO_PIKE, PO_HAND, PO_DRAGON, PO_PISTOL, PO_SHRIMP, PO_NORDIC, PO_FROG, PO_PLANCHE, PO_FLAG };
enum { VP, VP_SUP, VP_WIDE, VP_BAND, VP_PLATE, VP_NEG, VP_SCAP, VP_HANG, VP_ARCHER, VP_CHEST };
enum { VU_ARCHER, VU_DIAMOND, VU_ONE, VU_PSEUDO };
#define LERP(a, b, k) ((a) + ((b) - (a)) * (k))
static float rad(float d) { return d * 0.0174533f; }
static P3 sag(float deg, float r) { return V(0, r * sinf(rad(deg)), -r * cosf(rad(deg))); } // 0, hacia abajo; 90, hacia delante; 180, hacia arriba
static void plate_(P3 c, float r) { // disco de frente, colgado del cinturon
    for (int j = 0; j < 3; j++) { float w = j == 0 ? r : j == 1 ? r - 1.8f : 2.6f; u32 k = j == 1 ? RGB(46, 92, 190) : INK; P2 m = pr(c), p = pr(ad(c, w, 0, 0)); int n = j < 2 ? 14 : 6;
        for (int i = 1; i <= n; i++) { float a = 6.2832f * i / n; P2 q = pr(ad(c, w * cosf(a), 0, w * sinf(a))); uTri(m, p, q, k); p = q; } }
}
static void pose(const Iso *s, bool other, float t, float e, Body *b) {
    const float B = s->h; const int v = s->var; const float d = other ? -1 : 1;
    switch (s->pose) {
    case PO_PULL: {
        const float y0 = v == VP_BAND ? -14 : v == VP_WIDE || v == VP_ARCHER ? -3 : 0; // colgado, debajo de la barra: se ve la cara; al subir se aparta hacia atras
        float w = v == VP_SUP ? 15 : v == VP_WIDE ? 28 : v == VP_ARCHER ? 27 : 20, lo = B - sqrtf(33.8f * 33.8f - (w - 10) * (w - 10) - y0 * y0), hi = B - 4.5f + (v == VP_CHEST ? 9 : 0), k = v == VP_SCAP || v == VP_HANG ? 0 : t;
        b->sh = V(v == VP_ARCHER ? d * 16 * k : 0, LERP(y0, v == VP_BAND ? -13 : -13.5f, smooth(k * 2.2f)), LERP(lo, hi, k)); if (v == VP_SCAP) { b->sh.z += 5 * t - 3; b->sz = 3 - 5 * t; }
        if (v == VP_HANG) { b->sh.z += 0.6f * t; }
        b->hip = ad(b->sh, 0, v == VP_CHEST ? 6.5f + 5 * k : 6.5f, -25);
        b->hd = ad(b->sh, 0, 1, 18); b->look = V(0.45f, 1, v == VP_CHEST ? 0.25f + 0.2f * k : 0.2f);
        EACH {
            b->H[i] = V(Q[i] * w, 0, B); b->ep[i] = v == VP_SUP ? V(Q[i] * 0.15f, 1, -0.6f) : V(Q[i] * 0.6f, 0.2f, -1);
            b->A[i] = V(b->hip.x * 0.8f + Q[i] * 4.5f, v == VP_BAND ? -2 : b->hip.y - 6, b->hip.z - (v == VP_BAND ? 30 : 29)); b->toe[i] = v == VP_BAND ? V(0, 7, -3) : V(0, 2, -7);
        }
        if (v == VP_HANG) EACH { b->A[i].y = LERP(b->hip.y + 1, b->A[i].y, e); b->A[i].z = LERP(5, b->A[i].z, e); b->toe[i] = V(0, LERP(6, 2, e), LERP(-3, -7, e)); if (e < 1) { b->sh.z = LERP(lo + 6, b->sh.z, e / 2 + e * e / 2); b->hip.z = b->sh.z - 25; b->hd.z = b->sh.z + 18; } }
        if (v == VP_NEG) { b->A[1] = mx(b->A[1], V(4, 12, 33), e); b->toe[1] = mx(b->toe[1], V(0, 7, -1.5f), e); b->kp[1] = V(0.3f, 1, 0.5f); b->A[0] = mx(b->A[0], V(-6, b->hip.y - 20, b->hip.z - 24), e); }
        break; }
    case PO_ROW: {
        float z = LERP(12, B - 6, t), y0 = 46; b->sh = V(0, y0 - sqrtf(66 * 66 - z * z) + 2, z); P3 f = V(0, y0, 5), u = un(su(f, b->sh)); b->hip = pl(b->sh, mu(u, 26));
        b->hd = ad(pl(b->sh, mu(u, -17)), 0, 0, 3); b->look = V(0.25f, 0.3f, 1); b->up = mu(u, -1);
        EACH { b->H[i] = V(Q[i] * 17, -4 + 4, B); b->ep[i] = V(Q[i] * 0.6f, -0.1f, -1); b->A[i] = V(Q[i] * 5, y0, 5); b->kp[i] = V(0, 0, 1); b->toe[i] = V(0, 1.5f, 7); }
        break; }
    case PO_MUSCLE: {
        float a = clamp01(t / 0.55f), c = clamp01((t - 0.55f) / 0.45f), over = clamp01((t - 0.42f) / 0.28f);
        b->sh = V(0, LERP(-9, -14, a) + 19 * over, LERP(B - 32, B + 2, a) + 31 * c); b->hip = ad(b->sh, 0, LERP(6, 10, a) - 20 * over + 4 * c, -24);
        b->hd = ad(b->sh, 0, 1 + 7 * over * (1 - c * 0.7f), 17.5f); b->look = V(0.45f, 1, 0.1f - 0.3f * over * (1 - c));
        EACH { b->H[i] = V(Q[i] * 19, 0, B); b->ep[i] = V(Q[i] * 0.7f, LERP(0.2f, -1.3f, over), LERP(-1, 0.5f, over)); b->A[i] = ad(b->hip, Q[i] * 4.5f, LERP(-14, -4, over), -31 - 5 * over); b->toe[i] = V(0, 2, -7); }
        break; }
    case PO_DIP: { // v: 0 recto, 1 inclinado, 2 anillas
        float l = v == 1 ? 20 + 22 * t : v ? 6 + 14 * t : 3 + 8 * t; b->sh = V(0, (v == 1 ? 7 : 1) + (v == 1 ? 7 : 5) * t, B + (v == 2 ? 21 : 31) - 17 * t); b->hip = pl(b->sh, V(0, -26 * sinf(rad(l)), -26 * cosf(rad(l))));
        b->hd = ad(b->sh, 0, 4 + 18 * sinf(rad(l)) * 0.7f, 18 - (v == 1 ? 3 * t : 0)); b->look = V(0.45f, 1, -0.05f - 0.2f * t); b->up = V(0, 0.2f, 1);
        EACH { b->H[i] = V(Q[i] * 16, 0, v == 2 ? B - 10 : B); b->ep[i] = V(Q[i] * (v == 1 ? 0.9f : 0.25f), -1, 0); b->A[i] = ad(b->hip, Q[i] * 3, -18, -27 + Q[i] * 2); b->toe[i] = V(0, -5, -5); }
        break; }
    case PO_LSIT: {
        b->bias[TRUNK] = 40; b->bias[HEAD] = b->bias[ARM1] = 60; // la pierna sale de la cadera, y el brazo de este lado va por delante del muslo
        float w = 0.7f * sinf(t * 3.14f); b->sh = V(0, -1, LERP(B + 30, B + 33.5f, e)); b->hip = V(0, -1, b->sh.z - 26); b->hd = ad(b->sh, 0, 1, 18.5f);
        EACH { b->H[i] = V(Q[i] * 15, 0, B); b->A[i] = V(Q[i] * 4, LERP(22, 37, e), LERP(5, b->hip.z + 2 + w, e)); b->kp[i] = V(0, 0.4f, 1); b->toe[i] = V(0, LERP(7, 3, e), LERP(-2, 7, e)); }
        break; }
    case PO_CHAIR: {
        b->sh = V(0, -6, B + 17); b->hip = V(0, -6 + 4 * t, B - 9 + 2 * t); b->hd = ad(b->sh, 0, 2, 18.5f); b->look = V(0.45f, 1, -0.1f * t);
        EACH { P3 k; b->H[i] = V(Q[i] * 15, 14, B + 3); b->ep[i] = V(Q[i] * 0.3f, -0.4f, -1); k = pl(ad(b->hip, Q[i] * 5, 0, 0), sag(LERP(8, 112, t), 20)); b->A[i] = pl(k, sag(LERP(-14, 4, t), 18.9f)); b->kp[i] = V(0, 1, 0.3f); }
        break; }
    case PO_LEGS: { // colgado: 0 piernas a 90, 1 pies a la barra, 2 rodillas
        float th = v == 1 ? 82 * t : 0, ph = v == 1 ? 187 * t : v == 2 ? 104 * t : 94 * t; // en 0 y 2 el tronco no se mueve
        if (v != 1) b->bias[TRUNK] = 40; // la pierna sale de la cadera, no de encima del tronco
        b->sh = V(0, -17 * sinf(rad(th)), B - 32 + (v == 1 ? 4 * t : 0)); b->hip = pl(b->sh, sag(th, 25.5f));
        b->hd = pl(b->sh, sag(180 + th * 0.35f, 17.5f)); b->look = V(0.45f, 1, v == 1 ? 0.25f * t : 0);
        EACH { b->H[i] = V(Q[i] * (v == 1 ? 23 : 17), 0, B); b->ep[i] = V(Q[i], 0, -0.2f); P3 h = ad(b->hip, Q[i] * 5, 0, 0);
            if (v == 2) { P3 k = pl(h, sag(ph, 20)); b->A[i] = pl(k, sag(LERP(-28, 12, t), 18.9f)); b->toe[i] = V(0, 5, -5); }
            else { b->A[i] = pl(h, sag(LERP(-4, ph, t), LERP(38, v == 1 ? 34 : 38.6f, t))); b->toe[i] = sag(LERP(20, ph + 60, t), 7); if (v == 1) b->kp[i] = V(0, LERP(1, -1, t), 0.3f); } }
        break; }
    case PO_LEVER: { // boca arriba, con la cabeza hacia quien mira: al reves, la barra taparia la cara. v 1, agrupado
        float w = 0.6f * sinf(t * 3.14f); b->sh = V(0, 17 * e, B - LERP(32, 28.5f, e) + w); b->hip = pl(b->sh, sag(-91 * e, 25.5f)); b->hd = pl(b->sh, mx(V(0, -1, 18), V(0, 17.5f, 2.5f), e)); b->look = mx(V(0.45f, -1, 0), V(0.35f, 0.15f, 1), e); b->up = mx(V(0, 0, 1), V(0, 1, 0), e);
        EACH { b->H[i] = V(Q[i] * 17, 0, B); b->ep[i] = V(Q[i], 0.3f, 0); P3 h = ad(b->hip, Q[i] * 5, 0, 0);
            if (v) { P3 k = pl(h, mx(sag(-30, 20), V(0, 11, 16.7f), e)); b->A[i] = pl(k, mx(sag(40, 18.9f), V(0, -18.6f, 3), e)); b->kp[i] = mx(V(0, -1, 0), V(0, 1, 1), e); b->toe[i] = mx(V(0, -4, -6), V(0, -6, 4), e); }
            else { b->A[i] = pl(h, sag(-91 * e, 38.6f)); b->kp[i] = V(0, -0.2f, 1); b->toe[i] = mx(V(0, -5, -4), V(0, -4, 6), e); } }
        break; }
    case PO_BACK: { // boca abajo, con los brazos por detras
        float w = 0.6f * sinf(t * 3.14f), a = LERP(238, 268, e); b->sh = V(0, 17 * LERP(-0.2f, 1, e), B - 28.5f + w); b->hip = pl(b->sh, sag(a, 25.5f)); b->hd = pl(b->sh, mx(sag(a - 180, 18), V(0, 18, 1), e)); b->look = V(0.35f, 1, LERP(-0.2f, -0.35f, e)); b->up = mx(V(0, 0.3f, -1), V(0, 0.5f, 1), e);
        EACH { b->H[i] = V(Q[i] * 13, 0, B); b->ep[i] = V(Q[i], 0, -0.2f); b->A[i] = pl(ad(b->hip, Q[i] * 4.5f, 0, 0), sag(a, 38.6f)); b->kp[i] = V(0, 0, -1); b->toe[i] = V(0, -6, -2); }
        break; }
    case PO_CAT: {
        float a = 318 * t, c = smooth(clamp01(fminf(t / 0.3f, (1 - t) / 0.18f))); // c: lo encogido que va
        P3 dn = sag(a, 1), f = sag(a + 90, 1);
        b->sh = V(0, -17 * sinf(rad(a)), B - 32 + 4 * fabsf(sinf(rad(a)))); b->hip = pl(b->sh, mu(dn, 25)); b->hd = pl(b->sh, mu(dn, -17.5f)); b->look = pl(f, V(0.4f, 0, 0)); b->up = mu(dn, -1);
        EACH { b->H[i] = V(Q[i] * 17, 0, B); b->ep[i] = V(Q[i], 0, 0); P3 h = ad(b->hip, Q[i] * 5, 0, 0); b->A[i] = pl(h, pl(mu(dn, LERP(37, 2, c)), mu(f, LERP(-6, 14, c)))); b->kp[i] = pl(f, mu(dn, -0.6f * c)); b->toe[i] = pl(mu(dn, 6), mu(f, 3)); }
        break; }
    case PO_LPULL:
        b->sh = V(0, -13.5f * smooth(t * 2.2f), LERP(B - 32.5f, B - 4.5f, t)); b->hip = ad(b->sh, 0, 2, -26); b->hd = ad(b->sh, 0, 1, 18); b->look = V(0.45f, 1, 0.2f);
        EACH { b->H[i] = V(Q[i] * 18, 0, B); b->ep[i] = V(Q[i] * 0.6f, 0.2f, -1); b->A[i] = pl(ad(b->hip, Q[i] * 4, 0, 0), sag(LERP(0, 92, e), 38.6f)); b->toe[i] = V(0, LERP(6, 3, e), LERP(-4, 7, e)); b->kp[i] = V(0, 0.4f, 1); }
        break;
    case PO_PUSH: {
        float x = v == VU_ARCHER ? 10.5f * t * d : 0, z = v == VU_ARCHER ? 29 - 16 * t : v == VU_PSEUDO ? 33 - 19.5f * t : v == VU_DIAMOND ? 35.5f - 19.5f * t : 35.5f - 21 * t, y = v == VU_PSEUDO ? 3 + 3 * t : -1 + 1.5f * t;
        b->sh = V(x, y, z); P3 an = V(0, y - 66, 8.5f); b->hip = V(x * 0.62f, LERP(b->sh.y, an.y, 0.39f), 8.5f + (z - 8.5f) * 0.63f);
        b->hd = ad(b->sh, 0, 17.5f, 2.5f); b->look = V(0.3f, 0.9f, -0.3f); b->up = V(0, 0.4f, 0.9f);
        EACH {
            b->H[i] = v == VU_ARCHER ? V(Q[i] * 34, 1, 3.4f) : v == VU_DIAMOND ? V(Q[i] * 3.6f, 2, 3.4f) : V(Q[i] * 13, v == VU_PSEUDO ? -17 : 1, 3.4f); b->ep[i] = V(Q[i] * (v == VU_DIAMOND ? 0.9f : 0.5f), -1, 0.7f);
            b->A[i] = ad(an, Q[i] * (v == VU_ONE ? 17 : 6), 0, 0); b->kp[i] = V(0, 0, -1); b->toe[i] = V(0, 2.5f, -6);
            if (v == VU_ONE && (Q[i] > 0) != other) { b->H[i] = V(Q[i] * 5, 3, 3.4f); b->ep[i] = V(Q[i] * 0.7f, -1, 0.3f); }
            else if (v == VU_ONE) { b->H[i] = V(Q[i] * 3, b->hip.y + 3, b->hip.z + 9.5f); b->ep[i] = V(Q[i], -0.3f, 0.6f); b->bias[ARM0 + i] = 14; }
        }
        break; }
    case PO_PIKE: {
        P3 an = V(0, -36, 7); b->sh = V(0, LERP(-6, 7, t), LERP(27, 17.5f, t)); b->hip = joint(an, b->sh, 38.5f, 25.5f, V(0, -0.2f, 1));
        b->hd = pl(b->sh, mx(V(0, 11, -11), V(0, 16.5f, -4.5f), t)); b->look = V(0.25f, LERP(0.2f, 0.7f, t), -0.8f); b->up = V(0, 1, LERP(-0.5f, 0.4f, t));
        EACH { b->H[i] = V(Q[i] * 15, 17, 3.4f); b->ep[i] = V(Q[i], -0.5f, 0.5f); b->A[i] = ad(an, Q[i] * 6, 0, 0); b->kp[i] = V(0, 0.3f, 1); b->toe[i] = V(0, 4, -5); }
        break; }
    case PO_HAND: { // v 1, sin pared: solo se balancea un poco
        float k = v ? 0 : t, w = v ? 1.2f * sinf(t * 6.28f) : 0; b->sh = V(0, 1 + 0.4f * w, LERP(37, 28.5f, k)); b->hip = V(0, v ? w : -1.5f, b->sh.z + 25.5f); b->hd = V(0, LERP(3, 8, k), b->sh.z - LERP(18, 16.5f, k)); b->look = V(0.45f, 1, -0.15f); b->up = V(0, 0.15f, -1);
        EACH { b->H[i] = V(Q[i] * (v ? 12 : 17), 2, 3.4f); b->ep[i] = V(Q[i], 0.3f, 0); b->A[i] = V(Q[i] * 4, v ? 2 * w : -6.5f, b->hip.z + 38.5f); b->kp[i] = V(0, 1, 0); b->toe[i] = V(0, 1.5f, 7); }
        break; }
    case PO_DRAGON: {
        float a = LERP(72, 9, t); P3 u = V(0, -cosf(rad(a)), sinf(rad(a))); b->sh = V(0, 11, B + 7); b->hip = pl(b->sh, mu(u, 25.5f)); b->hd = V(0, 28, B + 10); b->look = V(0.35f, 0.15f, 1); b->up = V(0, 1, 0);
        EACH { b->H[i] = V(Q[i] * 11, 41, B - 1); b->ep[i] = V(Q[i] * 0.6f, 0.2f, 1); b->A[i] = pl(ad(b->hip, Q[i] * 4, 0, 0), mu(u, 38.6f)); b->kp[i] = V(0, 0.5f, 1); b->toe[i] = mu(u, 7); }
        break; }
    case PO_PISTOL: { int g = other ? 0 : 1; // g: la pierna que trabaja
        b->hip = V(-Q[g] * 1.5f, LERP(-1, -17, t), LERP(43.5f, 16, t)); b->sh = pl(b->hip, V(0, LERP(1, 17, t), LERP(26, 19.5f, t))); b->hd = ad(b->sh, 0, LERP(1, 6, t), 18);
        EACH { b->H[i] = V(Q[i] * 8, b->sh.y + 32, b->sh.z - 1); b->ep[i] = V(Q[i], 0, -0.6f); }
        b->A[g] = V(Q[g] * 3, 0, 5); b->toe[g] = V(0, 8, -2); b->A[1 - g] = V(-Q[g] * 6, LERP(13, 21, t), LERP(9, 15, t)); b->toe[1 - g] = V(0, 4, 6); b->kp[1 - g] = V(0, 0.5f, 1);
        break; }
    case PO_SHRIMP: { int g = other ? 0 : 1;
        b->hip = V(0, LERP(-1, -13, t), LERP(43.5f, 21, t)); b->sh = pl(b->hip, V(0, LERP(2, 17, t), LERP(26, 19.5f, t))); b->hd = ad(b->sh, 0, LERP(1, 5, t), 18);
        EACH { b->H[i] = V(Q[i] * 8, b->sh.y + 32, b->sh.z - 1); b->ep[i] = V(Q[i], 0, -0.6f); }
        b->A[g] = V(Q[g] * 4, 2, 5); b->toe[g] = V(0, 8, -2); P3 k = pl(ad(b->hip, -Q[g] * 5, 0, 0), sag(LERP(4, -24, t), 20)); k.z = fmaxf(k.z, 4.5f);
        b->A[1 - g] = pl(k, V(0, LERP(-17.5f, -18.7f, t), LERP(-6, 2.5f, t))); b->toe[1 - g] = V(0, -5, -4); b->kp[1 - g] = V(0, 1, -0.6f);
        break; }
    case PO_NORDIC: {
        float a = 72 * t; P3 u = V(0, sinf(rad(a)), cosf(rad(a))), k = V(0, 0, 8.5f); b->hip = pl(k, mu(u, 19.8f)); b->sh = pl(b->hip, mu(u, 25.5f)); b->hd = pl(b->sh, pl(mu(u, 17.5f), V(0, 0, 2 * t))); b->look = V(0.35f, 1, -0.1f - 0.25f * t); b->up = pl(u, V(0, 0, 0.5f * t));
        EACH { float c = smooth((t - 0.45f) / 0.5f); b->H[i] = mx(ad(b->sh, Q[i] * 9, 14, -7), V(Q[i] * 14, 53, 3.4f), c); b->ep[i] = V(Q[i] * 0.6f, -0.6f, LERP(-1, 0.3f, c)); b->A[i] = V(Q[i] * 6, -18.5f, 7.5f); b->kp[i] = V(0, 1, -1); b->toe[i] = V(0, -5, -4); }
        break; }
    case PO_FROG: { float w = 0.6f * sinf(t * 3.14f);
        b->sh = V(0, 11, 28 + w); b->hip = V(0, -12, 38 + w); b->hd = V(0, 27, 29 + w); b->look = V(0.35f, 1, -0.45f); b->up = V(0, 0.5f, 1);
        EACH { b->H[i] = V(Q[i] * 13, 4, 3.4f); b->ep[i] = V(Q[i] * 0.7f, -1, 0); b->A[i] = V(Q[i] * 5, -19, LERP(5, 20, e) + w); b->kp[i] = V(Q[i] * 0.8f, 1, -0.2f); b->toe[i] = V(0, -5, -4); b->bias[LEG0 + i] = Q[i] * 4; }
        break; }
    case PO_PLANCHE: { float w = 0.6f * sinf(t * 3.14f); // 0 recta, 1 agrupada, 2 abierta
        b->sh = V(0, 15, 33 + w); b->hip = V(0, v == 1 ? -10 : -10.5f, (v == 1 ? 37 : 34) + w); b->hd = V(0, 32.5f, 35 + w); b->look = V(0.3f, 1, -0.3f); b->up = V(0, 0.4f, 1);
        EACH { b->H[i] = V(Q[i] * 13, 0, 3.4f); b->ep[i] = V(Q[i], 0, 0); P3 h = ad(b->hip, Q[i] * 5, 0, 0);
            if (v == 1) { P3 k = pl(h, V(-Q[i], 13, -15)); b->A[i] = pl(k, V(0, LERP(-14, -18.5f, e), LERP(-12, -2, e))); b->kp[i] = V(0, 1, -0.6f); }
            else { P3 g = v == 2 ? V(Q[i] * 23, -31, 1) : V(-Q[i] * 1.5f, -38.6f, 1); b->A[i] = mx(pl(h, V(0, -14, -17)), pl(h, g), e); b->kp[i] = V(0, 1, -0.6f); }
            b->toe[i] = v == 2 ? V(Q[i] * 3, -6, 0) : V(0, -6, -1); }
        break; }
    case PO_FLAG: { float w = 0.7f * sinf(t * 3.14f), k = e; // tumbado de lado; v 1, piernas abiertas
        P3 u = un(V(d, 0, LERP(-0.8f, 0, k))); P3 c = V(d * 30, 0, 53 + w); b->sh = c; b->hip = pl(c, mu(u, 25.5f)); b->hd = pl(c, mu(u, -16)); b->look = V(0.2f * d, 1, 0); b->up = mu(u, -1);
        b->lat = b->lath = un(V(LERP(0.6f, 0, k), 0, 1));
        EACH { b->H[i] = V(0, 0, 53 + Q[i] * 26); b->ep[i] = V(0, -0.3f, Q[i]); b->A[i] = pl(pl(b->hip, mu(b->lath, Q[i] * 5)), mu(un(pl(u, V(0, 0, v ? Q[i] * 0.45f * k : -Q[i] * 0.03f))), 38.6f)); b->kp[i] = V(0, 1, 0); b->toe[i] = pl(mu(u, 6), V(0, 3, 0)); }
        break; }
    }
}
static const Iso ISO[] = { // hueco de 220x92; az: grados de la camara, 45 en diagonal
    {"CA01", PO_PULL, VP, ST_BAR, 97, .65f, 169, 112.5f, 45, -51, 51, -20, 14}, {"CA02", PO_PULL, VP_SUP, ST_BAR, 97, .65f, 169, 112.5f, 45, -51, 51, -20, 14}, {"CA03", PO_PULL, VP_WIDE, ST_BAR, 97, .65f, 169, 112.5f, 45, -51, 51, -20, 14},
    {"CA04", PO_PULL, VP_BAND, ST_BAR, 97, .65f, 169, 112.5f, 45, -51, 51, -20, 14}, {"CA05", PO_PULL, VP_PLATE, ST_BAR, 97, .65f, 169, 112.5f, 45, -51, 51, -20, 14}, {"CA06", PO_PULL, VP_NEG, ST_BAR, 97, .62f, 171, 115, 45, -51, 51, -20, 37},
    {"CA07", PO_PULL, VP_SCAP, ST_BAR, 97, .65f, 169, 112.5f, 45, -51, 51, -20, 14}, {"CA10", PO_PULL, VP_HANG, ST_BAR, 97, .65f, 169, 112.5f, 45, -51, 51, -20, 14}, {"CA38", PO_PULL, VP_ARCHER, ST_BAR, 97, .61f, 181, 122, 45, -51, 51, -20, 14}, {"CA40", PO_PULL, VP_CHEST, ST_BAR, 97, .61f, 181, 123, 45, -51, 51, -20, 14},
    {"CA08", PO_ROW, 0, ST_LOW, 44, .85f, 116, 64, 65, -40, 40, -46, 56}, {"CA09", PO_MUSCLE, 0, ST_BAR, 86, .56f, 196, 141, 45, -51, 51, -20, 14},
    {"CA11", PO_DIP, 0, ST_PAR, 49, .76f, 141, 95, 45, -28, 28, -32, 30}, {"CA12", PO_DIP, 1, ST_PAR, 49, .76f, 141, 95, 45, -28, 28, -32, 30}, {"CA13", PO_DIP, 2, ST_RINGS, 59, .76f, 141, 96, 45, -32, 32, -34, 24},
    {"CA19", PO_LSIT, 0, ST_PLT, 14, .9f, 116, 74, 45, -26, 26, -24, 46}, {"CA23", PO_CHAIR, 0, ST_CHAIR, 58, .74f, 144, 99, 45, -28, 28, -28, 32},
    {"CA22", PO_LEGS, 0, ST_BAR, 97, .65f, 165, 112, 45, -51, 51, -20, 24}, {"CA24", PO_LEGS, 1, ST_BAR, 97, .65f, 165, 112, 45, -51, 51, -20, 24}, {"CA42", PO_LEGS, 2, ST_BAR, 97, .65f, 165, 112, 45, -51, 51, -20, 24},
    {"CA20", PO_LEVER, 0, ST_BAR, 88, .66f, 170, 107, 45, -51, 51, -34, 34}, {"CA33", PO_LEVER, 1, ST_BAR, 88, .66f, 170, 107, 45, -51, 51, -24, 24}, {"CA35", PO_BACK, 0, ST_BAR, 88, .66f, 170, 107, 45, -51, 51, -34, 34},
    {"CA34", PO_CAT, 0, ST_BAR, 97, .65f, 168, 112, 45, -51, 51, -24, 24}, {"CA39", PO_LPULL, 0, ST_BAR, 97, .65f, 160, 112, 45, -51, 51, -20, 28},
    {"CA14", PO_PUSH, VU_DIAMOND, ST_NONE, 0, 1, 129, 56, 45, -34, 34, -78, 30}, {"CA16", PO_PUSH, VU_ONE, ST_NONE, 0, 1, 129, 56, 45, -34, 34, -78, 30}, {"CA31", PO_PUSH, VU_PSEUDO, ST_NONE, 0, 1, 129, 56, 45, -34, 34, -74, 34},
    {"CA15", PO_PIKE, 0, ST_NONE, 0, .95f, 116, 65, 45, -28, 28, -48, 36}, {"CA17", PO_HAND, 0, ST_WALL, 0, .74f, 148, 101, 45, -30, 30, -16, 26}, {"CA18", PO_HAND, 1, ST_NONE, 0, .74f, 148, 101, 45, -26, 26, -26, 26},
    {"CA21", PO_DRAGON, 0, ST_BENCH, 22, .72f, 152, 96, 45, -20, 20, -62, 50}, {"CA25", PO_PISTOL, 0, ST_NONE, 0, .82f, 134, 88, 45, -26, 26, -28, 36}, {"CA41", PO_SHRIMP, 0, ST_NONE, 0, .82f, 134, 88, 45, -26, 26, -48, 34},
    {"CA26", PO_NORDIC, 0, ST_NORDIC, 0, .82f, 116, 78, 45, -28, 28, -30, 66}, {"CA27", PO_FROG, 0, ST_NONE, 0, 1.1f, 98, 53, 45, -28, 28, -30, 36},
    {"CA28", PO_PLANCHE, 1, ST_NONE, 0, 1.05f, 104, 55, 45, -28, 28, -36, 40}, {"CA29", PO_PLANCHE, 2, ST_NONE, 0, .92f, 124, 63, 45, -34, 34, -56, 40}, {"CA30", PO_PLANCHE, 0, ST_NONE, 0, .98f, 119, 58, 45, -28, 28, -60, 40},
    {"CA36", PO_FLAG, 1, ST_POLE, 96, .72f, 194, 88, 22, -16, 100, -16, 16}, {"CA37", PO_FLAG, 0, ST_POLE, 96, .72f, 194, 88, 22, -16, 100, -16, 16},
    {"CA32", PO_PUSH, VU_ARCHER, ST_NONE, 0, 1, 129, 45, 45, -48, 48, -78, 26},
};
static const Iso *isoOf(const char *c) { for (int i = 0; i < (int)(sizeof ISO / sizeof *ISO); i++) if (!strcmp(ISO[i].code, c)) return &ISO[i]; return NULL; }
bool isoHas(const char *c) { return isoOf(c); }
static const Iso *drawn;
static void paint(bool front, float x, float y) { bodyAt(x, y, drawn->z * isoZoom, NULL); stage(drawn, front); }
static void layer(bool front, float x, float y) {
#ifdef __3DS__ // en el ordenador, sin imagen: se pinta todo cada vez
    bool done = isoZoom == 1 && isoCapa(drawn->code, flip, front, x, y, paint);
    bodyAt(x, y, drawn->z * isoZoom, NULL);
    if (done) return;
#endif
    paint(front, x, y);
}
void isoDraw(const char *c, float x, float y, const ArtLoad *l, int f) {
    const Iso *s = isoOf(c); float t, e; Body b = stand_();
    if (!s) return;
    artTime(c, f, &t, &e); e = smooth(s->pose == PO_PULL && s->var == VP_NEG ? e : e);
    ca = cosf(rad(s->az)); sa_ = sinf(rad(s->az)); cx = s->cx; cy = s->cy; flip = l && l->other; if (flip && s->stage == ST_POLE) { cx -= 82; cy += 14; }
    bodyAt(x, y, s->z * isoZoom, NULL);
    pose(s, l && l->other, t, e, &b);
    drawn = s; layer(false, x, y);
    if (s->stage != ST_BENCH) shadow(&b); // el banco ya lleva la suya
    const bool split = s->stage == ST_PAR || s->stage == ST_PLT || s->stage == ST_RINGS; // la mano de alla queda detras del cuerpo
    if (split) fist(b.H[0]);
    if (s->var == VP_NEG && s->pose == PO_PULL) box(-9, 14, 7, 25, 0, 28, RGB(244, 214, 150), RGB(222, 180, 104));
    P3 g[2] = {V(-8.5f, 2, b.A[0].z - 8.5f), V(8.5f, 2, b.A[0].z - 8.5f)};
    bool band = s->pose == PO_PULL && s->var == VP_BAND;
    body(&b);
    if (band) for (int j = 0; j < 2; j++) mqCap(pr(g[0]), pr(g[1]), j ? 2.4f : 5, j ? SKY : INK);
    if (s->pose == PO_PULL && s->var == VP_PLATE) { P3 p = V(0, b.hip.y + 12, b.hip.z - 15); for (int q = -1; q <= 1; q += 2) { P2 m = pr(ad(b.hip, q * 6, 5, 2)), n = pr(ad(p, 0, 0, 3)); uLine(m.x, m.y, n.x, n.y, 2, INK); } plate_(p, 11.5f); }
    layer(true, x, y);
    if (band) { // de la barra a las suelas, por delante del cuerpo
        P3 l0 = V(-7, 1.5f, s->h), r0 = V(-4.5f, 1.5f, s->h);
        for (int j = 0; j < 2; j++) { float w = j ? 2.4f : 5; u32 k = j ? SKY : INK; mqCap(pr(l0), pr(g[0]), w, k); mqCap(pr(r0), pr(g[1]), w, k); }
        P2 p = pr(V(-5.7f, 0, s->h)); uDisc(p.x, p.y, 5, INK); uDisc(p.x, p.y, 3.5f, SKY);
    }
    if (split) fist(b.H[1]); else if (s->stage == ST_BAR || s->stage == ST_LOW) fists(&b);
}
