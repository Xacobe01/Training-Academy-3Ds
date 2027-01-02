// Los dibujos de los ejercicios. Ver dib_ejercicios.h.
// Regla de color: coral = lo que se mueve al empujar; gris = lo fijo; morado = donde te apoyas; azul = mancuernas.
#include <math.h>
#include <string.h>
#include "cuerpo.h"
#include "dib_ejercicios.h"
static void mqSeatAt(float x, float y, float w) { uOutline(x, y, w, 8, 3.5f, 1.5f, INK, MQ_PAD); }
// ---------- Piezas sueltas ----------
static int kilos(const ArtLoad *l) { return l->up + l->down; }
static u32 plateCol(const ArtLoad *l) { return l->cDown ? l->cDown : l->cUp ? l->cUp : RGB(52, 104, 196); }
// Una mancuerna de cara: se ve el disco del extremo.
static void bellEnd(P2 c, const ArtLoad *l) {
    float r = 5.5f + 3 * sqrtf(fminf(1, kilos(l) / 2 / 4000.0f));
    uDisc(c.x, c.y, r + 1.5f, INK); uDisc(c.x, c.y, r, SKY); uDisc(c.x, c.y, 2, INK);
}
// Una mancuerna de lado, con el mango en la direccion deg.
static void bellSide(P2 c, const ArtLoad *l, float deg) {
    float r = 4 + 3 * sqrtf(fminf(1, kilos(l) / 2 / 4000.0f));
    P2 a = mqPolar(c, 7, deg), b = mqPolar(c, -7, deg);
    mqTube(a, b, 2.5f, MQ_STEEL);
    for (int s = -1; s <= 1; s += 2) {
        P2 m = mqPolar(c, s * 7.5f, deg), p = mqPolar(m, r, deg + 90), q = mqPolar(m, -r, deg + 90);
        uLine(p.x, p.y, q.x, q.y, 7, INK);
        p = mqPolar(m, r - 1.5f, deg + 90); q = mqPolar(m, 1.5f - r, deg + 90);
        uLine(p.x, p.y, q.x, q.y, 4, SKY);
    }
}
// Entre las dos vistas: w = 1 de cara, 0 de lado. Los discos se estrechan y se separan.
static void bellTurn(P2 c, const ArtLoad *l, float deg, float w) {
    float r = 4 + 1.5f * w + 3 * sqrtf(fminf(1, kilos(l) / 2 / 4000.0f)), h = 2 + (r - 2) * w, d = 7.5f * (1 - w);
    mqTube(mqPolar(c, d, deg), mqPolar(c, -d, deg), 2.5f, MQ_STEEL);
    for (int s = -1; s <= 1; s += 2) {
        P2 m = mqPolar(c, s * d, deg), p = mqPolar(m, r - h, deg + 90), q = mqPolar(m, h - r, deg + 90);
        mqCap(p, q, h * 2 + 3, INK); mqCap(p, q, h * 2, SKY);
    }
}
// Una barra de cara, con sus discos.
static void barDisc(P2 c, const ArtLoad *l, float r) {
    u32 col = plateCol(l);
    uDisc(c.x, c.y, r, INK); uDisc(c.x, c.y, r - 1.7f, col); uDisc(c.x, c.y, r * 0.55f, mix(col, INK, 0.28f));
    uDisc(c.x, c.y, 3.8f, INK); uDisc(c.x, c.y, 2.3f, MQ_STEEL);
}
static void barEnd(P2 c, const ArtLoad *l, float max) { barDisc(c, l, 7 + (max - 7) * sqrtf(fminf(1, kilos(l) / 10000.0f))); }
static P2 add(P2 a, float x, float y) { return (P2){a.x + x, a.y + y}; }
// El tronco de frente: a y b, los hombros. Todo el borde primero, y la camiseta encima.
static void bust(P2 hip, P2 mid, P2 sh, P2 a, P2 b) { mqCap(a, b, 14, INK); mqTorso(hip, mid, sh); mqCap(a, b, 11, COACH.shirt); }
// El puño cerrado sobre una barra que pasa por delante del brazo.
static void fist(P2 ha) { uDisc(ha.x, ha.y, 4.6f, INK); uDisc(ha.x, ha.y, 3.2f, COACH.skin); }
// Un agarre suelto: el mango en la mano y un triangulo cuya punta sigue al cable, que viene de from. w: medio mango.
static void stirrup(P2 from, P2 ha, float w, float len) {
    float a = atan2f(from.y - ha.y, from.x - ha.x) * 57.29578f;
    P2 tip = mqPolar(ha, len, a), g0 = mqPolar(ha, w, a + 90), g1 = mqPolar(ha, w, a - 90);
    mqCable(from, tip);
    uLine(tip.x, tip.y, g0.x, g0.y, 2.2f, INK); uLine(tip.x, tip.y, g1.x, g1.y, 2.2f, INK); uDisc(tip.x, tip.y, 1.8f, INK);
    mqTube(g0, g1, 2.4f, CORAL);
}
static float smooth(float t) { t = clamp01(t); return t * t * (3 - 2 * t); }

// ---------- En la barra fija, de frente ----------
enum { PU, PU_SUP, PU_WIDE, PU_BAND, PU_PLATE, PU_NEG, PU_SCAP, PU_HANG, PU_CHEST, PU_ARCHER };
static void dPullUp(int var, const ArtLoad *l, float t, float e) {
    const float c0 = 161, by = 32, gy = 129;
    float cx = c0 + (var == PU_ARCHER ? (l->other ? -12 : 12) * t : 0); // arqueras: el cuerpo va hacia una mano
    float hx = var == PU_ARCHER ? 33 : var == PU_SUP ? 10 : var == PU_WIDE ? 25 : var == PU_CHEST ? 22 : var == PU_BAND ? 21 : 16, arm = var == PU_ARCHER ? 35 : 32.5f, reach = sqrtf(arm * arm - (hx - 9) * (hx - 9));
    float low = by + reach, sy = low, dip = 0; // hombros
    if (var == PU_SCAP) dip = 6 * (1 - t);  // los brazos no cambian: sube el cuerpo entre ellos
    else if (var == PU_HANG) dip = 1.5f * t; // respira, colgado
    else sy = low + ((var == PU_CHEST ? by - 3 : by + 4.5f) - low) * t;
    float stand = 0; // colgarse: de pie, brazos arriba, y se encogen las piernas
    if (var == PU_HANG) stand = 1 - smooth(e * 2 - 1);
    float ty = sy + dip, hy = ty + 25;
    mqGround(c0 - 72, c0 + 72, gy);
    for (int s = -1; s <= 1; s += 2) mqTube((P2){c0 + s * 58, gy - 2}, (P2){c0 + s * 58, by - 8}, 5, MQ_STEEL);
    float up = 0; // negativas: un pie empuja en el cajon
    if (var == PU_NEG) {
        up = e;
        uOutline(cx + 8, 106, 34, gy - 106, 2, 1.5f, INK, TRACK); uLine(cx + 10, 113, cx + 40, 113, 1.5f, SUN_E);
    }
    for (int s = -1; s <= 1; s += 2) {
        P2 hip = {cx + s * 5.5f, hy}, kn = {cx + s * 7, hy + 19}, an = {cx + s * 5.5f, hy + 26}; // encogidas hacia atras
        if (var == PU_BAND) { an = (P2){cx + s * 5, hy + 30}; kn = (P2){cx + s * 6, hy + 16}; } // juntas y casi rectas
        if (stand > 0) { an = mqLerp2(an, (P2){cx + s * 7, gy - 6}, stand); kn = mqLerp2(kn, (P2){cx + s * 7, (hy + gy - 6) / 2}, stand); }
        if (up > 0 && s > 0) { an = mqLerp2(an, (P2){cx + 22, 100}, up); kn = mqLerp2(kn, mqJoint(hip, (P2){cx + 22, 100}, THIGH, SHIN, -1), up); }
        mqLeg(hip, kn, an, 90 - s * 25);
    }
    if (var == PU_PLATE) { // el disco cuelga del cinturon
        uLine(cx - 6, hy + 1, cx, hy + 14, 1.5f, INK); uLine(cx + 6, hy + 1, cx, hy + 14, 1.5f, INK);
        barEnd((P2){cx, hy + 21}, l, 13);
    }
    P2 sh = {cx, ty}, hd = {cx, ty - 19 + (var == PU_SCAP ? 1.5f * (1 - t) : 0)};
    bust((P2){cx, hy}, (P2){cx, ty + 12}, (P2){cx, ty + 2}, (P2){cx - 7, ty + 1}, (P2){cx + 7, ty + 1});
    mqHead(sh, hd, FACE_FRONT);
    float hang = var == PU_HANG ? smooth(e * 2) : 1; P2 hand[2];
    for (int s = -1; s <= 1; s += 2) {
        P2 a = {cx + s * 9, sy}, ha = {c0 + s * hx, by};
        if (hang < 1) { float d = 78 - 155.5f * hang; ha = mqPolar(a, 32.5f, s > 0 ? d : 180 - d); } // suben por los lados
        P2 el = mqJoint(a, ha, var == PU_ARCHER ? 18 : 17, var == PU_ARCHER ? 17.5f : 16, s);
        if (var == PU_SUP) el = add(mqLerp2(a, ha, 0.5f), s * 3, 11 * t); // los codos van hacia delante
        mqArm(a, el, ha); hand[s > 0] = ha;
    }
    if (var == PU_BAND) { // la goma, un aro con los dos pies dentro: se acorta y se ensancha al subir
        float fy = hy + 36.5f, w = 10.5f + 1.5f * t, g = 2.2f + 0.6f * t; // los dos ramales pasan a los lados de la cara
        for (int j = 0; j < 2; j++) {
            float th = j ? g : g + 2.2f; u32 c = j ? SKY : INK;
            mqCap((P2){cx - w, fy}, (P2){cx + w, fy}, th, c);
            for (int s = -1; s <= 1; s += 2) mqCap((P2){c0 + s * 7.5f, by + 2}, (P2){cx + s * w, fy}, th, c);
        }
    }
    mqTube((P2){c0 - 62, by}, (P2){c0 + 62, by}, 3.5f, MQ_STEEL);
    if (var == PU_BAND) { // el nudo: da la vuelta a la barra y pasa por dentro de si misma
        uBox(c0 - 10.5f, by - 1.2f, 21, 5.4f, 2, INK);
        for (int s = -1; s <= 1; s += 2) uBox(c0 + s * 7.5f - 3.4f, by - 4, 6.8f, 9, 2.5f, INK);
        uBox(c0 - 8, by, 16, 3, 1, SKY);
        for (int s = -1; s <= 1; s += 2) uBox(c0 + s * 7.5f - 2.2f, by - 2.7f, 4.4f, 6.4f, 1.5f, SKY);
    }
    for (int k = 0; k < 2; k++) {
        if (hang > 0.9f) fist(hand[k]);
        if (var == PU_SUP) uLine(hand[k].x - 2.4f, hand[k].y - 1, hand[k].x + 2.4f, hand[k].y - 1, 1.2f, COACH.skinD); // el dorso de la mano
    }
}
// Remo invertido: tabla recta bajo una barra baja, talones en el suelo.
static void dInvRow(float t) {
    P2 bar = {95, 37}, heel = {141, 82}, sh;
    sh.y = 62.5f - 14 * t; sh.x = heel.x - sqrtf(67 * 67 - (heel.y - sh.y) * (heel.y - sh.y));
    float a = atan2f(sh.y - heel.y, sh.x - heel.x) * 57.29578f; // del talon al hombro
    P2 hip = mqPolar(heel, 41, a), hd = mqPolar(sh, 18, a);
    mqGround(30, 190, 88);
    mqTube((P2){bar.x, 86}, (P2){bar.x, 12}, 5, MQ_STEEL); mqTube((P2){bar.x - 20, 85}, (P2){bar.x + 20, 85}, 3, MQ_STEEL);
    mqLeg(hip, mqPolar(heel, 20, a), heel, -80);
    mqTorso(hip, mqLerp2(hip, sh, 0.5f), sh); mqHead(sh, hd, a + 90);
    uDisc(bar.x, bar.y, 5.5f, INK); uDisc(bar.x, bar.y, 4, MQ_STEELD);
    mqArm(sh, mqJoint(sh, bar, 17, 16.5f, 1), bar);
}

// ---------- Press en banco, de lado ----------
enum { BP_BELL = 0, BP_BAR = 1, BP_RAIL = 2 };
// tilt: grados del respaldo; negativo, cabeza abajo
static void dBench(float tilt, int load, bool floor, bool close, const ArtLoad *l, float t) { // close: manos juntas, los codos pegados y la barra mas abajo
    bool dec = tilt < 0;
    P2 hip = {dec ? 112 : 106, floor ? 77 : dec ? 50 : tilt > 0 ? 65 : 56};
    float a = 180 + tilt; // de la cadera a la cabeza
    P2 sh = mqPolar(hip, 26, a), hd = mqPolar(sh, 18, a);
    mqGround(30, 190, 88);
    P2 b0 = mqPolar(hip, 12, a - 90), b1 = mqPolar(mqPolar(hip, 53, a), 12, a - 90), mid = mqLerp2(b0, b1, 0.6f);
    if (load == BP_RAIL) mqTube((P2){sh.x + 5, 86}, (P2){sh.x + 5, 3}, 4, MQ_STEEL);
    if (!floor) {
        mqTube((P2){dec ? 132 : 116, 86}, (P2){dec ? 126 : 112, b0.y + 4}, 4, MQ_STEEL); mqTube((P2){mid.x - 4, 86}, mid, 4, MQ_STEEL); mqTube((P2){mid.x - 14, 85}, (P2){dec ? 138 : 122, 85}, 3, MQ_STEEL);
        if (load == BP_BAR) { mqTube((P2){hd.x - 16, 86}, (P2){hd.x - 16, sh.y - 32}, 4, MQ_STEEL); mqTube((P2){hd.x - 16, sh.y - 32}, (P2){hd.x - 10, sh.y - 31}, 3, MQ_STEEL); }
        mqTube(b0, b1, 5, MQ_PAD);
        if (tilt > 0) mqTube(add(hip, -2, 11), add(hip, 14, 9), 5, MQ_PAD);
    }
    if (dec) { // las piernas, sujetas en el rodillo
        P2 kn = mqPolar(hip, THIGH, tilt - 6), an = mqPolar(kn, SHIN, 78);
        mqTube((P2){132, 80}, add(an, -7, -4), 3, MQ_STEEL); mqTube(b0, add(kn, -1, 10), 5, MQ_PAD);
        mqLeg(hip, kn, an, 20); mqRoller(add(an, 5, -8), 4);
    } else if (floor) mqLeg(hip, add(hip, 15, -14), (P2){hip.x + 27, 82}, 0);
    else mqLeg(hip, add(hip, 20, tilt > 0 ? -3 : 2), (P2){hip.x + (tilt > 0 ? 24 : 18), 82}, 0);
    mqTorso(hip, mqLerp2(hip, sh, 0.5f), sh); mqHead(sh, hd, a + 90);
    P2 el = mqLerp2(add(sh, 7, dec ? 0 : 4), add(sh, load == BP_RAIL ? 5 : 3, -14.5f), t), ha = mqLerp2(add(sh, load == BP_RAIL ? 5 : 8, dec ? -14 : -10), add(sh, load == BP_RAIL ? 5 : 4, -28.5f), t);
    if (close) { ha = mqLerp2(add(sh, 14, -9), add(sh, 5, -28.5f), t); el = mqJoint(sh, ha, 15, 14, 1); }
    if (floor) { el = mqLerp2(add(sh, 8, 6), add(sh, 3, -14.5f), t); ha = mqLerp2(add(sh, 9, -8), add(sh, 4, -28.5f), t); } // los brazos tocan el suelo
    if (load == BP_BELL) bellEnd(add(ha, -5 + 2 * t, -1.5f), l); // la otra mano, detras
    mqArm(sh, el, ha);
    if (load == BP_BELL) bellEnd(ha, l); else barEnd(ha, l, 15);
}

// ---------- De puntillas ----------
enum { CR_FREE, CR_BAR, CR_BELL, CR_RAIL };
static void dCalf(int var, const ArtLoad *l, float t) {
    const float gy = 102;
    bool step = var != CR_FREE; // con peso, la punta va en un escalon y el talon baja de el
    P2 toe = {128, gy - 3.5f - (step ? 6 : 0)};
    float a = step ? -20 + 62 * t : 42 * t;
    P2 an = mqPolar(toe, 7.5f, 180 + a), kn = add(an, 1, -20), hip = add(kn, 0, -20.5f), sh = add(hip, 2, -20), hd = add(sh, 3, -15.5f);
    mqGround(76, 188, gy);
    if (step) uOutline(toe.x - 5.5f, gy - 6, 26, 6, 1, 1.5f, INK, TRACK);
    if (var == CR_FREE) mqTube((P2){154, gy - 2}, (P2){154, 6}, 6, MQ_STEEL);
    if (var == CR_RAIL) mqTube((P2){sh.x - 7, gy - 2}, (P2){sh.x - 7, 4}, 4, MQ_STEEL);
    mqLeg(hip, kn, an, a);
    mqTorso(hip, mqLerp2(hip, sh, 0.5f), sh); mqHead(sh, hd, 8);
    if (var == CR_FREE) mqArm(sh, mqJoint(sh, (P2){150, sh.y + 7}, UARM, FARM, 1), (P2){150, sh.y + 7});
    else if (var == CR_BELL) { P2 ha = add(sh, 1, 28); mqArm(sh, add(sh, 0, 15), ha); bellSide(add(ha, 0, 1), l, 0); uDisc(ha.x, ha.y, 3.4f, COACH.skin); }
    else { P2 b = add(sh, -7, -4); mqArm(sh, add(sh, -5, 14), add(b, 5, 2)); barEnd(b, l, 13); } // el disco queda por fuera de la mano
}

// ---------- Curl ----------
static void dInclineCurl(const ArtLoad *l, float t) {
    P2 hip = {104, 63}, sh = mqPolar(hip, 26, 180 + 52), hd = mqPolar(sh, 18, 180 + 60);
    mqGround(40, 180, 88);
    P2 b0 = mqPolar(hip, 12, 142), b1 = mqPolar(mqPolar(hip, 47, 232), 12, 142);
    mqTube((P2){112, 86}, (P2){108, 76}, 4, MQ_STEEL); mqTube((P2){76, 86}, mqLerp2(b0, b1, 0.55f), 4, MQ_STEEL); mqTube((P2){70, 85}, (P2){122, 85}, 3, MQ_STEEL);
    mqTube(b0, b1, 5, MQ_PAD); mqTube(add(hip, -4, 11), add(hip, 14, 10), 5, MQ_PAD);
    mqLeg(hip, add(hip, 21, -1), (P2){126, 82}, 0);
    mqTorso(hip, mqLerp2(hip, sh, 0.5f), sh); mqHead(sh, hd, -10);
    P2 el = add(sh, 1, 15), ha = mqPolar(el, FARM, 90 - 145 * t); // el codo no se mueve
    mqArm(sh, el, ha); bellEnd(ha, l);
}
static void dPreacher(bool one, const ArtLoad *l, float t) {
    P2 hip = {84, 66}, sh = {90, 41}, hd = {96, 23};
    mqGround(40, 180, 88);
    mqTube((P2){84, 86}, (P2){84, 78}, 4, MQ_STEEL); mqSeatAt(70, 72, 28);
    mqTube((P2){72, 85}, (P2){130, 85}, 3, MQ_STEEL);
    mqLeg(hip, add(hip, 20, -2), (P2){106, 82}, 0);
    mqTube((P2){118, 86}, (P2){104, 66}, 4, MQ_STEEL);
    mqTorso(hip, mqLerp2(hip, sh, 0.5f), sh); mqHead(sh, hd, 28);
    P2 el = mqPolar(sh, UARM + 2, 44), ha = mqPolar(el, FARM, 40 - 145 * t);
    P2 p0 = add(mqPolar(sh, 5, 44), -6, 8), p1 = add(mqPolar(sh, 30, 44), -6, 8);
    mqTube(p0, p1, 6, MQ_PAD); // el cojin, debajo del brazo
    mqArm(sh, el, ha);
    if (one) bellEnd(ha, l); else barEnd(ha, l, 13);
}

// ---------- Encogidas en el suelo, de frente, con una mancuerna de pie en medio ----------
// side: -1 y 1, las piernas a ese lado; 0, cada una al suyo. t: 0 encogidas, 1 estiradas
static void dTuck(int side, float t) {
    const float cx = 110;
    mqGround(50, 170, 88);
    float lean = 2 * t;
    P2 hip = {cx, 68}, sh = {cx, 44 + lean};
    for (int s = -1; s <= 1; s += 2) { P2 a = {cx + s * 9, sh.y + 1}, ha = {cx + s * 27, 82}; mqArm(a, mqJoint(a, ha, 19, 19, -s), ha); }
    bust(hip, (P2){cx, 57}, add(sh, 0, 2), add(sh, -7, 1), add(sh, 7, 1));
    mqHead(sh, add(sh, 0, -19), FACE_FRONT);
    P2 bell = {cx, 78};
    for (int k = -1; k <= 1; k += 2) { // a la derecha, al reves: un lado es el espejo del otro
        int s = side > 0 ? -k : k;
        P2 h = {cx + s * 5.5f, 68}, k0 = {cx + s * 8, 52}, a0 = {cx + s * 7, 68};
        P2 k1 = side ? (P2){cx + side * 21 + s * 4, 65 - s * side * 1.5f} : (P2){cx + s * 22, 64}, a1 = side ? (P2){cx + side * 40 + s * 4.5f, 73 - s * side * 2} : (P2){cx + s * 40, 73};
        mqLeg(h, mqLerp2(k0, k1, t), mqLerp2(a0, a1, t), side ? 90 - side * 40 * t : 90 - s * 40 * t);
    }
    bellSide(bell, &(ArtLoad){.up = 3000}, 90);
}

// ---------- Las maquinas ----------
enum { MQ_INCLINE = NMQ }; // la de press inclinado, solo del dibujo
enum { V_BASE, V_FORWARD, V_ROPE, V_CALF, V_INNER, V_CLOSE, V_SUPINE, V_ONE };
#define PT(px, py) ((P2){px, py})
// La pila de placas: sube lo que esta por encima del pasador. Devuelve de donde tira el cable.
static float stackGy = 88; // el suelo de la pila
static P2 mqStack(float x, float top, const ArtLoad *l, float t) {
    int n = l->n < 6 ? 6 : l->n > 14 ? 14 : l->n, sel = l->n > 0 ? (l->sel * n + l->n - 1) / l->n : 0; // pilas muy largas, resumidas
    float h = stackGy - top, ph = (h * 0.62f) / n, lift = t * h * 0.24f, y0 = stackGy - 3 - ph * n;
    uOutline(x, top, 34, h, 4, 2, INK, TRACK);
    for (int s = 0; s < 2; s++) uRect(x + 9 + s * 14, top + 2, 2, h - 4, MQ_STEEL);
    P2 c = PT(x + 17, 0);
    c.y = y0 - (sel ? lift : 0) - 4;
    uBox(c.x - 5, c.y, 10, 5, 2, INK);
    if (l->extra) uOutline(c.x + 4, c.y - 1, 9, 6, 2, 1.5f, INK, HOT);
    for (int i = 0; i < n; i++) {
        float y = y0 + i * ph - (i < sel ? lift : 0);
        uRect(x + 4, y, 26, ph - 0.8f, i < sel ? SUN_E : SOFT);
        if (i == sel - 1) { uRect(x + 26, y + ph / 2 - 1.5f, 10, 3, INK); uDisc(x + 37, y + ph / 2 - 0.4f, 3.6f, INK); uDisc(x + 37, y + ph / 2 - 0.4f, 2.1f, HOT); }
    }
    return c;
}
// Discos de cara en una barra de carga. max: radio con la barra llena.
static void mqHorn(P2 c, int kg, float max, u32 col) {
    float r = kg ? 6 + (max - 6) * sqrtf(fminf(1, kg / 10000.0f)) : 0;
    if (kg) { uDisc(c.x, c.y, r, INK); uDisc(c.x, c.y, r - 1.7f, col); uDisc(c.x, c.y, r * 0.55f, mix(col, INK, 0.28f)); }
    uDisc(c.x, c.y, 3.8f, INK); uDisc(c.x, c.y, 2.3f, MQ_STEEL);
}
static void mqSeat(float x, float y, float w) { uOutline(x, y, w, 8, 3.5f, 1.5f, INK, MQ_PAD); }
static void mqPost(float x, float y0, float y1) { mqTube(PT(x, y0), PT(x, y1), 4, MQ_STEEL); }

