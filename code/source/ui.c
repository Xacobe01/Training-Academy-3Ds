#include "ui.h"
#include <time.h>

// ---------- Texto ----------
C2D_Font font[NF];
float fscale[NF], fbase[NF]; // fbase: de la parte de arriba de la linea a la base de las letras
C2D_TextBuf tbuf;

float tk = 1; // escala del texto, para los numeros que botan
float textW(int f, const char *s) {
    C2D_Text t;
    float w = 0;
    C2D_TextFontParse(&t, font[f], tbuf, s);
    C2D_TextGetDimensions(&t, fscale[f], fscale[f], &w, NULL);
    return w;
}
void text(int f, float x, float y, int al, u32 col, const char *s) {
    C2D_Text t;
    float w = 0;
    C2D_TextFontParse(&t, font[f], tbuf, s);
    C2D_TextOptimize(&t);
    if (al != L) {
        C2D_TextGetDimensions(&t, fscale[f] * tk, fscale[f] * tk, &w, NULL);
        x -= al == C ? w / 2 : w;
    }
    C2D_DrawText(&t, C2D_WithColor | C2D_AtBaseline, roundf(x), roundf(y + fbase[f] + (tk - 1) * fbase[f] * 0.35f), 0, fscale[f] * tk, fscale[f] * tk, col);
}
void textf(int f, float x, float y, int al, u32 col, const char *fmt, ...) {
    char b[256];
    va_list a;
    va_start(a, fmt);
    vsnprintf(b, sizeof b, fmt, a);
    va_end(a);
    text(f, x, y, al, col, b);
}
// Recorta con un punto si no cabe.
void textFit(int f, float x, float y, int al, u32 col, const char *s, float max) {
    static struct { char s[56]; int f, n; float max; bool cut; } memo[32]; // medir es caro: se recuerda donde se corto
    char b[160];
    snprintf(b, sizeof b, "%s", s);
    size_t n = strlen(b);
    u32 slot = f + (int)max;
    for (const char *q = s; *q; q++) slot = slot * 31 + (unsigned char)*q;
    slot %= 32;
    bool cut = false, keep = n < sizeof memo[0].s;
    if (keep && memo[slot].f == f && memo[slot].max == max && !strcmp(memo[slot].s, s)) {
        if (memo[slot].cut) strcpy(b + memo[slot].n, ".");
    } else {
        while (n > 1 && textW(f, b) > max) {
            do n--; while (n && ((unsigned char)b[n] & 0xC0) == 0x80);
            while (n && b[n - 1] == ' ') n--;
            strcpy(b + n, ".");
            cut = true;
        }
        if (keep) { strcpy(memo[slot].s, s); memo[slot].f = f; memo[slot].max = max; memo[slot].n = n; memo[slot].cut = cut; }
    }
    text(f, x, y, al, col, b);
}

