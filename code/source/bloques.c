// El reloj de los bloques de calistenia y los bloques al montar la rutina. Sin nada de la consola.
#include "bloques.h"
#include "copias.h"
#include <stdio.h>
#include <stdlib.h>
#include <string.h>

// ---------- El bloque en marcha ----------
int wkEx(const Work *k, int round) { return round % k->n; }
int wkSet(const Work *k, int round) { return round / k->n + 1; }
int wkLen(const Work *k) { return k->fmt == FM_LADDER ? 0 : k->ex[0].every * 60000; }
bool wkResting(const Work *k) { return k->fmt == FM_LADDER && k->state == WK_PLACE && k->round > k->from; }
static int asked(const Exercise *e, int set) { return set <= e->nPlan ? e->planR[set - 1] : e->repMax; }
static bool sums(const Work *k, int q) { return k->ex[wkEx(k, q)].timed == k->ex[0].timed; } // no se suman segundos con repeticiones: cuenta lo del primero
void wkOpen(Work *k, const Routine *r, int first) {
    memset(k, 0, sizeof *k);
    k->n = blockLen(r, first);
    if (k->n > MAX_GROUP) k->n = MAX_GROUP;
    for (int i = 0; i < k->n; i++) k->ex[i] = r->ex[first + i];
    k->fmt = k->ex[0].fmt;
    bool circ = k->fmt == FM_CIRC;
    k->rounds = circ ? WK_ROUNDS / k->n * k->n : k->ex[0].sets * k->n;
    for (int q = 0; q < k->rounds; q++) k->goal[q] = k->reps[q] = asked(&k->ex[wkEx(k, q)], circ ? 1 : wkSet(k, q));
    for (int q = 0; q < k->rounds && !circ; q++) if (sums(k, q)) k->plan += k->goal[q];
}
int wkLeft(const Work *k, long long now) {
    long long len = k->state == WK_PLACE ? k->wait : k->state == WK_RUN ? wkLen(k) : 0, gone = (k->stop ? k->stop : now) - k->t0;
    return gone < 0 ? len : gone > len ? 0 : len - gone;
}
void wkPlace(Work *k, long long now) { k->state = WK_PLACE; k->wait = PLACE_MS; k->t0 = now; k->stop = 0; k->from = k->round; k->said = 0; }
static void lapsEnd(Work *k) { // la vuelta a medias, por apuntar
    k->laps = k->round / k->n;
    if (k->round + k->n > k->rounds) { k->round -= k->n; k->laps--; }
    for (int i = 0; i < k->n; i++) k->reps[k->round++] = 0;
}
void wkLaps(Work *k, int laps) {
    int part[MAX_GROUP];
    if (k->fmt != FM_CIRC || laps < 0 || (laps + 1) * k->n > k->rounds) return;
    for (int i = 0; i < k->n; i++) part[i] = k->reps[k->laps * k->n + i];
    k->laps = laps;
    for (int q = 0; q < k->rounds; q++) k->reps[q] = k->goal[q];
    for (int i = 0; i < k->n; i++) k->reps[laps * k->n + i] = part[i];
    k->round = (laps + 1) * k->n;
}
bool wkLap(Work *k) {
    if (k->fmt != FM_CIRC || k->state != WK_RUN || k->stop || k->round + 2 * k->n > k->rounds) return false;
    k->round += k->n;
    return true;
}
void wkGo(Work *k, long long now) { if (wkResting(k)) k->ms += k->wait - wkLeft(k, now); k->state = WK_RUN; k->t0 = now; k->stop = 0; k->said = 0; }
int wkTick(Work *k, long long now) {
    int ev = 0;
    if (k->stop || k->state == WK_DONE) return 0;
    if (now < k->t0) k->t0 = now; // se ha atrasado el reloj de la consola
    if (k->state == WK_PLACE && now - k->t0 >= k->wait) { wkGo(k, k->t0 + k->wait); ev |= WE_GO; }
    while (k->fmt != FM_LADDER && k->state == WK_RUN && now - k->t0 >= wkLen(k)) {
        k->t0 += wkLen(k);
        k->ms += wkLen(k);
        k->said = 0;
        if (k->fmt == FM_CIRC) { lapsEnd(k); k->state = WK_DONE; ev = WE_END; }
        else if (++k->round < k->rounds) ev |= WE_GO;
        else { k->state = WK_DONE; ev = WE_END; }
    }
    int left = (wkLeft(k, now) + 999) / 1000;
    if (k->state != WK_DONE && left != k->said) {
        ev |= WE_DRAW;
        if (left && left <= 3 && !(ev & WE_GO)) ev |= WE_COUNT;
        k->said = left;
    }
    return ev;
}
void wkPause(Work *k, long long at) {
    if (k->stop || k->state == WK_DONE) return;
    k->stop = at < k->t0 ? k->t0 : at;
    if (k->state == WK_RUN) k->paused = true;
}
void wkResume(Work *k, long long now) {
    if (!k->stop) return;
    if (k->state == WK_PLACE && !wkResting(k)) k->t0 = now; else k->t0 += now - k->stop;
    k->stop = 0;
    k->said = 0;
}
void wkStop(Work *k, long long now, bool count) {
    if (k->state == WK_DONE) return;
    if (k->state == WK_RUN) {
        k->ms += k->fmt == FM_LADDER ? (int)((k->stop ? k->stop : now) - k->t0) : wkLen(k) - wkLeft(k, now);
        if (k->fmt == FM_CIRC) lapsEnd(k);
        else if (count) k->round++;
    }
    k->stop = 0;
    k->state = WK_DONE;
}
void wkRung(Work *k, long long now, bool ok) {
    if (k->fmt != FM_LADDER || k->state != WK_RUN || k->stop) return;
    int q = k->round;
    if (now > k->t0) k->ms += now - k->t0;
    k->miss[q] = !ok;
    k->reps[q] = k->goal[q] - !ok;
    k->said = 0;
    if (++k->round >= k->rounds) { k->state = WK_DONE; return; }
    k->state = WK_PLACE;
    k->t0 = now;
    k->wait = k->round % k->ex[0].every ? RUNG_MS : cfg.rest * 1000;
}
void wkMiss(Work *k) {
    if (k->fmt != FM_EMOM || k->state != WK_RUN || k->stop) return;
    int q = k->round;
    k->miss[q] = !k->miss[q];
    k->reps[q] = k->miss[q] ? k->goal[q] - (k->ex[wkEx(k, q)].timed ? 5 : 1) : k->goal[q];
    if (k->reps[q] < 0) k->reps[q] = 0;
}
int wkLower(const Work *k) {
    int q = k->round, was = q - k->n;
    if (k->fmt != FM_EMOM || k->state != WK_RUN || was < 0 || q + k->n >= k->rounds || !k->miss[q] || !k->miss[was]) return 0;
    if (k->goal[q + k->n] != k->goal[q]) return 0; // ya se ha bajado, o la rutina pide otras
    return k->goal[q] > 1 ? k->goal[q] - 1 : 0;
}
void wkTake(Work *k) {
    if (!wkLower(k)) return;
    for (int q = k->round + k->n; q < k->rounds; q += k->n) if (k->goal[q] > 1) k->reps[q] = --k->goal[q];
}
int wkDone(const Work *k, int *reps, int *full) {
    *reps = *full = 0;
    if (k->fmt == FM_CIRC) { // full: vueltas enteras
        bool all = k->round > 0;
        for (int q = 0; q < k->round; q++) { if (sums(k, q)) *reps += k->reps[q]; if (q >= k->laps * k->n) all &= k->reps[q] >= k->goal[q]; }
        *full = k->state == WK_DONE ? k->laps + all : k->round / k->n;
        return k->round;
    }
    for (int q = 0; q < k->round; q++) {
        if (sums(k, q)) *reps += k->reps[q];
        *full += k->reps[q] >= asked(&k->ex[wkEx(k, q)], wkSet(k, q)); // lo previsto, aunque se bajara a mitad
    }
    return k->round;
}
void noteAt(const Exercise *e, int done, char *b, size_t n) {
    int lines = 1, at;
    const char *s = e->note;
    for (const char *p = s; *p; p++) lines += *p == '\n';
    at = e->sets ? done * lines / e->sets : 0;
    for (at = at < lines ? at : lines - 1; at; at--) s = strchr(s, '\n') + 1;
    snprintf(b, n, "%.*s", (int)strcspn(s, "\n"), s);
}

