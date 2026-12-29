#include "extras.h"
#include <stdio.h>
#include <string.h>
static const struct { char code[6]; XUnit unit; int touch; } Q[NQUICK] = {
    {"CO01", XU_REPS, 10}, {"CO07", XU_REPS, 10}, {"MO01", XU_MIN, 5}, {"CO15", XU_SECS, 30}, {"CO10", XU_REPS, 10}, {"CO12", XU_REPS, 10},
    {"MO02", XU_SIDE, 3}, {"MO03", XU_REPS, 5}, {"MO04", XU_REPS, 5}, {"MO05", XU_SIDE, 5}, {"MO06", XU_SIDE, 5}};
static int at(const char *code) { for (int i = 0; i < NQUICK; i++) if (!strcmp(Q[i].code, code)) return i; return -1; }
const char *extraName(const char *code) {
    int i = at(code);
    const Card *c = i < 0 ? cardFor(code) : NULL;
    return i >= 0 ? T(TX_EX_N_00 + i) : c ? c->name[lang] : code;
}
const char *extraHow(const char *code) {
    int i = at(code);
    const Card *c = i < 0 ? cardFor(code) : NULL;
    return i >= 0 ? T(TX_EX_C_00 + i) : c ? c->about[lang] : "";
}
XUnit extraUnit(const char *code) {
    int i = at(code);
    const Card *c = i < 0 ? cardFor(code) : NULL;
    return i >= 0 ? Q[i].unit : !c ? XU_REPS : c->timed ? XU_SECS : c->sides ? XU_SIDE : XU_REPS;
}
int extraTouch(const char *code) { int i = at(code); return i >= 0 ? Q[i].touch : extraUnit(code) == XU_SECS ? 30 : 10; }
bool extraWalk(const char *code) { return !strcmp(code, "MO01"); }
bool extraMobility(const char *code) { return !strncmp(code, "MO", 2) && !extraWalk(code); }
char *extraAmt(const char *code, int v, bool brief, char b[32]) {
    XUnit u = extraUnit(code);
    if (u == XU_MIN) snprintf(b, 32, "%d min", v);
    else if (u == XU_SECS) fmtSecs(v, b);
    else snprintf(b, 32, u == XU_SIDE && !brief ? T(TX_EX_POR_LADO) : "%d", v);
    return b;
}
// ---------- La botonera ----------
char quick[NQUICK][6];
static int usedTaps(const char *code) { int n = 0; for (int i = 0; i < nExtras; i++) if (!strcmp(extras[i].code, code)) n += extras[i].taps; return n; }
static int spare(int below) { // el que menos se usa de los que tambien estan en el catalogo; -1 si todos se usan tanto o mas
    int best = -1, low = below;
    for (int i = NQUICK - 1; i >= 0; i--) if (strncmp(quick[i], "MO", 2)) { int n = usedTaps(quick[i]); if (n < low) { low = n; best = i; } }
    return best;
}
void quickOrder(void) {
    static char seen[64][6];
    int n = 0, use[NQUICK];
    for (int i = 0; i < NQUICK; i++) strcpy(quick[i], Q[i].code);
    for (int i = nExtras - 1; i >= 0 && n < 64; i--) { // los del catalogo que se usan mas que alguno de los once
        const char *c = extras[i].code;
        int k = 0;
        if (at(c) >= 0 || extras[i].total <= 0 || !cardFor(c)) continue;
        while (k < n && strcmp(seen[k], c)) k++;
        if (k < n) continue;
        strcpy(seen[n++], c);
        int j = spare(usedTaps(c));
        if (j >= 0) strcpy(quick[j], c);
    }
    for (int i = 0; i < NQUICK; i++) use[i] = usedTaps(quick[i]);
    for (int i = 1; i < NQUICK; i++) for (int j = i; j && use[j] > use[j - 1]; j--) { // con el mismo uso, el orden de siempre
        char c[6];
        int u = use[j];
        strcpy(c, quick[j]); strcpy(quick[j], quick[j - 1]); strcpy(quick[j - 1], c);
        use[j] = use[j - 1]; use[j - 1] = u;
    }
}
int quickAdd(const char *code) {
    for (int i = 0; i < NQUICK; i++) if (!strcmp(quick[i], code)) return i;
    int j = spare(1);
    if (j >= 0) snprintf(quick[j], sizeof quick[j], "%s", code);
    return j;
}
// ---------- Un dia ----------
int extrasOn(int day, const Extra *out[], int max) {
    int n = 0;
    for (int i = extrasFrom(day + 1) - 1; i >= 0 && extras[i].day == day; i--) if (extras[i].total > 0) { if (n < max) out[n] = &extras[i]; n++; }
    return n;
}
void extraLine(int day, int max, char *b, size_t size) {
    const Extra *e[8];
    char a[32];
    int n = extrasOn(day, e, 8);
    size_t k = 0;
    b[0] = 0;
    for (int i = 0; i < n && i < max && k < size; i++) k += snprintf(b + k, size - k, "%s%s %s", i ? ", " : "", extraName(e[i]->code), extraAmt(e[i]->code, e[i]->total, lang == EN, a));
    if (n > max && k < size) snprintf(b + k, size - k, T(TX_EX_Y_MAS), n - max);
}
static struct { int day; char code[6]; } done[64]; // los toques de esta visita
static int nDone;
static char last[6];
void extraForget(void) { nDone = 0; }
bool extraAdd(int day, const char *code) {
    Extra e = extraGet(day, code);
    if (e.total > 99999) return true;
    e.total += extraTouch(code);
    e.taps++;
    if (nDone == 64) { nDone--; memmove(done, done + 1, sizeof done - sizeof done[0]); }
    done[nDone].day = day;
    snprintf(done[nDone++].code, sizeof done[0].code, "%s", code);
    return extraPut(&e, false);
}
bool extraCanUndo(int day) { return nDone && done[nDone - 1].day == day; }
const char *extraUndone(void) { return last; }
bool extraUndo(int day) {
    if (!extraCanUndo(day)) return false;
    strcpy(last, done[--nDone].code);
    Extra e = extraGet(day, last);
    e.total -= extraTouch(last);
    e.taps--;
    return extraPut(&e, true);
}
bool extraFix(int day, const char *code, int dir) {
    Extra e = extraGet(day, code);
    int s = extraUnit(code) == XU_SECS ? 5 : 1, n = 0;
    e.total = !dir ? 0 : e.total + dir * s;
    for (int i = 0; i < nDone; i++) if (strcmp(done[i].code, code) || done[i].day != day) done[n++] = done[i]; // ya no es la suma de sus toques
    nDone = n;
    return extraPut(&e, true);
}
const char *extraCode(const char *key) {
    const Card *c = at(key) < 0 ? cardFor(key) : NULL;
    const char *code = c ? c->code : key;
    for (int i = nExtras - 1; i >= 0; i--) if (extras[i].total > 0 && !strcmp(extras[i].code, code)) return extras[i].code;
    return NULL;
}