// t: 0 al empezar la repeticion, 1 al final del recorrido.
static void dMachine(int m, int var, const ArtLoad *l, float t) {
    if (m == MQ_INCLINE) mqGround(20, 242, 105); else mqGround(6, 214, 88); // cada maquina se centra despues con bodyShift
    switch (m) {
    case MQ_DECLINE: { // los brazos giran arriba, por delante; la mano va hacia delante y abajo
        bodyShift(26);
        bool fw = var == V_FORWARD; // recto hacia delante: el eje queda encima de las manos
        P2 pv = fw ? PT(78, 6) : PT(100, 14), hip = PT(66, 66), sh = PT(56, 40);
        float a = fw ? 105 - 25 * t : 132.5f - 17 * t;
        P2 ha = mqPolar(pv, fw ? 41 : 47.5f, a), low = mqPolar(pv, fw ? 54 : 57, a - 48), up = mqPolar(pv, 32, a - 66);
        mqTube(PT(146, 86), PT(124, 8), 5, MQ_STEEL); mqTube(PT(124, 8), pv, 5, MQ_STEEL); mqTube(PT(38, 86), PT(146, 86), 3, MQ_STEEL);
        mqPost(66, 76, 85); mqTube(PT(40, 84), PT(44, 30), 5, MQ_STEEL);
        mqTube(PT(46, 26), PT(56, 68), 6, MQ_PAD); mqSeat(54, 71, 32);
        mqTorso(hip, PT(61, 53), sh); mqHead(sh, PT(55, 20), 8);
        mqLeg(hip, PT(84, 67), PT(78, 82), 0);
        P2 k = mqPolar(pv, 24, a);
        mqTube(k, up, 3, CORAL); mqTube(up, low, 3, CORAL); mqTube(pv, ha, 4.5f, CORAL);
        uDisc(pv.x, pv.y, 5.5f, INK); uDisc(pv.x, pv.y, 3, MQ_STEEL);
        mqHorn(up, l->up, 13, l->cUp); mqHorn(low, l->down, 17, l->cDown);
        mqArmTo(sh, ha, 1);
        break; }
    case MQ_INCLINE: { // el brazo de la maquina pasa por encima de la cabeza y baja hasta las manos, que suben
        bodyShift(48);
        P2 pv = PT(20, 25), hip = PT(82, 83), sh = PT(69, 60);
        float a = -18.7f * t;
        P2 ha = mqPolar(pv, 70.7f, a + 25.1f), top = mqPolar(pv, 62.2f, a - 3.7f), low = mqPolar(pv, 31.6f, a + 71.6f), up = mqPolar(pv, 19, a + 18.4f);
        mqTube(PT(20, 103), pv, 5, MQ_STEEL); mqTube(PT(20, 102), PT(104, 102), 3, MQ_STEEL); mqTube(PT(46, 101), PT(58, 67), 4, MQ_STEEL); mqPost(82, 93, 102);
        mqTube(pv, low, 3, CORAL);
        mqHorn(low, l->down, 17, l->cDown); mqHorn(up, l->up, 13, l->cUp);
        mqTube(PT(52, 49), PT(71, 87), 6, MQ_PAD); mqSeat(70, 88, 32);
        mqTorso(hip, PT(75, 72), sh); mqHead(sh, PT(63, 42), -8);
        mqLeg(hip, PT(101, 83), PT(97, 99), 0);
        mqTube(pv, top, 4.5f, CORAL); mqTube(top, ha, 4.5f, CORAL);
        uDisc(pv.x, pv.y, 5.5f, INK); uDisc(pv.x, pv.y, 3, MQ_STEEL);
        mqArmTo(sh, ha, 1);
        break; }
    case MQ_PUSHDOWN: { // solo se mueve el antebrazo; el codo, quieto y pegado
        P2 pl = PT(110, 7), hip = PT(76, 47), sh = PT(79, 27), el = PT(80, 42), ha = mqPolar(el, FARM + 1, -28 + 112 * t);
        P2 c = mqStack(160, 6, l, t);
        mqTube(PT(108, 2), PT(177, 2), 3, MQ_STEEL); mqCable(PT(177, 4), c);
        mqLeg(hip, PT(77, 65), PT(74, 82), 0);
        mqTorso(hip, PT(77, 37), sh); mqHead(sh, PT(83, 11.5f), 12);
        if (var == V_ROPE) { // los dos cabos se separan al final
            float d = sqrtf((pl.x - ha.x) * (pl.x - ha.x) + (pl.y - ha.y) * (pl.y - ha.y)), open = 9 * clamp01(t * 2 - 1);
            P2 kn = mqLerp2(ha, pl, 11 / d), h2 = add(ha, 3 + open, -1 - open * 0.2f), end = mqLerp2(kn, ha, 1.45f), end2 = mqLerp2(kn, h2, 1.45f);
            mqCable(pl, kn); mqPulley(pl);
            mqTube(kn, end2, 2.5f, CORAL); mqArm(sh, add(el, 2, 0), h2); mqTorso(hip, PT(77, 37), sh);
            mqTube(kn, end, 2.5f, CORAL); uDisc(kn.x, kn.y, 3, INK);
        } else {
            mqCable(pl, ha); mqPulley(pl);
            mqTube((P2){ha.x - 2, ha.y - 3}, (P2){ha.x + 4, ha.y + 3}, 2.5f, CORAL);
        }
        mqArm(sh, el, ha);
        break; }
    case MQ_LEGPRESS: { // la plataforma sube por los railes, a 45 grados
        P2 hip = PT(66, 72), sh = PT(42, 54);
        bool calf = var == V_CALF; // solo se mueve el tobillo: la punta, en el borde de abajo
        float d = calf ? 38 : 27 + 11 * t, foot = calf ? -146 + 74 * t : -115; // arriba, la rodilla no llega a estirarse
        P2 an = {hip.x + d * 0.80f, hip.y - d * 0.72f}, pc = {an.x + 6, an.y - 5};
        if (calf) { P2 tip = mqPolar(an, 8, foot); pc = add(tip, -4, -9); }
        mqTube(PT(84, 84), PT(178, 4), 4, MQ_STEEL); mqTube(PT(172, 86), PT(172, 10), 4, MQ_STEEL); mqTube(PT(80, 86), PT(172, 86), 3, MQ_STEEL);
        mqTube(PT(34, 86), PT(34, 60), 4, MQ_STEEL);
        mqTube(PT(28, 46), PT(58, 78), 6, MQ_PAD); mqSeat(56, 76, 20);
        mqTorso(hip, PT(54, 64), sh); mqHead(sh, PT(29, 40), -30);
        P2 a = {pc.x - 15, pc.y - 15}, b = {pc.x + 13, pc.y + 13}, low = {pc.x + 27, pc.y + 4}, up = {pc.x + (calf ? 15 : 11), pc.y - (calf ? 19 : 24)};
        mqTube(pc, low, 4, CORAL); mqTube(pc, up, 4, CORAL); mqTube(a, b, 4, CORAL);
        mqLeg(hip, mqJoint(hip, an, THIGH, SHIN, -1), an, foot);
        mqHorn(up, l->up, 14, l->cUp); mqHorn(low, l->down, 18, l->cDown);
        mqArmTo(sh, PT(68, 78), 1);
        break; }
    case MQ_LEGEXT: case MQ_LEGCURL: { // extension: rodillo delante del tobillo; curl: detras, y otro que sujeta los muslos
        bodyShift(28);
        bool curl = m == MQ_LEGCURL;
        P2 hip = PT(100, 56), kn = PT(122, 55), sh = PT(93, 32);
        float a = curl ? 8 + 100 * t : 95 - 85 * t;
        P2 an = mqPolar(kn, SHIN, a), ro = mqPolar(kn, curl ? SHIN - 1 : SHIN - 7, a), n = mqPolar((P2){0, 0}, 8.5f, a + (curl ? 90 : -90));
        ro.x += n.x; ro.y += n.y;
        P2 c = mqStack(24, 6, l, t);
        mqCable(c, PT(41, 8)); 
        mqTube(PT(62, 86), PT(140, 86), 3, MQ_STEEL); mqPost(108, 68, 84);
        mqTube(PT(82, 24), PT(90, 62), 6, MQ_PAD); mqSeat(88, 62, 32);
        mqTube(PT(70, 85), PT(80, 40), 4, MQ_STEEL);
        mqTorso(hip, PT(96, 43), sh); mqHead(sh, PT(94, 12), 8);
        if (curl) mqTube((P2){kn.x + 2, kn.y + 7}, ro, 3.5f, CORAL);
        if (curl) { mqTube(PT(124, 58), PT(119, 36), 3, MQ_STEEL); mqTube(PT(119, 40), PT(113, 44), 3, MQ_STEEL); }
        mqLeg(hip, kn, an, a - 90);
        if (!curl) mqTube((P2){kn.x + 2, kn.y + 1}, ro, 3, CORAL);
        mqRoller(ro, 5);
        if (curl) { mqRoller(PT(113, 44), 5); mqArmTo(sh, PT(119, 37), 1); }
        else { uDisc(kn.x + 2, kn.y + 1, 3.5f, INK); uDisc(kn.x + 2, kn.y + 1, 2, MQ_STEEL); mqTube(PT(104, 66), PT(106, 56), 2.5f, MQ_STEEL); mqArmTo(sh, PT(106, 55), 1); }
        break; }
    case MQ_ABDUCT: case MQ_GLUTE: { // de frente: las almohadillas van por fuera de las rodillas
        bool gl = m == MQ_GLUTE;
        float cx = gl ? 92 : 122, o = 8 + 17 * t;
        bool in = var == V_INNER; // aductores: las almohadillas, por dentro, y las piernas se cierran
        if (in) o = 28 - 17 * t;
        P2 c = mqStack(gl ? 164 : 20, gl ? 4 : 14, l, t);
        mqCable(c, PT(gl ? 181 : 37, gl ? 6 : 16));
        if (gl) { // torre con respaldo alto
            mqTube(PT(cx, 84), PT(cx, 8), 6, MQ_STEEL); mqTube(PT(cx, 85), PT(166, 85), 3, MQ_STEEL);
            uOutline(cx - 13, 4, 26, 58, 6, 1.5f, INK, MQ_PAD);
        } else { // dos arcos laterales
            for (int s = -1; s <= 1; s += 2) { mqTube(PT(cx + s * 50, 86), PT(cx + s * 42, 26), 6, MQ_STEEL); mqTube(PT(cx + s * 42, 26), PT(cx + s * 30, 18), 6, MQ_STEEL); }
            mqTube(PT(cx - 50, 86), PT(cx + 50, 86), 3, MQ_STEEL);
            uOutline(cx - 16, 26, 32, 34, 6, 1.5f, INK, MQ_PAD);
        }
        mqSeat(cx - 17, 60, 34); mqPost(cx, 70, 84);
        mqTorso(PT(cx, 55), PT(cx, 45), PT(cx, 36));
        P2 el;
        for (int s = -1; s <= 1; s += 2) {
            P2 sh = PT(cx + s * 8, 35), ha = PT(cx + s * 19, 60);
            el = mqJoint(sh, ha, UARM, FARM, -s);
            mqArm(sh, el, ha);
        }
        mqHead(PT(cx, 36), PT(cx, 16), 901);
        for (int s = -1; s <= 1; s += 2) {
            P2 hip = PT(cx + s * 6, 57), kn = PT(cx + s * o, 63 - 1.5f * (in ? 1 - t : t)), an = PT(cx + s * (o + 1), 82), pad = {kn.x + (in ? -s : s) * 8.5f, kn.y + 2};
            mqTube(PT(cx + s * 4, 76), (P2){pad.x, pad.y + 10}, 3, CORAL); mqTube((P2){pad.x, pad.y + 10}, pad, 3, CORAL);
            mqLeg(hip, kn, an, 90 - s * 35);
            uOutline(pad.x - 3.5f, pad.y - 9, 7, 17, 3.5f, 1.5f, INK, MQ_PAD);
        }
        break; }
    case MQ_PULLDOWN: { // de los brazos estirados a la barra en lo alto del pecho, por delante de la cara
        P2 hip = PT(84, 69), sh = PT(78, 45), pl = PT(108, 5), ha = mqLerp2(PT(87, 13), PT(90, 47), t);
        bool loose = var == V_CLOSE || var == V_ONE; // la polea, casi encima de las manos: el cable no barre de lado
        if (loose) pl.x = 101, ha = mqLerp2(PT(86, 17), PT(90, 47), t);
        ha.x += 8 * sinf(3.1416f * t); // la barra baja por delante de la cara
        P2 c = mqStack(160, 4, l, t);
        mqTube(PT(pl.x - 2, 1), PT(177, 1), 3, MQ_STEEL); mqCable(PT(177, 3), c);
        mqTube(PT(128, 86), PT(128, 2), 4, MQ_STEEL); mqTube(PT(128, 63), PT(106, 59), 3, MQ_STEEL); mqPost(86, 80, 85); mqSeat(70, 75, 30);
        mqLeg(hip, PT(105, 70), PT(106, 83), 0);
        if (var == V_ONE) mqArm(add(sh, 3, 1), PT(90, 58), PT(98, 63)); // la otra mano, en el muslo
        mqTorso(hip, PT(80, 57), sh); mqHead(sh, PT(77, 26), -12);
        mqRoller(PT(105, 58), 5);
        if (loose) { stirrup(pl, ha, 5.5f, 10); mqPulley(pl); } // el agarre gira con el cable
        else mqCable(pl, ha), mqPulley(pl), mqTube((P2){ha.x - 9, ha.y + 3}, (P2){ha.x + 9, ha.y - 3}, 2.5f, CORAL);
        mqArm(sh, mqJoint(sh, ha, 17, 16, 1), ha);
        if (var == V_SUPINE) for (int i = -1; i <= 1; i++) uLine(ha.x - 3, ha.y + i * 1.7f, ha.x, ha.y + i * 1.7f, 0.9f, COACH.skinD); // los dedos, hacia la cara
        break; }
    case MQ_ROW: { // el tronco, quieto y recto; los codos, pegados
        P2 hip = PT(56, 65), sh = PT(56, 39), pl = PT(136, 52), ha = mqLerp2(PT(84, 47), PT(67, 52), t);
        P2 c = mqStack(160, 6, l, t);
        mqTube(PT(136, 86), PT(136, 40), 4, MQ_STEEL); mqCable(PT(177, 8), c); mqTube(PT(136, 86), PT(160, 86), 3, MQ_STEEL);
        mqTube(PT(44, 76), PT(108, 76), 4, MQ_STEEL); mqPost(48, 78, 85); mqPost(92, 78, 85); mqSeat(38, 70, 34);
        mqTube(PT(102, 80), PT(110, 58), 4, MQ_STEEL);
        mqLeg(hip, PT(76, 59), PT(96, 68), -65);
        if (var == V_ONE) mqArm(add(sh, 3, 1), PT(68, 50), PT(76, 54)); // la otra mano, en la rodilla
        mqTorso(hip, PT(55, 52), sh); mqHead(sh, PT(58, 20), 5);
        mqCable(pl, ha); mqPulley(pl);
        mqTube((P2){ha.x, ha.y - 5}, (P2){ha.x, ha.y + 5}, 2.5f, CORAL);
        mqArmTo(sh, ha, 1);
        break; }
    case MQ_REARFLY: { // de espaldas: mirando al respaldo, los brazos se abren en cruz
        float cx = 92, k0 = sinf(0.2f + 1.3f * t), o = 9 + 29 * k0; // vistos desde atras, los brazos salen de delante del pecho
        P2 c = mqStack(164, 4, l, t);
        mqCable(c, PT(181, 6));
        mqTube(PT(cx, 86), PT(cx, 4), 6, MQ_STEEL); mqTube(PT(cx, 85), PT(166, 85), 3, MQ_STEEL); mqTube(PT(cx, 3), PT(166, 3), 3, MQ_STEEL);
        uOutline(cx - 13, 26, 26, 34, 6, 1.5f, INK, MQ_PAD);
        for (int s = -1; s <= 1; s += 2) {
            P2 k = PT(cx + s * (o + 3), 8), ha = PT(cx + s * o, 37);
            mqTube(PT(cx, 8), k, 3.5f, CORAL); mqTube(k, (P2){k.x, ha.y + 5}, 3, CORAL);
        }
        for (int s = -1; s <= 1; s += 2) mqLeg(PT(cx + s * 6, 62), PT(cx + s * 13, 68), PT(cx + s * 13, 82), 900);
        for (int s = -1; s <= 1; s += 2) { P2 sh = PT(cx + s * 9, 37), ha = PT(cx + s * o, 37); mqArm(sh, PT(cx + s * (9 + 15 * k0), 38.5f), ha); }
        bust(PT(cx, 58), PT(cx, 48), PT(cx, 38), PT(cx - 7, 37), PT(cx + 7, 37));
        mqSeat(cx - 17, 62, 34); mqHead(PT(cx, 38), PT(cx, 18), 900);
        break; }
    case MQ_CRUNCH: { // el tronco se enrolla hacia la cadera, no se dobla recto
        bodyShift(28);
        P2 hip = PT(96, 63), mid = mqPolar(hip, 13, -98 + 22 * t), sh = mqPolar(mid, 13, -100 + 58 * t), hd = mqPolar(sh, 18, -92 + 70 * t);
        P2 pv = PT(95, 56), c = mqStack(24, 6, l, t); // gira a la altura de la cadera
        mqCable(c, PT(41, 8));
        P2 ha = mqPolar(hd, 11, -140 + 60 * t), top = mqPolar(hd, 16, -120 + 60 * t); // el agarre va siempre junto a la cabeza
        mqTube(PT(62, 86), PT(140, 86), 3, MQ_STEEL); mqTube(PT(74, 85), PT(80, 44), 4, MQ_STEEL); mqPost(100, 76, 84); mqSeat(84, 69, 32);
        mqTube(PT(84, 40), PT(86, 62), 6, MQ_PAD);
        mqTube(PT(118, 84), PT(130, 78), 3, MQ_STEEL);
        mqLeg(hip, PT(117, 65), PT(121, 82), 0); mqRoller(PT(129, 77), 4.5f);
        mqTorso(hip, mid, sh); mqHead(sh, hd, 5 + 60 * t);
        P2 bk = mqPolar(pv, 36, atan2f(top.y - pv.y, top.x - pv.x) * 57.29578f - 32); // el brazo de la maquina, acodado por detras de la espalda, gira entero con el agarre
        mqTube(pv, bk, 4, CORAL); mqTube(bk, top, 4, CORAL); mqTube(top, ha, 3, CORAL);
        uDisc(pv.x, pv.y, 5, INK); uDisc(pv.x, pv.y, 3, MQ_STEEL);
        mqArmTo(sh, ha, 1);
        break; }
    default: break;
    }
}


// Dibujo general, para los que aun no tienen el suyo: el entrenador, de pie y de frente.
static void dStanding(void) {
    const float cx = 137, gy = 111;
    mqGround(cx - 46, cx + 46, gy);
    for (int s = -1; s <= 1; s += 2) mqLeg(add(PT(cx, 64), s * 5.5f, 0), add(PT(cx, 84), s * 8, 0), add(PT(cx, gy - 7), s * 9, 0), 90 - s * 40);
    bust(PT(cx, 64), PT(cx, 52), PT(cx, 41), PT(cx - 7, 40), PT(cx + 7, 40)); mqHead(PT(cx, 39), PT(cx, 20), FACE_FRONT);
    for (int s = -1; s <= 1; s += 2) mqArm(PT(cx + s * 9, 40), PT(cx + s * 21, 51), PT(cx + s * 9, 61));
}

// ---------- Fondos, de lado ----------
enum { DIP, DIP_CHEST, DIP_RINGS };
static void ring(P2 ha) { // anilla y cinta; la mano la agarra por abajo
    P2 c = add(ha, -1, -10);
    uLine(c.x, 5, c.x, c.y - 9, 2.6f, INK);
    for (int j = 0; j < 2; j++) for (int i = 0; i < 16; i++) { P2 p = mqPolar(c, 10, i * 22.5f - 4), q = mqPolar(c, 10, i * 22.5f + 26.5f); uLine(p.x, p.y, q.x, q.y, j ? 2.8f : 5.6f, j ? STEEL : INK); }
}
static void dDip(int var, float t) {
    const float gy = var == DIP_RINGS ? 116 : 108, by = var == DIP_RINGS ? 67 : 58.5f; // con anillas, sitio para la viga
    float down = 1 - t, lean = var == DIP_CHEST ? 22 + 14 * down : var == DIP_RINGS ? 15 + 9 * down : 4 + 8 * down;
    P2 ha = {128, by}, sh = {128 + (var == DIP_CHEST ? 5 + 7 * down : var == DIP_RINGS ? 7 + 3 * down : 1 + 5 * down), by - 30 + 17 * down};
    P2 hip = mqPolar(sh, 26, 90 + lean), hd = mqPolar(sh, 18, -90 + lean * 0.7f), kn = mqPolar(hip, THIGH, 84 + lean * 0.4f);
    mqGround(68, 190, gy);
    if (var == DIP_RINGS) { mqTube((P2){96, 3}, (P2){160, 3}, 4, MQ_STEEL); ring(add(ha, 7, -4)); } // la del otro lado, por detras del cuerpo
    else { mqTube((P2){92, gy - 2}, (P2){92, by + 3}, 4, MQ_STEEL); mqTube((P2){164, gy - 2}, (P2){164, by + 3}, 4, MQ_STEEL); }
    mqLeg(hip, add(kn, 3, -1), mqPolar(kn, SHIN - 3, 186), 100);
    mqLeg(hip, kn, mqPolar(kn, SHIN, 178), 110); // los pies, cruzados atras
    mqTorso(hip, mqLerp2(hip, sh, 0.5f), sh); mqHead(sh, hd, lean * 0.6f);
    if (var != DIP_RINGS) mqTube((P2){86, by + 3}, (P2){170, by + 3}, 3.5f, MQ_STEEL);
    mqArm(sh, mqJoint(sh, ha, UARM + 1, FARM + 1, 1), ha);
    if (var == DIP_RINGS) { ring(ha); fist(ha); } // la de este lado, entera por fuera; los dedos, encima
}

// ---------- Flexiones, de lado ----------
enum { PH, PH_KNEE, PH_INCL, PH_DECL, PH_CLOSE, PH_DIAMOND, PH_ONE, PH_PLANCHE };
static void dPushUp(int var, float t) {
    float down = 1 - t, gy = 88;
    bool knee = var == PH_KNEE;
    P2 pv = {knee ? 80 : 68, var == PH_DECL ? 54 : knee ? 81 : 80}; // donde se apoya: el tobillo o la rodilla
    float len = knee ? 47 : 67, floor = var == PH_INCL ? 62 : gy, reach = var == PH_PLANCHE ? 26 : 30; // en la pseudo planche, las manos van junto a la cintura
    P2 sh; sh.y = floor - 3.5f - reach + (reach - (var == PH_DECL ? 14 : 9.5f)) * down; sh.x = pv.x + sqrtf(len * len - (sh.y - pv.y) * (sh.y - pv.y));
    P2 ha = {pv.x + (var == PH_INCL ? 53 : knee ? 40 : 63) - (var == PH_CLOSE || var == PH_DIAMOND ? 4 : var == PH_PLANCHE ? 17 : 0), floor - 3.5f};
    float a = atan2f(sh.y - pv.y, sh.x - pv.x) * 57.29578f;
    P2 hip = mqPolar(sh, 26, a + 180), hd = mqPolar(sh, 18, a - 6 - (var == PH_DECL ? 16 * down : 0));
    mqGround(34, 186, gy);
    if (var == PH_INCL) { uOutline(ha.x - 8, floor, 38, gy - floor, 2, 1.5f, INK, TRACK); uLine(ha.x - 6, floor + 7, ha.x + 28, floor + 7, 1.5f, SUN_E); }
    if (var == PH_DECL) { mqTube((P2){40, 86}, (P2){43, 66}, 4, MQ_STEEL); mqTube((P2){74, 86}, (P2){71, 66}, 4, MQ_STEEL); mqTube((P2){36, 64}, (P2){78, 64}, 5, MQ_PAD); }
    P2 el = mqJoint(sh, ha, UARM + 0.5f, FARM + 0.5f, 1);
    if (var == PH || knee || var == PH_INCL || var == PH_DECL) el = mqLerp2(el, mqLerp2(sh, ha, 0.5f), 0.3f); // los codos se abren un poco hacia fuera
    if (knee) mqLeg(hip, pv, mqPolar(pv, SHIN, 212), 240);
    else {
        if (var == PH_ONE) mqLeg(hip, mqLerp2(hip, add(pv, 9, 1), 0.5f), add(pv, 9, 1), 66); // los pies, separados
        mqLeg(hip, mqPolar(pv, SHIN, a), pv, 66);
    }
    if (var == PH_ONE) mqArm(sh, el, ha); // apoya el brazo del otro lado
    if (var == PH_DIAMOND || var == PH_CLOSE) mqArm(sh, add(el, 2, 0), add(ha, var == PH_DIAMOND ? 5 : 3, 0));
    mqTorso(hip, mqLerp2(hip, sh, 0.5f), sh); mqHead(sh, hd, a + 72);
    if (var == PH_ONE) { P2 b = mqPolar(mqPolar(sh, 17, a + 180), 5, a - 90); mqArm(sh, mqPolar(mqPolar(sh, 9, a + 180), 13, a - 90), b); } // la otra mano, a la espalda
    else mqArm(sh, el, ha);
}
static void dPike(float t) { // de puntillas y con la cadera alta; la cabeza baja por delante de las manos
    P2 an = {74, 77}, ha = {125, 84.5f}, hip = mqLerp2((P2){100, 45}, (P2){88, 38.5f}, t), sh = mqPolar(hip, 26, 42 + 9 * t), hd = mqPolar(sh, 15, 50 - 14 * t);
    mqGround(48, 172, 88);
    mqLegTo(hip, an, 1, 62);
    mqTorso(hip, mqLerp2(hip, sh, 0.5f), sh); mqHead(sh, hd, 104 + 34 * t);
    mqArm(sh, mqJoint(sh, ha, 17, 16.5f, 1), ha);
}

// ---------- El pino, de lado ----------
static void dHandstand(bool free, float t, float e) {
    const float gy = 116;
    float down = free ? 0 : 1 - t, sway = free ? 1.6f * (t - 0.5f) : 0;
    P2 ha = {136, gy - 3.5f}, sh = {136 + 2 * down + sway * 0.4f, gy - 36.5f + 12 * down};
    float k = smooth(e), tr = -152 + 64 * k, lg = 118 + 154 * k; // de la V invertida a la vertical, por detras
    if (!free) { tr = -88; lg = 276; }
    tr += sway; lg += sway;
    P2 hip = mqPolar(sh, 26, tr), kn = mqPolar(hip, THIGH, lg - 14 * sinf(3.1416f * k)), an = mqPolar(kn, SHIN, lg + 14 * sinf(3.1416f * k));
    if (!free) { kn = mqPolar(hip, THIGH, 273); an = mqPolar(kn, SHIN, 277); }
    mqGround(84, 176, gy);
    if (!free) mqTube((P2){152, gy - 2}, (P2){152, 3}, 6, TRACK); // la pared
    mqLeg(hip, kn, an, free ? 118 - 100 + (268 - 18) * k : -100);
    mqTorso(hip, mqLerp2(hip, sh, 0.5f), sh); mqHead(sh, add(sh, -3, 14.5f), 150 + 20 * k);
    mqArm(sh, mqJoint(sh, ha, 17, 16.5f, free ? 1 : 1), ha);
}

