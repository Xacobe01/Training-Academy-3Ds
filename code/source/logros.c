#include "logros.h"
#include <limits.h>
#include <stdio.h>
#include <stdlib.h>
#include <string.h>

enum { XSET = 3, SET_MOST = 20, WEEK_DAYS = 5, XWEEK = 30, XREC = 15, REC_MOST = 3, NEW_MOST = 5, FRONT = 24, MAX_FULL = 64, FULL_GOAL = 10 };
#define DAY_KG 3000000LL // centesimas: 30 toneladas
const int tierXp[NTIER] = {50, 150, 400, 1000, 2500};
const General general[] = {
#define G(f, n, t) {f, n, t, NULL, #f #n}
    G(LG_DAYS, 1, 0), G(LG_DAYS, 10, 0), G(LG_DAYS, 50, 1), G(LG_DAYS, 100, 1), G(LG_DAYS, 250, 2), G(LG_DAYS, 500, 3), G(LG_DAYS, 1000, 4),
    G(LG_WEEKS, 4, 0), G(LG_WEEKS, 12, 1), G(LG_WEEKS, 26, 2), G(LG_WEEKS, 52, 3), G(LG_WEEKS, 104, 4),
    G(LG_TONS, 10, 0), G(LG_TONS, 100, 1), G(LG_TONS, 500, 2), G(LG_TONS, 2000, 3), G(LG_TONS, 5000, 4),
    G(LG_RECORDS, 1, 0), G(LG_RECORDS, 25, 1), G(LG_RECORDS, 100, 2), G(LG_RECORDS, 300, 3),
    G(LG_KINDS, 10, 0), G(LG_KINDS, 30, 1), G(LG_KINDS, 75, 2), G(LG_KINDS, 150, 3),
    G(LG_PULLUPS, 1, 1), G(LG_PULLUPS, 5, 1), G(LG_PULLUPS, 10, 2), G(LG_PULLUPS, 20, 3),
    G(LG_PUSHUPS, 20, 1), G(LG_PUSHUPS, 50, 2),
    G(LG_PLANK, 60, 1), G(LG_PLANK, 180, 2),
    G(LG_BENCH, 75, 1), G(LG_BENCH, 100, 2), G(LG_BENCH, 150, 3),
    G(LG_SQUAT, 100, 1), G(LG_SQUAT, 150, 2), G(LG_SQUAT, 200, 3),
    G(LG_DEAD, 125, 1), G(LG_DEAD, 200, 2), G(LG_DEAD, 250, 3),
    G(LG_PRESS, 150, 1), G(LG_PRESS, 250, 2), G(LG_PRESS, 400, 3),
#undef G
#define F(c, t) {LG_FIRST, 3, t, c, "LG_FIRST" c}
    F("CA25", 2), F("CA09", 3), F("CA17", 3), F("CA20", 3), F("CA30", 4), F("CA37", 4), // a una pierna, muscle up, pino, front lever, planche y bandera
#undef F
    {LG_BACK, 1, 0, NULL, "LG_BACK"}, {LG_EARLY, 1, 0, NULL, "LG_EARLY"}, {LG_LADDER, 1, 0, NULL, "LG_LADDER"},
    {LG_EMOM, 1, 1, NULL, "LG_EMOM"}, {LG_FULL, FULL_GOAL, 1, NULL, "LG_FULL10"}, {LG_GAMES, 1, 2, NULL, "LG_GAMES"},
};
enum { NGEN = sizeof general / sizeof *general };
const int nGeneral = NGEN;
static const struct { int days, xp; } EXTRA[NEXTRA] = {{1, 15}, {10, 40}, {50, 120}, {10, 50}, {10, 150}};
static const int RANK[10][3] = {{1, 2, 4}, {6, 8, 10}, {12, 14, 17}, {20, 23, 26}, {29, 32, 35}, {38, 41, 44}, {47, 50, 54}, {58, 62, 66}, {70, 73, 76}, {80, 90, 100}};