// ---------- Montar el dia ----------
int blkCount(const Routine *r) { int n = 0; for (int i = 0; i < r->n; i++) n += !r->ex[i].link; return n; }
int blkAt(const Routine *r, int b) { for (int i = 0; i < r->n; i++) if (!r->ex[i].link && !b--) return i; return r->n; }
int blkOf(const Routine *r, int i) { int b = -1; for (int k = 0; k <= i && k < r->n; k++) b += !r->ex[k].link; return b; }
void blkMove(int b, int d) {
    int a = d < 0 ? b - 1 : b; // los dos vecinos que se cruzan
    if (a < 0 || a + 1 >= blkCount(&ruWork)) return;
    int x = blkAt(&ruWork, a), y = blkAt(&ruWork, a + 1), nx = y - x, ny = blockLen(&ruWork, y);
    Exercise t[MAX_EX];
    memcpy(t, &ruWork.ex[y], ny * sizeof *t);
    memcpy(t + ny, &ruWork.ex[x], nx * sizeof *t);
    memcpy(&ruWork.ex[x], t, (nx + ny) * sizeof *t);
    ruDirty = true;
}
void blkRemove(int b) {
    int i = blkAt(&ruWork, b);
    if (i >= ruWork.n) return;
    for (int n = blockLen(&ruWork, i); n; n--) ruExRemove(i);
}
int blkSecs(const Routine *r, int first) {
    const Exercise *e = &r->ex[first];
    if (e->fmt == FM_EMOM) return e->every * 60 * e->sets * blockLen(r, first);
    if (e->fmt == FM_CIRC) return e->every * 60;
    int secs = 0;
    for (int s = 1; s <= e->sets; s++) {
        int reps = s <= e->nPlan ? e->planR[s - 1] : (e->repMin + e->repMax) / 2;
        bool rung = e->fmt == FM_LADDER && s % e->every; // entre peldaños, 15 s
        secs += (e->timed ? reps : 3 * reps) * (e->sides ? 2 : 1) + (s == e->sets ? 0 : rung ? 15 : cfg.rest) + (e->fmt ? 0 : 15);
    }
    return secs;
}
int blkReps(const Routine *r, int first) {
    int sum = 0;
    for (int i = first, n = blockLen(r, first); n; n--, i++) if (!r->ex[i].timed) for (int s = 1; s <= r->ex[i].sets; s++) sum += asked(&r->ex[i], s);
    return sum;
}
int blocksDone(int day, const Routine *r) {
    int n = 0;
    for (int i = 0, all; i < r->n; i += blockLen(r, i)) {
        all = 1;
        for (int k = i; k < i + blockLen(r, i); k++) all &= setsDone(day, r, &r->ex[k]) >= r->ex[k].sets;
        n += all;
    }
    return n;
}
const Exercise *tryDue(int day, const Routine *r) {
    const Routine *m = factoryDay();
    const Exercise *e = NULL;
    int n = 0;
    if (!m || !r->cali || strcmp(m->name, r->name) || trained(day, r->name)) return NULL;
    for (int i = 0; i < r->n && !e; i++) if (r->ex[i].fmt == FM_LADDER && !r->ex[i].timed) e = &r->ex[i];
    for (int i = 0; e && blockAt(i) && blockAt(i)->day < day; i++) n += !strcmp(blockAt(i)->routine, r->name) && !strcmp(blockAt(i)->code[0] ? blockAt(i)->code : blockAt(i)->ex, exKey(e));
    return e && n % 4 == 3 ? e : NULL;
}
int dayMins(const Routine *r) {
    int secs = 0;
    for (int i = 0; i < r->n; i += blockLen(r, i)) secs += blkSecs(r, i) + (i + blockLen(r, i) < r->n ? cfg.rest : 0);
    return (secs + 30) / 60;
}

