// Ver p_logros.h.
#include "p_logros.h"
#include "musica.h"
#include "ui.h"
static C2D_SpriteSheet lg;
enum { ON = 0, OFF = 10, IC = 20, MD_KG = 60, MD_REP, RK = 62, LAU = RK + 30, LOCK = 19 };
bool lgInit(void) {
    lg = C2D_SpriteSheetLoad("romfs:/logros.t3x");
    if (lg) C3D_TexSetFilter(C2D_SpriteSheetGetImage(lg, 0).tex, GPU_LINEAR, GPU_LINEAR); // giran y crecen
    return lg != NULL;
}
void lgFree(void) { if (lg) C2D_SpriteSheetFree(lg); lg = NULL; }
static void img(int i, float cx, float cy, float z, float a) { C2D_DrawImageAtRotated(C2D_SpriteSheetGetImage(lg, i), cx, cy, 0, a, NULL, z, z); }
static void badge(float cx, float cy, int tier, int ic, bool on, bool big, float z) {
    img((on ? ON : OFF) + tier * 2 + !big, cx, cy, z, 0);
    img(IC + ic * 2 + !big, cx - (big ? 1 : 0.4f) * z, cy - (big ? 1.5f : 0.4f) * z, z, 0);
}
static u32 tierC(int t) { const u32 c[] = {RGB(176, 96, 44), RGB(92, 112, 140), RGB(190, 120, 0), RGB(128, 60, 186), RGB(206, 44, 44)}; return c[t]; }
static int pill(float x, float y, u32 c, u32 ink, const char *s) { float w = textW(F13, s) + 16; rrect(x, y, w, 17, 8.5f, c); text(F13, x + w / 2, y, C, ink, s); return w; }
static void bar(float x, float y, float w, float h, float p, u32 c) { rrect(x, y, w, h, h / 2, TRACK); if (p > 0) rrect(x, y, fmaxf(h, w * fminf(1, p)), h, h / 2, c); }
static const char *mil(char *b, int n) { if (n >= 1000) sprintf(b, "%d%c%03d", n / 1000, lang == EN ? ',' : '.', n % 1000); else sprintf(b, "%d", n); return b; }
static const char *cent(char *b, int n) { return fmtW(n, b); } // centesimas, con coma o punto
static void stars(float cx, float cy, int n, int e, int life, float from, float v, float flat) {
    if (e < 0 || e >= life) return;
    C2D_Image st = C2D_SpriteSheetGetImage(sheet, STAR);
    for (int i = 0; i < n; i++) { float a = i * 6.2832f / n + 0.2f, d = from + e * v, s = 1 - e / (float)life; C2D_DrawImageAtRotated(st, cx + d * cosf(a), cy + d * flat * sinf(a), 0, e * 0.09f + i, NULL, s, s); }
}
static void rays(float cx, float cy, int n, float r, float turn, u32 c) {
    for (int i = 0; r > 1 && i < n; i++) { float q = i * 6.2832f / n + turn, p = q + 3.1416f / n; tri(cx, cy, cx + r * cosf(q), cy + r * sinf(q), cx + r * cosf(p), cy + r * sinf(p), c); }
}

// ---------- Nombres ----------
enum { NAMES = 57, FAMS = 14, MAX_LOGRO_EX = 400 };
_Static_assert(TX_LG_N_57 - TX_LG_N_01 == NAMES - 1 && TX_LG_C_57 - TX_LG_C_01 == NAMES - 1 && TX_LG_F_14 - TX_LG_F_01 == FAMS - 1 && TX_LG_K_10 - TX_LG_K_01 == 9, "textos.csv");
static int famOf(int i) { return general[i].f < LG_BACK ? general[i].f : FAMS - 1; } // los seis sueltos van juntos
static const char *goal(int i, char *b, size_t n) { // lo que pide
    static const Text R_[] = {[LG_DAYS] = TX_LG_R_DIAS_N, [LG_WEEKS] = TX_LG_R_SEMANAS, [LG_TONS] = TX_LG_R_TONELADAS, [LG_RECORDS] = TX_LG_R_RECORDS_N, [LG_KINDS] = TX_LG_R_DISTINTOS, [LG_PULLUPS] = TX_LG_R_DOMINADAS_N,
                              [LG_PUSHUPS] = TX_LG_R_FLEXIONES, [LG_PLANK] = TX_LG_R_PLANCHA, [LG_BENCH] = TX_LG_R_BANCA, [LG_SQUAT] = TX_LG_R_SENTADILLA, [LG_DEAD] = TX_LG_R_MUERTO, [LG_PRESS] = TX_LG_R_PRENSA, [LG_FIRST] = TX_LG_R_DIFICIL,
                              [LG_BACK] = TX_LG_R_VUELTA, [LG_EARLY] = TX_LG_R_PRONTO, [LG_LADDER] = TX_LG_R_ESCALERA, [LG_EMOM] = TX_LG_R_EMOM, [LG_FULL] = TX_LG_R_COMPLETOS, [LG_GAMES] = TX_LG_R_JUEGOS};
    const General *g = &general[i];
    char v[64], w[16];
    if (g->n == 1 && (g->f == LG_DAYS || g->f == LG_RECORDS || g->f == LG_PULLUPS)) return T(g->f == LG_DAYS ? TX_LG_R_DIAS_1 : g->f == LG_RECORDS ? TX_LG_R_RECORDS_1 : TX_LG_R_DOMINADAS_1);
    if (g->f >= LG_BENCH && g->f <= LG_PRESS) { if (g->n == 100) strcpy(v, T(TX_LG_R_TU_PESO)); else snprintf(v, sizeof v, T(TX_LG_R_VECES), cent(w, g->n)); }
    else if (g->f == LG_FIRST) snprintf(v, sizeof v, "%s", keyName(g->code));
    else mil(v, g->f == LG_PLANK ? g->n / 60 : g->n);
    snprintf(b, n, T(R_[g->f]), v);
    return b;
}
static const Text TIER = TX_LG_T_1, ENAME = TX_LG_E_1, EWHAT = TX_LG_EQ_1;
static const u8 ETIER[NEXTRA] = {0, 1, 3, 2, 4};
enum { EICON = 14 };
static const char *rankName(const Level *l, char *b, size_t n) { snprintf(b, n, "%s %s", T(TX_LG_K_01 + l->rank), (const char *[]){"I", "II", "III"}[l->step]); return b; }
static const char *exTitle(const ExView *v) { return v->card ? v->card->name[lang] : keyName(v->key); }