// ---------- Lo que se sabe de cada ejercicio y del total ----------
// En f, las marcas de otros dias que no mejora ninguna otra: con eso basta para saber si una serie es record.
typedef struct {
    char key[NAME_LEN];     // el codigo del catalogo, o el nombre
    const Card *card;
    bool less;              // la goma: menos kilos es mas
    int mult;               // experiencia de sus logros, por 2: 2, 3 o 4
    int days, sets;
    int top, secs;          // mas kilos (con goma, menos) y mas segundos
    struct { int w, r; } f[FRONT];
    int nf;
    int reps, hold, bw;     // las marcas que cuentan para los generales, desde el tercer dia; bw, en milesimas del peso corporal
    int start, nStart, most; // por 3000
    int got[NEXTRA];
    unsigned char shown;    // un bit por cada logro ya enseñado y escrito en la SD
    unsigned char told;     // enseñado, aun sin escribir
} Ex;
typedef struct {
    int xp[5];
    int days, lastDay, week, weekDays, lastWeek, streak, bestStreak, recs, kinds, full;
    long long vol;          // centesimas de kg
    bool back, early, ladder, emom;
    int got[NGEN];
    int block, time;        // por donde van bloques.csv y tiempos.csv
    WeightAt weight;
} Sum;
typedef struct { int ex; Medal kind; int set; } Won; // set: su puesto en sets
static Ex *ex;              // como estaban al empezar el ultimo dia
static int nEx, capEx;
static Sum base, now;       // lo mismo, y con el ultimo dia ya contado
static Ex *day_;            // los ejercicios del ultimo dia, ya con el; day_[dayAt[i]] sustituye a ex[i]
static short *dayAt;
static int nDay, capDay, today_ = -1; // today_: el ultimo dia con series
static Won *won;
static int nWon, capWon;
static short *slot;         // de cada numero de ejercicio de core.c, su puesto en ex
static int nSlot;

// Entrenos con todas las series: el plan de aquel dia no se sabe despues, asi que se apunta al acabar.
typedef struct { int day, sets; } Full; // sets: las que tenia ese dia
static Full full[MAX_FULL];
static int nFull;
static bool gold, goldWas;