// ---------- Los numeros de un bloque ----------
Nums nu;
static Format nuFmt;
bool usesKg(const Exercise *e) { return e->eq != EQ_BODY || (e->nPlan && e->planW[0]); }
static void fill(Exercise *e, int reps, int w) { // todas las vueltas iguales
    e->nPlan = e->sets;
    for (int i = 0; i < e->sets; i++) { e->planR[i] = reps; e->planW[i] = w; }
    e->repMin = e->repMax = reps;
}
static void climb(Exercise *e, int ladders, int rungs, int w) { // 1, 2, 3 y vuelta a empezar
    if (rungs * ladders > MAX_SETS) ladders = MAX_SETS / rungs;
    e->every = rungs;
    e->sets = e->nPlan = ladders * rungs;
    for (int i = 0; i < e->sets; i++) { e->planR[i] = i % rungs + 1; e->planW[i] = w; }
    e->repMin = 1; e->repMax = rungs;
}
int rungsMost(const Exercise *e) {
    const SetRec *best = bestSet(exKey(e), -1);
    int top = best ? best->reps / 2 : 5;
    return top < 2 ? 2 : top > 5 ? 5 : top;
}
static int kg(const Exercise *e) { return e->nPlan ? e->planW[0] : 0; }
int nuRows(NumRow *r) {
    int n = 0;
    if (nu.n && nu.ex[0].fmt == FM_LADDER) {
        r[n++] = (NumRow){NR_LADDERS, 0};
        r[n++] = (NumRow){NR_RUNGS, 0};
        if (usesKg(&nu.ex[0])) r[n++] = (NumRow){NR_KG, 0};
        return n;
    }
    if (!nu.n || nu.ex[0].fmt == FM_EMOM) r[n++] = (NumRow){NR_EVERY, 0};
    r[n++] = (NumRow){NR_TOTAL, 0};
    for (int i = 0; i < nu.n; i++) {
        r[n++] = (NumRow){NR_REPS, i};
        if (usesKg(&nu.ex[i])) r[n++] = (NumRow){NR_KG, i};
    }
    return n;
}
void nuNew(Format f) { memset(&nu, 0, sizeof nu); nu.at = -1; nuFmt = f; }
void nuOpen(int first) {
    memset(&nu, 0, sizeof nu);
    nu.at = first;
    nu.n = blockLen(&ruWork, first);
    memcpy(nu.ex, &ruWork.ex[first], nu.n * sizeof *nu.ex);
    nuFmt = nu.ex[0].fmt;
}
bool nuHas(const Exercise *e) { for (int i = 0; i < nu.n; i++) if (!strcmp(exKey(&nu.ex[i]), exKey(e))) return true; return false; }
bool nuAdd(const Exercise *in) {
    int was = nu.at < 0 ? 0 : blockLen(&ruWork, nu.at);
    if (nu.n == (nuFmt == FM_LADDER ? 1 : MAX_GROUP) || ruWork.n - was + nu.n >= MAX_EX) return false;
    Exercise *e = &nu.ex[nu.n], *p = &nu.ex[0];
    *e = *in;
    e->fmt = nuFmt;
    e->link = nu.n > 0;
    e->every = nu.n ? p->every : nuFmt == FM_CIRC ? 12 : 1;
    e->sets = nu.n ? p->sets : nuFmt == FM_CIRC ? 1 : 10;
    // De entrada, la mitad de lo mejor que ha hecho: se puede repetir cada minuto.
    const SetRec *best = bestSet(exKey(e), -1), *last = lastMark(exKey(e));
    int top = best ? e->timed ? best->secs : best->reps : 0, reps = top > 1 ? top / 2 : e->timed ? 20 : 5, most = e->timed ? 40 : 20;
    if (nuFmt == FM_LADDER) { int up = rungsMost(e); climb(e, 4, best || up < 3 ? up : 3, last ? last->w : barOf(e)); }
    else fill(e, reps > most ? most : reps, last ? last->w : barOf(e));
    nu.n++;
    return true;
}
void nuDrop(int i) {
    if (nu.n < 2) return;
    memmove(&nu.ex[i], &nu.ex[i + 1], (--nu.n - i) * sizeof *nu.ex);
    nu.ex[0].link = false;
}
static int clampI(int v, int lo, int hi) { return v < lo ? lo : v > hi ? hi : v; }
void nuStep(NumRow r, int d) {
    Exercise *p = &nu.ex[0];
    if (p->fmt == FM_LADDER) {
        int rungs = p->every, ladders = p->sets / rungs, w = kg(p);
        if (r.what == NR_LADDERS) ladders = clampI(ladders + d, 1, MAX_SETS / rungs);
        else if (r.what == NR_RUNGS) { if (d < 0 ? rungs > 1 : rungs < rungsMost(p)) rungs += d; }
        else w = clampI(nextWeight(p, w, d), 0, 99900);
        climb(p, ladders, rungs, w);
        return;
    }
    if (p->fmt == FM_CIRC && r.what == NR_TOTAL) { int mins = clampI(p->every + d, 1, 60); for (int i = 0; i < nu.n; i++) nu.ex[i].every = mins; return; }
    if (r.what == NR_EVERY || r.what == NR_TOTAL) {
        int every = p->every, sets = p->sets;
        if (r.what == NR_EVERY) every = clampI(every + d, 1, 3); else sets = clampI(sets + d, 1, MAX_SETS);
        for (int i = 0; i < nu.n; i++) { Exercise *e = &nu.ex[i]; int reps = asked(e, 1), w = kg(e); bool same = e->sets == sets; e->every = every; e->sets = sets; if (!same) fill(e, reps, w); }
        return;
    }
    Exercise *e = &nu.ex[r.i];
    if (r.what == NR_REPS) fill(e, e->timed ? clampI(asked(e, 1) + 5 * d, 5, e->fmt == FM_CIRC ? 300 : e->every * 60) : clampI(asked(e, 1) + d, 1, 99), kg(e));
    else fill(e, asked(e, 1), clampI(nextWeight(e, kg(e), d), 0, 99900));
}
void nuWeight(int i, int w) {
    Exercise *e = &nu.ex[i];
    if (i < 0 || i >= nu.n) return;
    w = clampI(w, 0, 99900);
    if (e->fmt == FM_LADDER) climb(e, e->sets / e->every, e->every, w); else fill(e, asked(e, 1), w);
}
bool nuPut(void) {
    int was = nu.at < 0 ? 0 : blockLen(&ruWork, nu.at), at = nu.at < 0 ? ruWork.n : nu.at;
    if (!nu.n || ruWork.n - was + nu.n > MAX_EX) return false;
    if (was == nu.n && !memcmp(&ruWork.ex[at], nu.ex, nu.n * sizeof *nu.ex)) return true;
    memmove(&ruWork.ex[at + nu.n], &ruWork.ex[at + was], (ruWork.n - at - was) * sizeof(Exercise));
    memcpy(&ruWork.ex[at], nu.ex, nu.n * sizeof *nu.ex);
    int n = ruWork.n - was + nu.n;
    for (int i = n; i < ruWork.n; i++) memset(&ruWork.ex[i], 0, sizeof(Exercise));
    ruWork.n = n;
    ruDirty = true;
    return true;
}
void blkText(const Exercise *ex, int n, char *b, size_t size) {
    const Exercise *e = &ex[0];
    char s[16];
    int reps = asked(e, 1);
    b[0] = 0;
    if (e->fmt == FM_EMOM) {
        int mins = e->every * e->sets * n;
        if (n > 1) snprintf(b, size, T(TX_BK_EMOM_VARIOS), mins, n);
        else if (e->timed) snprintf(b, size, T(TX_BK_EMOM_SEG), mins, fmtSecs(reps, s), e->every);
        else if (e->every == 1) snprintf(b, size, T(TX_BK_EMOM), mins, reps);
        else snprintf(b, size, T(TX_BK_EMOM_CADA), mins, reps, e->every);
    } else if (e->fmt == FM_CIRC) {
        if (n > 1) snprintf(b, size, T(TX_BK_EMOM_VARIOS), e->every, n);
        else if (e->timed) snprintf(b, size, T(TX_BK_CIRC_SEG), e->every, fmtSecs(reps, s));
        else snprintf(b, size, T(TX_BK_CIRC), e->every, reps);
    } else if (e->fmt == FM_LADDER) {
        char up[24] = "1";
        for (int i = 2, z = 1; i <= e->every && z < 20; i++) z += snprintf(up + z, sizeof up - z, "-%d", i);
        int times = e->sets / e->every;
        snprintf(b, size, TN(TX_BK_ESCALERA, times), up, times);
    }
}