// ---------- La medalla del nivel ----------
// El material es el rango; las tres luces, el paso; el aro, lo que se lleva hacia el nivel siguiente.
static void arc(float cx, float cy, float r, float part, float w, u32 c) {
    int n = 48 * part + 0.5f;
    for (int i = 0; i < n; i++) { float a = i * 2 * M_PI / 48, b = (i + 1) * 2 * M_PI / 48; line(cx + r * sinf(a), cy - r * cosf(a), cx + r * sinf(b), cy - r * cosf(b), w, c); disc(cx + r * sinf(b), cy - r * cosf(b), w / 2, c); }
}
static void medalLv(float cx, float cy, bool big, const Level *l, float part, float z, float flip) {
    float R = (big ? 48 : 29.5f) * z, w = (big ? 8 : 6) * z;
    if (l->step) img(LAU + (l->step - 1) * 2 + !big, cx, cy, z, 0);
    arc(cx, cy, R, 1, w + 4 * z, INK); arc(cx, cy, R, 1, w, RGB(140, 90, 96)); if (part > 0) arc(cx, cy, R, part, w, SUN);
    C2D_Image m = C2D_SpriteSheetGetImage(lg, RK + l->rank * 3 + !big);
    if (big) z *= 0.91f;
    float h = m.subtex->width / 2.0f * z;
    C2D_DrawImageAt(m, cx - h * flip, cy - h, 0, NULL, z * flip, z);
    char b[12];
    sprintf(b, "%d", l->level);
    int f = big ? F46 : F28;
    float q = l->level > 99 ? 0.74f : 1, y = cy - (big ? 34 : 21) * z * q, o = big ? 2.5f : 2, s = big ? 1.7f : 1, py = cy + R;
    if (flip > 0.6f) { tk = z * q; for (int i = 0; i < 8; i++) text(f, cx + o * cosf(i * M_PI / 4), y + o * sinf(i * M_PI / 4), C, INK, b); text(f, cx, y, C, WHITE, b); tk = 1; }
    rrect(cx - 16 * s * z, py - 5.5f * s * z, 32 * s * z, 11 * s * z, 5.5f * s * z, INK);
    for (int i = 0; i < 3; i++) disc(cx + (i - 1) * 9 * s * z, py, 3.4f * s * z, i <= l->step ? SUN : RGB(120, 70, 76));
}
static void rankText(float y, const Level *l) { // a la derecha de la medalla grande
    char b[48];
    rankName(l, b, sizeof b);
    if (textW(F28, b) <= 106) text(F28, 150, y, L, INK, b); else if (textW(F20, b) <= 106) text(F20, 150, y + 8, L, INK, b); else textWrap(F20, 150, y - 2, L, INK, b, 106, 20);
}