// ---------- Colgado, de lado ----------
static void dHangRaise(int v, float t) { // 0 piernas rectas, 1 pies a la barra, 2 solo las rodillas
    bool toBar = v == 1;
    const float gy = 122;
    P2 bar = {128, 12}, sh = {128 - (toBar ? 10 : v ? 0 : 4) * t, 45 - (toBar ? 2 : 0) * t};
    float tr = 90 - (toBar ? 82 : v ? 0 : 16) * smooth(toBar ? t * 1.3f - 0.3f : t), lg = 88 - (toBar ? 203 : v ? 104 : 96) * t;
    P2 hip = mqPolar(sh, 26, tr), kn = mqPolar(hip, THIGH, lg), an = mqPolar(kn, SHIN, v == 2 ? 92 + 24 * sinf(3.1416f * t) + 4 * t : lg + 4);
    mqGround(72, 182, gy);
    mqTube((P2){94, gy - 2}, (P2){94, bar.y}, 5, MQ_STEEL); mqTube((P2){94, bar.y}, bar, 4, MQ_STEEL);
    mqArm(add(sh, 2, 0), mqLerp2(sh, bar, 0.5f), bar);
    mqTorso(hip, mqLerp2(hip, sh, 0.5f), sh); mqHead(sh, add(sh, v == 2 ? 3 : 3 - 3 * t, -18.5f), v == 2 ? 4 : 4 - 14 * t);
    uDisc(bar.x, bar.y, 5, INK); uDisc(bar.x, bar.y, 3.5f, MQ_STEELD);
    mqLeg(hip, kn, an, v == 2 ? 38 : lg - 50);
    mqArm(sh, mqJoint(sh, bar, 17, 16.5f, -1), bar);
}
static void dKneeRaise(float t) {
    const float gy = 108;
    P2 sh = {122, 32}, hip = {122 + 4 * t, 58 - 2 * t}, kn = mqPolar(hip, THIGH, 88 - 108 * t), an = mqPolar(kn, SHIN, 136 - 38 * t);
    mqGround(78, 176, gy);
    mqTube((P2){102, gy - 2}, (P2){102, 14}, 5, MQ_STEEL); mqTube((P2){90, gy - 3}, (P2){150, gy - 3}, 3, MQ_STEEL);
    mqTube((P2){110, 18}, (P2){110, 60}, 6, MQ_PAD);
    mqTorso(hip, mqPolar(mqLerp2(hip, sh, 0.5f), 2 * t, 180), sh); mqHead(sh, add(sh, 2, -18), 6 + 10 * t);
    mqLeg(hip, kn, an, 10 + 30 * (1 - t));
    mqTube((P2){104, 55}, (P2){140, 55}, 5, MQ_PAD); mqTube((P2){140, 55}, (P2){142, 43}, 3, MQ_STEEL);
    mqArm(sh, (P2){122, 48}, (P2){137, 46});
}
// Muscle up: colgado, el pecho a la barra, los codos pasan por encima y se acaba con los brazos estirados.
static void dMuscleUp(float t) {
    static const float K[][7] = { // momento, hombro x, y, brazo, tronco, muslo, espinilla
        {0, 126, 88, -85, 88, 96, 168}, {0.34f, 120, 71, 10, 74, 74, 140}, {0.5f, 116, 55, 75, 70, 62, 100}, {0.68f, 129, 43, 165, 124, 96, 130}, {1, 130, 26, 97, 96, 100, 128}};
    int i = 0; while (i < 3 && t > K[i + 1][0]) i++;
    float u = clamp01((t - K[i][0]) / (K[i + 1][0] - K[i][0])), v[7];
    for (int j = 0; j < 7; j++) v[j] = K[i][j] + (K[i + 1][j] - K[i][j]) * u;
    const float gy = 146;
    P2 bar = {128, 56}, sh = {v[1], v[2]}, hip = mqPolar(sh, 26, v[4]), kn = mqPolar(hip, THIGH, v[5]), an = mqPolar(kn, SHIN, v[6]);
    mqGround(70, 188, gy);
    mqTube((P2){100, gy - 2}, (P2){100, bar.y}, 5, MQ_STEEL); mqTube((P2){100, bar.y}, bar, 4, MQ_STEEL);
    mqLeg(hip, kn, an, v[6] - 40);
    mqTorso(hip, mqLerp2(hip, sh, 0.5f), sh); mqHead(sh, mqPolar(sh, 18, v[4] + 180 + 4), (v[4] - 90) * 0.7f);
    uDisc(bar.x, bar.y, 5.5f, INK); uDisc(bar.x, bar.y, 4, MQ_STEELD);
    mqArm(sh, mqPolar(sh, 16.5f, v[3]), bar);
}
static void dFrontLever(bool tuck, float t, float e) {
    const float gy = 118;
    float k = smooth(e), tr = 90 - 88 * k - 1.5f * t * k;
    P2 bar = {118, 10}, sh = {118 - 17 * k, 43 - 3 * k}, hip = mqPolar(sh, 26, tr), kn = mqPolar(hip, THIGH, tuck ? tr - 118 * k : tr), an = mqPolar(kn, SHIN, tuck ? tr + 38 * k : tr);
    mqGround(50, 196, gy);
    mqTube((P2){60, gy - 2}, (P2){60, bar.y}, 5, MQ_STEEL); mqTube((P2){60, bar.y}, bar, 4, MQ_STEEL);
    mqLeg(hip, kn, an, tr - 40);
    mqTorso(hip, mqLerp2(hip, sh, 0.5f), sh); mqHead(sh, mqPolar(sh, 18, tr + 180 - 4 * k), tr - 90 + 8);
    uDisc(bar.x, bar.y, 5, INK); uDisc(bar.x, bar.y, 3.5f, MQ_STEELD);
    mqArm(sh, mqJoint(sh, bar, 17.5f, 17, -1), bar);
}

// ---------- En el suelo, de pie y en banco ----------
static void dLSit(float t, float e) {
    float k = smooth(e), hy = 71 - 1.2f * t * k;
    P2 ha = {92, 71.5f}, sh = {93, hy - 27}, hip = {95, hy}, kn = mqPolar(hip, THIGH, 6 - 10 * k), an = mqPolar(kn, SHIN, 92 - 95 * k);
    if (an.y > 82) an.y = 82;
    mqGround(50, 176, 88);
    for (int s = 0; s < 2; s++) mqTube((P2){80 + s * 25, 86}, (P2){80 + s * 25, 76}, 3, MQ_STEEL);
    mqLeg(hip, kn, an, -60 * k);
    mqTorso(hip, mqLerp2(hip, sh, 0.5f), sh); mqHead(sh, add(sh, 2, -18), 4);
    mqTube((P2){75, 75}, (P2){110, 75}, 3.5f, MQ_STEEL);
    mqArm(sh, mqJoint(sh, ha, UARM, FARM, 1), ha);
}
static void dDragon(float t) { // t: 0 arriba, 1 abajo
    P2 sh = {102, 65}, hd = {85, 68};
    float a = -60 + 52 * t; // el cuerpo gira en una pieza sobre la parte alta de la espalda
    P2 hip = mqPolar(sh, 26, a), kn = mqPolar(hip, THIGH, a), an = mqPolar(kn, SHIN, a);
    mqGround(56, 200, 105);
    mqTube((P2){82, 103}, (P2){82, 83}, 4, MQ_STEEL); mqTube((P2){146, 103}, (P2){146, 83}, 4, MQ_STEEL); mqTube((P2){74, 102}, (P2){154, 102}, 3, MQ_STEEL);
    mqTube((P2){66, 81}, (P2){158, 81}, 6, MQ_PAD);
    mqLeg(hip, kn, an, a - 30);
    mqArm(add(sh, -2, -2), (P2){88, 53}, (P2){70, 74}); // agarra el banco por detras de la cabeza
    mqTorso(hip, mqLerp2(hip, sh, 0.5f), sh); mqHead(sh, hd, -72);
}
static void dPistol(bool other, float t) {
    const float gy = 108;
    P2 an = {122, gy - 6}, hip = {121 - 17 * t, gy - 46.8f + 32 * t}, sh = mqPolar(hip, 26, -86 + 40 * t), hd = mqPolar(sh, 18, -84 + 14 * t);
    float lg = 74 - 78 * t;
    P2 kn = mqPolar(hip, THIGH, lg), a2 = mqPolar(kn, SHIN, lg + 2);
    mqGround(68, 186, gy);
    if (other) mqLegTo(hip, an, -1, 0); else mqLeg(hip, kn, a2, lg - 75);
    P2 ha = {sh.x + 28, sh.y + 6 - 3 * t};
    mqTorso(hip, mqLerp2(hip, sh, 0.5f), sh); mqHead(sh, hd, 6 * t);
    if (other) mqLeg(hip, kn, a2, lg - 75); else mqLegTo(hip, an, -1, 0);
    mqArm(sh, mqJoint(sh, ha, UARM, FARM, 1), ha);
}
static void dNordic(float t) {
    P2 kn = {78, 76}, an = {59, 78};
    float a = -90 + 74 * t;
    P2 hip = mqPolar(kn, THIGH, a), sh = mqPolar(hip, 26, a), hd = mqPolar(sh, 18, a - 4);
    mqGround(36, 184, 88);
    uOutline(66, 83, 28, 5, 2, 1.5f, INK, MQ_PAD);
    mqTube((P2){46, 86}, (P2){46, 66}, 4, MQ_STEEL); mqTube((P2){46, 68}, (P2){56, 70}, 3, MQ_STEEL);
    mqLeg(hip, kn, an, 110); mqRoller((P2){57, 69}, 4.5f);
    float r = smooth(t * 3.4f - 2.4f); // las manos frenan al final
    P2 ha = mqLerp2(mqPolar(mqPolar(sh, 10, a + 180), 13, a + 90), (P2){sh.x + 6, 84.5f}, r);
    mqTorso(hip, mqLerp2(hip, sh, 0.5f), sh); mqHead(sh, hd, a + 90 - 16 * t);
    mqArm(sh, mqJoint(sh, ha, UARM, FARM, 1), ha);
}

// ---------- Calistenia avanzada ----------
static void dLPull(float t, float e) { // en L: las piernas suben al entrar y ya no bajan
    const float gy = 118;
    P2 bar = {118, 34}, sh = {116 - 8 * t, 66 - 24 * t}, hip = mqPolar(sh, 26, 90 - 8 * t);
    float th = 50 - 54 * smooth(e * 1.6f), lg = 192 - 196 * smooth(e * 1.5f - 0.5f); // primero suben los muslos y luego se estiran
    P2 kn = mqPolar(hip, THIGH, th), an = mqPolar(kn, SHIN, lg);
    mqGround(62, 196, gy);
    mqTube((P2){84, gy - 2}, (P2){84, bar.y}, 5, MQ_STEEL); mqTube((P2){84, bar.y}, bar, 4, MQ_STEEL);
    mqTorso(hip, mqLerp2(hip, sh, 0.5f), sh); mqHead(sh, add(sh, 1, -18), 4 - 10 * t);
    uDisc(bar.x, bar.y, 5, INK); uDisc(bar.x, bar.y, 3.5f, MQ_STEELD);
    mqLeg(hip, kn, an, lg - 70);
    mqArm(sh, mqJoint(sh, bar, 17, 16.5f, 1), bar);
}
static void dShrimp(bool other, float t) { // t: 0 de pie, 1 con la rodilla de atras en el suelo
    const float gy = 108;
    P2 an = {130, gy - 6}, hip = {128 - 16 * t, gy - 46.8f + 22 * t}, sh = mqPolar(hip, 26, -86 + 34 * t), hd = mqPolar(sh, 18, -84 + 20 * t);
    P2 kn = mqPolar(hip, THIGH, 98 + 21 * t), a2 = mqPolar(kn, SHIN, 196 - 8 * t), ha = {sh.x + 28, sh.y + 6 - 2 * t};
    mqGround(68, 190, gy);
    if (other) mqLegTo(hip, an, -1, 0); else mqLeg(hip, kn, a2, 190 - 40 * t);
    mqTorso(hip, mqLerp2(hip, sh, 0.5f), sh); mqHead(sh, hd, 10 * t);
    if (other) mqLeg(hip, kn, a2, 190 - 40 * t); else mqLegTo(hip, an, -1, 0);
    mqArm(sh, mqJoint(sh, ha, UARM, FARM, 1), ha);
}
static void dArcherPush(bool other, float t) { // de frente, desde la cabeza: baja hacia una mano y el otro brazo se estira
    const float cx = 110;
    float s = (other ? -10.5f : 10.5f) * t, sy = 57.5f + 17 * t, x = cx + s;
    mqGround(48, 172, 88);
    for (int d = -1; d <= 1; d += 2) { P2 f = {cx + d * 7, 80}; mqCap((P2){x * 0.6f + cx * 0.4f + d * 4, sy + 5}, f, 10.5f, INK); mqCap((P2){x * 0.6f + cx * 0.4f + d * 4, sy + 5}, f, 7.5f, COACH.pants); mqTube(f, add(f, d, 3), 4.5f, WHITE); }
    uDisc(x, sy + 2, 14, INK); uDisc(x, sy + 2, 12.5f, COACH.shirt);
    mqCap((P2){x - 11, sy}, (P2){x + 11, sy}, 14, INK); mqCap((P2){x - 11, sy}, (P2){x + 11, sy}, 11, COACH.shirt);
    for (int d = -1; d <= 1; d += 2) { P2 a = {x + d * 11, sy}, ha = {cx + d * 34, 84.5f}; mqArm(a, mqJoint(a, ha, 17.5f, 17, -d), ha); }
    mqHead((P2){x, sy}, (P2){x, sy + 1 - 5 * (1 - t)}, FACE_BACK);
}
// Sobre las manos. e: de la postura de salida, con los pies en el suelo, a la de aguantar.
static void dFrog(float t, float e) {
    float k = smooth(e), w = 0.8f * t * k;
    P2 ha = {112, 84.5f}, sh = {116 + 7 * k, 63 - 2 * k - w}, hip = mqLerp2((P2){94, 66}, (P2){100, 49 - w}, k), el = {109 + k, 71 - k - w * 0.5f};
    P2 kn = {109, 64 - w}, an = mqLerp2((P2){93, 81.5f}, (P2){91, 70 - w}, k);
    mqGround(54, 176, 88);
    mqTorso(hip, mqLerp2(hip, sh, 0.5f), sh); mqHead(sh, add(sh, 16, 4 - 2 * k), 34 - 10 * k);
    mqArm(sh, el, ha);
    mqLeg(hip, kn, an, 60 + 80 * k); // la rodilla, apoyada por encima del codo
}
enum { PL_TUCK, PL_FULL, PL_STRAD };
static void dPlanche(int var, float t, float e) {
    float k = smooth(var == PL_TUCK ? e : e * 2), o = var == PL_TUCK ? 0 : smooth(e * 2 - 1), w = 0.8f * t * k; // o: las piernas se estiran
    P2 ha = {124, 84.5f}, sh = {128 + 11 * k + 3 * o, 56 - w}, hip = mqLerp2((P2){108, 68}, (P2){sh.x - 26, 55 - w}, k);
    P2 kn = mqLerp2((P2){122, 60}, mqPolar(hip, THIGH, 48), k), an = mqLerp2((P2){108, 80}, mqPolar(kn, SHIN, 172), k);
    mqGround(46, 178, 88);
    for (int s = 0; s < (var == PL_STRAD ? 2 : 1); s++) { // abiertas, una pierna se ve por encima y otra por debajo
        P2 kk = kn, aa = an;
        float a = 180 + (var == PL_STRAD ? s ? -13 : 13 : 0), len = var == PL_STRAD ? 0.88f : 1, f = 48 + (a - 48) * o;
        if (o > 0) { kk = mqPolar(hip, THIGH * (1 - o + o * len), f); aa = mqPolar(kk, SHIN * (1 - o + o * len), 172 + (a - 172) * o); }
        mqLeg(hip, kk, aa, 90 + 60 * k + 25 * o);
    }
    mqTorso(hip, mqLerp2(hip, sh, 0.5f), sh); mqHead(sh, mqPolar(sh, 17.5f, 14 - 12 * o), 58 - 12 * o);
    mqArm(sh, mqJoint(sh, ha, 16.5f, 16, 1), ha);
}
// Vuelta atras: las piernas pasan entre los brazos y el cuerpo cuelga por detras. t llega a 1 abajo, por detras.
static void hung(P2 bar, float px, float gy, const float v[5]) {
    P2 sh = mqPolar(bar, 35, v[0]), hip = mqPolar(sh, 26, v[1]), kn = mqPolar(hip, THIGH, v[2]), an = mqPolar(kn, SHIN, v[3]);
    mqGround(fminf(px, 66) - 6, fmaxf(px, 186) + 6, gy);
    mqTube((P2){px, gy - 2}, (P2){px, bar.y}, 5, MQ_STEEL); mqTube((P2){px, bar.y}, bar, 4, MQ_STEEL);
    mqLeg(hip, kn, an, v[4]);
    mqTorso(hip, mqLerp2(hip, sh, 0.5f), sh); mqHead(sh, mqPolar(sh, 18, v[1] + 180), v[1] - 90);
    uDisc(bar.x, bar.y, 5, INK); uDisc(bar.x, bar.y, 3.5f, MQ_STEELD);
    mqArm(sh, mqLerp2(sh, bar, 0.51f), bar); // brazos rectos todo el rato
}
static void dSkinCat(float t) { // brazo, tronco, muslo, pierna y pie; en el giro, bien encogido para pasar por debajo de la barra
    static const float K[][6] = {{0, 90, 90, 90, 92, 47}, {0.18f, 99, 45, -60, 60, 0}, {0.36f, 97, -20, -176, -32, -145}, {0.52f, 92, -68, -230, -80, -212}, {0.67f, 86, -115, -268, -130, -238}, {0.84f, 78, -180, -280, -225, -290}, {1, 70, -228, -262, -250, -295}};
    int i = 0; while (i < 5 && t > K[i + 1][0]) i++;
    float u = (t - K[i][0]) / (K[i + 1][0] - K[i][0]), v[5];
    for (int j = 0; j < 5; j++) v[j] = K[i][j + 1] + (K[i + 1][j + 1] - K[i][j + 1]) * u;
    hung((P2){128, 12}, 186, 122, v);
}
static void dBackLever(float t, float e) { // sale de la bola, boca abajo, y se estira hasta la horizontal
    float k = smooth(e), g = smooth(e * 1.6f - 0.6f), w = 1.2f * t * k;
    hung((P2){128, 12}, 186, 122, (float[]){90 - 24 * k, -95 - 85 * k - w, -215 + 35 * g - w, -110 - 70 * g - w, -155 - 70 * g});
}
static void dFlag(bool wide, float t, float e) { // de lado, agarrado a una barra vertical
    const float gy = 110;
    float a = 136 + 44 * smooth(e) - 1.2f * t * e; // el cuerpo sube entero, recto
    P2 sh = {141, 51}, hip = mqPolar(sh, 26, a), hi = mqPolar(sh, 7, a + 90), lo = mqPolar(sh, 7, a - 90), h0 = {173, 27.5f}, h1 = {173, 74.5f};
    mqGround(58, 192, gy);
    mqTube((P2){173, gy - 2}, (P2){173, 4}, 5, MQ_STEEL);
    float open = (wide ? 17 : 2) * smooth(e * 1.5f - 0.5f) + 2;
    for (int s = 1; s >= -1; s -= 2) { P2 h = mqPolar(hip, 4, a + s * 90), kn = mqPolar(h, THIGH, a + s * open), an = mqPolar(kn, SHIN, a + s * open); mqLeg(h, kn, an, a + s * open - 25); }
    mqCap(mqPolar(sh, 4, a + 90), mqPolar(sh, 4, a - 90), 15, INK); mqTorso(hip, mqLerp2(hip, sh, 0.5f), sh); mqCap(mqPolar(sh, 4, a + 90), mqPolar(sh, 4, a - 90), 12, COACH.shirt);
    // el brazo de arriba, por detras de la cabeza; los dos, rectos
    mqArm(hi, mqJoint(hi, h0, 18, 17.7f, -1), h0);
    mqHead(sh, mqPolar(sh, 15.5f, a + 180), FACE_FRONT + a - 90);
    mqArm(lo, mqJoint(lo, h1, 18, 17.7f, 1), h1);
}

// ---------- Sentadillas, de lado ----------
enum { SQ_BACK, SQ_FRONT, SQ_BOX, SQ_ZERCH, SQ_BELLS, SQ_GOBLET, SQ_SMITH, SQ_FREE };
static void dSquat(int var, const ArtLoad *l, float t) { // t: 0 de pie, 1 abajo
    const float gy = 108;
    bool up = var == SQ_FRONT || var == SQ_GOBLET || var == SQ_ZERCH; // con el peso delante, el tronco va mas recto
    float a = -86 + (var == SQ_BOX ? 42 : var == SQ_SMITH ? 22 : up ? 20 : 34) * t;
    P2 an = {var == SQ_SMITH ? 126 : 118, gy - 6}, hip = {118 - (var == SQ_BOX ? 27 : up ? 17 : 21) * t, gy - 46.5f + (var == SQ_BOX ? 21 : 26) * t};
    if (var == SQ_SMITH) { hip.y = gy - 45.5f + 24 * t; hip.x = 117 - 26 * cosf(a * 0.0174533f); } // la barra solo sube y baja
    P2 sh = mqPolar(hip, 26, a), hd = mqPolar(sh, 18, a + (up ? 4 : 0) - 8 * t);
    mqGround(68, 190, gy);
    if (var == SQ_SMITH) mqTube((P2){sh.x - 7, gy - 2}, (P2){sh.x - 7, 3}, 4, MQ_STEEL);
    if (var == SQ_BOX) { uOutline(72, 89.5f, 27, gy - 89.5f, 2, 1.5f, INK, TRACK); uLine(74, 98, 97, 98, 1.5f, SUN_E); }
    mqLegTo(hip, an, -1, 0);
    mqTorso(hip, mqLerp2(hip, sh, 0.5f), sh); mqHead(sh, hd, 6 * t);
    switch (var) {
    case SQ_FRONT: { P2 b = add(sh, 9, -3); mqArm(sh, add(sh, 15, 2 + 2 * t), add(b, 1, -2)); barEnd(b, l, 13); break; } // los codos, altos
    case SQ_ZERCH: { P2 el = add(sh, 9, 13); mqArm(sh, el, add(el, 9, -11)); barEnd(add(el, 3, -3), l, 13); break; }
    case SQ_BELLS: { P2 ha = add(sh, 1, 30); mqArm(sh, add(sh, 0, 15), ha); bellSide(add(ha, 0, 1), l, 0); uDisc(ha.x, ha.y, 3.4f, COACH.skin); break; }
    case SQ_GOBLET: { P2 ha = add(sh, 14, 3); bellSide(add(ha, 1, 3), l, 90); mqArm(sh, add(sh, 7, 14), ha); break; }
    case SQ_FREE: { P2 ha = add(sh, 28, 6 - 4 * t); mqArm(sh, mqJoint(sh, ha, UARM, FARM, 1), ha); break; }
    default: { P2 b = add(sh, -7, -4); mqArm(sh, add(sh, -5, 14), add(b, 5, 2)); barEnd(b, l, 13); }
    }
}
// ---------- Peso muerto: del suelo hasta quedar de pie. t: 0 abajo, 1 de pie ----------
static void dDeadlift(bool hex, const ArtLoad *l, float t) { // de lado
    const float gy = 108, R = 14;
    float a = (hex ? -46 : -36) - (hex ? 41 : 51) * t, bx = hex ? 116 : 121;
    P2 an = {112, gy - 6}, hip = mqLerp2((P2){hex ? 97 : 99, hex ? 76 : 78}, (P2){112, gy - 46.5f}, t), sh = mqPolar(hip, 26, a), hd = mqPolar(sh, 18, a + 10 * (1 - t) - 14 * (1 - t));
    P2 ha = {bx, sh.y + sqrtf(32.5f * 32.5f - (bx - sh.x) * (bx - sh.x))};
    ha.y = fminf(ha.y, gy - R - (hex ? 4 : 1)); // el disco nunca se hunde en el suelo
    mqGround(68, 176, gy);
    mqLegTo(hip, an, -1, 0);
    mqTorso(hip, mqLerp2(hip, sh, 0.5f), sh); mqHead(sh, hd, 24 * (1 - t));
    P2 b = add(ha, 0, hex ? 4 : 0);
    if (hex) { mqTube(add(b, -21, 0), add(b, 21, 0), 3.5f, MQ_STEEL); barDisc(b, l, R); mqTube(add(b, -6, 0), add(ha, -6, -1), 2.5f, MQ_STEEL); mqTube(add(b, 6, 0), add(ha, 6, -1), 2.5f, MQ_STEEL); mqTube(add(ha, -6, -1), add(ha, 6, -1), 2.5f, MQ_STEEL); }
    mqArm(sh, mqJoint(sh, ha, 16.5f, 16, 1), ha);
    if (!hex) barDisc(b, l, R);
}
static void dSumo(const ArtLoad *l, float t) { // de frente: los pies muy abiertos y las manos por dentro
    const float gy = 108, cx = 137, R = 14;
    float hy = 83 - 15 * t, sy = 60 - 17 * t, by = fminf(sy + 32.5f, gy - R - 1);
    mqGround(cx - 62, cx + 62, gy);
    for (int s = -1; s <= 1; s += 2) { P2 h = {cx + s * 6, hy}, an = {cx + s * 27, gy - 6}; mqLeg(h, mqJoint(h, an, THIGH, SHIN, -s), an, 90 - s * 60); }
    bust((P2){cx, hy}, (P2){cx, (hy + sy) / 2}, (P2){cx, sy + 2}, (P2){cx - 7, sy + 1}, (P2){cx + 7, sy + 1});
    mqHead((P2){cx, sy}, (P2){cx, sy - 19 + 4 * (1 - t)}, FACE_FRONT);
    mqTube((P2){cx - 56, by}, (P2){cx + 56, by}, 3, MQ_STEEL);
    for (int s = -1; s <= 1; s += 2) { uBox(cx + s * 46 - 4.5f, by - R, 9, R * 2, 2.5f, INK); uBox(cx + s * 46 - 3, by - R + 1.5f, 6, R * 2 - 3, 1.5f, plateCol(l)); }
    for (int s = -1; s <= 1; s += 2) { P2 p = {cx + s * 9, sy}, ha = {cx + s * 8, by}; mqArm(p, mqJoint(p, ha, 16.5f, 16, s), ha); }
}