// ---------- Como ha ido cada bloque ----------
BlockDone blkDone(int day, const Routine *r, int first) {
    const Exercise *e = &r->ex[first];
    const BlockRec *b = e->fmt ? findBlock(day, r->name, exKey(e)) : NULL;
    BlockDone d = {.secs = e->timed};
    if (b) return (BlockDone){b->full, b->of, b->reps, b->plan, e->timed, true};
    d.of = e->fmt == FM_CIRC ? 0 : e->sets * blockLen(r, first);
    for (int i = first, n = blockLen(r, first); n; n--, i++) for (int s = 1; s <= r->ex[i].sets; s++) {
        SetRec *q = findSet(day, r->name, exKey(&r->ex[i]), s);
        if (e->fmt && e->fmt != FM_CIRC && r->ex[i].timed == e->timed) d.plan += asked(&r->ex[i], s);
        if (!q) continue;
        d.any = true;
        d.done += !e->fmt || e->fmt == FM_CIRC || (q->secs ? q->secs : q->reps) >= asked(&r->ex[i], s); // en un EMOM y en una escalera, solo los que se cumplieron
        if (r->ex[i].timed == e->timed) d.reps += q->secs ? q->secs + q->other : q->reps + q->other;
    }
    return d;
}
int dayPoints(int day, const Routine *r) {
    int sum = 0, n = 0;
    for (int i = 0; i < r->n; i += blockLen(r, i), n++) {
        BlockDone d = blkDone(day, r, i);
        int a = !d.any ? 0 : d.plan ? d.reps * 100 / d.plan : d.of ? d.done * 100 / d.of : 100;
        sum += a > 100 ? 100 : a;
    }
    return n ? (sum + n / 2) / n : 0;
}

