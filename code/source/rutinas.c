// Crear y cambiar rutinas, y buscar en el catalogo. Sin nada de la consola.
#include "bloques.h"
#include <stdio.h>
#include <stdlib.h>
#include <string.h>

// ---------- Catalogo ----------
static const Card *byCode(const char *code) {
    for (int i = 0; i < nCat && *code; i++) if (!strcmp(catalog[i].code, code)) return &catalog[i];
    return NULL;
}
static const char *oldNames[17][3]; // solo en la version personal: como llamaba a un ejercicio antes del catalogo, su codigo, y como lo llama en Hevy, si no es como en el catalogo
void setOldNames(char *text) { // «nombre;codigo;en Hevy» en cada linea. El texto se queda aqui
    int n = 0;
    for (char *s = text ? strtok(text, "\r\n") : NULL; s && n < 16; s = strtok(NULL, "\r\n")) {
        char *c = strchr(s, ';');
        if (c) { *c = 0; char *h = strchr(c + 1, ';'); if (h) *h++ = 0; oldNames[n][0] = s; oldNames[n][1] = c + 1; oldNames[n++][2] = h ? h : ""; }
    }
    oldNames[n][0] = NULL;
}
const Card *cardFor(const char *key) { // los escritos a mano no llevan codigo: valen por su nombre
    const Card *c = byCode(key);
    for (int i = 0; !c && oldNames[i][0]; i++) if (key[0] && !strcmp(oldNames[i][0], key)) c = byCode(oldNames[i][1]);
    for (int i = 0; !c && i < nCat; i++) if (!strcmp(catalog[i].name[ES], key)) c = &catalog[i];
    return c;
}
const char *hevyName(const char *key) {
    const Card *c = cardFor(key);
    for (int i = 0; c && oldNames[i][0]; i++) if (!strcmp(oldNames[i][1], c->code) && oldNames[i][2][0]) return oldNames[i][2]; // el suyo de Hevy
    if (c) return hevyNames[c - catalog][0] ? hevyNames[c - catalog] : c->name[EN];
    for (int i = 0; oldNames[i][0]; i++) if (!strcmp(oldNames[i][0], key) && oldNames[i][2][0]) return oldNames[i][2];
    return nameOf(key);
}
const Card *cardOf(const Exercise *e) { return cardFor(exKey(e)); }
const char *artOf(const Exercise *e) { const Card *c = cardOf(e); return c ? c->code : e->code; }
const char *exName(const Exercise *e) {
    const Card *c = lang == ES ? NULL : cardOf(e);
    return c && (!e->code[0] || !strcmp(e->name, c->name[ES])) ? c->name[lang] : e->name; // uno con otro nombre escrito a mano se respeta
}
const char *keyName(const char *key) {
    const Exercise *e = findExercise(key);
    const Card *c = e || lang == ES ? NULL : cardFor(key);
    return e ? exName(e) : c ? c->name[lang] : nameOf(key);
}
// Sin tildes ni mayusculas, para buscar y ordenar. Las letras españolas son de dos bytes, y el segundo dice cual.
static void plain(const char *s, char *b, size_t n) {
    static const char *const FROM = "áéíóúüñÁÉÍÓÚÜÑ", TO[] = "aeiouunaeiouun";
    size_t k = 0;
    for (; *s && k + 1 < n; s++) {
        if ((unsigned char)*s < 0x80) { b[k++] = *s >= 'A' && *s <= 'Z' ? *s + 32 : *s; continue; }
        for (int i = 0; TO[i]; i++) if (s[0] == FROM[2 * i] && s[1] == FROM[2 * i + 1]) { b[k++] = TO[i]; s++; break; }
    }
    b[k] = 0;
}
static int byName(const void *a, const void *b) {
    char x[64], y[64];
    plain(catalog[*(const short *)a].name[lang], x, sizeof x);
    plain(catalog[*(const short *)b].name[lang], y, sizeof y);
    return strcmp(x, y);
}
int catFind(short *list, bool *has, int group, int muscle, const char *search) {
    char find[64], name[64], word[64];
    int n = 0;
    plain(search, find, sizeof find);
    for (int i = 0; i < nCat; i++) {
        const Card *c = &catalog[i];
        Exercise e = ruFromCard(c);
        has[i] = ruHas(&e);
        if ((group >= 0 && c->group != (CatGroup)group) || (muscle >= 0 && c->muscle != muscle)) continue;
        plain(c->name[lang], name, sizeof name);
        bool all = true; // cada palabra por su lado: «remo polea» encuentra «Remo sentado en polea»
        for (const char *p = find; all && *(p += strspn(p, " "));) {
            size_t k = strcspn(p, " ");
            memcpy(word, p, k);
            word[k] = 0;
            all = strstr(name, word) != NULL;
            p += k;
        }
        if (all) list[n++] = i;
    }
    qsort(list, n, sizeof *list, byName);
    return n;
}