// ---------- De pie o sentado, de frente ----------
#define SIDES for (int s = -1; s <= 1; s += 2)
// El cuerpo sin brazos: sy, hombros; hy, cadera; gy, suelo. Sentado, los muslos vienen hacia delante.
static void frontBody(float cx, float sy, float hy, float gy, bool seat) {
    SIDES {
        P2 h = {cx + s * 5.5f, hy}, an = {cx + s * (seat ? 14 : 9), gy - 6};
        mqLeg(h, seat ? (P2){cx + s * 14, hy + 7} : mqJoint(h, an, THIGH, SHIN, -s), an, 90 - s * 40);
    }
    bust((P2){cx, hy}, (P2){cx, (hy + sy) / 2}, (P2){cx, sy + 1}, (P2){cx - 7, sy}, (P2){cx + 7, sy});
}
// Una barra vista de frente, con los discos de canto.
// Los discos de una barra vista de frente. Van despues de la barra: la tapan y solo asoma la punta.
static void barFront(float cx, float y, float half, float r, const ArtLoad *l) {
    SIDES { uBox(cx + s * (half - 6) - 4, y - r, 8, r * 2, 2.5f, INK); uBox(cx + s * (half - 6) - 2.5f, y - r + 1.5f, 5, r * 2 - 3, 1.5f, plateCol(l)); }
}
enum { CU_BAR, CU_EZ, CU_REV, CU_CROSS };
static void dCurlFront(int var, bool odd, const ArtLoad *l, float t) {
    const float cx = 137, gy = 111, sy = 40;
    float a = (90 - 142 * t) * 0.0174533f, dy = 14.5f * sinf(a), out = 1 + 0.12f * cosf(a); // el antebrazo viene hacia delante y sube
    mqGround(cx - 46, cx + 46, gy); frontBody(cx, sy, 64, gy, false); mqHead((P2){cx, sy}, (P2){cx, sy - 19}, FACE_FRONT);
    if (var == CU_CROSS) { // un brazo cada vez: la mancuerna cruza por delante del pecho
        SIDES { bool mv = (s > 0) == odd; float u = mv ? t : 0; P2 p = {cx + s * 9, sy}, el = {cx + s * 13, sy + 15}, ha = {cx + s * (15 - 17 * u), sy + 30 - 23 * u - 2 * sinf(3.1416f * u)}; if (!mv) { mqArm(p, el, ha); bellSide(ha, l, 90); uDisc(ha.x, ha.y, 3.4f, COACH.skin); } }
        int s = odd ? 1 : -1; P2 ha = {cx + s * (15 - 17 * t), sy + 30 - 23 * t - 2 * sinf(3.1416f * t)};
        mqArm((P2){cx + s * 9, sy}, (P2){cx + s * 13, sy + 15}, ha); bellSide(ha, l, 90); uDisc(ha.x, ha.y, 3.4f, COACH.skin);
        return;
    }
    float y = sy + 15 + dy, half = var == CU_EZ ? 34 : 42;
    float hx = var == CU_EZ ? 11.5f : 14;
    SIDES mqArm((P2){cx + s * 9, sy}, (P2){cx + s * 13, sy + 15}, (P2){cx + s * hx * out, y});
    if (var == CU_EZ) { // la barra Z: sube y baja entre las manos
        static const float Z[] = {-34, 0, -20, 0, -15, -3.5f, -8, 2.5f, 0, -1.5f, 8, 2.5f, 15, -3.5f, 20, 0, 34, 0};
        for (int j = 0; j < 2; j++) for (int k = 0; k < 8; k++) mqCap((P2){cx + Z[k * 2], y + Z[k * 2 + 1]}, (P2){cx + Z[k * 2 + 2], y + Z[k * 2 + 3]}, j ? 2.8f : 5.8f, j ? MQ_STEEL : INK);
    } else mqTube((P2){cx - half, y}, (P2){cx + half, y}, 2.8f, MQ_STEEL);
    barFront(cx, y, half, 6 + 5 * sqrtf(fminf(1, kilos(l) / 5000.0f)), l);
    SIDES { // los dedos, por encima de la barra
        P2 ha = {cx + s * hx * out, y}; fist(ha);
        if (var == CU_REV) for (int k = -1; k <= 1; k++) uLine(ha.x + k * 2, ha.y - 2.5f, ha.x + k * 2, ha.y, 1, COACH.skinD); // los nudillos
    }
}
static void dCurlSide(int var, const ArtLoad *l, float t, float twist) { // var 0: palmas arriba, 1: martillo, 2: Zottman. twist: 1 a medio giro
    const float gy = 108;
    P2 hip = {126, gy - 46.5f}, sh = {127, gy - 72.5f}, el = add(sh, 1, 15), ha = mqPolar(el, FARM, 88 - 140 * t);
    mqGround(80, 178, gy);
    mqLegTo(hip, (P2){126, gy - 6}, -1, 0); mqTorso(hip, mqLerp2(hip, sh, 0.5f), sh); mqHead(sh, add(sh, 1, -18), 4);
    if (var != 1) { // la mano asoma segun gira la mancuerna
        mqArm(sh, el, ha);
        if (twist <= 0) bellEnd(ha, l); else { bellTurn(ha, l, 178 - 140 * t, 1 - twist); uDisc(ha.x, ha.y, 2 + 2.9f * twist, INK); uDisc(ha.x, ha.y, 3.4f * twist, COACH.skin); }
    }
    else { bellSide(ha, l, 178 - 140 * t); mqArm(sh, el, ha); }
}
static void dLateral(const ArtLoad *l, float t) {
    const float cx = 137, gy = 111, sy = 40;
    mqGround(cx - 46, cx + 46, gy); frontBody(cx, sy, 64, gy, false); mqHead((P2){cx, sy}, (P2){cx, sy - 19}, FACE_FRONT);
    SIDES {
        float d = 80 - 78 * t; P2 p = {cx + s * 9, sy}, el = mqPolar(p, 16.5f, s > 0 ? d - 5 : 185 - d), ha = mqPolar(el, 15.5f, s > 0 ? d + 5 : 175 - d);
        mqArm(p, el, ha); bellEnd(ha, l);
    }
}
enum { OH_BAR, OH_PUSH, OH_BELL, OH_SBELL, OH_SBAR, OH_ARNOLD, OH_SMITH };
static void dOverhead(int var, const ArtLoad *l, float t) { // press por encima de la cabeza, de frente
    const float cx = 146, gy = 118;
    bool seat = var >= OH_SBELL, bell = var == OH_BELL || var == OH_SBELL || var == OH_ARNOLD;
    float dip = 0, u = t;
    if (var == OH_PUSH) { dip = 4.5f * (t < 0.36f ? sinf(3.1416f * t / 0.36f) : 0); u = smooth((t - 0.24f) / 0.76f); } // dobla un poco las rodillas y sale con el impulso
    float sy = seat ? 58 : 47 + dip, hy = seat ? 82 : 71 + dip;
    mqGround(cx - 52, cx + 52, gy);
    if (seat) {
        mqTube((P2){cx, gy - 3}, (P2){cx, hy + 6}, 5, MQ_STEEL); mqTube((P2){cx - 14, gy - 3}, (P2){cx + 14, gy - 3}, 3, MQ_STEEL);
        uOutline(cx - 14, sy - 15, 28, 44, 6, 1.5f, INK, MQ_PAD); uOutline(cx - 16, hy + 2, 32, 8, 3.5f, 1.5f, INK, MQ_PAD);
    }
    if (var == OH_SMITH) SIDES mqTube((P2){cx + s * 33, gy - 2}, (P2){cx + s * 33, 5}, 4, MQ_STEEL);
    frontBody(cx, sy, hy, gy, seat);
    mqHead((P2){cx, sy}, (P2){cx, sy - 19}, FACE_FRONT);
    float yb = sy - (var == OH_SBAR || var == OH_SMITH ? 4 : 1) + ((sy - 32) - (sy - 1)) * u, hx = bell ? 20 - 5 * u : 16 - u;
    if (bell) yb = sy - 7 - 24.5f * u;
    float tw = 1;
    if (var == OH_ARNOLD) { tw = smooth(u * 1.8f); hx = 7 + 13 * tw - 5 * u; yb = sy - 4 - 27.5f * u; } // de las palmas hacia dentro a hacia delante
    SIDES {
        P2 p = {cx + s * 9, sy}, ha = {cx + s * hx, yb}, e0 = {cx + s * (bell ? var == OH_ARNOLD ? 10 + 11 * tw : 21 : 15.5f), sy + (bell ? 8 : 13)}, e1 = {cx + s * (bell ? 14 : 13.5f), sy - 16};
        if (bell) bellSide(ha, l, 0);
        mqArm(p, mqLerp2(e0, e1, u), ha);
        if (bell && tw < 0.5f) uLine(ha.x - 2.4f, ha.y - 1, ha.x + 2.4f, ha.y - 1, 1.2f, COACH.skinD); // el dorso de la mano
    }
    if (!bell) { mqTube((P2){cx - 50, yb}, (P2){cx + 50, yb}, 3, MQ_STEEL); barFront(cx, yb, 50, 7 + 5 * sqrtf(fminf(1, kilos(l) / 8000.0f)), l); SIDES fist((P2){cx + s * hx, yb}); }
}
// ---------- Remos y bisagra de cadera, de lado ----------
enum { RW_BAR, RW_T, RW_BELL };
static void dRow(int var, const ArtLoad *l, float t) {
    const float gy = 108;
    float a = var == RW_T ? -36 : -27;
    P2 an = {118, gy - 6}, hip = {102, gy - 42}, sh = mqPolar(hip, 26, a), hd = mqPolar(sh, 18, a - 8);
    P2 lo = add(sh, var == RW_T ? 1 : -1, 32), hi = var == RW_T ? add(sh, 1, 17) : mqPolar(mqPolar(hip, 13, a), 8, a + 90), ha = mqLerp2(lo, hi, t);
    mqGround(48, 184, gy);
    if (var == RW_T) { // un extremo fijo en el suelo, detras
        P2 pv = {54, gy - 6}; float d = atan2f(ha.y - pv.y, ha.x - pv.x) / 0.0174533f; P2 e = mqPolar(ha, 21, d), c = mqPolar(ha, 13, d), p = mqPolar(c, 11, d + 90), q = mqPolar(c, -11, d + 90);
        uBox(46, gy - 9, 16, 9, 2, INK);
        mqLegTo(add(hip, 3, 0), add(an, 9, -2), -1, 0); mqTube(pv, e, 3, MQ_STEEL); // entre las dos piernas
        uLine(p.x, p.y, q.x, q.y, 8, INK); p = mqPolar(c, 9.5f, d + 90); q = mqPolar(c, -9.5f, d + 90); uLine(p.x, p.y, q.x, q.y, 5, plateCol(l));
        mqLegTo(hip, add(an, -3, 0), -1, 0);
    } else mqLegTo(hip, an, -1, 0);
    mqTorso(hip, mqLerp2(hip, sh, 0.5f), sh); mqHead(sh, hd, 32);
    if (var == RW_BELL) bellSide(ha, l, 0);
    mqArm(sh, mqJoint(sh, ha, 16.5f, 16, 1), ha);
    if (var == RW_BAR) barEnd(ha, l, 14);
}
enum { HG_BAR, HG_BACK, HG_BELL };
static void dHinge(int var, const ArtLoad *l, float t) { // t: 0 de pie, 1 inclinado
    const float gy = 108;
    float a = -87 + (var == HG_BACK ? 62 : 68) * t;
    P2 an = {116, gy - 6}, hip = {116 - 17 * t, gy - 46.3f + 3.5f * t}, sh = mqPolar(hip, 26, a), hd = mqPolar(sh, 18, a + 4 - 10 * t);
    mqGround(62, 178, gy);
    mqLegTo(hip, an, -1, 0);
    mqTorso(hip, mqLerp2(hip, sh, 0.5f), sh); mqHead(sh, hd, 44 * t);
    if (var == HG_BACK) { P2 b = add(mqPolar(sh, 7, a - 90), 0, -2 - 2 * (1 - t)); mqArm(sh, mqPolar(mqPolar(sh, 13, a + 180), 4, a + 90), mqLerp2(b, sh, 0.4f)); barEnd(b, l, 13); return; }
    float bx = 123 - t; P2 ha = {bx, sh.y + sqrtf(32.5f * 32.5f - (bx - sh.x) * (bx - sh.x))};
    mqArm(sh, mqLerp2(sh, ha, 0.51f), ha);
    if (var == HG_BELL) bellEnd(ha, l); else barEnd(ha, l, 14);
}
static void dRowOne(bool other, const ArtLoad *l, float t) { // una mano y una rodilla en el banco
    const float gy = 98;
    P2 hip = {94, 51}, sh = {119, 44}, hd = mqPolar(sh, 18, -18), lo = {119, 76}, hi = {106, 53}, ha = mqLerp2(lo, hi, t);
    P2 el = mqJoint(sh, ha, 16.5f, 16, 1), sup = {127, 72}, an = {92, gy - 6};
    mqGround(52, 176, gy);
    mqTube((P2){80, gy - 2}, (P2){80, 80}, 4, MQ_STEEL); mqTube((P2){136, gy - 2}, (P2){136, 80}, 4, MQ_STEEL); mqTube((P2){74, gy - 3}, (P2){142, gy - 3}, 3, MQ_STEEL);
    uOutline(66, 75, 80, 8, 3.5f, 1.5f, INK, MQ_PAD);
    if (other) { mqLegTo(hip, an, -1, 0); mqLeg(hip, (P2){97, 71}, (P2){78, 71}, 175); } else mqLeg(hip, (P2){97, 71}, (P2){78, 71}, 175);
    mqArm(sh, mqJoint(sh, sup, 15, 15, -1), sup);
    if (!other) mqLegTo(hip, an, -1, 0);
    mqTorso(hip, mqLerp2(hip, sh, 0.5f), sh); mqHead(sh, hd, 34);
    bellSide(ha, l, 0); mqArm(sh, el, ha);
}
// ---------- Poleas y maquinas de pecho ----------
static void dCableCurl(bool rope, const ArtLoad *l, float t) {
    P2 pl = {130, 80}, hip = {76, 47}, sh = {78, 27}, el = {79, 42}, ha = mqPolar(el, FARM + 1, 76 - 128 * t), c = mqStack(160, 6, l, t);
    mqGround(48, 200, 88);
    mqTube((P2){132, 85}, (P2){160, 85}, 3, MQ_STEEL); mqCable((P2){177, 4}, c);
    mqLeg(hip, (P2){78, 65}, (P2){75, 82}, 0); mqTorso(hip, (P2){77, 37}, sh); mqHead(sh, (P2){81, 11}, 6);
    float d = sqrtf((pl.x - ha.x) * (pl.x - ha.x) + (pl.y - ha.y) * (pl.y - ha.y));
    P2 kn = rope ? mqLerp2(ha, pl, 9 / d) : ha;
    mqCable(pl, kn); mqPulley(pl);
    if (rope) { mqTube(kn, mqLerp2(kn, ha, 1.5f), 2.5f, CORAL); uDisc(kn.x, kn.y, 3, INK); mqArm(sh, el, ha); }
    else { mqArm(sh, el, ha); uDisc(ha.x, ha.y, 3.6f, INK); uDisc(ha.x, ha.y, 2.2f, CORAL); }
}
static void dCross(bool low, const ArtLoad *l, float t) { // de frente, entre dos torres
    const float cx = 110, gy = 88;
    float sy = 33, hy = 54;
    mqGround(cx - 92, cx + 92, gy);
    P2 pl[2], ha[2];
    SIDES {
        int k = s > 0; P2 c = mqStack(k ? 164 : 22, 6, l, t); float x = cx + s * 71;
        mqCable((P2){x, 4}, c); pl[k] = (P2){cx + s * 50, low ? 80 : 8};
        mqTube((P2){x, low ? 85 : 3}, (P2){pl[k].x, low ? 85 : 3}, 3, MQ_STEEL);
        if (low) mqTube((P2){x - 9, 3}, (P2){x + 9, 3}, 3, MQ_STEEL);
        float q = sinf(1.5708f * t);
        ha[k] = low ? (P2){cx + s * (26 - 21 * t), sy + 21 - 15 * q} : (P2){cx + s * (35 - 30 * t), sy - 5 + 27 * q}; // en arco
    }
    SIDES mqLeg((P2){cx + s * 5.5f, hy}, (P2){cx + s * 8, 69}, (P2){cx + s * 9, s > 0 ? 82 : 79}, 90 - s * 40);
    bust((P2){cx, hy}, (P2){cx, 44}, (P2){cx, sy + 1}, (P2){cx - 7, sy}, (P2){cx + 7, sy}); mqHead((P2){cx, sy}, (P2){cx, sy - 18}, FACE_FRONT);
    SIDES {
        int k = s > 0; P2 p = {cx + s * 9, sy}, el = mqJoint(p, ha[k], 15, 14.5f, s * (low ? 1 : -1));
        if (!low) el = add(mqLerp2(p, ha[k], 0.5f), s * (1 + 7 * t), 1 - 2 * t); else el = add(mqLerp2(p, ha[k], 0.5f), s * (1 + 9 * t), 5 * t);
        mqArm(p, el, ha[k]); stirrup(pl[k], ha[k], 4.5f, 9.5f); mqPulley(pl[k]); fist(ha[k]);
    }
}
static void dPecDeck(const ArtLoad *l, float t) {
    const float cx = 92, sy = 37;
    float w = cosf((4 + 85 * t) * 0.0174533f); // brazos en cruz que se cierran por delante
    P2 c = mqStack(164, 4, l, t);
    mqGround(36, 200, 88); mqCable(c, (P2){181, 6});
    mqTube((P2){cx, 86}, (P2){cx, 4}, 6, MQ_STEEL); mqTube((P2){cx, 85}, (P2){166, 85}, 3, MQ_STEEL); mqTube((P2){cx, 3}, (P2){166, 3}, 3, MQ_STEEL);
    uOutline(cx - 14, 20, 28, 44, 6, 1.5f, INK, MQ_PAD);
    mqSeatAt(cx - 17, 64, 34);
    SIDES { P2 k = {cx + s * (4 + 34 * w), 8}; mqTube((P2){cx, 8}, k, 3.5f, CORAL); mqTube(k, (P2){k.x, sy}, 3, CORAL); }
    SIDES mqLeg((P2){cx + s * 6, 61}, (P2){cx + s * 13, 67}, (P2){cx + s * 13, 82}, 90 - s * 45);
    bust((P2){cx, 59}, (P2){cx, 48}, (P2){cx, sy + 1}, (P2){cx - 7, sy}, (P2){cx + 7, sy}); mqHead((P2){cx, sy}, (P2){cx, sy - 18}, FACE_FRONT);
    SIDES { float x = cx + s * (4 + 34 * w); mqTube((P2){x, sy - 5}, (P2){x, sy + 9}, 3, CORAL); mqArm((P2){cx + s * 9, sy}, (P2){cx + s * (15 + 8 * w), sy + 3}, (P2){x, sy + 2}); } // los agarres, por delante del pecho
}
static void dChestPress(const ArtLoad *l, float t) {
    P2 hip = {92, 61}, sh = {87, 36}, pv = {112, 5}, c = mqStack(34, 6, l, t);
    P2 ha = {101 + 15 * t, 42 - t}, el = mqJoint(sh, ha, UARM, FARM, 1);
    mqGround(26, 178, 88); mqCable((P2){51, 4}, c);
    mqTube((P2){51, 3}, pv, 4, MQ_STEEL); mqTube((P2){68, 85}, (P2){124, 85}, 3, MQ_STEEL); mqTube((P2){92, 85}, (P2){92, 72}, 4, MQ_STEEL); mqTube((P2){73, 85}, (P2){73, 4}, 4, MQ_STEEL);
    mqTube((P2){75, 24}, (P2){80, 62}, 5, MQ_PAD); mqSeatAt(78, 68, 28);
    mqLeg(hip, (P2){112, 63}, (P2){114, 82}, 0); mqTorso(hip, mqLerp2(hip, sh, 0.5f), sh); mqHead(sh, (P2){88, 18}, 0);
    P2 b = add(ha, 1, 9); mqTube(pv, add(ha, 4, -10), 3.5f, CORAL); mqTube(add(ha, 4, -10), add(ha, 1, -6), 3, CORAL); mqTube(add(ha, 1, -6), b, 3, CORAL); uDisc(pv.x, pv.y, 4, INK); uDisc(pv.x, pv.y, 2.5f, MQ_STEEL);
    mqArm(sh, el, ha);
}
enum { GL_BAR, GL_FLOOR, GL_ONE };
static void dBridge(int var, bool other, const ArtLoad *l, float t) { // de lado: sube la cadera hasta quedar en linea
    bool bar = var == GL_BAR;
    P2 sh = bar ? (P2){82, 55} : (P2){76, 79}; float a = bar ? 40 - 40 * t : -1 - 28 * t;
    P2 hip = mqPolar(sh, 26, a), an = bar ? (P2){130, 82} : (P2){124, 82}, hd = bar ? mqPolar(sh, 18, 196 + 18 * t) : (P2){58, 77};
    mqGround(34, 180, 88);
    if (bar) { mqTube((P2){62, 86}, (P2){62, 70}, 4, MQ_STEEL); mqTube((P2){80, 86}, (P2){80, 70}, 4, MQ_STEEL); uOutline(50, 62.5f, 38, 8, 3.5f, 1.5f, INK, MQ_PAD); }
    P2 k2 = mqPolar(hip, THIGH, a - 14 - 6 * t), a2 = mqPolar(k2, SHIN, a - 14 - 6 * t); // la pierna en alto, en linea con el muslo
    if (var == GL_ONE) { k2 = mqPolar(hip, THIGH, -52 + 8 * t); a2 = mqPolar(k2, SHIN, -54 + 8 * t); }
    if (var == GL_ONE && !other) mqLeg(hip, k2, a2, -140);
    if (var == GL_ONE && other) mqLegTo(hip, an, -1, 0);
    mqTorso(hip, mqLerp2(hip, sh, 0.5f), sh); mqHead(sh, hd, bar ? -62 + 6 * t : -88);
    if (!(var == GL_ONE && other)) mqLegTo(hip, an, -1, 0); else mqLeg(hip, k2, a2, -140);
    if (bar) { P2 b = add(mqPolar(hip, 11, a - 90), 2, 0); mqArm(sh, mqJoint(sh, add(b, -4, 0), 16, 15, -1), add(b, -4, 0)); barEnd(b, l, 14); }
    else mqArm(sh, (P2){sh.x + 15, 84}, (P2){sh.x + 29, 84.5f});
}

// ---------- Zancadas, de lado ----------
enum { LU_BELLS, LU_BAR, LU_WALK };
// t: 0 de pie, 1 abajo. back: ya de vuelta. other: da el paso la otra pierna, la de detras del dibujo
static void dLunge(int var, bool other, bool back, const ArtLoad *l, float t) {
    const float gy = 108, L = 42;
    bool walk = var == LU_WALK && back; // andando no se vuelve: el pie de atras pasa delante
    float go = walk ? 1 : smooth(t / 0.6f), air = walk ? 0 : 7 * sinf(3.1416f * clamp01(t / 0.6f));
    float hx = walk ? L - L / 2 * t : L / 2 * t, dn = smooth((t - 0.2f) / 0.8f), x0 = var == LU_WALK ? 128 - hx : 108;
    P2 hip = {x0 + hx, gy - 46.5f + 18.5f * dn}, sh = mqPolar(hip, 26, -86 + 3 * t), front = {x0 + L * go, gy - 6 - air}, rear = {x0 + 3 * t, gy - 6 - 5.5f * t};
    float toe = 52 * t;
    if (walk) { float u = smooth((1 - t) / 0.9f); rear = (P2){x0 + 3 + (L - 3) * u, gy - 11.5f + 5.5f * u - 5 * sinf(3.1416f * u)}; toe = 52 * (1 - u); }
    mqGround(68, 192, gy);
    if (var == LU_WALK) for (int k = 0; k < 8; k++) { float x = x0 - 63 + k * L / 2; if (x > 72 && x < 184) uLine(x, gy + 3, x + 6, gy + 3, 1.5f, mix(INK, SOFT, 0.5f)); } // el suelo pasa por debajo
    if (other) mqLegTo(hip, front, -1, -8 * sinf(3.1416f * go)); else mqLegTo(hip, rear, -1, toe);
    mqTorso(hip, mqLerp2(hip, sh, 0.5f), sh); mqHead(sh, mqPolar(sh, 18, -83), 2);
    if (other) mqLegTo(hip, rear, -1, toe); else mqLegTo(hip, front, -1, -8 * sinf(3.1416f * go));
    if (var == LU_BELLS) { P2 ha = add(sh, 0, 30); mqArm(sh, add(sh, -1, 15), ha); bellSide(add(ha, 0, 1), l, 0); uDisc(ha.x, ha.y, 3.4f, COACH.skin); }
    else if (var == LU_BAR) { P2 b = add(sh, -7, -4); mqArm(sh, add(sh, -5, 14), add(b, 5, 2)); barEnd(b, l, 13); }
    else mqArm(sh, add(sh, -10, 11), add(hip, 3, -5)); // las manos, en la cintura
}
static void dBulgarian(bool other, const ArtLoad *l, float t) { // el pie de atras, en un banco
    const float gy = 108;
    P2 hip = {120, gy - 44.5f + 16.5f * t}, sh = mqPolar(hip, 26, -86 + 11 * t), an = {131, gy - 6}, re = {87, gy - 29};
    mqGround(58, 184, gy);
    mqTube((P2){76, gy - 2}, (P2){76, gy - 20}, 4, MQ_STEEL); mqTube((P2){70, gy - 3}, (P2){82, gy - 3}, 3, MQ_STEEL); uOutline(62, gy - 24, 30, 8, 3.5f, 1.5f, INK, MQ_PAD);
    if (other) mqLegTo(hip, an, -1, 0); else mqLegTo(hip, re, -1, 172);
    mqTorso(hip, mqLerp2(hip, sh, 0.5f), sh); mqHead(sh, mqPolar(sh, 18, -83 + 6 * t), 4 * t);
    if (other) mqLegTo(hip, re, -1, 172); else mqLegTo(hip, an, -1, 0);
    P2 ha = add(sh, 0, 30); mqArm(sh, add(sh, -1, 15), ha); bellSide(add(ha, 0, 1), l, 0); uDisc(ha.x, ha.y, 3.4f, COACH.skin);
}

// ---------- Abdomen, en el suelo ----------
static void dPlank(float t, float e) { // e: de las rodillas a la plancha; t: respira
    P2 sh = {130, 66}, an = {63.5f, 77}, hip = mqLerp2(sh, an, 0.39f);
    hip.y += 7 * (1 - e) - 0.8f * t; sh.y -= 0.6f * t;
    mqGround(34, 180, 88);
    mqLegTo(hip, an, 1, 62);
    mqTorso(hip, add(mqLerp2(hip, sh, 0.5f), 0, -0.6f * t), sh); mqHead(sh, add(sh, 17.5f, -3), 62);
    mqArm(sh, (P2){130, 82.5f}, (P2){144, 83.5f});
}
static void dCrunch(bool full, float t) { // tumbado: se despegan solo los hombros, o sube todo el tronco
    P2 hip = {108, 78}, mid = mqPolar(hip, 13, 180 + (full ? 62 : 5) * t), sh = mqPolar(mid, 13, 180 + (full ? 76 : 26) * t);
    float h = 180 + (full ? 86 : 36) * t; P2 hd = mqPolar(sh, 17, h);
    mqGround(34, 180, 88); uOutline(54, 84.5f, 76, 4, 2, 1.2f, INK, MQ_PAD);
    mqLegTo(hip, (P2){hip.x + 28, 82}, -1, 0);
    mqTorso(hip, mid, sh); mqHead(sh, hd, h + 90);
    mqArm(sh, mqPolar(sh, 14, h + 40), mqPolar(hd, 6, h - 45)); // la mano junto a la cabeza, sin tirar
}