// ---------- Dias preparados ----------
// Propuestas sin revisar por un entrenador.
const Text exampleName[NEXAMPLE] = {TX_EJ_PRIMERO, TX_EJ_DOMINADAS, TX_EJ_CIRCUITO}, exampleAbout[NEXAMPLE] = {TX_EJ_PRIMERO_L, TX_EJ_DOMINADAS_L, TX_EJ_CIRCUITO_L};
typedef struct { const char *code; Format fmt; int every, sets, reps; bool link; } Row; // every: como en Exercise. En la escalera, reps no cuenta
static const Row DAYS[NEXAMPLE][6] = {
    {{"CA10", FM_SETS, 0, 3, 15}, {"CA08", FM_EMOM, 1, 5, 5}, {"CO03", FM_EMOM, 1, 5, 6, true}, {"CO07", FM_SETS, 0, 3, 10}, {"CO15", FM_SETS, 0, 3, 20}},
    {{"CA27", FM_SETS, 0, 3, 10}, {"CA01", FM_LADDER, 2, 10, 0}, {"CA06", FM_SETS, 0, 3, 3}, {"CA08", FM_EMOM, 1, 4, 6}, {"CO01", FM_EMOM, 1, 4, 8, true}},
    {{"CA04", FM_SETS, 0, 3, 6}, {"CA08", FM_CIRC, 12, 1, 5}, {"CO01", FM_CIRC, 12, 1, 8, true}, {"CO07", FM_CIRC, 12, 1, 12, true}, {"CO15", FM_SETS, 0, 3, 30}}};