// ---------- Formas ----------
C2D_SpriteSheet sheet, sheetTop, sheetBot;
void sprite(int i, float x, float y) { C2D_DrawImageAt(C2D_SpriteSheetGetImage(sheet, i), x, y, 0, NULL, 1, 1); }
// Las formas lisas salen de una textura con cuartos de circulo ya suavizados: una esquina es un
// solo dibujo y no una fila de rectangulos por pixel, y casi no hay cambios de textura.
static C3D_Tex shapeTex;
enum { SHR = 56, SHC = 30 }; // radios de medio en medio pixel hasta 28; celdas de 30
enum { DOTS = 20 };
// En la mitad de abajo: tiras de borde suave para las lineas inclinadas, de 1 a 24 pixeles de grueso, y dos
// cuartos de circulo para los discos grandes, que se estiran al tamaño que toque.
enum { SHH = 512, SOFTS = 24, BIG = 72, MID = 36, BIG_X = 24, MID_X = 104, BIG_Y = 260 };
static void softAt(int k, int *u, int *v) { // k filas llenas entre dos vacias
    int a = k > 12 ? SOFTS : 12, y = 260;
    for (int i = a; i > k; i--) y += i + 2;
    *u = k > 12 ? 0 : 8;
    *v = y;
}
static void dotAt(int k, int *u, int *v) { // donde esta el circulo de k pixeles: dos filas bajo las esquinas
    int a = k <= 13 ? 1 : 14, x = 0;
    for (int i = a; i < k; i++) x += i + 1;
    *u = x;
    *v = k <= 13 ? 211 : 225;
}
bool shapeInit(void) {
    if (!C3D_TexInit(&shapeTex, 256, SHH, GPU_A8)) return false;
    C3D_TexSetFilter(&shapeTex, GPU_LINEAR, GPU_LINEAR);
    u8 *px = shapeTex.data;
    memset(px, 0, shapeTex.size);
#define PX(x, y) px[((y) / 8 * 32 + (x) / 8) * 64 + (((x) & 1) | ((y) & 1) << 1 | ((x) & 2) << 1 | ((y) & 2) << 2 | ((x) & 4) << 2 | ((y) & 4) << 3)]
    for (int k = 1; k <= SHR; k++) {
        float r = k / 2.0f;
        int n = (int)ceilf(r), cx = (k - 1) % 8 * SHC, cy = (k - 1) / 8 * SHC;
        for (int i = 0; i < n; i++) {
            float dy = r - i - 0.5f, in = r - sqrtf(dy > 0 ? r * r - dy * dy : r * r), whole = ceilf(in);
            for (int j = 0; j < n; j++) PX(cx + j, cy + i) = j >= whole ? 255 : j == whole - 1 ? (u8)((whole - in) * 255) : 0;
        }
        for (int i = 0; i <= n; i++) PX(cx + n, cy + i) = PX(cx + n - 1, cy + (i < n ? i : n - 1)); // una fila de mas por dentro: al suavizar no se cuela lo de al lado
        for (int j = 0; j <= n; j++) PX(cx + j, cy + n) = PX(cx + j, cy + n - 1);
    }
    for (int k = 1; k <= DOTS; k++) { // circulos enteros de 1 a 20 pixeles de ancho, copiando la esquina
        int n = (k + 1) / 2, cx = (k - 1) % 8 * SHC, cy = (k - 1) / 8 * SHC, u, v;
        dotAt(k, &u, &v);
        for (int i = 0; i < k; i++) for (int j = 0; j < k; j++) {
            int a = j < n ? j : k - 1 - j, b = i < n ? i : k - 1 - i;
            PX(u + j, v + i) = PX(cx + a, cy + b);
        }
    }
    for (int y = 244; y < 256; y++) for (int x = 244; x < 256; x++) PX(x, y) = 255;
    for (int k = 1; k <= SOFTS; k++) {
        int u, v;
        softAt(k, &u, &v);
        for (int y = 1; y <= k; y++) for (int x = 0; x < 8; x++) PX(u + x, v + y) = 255;
    }
    for (int big = 0; big < 2; big++) { // el primer texel de cada lado queda vacio
        int n = big ? BIG : MID, u = big ? BIG_X : MID_X;
        for (int i = 0; i <= n; i++) for (int j = 0; j <= n; j++) {
            float dx = fmaxf(n - j - 0.5f, 0), dy = fmaxf(n - i - 0.5f, 0);
            PX(u + 1 + j, BIG_Y + 1 + i) = (u8)(fminf(fmaxf(n + 0.5f - sqrtf(dx * dx + dy * dy), 0), 1) * 255);
        }
    }
#undef PX
    C3D_TexFlush(&shapeTex);
    return true;
}
void shapeExit(void) { if (shapeTex.data) C3D_TexDelete(&shapeTex); }
static void shape(int u, int v, int n, float x, float y, float w, float h, u32 c) { // w o h negativos: volteado
    Tex3DS_SubTexture sub = {n, n, u / 256.0f, 1 - v / (float)SHH, (u + n) / 256.0f, 1 - (v + n) / (float)SHH};
    C2D_ImageTint t;
    C2D_PlainImageTint(&t, c, 1);
    C2D_DrawImageAt((C2D_Image){&shapeTex, &sub}, x, y, 0, &t, w / n, h / n);
}
void rect(float x, float y, float w, float h, u32 c) { if (w > 0 && h > 0) shape(248, 248, 4, x, y, w, h, c); }
void rrect(float x, float y, float w, float h, float r, u32 c) {
    float x1 = ceilf(x + w - 0.5f), y1 = ceilf(y + h - 0.5f); // a pixel entero, para que no se vean las juntas
    x = ceilf(x - 0.5f);
    y = ceilf(y - 0.5f);
    w = x1 - x;
    h = y1 - y;
    if (w <= 0 || h <= 0) return;
    r = fminf(r, fminf(w, h) / 2);
    int k = (int)roundf(r * 2);
    if (k > SHR) k = SHR;
    if (k < 1) { rect(x, y, w, h, c); return; }
    if (w == h && k == (int)w && k <= DOTS) { int u, v; dotAt(k, &u, &v); shape(u, v, k, x, y, k, k, c); return; }
    int n = (k + 1) / 2, u = (k - 1) % 8 * SHC, v = (k - 1) / 8 * SHC;
    shape(u, v, n, x, y, n, n, c);
    shape(u, v, n, x + w - n, y, -n, n, c);
    shape(u, v, n, x, y + h - n, n, -n, c);
    shape(u, v, n, x + w - n, y + h - n, -n, -n, c);
    rect(x + n, y, w - 2 * n, n, c);
    rect(x + n, y + h - n, w - 2 * n, n, c);
    rect(x, y + n, w, h - 2 * n, c);
}
void outline(float x, float y, float w, float h, float r, float t, u32 line, u32 fill) {
    rrect(x, y, w, h, r, line);
    rrect(x + t, y + t, w - 2 * t, h - 2 * t, r - t, fill);
}
// Ovalo suave de cualquier tamaño, sin ajustar a pixeles enteros.
void oval(float cx, float cy, float rx, float ry, u32 c) {
    int n = fmaxf(rx, ry) < 52 ? MID : BIG, u = n == BIG ? BIG_X : MID_X;
    float w = rx * (n + 1) / n, h = ry * (n + 1) / n;
    for (int i = 0; i < 4; i++) shape(u, BIG_Y, n + 1, i & 1 ? cx : cx - w, i & 2 ? cy : cy - h, i & 1 ? -w : w, i & 2 ? -h : h, c);
}
void disc(float cx, float cy, float r, u32 c) { if (r > 28) oval(cx, cy, r, r, c); /* las esquinas dibujadas llegan a 28 */ else rrect(cx - r, cy - r, 2 * r, 2 * r, r, c); }
static bool softLines;
static void line2(float x0, float y0, float x1, float y1, float t, u32 c0, u32 c1) {
    float dx = x1 - x0, dy = y1 - y0, n = sqrtf(dx * dx + dy * dy);
    int k = 4, u = 248, v = 248;
    if (softLines || (dx != 0 && dy != 0)) { // inclinada: con los bordes suaves
        int s = (int)roundf(t);
        s = s < 1 ? 1 : s > SOFTS ? SOFTS : s;
        softAt(s, &u, &v);
        u += 2;
        k = s + 2;
        t *= k / (float)s;
    }
    const Tex3DS_SubTexture sub = {4, k, u / 256.0f, 1 - v / (float)SHH, (u + 4) / 256.0f, 1 - (v + k) / (float)SHH};
    C2D_ImageTint q;
    C2D_SetImageTint(&q, C2D_TopLeft, c0, 1); C2D_SetImageTint(&q, C2D_BotLeft, c0, 1);
    C2D_SetImageTint(&q, C2D_TopRight, c1, 1); C2D_SetImageTint(&q, C2D_BotRight, c1, 1);
    C2D_DrawParams p = {{(x0 + x1) / 2, (y0 + y1) / 2, n, t}, {n / 2, t / 2}, 0, atan2f(dy, dx)};
    C2D_DrawImage((C2D_Image){&shapeTex, &sub}, &p, &q);
}
void line(float x0, float y0, float x1, float y1, float t, u32 c) { line2(x0, y0, x1, y1, t, c, c); }
void softBox(float x, float y, float w, float h, float r, u32 c) {
    softLines = true;
    line(x + r, y + 1, x + w - r, y + 1, 2, c); line(x + r, y + h - 1, x + w - r, y + h - 1, 2, c);
    line(x + 1, y + r, x + 1, y + h - r, 2, c); line(x + w - 1, y + r, x + w - 1, y + h - r, 2, c);
    softLines = false;
}
// Triangulo con los bordes suaves: uno mas pequeño por dentro y una linea en cada lado. Solo para colores opacos.
void tri3(float x0, float y0, u32 c0, float x1, float y1, u32 c1, float x2, float y2, u32 c2) {
    float a = hypotf(x2 - x1, y2 - y1), b = hypotf(x2 - x0, y2 - y0), d = hypotf(x1 - x0, y1 - y0), sum = a + b + d;
    if (sum < 1) return;
    float cx = (a * x0 + b * x1 + d * x2) / sum, cy = (a * y0 + b * y1 + d * y2) / sum; // el centro del circulo que cabe dentro
    float in = fabsf((x1 - x0) * (y2 - y0) - (x2 - x0) * (y1 - y0)) / sum, e = fminf(1, in * 0.4f), k = in > 0 ? 1 - e / in : 1;
    x0 = cx + (x0 - cx) * k; y0 = cy + (y0 - cy) * k;
    x1 = cx + (x1 - cx) * k; y1 = cy + (y1 - cy) * k;
    x2 = cx + (x2 - cx) * k; y2 = cy + (y2 - cy) * k;
    C2D_DrawTriangle(x0, y0, c0, x1, y1, c1, x2, y2, c2, 0);
    line2(x0, y0, x1, y1, 2 * e, c0, c1);
    line2(x1, y1, x2, y2, 2 * e, c1, c2);
    line2(x2, y2, x0, y0, 2 * e, c2, c0);
}
void tri(float x0, float y0, float x1, float y1, float x2, float y2, u32 c) { tri3(x0, y0, c, x1, y1, c, x2, y2, c); }

