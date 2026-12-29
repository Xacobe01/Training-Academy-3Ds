// El cuerpo y las piezas de los dibujos de lado. Ver cuerpo.h.
#include <math.h>
#include "cuerpo.h"
#define FIXED(r, g, b) ((u32)(r) | (u32)(g) << 8 | (u32)(b) << 16 | 255u << 24) // como RGB, pero vale fuera de una funcion
const Look COACH = {FIXED(190, 98, 56), FIXED(156, 74, 42), FIXED(250, 132, 30), FIXED(70, 76, 96), 0, true};
static float ox, oy, k = 1; // origen y escala
static const Look *lk = &COACH;
void bodyAt(float x, float y, float scale, const Look *l) { ox = x; oy = y; k = scale; lk = l ? l : &COACH; }
void bodyShift(float dx) { ox += dx * k; }
void uDisc(float x, float y, float r, u32 c) { disc(ox + x * k, oy + y * k, r * k, c); }
void uLine(float x0, float y0, float x1, float y1, float t, u32 c) { line(ox + x0 * k, oy + y0 * k, ox + x1 * k, oy + y1 * k, t * k, c); }
void uRect(float x, float y, float w, float h, u32 c) { rect(ox + x * k, oy + y * k, w * k, h * k, c); }
void uBox(float x, float y, float w, float h, float r, u32 c) { rrect(ox + x * k, oy + y * k, w * k, h * k, r * k, c); }
void uOutline(float x, float y, float w, float h, float r, float t, u32 l, u32 f) { outline(ox + x * k, oy + y * k, w * k, h * k, r * k, t * k, l, f); }
void uTri(P2 a, P2 b, P2 d, u32 c) { tri(ox + a.x * k, oy + a.y * k, ox + b.x * k, oy + b.y * k, ox + d.x * k, oy + d.y * k, c); }
P2 mqPolar(P2 o, float r, float deg) { float a = deg * 0.0174533f; return (P2){o.x + r * cosf(a), o.y + r * sinf(a)}; }
P2 mqLerp2(P2 a, P2 b, float t) { return (P2){a.x + (b.x - a.x) * t, a.y + (b.y - a.y) * t}; }
// Codo o rodilla de un miembro de dos huesos: del hombro a a la mano b. side: a que lado se dobla.
P2 mqJoint(P2 a, P2 b, float l1, float l2, float side) {
    float dx = b.x - a.x, dy = b.y - a.y, d = sqrtf(dx * dx + dy * dy);
    if (d > l1 + l2 - 0.01f) d = l1 + l2 - 0.01f;
    if (d < 1) d = 1;
    float u = (d * d + l1 * l1 - l2 * l2) / (2 * d), h2 = l1 * l1 - u * u, h = h2 > 0 ? sqrtf(h2) : 0, k = sqrtf(dx * dx + dy * dy);
    if (k < 1) k = 1;
    dx /= k; dy /= k;
    return (P2){a.x + dx * u - dy * h * side, a.y + dy * u + dx * h * side};
}
void mqCap(P2 a, P2 b, float w, u32 c) { uLine(a.x, a.y, b.x, b.y, w, c); uDisc(a.x, a.y, w / 2, c); uDisc(b.x, b.y, w / 2, c); }
void mqTube(P2 a, P2 b, float w, u32 c) { mqCap(a, b, w + 3, INK); mqCap(a, b, w, c); }
void mqCable(P2 a, P2 b) { uLine(a.x, a.y, b.x, b.y, 1.5f, INK); }
void mqPulley(P2 c) { uDisc(c.x, c.y, 5.5f, INK); uDisc(c.x, c.y, 4, MQ_STEEL); uDisc(c.x, c.y, 1.5f, INK); }
void mqRoller(P2 c, float r) { uDisc(c.x, c.y, r + 1.5f, INK); uDisc(c.x, c.y, r, MQ_PAD); uDisc(c.x, c.y, 1.5f, INK); }
void mqGround(float x0, float x1, float y) { uBox(x0, y - 1, x1 - x0, 4, 2, INK); }
void mqArm(P2 sh, P2 el, P2 ha) {
    mqCap(sh, el, 9.5f, INK); mqCap(el, ha, 9.5f, INK);
    mqCap(el, ha, 6.5f, lk->skin); mqCap(sh, el, 6.5f, lk->skin);
    mqCap(sh, mqLerp2(sh, el, 0.45f), 6.5f, lk->shirt);
    uDisc(ha.x, ha.y, 4.6f, INK); uDisc(ha.x, ha.y, 3.2f, lk->skin);
}
void mqArmTo(P2 sh, P2 ha, float side) { mqArm(sh, mqJoint(sh, ha, UARM, FARM, side), ha); }
void mqLeg(P2 hip, P2 kn, P2 an, float toe) { // toe: hacia donde mira la punta del pie
    mqCap(hip, kn, 12.5f, INK); mqCap(kn, an, 10.5f, INK);
    if (toe > 800) { // de espaldas: se ve el talon
        mqCap(kn, an, 7.5f, lk->pants); mqCap(hip, kn, 9.5f, lk->pants);
        uBox(an.x - 5, an.y - 1.5f, 10, 7.5f, 3, INK); uBox(an.x - 3.5f, an.y, 7, 4.5f, 2, WHITE);
        return;
    }
    P2 t = mqPolar(an, 7.5f, toe);
    mqCap(an, t, 8, INK);
    mqCap(kn, an, 7.5f, lk->pants); mqCap(hip, kn, 9.5f, lk->pants);
    mqCap(an, t, 5, WHITE);
}
void mqLegTo(P2 hip, P2 an, float side, float toe) { mqLeg(hip, mqJoint(hip, an, THIGH, SHIN, side), an, toe); }
void mqTorso(P2 hip, P2 mid, P2 sh) { mqCap(hip, mid, 17, INK); mqCap(mid, sh, 17, INK); mqCap(hip, mid, 14, lk->shirt); mqCap(mid, sh, 14, lk->shirt); }
static void mqNeck(P2 sh, P2 hd) { P2 a = mqLerp2(sh, hd, 0.35f); uLine(a.x, a.y, hd.x, hd.y, 9, INK); uLine(a.x, a.y, hd.x, hd.y, 6, lk->skinD); }
// Cabeza de perfil. dir: hacia donde mira (grados). Sin dir (900), de espaldas; 901, de frente.
void mqHead(P2 sh, P2 c, float dir) {
    mqNeck(sh, c);
    uDisc(c.x, c.y, 10.5f, INK);
    if (dir > 800) {
        uDisc(c.x, c.y, 9, lk->skin);
        if (dir < 901) { for (int s = -1; s <= 1; s += 2) uDisc(c.x + s * 9.5f, c.y + 1, 2.5f, lk->skinD); return; }
        if (dir > FACE_FRONT) { // de frente y tumbada
            float a = dir - FACE_FRONT;
            P2 m = mqPolar(c, 6.2f, a + 90);
            mqCap(mqPolar(m, 1.8f, a), mqPolar(m, -1.8f, a), 6.5f, INK); mqCap(mqPolar(m, 1.5f, a), mqPolar(m, -1.5f, a), 1.8f, lk->skin);
            for (int s = -1; s <= 1; s += 2) {
                P2 e = mqPolar(c, s * 3.8f, a), b0 = mqPolar(mqPolar(c, s * 1.5f, a), 2.5f, a - 90), b1 = mqPolar(mqPolar(c, s * 6.5f, a), 4.5f, a - 90);
                uDisc(e.x, e.y, 1.5f, INK); uLine(b0.x, b0.y, b1.x, b1.y, 2, INK);
            }
            return;
        }
        uBox(c.x - 4.5f, c.y + 3, 9, 7, 3, INK); uBox(c.x - 2.5f, c.y + 4.5f, 5, 2, 1, lk->skin);
        for (int s = -1; s <= 1; s += 2) { uBox(c.x + s * 3.8f - 1.2f, c.y - 1.5f, 2.4f, 3, 1.2f, INK); uLine(c.x + s * 1.5f, c.y - 2.5f, c.x + s * 6.5f, c.y - 4.5f, 2, INK); }
        return;
    }
    P2 no = mqPolar(c, 10, dir + 6), ch = mqPolar(c, 8, dir + 48), ey = mqPolar(c, 5.5f, dir - 12), b0 = mqPolar(c, 3.5f, dir - 50), b1 = mqPolar(c, 8.5f, dir - 22);
    uDisc(no.x, no.y, 3.4f, INK);
    uDisc(c.x, c.y, 9, lk->skin);
    uDisc(no.x, no.y, 2, lk->skin);
    uDisc(ch.x, ch.y, 4.2f, INK); // perilla
    uDisc(ey.x, ey.y, 1.5f, INK);
    uLine(b0.x, b0.y, b1.x, b1.y, 2, INK);
    P2 e = mqPolar(c, 2.5f, dir + 150);
    uDisc(e.x, e.y, 2.3f, lk->skinD); // oreja
}