static int least(int a, int b) { return b && b < a ? b : a; }
static int score(const Ex *e, const SetRec *s) { // por 3000, para que no haya decimales; 0, no se compara
    if (s->secs) return least(s->secs, s->other) * 3000;
    if (e->less) return 0;
    int r = least(s->reps, s->other);
    return s->w > 0 ? s->w * (30 + r) : r * 3000;
}
static Medal beats(const Ex *e, const SetRec *s) { // frente a los otros dias
    if (!e->days) return MEDAL_NONE;
    if (s->secs) return least(s->secs, s->other) > e->secs ? MEDAL_SECS : MEDAL_NONE;
    int r = least(s->reps, s->other), most = 0;
    bool any = false;
    if (e->less ? s->w < e->top && r >= 3 : s->w > e->top) return r > 0 ? MEDAL_WEIGHT : MEDAL_NONE;
    if (!e->less && s->w * 5LL < e->top * 4LL) return MEDAL_NONE;
    for (int i = 0; i < e->nf; i++) if (e->less ? e->f[i].w <= s->w : e->f[i].w >= s->w) { any = true; if (e->f[i].r > most) most = e->f[i].r; }
    return r > most && (any || !e->less) ? MEDAL_REPS : MEDAL_NONE;
}
static void remember(Ex *e, const SetRec *s, bool first) { // ya como marca de otro dia
    int r = least(s->reps, s->other), secs = least(s->secs, s->other), n = 0;
    if (s->secs) { if (secs > e->secs) e->secs = secs; r = 0; }
    if (first || (e->less ? s->w < e->top : s->w > e->top)) e->top = s->w;
    if (!r) return;
    for (int i = 0; i < e->nf; i++) if ((e->less ? e->f[i].w <= s->w : e->f[i].w >= s->w) && e->f[i].r >= r) return;
    for (int i = 0; i < e->nf; i++) {
        bool worse = (e->less ? e->f[i].w >= s->w : e->f[i].w <= s->w) && e->f[i].r <= r;
        if (!worse && (e->less || e->f[i].w * 5LL >= e->top * 4LL)) e->f[n++] = e->f[i]; // por debajo del 80 % ya no se mira
    }
    if (n == FRONT) { // no se llega nunca con series de verdad: se olvida la de menos repeticiones
        int k = 0;
        for (int i = 1; i < n; i++) if (e->f[i].r < e->f[k].r) k = i;
        e->f[k] = e->f[--n];
    }
    e->f[n].w = s->w; e->f[n++].r = r;
    e->nf = n;
}
static bool grow(void **p, int *cap, int n, size_t size) {
    if (n < *cap) return true;
    int c = *cap ? *cap * 2 : 32;
    while (c <= n) c *= 2;
    void *q = realloc(*p, c * size);
    if (!q) return false;
    *p = q;
    *cap = c;
    return true;
}
static char *seen;          // el archivo, tal cual; NULL si no hay
static bool seenRead, seenOwed; // owed: lo ultimo no se pudo escribir
static char seenDir[sizeof dataDir];
static bool hasLine(const char *l) {
    size_t n = strlen(l);
    for (const char *p = seen; p && (p = strstr(p, l)); p += n) if ((p == seen || p[-1] == '\n') && (p[n] == '\n' || p[n] == '\r' || !p[n])) return true;
    return false;
}
static bool shownG[NGEN], toldG[NGEN], owes;
static void exLine(const Ex *e, int q, char *b, size_t n) { snprintf(b, n, "ejercicio;%s;%d", e->key, q); }
static int exOf(int set) { // el puesto en ex de esa serie; lo crea
    int id = exerciseId(set);
    if (id >= nSlot) {
        int n = exerciseCount() + 32;
        short *p = realloc(slot, n * sizeof *p);
        if (!p) return -1;
        while (nSlot < n) p[nSlot++] = -1;
        slot = p;
    }
    if (slot[id] >= 0) return slot[id];
    const Card *c = cardFor(exerciseKey(id));
    const char *key = c ? c->code : exerciseKey(id);
    for (int i = 0; i < nEx; i++) if (!strcmp(ex[i].key, key)) return slot[id] = i;
    int cap = capEx;
    if (!grow((void **)&ex, &capEx, nEx, sizeof *ex)) return -1;
    if (capEx != cap) {
        short *p = realloc(dayAt, capEx * sizeof *p);
        if (!p) { capEx = cap; return -1; }
        dayAt = p;
    }
    Ex *e = &ex[nEx];
    memset(e, 0, sizeof *e);
    strcpy(e->key, key);
    e->card = c;
    const Exercise *r = c ? NULL : findExercise(key);
    e->less = c ? c->eq == EQ_ASSIST : r && r->eq == EQ_ASSIST;
    e->mult = !c ? 2 : !strcmp(c->level[ES], "Avanzado") ? 4 : !strcmp(c->level[ES], "Medio") ? 3 : 2;
    for (int i = 0; i < NEXTRA; i++) e->got[i] = -1;
    for (int i = 0; seen && i < NEXTRA; i++) {
        char l[NAME_LEN + 24];
        exLine(e, i, l, sizeof l);
        if (hasLine(l)) e->shown |= 1 << i;
    }
    dayAt[nEx] = -1;
    return slot[id] = nEx++;
}
static const Ex *view(int i) { return dayAt[i] >= 0 ? &day_[dayAt[i]] : &ex[i]; }
static const Ex *byCode(const char *code) {
    for (int i = 0; i < nEx; i++) if (!strcmp(ex[i].key, code)) return view(i);
    return NULL;
}
static int exXp(const Ex *e, int which) { // de 5 en 5
    int x = EXTRA[which].xp * e->mult / 2;
    return x / 5 * 5;
}

// ---------- Logros generales ----------
static int have(const Sum *s, int i) {
    static const char *const LIFT[][2] = {{"BA01", "MA01"}, {"BA18"}, {"BA13", "BA14"}, {"MD01"}};
    const General *g = &general[i];
    const Ex *e;
    switch (g->f) {
    case LG_DAYS: return s->days;
    case LG_WEEKS: return s->bestStreak;
    case LG_TONS: return s->vol / 100000;
    case LG_RECORDS: return s->recs;
    case LG_KINDS: return s->kinds;
    case LG_PULLUPS: return (e = byCode("CA01")) ? e->reps : 0;
    case LG_PUSHUPS: return (e = byCode("CO01")) ? e->reps : 0;
    case LG_PLANK: return (e = byCode("CO15")) ? e->hold : 0;
    case LG_BENCH: case LG_SQUAT: case LG_DEAD: case LG_PRESS: {
        int most = 0;
        for (int k = 0; k < 2; k++) if (LIFT[g->f - LG_BENCH][k] && (e = byCode(LIFT[g->f - LG_BENCH][k])) && e->bw > most) most = e->bw;
        return most / 10;
    }
    case LG_FIRST: return (e = byCode(g->code)) ? e->days : 0;
    case LG_BACK: return s->back;
    case LG_EARLY: return s->early;
    case LG_LADDER: return s->ladder;
    case LG_EMOM: return s->emom;
    case LG_FULL: return s->full;
    case LG_GAMES: return gold;
    default: return 0;
    }
}
static bool reached(const Sum *s, int i) { int v = have(s, i); return v >= (general[i].f == LG_FIRST ? 2 : general[i].n); }