// ---------- Animacion ----------
int tick, sa;            // cuadros desde que se abrio la app y desde que se entro en la pantalla
bool moving;             // algo se mueve: hay que dibujar tambien el cuadro siguiente
int tT;                  // cambio de pantalla en marcha; 0 = quieto
float vx, hy, fy;        // desplazamiento de la hoja, de la cabecera y del pie al cambiar de pantalla
float clamp01(float t) { return t < 0 ? 0 : t > 1 ? 1 : t; }
float drop(float t) { t = clamp01(t); return t * t; } // lo que pesa arranca lento y cae rapido
float ease(float t) { t = 1 - clamp01(t); return 1 - t * t * t; }
float back(float t) { t = clamp01(t) - 1; return 1 + t * t * (2.7f * t + 1.7f); } // se pasa un poco y vuelve
u32 mix(u32 a, u32 b, float t) {
    u32 o = 0;
    for (int k = 0; k < 32; k += 8) o |= (u32)((a >> k & 255) + ((float)(b >> k & 255) - (float)(a >> k & 255)) * t) << k;
    return o;
}
u32 pulse(u32 a, u32 b) { return mix(a, b, 0.5f - 0.5f * cosf(tick * 0.06f)); }
void bodyView(void) { C2D_ViewReset(); C2D_ViewTranslate(vx, 0); }
// Una franja del fondo.
void ground(C2D_SpriteSheet sh, float y0, float y1) {
    C2D_Image im = C2D_SpriteSheetGetImage(sh, 0);
    Tex3DS_SubTexture sub = *im.subtex;
    float k = (sub.bottom - sub.top) / 240;
    sub.bottom = sub.top + k * y1;
    sub.top += k * y0;
    sub.height = y1 - y0;
    im.subtex = &sub;
    C2D_DrawImageAt(im, 0, y0, 0, NULL, 1, 1);
}
// Marco de lo elegido: se desliza de un sitio a otro.
void focus(float x, float y, float w, float h, float r) {
    static float f[4];
    static int seen;
    float to[4] = {x, y, w, h};
    bool snap = sa < 2 || vx != 0 || tick - seen > 4;
    seen = tick;
    for (int i = 0; i < 4; i++) {
        float d = to[i] - f[i];
        if (snap || fabsf(d) < 0.6f) f[i] = to[i]; else { f[i] += d * 0.32f; moving = true; }
    }
    rrect(f[0], f[1], f[2], f[3], r, pulse(HOT, RGB(250, 120, 40)));
}

// ---------- Entrada ----------
Input in;

bool hit(float x, float y, float w, float h) { return in.x >= x && in.x < x + w && in.y >= y && in.y < y + h; }
bool tapHit, repHit;    // en este cuadro se ha tocado algo que responde
bool tap(float x, float y, float w, float h) { bool t = in.tap && hit(x, y, w, h); tapHit |= t; return t; }
bool tapRep(float x, float y, float w, float h) {
    bool t = in.touching && hit(x, y, w, h) && (in.tap || (in.frames > 26 && in.frames % 6 == 0));
    tapHit |= t && in.tap;
    repHit |= t;
    return t;
}

// El peso, al mantener pulsado, acelera: 10, 15 y 20 pasos por segundo.
bool faster(int frames) {
    int n = frames - 26;
    return n >= 0 && n % (n < 48 ? 6 : n < 96 ? 4 : 3) == 0;
}
bool tapHold(float x, float y, float w, float h) {
    bool t = in.touching && hit(x, y, w, h) && (in.tap || faster(in.frames));
    tapHit |= t && in.tap;
    repHit |= t;
    return t;
}