// ---------- Tumbado en el banco: solo se doblan los codos ----------
static void dSkull(bool bell, const ArtLoad *l, float t) {
    P2 hip = {106, 56}, sh = {80, 56}, hd = {62, 56}, el = add(sh, -3, -15);
    float a = (bell ? 152 : 184) + (bell ? 114 : 82) * t; P2 ha = mqPolar(el, FARM, a);
    mqGround(30, 190, 88);
    mqTube((P2){116, 86}, (P2){112, 72}, 4, MQ_STEEL); mqTube((P2){70, 86}, (P2){74, 68}, 4, MQ_STEEL); mqTube((P2){62, 85}, (P2){122, 85}, 3, MQ_STEEL);
    mqTube((P2){106, 68}, (P2){53, 68}, 5, MQ_PAD);
    mqLeg(hip, add(hip, 20, 2), (P2){124, 82}, 0);
    mqTorso(hip, mqLerp2(hip, sh, 0.5f), sh); mqHead(sh, hd, 270);
    if (bell) { bellSide(add(ha, -4, -1), l, a + 90); bellSide(ha, l, a + 90); }
    mqArm(sh, el, ha);
    if (!bell) barEnd(ha, l, 13);
}
static void dOverExt(const ArtLoad *l, float t) { // de pie, la mancuerna baja por detras de la cabeza
    const float gy = 122;
    P2 hip = {146, gy - 46.5f}, sh = {147, gy - 72.5f}, el = add(sh, -1, -15.5f);
    float a = 128 + 140 * t; P2 ha = mqPolar(el, FARM, a), c = mqPolar(ha, 6, a);
    mqGround(98, 196, gy);
    mqLegTo(hip, (P2){146, gy - 6}, -1, 0); mqTorso(hip, mqLerp2(hip, sh, 0.5f), sh);
    bellSide(c, l, a); mqHead(sh, add(sh, 1, -18), 4);
    mqArm(sh, el, ha);
}

// ---------- Aperturas: desde la cabeza en el banco plano y de frente en el inclinado ----------
static void dFly(bool incl, const ArtLoad *l, float t) {
    const float cx = 137, gy = 111, sy = incl ? 58 : 72;
    mqGround(cx - 48, cx + 48, gy);
    if (incl) {
        mqTube((P2){cx, gy - 3}, (P2){cx, sy + 24}, 5, MQ_STEEL); mqTube((P2){cx - 14, gy - 3}, (P2){cx + 14, gy - 3}, 3, MQ_STEEL);
        uOutline(cx - 13, sy - 26, 26, 46, 6, 1.5f, INK, MQ_PAD); uOutline(cx - 16, sy + 20, 32, 8, 3.5f, 1.5f, INK, MQ_PAD);
        frontBody(cx, sy, sy + 18, gy, true); mqHead((P2){cx, sy}, (P2){cx, sy - 16}, FACE_FRONT);
    } else {
        SIDES mqTube((P2){cx + s * 12, gy - 2}, (P2){cx + s * 6, sy + 12}, 4, MQ_STEEL);
        SIDES mqLeg((P2){cx + s * 7, sy - 1}, (P2){cx + s * 17, sy - 6}, (P2){cx + s * 21, gy - 8}, 90 - s * 40); // las piernas, al fondo
        uOutline(cx - 13, sy + 7, 26, 8, 3.5f, 1.5f, INK, MQ_PAD);
        mqCap((P2){cx - 8, sy}, (P2){cx + 8, sy}, 15, INK); mqCap((P2){cx - 8, sy}, (P2){cx + 8, sy}, 12, COACH.shirt);
    }
    SIDES {
        float d = (incl ? 2 : 4) - 80 * t; // en arco, con el codo siempre igual de doblado
        P2 p = {cx + s * 9, sy}, el = mqPolar(p, 15.5f, s > 0 ? d + 9 : 171 - d), ha = mqPolar(el, 15, s > 0 ? d - 13 : 193 - d);
        mqArm(p, el, ha); bellEnd(ha, l);
    }
    if (!incl) { // la coronilla, con la cara hacia el techo
        uDisc(cx, sy - 11, 3.4f, INK); uDisc(cx, sy - 11, 2, COACH.skin);
        SIDES { uDisc(cx + s * 9.5f, sy - 2, 3.4f, INK); uDisc(cx + s * 9.5f, sy - 2, 2, COACH.skin); }
        uDisc(cx, sy - 1, 10.8f, INK); uDisc(cx, sy - 1, 9.2f, COACH.skin);
    }
}

// ---------- Mas maquinas ----------
static void dLyingCurl(const ArtLoad *l, float t) { // femoral, boca abajo
    P2 hip = {98, 51}, sh = {72, 49}, kn = {119, 53}, c = mqStack(164, 6, l, t);
    float a = 4 - 112 * t; P2 an = mqPolar(kn, SHIN, a), ro = mqPolar(mqPolar(kn, 16, a), 8, a - 90);
    mqGround(34, 204, 88); mqCable(c, (P2){181, 8});
    mqTube((P2){181, 85}, (P2){60, 85}, 3, MQ_STEEL); mqTube((P2){74, 85}, (P2){74, 66}, 4, MQ_STEEL); mqTube((P2){kn.x, 85}, kn, 4, MQ_STEEL);
    mqTube((P2){62, 66}, (P2){57, 72}, 2.5f, MQ_STEEL);
    mqTube((P2){62, 62}, (P2){108, 64}, 5, MQ_PAD);
    mqTube(kn, ro, 3.5f, CORAL);
    mqLeg(hip, kn, an, a + 68);
    mqTorso(hip, mqLerp2(hip, sh, 0.5f), sh); mqHead(sh, add(sh, -17.5f, -2), 112);
    uDisc(kn.x, kn.y, 4, INK); uDisc(kn.x, kn.y, 2.4f, CORAL);
    mqRoller(ro, 5); mqArm(sh, add(sh, 5, 13), (P2){59, 71});
}
static void dShoulderMach(bool plates, const ArtLoad *l, float t) { // de frente, sentado; las palancas suben con las manos
    const float cx = 146, gy = 118, sy = 60, hy = 84;
    mqGround(cx - 56, plates ? cx + 56 : cx + 90, gy);
    if (!plates) { stackGy = gy; P2 c = mqStack(cx + 48, 30, l, t); stackGy = 88; mqCable(c, (P2){cx + 65, 24}); mqTube((P2){cx, 23}, (P2){cx + 65, 23}, 3, MQ_STEEL); }
    mqTube((P2){cx, gy - 3}, (P2){cx, 23}, 5, MQ_STEEL); mqTube((P2){cx - 34, gy - 3}, (P2){cx + 34, gy - 3}, 3, MQ_STEEL);
    float yb = sy - 5 - 25 * t;
    SIDES {
        P2 pv = {cx + s * 34, hy + 6}, k = {cx + s * 34, yb + 3};
        mqTube((P2){pv.x, gy - 3}, pv, 4, MQ_STEEL); mqTube(pv, k, 4, CORAL); mqTube(k, (P2){cx + s * 15, yb}, 3, CORAL);
        uDisc(pv.x, pv.y, 4, INK); uDisc(pv.x, pv.y, 2.4f, MQ_STEEL);
        if (plates) { int kg = kilos(l) / 2; float r = 7 + 6 * sqrtf(fminf(1, kg / 5000.0f)), y = yb + 16; mqTube((P2){k.x, y}, (P2){k.x + s * 12, y}, 3, MQ_STEEL); if (kg) { uBox(k.x + s * 7 - 4, y - r, 8, r * 2, 2.5f, INK); uBox(k.x + s * 7 - 2.5f, y - r + 1.5f, 5, r * 2 - 3, 1.5f, plateCol(l)); } }
    }
    uOutline(cx - 14, sy - 15, 28, 44, 6, 1.5f, INK, MQ_PAD); uOutline(cx - 16, hy + 2, 32, 8, 3.5f, 1.5f, INK, MQ_PAD);
    frontBody(cx, sy, hy, gy, true); mqHead((P2){cx, sy}, (P2){cx, sy - 19}, FACE_FRONT);
    SIDES { P2 p = {cx + s * 9, sy}, ha = {cx + s * (20 - 3 * t), yb}; mqArm(p, mqLerp2((P2){cx + s * 21, sy + 8}, (P2){cx + s * 15, sy - 15}, t), ha); }
}
static void dCalfMach(const ArtLoad *l, float t) {
    const float gy = 102;
    P2 toe = {112, gy - 9.5f}; float a = -20 + 62 * t;
    P2 an = mqPolar(toe, 7.5f, 180 + a), kn = add(an, 1, -20), hip = add(kn, 0, -20.5f), sh = add(hip, 2, -20), hd = add(sh, 3, -15.5f);
    stackGy = gy; P2 c = mqStack(168, 14, l, t); stackGy = 88;
    P2 pv = {150, 34}, pad = add(sh, -1, -8.5f);
    mqGround(68, 212, gy); mqCable(c, (P2){185, 14});
    uOutline(toe.x - 5.5f, gy - 6, 26, 6, 1, 1.5f, INK, TRACK);
    mqTube((P2){150, gy - 3}, (P2){150, 14}, 5, MQ_STEEL); mqTube((P2){130, gy - 3}, (P2){185, gy - 3}, 3, MQ_STEEL); mqTube((P2){150, 13}, (P2){185, 13}, 3, MQ_STEEL);
    mqLeg(hip, kn, an, a); mqTorso(hip, mqLerp2(hip, sh, 0.5f), sh); mqHead(sh, hd, 8);
    P2 k = add(pad, 17, 3); mqTube(pv, k, 4, CORAL); mqTube(k, pad, 4, CORAL); uDisc(pv.x, pv.y, 4.5f, INK); uDisc(pv.x, pv.y, 2.7f, MQ_STEEL);
    mqTube(add(pad, -5, 0), add(pad, 5, 0), 6, MQ_PAD);
    mqArm(sh, add(sh, 6, 13), add(k, 1, 3));
}
static void dFacePull(const ArtLoad *l, float t) { // la cuerda va a la cara y los codos se abren hacia fuera
    P2 pl = {140, 13}, hip = {72, 47}, sh = {72, 27}, hd = {74, 11}, c = mqStack(160, 6, l, t);
    P2 ha = mqLerp2(add(sh, 29, -5), add(hd, 11, 3), t), el = mqLerp2(add(sh, 14.5f, -1), add(sh, 1, -1), t);
    mqGround(44, 200, 88); mqTube((P2){142, 3}, (P2){177, 3}, 3, MQ_STEEL); mqTube((P2){140, 4}, pl, 3, MQ_STEEL); mqCable((P2){177, 4}, c);
    mqLeg(hip, (P2){78, 65}, (P2){80, 82}, 0); mqLeg(hip, (P2){69, 65}, (P2){62, 82}, 0); mqTorso(hip, (P2){72, 37}, sh); mqHead(sh, hd, 2);
    P2 kn = add(mqLerp2(ha, pl, 0.12f), 7 - 3 * t, 0);
    mqCable(pl, kn); mqPulley(pl);
    mqTube(kn, add(ha, -5 * t - 1, 2 * t - 1), 2.5f, CORAL); uDisc(kn.x, kn.y, 3, INK);
    mqArm(sh, el, ha);
}

// ---------- Kettlebell ----------
static void kettle(P2 ha, float deg) { // colgada de la mano, en la direccion deg
    P2 c = mqPolar(ha, 13, deg), p = mqPolar(ha, 4.5f, deg + 90), q = mqPolar(ha, -4.5f, deg + 90);
    mqTube(p, mqPolar(c, 5, deg + 90), 2.5f, MQ_STEELD); mqTube(q, mqPolar(c, -5, deg + 90), 2.5f, MQ_STEELD); mqTube(p, q, 2.5f, MQ_STEELD);
    uDisc(c.x, c.y, 9, INK); uDisc(c.x, c.y, 7.4f, SKY); uDisc(c.x - 2.5f, c.y - 2.5f, 1.8f, mix(SKY, WHITE, 0.5f));
}
static void dSwing(float t) { // t: 0 cadera atras y pesa entre las piernas, 1 de pie y pesa a la altura del pecho
    const float gy = 108;
    float u = smooth(t * 1.35f), a = -34 - 54 * u, b = 128 - 128 * t; // la cadera va por delante de la pesa
    P2 an = {112, gy - 6}, hip = {95 + 17 * u, gy - 38 - 8.5f * u}, sh = mqPolar(hip, 26, a), ha = mqPolar(sh, 30, b);
    mqGround(58, 186, gy);
    mqTorso(hip, mqLerp2(hip, sh, 0.5f), sh); mqHead(sh, mqPolar(sh, 18, a - 2 + 6 * u), 30 * (1 - u));
    kettle(ha, b + 6 * sinf(3.1416f * t));
    mqArm(sh, mqPolar(sh, 15.5f, b + 2), ha);
    mqLegTo(hip, an, -1, 0); // la pesa pasa entre las piernas
}