// ---------- Avisos ----------
enum { POP = 140, MANY = 190, ONE = 165, SEVERAL = 205, MAXREC = MAX_EX, MAXNEW = 24 };
typedef struct { const char *name; char now[32], was[40]; Medal kind; bool less; } Rec_;
typedef struct { char name[64], what[64]; int tier, icon, xp; News n; } Lo_;
static struct { bool on, told; int t0, nRec, nLo, xp, mLen, lAt, len; AvWhere w; Rec_ r[MAXREC]; Lo_ l[MAXNEW]; } pop;
static struct { int day, prof, n; char key[24][NAME_LEN]; } given; // ejercicios que ya han enseñado hoy su medalla
static bool gave(const char *key, int day) {
    if (given.day != day || given.prof != profiles[active].id) { given.day = day; given.prof = profiles[active].id; given.n = 0; }
    for (int i = 0; i < given.n; i++) if (!strcmp(given.key[i], key)) return true;
    if (given.n < 24) strcpy(given.key[given.n++], key);
    return false;
}
static int newsList(Lo_ *l, int max) { // lo que falta por enseñar, lo mas dificil primero
    static News n[64];
    int k = logroNews(n, 64), out = 0;
    if (k > 64) k = 64;
    for (int i = 0; i < k; i++) {
        Lo_ x = {.n = n[i]};
        if (n[i].general >= 0) {
            const General *g = &general[n[i].general];
            snprintf(x.name, sizeof x.name, "%s", T(TX_LG_N_01 + n[i].general));
            char b[64];
            snprintf(x.what, sizeof x.what, "%s", goal(n[i].general, b, sizeof b));
            x.tier = g->tier; x.icon = famOf(n[i].general); x.xp = g->f == LG_GAMES ? 0 : tierXp[g->tier];
        } else {
            int e = exLogroAt(n[i].key);
            if (e < 0) continue;
            ExView v = exLogro(e);
            snprintf(x.name, sizeof x.name, "%s", T(ENAME + n[i].which));
            snprintf(x.what, sizeof x.what, "%s", exTitle(&v));
            x.tier = ETIER[n[i].which]; x.icon = EICON + n[i].which; x.xp = v.xp[n[i].which];
        }
        int at = out;
        while (at && (l[at - 1].tier < x.tier || (l[at - 1].tier == x.tier && l[at - 1].xp < x.xp))) at--;
        if (at >= max) continue;
        if (out < max) out++;
        memmove(l + at + 1, l + at, (out - at - 1) * sizeof *l);
        l[at] = x;
    }
    return out;
}
static void amount(const SetRec *s, Medal m, int v, char *b, size_t n) { // v: la marca; sin serie, la de antes
    if (m == MEDAL_SECS) { if (v >= 60) snprintf(b, n, "%d:%02d", v / 60, v % 60); else snprintf(b, n, "%d s", v); }
    else { SetRec q = *s; if (m == MEDAL_WEIGHT) q.w = v; else q.reps = v; q.other = 0; fmtMark(&q, b, n); }
}
static const SetRec *blockBest(const SetRec *s, Medal m) { // un bloque se apunta de golpe: se enseña su mejor marca, no la primera que supera la de antes
    const Exercise *ho = exerciseOf(s);
    bool less = ho && ho->eq == EQ_ASSIST;
    const SetRec *b = s;
#define LEAST(x, k) ((x)->other && (x)->other < (x)->k ? (x)->other : (x)->k)
    for (const SetRec *q = s + 1; q < sets + nSets && q->day == s->day; q++) {
        if (strcmp(setKey(q), setKey(s))) continue;
        if (m == MEDAL_SECS) { if (LEAST(q, secs) > LEAST(b, secs)) b = q; continue; }
        int r = LEAST(q, reps);
        if (less && r < 3) continue; // con goma, menos de tres no es marca
        if (m == MEDAL_WEIGHT && (less ? q->w < b->w : q->w > b->w) && r > 0) b = q;
        else if (q->w == b->w && r > LEAST(b, reps)) b = q;
    }
#undef LEAST
    return b;
}
bool popFire(const SetRec *const *s, int n, AvWhere w, bool logros) {
    logroSync();
    memset(&pop, 0, sizeof pop);
    pop.w = w;
    for (int i = 0; i < n && pop.nRec < MAXREC; i++) {
        Medal m = s[i] ? setMedal(s[i]) : MEDAL_NONE;
        if (!m || gave(setKey(s[i]), s[i]->day)) continue;
        Rec_ *r = &pop.r[pop.nRec++];
        int was = medalBefore(s[i]), e = exLogroAt(setKey(s[i]));
        ExView v = exLogro(e);
        const SetRec *x = w == AV_SETS ? s[i] : blockBest(s[i], m);
        r->name = exTitle(&v);
        r->kind = m;
        const Exercise *ho = exerciseOf(s[i]);
        bool body = ho ? ho->eq == EQ_BODY : v.card && v.card->eq == EQ_BODY;
        r->less = v.card ? v.card->eq == EQ_ASSIST : ho && ho->eq == EQ_ASSIST;
        int side = x->other && x->other < (m == MEDAL_SECS ? x->secs : x->reps) ? x->other : m == MEDAL_SECS ? x->secs : x->reps; // por lados cuenta el que hizo menos
        char b[24];
        if (m == MEDAL_SECS) amount(x, m, side, r->now, sizeof r->now);
        else { SetRec q = *x; q.reps = side; q.other = 0; fmtMark(&q, r->now, sizeof r->now); }
        if (m == MEDAL_WEIGHT) snprintf(b, sizeof b, "%s%s kg", r->less ? "-" : body && was ? "+" : "", fmtW(was, (char[16]){0})); else amount(x, m, was, b, sizeof b);
        if (m == MEDAL_REPS && x->w) snprintf(r->was, sizeof r->was, T(TX_LG_ANTES_CON), was); else snprintf(r->was, sizeof r->was, T(TX_LG_ANTES), b);
    }
    int total = medalsDay(), before = total - pop.nRec;
    pop.xp = 15 * ((total < 3 ? total : 3) - (before < 0 ? 0 : before < 3 ? before : 3)); // el dia no da mas de tres
    if (logros) pop.nLo = newsList(pop.l, MAXNEW);
    if (!pop.nRec && !pop.nLo) return false;
    pop.mLen = pop.nRec > 1 ? MANY : pop.nRec ? POP : 0;
    pop.lAt = pop.mLen ? pop.mLen - 6 : 0;
    pop.len = pop.nLo ? pop.lAt + (pop.nLo > 1 ? SEVERAL : ONE) : pop.mLen;
    pop.t0 = -1;
    return pop.on = true;
}
bool popOn(void) { return pop.on; }
bool popMedal(void) { return pop.nRec > 0; }
bool popBegun(void) { return pop.len && pop.t0 >= 0; }
static void tell(void) { // ya ha salido: no vuelve
    if (pop.told) return;
    pop.told = true;
    static News n[64];
    int k = logroNews(n, 64);
    logroTold(n, k > 64 ? 64 : k);
}
void popSkip(void) { if (pop.on && pop.nLo) tell(); pop.on = false; }
void popStop(void) { memset(&pop, 0, sizeof pop); }
static void shade(float a) { rect(0, 26, 400, 214, C2D_Color32(40, 16, 20, (int)(110 * clamp01(a)))); }
static void medalDraw(int e, bool stay) {
    const int T_ = pop.mLen, n = pop.nRec;
    const Rec_ *r = pop.r;
    if (!stay && e > T_ + 8) return;
    bool kg = n == 1 && r->kind == MEDAL_WEIGHT, own = stay && n == 1; // own: el nombre ya esta en la cabecera
    float open = back(e / 12.0f) * (1 - ease((e - T_ + 14) / 12.0f)), cy = 118, h = 162 * open;
    char b[64];
    if (e < T_) {
        shade(open);
        if (h > 6) {
            rect(0, cy - h / 2 - 4, 400, h + 8, INK); rect(0, cy - h / 2, 400, h, SUN);
            for (int i = 0; i < 12; i++) { // rayos recortados a la banda
                float a = i * 0.5236f + e * 0.01f, q = a + 0.2618f, ra = fminf(330, h / 2 / fmaxf(0.001f, fabsf(sinf(a)))), rb = fminf(330, h / 2 / fmaxf(0.001f, fabsf(sinf(q))));
                tri(80, cy, 80 + ra * cosf(a), cy + ra * sinf(a), 80 + rb * cosf(q), cy + rb * sinf(q), SUN_HI);
            }
            rect(0, cy - h / 2, 400, 3, WHITE); rect(0, cy + h / 2 - 3, 400, 3, SUN_E);
        }
    }
    float in_ = clamp01((e - 8) / 12.0f), out = ease((e - T_ + 16) / 24.0f), sw = e > 20 ? 0.16f * sinf((e - 20) * 0.12f) * fmaxf(0, 1 - (e - 20) / 70.0f) : 0;
    stars(80, cy, 12, e - 20, 60, 30, 2.6f, 0.62f);
    if (e > 8) img(kg ? MD_KG : MD_REP, 80 + 156 * out, cy + (stay ? 50 - cy : -190) * out - 150 * (1 - drop(in_)), (1 + 0.5f * (1 - in_)) * (1 - 0.66f * out), sw);
    if (e <= 18 || e >= T_ - 14) return;
    float s = 270 * (1 - ease((e - 18) / 14.0f)), s2 = 300 * (1 - ease((e - 24) / 14.0f));
    const float x = 150, mw = 238;
    if (n == 1) {
        text(F28, x + s, cy - (own ? 70 : 78), L, HOT, T(r->less && kg ? TX_LG_MENOS_GOMA : kg ? TX_LG_PESO_MAS : r->kind == MEDAL_SECS ? TX_LG_MAS_SEGS : TX_LG_MAS_REPS));
        if (!own) textFit(F20, x + 1 + s2, cy - 46, L, INK, r->name, mw);
        float bw = textW(F46, r->now), y = own ? cy - 41 : cy - 26;
        if (bw > mw + 6) { text(F28, x + s2, y + 12, L, INK, r->now); bw = mw; } else text(F46, x + s2, y, L, INK, r->now);
        if (!own && bw + 10 + textW(F16, r->was) <= mw) text(F16, x + bw + 10 + s2, cy - 1, L, INK, r->was);
        else textFit(F16, x + 1 + s2, own ? cy + 15 : cy + 26, L, INK, r->was, mw);
    } else {
        snprintf(b, sizeof b, T(TX_LG_RECORDS), n); text(F28, x + s, cy - 78, L, HOT, b);
        int rows = n > 3 ? 2 : n;
        float y = cy - (n == 2 ? 38 : 43), dy = n == 2 ? 36 : 29;
        for (int i = 0; i < rows; i++, y += dy) {
            float k = 300 * (1 - ease((e - 24 - i * 7) / 14.0f));
            if (i) rect(x + k, y - 1, mw, 1, SUN_E);
            text(F20, x + mw + k, y + 2, R, INK, r[i].now);
            textFit(F16, x + k, y - 1, L, INK, r[i].name, mw - textW(F20, r[i].now) - 10);
            textFit(F13, x + k, y + 13, L, INK, r[i].was, mw - textW(F20, r[i].now) - 10);
        }
        if (n > rows) { rect(x, y - 1, mw, 1, SUN_E); snprintf(b, sizeof b, T(TX_LG_Y_MAS), n - rows); text(F16, x + s2, y + 2, L, HOT, b); }
    }
    if (e > 36) {
        float y = cy + 53;
        int q = 0;
        if (pop.xp) { char v[12]; snprintf(b, sizeof b, T(TX_LG_MAS_XP), mil(v, pop.xp)); q = pill(x, y, INK, SUN_HI, b) + 6; }
        if (pop.w != AV_SETS) pill(x + q, y, WHITE, INK, pop.w == AV_EMOM ? "EMOM" : T(pop.w == AV_CIRC ? TX_LG_W_CIRCUITO : TX_LG_W_ESCALERA));
    }
}
// Un cartel colgado. La insignia llega gris, gira y se enciende. Si caen mas, una tablilla debajo.
static void logroDraw(int e) {
    const int n = pop.nLo, T_ = n > 1 ? SEVERAL : ONE;
    const Lo_ *l = pop.l;
    const int t = l->tier;
    float out = ease((e - T_ + 18) / 18.0f), y = (n > 1 ? 50 : 64) - 150 * (1 - back(e / 16.0f)) - 190 * out, sw = e > 12 ? 5 * sinf((e - 12) * 0.13f) * fmaxf(0, 1 - (e - 12) / 80.0f) : 0, x = 48 + sw;
    char b[32], v[12];
    if (e >= T_) return;
    shade(e / 10.0f * (1 - out));
    for (int i = 0; i < 2; i++) { float a = 90 + i * 220; line(a, -4, a + sw, y + 4, 5, INK); line(a, -4, a + sw, y + 4, 2, SUN_HI); }
    if (n > 1) { // cae un poco despues y se balancea mas
        float d = back((e - 52) / 16.0f), py = y + 92 + 26 * d, s2 = e > 52 ? 4 * sinf((e - 52) * 0.15f) * fmaxf(0, 1 - (e - 52) / 80.0f) : 0;
        int k = n - 1 > 4 ? 4 : n - 1;
        snprintf(b, sizeof b, T(TX_LG_Y_MAS), n - 1);
        float w = 24 + k * 31 + textW(F20, b) + 12, px = 200 - w / 2 + sw + s2;
        if (e > 52) {
            for (int i = 0; i < 2; i++) { float a = i ? px + w - 20 : px + 20; line(a - s2, y + 96, a, py + 4, 5, INK); line(a - s2, y + 96, a, py + 4, 2, SUN_HI); }
            rrect(px - 1, py + 3, w + 4, 42, 13, INK); rrect(px - 3, py - 3, w + 6, 44, 13, INK); rrect(px, py, w, 38, 10, tierC(t)); rrect(px + 4, py + 4, w - 8, 30, 7, WHITE);
            for (int i = 0; i < k; i++) badge(px + 24 + i * 31, py + 19, l[1 + i].tier, l[1 + i].icon, true, false, back((e - 66 - i * 7) / 12.0f));
            text(F20, px + 24 + k * 31 - 9, py + 6, L, INK, b);
        }
    }
    rrect(x - 1, y + 5, 310, 104, 16, INK); rrect(x - 3, y - 3, 310, 106, 16, INK); rrect(x, y, 304, 100, 13, tierC(t)); rrect(x + 5, y + 5, 294, 90, 9, WHITE); rrect(x + 5, y + 5, 90, 90, 9, mix(tierC(t), WHITE, 0.72f));
    for (int i = 0; i < 2; i++) { disc(90 + i * 220 + sw, y + 3, 5, INK); disc(90 + i * 220 + sw, y + 3, 3, SUN); }
    bool on = e >= 34;
    float cx = x + 50, cy = y + 50, z = e < 24 ? 1 : e < 44 ? 0.15f + 0.85f * fabsf(cosf((e - 24) / 20.0f * M_PI)) : 1 + 0.1f * fmaxf(0, 1 - (e - 44) / 10.0f);
    if (on) rays(cx, cy, 10, 43 * ease((e - 34) / 10.0f), e * 0.012f, WHITE);
    C2D_DrawImageAt(C2D_SpriteSheetGetImage(lg, (on ? ON : OFF) + t * 2), cx - 43 * z, cy - 43, 0, NULL, 0.9f * z, 0.9f);
    C2D_DrawImageAt(C2D_SpriteSheetGetImage(lg, IC + l->icon * 2), cx - 23.4f * z, cy - 24, 0, NULL, 0.9f * z, 0.9f);
    stars(cx, cy, 9, e - 34, 56, 26, 1.5f, 1);
    if (n > 1) snprintf(b, sizeof b, T(TX_LG_CONSEGUIDOS), n); else snprintf(b, sizeof b, "%s", T(TX_LG_CONSEGUIDO));
    text(F13, x + 106, y + 7, L, tierC(t), b);
    bool big = textW(F28, l->name) <= 186;
    textFit(big ? F28 : F20, x + 105, big ? y + 19 : y + 25, L, INK, l->name, 186);
    textFit(F13, x + 106, y + 52, L, SOFT, l->what, 186);
    int w = pill(x + 105, y + 72, tierC(t), WHITE, T(TIER + t));
    if (l->xp) { snprintf(b, sizeof b, "+%s", mil(v, l->xp)); text(F16, x + 113 + w, y + 71, L, HOT, b); }
}
void popDraw(bool stay) {
    if (!pop.on && !(stay && pop.len && (pop.t0 >= 0))) return;
    if (tT) return; // espera a que la pantalla este quieta
    if (pop.t0 < 0) pop.t0 = tick;
    int e = tick - pop.t0, k = e - pop.lAt;
    static int rung = -1, hung = -1;
    if (pop.nRec && rung != pop.t0) { rung = pop.t0; musicPrize(J_MEDAL, cfg.sfx / 100.0f); }
    if (pop.nLo && k >= 0 && hung != pop.t0) { hung = pop.t0; tell(); musicPrize(J_TROPHY, cfg.sfx / 100.0f); }
    if (e < pop.len + 30) animate();
    if (e >= pop.len) pop.on = false;
    C2D_ViewReset();
    if (stay && pop.nLo && k > ONE - 4) badge(pop.nRec ? 206 : 236, 52, pop.l->tier, pop.l->icon, true, false, 1.1f * back((e - pop.len + 4) / 14.0f));
    if (pop.nRec) medalDraw(e, stay);
    if (pop.nLo && k >= 0) logroDraw(k);
    bodyView();
}