// Tarjeta de papel con borde y sombra dura. Las que son botones se hunden al tocarlas.
float card(float x, float y, float w, float h, float r, float sh, u32 fill, u32 edge) {
    rrect(x + sh, y + sh, w, h, r, SHADOW);
    outline(x, y, w, h, r, 2, edge, fill);
    return 0;
}
u32 btnKey;             // tecla que tambien hunde el proximo boton
float button(float x, float y, float w, float h, float r, u32 fill, u32 edge) {
    float d = !vx && ((in.touching && hit(x, y, w, h)) || (in.held & btnKey)) ? 2 : 0;
    btnKey = 0;
    if (!d) rrect(x + 2, y + 3, w, h, r, SHADOW);
    outline(x + d, y + d, w, h, r, 2, edge, fill);
    return d;
}
// Boton de confirmar: apagado y plano mientras no responde.
float confirmButton(bool on, float x, float y, float w, float h, float r, u32 fill, u32 edge) {
    if (on) { btnKey = KEY_A; return button(x, y, w, h, r, fill, edge); }
    outline(x, y, w, h, r, 2, RGB(168, 160, 144), RGB(214, 207, 192));
    return 0;
}
// Cada entreno tiene su color.
u32 plateC(int i) { u32 c[] = {RGB(186, 84, 52), RGB(76, 58, 176), RGB(40, 122, 70), RGB(156, 48, 112), RGB(24, 124, 168), RGB(178, 110, 10)}; return c[i % 6]; }
u32 plateE(int i) { u32 c[] = {RGB(112, 42, 24), RGB(40, 28, 108), RGB(18, 72, 38), RGB(94, 22, 66), RGB(10, 72, 104), RGB(112, 64, 0)}; return c[i % 6]; }
float plate(int i, float x, float y, float w, float h) {
    float d = button(x, y, w, h, 6, plateC(i), plateE(i));
    disc(x + d + 14, y + d + h / 2, 5, plateE(i));
    disc(x + d + 14, y + d + h / 2, 2.5f, CARD);
    return d;
}

// Pie con los botones. Tambien se pueden tocar: devuelve la tecla tocada.
u32 footer(const Hint *h, int n) {
    float w[5], total = 0, x;
    for (int i = 0; i < n; i++) total += w[i] = fmaxf(16, textW(F13, h[i].key) + 10) + 5 + textW(F13, h[i].label) + 8;
    float gap = 6, cut = 0; // con cinco botones largos se aprieta todo un poco para que quepa
    if (total + gap * (n - 1) > 316) { gap = 3; cut = clamp01((total + gap * (n - 1) - 316) / n / 8) * 8; }
    for (int i = 0; i < n; i++) w[i] -= cut;
    x = (320 - total + cut * n - gap * (n - 1)) / 2;
    u32 r = 0;
    C2D_ViewReset();
    C2D_ViewTranslate(0, fy);
    ground(sheetBot, 213, 240);
    for (int i = 0; i < n; i++) {
        u32 key = h[i].key[0] == 'L' && h[i].key[1] == '/' ? KEY_L | KEY_R : h[i].bit;
        float kw = fmaxf(16, textW(F13, h[i].key) + 10), d = !tT && ((in.touching && hit(x, 212, w[i], 28)) || (in.held & key)) ? 1 : 0;
        if (!d) rrect(x + 1, 219, w[i], 18, 9, SHADOW);
        rrect(x + d, 217 + d, w[i], 18, 9, d ? SUN : WHITE);
        rrect(x + d + 1, 218 + d, kw, 16, 8, INK);
        text(F13, x + d + 1 + kw / 2, 218 + d, C, WHITE, h[i].key);
        text(F13, x + d + kw + 5 - cut * 0.4f, 218 + d, L, INK, h[i].label);
        if (tap(x - 2, 212, w[i] + 4, 28)) r |= key == (KEY_L | KEY_R) && h[i].bit ? (in.x < x + w[i] / 2 ? KEY_L : KEY_R) : h[i].bit; // «L/R»: la mitad que se toca
        x += w[i] + gap;
    }
    bodyView();
    return r;
}