// ---------- Los que en la 0.9 iban con dibujo general ----------
// Remo sentado, el pecho en el cojin. La palanca gira abajo; plates: con discos, que suben al tirar.
static void dRowMach(bool plates, const ArtLoad *l, float t) {
    P2 hip = {66, 61}, sh = {64, 36}, pv = {110, 79}; float a = -116 - 27 * t; P2 ha = mqPolar(pv, 42, a);
    mqGround(36, plates ? 160 : 206, 88);
    mqTube((P2){50, 85}, (P2){plates ? 140 : 166, 85}, 3, MQ_STEEL); mqTube((P2){66, 85}, (P2){66, 74}, 4, MQ_STEEL); mqTube((P2){94, 85}, (P2){94, 42}, 4, MQ_STEEL); mqTube((P2){94, 42}, (P2){80, 41}, 3, MQ_STEEL);
    if (!plates) { P2 c = mqStack(166, 6, l, t); mqTube((P2){128, 85}, (P2){128, 3}, 4, MQ_STEEL); mqTube((P2){128, 3}, (P2){183, 3}, 3, MQ_STEEL); mqCable((P2){183, 5}, c); }
    mqTube((P2){77.5f, 31}, (P2){77.5f, 50}, 6, MQ_PAD); mqSeatAt(52, 68, 30);
    mqLeg(hip, (P2){86, 63}, (P2){92, 81}, 0); mqTorso(hip, mqLerp2(hip, sh, 0.5f), sh); mqHead(sh, (P2){66, 18}, 0);
    if (plates) { P2 h = mqPolar(pv, 27, a + 96); mqTube(pv, h, 4, CORAL); mqHorn(h, kilos(l), 16, plateCol(l)); }
    mqTube(pv, ha, 4, CORAL); uDisc(pv.x, pv.y, 5, INK); uDisc(pv.x, pv.y, 3, MQ_STEEL);
    mqArm(sh, mqJoint(sh, ha, UARM + 1, FARM + 1, 1), ha);
}
// Pajaros sentado, de frente y con el tronco echado sobre los muslos.
static void dRearFly(const ArtLoad *l, float t) {
    const float cx = 122, gy = 98, sy = 52;
    mqGround(cx - 48, cx + 48, gy);
    SIDES mqTube((P2){cx + s * 14, gy - 2}, (P2){cx + s * 9, 68}, 4, MQ_STEEL);
    uOutline(cx - 19, 62, 38, 8, 3.5f, 1.5f, INK, MQ_PAD);
    uDisc(cx, sy - 3, 14.5f, INK); uDisc(cx, sy - 3, 13, COACH.shirt); // la espalda, al fondo
    SIDES mqLeg((P2){cx + s * 7, 63}, (P2){cx + s * 9, 70}, (P2){cx + s * 8.5f, gy - 6}, 90 - s * 30);
    mqCap((P2){cx - 8, sy}, (P2){cx + 8, sy}, 15, INK); mqCap((P2){cx - 8, sy}, (P2){cx + 8, sy}, 12, COACH.shirt);
    SIDES {
        float d = 84 - 86 * t; P2 p = {cx + s * 10, sy}, el = mqPolar(p, 16, s > 0 ? d - 9 : 189 - d), ha = mqPolar(el, 15, s > 0 ? d + 9 : 171 - d); // el codo, siempre igual de doblado
        mqArm(p, el, ha); bellEnd(ha, l);
    }
    SIDES { uDisc(cx + s * 9.5f, sy + 4, 3.4f, INK); uDisc(cx + s * 9.5f, sy + 4, 2, COACH.skinD); } // la coronilla: mira al suelo
    uDisc(cx, sy + 3, 10.5f, INK); uDisc(cx, sy + 3, 9, COACH.skin);
}
// De espaldas a la polea alta y con el tronco echado hacia delante: los codos quietos por encima de la cabeza y el cable, recto hasta las manos.
static void dCableOver(const ArtLoad *l, float t) {
    const float gy = 122;
    P2 pl = {104, 14}, hip = {150, gy - 45}, sh = mqPolar(hip, 26, -36), el = mqPolar(sh, 16, -52); float a = 195 + 122 * t;
    P2 ha = mqPolar(el, FARM + 1, a);
    stackGy = gy; P2 c = mqStack(54, 10, l, t); stackGy = 88;
    mqGround(46, 206, gy); mqCable((P2){71, 7}, c);
    mqTube((P2){96, gy - 3}, (P2){96, 5}, 4, MQ_STEEL); mqTube((P2){71, 5}, (P2){104, 5}, 3, MQ_STEEL); mqTube((P2){88, gy - 3}, (P2){71, gy - 3}, 3, MQ_STEEL);
    mqLegTo(hip, (P2){136, gy - 8}, -1, 28);
    float d = sqrtf((pl.x - ha.x) * (pl.x - ha.x) + (pl.y - ha.y) * (pl.y - ha.y)); P2 kn = mqLerp2(ha, pl, 11 / d);
    mqCable(pl, kn); mqPulley(pl);
    mqArm(add(sh, 2, 0), add(el, 2, 0), add(ha, 2, 1));
    mqTorso(hip, mqLerp2(hip, sh, 0.5f), sh); mqLegTo(hip, (P2){168, gy - 6}, -1, 0); mqHead(sh, mqPolar(sh, 18, -12), 30);
    mqTube(kn, mqLerp2(kn, ha, 1.45f), 2.5f, CORAL); uDisc(kn.x, kn.y, 3, INK);
    mqArm(sh, el, ha);
}
// Curl y extension en maquina: el brazo apoyado en el cojin y el eje en el codo.
static void dArmMach(bool curl, const ArtLoad *l, float t) {
    P2 hip = {76, 61}, sh = {74, 36}, el = {89.5f, 41}, c = mqStack(160, 6, l, t); float a = curl ? 32 - 132 * t : -98 + 128 * t;
    P2 ha = mqPolar(el, FARM + 1, a), g = mqPolar(ha, 3, a);
    mqGround(46, 200, 88); mqCable((P2){177, 5}, c);
    mqTube((P2){62, 85}, (P2){160, 85}, 3, MQ_STEEL); mqTube((P2){76, 85}, (P2){76, 74}, 4, MQ_STEEL); mqTube((P2){118, 85}, (P2){118, 3}, 4, MQ_STEEL); mqTube((P2){118, 3}, (P2){177, 3}, 3, MQ_STEEL);
    mqTube((P2){59, 30}, (P2){63, 62}, 5, MQ_PAD); mqSeatAt(62, 68, 30);
    mqTube((P2){118, 58}, (P2){94, 51}, 3, MQ_STEEL);
    mqLeg(hip, (P2){97, 63}, (P2){100, 82}, 0); mqTorso(hip, mqLerp2(hip, sh, 0.5f), sh); mqHead(sh, (P2){75, 18}, 0);
    mqTube((P2){84, 49.5f}, (P2){97, 52}, 6, MQ_PAD);
    mqTube(el, g, 3.5f, CORAL); mqArm(sh, el, ha);
    mqTube(mqPolar(ha, 4, a + 90), mqPolar(ha, 4, a - 90), 2.2f, CORAL); fist(ha);
    uDisc(el.x, el.y, 3.2f, INK); uDisc(el.x, el.y, 1.8f, MQ_STEEL);
}
static void dBenchDip(float t) { // t: 1 arriba. Las manos en el borde del banco y los talones en el suelo
    P2 ha = {80, 57}, an = {130, 81}, sh = mqLerp2((P2){89, 43.5f}, (P2){87, 27.5f}, t), hip = mqPolar(sh, 26, 70 + 8 * t);
    mqGround(38, 164, 88);
    mqTube((P2){52, 86}, (P2){56, 70}, 4, MQ_STEEL); mqTube((P2){76, 86}, (P2){72, 70}, 4, MQ_STEEL); uOutline(46, 60.5f, 40, 8, 3.5f, 1.5f, INK, MQ_PAD);
    mqLegTo(hip, an, -1, -62); mqTorso(hip, mqLerp2(hip, sh, 0.5f), sh); mqHead(sh, add(sh, 2, -18), 4);
    mqArm(sh, mqJoint(sh, ha, 15.5f, 15, 1), ha);
}
static void dConcCurl(const ArtLoad *l, float t) { // sentado, el codo contra el muslo
    P2 hip = {84, 60}, sh = {99, 39}, el = {106, 54}, ha = mqPolar(el, FARM, 84 - 152 * t);
    mqGround(46, 162, 88);
    mqTube((P2){62, 86}, (P2){64, 76}, 4, MQ_STEEL); mqTube((P2){94, 86}, (P2){92, 76}, 4, MQ_STEEL); uOutline(52, 68, 48, 8, 3.5f, 1.5f, INK, MQ_PAD);
    mqLeg(hip, (P2){112, 63}, (P2){118, 81}, 0); // la pierna del otro lado: ahi se apoya el codo
    mqArm(add(sh, 2, 1), el, ha); bellEnd(ha, l);
    mqTorso(hip, mqLerp2(hip, sh, 0.5f), sh); mqHead(sh, mqPolar(sh, 18, -42), 34);
    mqLeg(hip, (P2){101, 68}, (P2){96, 82}, 0);
    mqArm(sh, (P2){90, 50}, (P2){99, 62}); // la otra mano, en su rodilla
}
#include "dib_remo_muneca.h"
static void dHack(const ArtLoad *l, float t) { // t: 1 arriba. El respaldo resbala por los railes; los pies, quietos en la plataforma
    const float gy = 114, A = -128, N = -38; // el eje del cuerpo y la perpendicular
    P2 B = {150, 106}, an = mqPolar(B, 9, N), hip = mqPolar(B, 20 + 17.5f * t, A), sh = mqPolar(hip, 26, A), hd = mqPolar(sh, 18, A);
    P2 r0 = mqPolar(mqPolar(B, 9, A), -19, N), r1 = mqPolar(r0, 101, A), bk = mqPolar(hip, -12, N), top = mqPolar(bk, 36, A);
    mqGround(52, 190, gy);
    mqTube((P2){r1.x + 6, gy - 3}, (P2){r1.x + 6, r1.y + 6}, 4, MQ_STEEL); mqTube((P2){r1.x + 6, gy - 3}, (P2){172, gy - 3}, 3, MQ_STEEL); mqTube(r0, r1, 4, MQ_STEEL);
    P2 p0 = mqPolar(mqPolar(an, -8, N), -7.5f, A), p1 = mqPolar(p0, 28, N); mqTube((P2){170, gy - 3}, mqLerp2(p0, p1, 0.75f), 4, MQ_STEEL); mqTube(p0, p1, 3.5f, MQ_STEELD);
    P2 h = mqPolar(mqPolar(sh, -19, N), 6, A); mqTube(mqPolar(sh, -10, N), h, 4, CORAL);
    mqTube(mqPolar(bk, -5, A), top, 6, MQ_PAD);
    mqLegTo(hip, an, -1, N); mqTorso(hip, mqLerp2(hip, sh, 0.5f), sh); mqHead(sh, hd, N + 6);
    mqHorn(h, kilos(l), 14, plateCol(l));
    P2 sp = mqPolar(mqPolar(sh, 7, A), 7, N); mqTube(mqPolar(sp, -8, N), sp, 4.5f, MQ_PAD); // la almohadilla del hombro
    P2 ha = mqPolar(sp, 6, N); mqTube(sp, ha, 2.5f, CORAL); mqArm(sh, mqPolar(sh, 15.5f, 28), ha);
}
static void dStandCurl(bool other, const ArtLoad *l, float t) { // femoral de pie, una pierna cada vez
    const float gy = 108;
    P2 hip = {110, gy - 46.5f}, sh = mqPolar(hip, 26, -74), kn = add(hip, 1, 21), ha = {135, 47}; float a = 94 + 98 * t;
    P2 an = mqPolar(kn, SHIN, a), ro = mqPolar(mqPolar(kn, 15.5f, a), 9.5f, a + 90);
    stackGy = gy; P2 c = mqStack(172, 12, l, t); stackGy = 88;
    mqGround(68, 214, gy); mqCable((P2){189, 9}, c);
    mqTube((P2){96, gy - 3}, (P2){172, gy - 3}, 3, MQ_STEEL); mqTube((P2){142, gy - 3}, (P2){142, 7}, 5, MQ_STEEL); mqTube((P2){142, 7}, (P2){189, 7}, 3, MQ_STEEL);
    mqTube((P2){142, 76}, (P2){123, 74}, 3, MQ_STEEL); mqTube((P2){142, 47}, ha, 3, MQ_STEEL);
    if (other) { mqTube(kn, ro, 3.5f, CORAL); mqLeg(hip, kn, an, a - 88); mqRoller(ro, 5); } else mqLeg(add(hip, 2, 0), add(kn, 2, 0), (P2){113, gy - 6}, 0);
    mqTube((P2){121, 64}, (P2){121, 78}, 6, MQ_PAD); // el cojin del muslo
    if (other) mqLeg(hip, kn, (P2){111, gy - 6}, 0); else { mqTube(kn, ro, 3.5f, CORAL); mqLeg(hip, kn, an, a - 88); mqRoller(ro, 5); }
    uDisc(kn.x, kn.y, 3.6f, INK); uDisc(kn.x, kn.y, 2, CORAL);
    mqTorso(hip, mqLerp2(hip, sh, 0.5f), sh); mqHead(sh, mqPolar(sh, 18, -80), 4);
    mqArm(sh, mqJoint(sh, ha, 15.5f, 15, 1), ha);
}
static void dThrustMach(const ArtLoad *l, float t) { // la espalda en el respaldo y el rodillo sobre la cadera
    P2 sh = {80, 50}, hip = mqPolar(sh, 26, 42 - 42 * t), an = {130, 75}, pv = {166, 70}, b = add(hip, 2, -12.5f);
    float a = atan2f(b.y - pv.y, b.x - pv.x) * 57.29578f; P2 k = mqPolar(pv, 40, a + 27), h = mqPolar(pv, 52, a + 48);
    mqGround(38, 192, 88);
    mqTube((P2){50, 85}, (P2){176, 85}, 3, MQ_STEEL); mqTube((P2){62, 85}, (P2){66, 60}, 4, MQ_STEEL); mqTube((P2){166, 85}, pv, 5, MQ_STEEL);
    mqTube((P2){62, 47}, (P2){72, 63}, 6, MQ_PAD);
    uOutline(120, 79.5f, 30, 8, 1, 1.5f, INK, TRACK);
    mqTube(pv, k, 4, CORAL); mqTube(k, h, 3.5f, CORAL); mqHorn(h, kilos(l), 14, plateCol(l));
    mqLegTo(hip, an, -1, 0); mqTorso(hip, mqLerp2(hip, sh, 0.5f), sh); mqHead(sh, mqPolar(sh, 18, 216 - 12 * t), -46 + 16 * t);
    mqTube(k, b, 4, CORAL); uDisc(pv.x, pv.y, 5, INK); uDisc(pv.x, pv.y, 3, MQ_STEEL); mqRoller(b, 5.5f);
    P2 ha = add(b, -8, -1); mqTube(b, ha, 2.5f, CORAL); mqArm(sh, mqJoint(sh, ha, 13, 12.5f, -1), ha);
}
static void dKickMach(bool other, const ArtLoad *l, float t) { // patada de gluteo: el tronco apoyado y una pierna hacia atras
    const float gy = 108;
    P2 hip = {116, gy - 46.5f}, sh = mqPolar(hip, 26, -48), kn = mqPolar(hip, THIGH, 74 + 66 * t), an = mqPolar(kn, SHIN, 128 + 20 * t), ro = mqPolar(an, 10, 212 + 20 * t - 6);
    stackGy = gy; P2 c = mqStack(176, 12, l, t); stackGy = 88;
    mqGround(52, 216, gy); mqCable((P2){193, 9}, c);
    mqTube((P2){104, gy - 3}, (P2){176, gy - 3}, 3, MQ_STEEL); mqTube((P2){158, gy - 3}, (P2){158, 7}, 5, MQ_STEEL); mqTube((P2){158, 7}, (P2){193, 7}, 3, MQ_STEEL); mqTube((P2){158, 66}, (P2){146, 62}, 3, MQ_STEEL);
    for (int k = 0; k < 2; k++) {
        if ((k == 1) != other) { mqTube(hip, ro, 3.5f, CORAL); mqLeg(hip, kn, an, 60 + 26 * t); mqRoller(ro, 5); }
        else mqLeg(add(hip, k ? 0 : 2, 0), add(hip, 3, 20.5f), (P2){hip.x + 1, gy - 6}, 0);
        if (!k) mqTube((P2){128, 65}, (P2){137, 55}, 6, MQ_PAD); // el cojin del pecho
    }
    mqTorso(hip, mqLerp2(hip, sh, 0.5f), sh); mqHead(sh, mqPolar(sh, 18, -58), 14);
    mqTube((P2){140, 60}, (P2){152, 60}, 5, MQ_PAD);
    mqArm(sh, (P2){141, 53.5f}, (P2){154, 50}); mqTube((P2){154, 60}, (P2){154, 53}, 2.5f, MQ_STEEL); fist((P2){154, 50});
}
static void dSeatCalf(const ArtLoad *l, float t) { // sentado: la almohadilla sube con las rodillas
    const float gy = 102;
    P2 toe = {120, gy - 11.5f}; float a = -22 + 58 * t;
    P2 an = mqPolar(toe, 7.5f, 180 + a), kn = add(an, 0, -20), hip = {92, 64}, sh = {90, 38.5f}, pad = add(kn, -5, -10.5f), pv = {146, 76}, k = add(kn, 11, -10);
    stackGy = gy; P2 c = mqStack(168, 14, l, t); stackGy = 88;
    mqGround(58, 212, gy); mqCable((P2){185, 11}, c);
    mqTube((P2){78, gy - 3}, (P2){168, gy - 3}, 3, MQ_STEEL); mqTube((P2){92, gy - 3}, (P2){92, 78}, 4, MQ_STEEL); mqTube((P2){146, gy - 3}, (P2){146, 9}, 5, MQ_STEEL); mqTube((P2){146, 9}, (P2){185, 9}, 3, MQ_STEEL);
    uOutline(toe.x - 4.5f, gy - 8, 22, 7, 1, 1.5f, INK, TRACK); mqSeatAt(76, 71, 30);
    mqLeg(hip, kn, an, a); mqTorso(hip, mqLerp2(hip, sh, 0.5f), sh); mqHead(sh, add(sh, 2, -18), 4);
    mqTube(pv, k, 4, CORAL); mqTube(k, pad, 4, CORAL); uDisc(pv.x, pv.y, 4.5f, INK); uDisc(pv.x, pv.y, 2.7f, MQ_STEEL);
    mqTube(add(pad, -6, 0), add(pad, 5, 0), 6, MQ_PAD);
    P2 ha = add(k, 0, -9); mqTube(k, ha, 2.5f, CORAL); mqArm(sh, mqJoint(sh, ha, 15, 14, 1), ha);
}
static void dCableCrunch(const ArtLoad *l, float t) { // de rodillas: la espalda se enrolla y la cadera no se mueve
    P2 pl = {132, 8}, hip = {82, 61}, kn = {90, 80.5f}, an = {69, 82}, c = mqStack(160, 6, l, t);
    float a0 = -76 + 44 * t, a1 = -56 + 98 * t; P2 mid = mqPolar(hip, 13, a0), sh = mqPolar(mid, 13, a1), hd = mqPolar(sh, 16.5f, a1 - 14 + 8 * t);
    P2 ha = mqPolar(hd, 11, a1 + 34 - 60 * t); float d = sqrtf((pl.x - ha.x) * (pl.x - ha.x) + (pl.y - ha.y) * (pl.y - ha.y)); P2 k = mqLerp2(ha, pl, 10 / d);
    mqGround(48, 200, 88); mqTube((P2){130, 3}, (P2){177, 3}, 3, MQ_STEEL); mqTube((P2){148, 85}, (P2){148, 3}, 4, MQ_STEEL); mqCable((P2){177, 5}, c);
    uOutline(56, 85, 66, 4, 2, 1.2f, INK, MQ_PAD);
    mqCable(pl, k); mqPulley(pl);
    mqLeg(hip, kn, an, 172); mqTorso(hip, mid, sh); mqHead(sh, hd, a1 + 72 - 10 * t);
    mqTube(k, mqLerp2(k, ha, 1.4f), 2.5f, CORAL); uDisc(k.x, k.y, 3, INK);
    mqArm(sh, mqJoint(sh, ha, 14, 13.5f, 1), ha);
}
static void dStraightDown(const ArtLoad *l, float t) { // en arco hasta los muslos, los brazos casi rectos
    P2 pl = {122, 8}, hip = {70, 48}, sh = mqPolar(hip, 23, -66), c = mqStack(160, 6, l, t); float a = -24 + 108 * t;
    P2 ha = mqPolar(sh, 29, a);
    mqGround(38, 200, 88); mqTube((P2){120, 3}, (P2){177, 3}, 3, MQ_STEEL); mqTube((P2){146, 85}, (P2){146, 3}, 4, MQ_STEEL); mqCable((P2){177, 5}, c);
    mqLeg(hip, (P2){78, 65}, (P2){72, 82}, 0); mqTorso(hip, mqLerp2(hip, sh, 0.5f), sh); mqHead(sh, mqPolar(sh, 17, -58), 8);
    mqCable(pl, ha); mqPulley(pl);
    mqArm(sh, mqPolar(sh, 15, a + 9), ha);
    uDisc(ha.x, ha.y, 3.8f, INK); uDisc(ha.x, ha.y, 2.4f, CORAL); // la barra, vista por la punta
}
static void dLateralMach(const ArtLoad *l, float t) { // de frente, sentado; las almohadillas empujan por fuera del brazo
    const float cx = 128, gy = 118, sy = 56, hy = 82;
    stackGy = gy; P2 c = mqStack(cx + 62, 24, l, t); stackGy = 88;
    mqGround(cx - 56, cx + 104, gy); mqCable((P2){cx + 79, 19}, c);
    mqTube((P2){cx, gy - 3}, (P2){cx, 17}, 5, MQ_STEEL); mqTube((P2){cx, 17}, (P2){cx + 79, 17}, 3, MQ_STEEL); mqTube((P2){cx - 20, gy - 3}, (P2){cx + 62, gy - 3}, 3, MQ_STEEL);
    uOutline(cx - 14, sy - 12, 28, 42, 6, 1.5f, INK, MQ_PAD); uOutline(cx - 16, hy + 2, 32, 8, 3.5f, 1.5f, INK, MQ_PAD);
    float d = 82 - 80 * t;
    SIDES { // la palanca, con el eje detras del hombro
        float q = s > 0 ? d : 180 - d, o = s > 0 ? q - 90 : q + 90; P2 pv = {cx + s * 12, sy - 7}, k = mqPolar(mqPolar((P2){cx + s * 9, sy}, 12, q), 15, o);
        mqTube((P2){cx, sy - 7}, pv, 3, MQ_STEEL); mqTube(pv, k, 3.5f, CORAL); mqTube(k, mqPolar(k, 7, o + 180), 3.5f, CORAL);
    }
    frontBody(cx, sy, hy, gy, true); mqHead((P2){cx, sy}, (P2){cx, sy - 19}, FACE_FRONT);
    SIDES {
        float q = s > 0 ? d : 180 - d, o = s > 0 ? q - 90 : q + 90; P2 p = {cx + s * 9, sy}, el = mqPolar(p, 16.5f, q), ha = add(el, -s * (4 - 2 * t), 6 + 2 * t); // el antebrazo viene hacia delante
        mqTube(mqPolar(mqPolar(p, 7, q), 8.5f, o), mqPolar(mqPolar(p, 18, q), 8.5f, o), 5, MQ_PAD);
        mqArm(p, el, ha);
    }
}
static void dCableLat(bool other, const ArtLoad *l, float t) { // polea baja: el cable cruza por delante y sube el brazo de fuera
    const float cx = 137, gy = 111, sy = 40; const int s = other ? -1 : 1;
    P2 pl = {cx - s * 46, gy - 9}, p = {cx + s * 9, sy}; float d = 88 - 88 * t, x = cx - s * 74;
    stackGy = gy; P2 c = mqStack(x - 17, 10, l, t); stackGy = 88;
    mqGround(cx - 100, cx + 100, gy); mqCable((P2){x, 7}, c); mqTube((P2){x - 9, 6}, (P2){x + 9, 6}, 3, MQ_STEEL); mqTube((P2){x + s * 17, gy - 4}, (P2){pl.x, gy - 4}, 3, MQ_STEEL);
    frontBody(cx, sy, 64, gy, false); mqHead((P2){cx, sy}, (P2){cx, sy - 19}, FACE_FRONT);
    mqArm((P2){cx - s * 9, sy}, (P2){cx - s * 21, sy + 11}, (P2){cx - s * 9, sy + 21}); // la otra mano, en la cintura
    P2 el = mqPolar(p, 16.5f, s > 0 ? d - 4 : 184 - d), ha = mqPolar(el, 15.5f, s > 0 ? d + 6 + 22 * (1 - t) : 174 - d - 22 * (1 - t));
    mqArm(p, el, ha); stirrup(pl, ha, 4.5f, 9.5f); mqPulley(pl); fist(ha);
}
static void dShrug(bool bar, const ArtLoad *l, float t) { // solo suben los hombros; los brazos, rectos
    const float cx = 137, gy = 111, sy = 41 - 6.5f * t; float hx = bar ? 14 : 17, y = sy + 30.5f;
    mqGround(cx - 46, cx + 46, gy); frontBody(cx, sy, 64, gy, false); mqHead((P2){cx, sy}, (P2){cx, 21.5f}, FACE_FRONT);
    SIDES { mqArm((P2){cx + s * 9, sy}, (P2){cx + s * (bar ? 12.5f : 15), sy + 15}, (P2){cx + s * hx, y}); if (!bar) bellEnd((P2){cx + s * hx, y}, l); }
    if (bar) { mqTube((P2){cx - 46, y}, (P2){cx + 46, y}, 2.8f, MQ_STEEL); barFront(cx, y, 46, 7 + 6 * sqrtf(fminf(1, kilos(l) / 10000.0f)), l); SIDES fist((P2){cx + s * hx, y}); }
}
static void dUpright(const ArtLoad *l, float t) { // remo al menton: la barra pegada al cuerpo y los codos, por encima de las manos
    const float cx = 137, gy = 111, sy = 40; float y = sy + 30 - 25 * t, hx = 9;
    mqGround(cx - 46, cx + 46, gy); frontBody(cx, sy, 64, gy, false); mqHead((P2){cx, sy}, (P2){cx, sy - 19}, FACE_FRONT);
    SIDES { P2 p = {cx + s * 9, sy}, ha = {cx + s * hx, y}, e0 = {cx + s * 13, sy + 15}, e1 = {cx + s * 24, sy - 3}, el = mqLerp2(e0, e1, t); el.x += s * 5 * sinf(3.1416f * t); mqArm(p, el, ha); }
    mqTube((P2){cx - 44, y}, (P2){cx + 44, y}, 2.8f, MQ_STEEL); barFront(cx, y, 44, 7 + 5 * sqrtf(fminf(1, kilos(l) / 6000.0f)), l); SIDES fist((P2){cx + s * hx, y});
}
static void dFrontRaise(const ArtLoad *l, float t) { // de lado, hasta la altura del hombro
    const float gy = 108;
    P2 hip = {116, gy - 46.5f}, sh = {117, gy - 72.5f}; float a = 80 - 84 * t; P2 el = mqPolar(sh, 16, a + 5), ha = mqPolar(el, 15.5f, a - 5);
    mqGround(74, 178, gy);
    mqLegTo(hip, (P2){116, gy - 6}, -1, 0); mqTorso(hip, mqLerp2(hip, sh, 0.5f), sh); mqHead(sh, add(sh, 1, -18), 4);
    mqArm(sh, el, ha); bellEnd(ha, l);
}
static void dSidePlank(float t, float e) { // de frente y de lado: un antebrazo en el suelo
    float k = smooth(e), w = 0.8f * t * k;
    P2 sh = {134, 60 - w}, an = {60, 79}, hip = {107, 78 - 10.5f * k - 1.4f * w}; float a = atan2f(sh.y - hip.y, sh.x - hip.x) * 57.29578f;
    P2 hi = mqPolar(sh, 6.5f, a - 90), lo = mqPolar(sh, 6.5f, a + 90), kn = mqLerp2(hip, an, 0.52f);
    mqGround(36, 184, 88); uOutline(46, 85, 118, 4, 2, 1.2f, INK, MQ_PAD);
    mqLeg(add(hip, 0, 2), add(kn, 0, 1.5f), add(an, 0, 0), 128); mqLeg(add(hip, 0, -2.5f), add(kn, 0, -3.5f), add(an, 1, -5), 120);
    mqArm(lo, (P2){136, 80.5f}, (P2){148, 82}); // el antebrazo viene hacia delante
    mqCap(mqPolar(sh, 4, a - 90), mqPolar(sh, 4, a + 90), 15, INK); mqTorso(hip, mqLerp2(hip, sh, 0.5f), sh); mqCap(mqPolar(sh, 4, a - 90), mqPolar(sh, 4, a + 90), 12, COACH.shirt);
    mqHead(sh, mqPolar(sh, 18, a), FACE_FRONT + a + 90);
    mqArm(hi, mqPolar(hi, 15, a - 128), add(hip, 5, -7)); // la otra mano, en la cadera
}
static void dTwist(int side, float t) { // giro ruso, de frente: giran los hombros, no solo las manos
    const float cx = 110; float o = side * t;
    mqGround(54, 166, 88); uOutline(72, 85, 76, 4, 2, 1.2f, INK, MQ_PAD);
    P2 hip = {cx, 72}, sh = {cx + 2 * o, 43};
    bust(hip, (P2){cx + o, 57}, add(sh, 0, 2), add(sh, -7 + 1.5f * fabsf(o), 1 + 1.5f * o), add(sh, 7 - 1.5f * fabsf(o), 1 - 1.5f * o));
    mqHead(sh, add(sh, 1.5f * o, -19), FACE_FRONT);
    SIDES mqLeg((P2){cx + s * 6, 72}, (P2){cx + s * 9, 60}, (P2){cx + s * 7, 79}, 90 - s * 22);
    P2 ha = {cx + 29 * o, 55 + 13 * fabsf(o) - 3 * sinf(3.1416f * t)};
    for (int k = -1; k <= 1; k += 2) { int s = side > 0 ? k : -k; P2 p = {sh.x + s * (9 - 1.5f * fabsf(o)), sh.y + 1 - s * 1.5f * o}, h = add(ha, s * 2.5f, 0); mqArm(p, mqJoint(p, h, 15, 14.5f, -s), h); } // las manos juntas, por encima de las rodillas
}
static void dKickback(bool other, const ArtLoad *l, float t) { // el brazo pegado al costado: solo se estira el codo
    const float gy = 98;
    P2 hip = {94, 51}, sh = {119, 44}, el = {103.5f, 43}, sup = {127, 72}, an = {92, gy - 6}; float a = 86 + 92 * t; P2 ha = mqPolar(el, FARM + 1, a);
    mqGround(52, 176, gy);
    mqTube((P2){80, gy - 2}, (P2){80, 80}, 4, MQ_STEEL); mqTube((P2){136, gy - 2}, (P2){136, 80}, 4, MQ_STEEL); mqTube((P2){74, gy - 3}, (P2){142, gy - 3}, 3, MQ_STEEL);
    uOutline(66, 75, 80, 8, 3.5f, 1.5f, INK, MQ_PAD);
    if (other) { mqLegTo(hip, an, -1, 0); mqLeg(hip, (P2){97, 71}, (P2){78, 71}, 175); } else mqLeg(hip, (P2){97, 71}, (P2){78, 71}, 175);
    mqArm(sh, mqJoint(sh, sup, 15, 15, -1), sup);
    if (!other) mqLegTo(hip, an, -1, 0);
    mqTorso(hip, mqLerp2(hip, sh, 0.5f), sh); mqHead(sh, mqPolar(sh, 18, -18), 34);
    bellSide(ha, l, a + 90); mqArm(sh, el, ha);
}
static void dPullover(const ArtLoad *l, float t) { // t: 1 sobre el pecho, 0 por detras de la cabeza
    P2 hip = {110, 56}, sh = {84, 56}, hd = {66, 56}; float a = -170 + 84 * t; P2 el = mqPolar(sh, 15.5f, a + 9), ha = mqPolar(el, 15, a - 11), c = mqPolar(ha, 7, a);
    mqGround(28, 190, 88);
    mqTube((P2){120, 86}, (P2){116, 72}, 4, MQ_STEEL); mqTube((P2){74, 86}, (P2){78, 68}, 4, MQ_STEEL); mqTube((P2){66, 85}, (P2){126, 85}, 3, MQ_STEEL);
    mqTube((P2){110, 68}, (P2){60, 68}, 5, MQ_PAD);
    mqLeg(hip, add(hip, 20, 2), (P2){128, 82}, 0); mqTorso(hip, mqLerp2(hip, sh, 0.5f), sh); mqHead(sh, hd, 270);
    bellSide(c, l, a); mqArm(sh, el, ha); // las dos manos, en un extremo de la mancuerna
}
static void dStepUp(bool other, const ArtLoad *l, float t) { // un pie ya en el cajon: sube el cuerpo y despues llega el otro
    const float gy = 124, top = gy - 21;
    float u = smooth(t / 0.85f), v = smooth((t - 0.35f) / 0.65f);
    P2 f = {150, top - 6}, hip = {126 + 23 * u, gy - 46 - 20.5f * u}, sh = mqPolar(hip, 26, -76 - 11 * u), r = {118 + 26 * smooth(v * 1.5f - 0.5f), gy - 6 - 21 * smooth(v * 1.8f) - 5 * sinf(3.1416f * v)};
    mqGround(78, 196, gy);
    uOutline(134, top, 40, gy - top, 2, 1.5f, INK, TRACK); uLine(136, top + 7, 172, top + 7, 1.5f, SUN_E);
    if (other) mqLegTo(hip, f, -1, 0); else mqLegTo(hip, r, -1, 24 * sinf(3.1416f * v) + 14 * (u - v > 0 ? u - v : 0));
    mqTorso(hip, mqLerp2(hip, sh, 0.5f), sh); mqHead(sh, mqPolar(sh, 18, -82 - 3 * u), 3);
    if (other) mqLegTo(hip, r, -1, 24 * sinf(3.1416f * v) + 14 * (u - v > 0 ? u - v : 0)); else mqLegTo(hip, f, -1, 0);
    P2 ha = add(sh, 0, 30); mqArm(sh, add(sh, -1, 15), ha); bellSide(add(ha, 0, 1), l, 0); fist(ha);
}
static void dBackExt(float t) { // t: 1 en linea recta. La cadera, en el cojin; los tobillos, sujetos
    const float gy = 104;
    P2 an = {76, 90}, hip = mqPolar(an, 40, -40), kn = mqPolar(an, SHIN, -40); float a = 62 - 102 * t;
    P2 mid = mqPolar(hip, 13, a - 8 * (1 - t)), sh = mqPolar(mid, 13, a + 6 * (1 - t)), hd = mqPolar(sh, 18, a - 6 + 8 * (1 - t));
    mqGround(48, 178, gy);
    mqTube((P2){62, gy - 3}, (P2){136, gy - 3}, 3, MQ_STEEL); mqTube((P2){70, gy - 4}, (P2){116, 78}, 4, MQ_STEEL); mqTube((P2){126, gy - 3}, (P2){112, 78}, 4, MQ_STEEL);
    mqTube((P2){66, 90}, (P2){78, 103}, 3, MQ_STEELD);
    mqTorso(hip, mid, sh); mqLeg(hip, kn, an, 48); mqHead(sh, hd, a + 88);
    mqTube(mqPolar(mqPolar(hip, 15, 50), 5, -40), mqPolar(mqPolar(hip, 15, 50), -10, -40), 6, MQ_PAD);
    mqRoller(mqPolar(mqPolar(an, 4, -40), 10, -130), 4.5f);
    P2 q = mqPolar(sh, 13, a + 128); mqArm(sh, q, mqPolar(sh, 9, a + 62)); // los brazos, cruzados en el pecho
}
static void dLegRaise(float t) { // tumbado: las piernas rectas suben hasta la vertical y no llegan a tocar el suelo
    P2 hip = {104, 77}, sh = {78, 77}; float a = -4 - 84 * t; P2 kn = mqPolar(hip, THIGH, a), an = mqPolar(kn, SHIN, a - 2);
    mqGround(36, 172, 88); uOutline(46, 84.5f, 78, 4, 2, 1.2f, INK, MQ_PAD);
    mqLeg(hip, kn, an, a - 62); mqTorso(hip, mqLerp2(hip, sh, 0.5f), sh); mqHead(sh, (P2){60, 76}, 270);
    mqArm(sh, (P2){92, 82}, (P2){106, 83});
}
static void dWheel(float t) { // de rodillas: la rueda se aleja y el cuerpo baja recto
    P2 kn = {74, 81}, an = {54, 82}, hip = mqPolar(kn, THIGH, -82 + 50 * t), sh = mqPolar(hip, 26, -24 + 22 * t);
    float dy = 79.5f - sh.y; P2 w = {sh.x + sqrtf(fmaxf(1, 31.5f * 31.5f - dy * dy)), 79.5f}; float r = (w.x - 100) / 8 * 57.29578f;
    mqGround(36, 186, 88); uOutline(44, 85, 46, 4, 2, 1.2f, INK, MQ_PAD);
    mqLeg(hip, kn, an, 172); mqTorso(hip, add(mqLerp2(hip, sh, 0.5f), 0, -2), sh); mqHead(sh, mqPolar(sh, 18, -4 - 4 * t), 62 - 8 * t);
    uDisc(w.x, w.y, 8.5f, INK); uDisc(w.x, w.y, 6.8f, SKY); for (int i = 0; i < 3; i++) { P2 a = mqPolar(w, 6, r + i * 60), b = mqPolar(w, -6, r + i * 60); uLine(a.x, a.y, b.x, b.y, 1.5f, INK); }
    mqArm(sh, mqLerp2(sh, w, 0.51f), w);
}
// Burpee: agacharse, pies atras, pecho al suelo, volver y saltar. u: 0 a 1, la repeticion entera.
static void dBurpee(float u) {
    const float gy = 118;
    static const float K[][13] = { // momento; tobillo, cadera, hombro y mano (x, y); cabeza: angulo y mirada; pie; lado del codo
        {0, 116, 112, 116, 71.5f, 117, 45.5f, 119, 76, -87, 4, 0, 1}, {0.05f, 116, 112, 116, 71.5f, 117, 45.5f, 119, 76, -87, 4, 0, 1},
        {0.17f, 116, 112, 104, 81, 126, 82.5f, 134, 113, -14, 40, 0, 1}, {0.27f, 69, 107, 108, 92, 133, 82.5f, 134, 113, -10, 62, 62, 1},
        {0.38f, 69, 107, 107, 105, 133, 102, 134, 113, -14, 62, 62, 1}, {0.44f, 69, 107, 107, 105, 133, 102, 134, 113, -14, 62, 62, 1}, {0.54f, 69, 107, 108, 92, 133, 82.5f, 134, 113, -10, 62, 62, 1},
        {0.64f, 116, 112, 104, 81, 126, 82.5f, 134, 113, -14, 40, 0, 1}, {0.76f, 116, 112, 115, 72, 116, 46, 125, 18, -87, -6, 0, 1}, {0.83f, 116, 100, 116, 59.5f, 116, 33.5f, 118, 3, -87, -10, 58, 1},
        {0.90f, 116, 112, 115, 72, 116, 46, 126, 19, -87, -4, 0, 1}, {1, 116, 112, 116, 71.5f, 117, 45.5f, 119, 76, -87, 4, 0, 1}};
    int i = 0; while (i < 10 && u > K[i + 1][0]) i++;
    float w = smooth((u - K[i][0]) / (K[i + 1][0] - K[i][0])), v[13]; for (int j = 0; j < 13; j++) v[j] = K[i][j] + (K[i + 1][j] - K[i][j]) * w;
    if (i == 2 || i == 6) v[2] -= 7 * sinf(3.1416f * w); // los pies van por el aire
    P2 an = {v[1], v[2]}, hip = {v[3], v[4]}, sh = {v[5], v[6]}, ha = {v[7], v[8]};
    if (i == 10) ha = mqPolar(sh, 31, -72 + 158 * w); // los brazos bajan por delante
    if (i == 7) { P2 q = mqPolar(sh, 30, 74 - 146 * w); ha = mqLerp2(ha, q, smooth(w * 3)); }
    mqGround(50, 170, gy);
    mqLegTo(hip, an, -1, v[11]); mqTorso(hip, mqLerp2(hip, sh, 0.5f), sh); mqHead(sh, mqPolar(sh, 18, v[9]), v[10]);
    mqArm(sh, mqJoint(sh, ha, 16, 15.5f, v[12]), ha);
}

