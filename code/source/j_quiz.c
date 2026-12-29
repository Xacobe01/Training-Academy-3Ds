// Preguntas con opciones: El intruso, ¿Quien gasta mas? y ¿Te conoces? Solo cambia quien prepara cada pregunta.
// Como en ¿Verdad o mito?, mientras se lee el porque el reloj no corre.
#include "juego.h"
#include "dib_ejercicios.h"
#include "ejercicios.h"
#include "ui.h"
enum { MAX_ROUNDS = 10, CLOCK = 3600, READ = 480, MINREAD = 25 };
typedef struct {
    char text[160], why[160], opt[4][NAME_LEN + 8];
    const char *code[4]; // para el dibujo; NULL, sin el
    int n, right;        // cuantas opciones y cual es la buena
    float bar[4];        // al contestar, lo que se llena cada una; todo 0, nada
    char val[4][24];     // y lo que se escribe al lado
    const char *id;      // para recordarla; NULL, no se recuerda
} Ask;
extern const Game gameOdd, gameBurn, gameYou;
static bool (*make)(Ask *q);
static Ask q;
static const Game *self;
static int rounds, long_, at, left, total, streak, points, read, sel, said, age, since;

static bool begin(const GameIn *g, const Game *me, int n, bool (*m)(Ask *)) {
    self = me;
    make = m;
    rounds = n;
    at = streak = points = read = sel = age = since = 0;
    total = g->frames;
    long_ = g->exam ? 75 : READ; // en el examen no hay tiempo de leer
    left = CLOCK < total ? CLOCK : total;
    memset(&q, 0, sizeof q);
    return make(&q);
}
static void leave(void) {}
static GameOut result(void) { return (GameOut){points, medalOf(points, 35, 60, 85)}; }
static void answer(int i) {
    said = i;
    bool ok = i == q.right;
    if (ok) { // si todas estan bien, 100
        static const int P10[] = {7, 8, 9, 10, 11}, P8[] = {9, 11, 12, 13, 14};
        points += (rounds == 8 ? P8 : P10)[streak < 4 ? streak : 4];
        if (points > 100 || (at == rounds - 1 && streak == rounds - 1)) points = 100;
        streak++;
    } else streak = 0;
    if (q.id) quizMark(q.id, ok);
    read = long_;
    cue(ok ? SFX_SAVE : SFX_ERROR, 1);
}
static bool two(void) { return q.n == 2; }
static void box(int i, float *x, float *y, float *w, float *h) {
    if (two()) { *x = 10 + i * 154; *y = 30; *w = 146; *h = 150; }
    else { *x = 10; *w = 300; *h = 43; *y = 8 + i * 50; }
}
static bool update(void) {
    if (--total <= 0) return false;
    age++;
    if (read) {
        since++;
        bool go = since > MINREAD && (in.down & (KEY_A | KEY_B) || tap(0, 0, 320, 240));
        read = go ? 0 : read - 1;
        if (read) return true;
        since = age = sel = 0;
        if (++at == rounds || left <= 0) return false;
        memset(&q, 0, sizeof q);
        cue(SFX_PAGE, 1);
        return make(&q);
    }
    if (--left <= 0) return false;
    for (int i = 0; i < q.n; i++) { float x, y, w, h; box(i, &x, &y, &w, &h); if (tap(x, y, w, h)) { sel = i; answer(i); return true; } }
    u32 next = two() ? KEY_RIGHT : KEY_DOWN, prev = two() ? KEY_LEFT : KEY_UP;
    if (in.rep & next) { sel = (sel + 1) % q.n; cue(SFX_MOVE, 1); }
    if (in.rep & prev) { sel = (sel + q.n - 1) % q.n; cue(SFX_MOVE, 1); }
    if (in.down & KEY_A) answer(sel);
    return true;
}
static void top(void) {
    char b[40];
    snprintf(b, sizeof b, T(TX_MJ_RACHA), streak);
    gameHead((left + 59) / 60, T(self->name), streak > 1 ? b : "");
    card(14, 38, 262, 116, 9, 4, BOARD, CARD_E);
    textf(F16, 28, 43, L, HOT, T(long_ < READ ? TX_MJ_PREGUNTA_SOLA : TX_MJ_PREGUNTA), (at < rounds ? at : rounds - 1) + 1, rounds);
    textWrap(F20, 28, 63, L, INK, q.text, 238, 22);
    if (read) {
        bool ok = said == q.right;
        card(14, 163, 262, 72, 9, 4, ok ? CARD : WHITE, ok ? LEAF : HOT);
        text(F16, 26, 165, L, ok ? LEAF_E : HOT, T(ok ? TX_MJ_ACIERTO : TX_MJ_FALLO));
        textWrap(F16, 26, 183, L, INK, q.why, 240, 16);
    }
    mascotReact(268, 64, said == q.right, read ? since : -1);
    animate();
}
static void bottom(void) {
    gameFoot(NULL, NULL);
    for (int i = 0; i < q.n; i++) {
        float x, y, w, h, in_ = back(clamp01((age - i * 4) / 14.0f));
        box(i, &x, &y, &w, &h);
        if (!read) x += (1 - in_) * 330;
        bool good = read && i == q.right, bad = read && i == said && !good;
        if (!read && i == sel) focus(x - 4, y - 4, w + 8, h + 8, 12); // lo elegido, con marco naranja como en las listas
        card(x, y, w, h, 9, 3, good ? LEAF : bad ? HOT : CARD, good ? LEAF_E : bad ? RGB(140, 34, 8) : CARD_E);
        u32 c = good || bad ? WHITE : INK;
        if (two()) {
            int n = textLines(F20, q.opt[i], w - 20);
            textWrap(F20, x + w / 2, y + 44 - n * 12, C, c, q.opt[i], w - 20, 24);
            if (read && q.bar[i] > 0) {
                float k = ease(clamp01(since / 30.0f));
                rrect(x + 14, y + 92, w - 28, 16, 8, good || bad ? mix(good ? LEAF : HOT, INK, 0.3f) : TRACK);
                rrect(x + 14, y + 92, fmaxf(16, (w - 28) * q.bar[i] * k), 16, 8, SUN);
                text(F20, x + w / 2, y + 112, C, c, q.val[i]);
            }
        } else {
            if (q.code[i]) artIcon(q.code[i], x + 6, y - 1);
            textFit(F16, q.code[i] ? x + 58 : x + 16, y + 11, L, c, q.opt[i], q.code[i] ? 230 : 268);
        }
    }
    if (read && two()) keyText(F13, 160, 192, SOFT, T(TX_MJ_SEGUIR_A), "A", false);
}
static void shuffle(Ask *a) { // baraja las opciones; la buena se sigue
    for (int i = a->n - 1; i > 0; i--) {
        int k = gameRnd(i + 1);
        if (k == i) continue;
        char o[NAME_LEN + 8], w[24]; const char *c = a->code[i]; float b = a->bar[i];
        strcpy(o, a->opt[i]); strcpy(a->opt[i], a->opt[k]); strcpy(a->opt[k], o);
        strcpy(w, a->val[i]); strcpy(a->val[i], a->val[k]); strcpy(a->val[k], w);
        a->code[i] = a->code[k]; a->code[k] = c;
        a->bar[i] = a->bar[k]; a->bar[k] = b;
        if (a->right == i) a->right = k; else if (a->right == k) a->right = i;
    }
}

