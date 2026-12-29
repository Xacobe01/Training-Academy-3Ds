#include "p_menu.h"
// Muelles: cada boton recibe un empujon y vuelve solo a su sitio, aunque se cambie de idea a mitad.
static struct { float grow, pop, popV, tilt, tiltV; } b[6];
static int chosen;
// En pixeles del borde del boton, para que los anchos no exageren: lo que crece, y el bote y el meneo al elegirlo y al abrirlo.
static const struct { float grow, pop, tilt, goPop, goTilt, stay; } P = {3, 6, 5.5f, 9, 8, 0.45f};
void menuPick(int i) { b[i].popV += P.pop * 0.45f; b[i].tiltV += P.tilt * 0.53f; }
void menuPress(int i) { b[i].pop = -P.goPop * 0.4f; b[i].popV = P.goPop * 0.45f; b[i].tiltV = P.goTilt * 0.53f; }
void menuStep(int sel) {
    static int last;
    int n = tick - last;
    last = tick;
    chosen = sel;
    n = n > 4 ? 4 : n; // con cuadros perdidos va igual de rapido
    for (int i = 0; i < 6; i++) {
        float to = i == sel ? P.grow : 0;
        for (int k = 0; k < n; k++) {
            b[i].grow += (to - b[i].grow) * 0.4f;
            b[i].popV += -0.13f * b[i].pop - 0.24f * b[i].popV; b[i].pop += b[i].popV;
            b[i].tiltV += -0.19f * b[i].tilt - 0.12f * b[i].tiltV; b[i].tilt += b[i].tiltV;
        }
        if (fabsf(to - b[i].grow) < 0.1f) b[i].grow = to; else moving = true;
        if (fabsf(b[i].pop) + fabsf(b[i].popV) < 0.12f) b[i].pop = b[i].popV = 0; else moving = true;
        if (fabsf(b[i].tilt) + fabsf(b[i].tiltV) < 0.15f) b[i].tilt = b[i].tiltV = 0; else moving = true;
    }
}
float menuGrow(int i) { return b[i].grow; }
bool menuTilted(int i) { return b[i].tilt != 0; }
void menuView(int i, float w, float cx, float cy) {
    if (!b[i].pop && !b[i].tilt) return;
    float z = 1 + b[i].pop / (w / 2);
    C2D_ViewTranslate(cx, cy);
    C2D_ViewRotate(b[i].tilt / (w / 2));
    C2D_ViewScale(z, z);
    C2D_ViewTranslate(-cx, -cy);
}
float menuAway(float t) { float s = P.stay; return drop((t - s) / (1 - s)); }
float menuIcon(int i, int sel, bool awake) {
    if (i != sel) return 0;
    return b[i].tilt * 0.03f + (awake ? 0.13f * sinf(tick * 0.1f) : 0);
}
void menuSparks(float x, float y, float w, float h, float t) { // salen del borde y se apagan
    if (t >= 1) return;
    for (int i = 0; i < 14; i++) {
        float a = i * 0.4488f + 0.2f, c = cosf(a), s = sinf(a), q = 4 + 26 * ease(t);
        disc(x + w / 2 + c * w * 0.5f + c * q, y + h / 2 + s * h * 0.5f + s * q, 5 * (1 - t) + 0.6f, i % 3 == 0 ? WHITE : i % 3 == 1 ? SUN : HOT);
    }
}