// ---------- Movilidad y caminar: los botones de «Durante el dia» ----------
static void chair(float x, float gy) { // de lado: el respaldo queda detras y nadie se apoya en el
    mqTube((P2){x - 17, gy - 2}, (P2){x - 19, 28}, 3.5f, MQ_STEEL); mqTube((P2){x + 13, gy - 2}, (P2){x + 13, 74}, 3.5f, MQ_STEEL);
    mqTube((P2){x - 19.5f, 32}, (P2){x - 18.5f, 46}, 6, MQ_PAD); mqSeatAt(x - 19, 69, 36);
}
static void stepAt(float p, float gy, P2 *an, float *toe) { // un pie en la zancada: p de 0 a 1. Apoya el talon, el cuerpo pasa por encima, empuja con la punta y vuelve por el aire
    const float A = 13, V = 46, st = 0.6f, lift = 0.36f;
    float q = p < st ? p : st, a = 38 * smooth((q - lift) / (st - lift));
    P2 tip = {A + 7.5f - V * q, gy - 4};
    P2 s = add(tip, -7.5f * cosf(a * 0.0174533f), -2 - 7.5f * sinf(a * 0.0174533f));
    if (p < st) { *an = s; *toe = a - 20 * (1 - smooth(p / 0.09f)); return; }
    float w = (p - st) / (1 - st), k = smooth(w);
    *an = (P2){s.x + (A - s.x) * k, s.y + (gy - 6 - s.y) * k - 5.5f * sinf(3.1416f * w)}; *toe = 38 + (-20 - 38) * smooth(w * 1.25f);
}
static void walkArm(P2 sh, float a) { P2 el = mqPolar(sh, UARM, 90 - a); mqArm(sh, el, mqPolar(el, FARM, 90 - a - 48 - a * 0.5f)); } // a: hacia delante
static void dWalk(float u) { // u: tres zancadas completas
    const float gy = 103, cx = 127;
    float p = u * 3 - floorf(u * 3), o = p + 0.5f - floorf(p + 0.5f), hy = gy - 6 - 38 - 0.7f * (1 - cosf(12.5664f * (p - 0.05f)));
    P2 hip = {cx, hy}, sh = mqPolar(hip, 26, -86), an[2]; float toe[2];
    stepAt(p, gy, &an[0], &toe[0]); stepAt(o, gy, &an[1], &toe[1]);
    mqGround(68, 192, gy);
    for (int k = 0; k < 7; k++) { float x = 72 + k * 23 - 46 * p; if (x > 70 && x < 184) uLine(x, gy + 3, x + 6, gy + 3, 1.5f, mix(INK, SOFT, 0.5f)); } // el suelo pasa por debajo
    float s = cosf(6.2832f * (p - 0.03f)); // el brazo va con la pierna contraria
    walkArm(sh, 30 * s);
    mqLegTo(hip, (P2){cx + an[1].x, an[1].y}, -1, toe[1]);
    mqTorso(hip, mqLerp2(hip, sh, 0.5f), sh); mqHead(sh, mqPolar(sh, 18, -84), 3);
    mqLegTo(hip, (P2){cx + an[0].x, an[0].y}, -1, toe[0]);
    walkArm(sh, -30 * s);
}
static void headTurn(P2 sh, P2 c, float yaw) { // de frente a perfil: la cara resbala por la cabeza. yaw en grados, positivo hacia la derecha
#define AT(d, r) ((r) * sinf((yaw + (d)) * 0.0174533f))
#define SEEN(d) (cosf((yaw + (d)) * 0.0174533f))
    float w = fabsf(sinf(yaw * 0.0174533f));
    uLine(sh.x, sh.y - 6, c.x, c.y, 9, INK); uLine(sh.x, sh.y - 6, c.x, c.y, 6, COACH.skinD);
    float no = AT(0, 10); // la nariz asoma al ponerse de lado
    if (w > 0.45f) uDisc(c.x + no, c.y + 1, 3.4f, INK);
    uDisc(c.x, c.y, 10.5f, INK); uDisc(c.x, c.y, 9, COACH.skin);
    if (w > 0.45f) uDisc(c.x + no, c.y + 1, 2, COACH.skin);
    float m = AT(0, 5.6f), h = 4.5f - 0.6f * w;
    uBox(c.x + m - h, c.y + 3, h * 2, 7, 3, INK); uBox(c.x + AT(0, 7) - 2.5f + 0.9f * w, c.y + 4.5f, 5 - 1.8f * w, 2, 1, COACH.skin);
    SIDES {
        if (SEEN(s * 25) > 0.12f) uBox(c.x + AT(s * 25, 9) - 1.2f, c.y - 1.5f, 2.4f, 3, 1.2f, INK);
        if (SEEN(s * 25) > 0.12f) { float a = AT(s * 10, 9), b = AT(s * 46, 9); if (SEEN(s * 46) < 0) b = yaw * s > 0 ? s * 9 : b; uLine(c.x + a, c.y - 2.5f, c.x + b, c.y - 4.5f, 2, INK); }
        if (SEEN(s * 90) > 0.3f) uDisc(c.x + AT(s * 90, 9.5f), c.y + 1, 2.3f, COACH.skinD); // la oreja del lado que se ve
    }
#undef AT
#undef SEEN
}
static void dNeck(int side, float t) { // sentado y de frente: solo gira la cabeza
    const float cx = 110, gy = 88;
    mqGround(cx - 44, cx + 44, gy);
    SIDES { mqTube((P2){cx + s * 15, gy - 2}, (P2){cx + s * 15, 66}, 3.5f, MQ_STEEL); }
    uOutline(cx - 15, 29, 30, 34, 6, 1.5f, INK, MQ_PAD); mqSeatAt(cx - 18, 62, 36);
    frontBody(cx, 36, 60, gy, true);
    SIDES { P2 a = {cx + s * 9, 36}, ha = {cx + s * 14, 62}; mqArm(a, mqJoint(a, ha, UARM, FARM, -s), ha); } // las manos, en los muslos
    headTurn((P2){cx, 36}, (P2){cx, 17}, side * 78 * t);
}
static void dRoll(float u) { // sentado y de lado: el hombro sube, va hacia atras y cae
    const float gy = 88, x = 104;
    float up = 5.5f * smooth(u / 0.24f) * (1 - smooth((u - 0.46f) / 0.3f)), bk = 5.5f * smooth((u - 0.2f) / 0.26f) * (1 - smooth((u - 0.6f) / 0.28f));
    P2 hip = {x, 61}, sh = {x + 1, 36 - up * 0.3f}, jo = {x + 1 - bk, 37 - up}, kn = {x + 20.5f, 62}, ha = {x + 8.5f, 56.5f};
    mqGround(50, 170, gy); chair(x, gy);
    mqLeg(hip, kn, (P2){kn.x + 1, gy - 6}, 0);
    mqTorso(hip, (P2){x + 0.5f, 48}, sh); mqHead((P2){x + 1, 36}, (P2){x + 3, 18}, 4);
    mqArm(jo, mqJoint(jo, ha, UARM, FARM, 1), ha);
}
static void dCatCow(float t) { // t: 0 la espalda baja y la cabeza sube, 1 arqueada hacia arriba y la cabeza cuelga
    const float gy = 88;
    enum { N = 6 };
    float b = 5 - 16 * t, in = 1.5f * t; // altura del centro de la espalda
    P2 kn = {83, 81}, ha = {124, 83}, hip = {83 + in, 61 + t}, sh = {122 - in, 55 + 1.5f * t}, p[N + 1];
    for (int k = 0; k <= N; k++) { float w = k / (float)N; p[k] = add(mqLerp2(hip, sh, w), 0, b * sinf(3.1416f * w)); }
    mqGround(42, 178, gy); uOutline(52, 84.5f, 92, 4, 2, 1.2f, INK, MQ_PAD);
    mqLeg(hip, kn, (P2){63, 80}, 172);
    float a = -28 + 78 * t; P2 hd = mqPolar(sh, 18, a);
    for (int j = 0; j < 2; j++) for (int k = 0; k < N; k++) mqCap(p[k], p[k + 1], j ? 14 : 17, j ? COACH.shirt : INK);
    mqHead(sh, hd, -8 + 88 * t);
    mqArm(sh, mqJoint(sh, ha, UARM, FARM, 1), ha);
}
static void dSeatLeg(bool ankle, bool odd, float t, float e) { // en la silla: sube una rodilla y luego la otra; o una pierna estirada y el pie arriba y abajo
    const float gy = 88, x = 92;
    P2 hip = {x, 61}, sh = {x + 1, 36}, k0 = {x + 20.5f, 62}, a0 = {x + 21.5f, gy - 6}, kn, an; float toe = 0;
    if (ankle) { float w = smooth(e); kn = mqPolar(hip, THIGH, 3 + 3 * w); an = mqPolar(kn, SHIN, 87 - 78 * w); toe = -96 * w + 74 * t * w; if (an.y > gy - 6) an.y = gy - 6; }
    else { kn = mqPolar(hip, THIGH, 3 - 42 * t); an = mqPolar(kn, SHIN, 87 + 3 * t); toe = 6 * t; }
    mqGround(44, 172, gy); chair(x, gy);
    P2 grip = {x + 1, 64.8f};
    if (odd && !ankle) mqLeg(hip, kn, an, toe); else mqLeg(hip, k0, a0, 0); // primero la pierna de alla
    if (odd && !ankle) mqLeg(hip, k0, a0, 0); else mqLeg(hip, kn, an, toe);
    mqTorso(hip, (P2){x + 0.5f, 48}, sh); mqHead(sh, (P2){x + 3, 18}, 4);
    mqArm(sh, mqJoint(sh, grip, UARM, FARM, 1), grip); // la mano, en el borde del asiento
}

// ---------- Dibujos generales: el aparato y el musculo ----------
enum { G_BAR, G_BELL, G_KETTLE, G_PLATE, G_STACK, G_DISCS, G_CABLE, G_FLOOR, G_RACK, G_SMITH, G_BOX, G_ROPE, G_WHEEL, G_DIPS, G_RINGS };
// El aparato solo, en un cuadro de 88x88 con el suelo en y = 80.
static void gear(int g) {
    static const ArtLoad l = {.n = 10, .sel = 5, .up = 6000};
    switch (g) {
    case G_BAR: mqTube((P2){4, 52}, (P2){84, 52}, 4, MQ_STEEL);
        SIDES { uBox(44 + s * 25 - 5, 26, 10, 52, 3.5f, INK); uBox(44 + s * 25 - 3.3f, 27.7f, 6.6f, 48.6f, 2, plateCol(&l)); uBox(44 + s * 33 - 4, 36, 8, 32, 3, INK); uBox(44 + s * 33 - 2.4f, 37.6f, 4.8f, 28.8f, 1.8f, CORAL); }
        break;
    case G_BELL: mqTube((P2){8, 58}, (P2){80, 58}, 6, MQ_STEEL);
        SIDES { uBox(44 + s * 23 - 7, 37, 14, 42, 4, INK); uBox(44 + s * 23 - 5.2f, 38.8f, 10.4f, 38.4f, 2.4f, SKY); }
        break;
    case G_KETTLE: mqTube((P2){33, 48}, (P2){34, 27}, 5, MQ_STEELD); mqTube((P2){34, 27}, (P2){54, 27}, 5, MQ_STEELD); mqTube((P2){54, 27}, (P2){55, 48}, 5, MQ_STEELD);
        uDisc(44, 58, 21, INK); uDisc(44, 58, 19, SKY); uBox(33, 74, 22, 6, 2, INK); uDisc(37, 51, 4, mix(SKY, WHITE, 0.5f)); break;
    case G_PLATE: uDisc(44, 48, 31, INK); uDisc(44, 48, 29, plateCol(&l)); uDisc(44, 48, 18, mix(plateCol(&l), INK, 0.28f)); uDisc(44, 48, 8, INK); uDisc(44, 48, 5.5f, BOARD); break;
    case G_STACK: case G_CABLE: {
        uOutline(g == G_STACK ? 24 : 6, 8, 40, 72, 4, 1.8f, INK, TRACK); float x = g == G_STACK ? 24 : 6;
        for (int k = 0; k < 8; k++) uBox(x + 6, 27 + k * 6.2f, 28, 4.6f, 1, k < 4 ? SUN_E : SOFT);
        uLine(x + 20, 11, x + 20, 27, 2, INK); uDisc(x + 39, 48, 4.5f, INK); uDisc(x + 39, 48, 2.7f, HOT);
        if (g == G_CABLE) { mqTube((P2){26, 6}, (P2){66, 6}, 4, MQ_STEEL); mqCable((P2){66, 12}, (P2){72, 46}); mqPulley((P2){66, 11}); mqTube((P2){64, 48}, (P2){81, 48}, 3.5f, CORAL); }
        break; }
    case G_DISCS: mqTube((P2){12, 79}, (P2){76, 79}, 4, MQ_STEEL); mqTube((P2){20, 77}, (P2){20, 16}, 4, MQ_STEEL); mqTube((P2){20, 18}, (P2){56, 40}, 5, CORAL); mqTube((P2){56, 40}, (P2){78, 34}, 4, CORAL);
        uDisc(56, 44, 23, INK); uDisc(56, 44, 21, plateCol(&l)); uDisc(56, 44, 13, mix(plateCol(&l), INK, 0.28f)); uDisc(56, 44, 5, INK); uDisc(56, 44, 3, MQ_STEEL); break;
    case G_FLOOR: uBox(4, 64, 72, 13, 5, INK); uBox(5.7f, 65.7f, 68.6f, 9.6f, 4, MQ_PAD); uDisc(74, 64, 13, INK); uDisc(74, 64, 11.2f, MQ_PAD); uDisc(74, 64, 7, INK); uDisc(74, 64, 5.4f, MQ_PAD); uDisc(74, 64, 1.8f, INK); break;
    case G_BOX: uOutline(12, 26, 64, 54, 3, 2, INK, TRACK); uOutline(17, 31, 54, 44, 2, 1.5f, mix(INK, TRACK, 0.5f), mix(SUN_E, TRACK, 0.6f)); uBox(34, 40, 20, 7, 3.5f, INK); break; // el cajon, con su asa
    case G_ROPE: { // la comba, colgando de los dos mangos
        enum { N = 18 };
        P2 r[N + 1];
        for (int k = 0; k <= N; k++) { float a = -0.62f + k * (3.1416f + 1.24f) / N; r[k] = (P2){44 + 27 * cosf(a), 53 + (sinf(a) < 0 ? 33 : 24) * sinf(a)}; } // media vuelta larga, que se cierra hacia los mangos
        for (int j = 0; j < 2; j++) for (int k = 0; k < N; k++) { P2 q = mqLerp2(r[k], r[k + 1], 1.12f); uLine(r[k].x, r[k].y, q.x, q.y, j ? 2 : 4.5f, j ? SUN_E : INK); }
        SIDES mqTube((P2){44 + s * 22, 33}, (P2){44 + s * 18, 13}, 6, CORAL);
        break; }
    case G_DIPS: // unas paralelas: la barra de atras y la de delante
        for (int j = 0; j < 2; j++) { float x = j ? 6 : 20, y = j ? 40 : 24; mqTube((P2){x + 8, y}, (P2){x + 8, y + 40}, 4, MQ_STEEL); mqTube((P2){x + 54, y}, (P2){x + 54, y + 40}, 4, MQ_STEEL); mqTube((P2){x, y}, (P2){x + 62, y}, 5, j ? CORAL : MQ_STEELD); }
        break;
    case G_RINGS: mqTube((P2){8, 10}, (P2){80, 10}, 4, MQ_STEEL);
        SIDES { float x = 44 + s * 20; uLine(x, 12, x, 46, 3, INK); uDisc(x, 58, 16, INK); uDisc(x, 58, 14, STEEL); uDisc(x, 58, 9, INK); uDisc(x, 58, 7.4f, CARD); }
        break;
    case G_WHEEL: mqTube((P2){8, 53}, (P2){80, 53}, 5, MQ_STEEL); uDisc(44, 53, 26, INK); uDisc(44, 53, 24, MQ_STEELD); uDisc(44, 53, 17, INK); uDisc(44, 53, 15.3f, BOARD); uDisc(44, 53, 6, INK); uDisc(44, 53, 3.8f, MQ_STEEL);
        SIDES mqTube((P2){44 + s * 27, 53}, (P2){44 + s * 38, 53}, 8, MQ_PAD);
        break;
    case G_RACK: SIDES mqTube((P2){44 + s * 32, 78}, (P2){44 + s * 32, 14}, 6, MQ_STEEL); mqTube((P2){8, 20}, (P2){80, 20}, 5, MQ_STEEL); SIDES mqTube((P2){44 + s * 10, 23}, (P2){44 + s * 10, 23}, 9, COACH.skin); break;
    default: SIDES mqTube((P2){44 + s * 24, 78}, (P2){44 + s * 24, 8}, 5, MQ_STEEL); mqTube((P2){4, 40}, (P2){84, 40}, 4, MQ_STEEL);
        SIDES { uBox(44 + s * 35 - 4.5f, 20, 9, 40, 3, INK); uBox(44 + s * 35 - 2.8f, 21.7f, 5.6f, 36.6f, 1.8f, plateCol(&l)); }
    }
}
static int gearOf(const char *c) {
    switch (c[0] << 8 | c[1]) {
    case 'B' << 8 | 'A': return G_BAR; case 'M' << 8 | 'A': return G_BELL; case 'K' << 8 | 'D': return c[3] == '7' || c[3] == '8' ? G_PLATE : G_KETTLE;
    case 'M' << 8 | 'P': return G_STACK; case 'M' << 8 | 'D': return G_DISCS; case 'P' << 8 | 'O': return G_CABLE; case 'C' << 8 | 'A': return !strcmp(c, "CA11") || !strcmp(c, "CA12") ? G_DIPS : !strcmp(c, "CA13") ? G_RINGS : G_RACK; case 'S' << 8 | 'M': return G_SMITH;
    case 'C' << 8 | 'O': return !strcmp(c, "CO27") ? G_BOX : !strcmp(c, "CO28") ? G_ROPE : !strcmp(c, "CO24") ? G_WHEEL : G_FLOOR;
    default: return G_FLOOR;
    }
}
enum { MU_ALL, MU_CHEST, MU_DELT, MU_BICEP, MU_FORE, MU_ABS, MU_QUAD, MU_ADD, MU_BACK, MU_TRAP, MU_TRI, MU_LOWER, MU_GLUTE, MU_HAM, MU_CALF };
// Una figura de pie, de frente o de espaldas, con los musculos de on en rojo: un bit por MU_. Suelo en y = 80, centrada en x = 0.
static void muscleMap(P2 o, unsigned on, bool back) {
    u32 hot = HOT, sk = CARD;
#define M(a) (on >> (a) & 1)
#define Q(X, Y) ((P2){o.x + s * (X), o.y + (Y)})
    for (int pass = 0; pass < 2; pass++) { // primero el borde de todo y luego el relleno: queda una sola silueta
        float g = pass ? 0 : 3.2f; u32 c = pass ? sk : INK;
        uDisc(o.x, o.y + 10, 7 + g / 2, c); mqCap(add(o, 0, 14), add(o, 0, 22), 6 + g, c);
        mqCap(add(o, 0, 26), add(o, 0, 42), 17 + g, c);
        SIDES { mqCap(Q(5, 25), Q(12, 25), 8 + g, c); mqCap(Q(13, 26), Q(17, 38), 7 + g, c); mqCap(Q(17, 38), Q(20, 50), 5.5f + g, c);
            mqCap(Q(5, 44), Q(6.5f, 60), 9.5f + g, c); mqCap(Q(6.5f, 60), Q(7, 76), 7 + g, c); mqCap(Q(7, 78), Q(10, 78), 4 + g, c); }
    }
    if (back) {
        if (M(MU_BACK)) SIDES { mqCap(Q(4, 28), Q(3.5f, 38), 6, hot); mqCap(Q(4.5f, 27), Q(8, 29), 5, hot); }
        if (M(MU_TRAP)) { mqCap(add(o, 0, 19), add(o, 0, 31), 4.5f, hot); SIDES mqCap(add(o, 0, 21), Q(9, 23), 3.5f, hot); }
        if (M(MU_LOWER)) SIDES mqCap(Q(2.2f, 36), Q(2.2f, 43), 3.6f, hot);
        if (M(MU_GLUTE)) SIDES uDisc(o.x + s * 4.6f, o.y + 46, 4.4f, hot);
        if (M(MU_HAM)) SIDES mqCap(Q(5.8f, 51), Q(6.5f, 60), 6, hot);
        if (M(MU_TRI)) SIDES mqCap(Q(14.3f, 29), Q(16.2f, 36), 5, hot);
        uLine(o.x, o.y + 32, o.x, o.y + 42, 1, mix(INK, sk, 0.4f)); // la espalda
    } else {
        if (M(MU_CHEST)) SIDES mqCap(Q(3.2f, 28), Q(6, 27.5f), 6.5f, hot);
        if (M(MU_BICEP)) SIDES mqCap(Q(14.6f, 31), Q(16, 35.5f), 5, hot);
        if (M(MU_ABS)) for (int k = 0; k < 3; k++) SIDES mqCap(Q(2.2f, 34 + k * 4), Q(3, 34 + k * 4), 3.1f, hot);
        if (M(MU_QUAD)) SIDES mqCap(Q(6, 48), Q(6.8f, 58), 6, hot);
        if (M(MU_ADD)) SIDES mqCap(Q(2.6f, 48), Q(4, 56), 3.4f, hot);
    }
    if (M(MU_DELT)) SIDES uDisc(o.x + s * 12.8f, o.y + 25.5f, 4, hot); // se ven por los dos lados
    if (M(MU_FORE)) SIDES mqCap(Q(17.6f, 40), Q(19, 46), 4.2f, hot);
    if (M(MU_CALF)) SIDES mqCap(Q(6.8f, 65), Q(7, 70), 5, hot);
#undef M
#undef Q
}
// De muscleName a MU_: espalda, pecho, hombro, abdomen, cuadriceps, triceps, biceps, cuerpo entero, gluteo, femoral, gemelo, antebrazo, trapecio, lumbar, aductor
void artBody(float x, float y, float scale, unsigned mask, bool back) {
    static const u8 TO[] = {MU_BACK, MU_CHEST, MU_DELT, MU_ABS, MU_QUAD, MU_TRI, MU_BICEP, MU_ALL, MU_GLUTE, MU_HAM, MU_CALF, MU_FORE, MU_TRAP, MU_LOWER, MU_ADD};
    unsigned on = 0;
    for (int i = 0; i < (int)sizeof TO; i++) if (mask >> i & 1) on |= TO[i] == MU_ALL ? ~0u : 1u << TO[i];
    bodyAt(x, y, scale, NULL); muscleMap((P2){24, 1}, on, back);
}
static void dGeneral(int g, int m, float x, float y) {
    mqGround(28, 192, 88);
    muscleMap((P2){154, 6}, m == MU_ALL ? ~0u : 1u << m, m >= MU_BACK && m != MU_CALF);
    bodyAt(x + 34, y + 9, 0.97f, NULL); gear(g);
}
void artIcon(const char *code, float x, float y) {
    bodyAt(x + 2, y + 1, 0.455f, NULL); gear(gearOf(code));
}

typedef enum { A_NONE, A_WALK, A_NECK, A_ROLL, A_CATCOW, A_SEATLEG, A_PULLUP, A_INVROW, A_BENCH, A_CALF, A_ICURL, A_PREACH, A_TUCK_SIDE, A_TUCK_X, A_MACH, A_DIP, A_PUSH, A_PIKE, A_HAND, A_HANGLEG, A_KNEES, A_MUSCLE, A_LEVER, A_LSIT, A_DRAGON, A_PISTOL, A_NORDIC, A_LPULL, A_SHRIMP, A_ARCHER, A_FROG, A_PLANCHE, A_CAT, A_BACKLEV, A_FLAG, A_SQUAT, A_DEAD, A_SUMO, A_CURLF, A_CURLS, A_LATERAL, A_OVER, A_ROW, A_HINGE, A_ROW1, A_CABLEC, A_CROSS, A_PEC, A_CHEST, A_BRIDGE, A_LUNGE, A_BULGAR, A_PLANK, A_CRUNCH, A_SKULL, A_OVEXT, A_FLY, A_LYCURL, A_SHMACH, A_CALFM, A_FACEP, A_SWING, A_GENERAL,
    A_ROWM, A_RFLY, A_CABLEO, A_ARMM, A_BDIP, A_CONC, A_HACK, A_STCURL, A_THRUST, A_KICKM, A_SCALF, A_CCRUNCH, A_SDOWN, A_LATM, A_CLAT, A_SHRUG, A_UPRIGHT, A_FRAISE, A_SPLANK, A_TWIST, A_KICKB, A_PULLO, A_STEP, A_BEXT, A_LRAISE, A_WHEEL, A_BURPEE, A_INCROW, A_WRIST } Art;