// ---------- El intruso ----------
static bool used[256];
static const Card *byCode(const char *c) { for (int i = 0; i < nCat; i++) if (!strcmp(catalog[i].code, c)) return &catalog[i]; return NULL; }
static bool makeOdd(Ask *a) {
    int lv = at < 4 ? 1 : at < 8 ? 2 : 3, best = -1, low = 1 << 30;
    for (int i = 0; i < nQuestions && i < 256; i++) {
        if (questions[i].kind != Q_ODD || used[i]) continue;
        bool ok;
        int day = quizLast(questions[i].id, &ok), w = abs(questions[i].level - lv) * 10000 + (!day ? 1 : ok ? 2 + (day > gameToday - 7) + (day == gameToday) : day < gameToday ? 0 : 3) * 1000 + gameRnd(1000);
        if (w < low) { low = w; best = i; }
    }
    if (best < 0) return false;
    used[best] = true;
    const Question *s = &questions[best];
    a->id = s->id;
    snprintf(a->text, sizeof a->text, T(TX_MJ_IN_HOY), s->text[lang]);
    snprintf(a->why, sizeof a->why, "%s", s->why[lang]);
    a->n = 4;
    a->right = 3;
    for (int i = 0; i < 4; i++) { const Card *c = byCode(s->opt[i]); a->code[i] = s->opt[i]; snprintf(a->opt[i], sizeof a->opt[i], "%s", c ? c->name[lang] : s->opt[i]); }
    shuffle(a);
    return true;
}
static bool enterOdd(const GameIn *g) { memset(used, 0, sizeof used); return begin(g, &gameOdd, 10, makeOdd); }
const Game gameOdd = {"intruso", TX_MJ_INTRUSO, TX_MJ_INTRUSO_COMO, G_QUIZ, 45, 120, 1, enterOdd, update, top, bottom, result, leave, .part = EP_KNOW, .par = 45};