// ---------- Discos, mancuernas y medallas ----------
static const float DISC_H[NDISC] = {62, 58, 52, 46, 38, 30, 24};
u32 discColor(int i) { u32 c[NDISC] = {RGB(214, 58, 52), RGB(52, 104, 196), RGB(255, 206, 40), RGB(46, 138, 76), RGB(244, 240, 226), RGB(92, 100, 114), RGB(156, 72, 168)}; return c[i]; } // los de competicion; los dos pequeños, propios
// Disco de frente, con sus kilos. f: la letra del numero.
void discFront(float x, float y, float r, int i, int f) {
    char b[16];
    u32 c = discColor(i), shine = mix(c, WHITE, 0.6f);
    disc(x, y, r, INK);
    disc(x, y, r - 1.5f, c);
    disc(x, y, r - 4.5f, mix(c, INK, 0.28f));
    disc(x, y, r - 6, c);
    float g = r - 3; // brillo
    line(x - g * 0.94f, y - g * 0.34f, x - g * 0.71f, y - g * 0.71f, 2, shine);
    line(x - g * 0.71f, y - g * 0.71f, x - g * 0.34f, y - g * 0.94f, 2, shine);
    text(f, x, y - (f == F13 ? 8 : 11), C, discText(i), fmtW(DISC[i], b));
}
u32 discText(int i) { return i == 2 || i == 4 ? INK : WHITE; }
// Disco visto de canto.
void slab(float x, float cy, float h, int i) { outline(x, cy - h / 2, 8, h, 2.5f, 1.5f, INK, discColor(i)); }
void drawBar(float cx, float cy, float half, const int n[NDISC]) {
    rrect(cx - half, cy - 3, 2 * half, 6, 3, INK);
    rect(cx - half + 2, cy - 1, 2 * half - 4, 2, TRACK);
    float in0 = half * 0.38f;
    for (int s = -1; s <= 1; s += 2) {
        rrect(cx + s * in0 - 3, cy - 8, 6, 16, 2, INK);
        float off = in0 + 5;
        for (int i = 0; i < NDISC; i++)
            for (int k = 0; k < n[i] && off < half - 6; k++, off += 8) slab(cx + s * (off + 4) - 4, cy, DISC_H[i], i);
        rrect(cx + s * (off + 3) - 2, cy - 6, 4, 12, 1, INK);
    }
}
void drawStack(float cx, float cy, int w) {
    enum { N = 12 };
    int per = w > 750 * N ? (w + N - 1) / N : 750, on = w ? (w + per - 1) / per : 0;
    outline(cx - 40, cy - 46, 80, 92, 5, 3, INK, TRACK);
    rect(cx - 1.5f, cy - 43, 3, 7, INK);
    for (int i = 0; i < N; i++) rrect(cx - 32, cy - 36 + i * 6.6f, 64, 5.6f, 1.5f, i < on ? SUN_E : SOFT);
    if (on) { float y = cy - 33.2f + (on - 1) * 6.6f; rect(cx + 24, y - 1.5f, 24, 3, INK); disc(cx + 50, y, 5, INK); disc(cx + 50, y, 3, HOT); }
}
// Rangos de las mancuernas: bronce hasta 10 kg, plata hasta 30 y oro hasta 50.
const Text RANK[3] = {TX_BRONCE, TX_PLATA, TX_ORO};
u32 rankC(int i) { u32 c[] = {RGB(206, 128, 70), RGB(176, 192, 208), RGB(255, 200, 40)}; return c[i]; }
u32 rankE(int i) { u32 c[] = {RGB(140, 74, 30), RGB(104, 120, 140), RGB(190, 120, 0)}; return c[i]; }
// Medalla del resumen: los puntos del entreno. z: tamano, para que caiga de golpe.
int medalRank(int points) { return points >= 85 ? 2 : points >= 60 ? 1 : 0; }
void medal(float cx, float cy, int points, float z) {
    int k = medalRank(points);
    char b[8];
    snprintf(b, sizeof b, "%d", points);
    for (int s = -1; s <= 1; s += 2) // cinta
        tri3(cx + s * 4 * z, cy + 12 * z, HOT, cx + s * 24 * z, cy + 14 * z, HOT, cx + s * 17 * z, cy + 38 * z, SUN_E);
    const float r[] = {30, 28, 23};
    const u32 c[] = {INK, rankE(k), rankC(k)};
    for (int i = 0; i < 3; i++) // el circulo suave de disc() no llega a tamanos grandes
        if (z > 1.02f) oval(cx, cy, r[i] * z, r[i] * z, c[i]); else disc(cx, cy, r[i] * z, c[i]);
    if (z > 1.05f) return;
    text(F28, cx, cy - 21, C, INK, b);
    text(F13, cx, cy + 5, C, INK, T(RANK[k]));
}
void dumbbell(float cx, float bottom, int w) {
    float h = 18 + fminf(w / 100.0f, 50) * 0.36f, half = 17 + h * 0.36f, cy = bottom - h / 2;
    int k = dumbbellRank(w);
    rrect(cx - half + 4, cy - 3, 2 * half - 8, 6, 2, INK);
    for (int s = -1; s <= 1; s += 2) {
        outline(cx + s * (half - 3) - 4, cy - h * 0.36f, 8, h * 0.72f, 2.5f, 1.5f, INK, rankE(k));
        outline(cx + s * (half - 11) - 5, cy - h / 2, 10, h, 3, 1.5f, INK, rankC(k));
    }
}
// Balanza con una mancuerna por mano, dentro de una pizarra de 220x116. last: marca anterior, 0 si no hay.
void drawBalance(float x, float y, int w, int last) {
    static int swing, shown = -1;
    if (w != shown) { shown = w; swing = 36; }
    float cx = x + 110, by = y + 25, tilt = swing ? 6 * sinf(swing * 0.36f) * swing / 36 : 0, strip = y + 90;
    char b[24];
    if (swing) { swing--; moving = true; }
    rrect(cx - 24, y + 78, 48, 7, 3, INK);
    rect(cx - 3, by, 6, 54, INK);
    line(cx - 62, by - tilt, cx + 62, by + tilt, 5, INK);
    for (int s = -1; s <= 1; s += 2) {
        float px = cx + s * 62, py = by + s * tilt, dy = py + 38;
        line(px, py, px - 33, dy, 1.5f, SOFT);
        line(px, py, px + 33, dy, 1.5f, SOFT);
        if (w) dumbbell(px, dy + 1, w);
        outline(px - 38, dy, 76, 8, 4, 2, INK, SUN);
        disc(px, py, 4, INK);
        if (w) textf(F13, px, dy + 8, C, INK, "%s kg", fmtW(w, b));
    }
    disc(cx, by, 8, INK);
    disc(cx, by, 5, SUN);
    if (w) {
        int k = dumbbellRank(w), next = dumbbellStep(w, 1);
        float cw = textW(F13, T(RANK[k])) + 16;
        outline(x + 7, y + 4, cw, 17, 8.5f, 1.5f, rankE(k), rankC(k));
        text(F13, x + 7 + cw / 2, y + 4, C, INK, T(RANK[k]));
        if (next > w) textf(F13, x + 212, y + 4, R, SOFT, T(TX_LUEGO), fmtW(next, b));
        else text(F13, x + 212, y + 4, R, HOT, T(TX_TOPE));
    }
    // todas las mancuernas, por rangos: llenas hasta la de ahora; la marca es la ultima vez
    for (int i = 0; i < NDUMB; i++) {
        int v = dumbbellAt(i), k = dumbbellRank(v);
        float cx0 = x + 8 + i * 8.2f + k * 3.5f;
        rrect(cx0, strip, 7.2f, 9, 2, v <= w ? rankE(k) : CARD_E);
        rrect(cx0 + 1, strip + 1, 5.2f, 7, 1.5f, v <= w ? rankC(k) : CARD);
        if (v == last) tri(cx0 + 3.6f, strip - 1, cx0 - 0.4f, strip - 7, cx0 + 7.6f, strip - 7, HOT);
        if (i == 9 || i == 19 || i == 23) textf(F13, cx0 + 7.5f, strip + 9, R, SOFT, "%s", fmtW(v, b));
    }
}
void thousands(char b[24], double v) {
    int n = (int)(v + 0.5);
    char dot = lang == EN ? ',' : '.';
    if (n >= 1000000) snprintf(b, 24, "%d%c%03d%c%03d kg", n / 1000000, dot, n / 1000 % 1000, dot, n % 1000);
    else if (n >= 1000) snprintf(b, 24, "%d%c%03d kg", n / 1000, dot, n % 1000);
    else snprintf(b, 24, "%d kg", n);
}
const char *discsText(const Pins *p, int pin, char *b, size_t n) { // 6×25+15: solo en pantalla
    char w[16];
    size_t len = 0;
    b[0] = 0;
    for (int i = 0; i < NDISC; i++) {
        int k = p->n[pin][i];
        if (!k || len >= n) continue;
        len += snprintf(b + len, n - len, "%s", len ? "+" : "");
        if (k > 1 && len < n) len += snprintf(b + len, n - len, "%d×", k);
        if (len < n) len += snprintf(b + len, n - len, "%s", fmtW(DISC[i], w));
    }
    return b;
}