typedef enum { M_REP, M_NEG, M_HANG, M_CALF, M_TUCK, M_TUCK2, M_DIP, M_HOLD, M_FLAG, M_NORDIC, M_LPULL, M_CAT, M_ALT, M_ZOT, M_LUNGE, M_SWING, M_BURPEE, M_STILL, M_WALK, M_NECK, M_ROLL, M_COW, M_MARCH, M_ANKLE } Move;
#define MV(m, v) ((m) << 4 | (v))
// Que dibujo usa cada ejercicio, con que cambio y a que ritmo.
static const struct { char code[5]; u8 art, var, move; } ARTS[] = {
    {"CA01", A_PULLUP, PU, M_REP}, {"CA02", A_PULLUP, PU_SUP, M_REP}, {"CA03", A_PULLUP, PU_WIDE, M_REP}, {"CA04", A_PULLUP, PU_BAND, M_REP},
    {"CA05", A_PULLUP, PU_PLATE, M_REP}, {"CA06", A_PULLUP, PU_NEG, M_NEG}, {"CA07", A_PULLUP, PU_SCAP, M_CALF}, {"CA10", A_PULLUP, PU_HANG, M_HANG}, {"CA40", A_PULLUP, PU_CHEST, M_REP},
    {"CA08", A_INVROW, 0, M_REP}, {"MA01", A_BENCH, 0, M_REP}, {"MA03", A_BENCH, 1, M_REP}, {"MA02", A_BENCH, 2, M_REP}, {"BA02", A_BENCH, 3, M_REP}, {"SM02", A_BENCH, 4, M_REP},
    {"CO12", A_CALF, CR_FREE, M_CALF}, {"BA24", A_CALF, CR_BAR, M_CALF}, {"MA34", A_CALF, CR_BELL, M_CALF}, {"SM05", A_CALF, CR_RAIL, M_CALF},
    {"MA19", A_ICURL, 0, M_REP}, {"BA27", A_PREACH, 0, M_REP}, {"MA23", A_PREACH, 1, M_REP},
    {"CO29", A_TUCK_SIDE, 0, M_TUCK2}, {"CO30", A_TUCK_X, 0, M_TUCK},
    {"MD07", A_MACH, MV(MQ_DECLINE, 0), M_REP}, {"MD05", A_MACH, MV(MQ_DECLINE, V_FORWARD), M_REP}, {"MD06", A_MACH, MV(MQ_INCLINE, 0), M_REP}, {"PO13", A_MACH, MV(MQ_PUSHDOWN, 0), M_REP}, {"PO14", A_MACH, MV(MQ_PUSHDOWN, V_ROPE), M_REP},
    {"MD01", A_MACH, MV(MQ_LEGPRESS, 0), M_DIP}, {"MD04", A_MACH, MV(MQ_LEGPRESS, V_CALF), M_CALF}, {"MP08", A_MACH, MV(MQ_LEGEXT, 0), M_REP}, {"MP09", A_MACH, MV(MQ_LEGCURL, 0), M_REP}, {"MP12", A_MACH, MV(MQ_ABDUCT, 0), M_REP}, {"MP13", A_MACH, MV(MQ_ABDUCT, V_INNER), M_REP},
    {"PO01", A_MACH, MV(MQ_PULLDOWN, 0), M_REP}, {"PO02", A_MACH, MV(MQ_PULLDOWN, V_CLOSE), M_REP}, {"PO03", A_MACH, MV(MQ_PULLDOWN, V_SUPINE), M_REP}, {"PO04", A_MACH, MV(MQ_PULLDOWN, V_ONE), M_REP},
    {"PO06", A_MACH, MV(MQ_ROW, 0), M_REP}, {"PO07", A_MACH, MV(MQ_ROW, V_ONE), M_REP}, {"MP03", A_MACH, MV(MQ_REARFLY, 0), M_REP}, {"MP20", A_MACH, MV(MQ_CRUNCH, 0), M_REP}, {"MP22", A_MACH, MV(MQ_GLUTE, 0), M_REP},
    {"CA11", A_DIP, DIP, M_DIP}, {"CA12", A_DIP, DIP_CHEST, M_DIP}, {"CA13", A_DIP, DIP_RINGS, M_DIP},
    {"CO01", A_PUSH, PH, M_DIP}, {"CO02", A_PUSH, PH_KNEE, M_DIP}, {"CO03", A_PUSH, PH_INCL, M_DIP}, {"CO04", A_PUSH, PH_DECL, M_DIP}, {"CO05", A_PUSH, PH_CLOSE, M_DIP}, {"CA14", A_PUSH, PH_DIAMOND, M_DIP}, {"CA16", A_PUSH, PH_ONE, M_DIP}, {"CA31", A_PUSH, PH_PLANCHE, M_DIP},
    {"CA15", A_PIKE, 0, M_DIP}, {"CA17", A_HAND, 0, M_DIP}, {"CA18", A_HAND, 1, M_HOLD}, {"CA22", A_HANGLEG, 0, M_REP}, {"CA24", A_HANGLEG, 1, M_REP}, {"CA42", A_HANGLEG, 2, M_REP}, {"CA23", A_KNEES, 0, M_REP},
    {"CA09", A_MUSCLE, 0, M_REP}, {"CA20", A_LEVER, 0, M_HOLD}, {"CA33", A_LEVER, 1, M_HOLD}, {"CA19", A_LSIT, 0, M_HOLD}, {"CA21", A_DRAGON, 0, M_FLAG}, {"CA25", A_PISTOL, 0, M_DIP}, {"CA26", A_NORDIC, 0, M_NORDIC},
    {"CA38", A_PULLUP, PU_ARCHER, M_REP}, {"CA39", A_LPULL, 0, M_LPULL}, {"CA41", A_SHRIMP, 0, M_DIP}, {"CA32", A_ARCHER, 0, M_DIP}, {"CA27", A_FROG, 0, M_HOLD}, {"CA28", A_PLANCHE, PL_TUCK, M_HOLD}, {"CA30", A_PLANCHE, PL_FULL, M_HOLD}, {"CA29", A_PLANCHE, PL_STRAD, M_HOLD},
    {"CA34", A_CAT, 0, M_CAT}, {"CA35", A_BACKLEV, 0, M_HOLD}, {"CA37", A_FLAG, 0, M_HOLD}, {"CA36", A_FLAG, 1, M_HOLD},
    {"BA01", A_BENCH, 5, M_REP}, {"BA03", A_BENCH, 6, M_REP}, {"BA04", A_BENCH, 7, M_REP}, {"BA05", A_BENCH, 8, M_REP}, {"SM01", A_BENCH, 9, M_REP},
    {"BA18", A_SQUAT, SQ_BACK, M_DIP}, {"BA19", A_SQUAT, SQ_FRONT, M_DIP}, {"BA20", A_SQUAT, SQ_BOX, M_DIP}, {"BA21", A_SQUAT, SQ_ZERCH, M_DIP}, {"MA28", A_SQUAT, SQ_BELLS, M_DIP}, {"MA29", A_SQUAT, SQ_GOBLET, M_DIP}, {"SM04", A_SQUAT, SQ_SMITH, M_DIP}, {"CO07", A_SQUAT, SQ_FREE, M_DIP},
    {"BA13", A_DEAD, 0, M_REP}, {"BA16", A_DEAD, 1, M_REP}, {"BA14", A_SUMO, 0, M_REP},
    {"MA18", A_CURLS, 0, M_REP}, {"MA20", A_CURLS, 1, M_REP}, {"MA24", A_CURLS, 2, M_ZOT}, {"MA21", A_CURLF, CU_CROSS, M_ALT}, {"BA25", A_CURLF, CU_BAR, M_REP}, {"BA26", A_CURLF, CU_EZ, M_REP}, {"BA28", A_CURLF, CU_REV, M_REP}, {"MA10", A_LATERAL, 0, M_REP},
    {"BA06", A_OVER, OH_BAR, M_REP}, {"BA08", A_OVER, OH_PUSH, M_REP}, {"MA08", A_OVER, OH_BELL, M_REP}, {"MA07", A_OVER, OH_SBELL, M_REP}, {"BA07", A_OVER, OH_SBAR, M_REP}, {"MA09", A_OVER, OH_ARNOLD, M_REP}, {"SM03", A_OVER, OH_SMITH, M_REP},
    {"BA11", A_ROW, RW_BAR, M_REP}, {"BA12", A_ROW, RW_T, M_REP}, {"MA15", A_ROW, RW_BELL, M_REP}, {"MA14", A_ROW1, 0, M_REP}, {"BA15", A_HINGE, HG_BAR, M_DIP}, {"BA17", A_HINGE, HG_BACK, M_DIP}, {"MA33", A_HINGE, HG_BELL, M_DIP},
    {"PO16", A_CABLEC, 0, M_REP}, {"PO17", A_CABLEC, 1, M_REP}, {"PO08", A_CROSS, 0, M_REP}, {"PO09", A_CROSS, 1, M_REP}, {"MP02", A_PEC, 0, M_REP}, {"MP01", A_CHEST, 0, M_REP},
    {"BA23", A_BRIDGE, GL_BAR, M_REP}, {"CO10", A_BRIDGE, GL_FLOOR, M_REP}, {"CO11", A_BRIDGE, GL_ONE, M_REP},
    {"MA31", A_LUNGE, LU_BELLS, M_LUNGE}, {"BA22", A_LUNGE, LU_BAR, M_LUNGE}, {"CO08", A_LUNGE, LU_WALK, M_LUNGE}, {"MA30", A_BULGAR, 0, M_DIP}, {"CO15", A_PLANK, 0, M_HOLD}, {"CO17", A_CRUNCH, 0, M_REP},
    {"CO20", A_CRUNCH, 1, M_REP}, {"MP10", A_LYCURL, 0, M_REP}, {"MP04", A_SHMACH, 0, M_REP}, {"MD08", A_SHMACH, 1, M_REP}, {"MA04", A_FLY, 0, M_REP}, {"MA05", A_FLY, 1, M_REP},
    {"PO10", A_FACEP, 0, M_REP}, {"MP15", A_CALFM, 0, M_CALF}, {"BA29", A_SKULL, 0, M_REP}, {"MA26", A_SKULL, 1, M_REP}, {"MA25", A_OVEXT, 0, M_REP}, {"KD01", A_SWING, 0, M_SWING},
    // Los 30 que dejan de ir con dibujo general
    {"MP06", A_ROWM, 0, M_REP}, {"MD09", A_ROWM, 1, M_REP}, {"MA12", A_RFLY, 0, M_REP}, {"PO15", A_CABLEO, 0, M_REP}, {"MP18", A_ARMM, 0, M_REP}, {"MP17", A_ARMM, 1, M_REP},
    {"CO06", A_BDIP, 0, M_DIP}, {"MA22", A_CONC, 0, M_REP}, {"MD02", A_HACK, 0, M_DIP}, {"MP11", A_STCURL, 0, M_REP}, {"MD03", A_THRUST, 0, M_REP}, {"MP14", A_KICKM, 0, M_REP},
    {"MP16", A_SCALF, 0, M_CALF}, {"PO18", A_CCRUNCH, 0, M_REP}, {"PO05", A_SDOWN, 0, M_REP}, {"MP05", A_LATM, 0, M_REP}, {"PO11", A_CLAT, 0, M_REP}, {"MA13", A_SHRUG, 0, M_CALF},
    {"BA10", A_SHRUG, 1, M_CALF}, {"BA09", A_UPRIGHT, 0, M_REP}, {"MA11", A_FRAISE, 0, M_REP}, {"CO16", A_SPLANK, 0, M_HOLD}, {"CO22", A_TWIST, 0, M_TUCK2}, {"MA27", A_KICKB, 0, M_REP},
    {"MA06", A_PULLO, 0, M_DIP}, {"MA32", A_STEP, 0, M_REP}, {"CO13", A_BEXT, 0, M_DIP}, {"CO21", A_LRAISE, 0, M_REP}, {"CO24", A_WHEEL, 0, M_DIP}, {"CO26", A_BURPEE, 0, M_BURPEE},
    // Los de «Durante el dia» que no estan en el catalogo
    {"MO01", A_WALK, 0, M_WALK}, {"MO02", A_NECK, 0, M_NECK}, {"MO03", A_ROLL, 0, M_ROLL}, {"MO04", A_CATCOW, 0, M_COW}, {"MO05", A_SEATLEG, 0, M_MARCH}, {"MO06", A_SEATLEG, 1, M_ANKLE},
    // Los que aun no tienen dibujo propio: el aparato y el musculo
    {"BA30", A_WRIST, 0, M_CALF}, {"BA31", A_GENERAL, MU_ALL, M_STILL},
    {"BA32", A_GENERAL, MU_ALL, M_STILL}, {"BA33", A_GENERAL, MU_ALL, M_STILL},
    {"MA16", A_INCROW, 0, M_REP}, {"MA17", A_GENERAL, MU_BACK, M_STILL},
    {"MA35", A_GENERAL, MU_ABS, M_STILL},
    {"MA36", A_GENERAL, MU_ALL, M_STILL}, {"KD02", A_GENERAL, MU_ALL, M_STILL}, {"KD03", A_GENERAL, MU_ALL, M_STILL}, {"KD04", A_GENERAL, MU_ALL, M_STILL}, {"KD05", A_GENERAL, MU_DELT, M_STILL},
    {"KD06", A_GENERAL, MU_ALL, M_STILL}, {"KD07", A_GENERAL, MU_DELT, M_STILL}, {"KD08", A_GENERAL, MU_CHEST, M_STILL},
    {"MP07", A_GENERAL, MU_BACK, M_STILL},
    {"MP19", A_GENERAL, MU_TRI, M_STILL}, {"MP21", A_GENERAL, MU_ABS, M_STILL},
    {"MD10", A_GENERAL, MU_BACK, M_STILL},
    {"PO12", A_GENERAL, MU_DELT, M_STILL}, {"PO19", A_GENERAL, MU_ABS, M_STILL}, {"PO20", A_GENERAL, MU_GLUTE, M_STILL}, {"PO21", A_GENERAL, MU_GLUTE, M_STILL},
    {"CO09", A_GENERAL, MU_QUAD, M_STILL}, {"CO14", A_GENERAL, MU_LOWER, M_STILL},
    {"CO18", A_GENERAL, MU_ABS, M_STILL}, {"CO19", A_GENERAL, MU_ABS, M_STILL},
    {"CO23", A_GENERAL, MU_ABS, M_STILL}, {"CO25", A_GENERAL, MU_ALL, M_STILL}, {"CO27", A_GENERAL, MU_QUAD, M_STILL},
    {"CO28", A_GENERAL, MU_ALL, M_STILL},
};
static const struct { short enter, up, top, down, rest; } PACE[] = {
    [M_REP] = {0, 60, 12, 110, 24}, [M_NEG] = {0, 80, 20, 300, 20}, [M_HANG] = {110, 90, 0, 90, 0}, [M_CALF] = {0, 45, 45, 80, 20}, [M_TUCK] = {0, 45, 12, 45, 12}, [M_TUCK2] = {0, 45, 12, 45, 12},
    [M_DIP] = {0, 110, 12, 60, 24}, [M_HOLD] = {90, 60, 0, 60, 0}, [M_FLAG] = {0, 150, 10, 70, 16}, [M_NORDIC] = {0, 200, 14, 90, 20}, [M_LPULL] = {50, 60, 12, 110, 24}, [M_CAT] = {0, 210, 24, 210, 24}, [M_STILL] = {0, 0, 0, 1, 0}, [M_LUNGE] = {0, 100, 12, 70, 16}, [M_SWING] = {0, 44, 2, 50, 2}, [M_BURPEE] = {0, 0, 0, 280, 0}, [M_ALT] = {0, 60, 12, 90, 14}, [M_ZOT] = {0, 60, 36, 110, 36},
    [M_WALK] = {0, 0, 0, 192, 0}, [M_NECK] = {0, 70, 90, 70, 20}, [M_ROLL] = {0, 0, 0, 170, 0}, [M_COW] = {0, 110, 45, 110, 45}, [M_MARCH] = {0, 60, 16, 80, 16}, [M_ANKLE] = {70, 50, 16, 50, 16},
};
static int find(const char *c) { for (int i = 0; i < (int)(sizeof ARTS / sizeof *ARTS); i++) if (!strcmp(ARTS[i].code, c)) return i; return -1; }
static int loop(int m) { return PACE[m].up + PACE[m].top + PACE[m].down + PACE[m].rest; }
bool artMoves(const char *c) { int i = find(c); return i >= 0 && ARTS[i].art != A_GENERAL; }
int artEnter(const char *c) { int i = find(c); return i < 0 ? 0 : PACE[ARTS[i].move].enter; }
int artFrames(const char *c) { int i = find(c); return i < 0 ? 1 : loop(ARTS[i].move) * (ARTS[i].move == M_TUCK2 || ARTS[i].move == M_ALT || ARTS[i].move == M_LUNGE || ARTS[i].move == M_NECK || ARTS[i].move == M_MARCH ? 2 : 1); }
// Del cuadro al recorrido: 0 al empezar, 1 al final.
static float pace(int m, int f) {
    int u = PACE[m].up, h = PACE[m].top, d = PACE[m].down;
    return smooth(f < u ? f / (float)u : f < u + h ? 1 : 1 - clamp01((f - u - h) / (float)d));
}
void artTime(const char *code, int f, float *t, float *e) { // en que punto va: t, del recorrido; e, de la entrada, o del pie en el cajon en las negativas
    int i = find(code); if (i < 0) { *t = 0; *e = 1; return; }
    int m = ARTS[i].move, en = PACE[m].enter, n = loop(m), q = (f < en ? 0 : f - en) % n, u = PACE[m].up;
    *t = pace(m, q); *e = en && f < en ? f / (float)en : 1;
    if (m == M_NEG) *e = q < u ? 1 : q < u + 26 ? 1 - smooth((q - u) / 26.0f) : q > n - 20 ? smooth((q - n + 20) / 20.0f) : 0;
}
void artDraw(const char *code, float x, float y, const ArtLoad *l, int f) {
    static const ArtLoad none = {.n = 12, .sel = 5, .up = 2000, .down = 2000};
    if (!l) l = &none;
    int i = find(code);
    if (i < 0) { bodyAt(x, y, 0.8f, NULL); dStanding(); return; }
    int var = ARTS[i].var, m = ARTS[i].move, en = PACE[m].enter, n = loop(m), g = f < en ? 0 : f - en;
    float t = pace(m, g % n), e = en && f < en ? f / (float)en : 1;
    bool odd = g / n & 1;
    bodyAt(x, y, 1, NULL);
    switch ((Art)ARTS[i].art) {
    case A_PULLUP:
        bodyAt(x, y, 0.682f, NULL);
        if (var == PU_NEG) { int q = g % n, u = PACE[m].up; e = q < u ? 1 : q < u + 26 ? 1 - smooth((q - u) / 26.0f) : q > n - 20 ? smooth((q - n + 20) / 20.0f) : 0; }
        dPullUp(var, l, t, e);
        break;
    case A_INVROW: dInvRow(t); break;
    case A_BENCH: dBench((float[]){0, -20, 35, 35, 35, 0, -20, 0, 0, 0}[var], (int[]){BP_BELL, BP_BELL, BP_BELL, BP_BAR, BP_RAIL, BP_BAR, BP_BAR, BP_BAR, BP_BAR, BP_RAIL}[var], var == 8, var == 7, l, t); break;
    case A_CALF: bodyAt(x, y, 0.863f, NULL); dCalf(var, l, t); break;
    case A_ICURL: dInclineCurl(l, t); break;
    case A_PREACH: dPreacher(var, l, t); break;
    case A_TUCK_SIDE: dTuck(odd ? 1 : -1, t); break;
    case A_TUCK_X: dTuck(0, t); break;
    case A_MACH: if (var >> 4 == MQ_INCLINE) bodyAt(x, y, 0.838f, NULL);
        dMachine(var >> 4, var & 15, l, m == M_DIP ? 1 - t : t); break;
    case A_DIP: bodyAt(x, y, var == DIP_RINGS ? 0.759f : 0.815f, NULL); dDip(var, 1 - t); break;
    case A_PUSH: dPushUp(var, 1 - t); break;
    case A_PIKE: dPike(1 - t); break;
    case A_HAND: bodyAt(x, y, 0.759f, NULL); dHandstand(var, var ? t : 1 - t, e); break;
    case A_HANGLEG: bodyAt(x, y, 0.721f, NULL); dHangRaise(var, t); break;
    case A_KNEES: bodyAt(x, y, 0.815f, NULL); dKneeRaise(t); break;
    case A_MUSCLE: bodyAt(x, y, 0.603f, NULL); bodyShift(54); dMuscleUp(t); break;
    case A_LEVER: bodyAt(x, y, 0.746f, NULL); bodyShift(20); dFrontLever(var, t, e); break;
    case A_LSIT: dLSit(t, e); break;
    case A_DRAGON: bodyAt(x, y, 0.838f, NULL); dDragon(t); break;
    case A_PISTOL: bodyAt(x, y, 0.815f, NULL); dPistol(l->other, t); break;
    case A_LPULL: bodyAt(x, y, 0.746f, NULL); bodyShift(18); dLPull(t, e); break;
    case A_SHRIMP: bodyAt(x, y, 0.815f, NULL); dShrimp(l->other, t); break;
    case A_ARCHER: dArcherPush(l->other, t); break;
    case A_FROG: dFrog(t, e); break;
    case A_PLANCHE: dPlanche(var, t, e); break;
    case A_CAT: bodyAt(x, y, 0.721f, NULL); bodyShift(20); dSkinCat(t); break;
    case A_BACKLEV: bodyAt(x, y, 0.721f, NULL); bodyShift(20); dBackLever(t, e); break;
    case A_FLAG: bodyAt(x, y, 0.8f, NULL); bodyShift(12); dFlag(var, t, e); break;
    case A_SQUAT: bodyAt(x, y, 0.815f, NULL); dSquat(var, l, t); break;
    case A_DEAD: bodyAt(x, y, 0.815f, NULL); bodyShift(8); dDeadlift(var, l, t); break;
    case A_SUMO: bodyAt(x, y, 0.815f, NULL); dSumo(l, t); break;
    case A_CURLF: bodyAt(x, y, 0.8f, NULL); dCurlFront(var, odd, l, t); break;
    case A_CURLS: { // en el Zottman, la mano gira arriba y otra vez abajo, con el brazo quieto
        int q = g % n, a = PACE[m].up, b = a + PACE[m].top, c = b + PACE[m].down;
        float tw = q >= a && q < b ? sinf(3.1416f * (q - a) / (b - a)) : q >= c ? sinf(3.1416f * (q - c) / (n - c)) : 0;
        bodyAt(x, y, 0.815f, NULL); dCurlSide(var, l, t, var == 2 ? tw : 0); break; }
    case A_LATERAL: bodyAt(x, y, 0.8f, NULL); dLateral(l, t); break;
    case A_OVER: bodyAt(x, y, 0.753f, NULL); dOverhead(var, l, t); break;
    case A_ROW: bodyAt(x, y, 0.815f, NULL); bodyShift(18); dRow(var, l, t); break;
    case A_ROW1: bodyAt(x, y, 0.898f, NULL); bodyShift(12); dRowOne(l->other, l, t); break;
    case A_HINGE: bodyAt(x, y, 0.815f, NULL); bodyShift(14); dHinge(var, l, t); break;
    case A_CABLEC: dCableCurl(var, l, t); break;
    case A_CROSS: dCross(var, l, t); break;
    case A_PEC: dPecDeck(l, t); break;
    case A_CHEST: dChestPress(l, t); break;
    case A_BRIDGE: dBridge(var, l->other, l, t); break;
    case A_LUNGE: bodyAt(x, y, 0.815f, NULL); dLunge(var, odd, g % n >= PACE[m].up + PACE[m].top, l, t); break;
    case A_BULGAR: bodyAt(x, y, 0.815f, NULL); bodyShift(12); dBulgarian(l->other, l, t); break;
    case A_PLANK: dPlank(t, e); break;
    case A_CRUNCH: dCrunch(var, t); break;
    case A_SKULL: dSkull(var, l, t); break;
    case A_OVEXT: bodyAt(x, y, 0.721f, NULL); dOverExt(l, t); break;
    case A_FLY: bodyAt(x, y, 0.8f, NULL); dFly(var, l, t); break;
    case A_LYCURL: dLyingCurl(l, t); break;
    case A_SHMACH: bodyAt(x, y, 0.753f, NULL); if (!var) bodyShift(-17); dShoulderMach(var, l, t); break;
    case A_CALFM: bodyAt(x, y, 0.863f, NULL); bodyShift(-10); dCalfMach(l, t); break;
    case A_FACEP: dFacePull(l, t); break;
    case A_SWING: bodyAt(x, y, 0.815f, NULL); bodyShift(12); dSwing(t); break;
    case A_ROWM: dRowMach(var, l, t); break;
    case A_RFLY: bodyAt(x, y, 0.88f, NULL); dRearFly(l, t); break;
    case A_CABLEO: bodyAt(x, y, 0.721f, NULL); bodyShift(22); dCableOver(l, t); break;
    case A_ARMM: bodyShift(-14); dArmMach(var, l, t); break;
    case A_BDIP: bodyShift(8); dBenchDip(1 - t); break;
    case A_INCROW: bodyAt(x, y, 0.95f, NULL); bodyShift(10); dInclineRow(l, t); break;
    case A_WRIST: bodyShift(8); dWristCurl(l, t); break;
    case A_CONC: bodyShift(6); dConcCurl(l, t); break;
    case A_HACK: bodyAt(x, y, 0.78f, NULL); bodyShift(14); dHack(l, 1 - t); break;
    case A_STCURL: bodyAt(x, y, 0.815f, NULL); bodyShift(-8); dStandCurl(l->other, l, t); break;
    case A_THRUST: bodyShift(-4); dThrustMach(l, t); break;
    case A_KICKM: bodyAt(x, y, 0.815f, NULL); dKickMach(l->other, l, t); break;
    case A_SCALF: bodyAt(x, y, 0.863f, NULL); bodyShift(-8); dSeatCalf(l, t); break;
    case A_CCRUNCH: bodyShift(-12); dCableCrunch(l, t); break;
    case A_SDOWN: bodyShift(-8); dStraightDown(l, t); break;
    case A_LATM: bodyAt(x, y, 0.753f, NULL); dLateralMach(l, t); break;
    case A_CLAT: bodyAt(x, y, 0.8f, NULL); dCableLat(l->other, l, t); break;
    case A_SHRUG: bodyAt(x, y, 0.8f, NULL); dShrug(var, l, t); break;
    case A_UPRIGHT: bodyAt(x, y, 0.8f, NULL); dUpright(l, t); break;
    case A_FRAISE: bodyAt(x, y, 0.815f, NULL); bodyShift(8); dFrontRaise(l, t); break;
    case A_SPLANK: dSidePlank(t, e); break;
    case A_TWIST: dTwist(odd ? 1 : -1, t); break;
    case A_KICKB: bodyAt(x, y, 0.898f, NULL); bodyShift(12); dKickback(l->other, l, t); break;
    case A_PULLO: dPullover(l, 1 - t); break;
    case A_STEP: bodyAt(x, y, 0.721f, NULL); bodyShift(14); dStepUp(l->other, l, t); break;
    case A_BEXT: bodyAt(x, y, 0.86f, NULL); bodyShift(14); dBackExt(1 - t); break;
    case A_LRAISE: bodyShift(6); dLegRaise(t); break;
    case A_WHEEL: dWheel(t); break;
    case A_BURPEE: bodyAt(x, y, 0.75f, NULL); bodyShift(36); dBurpee(g % n / (float)n); break;
    case A_WALK: bodyAt(x, y, 0.86f, NULL); dWalk(g % n / (float)n); break;
    case A_NECK: dNeck(odd ? -1 : 1, t); break;
    case A_ROLL: dRoll(g % n / (float)n); break;
    case A_CATCOW: dCatCow(t); break;
    case A_SEATLEG: bodyShift(4); dSeatLeg(var, odd, t, e); break;
    case A_GENERAL: dGeneral(gearOf(code), var, x, y); break;
    case A_NORDIC: bodyAt(x, y, 0.98f, NULL); dNordic(t); break;
    default: break;
    }
}