// ---------- ¿Quien gasta mas? ----------
static bool makeBurn(Ask *a) { // al menos un 25 % de diferencia; cada vez mas parecidas
    float most = at < 3 ? 99 : at < 6 ? 3 : 1.9f;
    bool organ = at % 4 == 3;
    for (int tries = 0; tries < 4000; tries++) {
        int i = gameRnd(nBurns), k = gameRnd(nBurns);
        const Burn *x = &burns[i], *y = &burns[k];
        if (tries > 2000) most = 99;
        if (tries > 3000) memset(used, 0, sizeof used);
        if (x->organ != organ || y->organ != organ || x->x10 * 4 < y->x10 * 5 || (!organ && x->x10 > y->x10 * most) || used[i] || used[k]) continue;
        used[i] = used[k] = !organ;
        a->n = 2;
        for (int o = 0; o < 2; o++) {
            const Burn *z = o ? y : x;
            snprintf(a->opt[o], sizeof a->opt[o], "%s", z->name[lang]);
            a->bar[o] = z->x10 / (float)x->x10;
            char num[12];
            snprintf(num, sizeof num, z->x10 % 10 ? "%d%s%d" : "%d", z->x10 / 10, lang == ES ? "," : ".", z->x10 % 10);
            snprintf(a->val[o], sizeof a->val[o], "%s%s", organ ? "" : "×", num);
        }
        snprintf(a->text, sizeof a->text, "%s", T(organ ? TX_MJ_GA_ORGANO : TX_MJ_GA_ACTIVIDAD));
        snprintf(a->why, sizeof a->why, "%s", T(organ ? TX_MJ_GA_POR_KILO : TX_MJ_GA_VECES));
        shuffle(a);
        return true;
    }
    return false;
}
static bool enterBurn(const GameIn *g) { memset(used, 0, sizeof used); return begin(g, &gameBurn, 10, makeBurn); }
const Game gameBurn = {"gasto", TX_MJ_GASTO, TX_MJ_GASTO_COMO, G_QUIZ, 45, 120, 1, enterBurn, update, top, bottom, result, leave, .part = EP_KNOW, .par = 45};