// ---------- Inicio y Progreso ----------
void lgHomeName(const char *s) { // el tamaño mas grande que cabe junto a la medalla: un renglon, o dos en la letra mediana
    const float w = 138; // hasta el laurel
    if (textW(F46, s) <= w) { text(F46, 25, 48, L, INK, s); return; }
    if (textW(F28, s) <= w) { text(F28, 25, 60, L, INK, s); return; }
    int n = textLines(F20, s, w);
    if (n == 1) { textFit(F20, 25, 64, L, INK, s, w); return; }
    if (n == 2) { textWrap(F20, 25, 53, L, INK, s, w, 21); return; }
    if (textLines(F20, s, 150) == 2) { tk = 0.92f; textWrap(F20, 25, 53, L, INK, s, 150, 21); tk = 1; return; } // por poco: algo mas pequeño, antes que cortarlo
    char a[NAME_LEN];
    snprintf(a, sizeof a, "%s", s); // no cabe ni en dos: el primero por palabras y el segundo, cortado
    int cut = 0;
    for (int i = 1; a[i]; i++) if (a[i] == ' ') { a[i] = 0; if (textW(F20, a) <= w) cut = i; a[i] = ' '; }
    if (!cut) { textFit(F20, 25, 64, L, INK, s, w); return; }
    a[cut] = 0;
    text(F20, 25, 53, L, INK, a);
    textFit(F20, 25, 74, L, INK, a + cut + 1, w);
}
void lgHomeMedal(void) {
    Level l = levelNow();
    medalLv(214, 84, false, &l, l.into / (float)l.need, 1, 1);
}
void lgMini(float cx, float y, const char *key) {
    int i = exLogroAt(key);
    if (i < 0) return;
    ExView v = exLogro(i);
    for (int k = 0; v.days && k < NEXTRA; k++) badge(cx + (k - 2) * 16, y, ETIER[k], EICON + k, v.got[k] >= 0, false, 0.55f);
}