void exampleDay(int i) {
    char name[NAME_LEN + 8];
    snprintf(name, sizeof name, "%s", T(exampleName[i]));
    for (int k = 2; ruTaken(name, -1) && k < 20; k++) snprintf(name, sizeof name, "%s %d", T(exampleName[i]), k);
    ruNew(name);
    ruWork.cali = true;
    for (const Row *q = DAYS[i]; q < DAYS[i] + 6 && q->code; q++) for (int c = 0; c < nCat; c++) {
        if (strcmp(catalog[c].code, q->code)) continue;
        Exercise *e = &ruWork.ex[ruWork.n++];
        *e = ruFromCard(&catalog[c]);
        const SetRec *last = lastMark(exKey(e));
        int w = last ? last->w : 0;
        e->fmt = q->fmt; e->every = q->every; e->link = q->link; e->sets = q->sets;
        e->timed = catalog[c].timed;
        if (q->fmt == FM_LADDER) climb(e, q->sets / q->every, q->every, w);
        else if (q->fmt) fill(e, q->reps, w);
        else e->repMin = e->repMax = q->reps;
        break;
    }
    ruDirty = true;
}
// Un total parecido, con la mitad de su serie mas larga cada vez: asi salen todas.
void toBlocks(const Routine *r, const Routine *model, Routine *out) {
    *out = *r;
    for (int i = 0; i < r->n; i++) {
        Exercise *e = &out->ex[i];
        const Exercise *m = NULL;
        for (int k = 0; k < model->n && !m; k++) if (!strcmp(exKey(&model->ex[k]), exKey(e))) m = &model->ex[k];
        if (!m || !m->fmt || e->fmt || e->timed || e->sides) continue;
        int most = 0, sum = 0, w = 0;
        for (int s = 1; s <= e->sets; s++) { int q = asked(e, s); sum += q; if (q > most) { most = q; w = s <= e->nPlan ? e->planW[s - 1] : 0; } }
        int half = most / 2;
        e->fmt = m->fmt;
        if (e->fmt == FM_LADDER) {
            int rungs = clampI(half, 2, 5), each = rungs * (rungs + 1) / 2;
            climb(e, clampI((sum + each - 1) / each, 1, MAX_SETS / rungs), rungs, w);
        } else {
            if (half < 1) half = 1;
            e->fmt = FM_EMOM;
            e->every = 1;
            e->sets = clampI((sum + half / 2) / half, 1, MAX_SETS);
            fill(e, half, w);
        }
    }
    out->cali = true;
    fixBlocks(out);
}
static Routine list[MAX_ROUTINES];
static int from[MAX_ROUTINES];
static void mine(void) { memcpy(list, routines, sizeof list); for (int i = 0; i < MAX_ROUTINES; i++) from[i] = i; }
const char *giftName(void) {
    const Routine *m = factoryDay();
    return m && plansMine() && !cfg.given && nRoutines < MAX_ROUTINES && routineIndex(m->name) < 0 ? m->name : NULL;
}
int takeGift(bool yes) {
    if (!giftName()) return PUT_FAIL;
    if (!yes) { cfg.given = cfg.tuned = 1; return saveSettings() ? PUT_OK : PUT_LATE; }
    const Routine *m = factoryDay();
    Routine bare = *m;
    for (int i = 0; i < bare.n; i++) bare.ex[i].fmt = FM_SETS;
    mine();
    toBlocks(&bare, m, &list[nRoutines]);
    from[nRoutines] = -1;
    return putRoutines(list, nRoutines + 1, from);
}
const Routine *tuneDay(int today, Routine *after) {
    const Routine *m = factoryDay();
    int i = m && plansMine() && !cfg.tuned ? routineIndex(m->name) : -1;
    // si hoy ya la ha hecho, mañana: ese dia sigue contando como se hizo
    if (i < 0 || routines[i].cali || trained(today, m->name)) return NULL;
    if (after) toBlocks(&routines[i], m, after);
    return &routines[i];
}
int takeTune(int today, bool yes) {
    const Routine *r = tuneDay(today, NULL);
    if (!r) return PUT_FAIL;
    if (yes) {
        char *now = dataText("rutina.txt");
        bool safe = now && copyDated("antes-de-calistenia") == CP_OK && dataSave("rutina-antes-de-calistenia.txt", now);
        free(now);
        if (!safe) return PUT_FAIL;
        mine();
        toBlocks(r, factoryDay(), &list[r - routines]);
        int put = putRoutines(list, nRoutines, from);
        if (put > PUT_LATE) return put;
    }
    cfg.tuned = 1;
    return saveSettings() ? PUT_OK : PUT_LATE;
}