// ---------- Un dia ----------
// Cuenta las series de from a to, que son de un mismo dia, sobre base y ex. El resultado queda en now y day_.
static bool countDay(int from, int to) {
    int d = sets[from].day, fresh = 0, week = weekStart(d);
    now = base;
    Sum *s = &now;
    for (int i = 0; i < nDay; i++) dayAt[exLogroAt(day_[i].key)] = -1;
    nDay = nWon = 0;
    if (week != s->week) { s->week = week; s->weekDays = 0; }
    s->back |= s->days && d - s->lastDay >= 21;
    s->lastDay = d;
    s->days++;
    if (++s->weekDays == 2) {
        s->streak = s->lastWeek == week - 7 ? s->streak + 1 : 1;
        if (s->streak > s->bestStreak) s->bestStreak = s->streak;
        s->lastWeek = week;
        s->xp[1] += XWEEK;
    }
    if (s->weekDays <= WEEK_DAYS) s->xp[0] += XSET * (to - from < SET_MOST ? to - from : SET_MOST);
    int kg = weightOn(&s->weight, d);
    long long vol = 0;
    for (int i = from; i < to; i++) {
        const SetRec *r = &sets[i];
        int k = exOf(i);
        if (k < 0 || !grow((void **)&day_, &capDay, nDay, sizeof *day_)) return false;
        if (dayAt[k] < 0) { dayAt[k] = nDay; day_[nDay++] = ex[k]; }
        Ex *e = &day_[dayAt[k]];
        int reps = least(r->reps, r->other);
        e->sets++;
        if (!e->less && !r->secs && vol < DAY_KG) vol += (long long)r->w * (r->reps + r->other); // other: el otro lado, si se ha apuntado aparte
        if (ex[k].days < 2) continue; // las marcas cuentan desde el tercer dia con ese ejercicio
        if (r->secs) { int t = least(r->secs, r->other); if (t > e->hold) e->hold = t; continue; }
        if (reps > e->reps) e->reps = reps;
        if (!e->less && reps && kg > 0) { int q = (long long)r->w * 1000 / kg; if (q > e->bw) e->bw = q; }
    }
    s->vol += vol;
    int recs = 0;
    for (int n = 0; n < nDay; n++) { // en el orden en que se hicieron
        Ex *e = &day_[n];
        const Ex *was = NULL;
        int best = 0, at = -1;
        for (int i = from; i < to; i++) {
            int k = slot[exerciseId(i)];
            if (dayAt[k] != n) continue;
            was = &ex[k];
            at = k;
            int v = score(e, &sets[i]);
            if (v > best) best = v;
        }
        Medal m = MEDAL_NONE;
        for (int i = from; i < to && !m; i++) if (slot[exerciseId(i)] == at && (m = beats(was, &sets[i]))) {
            if (!grow((void **)&won, &capWon, nWon, sizeof *won)) return false;
            won[nWon++] = (Won){at, m, i};
            recs++;
        }
        for (int i = from, first = !was->days; i < to; i++) if (slot[exerciseId(i)] == at) { remember(e, &sets[i], first); first = false; }
        e->days++;
        if (e->days == 2) s->kinds++;
        if (best) {
            if (e->nStart < 3) { e->nStart++; if (best > e->start) e->start = best; }
            if (best > e->most) e->most = best;
        }
        for (int q = 0; q < NEXTRA; q++) {
            if (e->got[q] >= 0) continue;
            bool ok = q == LE_FIRST ? e->sets >= 2 && fresh < NEW_MOST : e->days >= EXTRA[q].days;
            if (q >= LE_STRONGER) ok &= e->start && e->most * 4LL >= e->start * (q == LE_MUCH ? 7LL : 5LL);
            if (!ok) continue;
            fresh += q == LE_FIRST;
            e->got[q] = d;
            s->xp[4] += exXp(e, q);
        }
    }
    s->recs += recs;
    s->xp[2] += XREC * (recs < REC_MOST ? recs : REC_MOST);
    for (const BlockRec *b; (b = blockAt(s->block)) && b->day <= d; s->block++) {
        bool whole = b->of > 0 && b->full >= b->of;
        if (b->day == d && whole) { s->ladder |= b->fmt == FM_LADDER; s->emom |= b->fmt == FM_EMOM; }
    }
    for (const Session *t; (t = sessionAt(s->time)) && t->day <= d; s->time++) s->early |= t->day == d && t->start >= 4 * 3600 && t->start < 7 * 3600;
    for (int i = 0; i < nFull; i++) if (full[i].day == d) {
        s->full += to - from >= full[i].sets; // si luego se han borrado series, ya no vale
    }
    for (int i = 0; i < NGEN; i++) if (s->got[i] < 0 && reached(s, i)) {
        s->got[i] = d;
        if (general[i].f != LG_GAMES) s->xp[3] += tierXp[general[i].tier];
    }
    return true;
}
static void keepDay(void) { // ese dia ya no es el ultimo
    for (int i = 0; i < nDay; i++) { int k = exLogroAt(day_[i].key); ex[k] = day_[i]; dayAt[k] = -1; }
    nDay = 0;
    base = now;
}
static void clear(void) {
    nEx = nDay = nWon = 0;
    for (int i = 0; i < nSlot; i++) slot[i] = -1;
    memset(&base, 0, sizeof base);
    base.week = base.lastWeek = INT_MIN / 2;
    for (int i = 0; i < NGEN; i++) base.got[i] = -1;
    now = base;
    today_ = -1;
}