// ---------- ¿Te conoces? ----------
enum { YOU = 8, KINDS = 12, MANY = 128 };
static int asked[YOU]; // que se ha preguntado: clase * 1000 + ejercicio
static int nAskedYou;
static bool put(Ask *a, const char *s) { // otra opcion, si no esta ya
    if (a->n == 4) return false;
    for (int i = 0; i < a->n; i++) if (!strcmp(a->opt[i], s)) return false;
    snprintf(a->opt[a->n++], sizeof a->opt[0], "%s", s);
    return true;
}
static void number(Ask *a, const char *fmt, int right, int d1, int d2, int low) { // la buena y tres de alrededor
    static const int S[] = {-1, 1, -2, 2, 3, 4};
    char b[48];
    snprintf(b, sizeof b, fmt, right);
    put(a, b);
    for (int from = gameRnd(2), i = 0; i < 6 && a->n < 4; i++) {
        int s = S[i < 4 ? i ^ from : i], v = right + (abs(s) == 1 ? (s < 0 ? -d1 : d1) : abs(s) == 2 ? (s < 0 ? -d2 : d2) : d2 + (s - 2) * d1);
        if (v < low) continue;
        snprintf(b, sizeof b, fmt, v);
        put(a, b);
    }
}
static const SetRec *lastOf(int ex) { for (int i = nSets - 1; i >= 0; i--) if (exerciseId(i) == ex) return &sets[i]; return NULL; }
static const Text YDAYS[] = {TX_LUNES, TX_MARTES, TX_MIERCOLES, TX_JUEVES, TX_VIERNES, TX_SABADO, TX_DOMINGO};
static const Text YMONTHS[] = {TX_ENERO, TX_FEBRERO, TX_MARZO, TX_ABRIL, TX_MAYO, TX_JUNIO, TX_JULIO, TX_AGOSTO, TX_SEPTIEMBRE, TX_OCTUBRE, TX_NOVIEMBRE, TX_DICIEMBRE};
static const char *inMonth(int m) { // dentro de la frase; en español va en minuscula
    static char b[24];
    snprintf(b, sizeof b, "%s", T(YMONTHS[m - 1]));
    if (lang == ES) b[0] |= 32;
    return b;
}
static int monthOfDay(int d) { int y, m, x; civilFromDay(d, &y, &m, &x); return m - 1; }
static int daysOf(int ex) { int n = 0, was = -1; for (int i = 0; i < nSets; i++) if (exerciseId(i) == ex && sets[i].day != was) { was = sets[i].day; n++; } return n; }
static bool isAssist(int ex) { const Exercise *e = findExercise(exerciseKey(ex)); return e && e->eq == EQ_ASSIST; }
static bool ask(Ask *a, int kind, int ex) { // ex: el ejercicio por el que se pregunta, si hace falta
    int last = nSets ? sets[nSets - 1].day : 0;
    const char *key = exerciseKey(ex), *name = keyName(key);
    const SetRec *l = lastOf(ex);
    char b[64], w[24];
    a->n = a->right = 0;
    if (kind == 0) { // kilos de la ultima serie
        if (!l || l->w <= 0 || l->secs) return false;
        snprintf(a->text, sizeof a->text, T(TX_CO_KILOS), name);
        int near[8], n = 0;
        snprintf(b, sizeof b, "%s kg", fmtW(l->w, w)); put(a, b);
        for (int i = nSets - 1; i >= 0 && n < 8; i--) if (exerciseId(i) == ex && sets[i].w > 0 && sets[i].w != l->w) near[n++] = sets[i].w;
        while (n && a->n < 4) { int k = gameRnd(n); snprintf(b, sizeof b, "%s kg", fmtW(near[k], w)); put(a, b); near[k] = near[--n]; }
        for (int i = 1; i < 9 && a->n < 4; i++) { int st = l->w >= 4000 ? 500 : 250, v = l->w + (i % 2 ? 1 : -1) * (i + 1) / 2 * st; if (v > 0) { snprintf(b, sizeof b, "%s kg", fmtW(v, w)); put(a, b); } }
        snprintf(a->why, sizeof a->why, T(TX_CO_FUE), fmtMark(l, b, sizeof b));
    } else if (kind == 1) { // record
        const SetRec *best = NULL;
        for (int i = 0; i < nSets; i++) if (exerciseId(i) == ex && !sets[i].secs && sets[i].reps && (!best || setScore(&sets[i]) > setScore(best))) best = &sets[i];
        if (!best || isAssist(ex)) return false;
        snprintf(a->text, sizeof a->text, T(TX_CO_RECORD), name);
        put(a, fmtMark(best, b, sizeof b));
        for (int t = 0; t < 200 && a->n < 4; t++) { const SetRec *o = &sets[gameRnd(nSets)]; if (!strcmp(o->ex, best->ex) && !o->secs && setScore(o) < setScore(best)) put(a, fmtMark(o, b, sizeof b)); }
        if (a->n < 3) return false;
        int d, m, y; civilFromDay(best->day, &y, &m, &d);
        snprintf(a->why, sizeof a->why, T(TX_CO_FUE_EL), d, inMonth(m));
    } else if (kind == 2) { // que dia se hizo la rutina
        if (!l) return false;
        snprintf(a->text, sizeof a->text, T(TX_CO_DIA), l->routine);
        int day = l->day;
        for (int i = nSets - 1; i >= 0; i--) if (!strcmp(sets[i].routine, l->routine)) { day = sets[i].day; break; }
        put(a, T(YDAYS[weekday(day)]));
        while (a->n < 4) put(a, T(YDAYS[gameRnd(7)]));
        int d, m, y; civilFromDay(day, &y, &m, &d);
        snprintf(a->why, sizeof a->why, T(TX_CO_FUE_EL), d, inMonth(m));
    } else if (kind == 3) { // cuantas repeticiones
        if (!l || !l->reps || l->secs) return false;
        snprintf(a->text, sizeof a->text, T(TX_CO_REPS), name);
        number(a, "%d", l->reps, 2, 4, 1);
        snprintf(a->why, sizeof a->why, T(TX_CO_FUE), fmtMark(l, b, sizeof b));
    } else if (kind == 4) { // cuanto duro
        const Session *k = lastSession(sets[nSets - 1].routine);
        if (!k || k->secs < 600) return false;
        int min = (k->secs + 30) / 60;
        snprintf(a->text, sizeof a->text, "%s", T(TX_CO_DURACION));
        number(a, "%d min", min, 15, 30, 5);
        int d, m, y; civilFromDay(k->day, &y, &m, &d);
        snprintf(a->why, sizeof a->why, T(TX_CO_FUE_EL), d, inMonth(m));
    } else if (kind == 5) { // cuantas series
        int n = 0;
        for (int i = nSets - 1; i >= 0 && sets[i].day == last; i--) n++;
        snprintf(a->text, sizeof a->text, "%s", T(TX_CO_SERIES));
        number(a, "%d", n, 3, 6, 1);
        snprintf(a->why, sizeof a->why, T(TX_CO_TOCO), sets[nSets - 1].routine);
    } else if (kind == 6) { // que rutina
        if (nRoutines < 2) return false;
        snprintf(a->text, sizeof a->text, "%s", T(TX_CO_RUTINA));
        put(a, sets[nSets - 1].routine);
        for (int i = 0, from = gameRnd(nRoutines); i < nRoutines; i++) put(a, routines[(from + i) % nRoutines].name);
        if (a->n < 2) return false;
        int d, m, y; civilFromDay(last, &y, &m, &d);
        snprintf(a->why, sizeof a->why, T(TX_CO_FUE_EL), d, inMonth(m));
    } else if (kind == 7) { // dias de este mes
        int y, m, d, n = 0, was = -1;
        civilFromDay(gameToday, &y, &m, &d);
        for (int i = 0; i < nSets; i++) if (sets[i].day > gameToday - d && sets[i].day <= gameToday && sets[i].day != was) { was = sets[i].day; n++; }
        if (!n) return false;
        snprintf(a->text, sizeof a->text, "%s", T(TX_CO_DIAS_MES));
        number(a, "%d", n, 2, 4, 0);
        snprintf(a->why, sizeof a->why, "%s", T(n > 7 ? TX_CO_BIEN : TX_CO_HAY_SITIO));
    } else if (kind == 8 || kind == 9) { // el de mas peso; el que se ha hecho mas dias
        static int v[MANY];
        int n = exerciseCount() < MANY ? exerciseCount() : MANY, top_ = -1;
        memset(v, 0, sizeof v);
        const Exercise *base = findExercise(key);
        for (int i = 0; i < n; i++) if (kind == 9) v[i] = daysOf(i);
        if (kind == 8) for (int i = 0; i < nSets; i++) { int k = exerciseId(i); const Exercise *e = k < n ? findExercise(sets[i].ex) : NULL; if (e && base && e->eq == base->eq && e->eq != EQ_ASSIST && sets[i].w > v[k]) v[k] = sets[i].w; }
        if (kind == 8) top_ = ex < n && v[ex] ? ex : -1; // se pregunta por uno cualquiera y los otros pesan menos
        else for (int i = 0; i < n; i++) if (top_ < 0 || v[i] > v[top_]) top_ = i;
        if (top_ < 0 || !v[top_]) return false;
        snprintf(a->text, sizeof a->text, "%s", T(kind == 8 ? TX_CO_MAS_PESO : TX_CO_MAS_DIAS));
        put(a, keyName(exerciseKey(top_)));
        for (int t = 0; t < 300 && a->n < 4; t++) { int k = gameRnd(n); if (k != top_ && v[k] && (kind == 8 ? v[k] * 100 <= v[top_] * 85 : v[k] <= v[top_] - 2)) put(a, keyName(exerciseKey(k))); }
        if (a->n < 3) return false;
        if (kind == 8) snprintf(a->why, sizeof a->why, T(TX_CO_FUE), (snprintf(b, sizeof b, "%s kg", fmtW(v[top_], w)), b));
        else snprintf(a->why, sizeof a->why, T(TX_CO_DIAS), v[top_]);
    } else if (kind == 10) { // primer mes
        if (!nSets) return false;
        int m = monthOfDay(sets[0].day);
        snprintf(a->text, sizeof a->text, "%s", T(TX_CO_PRIMER_MES));
        put(a, T(YMONTHS[m]));
        for (int i = 1, from = gameRnd(2); a->n < 4; i++) put(a, T(YMONTHS[(m + (i % 2 == from ? 12 - (i + 1) / 2 : (i + 1) / 2)) % 12]));
        int d, y; civilFromDay(sets[0].day, &y, &m, &d);
        snprintf(a->why, sizeof a->why, T(TX_CO_DESDE), d, inMonth(m), y);
    } else return false;
    return a->n >= 2;
}
static bool makeYou(Ask *a) {
    int n = exerciseCount();
    for (int t = 0; n && t < 400; t++) {
        int kind = gameRnd(KINDS - 1), ex = gameRnd(n);
        bool one = kind == 0 || kind == 1 || kind == 3 || kind == 8, again = false;
        for (int i = 0; i < nAskedYou; i++) again |= asked[i] == kind * 1000 + (one ? ex : 0) || (t < 250 && asked[i] / 1000 == kind);
        if (kind == 2) for (int i = 0; i < nAskedYou; i++) again |= asked[i] / 1000 == 2;
        if (again || !ask(a, kind, ex)) continue;
        if (nAskedYou < YOU) asked[nAskedYou++] = kind * 1000 + (one ? ex : 0);
        shuffle(a);
        return true;
    }
    return false;
}
static bool readyYou(void) { // cinco dias de entreno y algo de variedad
    int days = 0, was = -1;
    for (int i = 0; i < nSets && days < 5; i++) if (sets[i].day != was) { was = sets[i].day; days++; }
    return days >= 5 && exerciseCount() >= 4;
}
static bool enterYou(const GameIn *g) { nAskedYou = 0; return begin(g, &gameYou, YOU, makeYou); }
const Game gameYou = {"conoces", TX_MJ_CONOCES, TX_MJ_CONOCES_COMO, G_QUIZ, 45, 120, 1, enterYou, update, top, bottom, result, leave, readyYou, TX_MJ_CONOCES_AUN};