// ---------- Logros ----------
static int tab, fr, fc, ft, es, et, born;       // pestaña; familia, logro y primera fila; ejercicio y primera fila
static int famAt[FAMS], famN[FAMS], nEx_, doneG, doneE;
static short order[MAX_LOGRO_EX];
static void look_(void) {
    logroSync();
    memset(famN, 0, sizeof famN);
    doneG = doneE = nEx_ = 0;
    for (int i = 0; i < nGeneral; i++) { int f = famOf(i); if (!famN[f]++) famAt[f] = i; doneG += generalDay(i) >= 0; }
    for (int i = 0, n = exLogros(); i < n && nEx_ < MAX_LOGRO_EX; i++) { // los que ya no tienen ninguna serie no salen
        ExView v = exLogro(i);
        if (!v.days) continue;
        for (int k = 0; k < NEXTRA; k++) doneE += v.got[k] >= 0;
        int at = nEx_++;
        while (at && exLogro(order[at - 1]).days < v.days) { order[at] = order[at - 1]; at--; }
        order[at] = i;
    }
}
void lgEnter(bool again) {
    look_();
    born = tick;
    if (again) return;
    tab = fr = fc = ft = es = et = 0;
    for (int i = 0; i < nGeneral; i++) if (!famOf(i) && generalDay(i) >= 0) fc = i < famN[0] - 1 ? i + 1 : i; // el que toca ahora
}
static bool counts3(Family f) { return f >= LG_PULLUPS && f <= LG_PRESS; }
void lgTop(void) {
    char a[96], b[64], c[24];
    float t = ease((tick - born) / 40.0f);
    snprintf(b, sizeof b, T(TX_LG_CUENTA), tab == 2 ? doneE : doneG, tab == 2 ? nEx_ * NEXTRA : nGeneral);
    headBar(NULL, T(tab ? TX_LG_TITULO : TX_LG_TU_NIVEL), tab ? b : NULL, 0);
    if (tick - born < 45) animate();
    if (!tab) {
        Level l = levelNow();
        card(12, 32, 250, 176, 10, 4, BOARD, CARD_E);
        medalLv(80, 96, true, &l, l.into / (float)l.need * t, 0.55f + 0.45f * back((tick - born) / 18.0f), 1);
        rankText(44, &l);
        textf(F16, 150, 88, L, HOT, T(TX_LG_NIVEL), l.level);
        text(F16, 150, 112, L, INK, mil(a, l.xp * t)); text(F13, 150, 129, L, SOFT, T(TX_LG_DE_XP));
        mil(a, l.into); textf(F16, 137, 164, C, INK, "%s / %s", a, mil(c, l.need));
        textf(F13, 137, 185, C, INK, T(TX_LG_FALTAN), mil(a, l.need - l.into), l.level + 1);
        coachIn(330, 62, 142);
        text(F13, 200, 217, C, INK, T(TX_LG_NO_BAJAN));
        return;
    }
    if (tab == 1) {
        int i = famAt[fr] + fc, day = generalDay(i), got[NTIER] = {0}, all[NTIER] = {0};
        const General *g = &general[i];
        bool on = day >= 0;
        for (int k = 0; k < nGeneral; k++) { all[general[k].tier]++; got[general[k].tier] += generalDay(k) >= 0; }
        card(12, 32, 374, 146, 10, 4, on ? BOARD : CARD, CARD_E);
        if (on) { rays(72, 100, 10, 56, tick * 0.006f, mix(BOARD, WHITE, 0.4f)); animate(); }
        badge(72, 100, g->tier, famOf(i), on, true, on ? 0.7f + 0.3f * back((tick - born) / 16.0f) : 1);
        if (!on) { disc(103, 130, 13, INK); disc(103, 130, 11, WHITE); disc(103, 130, 9.5f, SOFT); img(IC + LOCK * 2 + 1, 103, 130, 1, 0); }
        const char *name = T(TX_LG_N_01 + i);
        bool big = textW(F28, name) <= 246;
        textFit(big ? F28 : F20, 130, big ? 36 : 42, L, INK, name, 246);
        int w = pill(130, 73, tierC(g->tier), WHITE, T(TIER + g->tier));
        if (g->f == LG_GAMES) text(F13, 138 + w, 73, L, HOT, T(TX_LG_SIN_XP)); else textf(F13, 138 + w, 73, L, HOT, T(TX_LG_MAS_XP), mil(a, tierXp[g->tier]));
        int rows = textWrap(F16, 130, 93, L, INK, goal(i, a, sizeof a), 246, 17);
        const char *more = on ? T(TX_LG_C_01 + i) : g->f >= LG_BENCH && g->f <= LG_PRESS && weightMissing() ? T(TX_LG_SIN_PESO) : counts3(g->f) ? T(TX_LG_TERCER_DIA) : NULL;
        if (more) textWrap(F13, 130, 96 + rows * 17, L, SOFT, more, 246, 14);
        if (on) {
            int y, m, d;
            static const Text MON[] = {TX_ENE, TX_FEB, TX_MAR_MES, TX_ABR, TX_MAY, TX_JUN, TX_JUL, TX_AGO, TX_SEP, TX_OCT, TX_NOV, TX_DIC};
            disc(139, 159, 8, LEAF); sprite(I_OK, 131, 151);
            civilFromDay(day, &y, &m, &d);
            if (g->f == LG_GAMES) text(F16, 153, 149, L, LEAF_E, T(TX_LG_YA)); else textf(F16, 153, 149, L, LEAF_E, T(TX_LG_EL_DIA), d, T(MON[m - 1]), y);
        } else {
            int have = generalHave(i), of = g->f == LG_FIRST ? 2 : g->n;
            if (have > of) have = of;
            bar(130, 153, 150, 12, have / (float)of * t, SKY);
            if (g->f == LG_PLANK) snprintf(b, sizeof b, "%d:%02d / %d:%02d", have / 60, have % 60, of / 60, of % 60);
            else if (g->f >= LG_BENCH && g->f <= LG_PRESS) { cent(a, have); snprintf(b, sizeof b, "%s / %s", a, cent(c, of)); }
            else { mil(a, have); snprintf(b, sizeof b, "%s / %s", a, mil(c, of)); }
            text(F16, 376, 149, R, INK, b);
        }
        for (int k = 0; k < NTIER; k++) { float x = 34 + k * 74; badge(x, 198, k, 3, true, false, 1); textf(F16, x + 18, 188, L, INK, "%d/%d", got[k], all[k]); }
        text(F13, 200, 217, C, INK, T(TX_LG_POR_COSTE));
        return;
    }
    if (!nEx_) { card(12, 53, 374, 158, 9, 3, CARD, CARD_E); textWrap(F16, 200, 116, C, SOFT, T(TX_LG_VACIO), 300, 20); return; }
    ExView v = exLogro(order[es]);
    textFit(F20, 200, 23, C, INK, exTitle(&v), 376);
    card(12, 50, 374, 161, 9, 3, CARD, CARD_E);
    for (int k = 0; k < NEXTRA; k++) {
        float y = 52 + k * 31.5f, d = fminf(1, v.days / 10.0f);
        float p = k == LE_FIRST ? v.sets / 2.0f : k == LE_USUAL ? d : k == LE_VETERAN ? v.days / 50.0f : fminf(d, fmaxf(0, v.gain) / (k == LE_STRONGER ? 25.0f : 75.0f));
        bool on = v.got[k] >= 0;
        if (k) rect(24, y - 1, 350, 1, TRACK);
        badge(36, y + 14, ETIER[k], EICON + k, on, false, 1);
        text(F16, 58, y - 1, L, on ? INK : SOFT, T(ENAME + k)); text(F13, 58, y + 14, L, SOFT, T(EWHAT + k));
        char xp[12];
        snprintf(xp, sizeof xp, "+%d", v.xp[k]);
        text(F16, 374, on ? y + 5 : y - 1, R, on ? HOT : SOFT, xp);
        if (on) { float c = roundf(374 - textW(F16, xp) - 13); disc(c, y + 15, 7, LEAF); line(c - 3.5f, y + 15, c - 0.8f, y + 17.9f, 2, WHITE); line(c - 0.8f, y + 17.9f, c + 4, y + 12.1f, 2, WHITE); } else bar(304, y + 18, 70, 8, fminf(p, 0.97f) * t, SKY);
    }
    if (v.gain > 0) textf(F13, 200, 217, C, INK, TN(TX_LG_DIAS_MAS, v.days), v.days, v.gain); else textf(F13, 200, 217, C, INK, TN(TX_LG_DIAS_SOLO, v.days), v.days);
}
static void scrollBar(int top, int n, int vis) {
    if (n <= vis) return;
    rrect(308, 34, 5, 172, 2.5f, TRACK);
    rrect(308, 34 + 172.0f * top / n, 5, 172.0f * vis / n, 2.5f, SUN_E);
}
static void tabLevel(void) {
    static const Text W[] = {TX_LG_V_ENTRENAR, TX_LG_V_RECORDS, TX_LG_V_GENERALES, TX_LG_V_EJERCICIO};
    char b[64], a[16];
    Level l = levelNow();
    int v[4] = {xpOf(0) + xpOf(1), xpOf(2), xpOf(3), xpOf(4)}, most = 1;
    card(8, 33, 300, 72, 9, 3, BOARD, CARD_E);
    rrect(14, 49, 288, 4, 2, TRACK);
    for (int i = 0; i < 10; i++) {
        float x = 14 + 28.8f * (i + 0.5f);
        if (i == l.rank) { disc(x, 51, 18, INK); disc(x, 51, 16, pulse(SUN, SUN_HI)); }
        C2D_ImageTint ti;
        C2D_PlainImageTint(&ti, TRACK, i > l.rank ? 0.68f : 0);
        C2D_DrawImageAtRotated(C2D_SpriteSheetGetImage(lg, RK + i * 3 + 2), x, 51, 0, 0, &ti, 0.993f, 0.993f);
    }
    if (l.rank == 9 && l.step == 2) textFit(F16, 20, 83, L, INK, T(TX_LG_RANGO_TOPE), 180);
    else {
        Level q = l.step < 2 ? (Level){.rank = l.rank, .step = l.step + 1} : (Level){.rank = l.rank + 1};
        snprintf(b, sizeof b, T(TX_LG_EN_EL_NIVEL), T(TX_LG_K_01 + q.rank), (const char *[]){"I", "II", "III"}[q.step], rankFrom(q.rank, q.step));
        text(F13, 20, 69, L, SOFT, T(TX_LG_LO_SIGUIENTE));
        bool wide = textW(F16, b) > (l.rank < 9 ? 180 : 276);
        textFit(wide ? F13 : F16, 20, wide ? 85 : 83, L, INK, b, l.rank < 9 ? 180 : 276);
        if (l.rank < 9) { text(F13, 298, 69, R, SOFT, T(TX_LG_PROXIMO)); textFit(F16, 298, 83, R, INK, T(TX_LG_K_01 + l.rank + 1), 100); }
    }
    card(8, 111, 300, 91, 9, 3, CARD, CARD_E);
    for (int i = 0; i < 4; i++) if (v[i] > most) most = v[i];
    for (int i = 0; i < 4; i++) {
        float y = 113 + i * 22;
        if (i) rect(18, y, 280, 1, TRACK);
        textFit(F16, 20, y + 1, L, INK, T(W[i]), 136); bar(160, y + 8, 84, 7, v[i] / (float)most * ease((tick - born) / 40.0f), plateC((int[]){4, 0, 1, 3}[i]));
        text(F16, 298, y + 1, R, HOT, mil(a, v[i]));
    }
}
LgAct lgBottom(const char *back_) {
    static const Text TB[] = {TX_LG_NIVEL_TAB, TX_LG_GENERALES, TX_LG_POR_EJERCICIO};
    enum { VIS = 5 };
    const int was = tab, w1 = fr, w2 = fc, w3 = es;
    for (int i = 0; i < 3; i++) if (pick(8 + i * 102, 4, 98, tab == i, T(TB[i]))) tab = i;
    if (in.down & KEY_R) tab = (tab + 1) % 3;
    if (in.down & KEY_L) tab = (tab + 2) % 3;
    if (!tab) {
        if (in.down & KEY_RIGHT) tab = 1;
        tabLevel();
    } else if (tab == 1) {
        if (was == 1) {
            if (in.rep & KEY_DOWN && fr < FAMS - 1) fr++;
            if (in.rep & KEY_UP && fr) fr--;
            if (fc >= famN[fr]) fc = famN[fr] - 1;
            if (in.rep & KEY_RIGHT && fc < famN[fr] - 1) fc++;
            if (in.rep & KEY_LEFT && fc) fc--;
        }
        if (fr < ft) ft = fr;
        if (fr > ft + VIS - 1) ft = fr - VIS + 1;
        for (int i = ft; i < ft + VIS; i++) {
            float y = 33 + (i - ft) * 35;
            card(6, y, 296, 32, 7, 2, i == fr ? WHITE : CARD, CARD_E);
            const char *s = T(TX_LG_F_01 + i);
            textWrap(F13, 14, y + (textLines(F13, s, 76) > 1 ? 1.5f : 8), L, INK, s, 76, 13);
            for (int k = 0; k < famN[i]; k++) {
                float x = 109 + k * 29;
                bool sel = i == fr && k == fc;
                if (sel) { rrect(x - 15.5f, y + 0.5f, 31, 31, 8, pulse(HOT, RGB(250, 120, 40))); rrect(x - 13, y + 3, 26, 26, 6, SUN); }
                badge(x, y + 16, general[famAt[i] + k].tier, i, generalDay(famAt[i] + k) >= 0, false, sel ? 1 : 0.93f);
                if (tap(x - 14, y, 29, 34)) { fr = i; fc = k; }
            }
        }
        scrollBar(ft, FAMS, VIS);
    } else if (nEx_) {
        if (was == 2) {
            if (in.rep & KEY_DOWN && es < nEx_ - 1) es++;
            if (in.rep & KEY_UP && es) es--;
            if (in.rep & KEY_RIGHT) es = es + VIS < nEx_ ? es + VIS : nEx_ - 1;
            if (in.rep & KEY_LEFT) es = es > VIS ? es - VIS : 0;
        }
        if (es >= nEx_) es = nEx_ - 1;
        if (es < et) et = es;
        if (es > et + VIS - 1) et = es - VIS + 1;
        for (int i = et; i < et + VIS && i < nEx_; i++) {
            float y = 33 + (i - et) * 35;
            if (i == es) focus(3, y - 3, 303, 39, 9);
            card(6, y, 296, 32, 7, 2, CARD, CARD_E);
            ExView v = exLogro(order[i]);
            const char *s = exTitle(&v);
            int n = textLines(F13, s, 132);
            if (n > 1) text2(F13, 14, y + 1.5f, L, INK, s, 132, 13); else text(F13, 14, y + 8, L, INK, s);
            for (int k = 0; k < NEXTRA; k++) badge(168 + k * 29, y + 16, ETIER[k], EICON + k, v.got[k] >= 0, false, 0.93f);
            if (tap(6, y, 296, 34)) es = i;
        }
        scrollBar(et, nEx_, VIS);
    }
    if (tab != was) { born = tick; cue(SFX_PAGE, 1); }
    else if (w1 != fr || w2 != fc || w3 != es) { born = tick; cue(in.tap ? SFX_PICK : SFX_MOVE, 1); }
    if (tick - born < 45) animate();
    u32 k = in.down | footer((Hint[]){{"L/R", T(TX_LG_PESTANA), KEY_R}, {"B", back_, KEY_B}}, 2);
    if (!(in.down & KEY_R) && (k & KEY_R)) { tab = (tab + 1) % 3; born = tick; cue(SFX_PAGE, 1); }
    return k & KEY_B ? LG_SALIR : LG_NADA;
}