// ---------- Botones pequeños ----------
// Boton pequeño con su tecla, para lo que no cabe abajo.
// La letra de un boton de la consola: pastilla granate, o blanca sobre un color. El centro es cx, cy.
float keyW(const char *key) { return fmaxf(16, textW(F13, key) + 10); }
void keyTag(float cx, float cy, const char *key, bool onColor) {
    float w = keyW(key);
    rrect(cx - w / 2, cy - 8, w, 16, 8, onColor ? WHITE : INK);
    text(F13, cx, cy - 8, C, onColor ? INK : WHITE, key);
}
// Lo que hace un boton grande y, detras, su tecla; todo centrado en cx. y: arriba del texto.
void keyText(int f, float cx, float y, u32 col, const char *s, const char *key, bool onColor) {
    float w = textW(f, s), k = keyW(key), x = cx - (w + 7 + k) / 2;
    text(f, x, y, L, col, s);
    keyTag(x + w + 7 + k / 2, y + (f == F28 ? 19 : f == F20 ? 14 : f == F16 ? 11 : 8), key, onColor);
}
// Boton de flecha. El que no se puede usar se queda en su sitio, apagado.
float arrowButton(float x, float y, float w, float h, float s, bool right, bool on) {
    float d = 0, k = right ? s : -s;
    if (on) d = button(x, y, w, h, 7, SKY, RGB(32, 88, 150));
    else { btnKey = 0; outline(x, y, w, h, 7, 2, CARD_E, TRACK); }
    float cx = roundf(x + w / 2) + d, cy = roundf(y + h / 2) + d;
    tri(cx - k, cy - s * 1.4f, cx - k, cy + s * 1.4f, cx + k, cy, on ? WHITE : CARD_E);
    return d;
}
bool chip(float x, float y, float w, const char *key, const char *label) {
    float o = button(x, y, w, 16, 8, CARD, CARD_E), kw = fmaxf(16, textW(F13, key) + 10);
    rrect(x + o + 1.5f, y + o + 1.5f, kw, 13, 6.5f, INK);
    text(F13, x + o + 1.5f + kw / 2, y + o - 0.5f, C, WHITE, key);
    text(F13, x + o + kw + (w - kw) / 2, y + o - 0.5f, C, INK, label);
    return tap(x - 2, y - 2, w + 4, 20);
}
bool pick(float x, float y, float w, bool on, const char *label) {
    float o = button(x, y, w, 23, 7, on ? SUN : CARD, on ? HOT : CARD_E);
    textFit(F13, x + o + w / 2, y + o + 3, C, on ? HOT : INK, label, w - 8);
    return tap(x, y - 2, w, 27);
}

// ---------- Cabecera ----------
u8 battery;
long long now(void) { return time(NULL); } // hora local de la consola
void timerTag(float right, float y) {
    if (!runningSession()) return;
    char b[16];
    fmtTime(elapsed(runningSession(), now()), b);
    float w = (strlen(b) > 5 ? 54 : 40) + 28, x = right - w;
    outline(x, y, w, 21, 10.5f, 1.5f, INK, WHITE);
    disc(x + 12, y + 10.5f, 7, INK);
    disc(x + 12, y + 10.5f, 5.5f, SUN);
    line(x + 12, y + 10.5f, x + 12, y + 6.5f, 1.5f, INK);
    line(x + 12, y + 10.5f, x + 15, y + 10.5f, 1.5f, INK);
    text(F16, x + 23, y + 0.5f, L, INK, b);
}
void nameTag(float cx, float y, float max) {
    float w = fminf(textW(F16, profiles[active].name), max) + 22;
    int c = profiles[active].id - 1;
    outline(cx - w / 2, y, w, 22, 11, 2, plateE(c), plateC(c));
    textFit(F16, cx, y + 1, C, WHITE, profiles[active].name, max);
}
static void drawBattery(void) {
    outline(358, 5, 28, 14, 3, 1.5f, WHITE, RGB(150, 92, 20));
    rect(386, 9, 2, 6, WHITE);
    for (int i = 0; i < battery && i < 5; i++) rect(361 + i * 4.6f, 8, 3.6f, 8, battery < 2 ? HOT : WHITE);
}
void headBar(const char *left, const char *mid, const char *right, int with) {
    bool timer = with & HB_TIMER, tag = with & HB_NAME || (with & HB_WHO && nProfiles > 1);
    C2D_ViewReset();
    C2D_ViewTranslate(0, hy);
    ground(sheetTop, 0, 26);
    if (left) text(F16, 12, 2, L, WHITE, left);
    if (timer) timerTag(392, 2);
    else if (right) text(F16, 388, 2, R, WHITE, right);
    if (mid) { // si no cabe entre el nombre y el reloj, letra mas pequena
        float room = tag ? 166 : timer ? 214 : 270;
        int f = textW(F20, mid) <= room ? F20 : F16;
        textFit(f, 200, f == F20 ? 0 : 3, C, INK, mid, room);
        textFit(f, 200, f == F20 ? -1 : 2, C, WHITE, mid, room);
    }
    if (tag) nameTag(62, 1, 84);
    if (with & HB_BATTERY) drawBattery();
    bodyView();
}

