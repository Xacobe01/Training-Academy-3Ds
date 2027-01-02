#include "semana.h"
#include <stdio.h>
#include <stdlib.h>
#include <string.h>
bool unfinished(const SetRec *s) { const Session *r = runningSession(); return r && r->day == s->day && !strcmp(r->routine, s->routine); }
static int better(const void *a, const void *b) { int x = setScore(*(SetRec *const *)a), y = setScore(*(SetRec *const *)b); return x < y ? -1 : x > y; }
Trend changeOf(const char *key, const char *routine, int from, int to, int weekFrom) {
    Trend c = {.key = key};
    static const SetRec *best[28];
    int n = 0;
    for (int i = firstOf(weekFrom - 28); i < nSets && sets[i].day < to; i++) {
        const SetRec *s = &sets[i];
        if ((s->day >= weekFrom && s->day < from) || strcmp(setKey(s), key) || inBlock(s) || unfinished(s)) continue;
        if (s->day >= from) { if ((!routine || !strcmp(s->routine, routine)) && (!c.now || setScore(s) > setScore(c.now))) c.now = s; }
        else if (n && best[n - 1]->day == s->day) { if (setScore(s) > setScore(best[n - 1])) best[n - 1] = s; }
        else best[n++] = s;
    }
    if (n < 2 || !c.now) return c;
    qsort(best, n, sizeof *best, better);
    c.was = best[(n - 1) / 2]; // la de en medio
    int d = setScore(c.now) - setScore(c.was);
    if (!!c.now->secs != !!c.was->secs) c.was = NULL; else c.sign = d > 0 ? 1 : d < 0 ? -1 : 0;
    return c;
}
static int least(const SetRec *s) { int v = s->secs ? s->secs : s->reps; return s->other && s->other < v ? s->other : v; }
char *changeText(const Trend *c, bool whole, char *b, size_t n) {
    char x[24], y[24];
    b[0] = 0;
    if (!c->was || !c->sign) return b;
    int dw = c->now->w - c->was->w, dr = least(c->now) - least(c->was);
    if (whole && dw && dr) { char p[40], q[40]; snprintf(b, n, T(TX_SE_DE_A), fmtMark(c->was, p, 40), fmtMark(c->now, q, 40)); return b; }
    if (whole) {
        if (c->now->secs) { if (dw) snprintf(b, n, T(TX_SE_DE_A_KG), fmtW(c->was->w, x), fmtW(c->now->w, y)); else snprintf(b, n, T(TX_SE_DE_A), fmtSecs(least(c->was), x), fmtSecs(least(c->now), y)); }
        else if (dw) { char p[32]; snprintf(p, sizeof p, TN(TX_SE_REPS, least(c->now)), least(c->now)); snprintf(x, 24, "%s", fmtW(c->was->w, y)); int k = snprintf(b, n, "%s: ", p); if (k < (int)n) snprintf(b + k, n - k, T(TX_SE_DE_A_KG), x, fmtW(c->now->w, y)); }
        else { int k = c->now->w ? snprintf(b, n, "%s kg: ", fmtW(c->now->w, x)) : 0; if (k < (int)n) snprintf(b + k, n - k, T(TX_SE_DE_A_REPS), least(c->was), least(c->now)); }
        return b;
    }
    bool kilos = dw != 0; // lo que explica el cambio
    const Exercise *e = findExercise(c->key);
    if (dw && dr) kilos = e && e->eq == EQ_ASSIST ? (dw < 0) == (c->sign > 0) : (dw > 0) == (c->sign > 0);
    if (kilos) snprintf(b, n, "%s%s kg", dw > 0 ? "+" : "-", fmtW(abs(dw), x));
    else if (c->now->secs) snprintf(b, n, "%+d s", dr);
    else snprintf(b, n, abs(dr) == 1 ? T(TX_SE_MAS_REP_1) : T(TX_SE_MAS_REP_N), dr);
    return b;
}
static float ratio(const Trend *c) { float a = setScore(c->was), b = setScore(c->now); return a > 0 ? b / a : 1; }
static void rankIn(Trend *l, int n, const Trend *c) { // los tres que mas cambian
    float v = ratio(c) * c->sign;
    int i = n < 3 ? n : 3;
    while (i && ratio(&l[i - 1]) * c->sign < v) i--;
    for (int k = n < 2 ? n : 2; k > i; k--) l[k] = l[k - 1];
    if (i < 3) l[i] = *c;
}
static void muscle(Week *w, int m, int did, int day) {
    int i = 0;
    while (i < w->nMus && w->mus[i] != m) i++;
    if (i == WMUS) return;
    if (i == w->nMus) { w->nMus++; w->mus[i] = m; w->did[i] = w->day[i] = 0; }
    w->did[i] += did;
    w->day[i] += day;
}
void weekOf(int today, Week *w) {
    memset(w, 0, sizeof *w);
    w->from = today - 6;
    w->to = today;
    const char *seen[64];
    int nSeen = 0, last = -1;
    for (int i = firstOf(w->from); i < nSets && sets[i].day <= today; i++) {
        const SetRec *s = &sets[i];
        if (unfinished(s)) continue;
        if (s->day != last) { w->days++; last = s->day; }
        int t = 0;
        while (t < w->nTrain && (w->train[t].day != s->day || strcmp(w->train[t].routine, s->routine))) t++;
        if (t == w->nTrain && t < 14) w->train[w->nTrain++] = (Train){s->routine, s->day};
        if (inBlock(s)) continue;
        w->sets++;
        const Card *c = cardFor(setKey(s));
        muscle(w, c ? c->muscle : -1, 1, 0);
        int k = 0;
        while (k < nSeen && strcmp(seen[k], setKey(s))) k++;
        if (k == nSeen && k < 64) seen[nSeen++] = setKey(s);
    }
    for (int t = 0; t < w->nTrain; t++) { const Session *s = sessionOn(w->train[t].day, w->train[t].routine); if (s && s->secs > 0) w->secs += s->secs; }
    for (int i = 0; i < nSeen; i++) {
        Trend c = changeOf(seen[i], NULL, w->from, today + 1, w->from);
        if (!c.was) continue;
        w->compared = true;
        if (c.sign > 0) rankIn(w->up, w->nUp++, &c); else if (c.sign < 0) rankIn(w->down, w->nDown++, &c);
    }
    bool older = false, now = false; // con los bloques recien estrenados, la media de series engaña
    for (int i = 0; blockAt(i); i++) {
        const BlockRec *b = blockAt(i);
        if (b->day < w->from) { if (b->day < w->from - 21) older = true; continue; }
        SetRec s = {.day = b->day};
        strcpy(s.routine, b->routine);
        if (b->day > today || unfinished(&s)) continue;
        now = true;
        w->blocks++;
        if (b->fmt == FM_EMOM) { w->mins[0] += b->full * b->every; w->mins[1] += b->of * b->every; }
        else if (b->fmt == FM_LADDER) { w->rungs[0] += b->full; w->rungs[1] += b->of; }
        else w->laps += b->full;
    }
    int first = nSets ? w->from - sets[0].day : 0, weeks = first <= 0 ? 0 : first > 21 ? 4 : (first + 6) / 7;
    w->avgDays = w->avgSecs = w->avgSets = -1;
    if (weeks) {
        int days = 0, n = 0, d = -1;
        for (int i = firstOf(w->from - 28); i < nSets && sets[i].day < w->from; i++) { if (sets[i].day != d) { days++; d = sets[i].day; } n += !inBlock(&sets[i]); }
        Totals t = totals(w->from - 28, w->from);
        if (days) {
            w->avgDays = days * 10 / weeks;
            if (t.secs) w->avgSecs = t.secs / weeks;
            if (!now || older) w->avgSets = n * 10 / weeks;
        }
    }
    for (int i = extrasFrom(w->from); i < nExtras && extras[i].day <= today; i++) {
        const Extra *e = &extras[i];
        if (e->total <= 0) continue;
        if (extraWalk(e->code)) w->walk += e->total;
        else if (extraMobility(e->code)) w->mob += e->taps;
        else { const Card *c = cardFor(e->code); if (c) { muscle(w, c->muscle, 0, e->taps); w->touches += e->taps; } }
    }
    for (int i = 1; i < w->nMus; i++) for (int j = i; j && w->did[j] + w->day[j] > w->did[j - 1] + w->day[j - 1]; j--) {
#define SWAP(a) { int t = w->a[j]; w->a[j] = w->a[j - 1]; w->a[j - 1] = t; }
        SWAP(mus) SWAP(did) SWAP(day)
    }
    for (int t = 0; t < w->nTrain; t++) {
        int r = routineIndex(w->train[t].routine);
        const Routine *q = r < 0 ? NULL : planOf(w->train[t].day, r);
        for (int i = 0; q && i < q->n; i++) {
            const Exercise *e = &q->ex[i];
            int done = setsDone(w->train[t].day, q, e);
            if (e->fmt || done >= e->sets) continue;
            if (!w->nPart++) { w->part = exKey(e); w->partDone = done; w->partOf = e->sets; }
        }
    }
    for (int r = 0; r < nRoutines; r++) {
        bool did = false;
        for (int t = 0; t < w->nTrain; t++) did |= !strcmp(w->train[t].routine, routines[r].name);
        if (!did && !w->nOff++) w->off = routines[r].name;
    }
}
int dayRows(const Train *t, int weekFrom, Row *r, int max) {
    int n = 0, ro = routineIndex(t->routine);
    for (int i = 0; blockAt(i) && n < max; i++) {
        const BlockRec *b = blockAt(i);
        if (b->day != t->day || strcmp(b->routine, t->routine)) continue;
        Row q = {.key = b->code[0] ? b->code : b->ex, .block = b, .n = b->full, .of = b->of};
        bool alone = !b->with[0][0];
        q.boxes = b->fmt != FM_CIRC && b->of > 0 && b->of <= 24 && (alone || b->full >= b->of);
        for (int k = 1; alone && q.boxes && k <= b->of; k++) {
            const SetRec *s = findSet(t->day, t->routine, q.key, k);
            int want = b->fmt == FM_LADDER ? (k - 1) % (b->every > 0 ? b->every : 1) + 1 : b->plan / b->of;
            if (!s || s->reps < want) q.bad |= 1u << (k - 1);
        }
        if (alone && q.boxes && __builtin_popcount(q.bad) != b->of - b->full) { q.bad = 0; q.boxes = b->full >= b->of; } // los kilos o las repeticiones cambiaron a mitad: no se inventa cual fallo
        r[n++] = q;
    }
    for (int i = firstOf(t->day); i < nSets && sets[i].day == t->day; i++) {
        const SetRec *s = &sets[i];
        if (strcmp(s->routine, t->routine) || inBlock(s)) continue;
        int k = 0;
        while (k < n && (r[k].block || strcmp(r[k].key, setKey(s)))) k++;
        if (k == max) continue;
        if (k == n) r[n++] = (Row){.key = setKey(s), .c = changeOf(setKey(s), t->routine, t->day, t->day + 1, weekFrom)};
        if (r[k].n < MAX_SETS) r[k].set[r[k].n++] = s;
    }
    const Routine *q = ro < 0 ? NULL : planOf(t->day, ro);
    int at[64]; // en el orden de la rutina; lo que ya no este en ella, detras
    for (int k = 0; k < n && k < 64; k++) {
        at[k] = 1000 + k;
        for (int i = 0; q && i < q->n; i++) if (!strcmp(exKey(&q->ex[i]), r[k].key)) { at[k] = i; if (!r[k].block) r[k].of = r[k].n && r[k].set[0]->set == TRY_SET ? 1 : q->ex[i].sets; }
    }
    for (int i = 1; i < n && i < 64; i++) for (int j = i; j && at[j] < at[j - 1]; j--) { Row w = r[j]; r[j] = r[j - 1]; r[j - 1] = w; int a = at[j]; at[j] = at[j - 1]; at[j - 1] = a; }
    return n;
}
bool dayCali(const Row *r, int n) { for (int i = 0; i < n; i++) if (r[i].block) return true; return false; }
char *hours(int s, char b[24]) { int m = (s + 30) / 60; if (m >= 60) snprintf(b, 24, "%d h %02d", m / 60, m % 60); else snprintf(b, 24, "%d min", m); return b; }
char *weekAvg(const Week *w, int i, char *b, size_t n) { // debajo de los dias, del tiempo y de las series
    char v[24];
    if (i == 2 && w->touches) { snprintf(b, n, T(TX_SE_EN_EL_DIA), w->touches); return b; }
    int a = i == 0 ? w->avgDays : i == 1 ? w->avgSecs : w->avgSets;
    if (a < 0) snprintf(b, n, "%s", T(TX_SE_SIN_MEDIA));
    else snprintf(b, n, T(TX_SE_MEDIA), i == 1 ? hours(a, v) : fmtW(i ? (a + 5) / 10 * 100 : a * 10, v));
    return b;
}
int weekTop(const Week *w, const Trend *o[3]) { // tres en total, y al menos una de cada si las hay
    int up = w->nUp < 3 ? w->nUp : 3, down = w->nDown < 3 ? w->nDown : 3, n = 0;
    if (up + down > 3) { int d = up >= 2 ? 1 : 3 - up; down = d; up = 3 - d; }
    for (int i = 0; i < up; i++) o[n++] = &w->up[i];
    for (int i = 0; i < down; i++) o[n++] = &w->down[i];
    return n;
}
char *weekRest(const Week *w, char *b, size_t n) {
    const Trend *o[3];
    int k = weekTop(w, o), up = w->nUp, down = w->nDown;
    for (int i = 0; i < k; i++) if (o[i]->sign > 0) up--; else down--;
    b[0] = 0;
    if (up && down) snprintf(b, n, T(TX_SE_CAMBIAN_MAS), up + down);
    else if (up) snprintf(b, n, TN(TX_SE_SUBEN_MAS, up), up);
    else if (down) snprintf(b, n, TN(TX_SE_BAJAN_MAS, down), down);
    return b;
}
char *weekMissing(const Week *w, int i, char *b, size_t n) { // dos renglones: lo que quedo a medias y las rutinas que no salieron
    char off[96] = "";
    if (w->nOff == 1) snprintf(off, sizeof off, T(TX_SE_NO_SALIO), w->off); else if (w->nOff) snprintf(off, sizeof off, T(TX_SE_NO_SALIERON), w->nOff);
    b[0] = 0;
    if (i == 0 && w->nPart) { char q[40]; snprintf(q, sizeof q, T(TX_SE_N_DE_SERIES), w->partDone, w->partOf); snprintf(b, n, "%s: %s", keyName(w->part), q); }
    else if (i == (w->nPart > 0) && off[0]) snprintf(b, n, "%s", off);
    else if (i == 1 && w->nPart > 1) snprintf(b, n, TN(TX_SE_A_MEDIAS, w->nPart - 1), w->nPart - 1);
    return b[0] ? b : NULL;
}
char *weekApart(const Week *w, char *b, size_t n) {
    char q[48];
    b[0] = 0;
    if (w->walk) snprintf(b, n, T(TX_SE_CAMINAR), w->walk);
    if (w->mob) { size_t k = strlen(b); snprintf(q, sizeof q, TN(TX_SE_MOVILIDAD, w->mob), w->mob); snprintf(b + k, n - k, "%s%s", k ? " · " : "", q); }
    return b;
}
int cardCut(const Row *r, int n, int i) {
    int k = n - i;
    bool blocks = false;
    for (int j = i; j < n; j++) blocks |= r[j].block != NULL;
    int max = blocks ? CARD_BLOCKS : CARD_ROWS; // las filas de un bloque ocupan el doble
    return k > max ? max : k;
}