// ---------- Lo que has ganado ----------
typedef struct { char name[64], what[64]; int xp, kind, tier, icon; } Row; // kind: 0 insignia, 1 medalla
static Row row_[MAXNEW + 4];
static int nRow, wTop, wBorn = -1000, xp0, xpG, upAt = -1000, upLv;
static Level from_;
static void addRow(const char *name, const char *what, int xp, int kind, int tier, int icon) {
    if (nRow == MAXNEW + 4) return;
    Row *r = &row_[nRow++];
    snprintf(r->name, sizeof r->name, "%s", name);
    snprintf(r->what, sizeof r->what, "%s", what);
    r->xp = xp; r->kind = kind; r->tier = tier; r->icon = icon;
}
void wonEnter(void) {
    look_();
    Level l = levelNow();
    char b[64];
    wBorn = tick;
    upAt = -1000;
    nRow = wTop = 0;
    xpG = xpDay();
    xp0 = l.xp - xpG;
    from_ = levelAt(xp0);
    upLv = from_.level;
    int day = nSets ? sets[nSets - 1].day : 0, n = nSets - firstOf(day), recs = medalsDay();
    snprintf(b, sizeof b, TN(TX_LG_G_SERIES, n), n); addRow(b, T(TX_LG_G_SERIES_L), xpDayOf(0), 0, 0, 0);
    if (recs) {
        snprintf(b, sizeof b, TN(TX_LG_G_RECORDS, recs), recs);
        Medal m = MEDAL_NONE;
        for (int i = firstOf(day); i < nSets && !m; i++) m = setMedal(&sets[i]);
        addRow(b, T(TX_LG_G_RECORDS_L), xpDayOf(2), 1, 0, m == MEDAL_WEIGHT ? MD_KG : MD_REP);
    }
    if (xpDayOf(1)) addRow(T(TX_LG_G_SEMANA), T(TX_LG_G_SEMANA_L), xpDayOf(1), 0, 0, 1);
    for (int t = NTIER - 1; t >= 0; t--) { // los logros de hoy, tambien los que ya han salido
        for (int i = 0; i < nGeneral; i++) if (general[i].tier == t && general[i].f != LG_GAMES && generalDay(i) == day) addRow(T(TX_LG_N_01 + i), goal(i, b, sizeof b), tierXp[t], 0, t, famOf(i));
        for (int i = 0; i < nEx_; i++) { ExView v = exLogro(order[i]); for (int k = 0; k < NEXTRA; k++) if (ETIER[k] == t && v.got[k] == day) addRow(T(ENAME + k), exTitle(&v), v.xp[k], 0, t, EICON + k); }
    }
    pop.told = false;
    tell(); // aqui estan todos: ya no hace falta cartel
}
void wonTop(void) {
    char c[16];
    int e = tick - wBorn, v = tick - upAt;
    Level l = levelAt(xp0 + (int)(xpG * ease((e - 40) / 90.0f) + 0.5f));
    if (l.level != upLv) { upLv = l.level; upAt = tick; v = 0; sfxPlay(SFX_EXERCISE, 1); }
    bool up = l.level > from_.level, rk = l.rank > from_.rank, st = rk || l.step != from_.step;
    float u = v / 16.0f, fl = v < 24 ? fabsf(cosf(v / 24.0f * M_PI)) : 1;
    headBar(NULL, T(TX_LG_GANADO), NULL, 0);
    card(12, 32, 250, 176, 10, 4, BOARD, CARD_E);
    if (up) for (int i = 0; i < 12; i++) { float q = i * 0.5236f + tick * 0.008f, r = (rk ? 84 : 72) * ease(u) * 0.72f; tri(80, 92, 80 + r * cosf(q), 92 + r * sinf(q), 80 + r * cosf(q + 0.26f), 92 + r * sinf(q + 0.26f), SUN_HI); }
    Level old = l;
    if (v < 12) { old = levelAt(l.xp - l.into - 1); old.into = old.need; } // a mitad del giro cambia
    medalLv(80, 92, true, &old, old.into / (float)old.need, 0.9f, fl);
    stars(80, 92, 10, v, 60, 30, 1.6f, 0.8f);
    textf(F28, 150, 38, L, HOT, "+%s", mil(c, l.xp - xp0)); text(F13, 150, 66, L, SOFT, T(TX_LG_HOY_XP));
    if (up) { tk = back(u); text(F16, 150, 88, L, LEAF_E, T(rk ? TX_LG_RANGO_NUEVO : st ? TX_LG_MEDALLA_NUEVA : TX_LG_SUBES)); tk = 1; }
    char b[48];
    rankName(&l, b, sizeof b);
    bool two = textW(F20, b) > 106;
    float y = up ? 106 : 96;
    if (two) textWrap(F16, 150, y, L, INK, b, 106, 16); else text(F20, 150, y, L, INK, b);
    textf(F16, 150, y + (two ? 33 : 24), L, INK, T(TX_LG_NIVEL), l.level);
    textf(F16, 137, 176, C, INK, T(TX_LG_FALTAN), mil(c, l.need - l.into), l.level + 1);
    mascotReact(264, 62, true, up ? v : -1);
    if (e < 180 || v < 70) animate();
}
LgAct wonBottom(void) {
    enum { VIS = 3 };
    int e = tick - wBorn, top = wTop;
    card(8, 6, 300, 136, 10, 3, CARD, CARD_E);
    if (in.rep & KEY_DOWN && wTop + VIS < nRow) wTop++;
    if (in.rep & KEY_UP && wTop) wTop--;
    static int py, moved;
    if (in.tap && hit(8, 6, 300, 136)) { py = in.y; moved = 1; tapHit = true; }
    if (!in.touching) moved = 0;
    if (moved && nRow > VIS) { if (in.y - py < -30 && wTop + VIS < nRow) { wTop++; py = in.y; } else if (in.y - py > 30 && wTop) { wTop--; py = in.y; } } // arrastrando la lista
    if (wTop != top) cue(SFX_MOVE, 1);
    for (int i = wTop; i < nRow && i < wTop + VIS; i++) {
        const Row *r = &row_[i];
        int at = i < VIS ? 20 + i * 30 : 0;
        float y = 10 + (i - wTop) * 44, t = back((e - at) / 14.0f);
        if (e < at) break;
        if (i > wTop) rect(18, y, 280, 1, TRACK);
        if (r->kind) img(r->icon, 36, y + 22, 0.33f * t, 0); else badge(36, y + 22, r->tier, r->icon, true, false, t);
        textFit(F20, 60, y + 2, L, INK, r->name, 178); textFit(F13, 60, y + 25, L, SOFT, r->what, 190);
        tk = t; textf(F20, nRow > VIS ? 288 : 296, y + 8, R, HOT, "+%d", r->xp); tk = 1;
    }
    if (nRow > VIS) { rrect(299, 14, 4, 120, 2, TRACK); rrect(299, 14 + 120.0f * wTop / nRow, 4, 120.0f * VIS / nRow, 2, SUN_E); }
    btnKey = KEY_X;
    float o = button(20, 154, 134, 46, 14, plateC(1), plateE(1));
    btnKey = KEY_A;
    float q = button(166, 154, 134, 46, 14, pulse(SUN, SUN_HI), SUN_E);
    keyText(textW(F20, T(TX_LG_TITULO)) > 92 ? F16 : F20, 87 + o, (textW(F20, T(TX_LG_TITULO)) > 92 ? 166 : 163) + o, WHITE, T(TX_LG_TITULO), "X", true); keyText(F20, 233 + q, 163 + q, HOT, T(TX_SIGUIENTE_A), "A", false);
    u32 k = in.down | footer((Hint[]){{"B", T(TX_RESUMEN), KEY_B}}, 1);
    if (k & KEY_B) return LG_ATRAS;
    if ((k & KEY_X) || tap(20, 154, 134, 48)) return LG_LOGROS;
    if ((k & (KEY_A | KEY_START)) || tap(166, 154, 134, 48)) return LG_SEGUIR;
    if (e < 130) animate();
    return LG_NADA;
}