// ---------- Lo ya enseñado ----------
// logros.txt: «nivel;23», «general;LG_DAYS10», «ejercicio;CA01;0» y «completo;2027-01-01;14». Lo que no se entiende se queda.
static void addFull(int day) {
    int n = firstOf(day + 1) - firstOf(day), i = 0;
    while (i < nFull && full[i].day != day) i++;
    if (!n || i == MAX_FULL) return; // con diez basta
    if (i == nFull) nFull++;
    full[i] = (Full){day, n};
    dataTouched(day);
}
static void readSeen(void) {
    free(seen);
    seen = dataText("logros.txt");
    strcpy(seenDir, dataDir);
    seenRead = true;
    seenOwed = owes = false;
    for (int i = 0; i < NGEN; i++) {
        char l[40];
        snprintf(l, sizeof l, "general;%s", general[i].id);
        shownG[i] = hasLine(l);
        toldG[i] = false;
    }
    nFull = 0;
    for (const char *p = seen; p && *p; p += strcspn(p, "\n"), p += *p != 0) {
        int y, m, d, n;
        char l[48];
        if (strncmp(p, "completo;", 9) || nFull == MAX_FULL) continue;
        snprintf(l, sizeof l, "%.*s", (int)strcspn(p, "\r\n"), p); // sscanf mide antes todo el texto
        if (sscanf(l, "completo;%d-%d-%d;%d", &y, &m, &d, &n) == 4) full[nFull++] = (Full){dayFromCivil(y, m, d), n};
    }
    if (!seen) for (int i = 0; i < nSets && nFull < FULL_GOAL;) { // los de antes de la 1.1, con las rutinas de ahora
        const char *r[4];
        int d = sets[i].day, n = dayRoutines(d, r, 4);
        for (int k = 0; k < n && nFull < FULL_GOAL; k++) {
            int q = routineIndex(r[k]);
            if (q >= 0 && routineSetsDone(d, planOf(d, q)) >= plannedSets(planOf(d, q))) { addFull(d); break; }
        }
        i = firstOf(d + 1);
    }
}
void logroGold(bool all) { gold = all; }
int logroNews(News *out, int max) {
    int n = 0;
    for (int i = 0; i < NGEN; i++) {
        if (generalDay(i) < 0 || shownG[i] || toldG[i]) continue;
        if (n < max) out[n] = (News){.general = i};
        n++;
    }
    for (int i = 0; i < nEx; i++) for (int q = 0; q < NEXTRA; q++) {
        const Ex *e = view(i);
        if (e->got[q] < 0 || (e->shown | e->told) >> q & 1) continue;
        if (n < max) { out[n] = (News){.general = -1, .which = q}; strcpy(out[n].key, e->key); }
        n++;
    }
    return n;
}
int levelSeen(void) {
    const char *p = seen && !strncmp(seen, "nivel;", 6) ? seen : seen ? strstr(seen, "\nnivel;") : NULL;
    return p ? atoi(strchr(p, ';') + 1) : 0;
}
bool logroFirst(void) { return !levelSeen() && nSets; }
static void tellEx(int i, int q) { ex[i].told |= 1 << q; if (dayAt[i] >= 0) day_[dayAt[i]].told |= 1 << q; }
void logroTold(const News *n, int k) {
    owes = true;
    for (int i = 0; i < k; i++) {
        int e = n[i].general < 0 ? exLogroAt(n[i].key) : -1;
        if (n[i].general >= 0) toldG[n[i].general] = true; else if (e >= 0) tellEx(e, n[i].which);
    }
}
bool logroOwes(void) { return owes; }
static bool saveSeen(bool all) { // all: tambien lo enseñado; si no, solo los entrenos completos
    size_t cap = (seen ? strlen(seen) : 0) + (size_t)(NGEN + nEx * NEXTRA + nFull + 4) * (NAME_LEN + 32), n = 0;
    char *b = malloc(cap), l[NAME_LEN + 32];
    if (!b) return false;
    int shown = all ? levelNow().level : levelSeen();
    if (shown) n += sprintf(b, "nivel;%d\n", shown);
    for (const char *p = seen; p && *p;) { // lo de antes, menos lo que se vuelve a escribir
        size_t z = strcspn(p, "\r\n");
        if (z && strncmp(p, "nivel;", 6) && strncmp(p, "completo;", 9)) { memcpy(b + n, p, z); n += z; b[n++] = '\n'; }
        p += z;
        p += strspn(p, "\r\n");
    }
    for (int i = 0; i < nFull; i++) {
        int y, m, d;
        civilFromDay(full[i].day, &y, &m, &d);
        n += sprintf(b + n, "completo;%04d-%02d-%02d;%d\n", y, m, d, full[i].sets);
    }
    for (int i = 0; all && i < NGEN; i++) {
        snprintf(l, sizeof l, "general;%s", general[i].id);
        if (toldG[i] && !shownG[i]) n += sprintf(b + n, "%s\n", l);
    }
    for (int i = 0; all && i < nEx; i++) for (int q = 0; q < NEXTRA; q++) {
        if (!((view(i)->told & ~view(i)->shown) >> q & 1)) continue;
        exLine(view(i), q, l, sizeof l);
        n += sprintf(b + n, "%s\n", l);
    }
    b[n] = 0;
    for (int i = 0; all && i < NGEN; i++) shownG[i] |= toldG[i];
    for (int i = 0; all && i < nEx; i++) { ex[i].shown |= ex[i].told; if (dayAt[i] >= 0) day_[dayAt[i]].shown |= day_[dayAt[i]].told; }
    if (all) owes = false;
    if (!seenOwed && (seen ? !strcmp(seen, b) : !n)) { free(b); return true; }
    bool ok = dataSave("logros.txt", b);
    seenOwed = !ok;
    free(seen); // aunque no se haya podido guardar: en esta sesion no se repite
    seen = b;
    return ok;
}

