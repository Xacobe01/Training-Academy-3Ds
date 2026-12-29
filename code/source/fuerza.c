#include "fuerza.h"
#include <math.h>
#include <stdlib.h>
#include <string.h>

int weightAt(int day) {
    for (int d = 0; d < 3660; d++) for (int s = 0; s < (d ? 2 : 1); s++) {
        Diary y = diaryGet(s ? day + d : day - d);
        if (y.weight > 0) return y.weight;
    }
    return 0;
}
// Lo mismo para dias seguidos, de antiguo a reciente: mira cada dia del diario una sola vez.
typedef struct { int at, before, wBefore, after, wAfter; } Weights;
static int weightNext(Weights *w, int day, int last) {
    if (w->wAfter && w->after <= day) { w->before = w->after; w->wBefore = w->wAfter; }
    for (; w->at <= last && (w->at <= day || w->after < day); w->at++) {
        int kg = diaryGet(w->at).weight;
        if (kg <= 0) continue;
        if (w->at <= day) { w->before = w->at; w->wBefore = kg; }
        w->after = w->at;
        w->wAfter = kg;
    }
    if (!w->wBefore) return w->wAfter;
    return w->after >= day && w->after - day < day - w->before ? w->wAfter : w->wBefore;
}
static int monthStart(int day) { int y, m, d; civilFromDay(day, &y, &m, &d); return day - d + 1; }
static ForceGroup groupOf(const Card *c) {
    static const char *const G[] = {[FG_CHEST] = "Pecho", [FG_BACK] = "Espalda Trapecio Lumbar", [FG_LEGS] = "Cuádriceps Glúteo Femoral Gemelo Aductor", [FG_ARMS] = "Bíceps Tríceps Antebrazo", [FG_SHOULDERS] = "Hombro", [FG_ABS] = "Abdomen"};
    for (int g = 0; c && g < NFG; g++) if (strstr(G[g], muscleName[c->muscle][ES])) return g;
    return NFG; // cuerpo entero, o escrito a mano: cuenta en la linea, pero no en un musculo
}
typedef struct {
    Equip eq;
    ForceGroup group;
    bool skip, longOne;   // longOne: siempre se hace con mas de 12, y se compara consigo mismo
    float drill;          // lo mejor en un EMOM, un circuito o una escalera: puede subir la marca, nunca bajarla
    float now, was;       // la marca de este mes y la ultima, solo de series
    float block, given;   // la mejor en un bloque, y cuanto ha subido ya la linea por los bloques desde la ultima marca
    bool hit;             // este mes mueve su linea
    float line, part;     // lo que valian la linea y su grupo cuando se hizo por ultima vez
    int secs, secsWas;
} Ex;
static int least(int a, int b) { return b && b < a ? b : a; }
// Kilos a una repeticion. Pasando de 12 la formula exagera. Sin peso cuenta tambien el del cuerpo, si esta en el diario.
static float markOf(const SetRec *s, const Ex *e, int body) {
    int reps = least(s->reps, s->other);
    if (reps > 12 && !e->longOne) reps = 12;
    float w = s->w;
    if (e->eq == EQ_BODY) w = body ? body + w : 3000; // sin saber cuanto pesa, solo las repeticiones
    if (e->eq == EQ_ASSIST) w = body > w ? body - w : 0;
    return w * (30 + reps) / 30;
}
static int byPct(const void *a, const void *b) { float x = ((const Change *)a)->pct, y = ((const Change *)b)->pct; return x < y ? 1 : x > y ? -1 : 0; }
static float size(float v) { return v < 0 ? -v : v; }
int forceMonths(int today, ForceMonth *out, int max) {
    int kinds = exerciseCount(), n = 0, i = 0;
    Ex *ex = nSets && kinds ? calloc(kinds, sizeof *ex) : NULL;
    if (!ex) return 0;
    for (int k = 0; k < kinds; k++) {
        const char *key = exerciseKey(k);
        const Exercise *e = findExercise(key);
        Exercise bare = {0};
        if (!e) strcpy(bare.name, key);
        const Card *c = cardOf(e ? e : &bare);
        ex[k] = (Ex){.eq = e ? e->eq : c ? c->eq : EQ_MACHINE, .group = groupOf(c), .longOne = true, .given = 1};
        if (!e && !c) ex[k].skip = true; // ya no esta en la rutina y no se sabe de que es
    }
    bool weighed = weightAt(today) > 0;
    for (int s = 0; s < nSets; s++) if (sets[s].reps && sets[s].reps <= 12) ex[exerciseId(s)].longOne = false;
    float value = 100, part[NFG];
    bool has[NFG] = {0};
    for (int g = 0; g < NFG; g++) part[g] = 100;
    int seen = -1, body = 0;
    Weights weights = {.at = sets[0].day - 3660, .after = -1};
    for (int day = monthStart(sets[0].day); day <= today; day = monthStart(day + 31)) {
        ForceMonth m = {.day = day};
        int end = monthStart(day + 31), common = 0, all = 0, upN = 0, inG[NFG] = {0}, upG[NFG] = {0};
        float sum = 0, sumG[NFG] = {0}, upSum = 0, upSumG[NFG] = {0}; // up: lo que solo se ha hecho en bloques y ha subido
        for (; i < nSets && sets[i].day < end; i++) {
            const SetRec *s = &sets[i];
            Ex *e = &ex[exerciseId(i)];
            if (s->secs) { int t = least(s->secs, s->other); if (t > e->secs) e->secs = t; continue; }
            if (e->skip || !s->reps || (e->eq == EQ_ASSIST && !weighed) || (e->eq != EQ_BODY && !s->w)) continue;
            if (weighed && (e->eq == EQ_BODY || e->eq == EQ_ASSIST) && s->day != seen) body = weightNext(&weights, seen = s->day, today + 3660);
            float v = markOf(s, e, weighed ? body : 0);
            if (inBlock(s)) { if (v > e->drill) e->drill = v; } else if (v > e->now) e->now = v;
        }
        Change best[3];
        for (int k = 0; k < kinds; k++) {
            Ex *e = &ex[k];
            if (e->secs) {
                if (e->secsWas && e->secs - e->secsWas > m.heldSecs) { m.heldSecs = e->secs - e->secsWas; strcpy(m.held, exerciseKey(k)); }
                e->secsWas = e->secs;
                e->secs = 0;
            }
            float v = e->now, d = e->drill, up = 1, ref = fmaxf(e->was, e->block);
            if (v <= 0 && d <= 0) continue;
            bool only = v <= 0, first = only ? ref <= 0 : e->was <= 0;
            if (e->group < NFG) m.did[e->group] = has[e->group] = true;
            e->now = e->drill = 0;
            if (only && !first && d <= ref) { m.any = true; continue; } // menos cada vez no es menos fuerza: su marca se queda
            all++;
            e->hit = true;
            if (!only && !first) { // las series, solo con las series. Lo que ya habia subido por un bloque no se quita ni se cuenta dos veces
                up = v / e->was;
                if (up < 1) e->given = 1;
                else if (up <= e->given) { e->given /= up; up = 1; }
                else { up /= e->given; e->given = 1; }
            }
            if (!first && d > fmaxf(v, ref)) { float more = d / fmaxf(v, ref); up *= more; e->given *= more; }
            if (v > 0) e->was = v;
            if (d > e->block) e->block = d;
            if (first) { e->given = 1; continue; }
            if (only) {
                upN++; upSum += (e->line > value ? e->line : value) * up;
                if (e->group < NFG) { upSumG[e->group] += (e->part > part[e->group] ? e->part : part[e->group]) * up; upG[e->group]++; }
            } else {
                common++; sum += e->line * up;
                if (e->group < NFG) { sumG[e->group] += e->part * up; inG[e->group]++; }
            }
            Change c = {.pct = (up - 1) * 100};
            strcpy(c.key, exerciseKey(k));
            for (int t = 0; t < 3; t++) {
                if (t < m.nTop && size(best[t].pct) >= size(c.pct)) continue;
                if (t >= m.nTop) { best[m.nTop++] = c; break; }
                Change x = best[t];
                best[t] = c;
                c = x;
            }
        }
        if (common) value = sum / common;
        if (upN && (sum + upSum) / (common + upN) > value) value = (sum + upSum) / (common + upN);
        for (int g = 0; g < NFG; g++) {
            if (inG[g]) part[g] = sumG[g] / inG[g];
            if (upG[g] && (sumG[g] + upSumG[g]) / (inG[g] + upG[g]) > part[g]) part[g] = (sumG[g] + upSumG[g]) / (inG[g] + upG[g]);
        }
        common += upN;
        for (int k = 0; k < kinds; k++) if (ex[k].hit) {
            Ex *e = &ex[k];
            e->hit = false;
            e->line = value;
            if (e->group < NFG) e->part = part[e->group];
        }
        m.any |= all > 0;
        m.few = common && common < 3 && all > common;
        m.value = value;
        memcpy(m.part, part, sizeof part);
        memcpy(m.has, has, sizeof has);
        memcpy(m.top, best, m.nTop * sizeof *best);
        qsort(m.top, m.nTop, sizeof *m.top, byPct);
        if (n == max) memmove(out, out + 1, --n * sizeof *out);
        if (n || m.any) out[n++] = m; // empieza en el primer mes que cuenta
    }
    free(ex);
    return n;
}
int forceMost(const ForceMonth *m, int n) {
    int b = 0;
    for (int i = 1; i < n; i++) if (m[i].any && m[i].value >= m[b].value) b = i;
    return b;
}