// ---------- Al actualizar: una sola vez, lo que ya se tenia ganado ----------
static int nBorn = -1000, nUp, nRank;
void newEnter(void) { look_(); nBorn = tick; nUp = -1000; nRank = 0; }
void newTop(void) {
    Level f = levelNow();
    int e = tick - nBorn;
    char c[16];
    Level l = levelAt((int)(f.xp * ease((e - 20) / 120.0f) + 0.5f));
    int v;
    if (l.rank * 3 + l.step != nRank) { nRank = l.rank * 3 + l.step; if (tick - nUp > 20) nUp = tick; }
    v = tick - nUp;
    bool end = l.xp == f.xp;
    static int sung;
    if (!e) sung = 0;
    if (end && !sung) { sung = 1; nUp = tick; v = 0; musicPrize(J_TROPHY, cfg.sfx / 100.0f); }
    headBar(NULL, T(TX_LG_NUEVO_TITULO), NULL, 0);
    card(12, 32, 250, 176, 10, 4, BOARD, CARD_E);
    if (end) rays(80, 96, 12, 62 * ease(v / 16.0f), tick * 0.008f, SUN_HI);
    medalLv(80, 96, true, &l, l.into / (float)l.need, 0.55f + 0.45f * back(e / 18.0f), v < 24 ? fabsf(cosf(v / 24.0f * M_PI)) : 1);
    if (end) stars(80, 96, 10, v, 60, 30, 1.6f, 0.8f);
    rankText(44, &l);
    textf(F16, 150, 88, L, HOT, T(TX_LG_NIVEL), l.level);
    text(F16, 150, 112, L, INK, mil(c, l.xp)); text(F13, 150, 129, L, SOFT, T(TX_LG_DE_XP));
    textWrap(F13, 24, 170, L, INK, T(TX_LG_NUEVO_L), 228, 15);
    mascotReact(264, 62, true, end ? v : -1);
    text(F13, 200, 217, C, INK, T(TX_LG_DICE_NUEVO));
    if (e < 220 || v < 70) animate();
}
LgAct newBottom(void) {
    int got[NTIER] = {0}, n[3] = {doneG, doneE, recordsTotal()}, e = tick - nBorn;
    static const Text W[] = {TX_LG_N_GENERALES, TX_LG_N_EJERCICIO, TX_LG_N_RECORDS};
    char c[16];
    card(8, 6, 300, 136, 10, 3, CARD, CARD_E);
    for (int i = 0; i < 3; i++) {
        float x = 58 + i * 100, t = back((e - 30 - i * 25) / 14.0f);
        if (e < 30 + i * 25) break;
        tk = t; text(F28, x, 12, C, HOT, mil(c, n[i])); tk = 1;
        textWrap(F13, x, 46, C, SOFT, T(W[i]), 92, 14);
    }
    rect(18, 82, 280, 1, TRACK);
    for (int k = 0; k < nGeneral; k++) got[general[k].tier] += generalDay(k) >= 0;
    for (int i = 0; i < nEx_; i++) { ExView v = exLogro(order[i]); for (int k = 0; k < NEXTRA; k++) got[ETIER[k]] += v.got[k] >= 0; }
    for (int k = 0; k < NTIER; k++) {
        float x = 42 + k * 58, t = back((e - 110 - k * 12) / 14.0f);
        if (e < 110 + k * 12) break;
        badge(x, 101, k, 3, true, false, t);
        text(F16, x, 117, C, INK, mil(c, got[k]));
    }
    btnKey = KEY_X;
    float o = button(20, 154, 134, 46, 14, plateC(1), plateE(1));
    btnKey = KEY_A;
    float q = button(166, 154, 134, 46, 14, pulse(SUN, SUN_HI), SUN_E);
    bool sm = textW(F20, T(TX_LG_TITULO)) > 92;
    keyText(sm ? F16 : F20, 87 + o, (sm ? 166 : 163) + o, WHITE, T(TX_LG_TITULO), "X", true); keyText(F20, 233 + q, 163 + q, HOT, T(TX_SIGUIENTE_A), "A", false);
    animate();
    if (e < 60) return LG_NADA; // un toque de antes no la cierra sin verla
    if ((in.down & KEY_X) || tap(20, 154, 134, 48)) return LG_LOGROS;
    if ((in.down & (KEY_A | KEY_B | KEY_START)) || tap(166, 154, 134, 48)) return LG_SEGUIR;
    return LG_NADA;
}
bool lgBusy(void) { return tick - wBorn < 200 || tick - upAt < 70 || tick - nBorn < 300; }