// ---------- Para las pantallas en su propio archivo ----------
void animate(void) { moving = true; }
int cueT = -1;
Sfx cueS;
float cueP;
void cue(Sfx s, float pitch) { cueT = tick; cueS = s; cueP = pitch; }

// ---------- Piezas de las pantallas nuevas ----------
static float charW(int f, u32 cp) { return C2D_FontGetCharWidthInfo(font[f], C2D_FontGlyphIndexFromCodePoint(font[f], cp))->charWidth; }
static int wrapText(int f, float x, float y, int al, u32 col, const char *s, float w, float lh, bool draw) {
    static float unit[NF]; // de la medida de la letra a pixeles; se saca una vez de una linea de muestra
    if (!unit[f]) unit[f] = textW(f, "nnnnnnnnnn") / (10 * charW(f, 'n'));
    char b[192];
    int lines = 0;
    while (*s) {
        const char *q = s, *cut = NULL; // cut: el ultimo espacio que cabe
        float sum = 0;
        while (*q && *q != '\n') {
            u32 cp;
            int n = decode_utf8(&cp, (const u8 *)q);
            if (n <= 0) break;
            sum += charW(f, cp) * unit[f];
            if (cp == ' ' && !(q > s && q[-1] == '+')) cut = q; // «+ Ejercicio» no se parte
            else if (sum > w && cut) break;
            q += n;
        }
        const char *end = *q && *q != '\n' && cut ? cut : q;
        if (draw) {
            snprintf(b, sizeof b, "%.*s", (int)(end - s), s);
            text(f, x, y + lines * lh, al, col, b);
        }
        lines++;
        if (end == s && *end != '\n') break;
        s = *end ? end + 1 : end;
    }
    return lines;
}
int textWrap(int f, float x, float y, int al, u32 col, const char *s, float w, float lh) { return wrapText(f, x, y, al, col, s, w, lh, true); }
int text2(int f, float x, float y, int al, u32 col, const char *s, float w, float lh) {
    static struct { char s[72], l[2][72]; int f, n; float w; } memo[12]; // medir es caro
    static int next;
    int i = 0;
    while (i < 12 && (memo[i].f != f || memo[i].w != w || strcmp(memo[i].s, s))) i++;
    if (i == 12) {
        i = next = (next + 1) % 12;
        snprintf(memo[i].s, sizeof memo[i].s, "%.71s", s);
        memo[i].f = f; memo[i].w = w; memo[i].n = 1;
        memo[i].l[0][0] = memo[i].l[1][0] = 0;
        char a[72];
        snprintf(a, sizeof a, "%.71s", s);
        for (char *save, *q = strtok_r(a, " ", &save); q; q = strtok_r(NULL, " ", &save)) {
            char t[150], *l = memo[i].l[memo[i].n - 1];
            snprintf(t, sizeof t, "%s%s%s", l, *l ? " " : "", q);
            if (*l && memo[i].n == 1 && textW(f, t) > w) { memo[i].n = 2; snprintf(memo[i].l[1], 72, "%s", q); }
            else snprintf(l, 72, "%.71s", t);
        }
    }
    for (int k = 0; k < memo[i].n; k++) textFit(f, x, y + lh * k, al, col, memo[i].l[k], w);
    return memo[i].n;
}
void textMore(int f, float x, float y, u32 col, const char *s, int more, float max) {
    if (more < 1) { textFit(f, x, y, L, col, s, max); return; }
    char t[8];
    snprintf(t, sizeof t, "+%d", more);
    float w = textW(f, t) + 5, k = fminf(textW(f, s), max - w);
    textFit(f, x, y, L, col, s, max - w);
    text(f, x + k + 5, y, L, col, t);
}
int textLines(int f, const char *s, float w) { return wrapText(f, 0, 0, L, 0, s, w, 0, false); }

bool slider(float x, float y, float w, int *v, int lo, int hi, int step, bool sel) {
    static int grab = -1;      // que barra lleva el lapiz
    static float at[8];        // por donde va el boton de cada una: se desliza hasta su sitio
    static int seen[8];
    int id = (int)(y / 30) & 7, was = *v;
    if (!in.touching) grab = -1;
    if (in.tap && hit(x - 12, y - 8, w + 24, 28)) { grab = id; tapHit = true; }
    if (grab == id) {
        int n = (int)lroundf(clamp01((in.x - x) / w) * (hi - lo) / step);
        *v = lo + n * step;
    } else if (sel) {
        if ((in.rep & KEY_RIGHT) && *v < hi) *v += step;
        else if ((in.rep & KEY_LEFT) && *v > lo) *v -= step;
        else if (in.down & (KEY_LEFT | KEY_RIGHT)) cue(SFX_EDGE, 1);
        if (*v > hi) *v = hi;
        if (*v < lo) *v = lo;
    }
    float to = (*v - lo) / (float)(hi - lo) * w;
    if (sa < 2 || tick - seen[id] > 90) at[id] = to;
    float d = to - at[id];
    if (fabsf(d) < 0.6f) at[id] = to; else { at[id] += d * 0.4f; moving = true; }
    seen[id] = tick;
    rrect(x - 4, y + 2, w + 8, 10, 5, INK);
    rrect(x - 2.5f, y + 3.5f, w + 5, 7, 3.5f, TRACK);
    if (at[id] > 1) rrect(x - 2.5f, y + 3.5f, at[id] + 5, 7, 3.5f, SUN_E);
    for (int i = lo; i <= hi; i += step) rect(x + (i - lo) / (float)(hi - lo) * w - 0.5f, y + 5, 1, 4, INK);
    float r = grab == id ? 10 : 8.5f;
    disc(x + at[id] + 1, y + 9, r, SHADOW);
    disc(x + at[id], y + 7, r, sel || grab == id ? HOT : INK);
    disc(x + at[id], y + 7, r - 2, sel || grab == id ? SUN : CARD);
    if (*v != was) cue(SFX_PICK, 0.8f + 0.5f * (*v - lo) / (float)(hi - lo));
    return *v != was;
}