// ---------- La rutina que se cambia ----------
Routine ruWork;
int ruAt = -1, ruDay = -1;
bool ruDirty;
bool ruTaken(const char *name, int but) {
    for (int i = 0; i < nRoutines; i++) if (i != but && !strcmp(routines[i].name, name)) return true;
    return false;
}
static bool useName(const char *in, char *out) {
    char b[160];
    snprintf(b, sizeof b, "%s", in);
    cleanName(b);
    size_t n = strlen(b);
    if (n >= NAME_LEN) for (n = NAME_LEN - 1; n && ((unsigned char)b[n] & 0xC0) == 0x80; n--) ;
    b[n] = 0;
    if (!n || ruTaken(b, ruAt)) return false;
    strcpy(out, b);
    return true;
}
bool ruName(const char *name) {
    char was[NAME_LEN];
    strcpy(was, ruWork.name);
    if (!useName(name, ruWork.name)) return false;
    ruDirty |= strcmp(was, ruWork.name) != 0;
    return true;
}
void ruNew(const char *name) {
    memset(&ruWork, 0, sizeof ruWork);
    ruAt = ruDay = -1;
    ruDirty = false;
    ruName(name);
}
void ruOpen(int i) {
    ruWork = routines[i];
    ruAt = i;
    ruDay = -1;
    ruDirty = false;
}
void ruOpenDay(int day, int i) {
    ruWork = *planOf(day, i);
    ruAt = i;
    ruDay = day;
    ruDirty = false;
}
bool ruBegun(int i) {
    int first = blockFirst(&ruWork, i), n = blockLen(&ruWork, first);
    if (ruDay < 0) return false;
    for (int k = first; k < first + n; k++) if (lastDone(ruDay, ruWork.name, exKey(&ruWork.ex[k]))) return true;
    return ruWork.ex[first].fmt && findBlock(ruDay, ruWork.name, exKey(&ruWork.ex[first]));
}
static Routine list[MAX_ROUTINES];
static int from[MAX_ROUTINES];
static int start(void) {
    memcpy(list, routines, sizeof list);
    for (int i = 0; i < MAX_ROUTINES; i++) from[i] = i;
    return nRoutines;
}
int ruSave(void) {
    if (!ruDirty || !ruWork.n) return PUT_OK;
    if (ruDay >= 0) {
        if (!planPut(ruDay, ruAt, &ruWork)) return PUT_FAIL;
        ruWork = *planOf(ruDay, ruAt); // lo ya hecho puede haberlo cambiado
        ruDirty = false;
        return PUT_OK;
    }
    int n = start(), at = ruAt < 0 ? n : ruAt;
    if (at >= MAX_ROUTINES) return PUT_FAIL;
    list[at] = ruWork;
    if (ruAt < 0) from[n++] = -1;
    int r = putRoutines(list, n, from);
    if (r <= PUT_LATE) { ruAt = at; ruDirty = false; }
    return r;
}
int ruKeepDay(int day, int i) {
    int n = start();
    list[i] = *planOf(day, i);
    return putRoutines(list, n, from);
}
int ruCopy(int i, int *at) {
    int n = start();
    if (n == MAX_ROUTINES) return PUT_FAIL;
    memmove(&list[i + 2], &list[i + 1], (n - i - 1) * sizeof *list);
    memmove(&from[i + 2], &from[i + 1], (n - i - 1) * sizeof *from);
    list[i + 1] = list[i];
    from[i + 1] = -1;
    char b[160], base[NAME_LEN];
    snprintf(base, sizeof base, "%s", list[i].name);
    ruAt = -1;
    for (int k = 1; k < 20; k++) { // si no cabe, se recorta el nombre y no el «copia»
        snprintf(b, sizeof b, T(TX_RU_COPIA_DE), base);
        if (k > 1) snprintf(b + strlen(b), sizeof b - strlen(b), " %d", k);
        while (strlen(b) >= NAME_LEN) {
            size_t z = strlen(base) - 1;
            while (z && ((unsigned char)base[z] & 0xC0) == 0x80) z--;
            base[z] = 0;
            snprintf(b, sizeof b, T(TX_RU_COPIA_DE), base);
            if (k > 1) snprintf(b + strlen(b), sizeof b - strlen(b), " %d", k);
        }
        if (useName(b, list[i + 1].name)) break;
    }
    int r = putRoutines(list, n + 1, from);
    if (r <= PUT_LATE) *at = i + 1;
    return r;
}
int ruRemove(int i) {
    int n = start();
    if (n < 2) return PUT_FAIL;
    memmove(&list[i], &list[i + 1], (n - i - 1) * sizeof *list);
    memmove(&from[i], &from[i + 1], (n - i - 1) * sizeof *from);
    return putRoutines(list, n - 1, from);
}
int ruMove(int i, int d) {
    int n = start(), to = i + d;
    if (to < 0 || to >= n) return PUT_FAIL;
    list[i] = routines[to];
    list[to] = routines[i];
    from[i] = to;
    from[to] = i;
    return putRoutines(list, n, from);
}
bool ruHas(const Exercise *e) {
    for (int i = 0; i < ruWork.n; i++) if (!strcmp(exKey(&ruWork.ex[i]), exKey(e))) return true;
    return false;
}
void ruExMove(int i, int d) {
    int to = i + d;
    if (to < 0 || to >= ruWork.n) return;
    Exercise e = ruWork.ex[i];
    ruWork.ex[i] = ruWork.ex[to];
    ruWork.ex[to] = e;
    ruDirty = true;
}
void ruExRemove(int i) {
    memmove(&ruWork.ex[i], &ruWork.ex[i + 1], (ruWork.n - i - 1) * sizeof(Exercise));
    memset(&ruWork.ex[--ruWork.n], 0, sizeof(Exercise));
    ruDirty = true;
}
// Series, minutos y los musculos con mas ejercicios. Una serie: 3 s por repeticion y 15 para colocarse, y luego el descanso.
void ruStats(EditView *v) {
    int secs = 0, by[32] = {0};
    v->sets = v->nm = 0;
    for (int i = 0; i < ruWork.n; i++) {
        const Exercise *e = &ruWork.ex[i];
        const Card *c = cardOf(e);
        if (c && c->muscle < 32) by[c->muscle]++;
        v->sets += e->sets;
        for (int s = 0; s < e->sets; s++) {
            int reps = s < e->nPlan ? e->planR[s] : (e->repMin + e->repMax) / 2;
            secs += 15 + (e->timed ? reps : 3 * reps) * (e->sides ? 2 : 1) + cfg.rest;
        }
        secs += 60; // cambiar de ejercicio
    }
    v->mins = (secs + 150) / 300 * 5;
    v->blocks = v->reps = 0;
    v->circ = false;
    if (ruWork.cali) {
        v->blocks = blkCount(&ruWork);
        v->mins = dayMins(&ruWork);
        for (int i = 0; i < ruWork.n; i += blockLen(&ruWork, i)) if (ruWork.ex[i].fmt == FM_CIRC) v->circ = true; else v->reps += blkReps(&ruWork, i); // de un circuito no se sabe cuantas vueltas saldran
    }
    for (; v->nm < 4; v->nm++) {
        int best = 0;
        for (int m = 1; m < 32 && m < nMuscles; m++) if (by[m] > by[best]) best = m;
        if (!by[best]) break;
        v->muscles[v->nm] = best;
        v->count[v->nm] = by[best];
        by[best] = 0;
    }
}

