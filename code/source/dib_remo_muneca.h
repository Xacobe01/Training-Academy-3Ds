// Dos ejercicios del historial que no se movian: remo en banco inclinado (MA16) y curl de muñeca (BA30).
// Solo lo incluye dib_ejercicios.c: usa sus mancuernas y sus discos.
static void dInclineRow(const ArtLoad *l, float t) { // boca abajo en el banco: el pecho no se despega y el codo va hacia atras
    const float gy = 96, a = -38;
    P2 hip = {92, 57}, sh = mqPolar(hip, 26, a), hd = mqPolar(sh, 18, a + 6);
    P2 b0 = mqPolar(mqPolar(hip, -5, a), 12, a + 90), b1 = mqPolar(mqPolar(hip, 32, a), 12, a + 90), lo = add(sh, 1, 31), hi = mqPolar(mqPolar(hip, 9, a), 5, a + 90), ha = mqLerp2(lo, hi, t);
    mqGround(38, 166, gy);
    mqTube((P2){132, gy - 2}, mqLerp2(b0, b1, 0.72f), 4, MQ_STEEL); mqTube((P2){92, gy - 2}, mqLerp2(b0, b1, 0.1f), 4, MQ_STEEL); mqTube((P2){86, gy - 3}, (P2){140, gy - 3}, 3, MQ_STEEL);
    mqArm(add(sh, 4, 1), mqJoint(add(sh, 4, 1), add(ha, 4, 1), 16, 15.5f, 1), add(ha, 4, 1)); // el otro brazo, detras
    mqTube(b0, b1, 5, MQ_PAD);
    mqLegTo(add(hip, 1, 0), (P2){69, gy - 8}, -1, 24);
    mqTorso(hip, mqLerp2(hip, sh, 0.5f), sh); mqHead(sh, hd, 26);
    bellSide(ha, l, 0); mqArm(sh, mqJoint(sh, ha, 16, 15.5f, 1), ha);
}
static void dWristCurl(const ArtLoad *l, float t) { // sentado, los antebrazos en los muslos: solo giran las manos
    P2 hip = {82, 61}, sh = {90, 37}, kn = {103, 63}, el = {98, 51}, wr = {112, 52.5f}, b = mqPolar(wr, 8.5f, 62 - 128 * t);
    mqGround(46, 162, 88);
    mqTube((P2){60, 86}, (P2){62, 76}, 4, MQ_STEEL); mqTube((P2){92, 86}, (P2){90, 76}, 4, MQ_STEEL); uOutline(50, 69, 48, 8, 3.5f, 1.5f, INK, MQ_PAD);
    mqLeg(hip, kn, (P2){105, 82}, 0);
    mqTorso(hip, mqLerp2(hip, sh, 0.5f), sh); mqHead(sh, mqPolar(sh, 18, -68), 26);
    barEnd(b, l, 13); // el disco del otro extremo queda detras: que se vea la mano
    mqCap(wr, b, 9, INK); mqArm(sh, el, wr); mqCap(mqLerp2(el, wr, 0.6f), wr, 6.5f, COACH.skin); mqCap(wr, b, 6, COACH.skin);
    uDisc(b.x, b.y, 3.4f, INK); uDisc(b.x, b.y, 2.1f, MQ_STEEL); // la barra, en la palma
}