bool logroKeep(void) { return saveSeen(true); }
bool logroSeen(void) {
    for (int i = 0; i < NGEN; i++) toldG[i] |= generalDay(i) >= 0;
    for (int i = 0; i < nEx; i++) for (int q = 0; q < NEXTRA; q++) if (view(i)->got[q] >= 0) tellEx(i, q);
    return saveSeen(true);
}
bool logroFull(int day) {
    logroSync(); // por si aun no se ha leido logros.txt
    addFull(day);
    return saveSeen(false);
}

// ---------- Ponerse al dia ----------
bool logroSync(void) {
    int from = dataChanged();
    bool other = !seenRead || strcmp(seenDir, dataDir), games = gold != goldWas;
    goldWas = gold;
    if (from == INT_MAX && !other) return games;
    if (other || !from) readSeen();
    dataChanged(); // leerlo puede apuntar entrenos completos
    if (other || from < today_ || today_ < 0) { clear(); from = 0; base.weight = weightStart(); }
    int i = today_ >= 0 ? firstOf(today_) : 0;
    if (today_ >= 0 && (i == nSets || sets[i].day != today_)) { // ya no queda nada del ultimo dia: el ultimo es otro
        clear();
        base.weight = weightStart();
        i = 0;
    }
    bool ok = true;
    while (ok && i < nSets) {
        int to = i + 1;
        while (to < nSets && sets[to].day == sets[i].day) to++;
        if (today_ >= 0 && sets[i].day != today_) keepDay();
        today_ = sets[i].day;
        ok = countDay(i, to);
        i = to;
    }
    if (!ok) clear(); // sin memoria: mejor nada que cifras a medias
    return true;
}