// ---------- Un ejercicio ----------
Exercise ruFromCard(const Card *c) {
    Exercise e = {.eq = c->eq, .sets = 3, .repMin = c->timed ? 20 : 8, .repMax = c->timed ? 40 : 12, .rirMin = 0, .rirMax = 4, .timed = c->timed, .sides = c->sides};
    const Exercise *same = findExercise(c->code);
    const char *old = NULL;
    for (int i = -1; !same && !old && (i < 0 || oldNames[i][0]); i++) {
        if (i >= 0 && (!oldNames[i][0][0] || strcmp(oldNames[i][1], c->code))) continue;
        const char *was = i < 0 ? c->name[ES] : oldNames[i][0];
        const Exercise *m = findExercise(was);
        if (m ? m->eq == c->eq && !m->code[0] : bestSet(was, -1) != NULL) { old = was; same = m; }
    }
    snprintf(e.name, NAME_LEN, "%s", old ? old : same ? same->name : c->name[ES]); // en los archivos, siempre en español
    if (!old) strcpy(e.code, c->code);
    if (same) { e.bar = same->bar; e.barW = same->barW; e.timed = same->timed; e.sides = same->sides; }
    return e;
}
static Exercise kept; // la ultima serie a serie: si se quita sin querer, vuelve igual
void ruItemEnter(const Exercise *e) { kept = *e; }
static int clampI(int v, int lo, int hi) { return v < lo ? lo : v > hi ? hi : v; }
static int stepOf(const Exercise *e, int v, int d) { // de uno en uno; los segundos, de 5 en 5 y desde dos minutos, de 15 en 15
    int s = !e->timed ? 1 : v + (d < 0 ? -1 : 0) < 120 ? 5 : 15;
    return clampI(d > 0 ? (v / s + 1) * s : (v - 1) / s * s, e->timed ? 5 : 1, e->timed ? MAX_SECS : 99);
}
static void planRange(Exercise *e) { // el objetivo del ejercicio, de lo que piden sus series
    if (!e->nPlan) return;
    e->repMin = e->repMax = e->planR[0];
    for (int i = 1; i < e->nPlan; i++) {
        if (e->planR[i] < e->repMin) e->repMin = e->planR[i];
        if (e->planR[i] > e->repMax) e->repMax = e->planR[i];
    }
}
static void fillPlan(Exercise *e) { // una linea por serie
    for (int i = e->nPlan; i < e->sets; i++) {
        const SetRec *m = i ? NULL : lastMark(exKey(e));
        e->planW[i] = i ? e->planW[i - 1] : m ? m->w : barOf(e);
        e->planR[i] = i ? e->planR[i - 1] : e->repMax;
    }
    e->nPlan = e->sets;
}
void ruItem(Exercise *e, Act a) {
    Exercise was = *e;
    if (a.what == IT_SERIES) {
        e->sets = clampI(e->sets + a.v, 1, MAX_SETS);
        if (e->nPlan) { if (e->nPlan > e->sets) e->nPlan = e->sets; fillPlan(e); planRange(e); }
    } else if (a.what == IT_MIN && !e->nPlan) {
        e->repMin = stepOf(e, e->repMin, a.v);
        if (e->repMax < e->repMin) e->repMax = e->repMin;
    } else if (a.what == IT_MAX && !e->nPlan) {
        e->repMax = stepOf(e, e->repMax, a.v);
        if (e->repMin > e->repMax) e->repMin = e->repMax;
    } else if (a.what == IT_UNA_A_UNA) {
        if (e->nPlan) { kept = *e; e->nPlan = 0; }
        else {
            if (kept.nPlan && !strcmp(exKey(&kept), exKey(e))) {
                e->nPlan = kept.nPlan < e->sets ? kept.nPlan : e->sets;
                memcpy(e->planW, kept.planW, sizeof e->planW);
                memcpy(e->planR, kept.planR, sizeof e->planR);
            }
            fillPlan(e);
            planRange(e);
        }
    } else if (a.i < 0 || a.i >= e->nPlan) return;
    else if (a.what == IT_KG) e->planW[a.i] = clampI(nextWeight(e, e->planW[a.i], a.v), 0, 99900);
    else if (a.what == IT_REPS) { e->planR[a.i] = stepOf(e, e->planR[a.i], a.v); planRange(e); }
    else if (a.what == IT_IGUALAR) {
        for (int i = a.i + 1; i < e->nPlan; i++) { e->planW[i] = e->planW[a.i]; e->planR[i] = e->planR[a.i]; }
        planRange(e);
    }
    if (memcmp(&was, e, sizeof was)) ruDirty = true;
}