// ---------- Lista ----------
void listGo(List *l, int sel) { l->sel = sel; l->follow = true; l->v = 0; }
// Tras arrastrar, la elegida puede haber quedado fuera: pasa a la fila entera mas cercana que se vea.
static bool intoView(List *l, int n, float rowH, float room) {
    int a = (int)ceilf((l->y - 6) / rowH), z = (int)floorf((l->y + room + 6) / rowH) - 1;
    if (a < 0) a = 0;
    if (z > n - 1) z = n - 1;
    int to = l->sel < a ? a : l->sel > z ? z : l->sel;
    if (z < a || to == l->sel) return false;
    l->sel = to;
    return true;
}
int listStep(List *l, int n, int lo, float rowH, float y0, float y1) {
    bool jump = !l->follow && !l->drag && n && (l->y > rowH / 2 || l->sel > 0) && (in.rep & (KEY_UP | KEY_DOWN)) && intoView(l, n, rowH, y1 - y0);
    if (jump) { l->v = 0; cue(SFX_MOVE, 1); in.rep &= ~(u32)(KEY_UP | KEY_DOWN); in.down &= ~(u32)(KEY_UP | KEY_DOWN); }
    int was = l->sel, hitRow = -1;
    if (in.rep & KEY_DOWN) l->sel++;
    if (in.rep & KEY_UP) l->sel--;
    if (l->sel > n - 1) l->sel = n - 1;
    if (l->sel < lo) l->sel = lo;
    if (l->sel != was) { l->follow = true; l->v = 0; cue(SFX_MOVE, 1); }
    else if (in.down & (KEY_UP | KEY_DOWN)) cue(SFX_EDGE, 1);
    float room = y1 - y0, top = fmaxf(0, n * rowH - room);
    if (in.tap && hit(0, y0, 320, room)) { l->drag = true; l->moved = 0; l->py = in.y; l->v = 0; l->follow = false; }
    if (l->drag && in.touching) {
        int d = l->py - in.y;
        l->moved += abs(d); l->py = in.y;
        if (l->moved > 6) { l->y += d; l->v = l->v * 0.4f + d * 0.6f; }
        moving = true;
    } else if (l->drag) {
        l->drag = false;
        int i = (int)floorf((l->py - y0 + l->y) / rowH);
        if (l->moved <= 6 && i >= 0 && i < n) hitRow = i;
    } else if (l->follow) {
        float a = l->sel * rowH, to = l->y;
        float see = fmaxf(4, fminf(rowH * 0.55f, (room - rowH) / 2)); // asoma algo mas de media fila de la siguiente, para ver lo que viene
        if (l->sel <= 0) to = 0; else if (a < to + see) to = a - see; else if (a + rowH > to + room - see) to = a + rowH - room + see;
        to = fminf(to, top);
        float d = to - l->y;
        if (sa < 2 || fabsf(d) < 0.6f) l->y = to; else { l->y += d * 0.3f; moving = true; }
    } else if (fabsf(l->v) > 0.3f) { l->y += l->v; l->v *= 0.93f; moving = true; }
    else if (l->sel >= 0 && n && l->moved > 6) intoView(l, n, rowH, room);
    if (l->y < 0 || l->y > top) { l->y = l->y < 0 ? 0 : top; l->v = 0; }
    return hitRow;
}
void listBar(const List *l, int n, float rowH, float y0, float y1) {
    float room = y1 - y0, all = n * rowH;
    if (all <= room) return;
    float h = fmaxf(18, room * room / all);
    rrect(314, y0 + 2, 4, room - 4, 2, TRACK);
    rrect(314, y0 + 2 + (room - 4 - h) * l->y / (all - room), 4, h, 2, SUN_E);
}
void mascotReact(float x, float y, bool ok, int f) {
    enum { FOR = 66 };
    if (f < 0 || f >= FOR) { mascot(x, y); return; }
    float t = f % 22 / 22.0f, hop = ok && f < 44 ? 30 * t * (1 - t) : 0, no = ok ? 0 : 5 * sinf(f * 0.3f) * (1 - f / (float)FOR), k = ok ? 1 + (f < 44 ? 0.03f * cosf(t * 6.2832f) * -1 : 0) : 0.985f;
    rrect(x + 27 + hop, y + 132, 78 - 2 * hop, 8, 4, SHADOW);
    C2D_DrawImageAt(C2D_SpriteSheetGetImage(sheet, ok ? M_GOOD : M_BLINK), x + 66 - 66 * (2 - k) + no, y + 138 - 138 * k - hop, 0, NULL, 2 - k, k);
    animate();
}
void coachIn(float cx, float y, float h) {
    float k = h / 142;
    rrect(cx - 30 * k * 1.3f, y + h - 7 * k, 78 * k, 8 * k, 4 * k, SHADOW);
    C2D_DrawImageAt(C2D_SpriteSheetGetImage(sheet, tick % 223 < 7 ? M_BLINK : M_A), cx - 66 * k, y, 0, NULL, k, k);
}
void stripe(float y0, float y1) { C2D_ViewReset(); ground(sheetBot, y0, y1); bodyView(); }