// ---------- Lo que preguntan las pantallas ----------
Level levelAt(int xp) {
    Level l = {.xp = xp, .level = 1, .into = xp, .need = 200};
    while (l.into >= l.need) { l.into -= l.need; l.level++; l.need += 50; }
    for (int i = 0; i < 30; i++) if (RANK[i / 3][i % 3] <= l.level) { l.rank = i / 3; l.step = i % 3; }
    return l;
}
static int sumXp(const Sum *s) { int n = 0; for (int i = 0; i < 5; i++) n += s->xp[i]; return n; }
Level levelNow(void) { return levelAt(sumXp(&now)); }
int rankFrom(int rank, int step) { return RANK[rank][step]; }
int xpOf(int kind) { return now.xp[kind]; }
int xpDay(void) { return sumXp(&now) - sumXp(&base); }
int xpDayOf(int kind) { return now.xp[kind] - base.xp[kind]; }
int recordsTotal(void) { return now.recs; }
int generalDay(int i) { return general[i].f == LG_GAMES ? (gold ? 0 : -1) : now.got[i]; }
int generalHave(int i) { return have(&now, i); }
bool weightMissing(void) { return now.weight.kg <= 0; }
int exLogros(void) { return nEx; }
int exLogroAt(const char *key) {
    const Card *c = cardFor(key);
    if (c) key = c->code;
    for (int i = 0; i < nEx; i++) if (!strcmp(ex[i].key, key)) return i;
    return -1;
}
ExView exLogro(int i) {
    const Ex *e = view(i);
    ExView v = {.key = e->key, .card = e->card, .days = e->days, .sets = e->sets, .gain = e->start ? (int)(e->most * 100LL / e->start) - 100 : 0};
    for (int q = 0; q < NEXTRA; q++) { v.got[q] = e->got[q]; v.xp[q] = exXp(e, q); }
    return v;
}
Medal setMedal(const SetRec *s) {
    if (s < sets || s >= sets + nSets || s->day != today_) return MEDAL_NONE;
    for (int i = 0; i < nWon; i++) if (won[i].set == s - sets) return won[i].kind;
    return MEDAL_NONE;
}
int medalsDay(void) { return nWon; }
const SetRec *exMedal(const char *key) {
    int i = exLogroAt(key);
    for (int k = 0; i >= 0 && k < nWon; k++) if (won[k].ex == i) return &sets[won[k].set];
    return NULL;
}
int medalBefore(const SetRec *s) {
    Medal m = setMedal(s);
    const Ex *e = m ? &ex[slot[exerciseId(s - sets)]] : NULL;
    int most = 0;
    if (!m) return 0;
    if (m == MEDAL_SECS) return e->secs;
    if (m == MEDAL_WEIGHT) return e->top;
    for (int i = 0; i < e->nf; i++) if ((e->less ? e->f[i].w <= s->w : e->f[i].w >= s->w) && e->f[i].r > most) most = e->f[i].r;
    return most;
}
int bigJump(const SetRec *s) { // solo los kilos: mas repeticiones o mas segundos no son un error al escribir
    int i = exLogroAt(setKey(s)), body = 0;
    if (i < 0) return 0;
    const Ex *e = s->day == today_ ? &ex[i] : view(i); // frente a los otros dias
    if (!e->days || e->less || e->top <= 0) return 0;
    const Exercise *r = exerciseOf(s); // como lo lleva tu rutina: «Gemelo de pie» puede ser en maquina
    if (r ? r->eq == EQ_BODY : e->card && e->card->eq == EQ_BODY) body = now.weight.kg > 0 ? now.weight.kg : 7000; // el lastre, con el cuerpo: de 2,5 a 5 kg no es un salto
    return (s->w + body) * 10LL > (e->top + body) * 13LL ? e->top : 0;
}
