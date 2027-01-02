#include "web.h"
#include "bloques.h"
#include <stdarg.h>
#include <stdio.h>
#include <stdlib.h>
#include <string.h>
WebSel webSel;
int webToday;
char webRom[64] = "romfs:";
const char *webHistory;
// ---------- Texto que crece ----------
typedef struct { char *p; size_t n, cap; bool bad; } Buf;
static bool room(Buf *b, size_t more) {
    if (b->bad) return false;
    if (b->n + more + 1 > b->cap) {
        size_t c = (b->n + more + 1) * 2 + 4096;
        char *p = realloc(b->p, c);
        if (!p) { b->bad = true; return false; }
        b->p = p;
        b->cap = c;
    }
    return true;
}
static void put(Buf *b, const char *s) { size_t n = strlen(s); if (room(b, n)) { memcpy(b->p + b->n, s, n + 1); b->n += n; } }
static void putf(Buf *b, const char *f, ...) {
    char t[1024];
    va_list a;
    va_start(a, f);
    vsnprintf(t, sizeof t, f, a);
    va_end(a);
    put(b, t);
}
static const char *const MES_EN[] = {"Jan", "Feb", "Mar", "Apr", "May", "Jun", "Jul", "Aug", "Sep", "Oct", "Nov", "Dec"};
static const Text MESES[] = {TX_ENERO, TX_FEBRERO, TX_MARZO, TX_ABRIL, TX_MAYO, TX_JUNIO, TX_JULIO, TX_AGOSTO, TX_SEPTIEMBRE, TX_OCTUBRE, TX_NOVIEMBRE, TX_DICIEMBRE};
static char *month(int m, char b[24]) { snprintf(b, 24, "%s", T(MESES[m - 1])); if (lang == ES && b[0] >= 'A' && b[0] <= 'Z') b[0] += 32; return b; }
char *dateLong(int day, bool year, char b[48]) {
    int y, m, d;
    char s[24];
    civilFromDay(day, &y, &m, &d);
    if (year) snprintf(b, 48, T(TX_WEB_FECHA_ANO), d, month(m, s), y); else snprintf(b, 48, T(TX_WEB_FECHA), d, month(m, s));
    return b;
}
char *datesLong(int from, int to, char b[96]) {
    int y, m, d, z, n, e;
    char p[48], q[48];
    civilFromDay(from, &y, &m, &d);
    civilFromDay(to, &z, &n, &e);
    if (from == to) snprintf(b, 96, "%s", dateLong(to, false, q));
    else {
        if (y == z && m == n) snprintf(p, sizeof p, "%d", d); else dateLong(from, y != z, p);
        snprintf(b, 96, T(TX_WEB_DE_A), p, dateLong(to, y != z, q));
    }
    return b;
}
static char *iso(int day, char b[12]) { int y, m, d; civilFromDay(day, &y, &m, &d); snprintf(b, 12, "%04d-%02d-%02d", y, m, d); return b; }

// ---------- Hojas de calculo en el idioma de la app ----------
// En español, punto y coma y coma decimal; en ingles, coma y punto: asi lo espera cada una.
static int cols; // casillas ya puestas en la fila
static void sep(Buf *b) { if (cols++) put(b, lang == EN ? "," : ";"); }
static void endRow(Buf *b) { put(b, "\r\n"); cols = 0; }
static void cell(Buf *b, const char *s) { // texto: sin que la hoja lo tome por una formula
    sep(b);
    bool sign = *s && strchr("=+-@\t", *s), quote = strpbrk(s, lang == EN ? ",\"\r\n" : ";\"\r\n") != NULL;
    if (quote) put(b, "\"");
    if (sign) put(b, "'");
    for (; *s; s++) { char c[3] = {*s, *s == '"' ? '"' : 0, 0}; put(b, c); }
    if (quote) put(b, "\"");
}
static void num(Buf *b, int v) { sep(b); if (v >= 0) putf(b, "%d", v); }
static void kilos(Buf *b, int centi) { char w[24]; sep(b); if (centi >= 0) put(b, fmtW(centi, w)); }
static void day_(Buf *b, int day) { char d[12]; sep(b); put(b, iso(day, d)); }
static void heads(Buf *b, const Text *t, int n) { for (int i = 0; i < n; i++) cell(b, T(t[i])); }
static Equip eqOf(const SetRec *s) { const Exercise *e = findExercise(setKey(s)); const Card *c = e ? NULL : cardFor(setKey(s)); return e ? e->eq : c ? c->eq : NEQ; }
static void setsCsv(Buf *b) {
    static const Text H[] = {TX_CSV_FECHA, TX_CSV_RUTINA, TX_CSV_EJERCICIO, TX_CSV_MUSCULO, TX_CSV_TIPO, TX_CSV_SERIE, TX_CSV_KG, TX_CSV_REPS, TX_CSV_RIR, TX_CSV_SEGUNDOS};
    static const Text MAT[NEQ + 1] = {TX_MAT_BARRA, TX_MAT_MAQUINA, TX_MAT_MANCUERNAS, TX_MAT_MAQUINA, TX_MAT_CORPORAL, TX_MAT_GOMA, TX_MAT_MANCUERNA, TX_MAT_KETTLEBELL, TX_MAT_DISCO, NTEXT};
    heads(b, H, 10);
    endRow(b);
    for (int i = 0; i < nSets; i++) {
        const SetRec *s = &sets[i];
        const Card *c = cardFor(setKey(s));
        day_(b, s->day);
        cell(b, s->routine);
        cell(b, keyName(setKey(s)));
        cell(b, c ? muscleName[c->muscle][lang] : "");
        cell(b, eqOf(s) == NEQ ? "" : T(MAT[eqOf(s)]));
        num(b, s->set);
        kilos(b, s->w);
        num(b, s->secs ? -1 : s->reps);
        num(b, s->rir);
        num(b, s->secs ? s->secs : -1);
        endRow(b);
    }
}
static void timesCsv(Buf *b) {
    static const Text H[] = {TX_CSV_FECHA, TX_CSV_RUTINA, TX_CSV_INICIO, TX_CSV_MIN_ULTIMA, TX_CSV_MIN_TOTAL};
    heads(b, H, 5);
    endRow(b);
    for (int i = 0; sessionAt(i); i++) {
        const Session *s = sessionAt(i);
        char c[12];
        day_(b, s->day);
        cell(b, s->routine);
        snprintf(c, sizeof c, "%02d:%02d:%02d", s->start / 3600 % 24, s->start / 60 % 60, s->start % 60);
        cell(b, c);
        num(b, (s->last + 30) / 60);
        num(b, s->secs < 0 ? -1 : (s->secs + 30) / 60);
        endRow(b);
    }
}
static void diaryCsv(Buf *b) {
    static const Text H[] = {TX_CSV_FECHA, TX_CSV_PESO, TX_CSV_CARDIO, TX_CSV_RECUPERACION, TX_CSV_TIPO_DIA, TX_ENTRENO, TX_CSV_SENS, TX_PASOS, TX_CSV_AGUA, TX_CSV_DIETA, TX_COMIDA_LIBRE, TX_SUPLEMENTOS, TX_NOTAS};
    static const char Q[NQUICK][6] = {"CO01", "CO07", "MO01", "CO15", "CO10", "CO12", "MO02", "MO03", "MO04", "MO05", "MO06"};
    char t[96];
    for (int i = 0; i < 13; i++) if ((i != 1 || webSel.weight) && (i != 12 || webSel.notes)) cell(b, T(H[i]));
    for (int i = 0; i < NQUICK; i++) {
        XUnit u = extraUnit(Q[i]);
        snprintf(t, sizeof t, "Extra: %s%s", extraName(Q[i]), u == XU_MIN ? " (min)" : u == XU_SECS ? " (s)" : u == XU_SIDE ? T(TX_CSV_POR_LADO) : "");
        cell(b, t);
    }
    cell(b, T(TX_CSV_OTROS));
    endRow(b);
    int a = diaryFirst(), z = nExtras ? extras[0].day : -1;
    for (int day = a < 0 || (z >= 0 && z < a) ? z : a; day >= 0 && day <= webToday; day++) {
        Diary d = diaryGet(day);
        if (!webSel.weight) d.weight = -1; // aqui, y no al escribirlo: un dia que solo tenga eso no deja ni la fila
        if (!webSel.notes) d.notes[0] = 0;
        const Extra *x[64];
        int n = extrasOn(day, x, 64);
        if (n > 64) n = 64;
        if (!diaryCount(&d) && !d.notes[0] && !n) continue;
#define YES(v) cell(b, (v) < 0 ? "" : T((v) ? TX_SI : TX_NO))
        day_(b, day);
        if (webSel.weight) kilos(b, d.weight);
        YES(d.cardio);
        num(b, d.recovery);
        cell(b, d.type < 0 ? "" : T(d.type ? TX_DESCANSO : TX_ENTRENO));
        cell(b, d.training);
        num(b, d.feel);
        num(b, d.steps);
        kilos(b, d.water);
        num(b, d.diet);
        YES(d.freeMeal);
        YES(d.supps);
        if (webSel.notes) cell(b, d.notes);
        for (int i = 0; i < NQUICK; i++) { int v = extraGet(day, Q[i]).total; num(b, v ? v : -1); }
        char o[512] = "", amt[32];
        size_t k = 0;
        for (int i = n - 1; i >= 0; i--) {
            bool known = false;
            for (int q = 0; q < NQUICK; q++) known |= !strcmp(Q[q], x[i]->code);
            if (!known && k < sizeof o) k += snprintf(o + k, sizeof o - k, "%s%s %s", k ? ", " : "", extraName(x[i]->code), extraAmt(x[i]->code, x[i]->total, false, amt));
        }
        cell(b, o);
        endRow(b);
    }
}

// ---------- Hevy ----------
// Sin hora guardada: a las 12:00 y sin duracion. Los kilos, con punto; los textos, entre comillas.
static void quoted(Buf *b, const char *s) { put(b, "\""); for (; *s; s++) { char c[3] = {*s, *s == '"' ? '"' : 0, 0}; if (*s != '\r' && *s != '\n') put(b, c); } put(b, "\""); }
static char *dot(int centi, char b[24]) { if (centi % 100 == 0) snprintf(b, 24, "%d", centi / 100); else if (centi % 10 == 0) snprintf(b, 24, "%d.%d", centi / 100, centi / 10 % 10); else snprintf(b, 24, "%d.%02d", centi / 100, centi % 100); return b; }
static int least(const SetRec *s) { int v = s->secs ? s->secs : s->reps; return s->other && s->other < v ? s->other : v; }
static int rpeOf(const SetRec *s) { // la app guarda un 2 aunque no se toque: solo vale si se pide o se ha cambiado
    const Exercise *e = findExercise(setKey(s));
    bool asked = e && !(e->rirMin == 0 && e->rirMax >= 4);
    return s->rir < 0 || s->secs || inBlock(s) || (s->rir == 2 && !asked) ? -1 : 10 - s->rir;
}
static bool cameFromHevy(int day, const char *routine) { // T;fecha;entreno;hora;segundos. Sin mirar el nombre: puede haber cambiado
    const Session *s = webHistory ? sessionOn(day, routine) : NULL;
    if (!s) return false;
    char d[12], from[24], at[12];
    snprintf(from, sizeof from, "T;%s;", iso(day, d));
    snprintf(at, sizeof at, ";%02d:%02d;", s->start / 3600 % 24, s->start / 60 % 60);
    for (const char *l = webHistory; (l = strstr(l, from)); l++) {
        const char *q = strstr(l, at);
        if (q && q < l + strcspn(l, "\n")) return true;
    }
    return false;
}
static void hevyWorkout(Buf *b, int first, int end, const char *routine, bool strong, int number) {
    const char *done[64];
    int nDone = 0, day = sets[first].day, y, m, d, e;
    const Session *t = sessionOn(day, routine);
    int start = t ? t->start : 12 * 3600, secs = t && t->secs > 0 ? t->secs : 0;
    char from[32], to[32], w[24];
    civilFromDay(day, &y, &m, &d);
    if (strong) snprintf(from, sizeof from, "%04d-%02d-%02d %02d:%02d:%02d", y, m, d, start / 3600, start / 60 % 60, start % 60);
    else {
        snprintf(from, sizeof from, "%d %s %d, %02d:%02d", d, MES_EN[m - 1], y, start / 3600, start / 60 % 60);
        e = start + secs;
        civilFromDay(day + e / 86400, &y, &m, &d);
        e %= 86400;
        snprintf(to, sizeof to, "%d %s %d, %02d:%02d", d, MES_EN[m - 1], y, e / 3600, e / 60 % 60);
    }
    for (int i = first; i < end; i++) { // cada ejercicio, con sus series seguidas
        const char *key = setKey(&sets[i]);
        if (strcmp(sets[i].routine, routine)) continue;
        int k = 0, order = 0;
        while (k < nDone && strcmp(done[k], key)) k++;
        if (k < nDone) continue;
        if (nDone < 64) done[nDone++] = key;
        const char *name = hevyName(key);
        for (int j = i; j < end; j++) {
            const SetRec *s = &sets[j];
            if (strcmp(s->routine, routine) || strcmp(setKey(s), key)) continue;
            int rpe = rpeOf(s);
            if (strong) {
                putf(b, "\"%d\";\"%s\";", number, from);
                quoted(b, routine);
                putf(b, ";\"%d\";", secs);
                quoted(b, name);
                putf(b, ";\"%d\";\"%s%s\";\"", ++order, s->w ? dot(s->w, w) : "", s->w && s->w % 100 == 0 ? ".0" : ""); // 20.0, como Strong
                if (!s->secs) putf(b, "%d", least(s));
                put(b, "\";\"");
                if (rpe >= 0) putf(b, "%d", rpe);
                put(b, "\";\"\";\"");
                if (s->secs) putf(b, "%d", least(s));
                put(b, "\";\"\";\"\"\n");
            } else {
                quoted(b, routine);
                putf(b, ",\"%s\",\"%s\",\"\",", from, to);
                quoted(b, name);
                putf(b, ",,\"\",%d,\"normal\",%s,", order++, s->w ? dot(s->w, w) : "");
                if (!s->secs) putf(b, "%d", least(s));
                put(b, ",,");
                if (s->secs) putf(b, "%d", least(s));
                put(b, ",");
                if (rpe >= 0) putf(b, "%d", rpe);
                put(b, "\n");
            }
        }
    }
}
static int hevyCsv(Buf *b, bool strong) { // cuantos entrenos. El de Hevy va del mas nuevo al mas viejo; el de Strong, sin lo que vino de Hevy
    int n = 0;
    if (b) put(b, strong ? "\"Workout #\";\"Date\";\"Workout Name\";\"Duration (sec)\";\"Exercise Name\";\"Set Order\";\"Weight (kg)\";\"Reps\";\"RPE\";\"Distance (meters)\";\"Seconds\";\"Notes\";\"Workout Notes\"\n"
                  : "\"title\",\"start_time\",\"end_time\",\"description\",\"exercise_title\",\"superset_id\",\"exercise_notes\",\"set_index\",\"set_type\",\"weight_kg\",\"reps\",\"distance_km\",\"duration_seconds\",\"rpe\"\n");
    for (int at = strong ? 0 : nSets; strong ? at < nSets : at > 0;) {
        int a = at, z = at;
        if (strong) { while (z < nSets && sets[z].day == sets[a].day) z++; at = z; }
        else { while (a > 0 && sets[a - 1].day == sets[z - 1].day) a--; at = a; }
        const char *names[16];
        int k = 0;
        for (int i = a; i < z; i++) { int j = 0; while (j < k && strcmp(names[j], sets[i].routine)) j++; if (j == k && k < 16) names[k++] = sets[i].routine; }
        for (int i = 1; i < k; i++) for (int j = i; j; j--) { // dos el mismo dia: por la hora
            const Session *p = sessionOn(sets[a].day, names[j - 1]), *q = sessionOn(sets[a].day, names[j]);
            int x = p ? p->start : 12 * 3600, y = q ? q->start : 12 * 3600;
            if (strong ? x <= y : x >= y) break;
            const char *t = names[j]; names[j] = names[j - 1]; names[j - 1] = t;
        }
        for (int j = 0; j < k; j++) {
            if (strong && cameFromHevy(sets[a].day, names[j])) continue;
            n++;
            if (b) hevyWorkout(b, a, z, names[j], strong, n);
        }
    }
    return n;
}

// ---------- Tarjetas de la semana, para tarjetas.html ----------
static void js(Buf *b, const char *s) { // entre comillas, y sin poder cerrar el <script>
    put(b, "\"");
    for (; *s; s++) {
        unsigned char c = *s;
        if (c == '"' || c == '\\') { char t[3] = {'\\', c, 0}; put(b, t); }
        else if (c < 32 || c == '<') putf(b, "\\u%04x", c);
        else { char t[2] = {c, 0}; put(b, t); }
    }
    put(b, "\"");
}
static void field(Buf *b, const char *k, const char *v) { putf(b, "%s:", k); js(b, v); put(b, ","); }
static void setText(Buf *b, const Row *r) {
    char w[24], t[48];
    put(b, "r:[");
    for (int i = 0; i < r->n; i++) {
        const SetRec *s = r->set[i];
        bool last = i == r->n - 1;
        if (s->secs) { fmtSecs(least(s), t); if (s->w) { char q[24]; snprintf(q, sizeof q, "%s", t); snprintf(t, sizeof t, "%s×%s", fmtW(s->w, w), q); } }
        else if (s->w) snprintf(t, sizeof t, "%s×%d", fmtW(s->w, w), least(s));
        else snprintf(t, sizeof t, last ? "%d reps" : "%d", least(s));
        js(b, t);
        put(b, ",");
    }
    put(b, "],");
}
void blockText(const BlockRec *k, char *b, size_t n) { // «9 min · 4 por minuto», de como se hizo
    int ex = 1;
    Exercise e[MAX_GROUP] = {{.fmt = k->fmt, .every = k->every}};
    for (int i = 0; i < MAX_GROUP - 1 && k->with[i][0]; i++) ex++;
    const Exercise *now = findExercise(k->code[0] ? k->code : k->ex);
    e[0].timed = now && now->timed;
    e[0].sets = k->fmt == FM_CIRC ? 1 : k->of / ex;
    e[0].repMax = k->fmt == FM_CIRC ? (now && now->fmt == FM_CIRC ? now->repMax : 0) : k->of ? k->plan / k->of : 0;
    if (k->fmt == FM_CIRC && ex == 1 && !e[0].repMax) snprintf(b, n, "%d min", k->every);
    else blkText(e, ex, b, n);
}
char *blockDone(const BlockRec *k, char *b, size_t n) { // «8 de 9 minutos»
    if (k->fmt == FM_CIRC) snprintf(b, n, TN(TX_SE_VUELTAS, k->full), k->full);
    else if (k->fmt == FM_LADDER) snprintf(b, n, T(TX_SE_PELDANOS), k->full, k->of);
    else snprintf(b, n, T(TX_SE_MINUTOS), k->full * k->every, k->of * k->every);
    return b;
}
char *dayExtra(int day, char *a, size_t n) {
    Diary d = diaryGet(day);
    char v[24], q[64];
    a[0] = 0;
    for (int i = 0; i < 3; i++) {
        q[0] = 0;
        if (i == 0 && webSel.weight && d.weight >= 0) snprintf(q, sizeof q, T(TX_SE_PESO), fmtW(d.weight, v));
        if (i == 1 && webSel.feel && d.feel >= 0) snprintf(q, sizeof q, "%s %d/5", T(TX_SE_SENS), d.feel);
        if (i == 2 && webSel.feel && d.recovery >= 0) snprintf(q, sizeof q, "%s %d/5", T(TX_RECUPERACION), d.recovery);
        if (q[0]) { size_t k = strlen(a); snprintf(a + k, n - k, "%s%s", k ? "  ·  " : "", q); }
    }
    return a;
}
static void dayJs(Buf *b, const Week *w, int t) {
    static Row r[32];
    static const Text DIAS[] = {TX_LUNES, TX_MARTES, TX_MIERCOLES, TX_JUEVES, TX_VIERNES, TX_SABADO, TX_DOMINGO};
    const Train *q = &w->train[t];
    int n = dayRows(q, w->from, r, 32);
    char a[160], d[48], q3[8];
    const Session *s = sessionOn(q->day, q->routine);
    bool any = false;
    for (int i = 0; i < n; i++) any |= r[i].c.was != NULL;
    for (int page = 0, i = 0; i < n; page++) {
        int left = n - i, k = cardCut(r, n, i);
        bool blocks = dayCali(r + i, n - i);
        q3[0] = 0;
        if (page || left > k) snprintf(q3, sizeof q3, " (%d)", page + 1);
        put(b, "{");
        field(b, "rutina", q->routine);
        snprintf(a, sizeof a, "%s, %s%s", T(DIAS[weekday(q->day)]), dateLong(q->day, false, d), q3);
        field(b, "dia", a);
        field(b, "min", s && s->secs > 0 ? hours(s->secs, d) : "");
        field(b, "mas", dayExtra(q->day, a, sizeof a));
        field(b, "pie0", T(blocks ? TX_SE_PIE_CASILLAS : TX_SE_PIE_KILOS));
        field(b, "pie1", T(blocks ? TX_SE_PIE_BLOQUES : any ? TX_SE_PIE_SEMANAS : TX_SE_PIE_PRIMERA));
        put(b, blocks ? "bl:[" : "ej:[");
        for (int j = i; j < i + k; j++) {
            const Row *x = &r[j];
            const Exercise *e = findExercise(x->key);
            put(b, "{");
            char name[MAX_GROUP * NAME_LEN];
            size_t c = snprintf(name, sizeof name, "%s", keyName(x->key));
            if (x->block) for (int g = 0; g < MAX_GROUP - 1 && x->block->with[g][0] && c < sizeof name; g++) c += snprintf(name + c, sizeof name - c, " + %s", keyName(x->block->with[g]));
            field(b, "n", name);
            char note[NOTE_LEN * 2] = "";
            if (webSel.notes) {
                c = snprintf(note, sizeof note, "%s", e ? e->note : "");
                for (int g = 0; x->block && g < MAX_GROUP - 1 && x->block->with[g][0]; g++) { // las de todo el bloque
                    const Exercise *o = findExercise(x->block->with[g]);
                    if (o && o->note[0] && c < sizeof note) c += snprintf(note + c, sizeof note - c, "%s%s", c ? " / " : "", o->note);
                }
            }
            field(b, "nota", note);
            if (blocks) {
                if (x->block) {
                    const BlockRec *q2 = x->block;
                    field(b, "f", q2->fmt == FM_EMOM ? "EMOM" : T(q2->fmt == FM_CIRC ? TX_BK_FMT_CIRC : TX_BK_FMT_LADDER));
                    blockText(q2, a, sizeof a); field(b, "p", a);
                    field(b, "h", blockDone(q2, a, sizeof a));
                    if (q2->plan) snprintf(a, sizeof a, T(TX_SE_REPS_DE), q2->reps, q2->plan); else snprintf(a, sizeof a, TN(TX_SE_REPS, q2->reps), q2->reps);
                    field(b, "r", a);
                    putf(b, "de:%d,mal:[", x->boxes ? x->of : 0);
                    for (int g = 0; g < x->of && g < 32; g++) if (x->bad >> g & 1) putf(b, "%d,", g + 1);
                    put(b, "]");
                } else {
                    field(b, "f", T(TX_SE_N_SERIES_DE));
                    field(b, "p", "");
                    int reps = 0, top = x->of > x->n ? x->of : x->n;
                    for (int g = 0; g < x->n; g++) reps += x->set[g]->secs ? 0 : least(x->set[g]);
                    snprintf(a, sizeof a, T(TX_SE_N_DE_SERIES), x->n, top); field(b, "h", a);
                    a[0] = 0;
                    if (reps) snprintf(a, sizeof a, TN(TX_SE_REPS, reps), reps);
                    field(b, "r", a);
                    putf(b, "de:%d,mal:[", top);
                    for (int g = x->n; g < top; g++) putf(b, "%d,", g + 1);
                    put(b, "]");
                }
            } else {
                setText(b, x);
                putf(b, "s:%s,", x->c.was ? x->c.sign > 0 ? "1" : x->c.sign < 0 ? "-1" : "0" : "null");
                field(b, "d", changeText(&x->c, false, a, sizeof a));
                a[0] = 0;
                if (x->of > x->n) snprintf(a, sizeof a, T(TX_SE_N_DE_SERIES), x->n, x->of);
                field(b, "f", a);
            }
            put(b, "},");
        }
        put(b, "]},");
        i += k;
    }
}
static void weekJs(Buf *b) {
    static Week w;
    char a[200], d[96], n[24];
    weekOf(webToday, &w);
    put(b, "const L={");
    static const struct { const char *k; Text t; } K[] = {{"semana", TX_SE_SEMANA}, {"dia", TX_SE_DIA_1}, {"dias", TX_SE_DIA_N}, {"total", TX_SE_EN_TOTAL}, {"series", TX_SE_SERIES}, {"sinMedia", TX_SE_SIN_MEDIA},
        {"mus", TX_SE_POR_MUSCULO}, {"solo", TX_SE_SOLO}, {"ent", TX_ENTRENO}, {"dur", TX_EX_LINEA}, {"cambios", TX_SE_SUBE_Y_BAJA}, {"sube", TX_SE_SUBE}, {"baja", TX_SE_BAJA}, {"igual", TX_SE_IGUAL}, {"todo", TX_SE_TODO_IGUAL}, {"nada", TX_SE_SIN_COMPARAR}, {"sin1", TX_SE_SIN_COMPARAR_T}, {"aun", TX_SE_SIN_COMPARAR_AUN},
        {"falta", TX_SE_SIN_HACER}, {"aparte", TX_SE_APARTE}, {"resumen", TX_RESUMEN}, {"guardar", TX_WEB_GUARDAR}, {"nota", TX_SE_NOTA}, {"titulo", TX_EXP_TARJETAS}, {"intro", TX_WEB_TARJETAS_INTRO}, {"pie", TX_WEB_TARJETAS_PIE}};
    for (size_t i = 0; i < sizeof K / sizeof *K; i++) field(b, K[i].k, T(K[i].t));
    putf(b, "};document.documentElement.lang='%s';const S={", lang == EN ? "en" : "es");
    field(b, "quien", profiles[active].name);
    field(b, "fechas", datesLong(w.from, w.to, d));
    putf(b, "dias:%d,series:%d,", w.days, w.sets);
    field(b, "tiempo", w.secs ? hours(w.secs, n) : "-");
    put(b, "media:[");
    for (int i = 0; i < 3; i++) { js(b, weekAvg(&w, i, a, sizeof a)); put(b, ","); }
    put(b, "],mus:[");
    for (int i = 0; i < w.nMus; i++) { put(b, "["); js(b, w.mus[i] < 0 ? T(TX_SE_OTROS) : muscleName[w.mus[i]][lang]); putf(b, ",%d,%d],", w.did[i], w.day[i]); }
    put(b, "],");
    a[0] = 0;
    size_t k = 0;
    if (w.blocks) {
        k = snprintf(a, sizeof a, TN(TX_SE_BLOQUES, w.blocks), w.blocks);
        if (w.mins[1]) k += snprintf(a + k, sizeof a - k, " · "), k += snprintf(a + k, sizeof a - k, T(TX_SE_MINUTOS), w.mins[0], w.mins[1]);
        if (w.rungs[1]) k += snprintf(a + k, sizeof a - k, " · "), k += snprintf(a + k, sizeof a - k, T(TX_SE_PELDANOS), w.rungs[0], w.rungs[1]);
        if (w.laps) k += snprintf(a + k, sizeof a - k, " · "), k += snprintf(a + k, sizeof a - k, TN(TX_SE_VUELTAS, w.laps), w.laps);
    }
    field(b, "ademas", a);
    const Trend *top[3];
    int nTop = weekTop(&w, top);
    put(b, "cambios:[");
    for (int i = 0; i < nTop; i++) { putf(b, "[%d,", top[i]->sign); js(b, keyName(top[i]->key)); put(b, ","); js(b, changeText(top[i], true, a, sizeof a)); put(b, "],"); }
    put(b, "],");
    field(b, "mas", weekRest(&w, a, sizeof a));
    putf(b, "compara:%d,falta:[", w.compared);
    for (int i = 0; i < 2 && weekMissing(&w, i, a, sizeof a); i++) { js(b, a); put(b, ","); }
    put(b, "],");
    field(b, "aparte", weekApart(&w, a, sizeof a));
    put(b, "},D=[");
    for (int t = 0; t < w.nTrain; t++) dayJs(b, &w, t);
    put(b, "];\n");
}

// ---------- Paginas ----------
static void html(Buf *b, const char *s) { for (; *s; s++) { char c[2] = {*s, 0}; put(b, *s == '<' ? "&lt;" : *s == '&' ? "&amp;" : *s == '"' ? "&quot;" : c); } }
static void link_(Buf *b, const char *href, Text t, Text about, bool small) {
    putf(b, "<a%s href=/%s>", small ? " class=c" : "", href);
    html(b, T(t));
    put(b, "</a>");
    if (about != NTEXT) { put(b, "<p class=q>"); html(b, T(about)); }
}
static bool diaryAny(void) { return diaryFirst() >= 0 || nExtras; }
int webDays(void) {
    int n = 0, a = diaryFirst(), z = nExtras ? extras[0].day : -1;
    const Extra *x[1];
    for (int day = a < 0 || (z >= 0 && z < a) ? z : a; day >= 0 && day <= webToday; day++) { Diary d = diaryGet(day); n += diaryCount(&d) || d.notes[0] || extrasOn(day, x, 1); }
    return n;
}
static void page(Buf *b) {
    static const Text NAME[NWEB] = {TX_EXP_TARJETAS, TX_EXP_ENTRENOS, TX_EXP_DIARIO, TX_EXP_TODO};
    char t[200], d[96];
    putf(b, "<!doctype html><html lang=%s><meta charset=utf-8><meta name=viewport content=\"width=device-width\"><title>Training Academy 3DS</title><style>"
        "body{font:500 18px system-ui;background:#fff6d6;color:#5c282e;margin:0}header{background:#ffa81c;border-bottom:4px solid #a85c10;padding:14px 18px;font-weight:700;font-size:23px;color:#4a1c22}"
        "main{padding:4px 18px 30px;max-width:26em;margin:auto}p{line-height:1.35;margin:14px 0}h2{font-size:20px;margin:28px 0 8px}small{font-size:15px;color:#7a4a2c}"
        "a{display:block;text-align:center;background:#ffe03c;color:#a82c0c;border:3px solid #e27c10;box-shadow:3px 4px 0 #946838;font-weight:700;font-size:20px;padding:13px;border-radius:14px;margin:18px 3px 0 0;text-decoration:none}"
        "a.c{background:#fff9e6;color:#5c282e;border-color:#d49e48;font-size:17px;padding:10px}p.q{margin:9px 2px 0;font-size:16px}</style><header>", lang == EN ? "en" : "es");
    html(b, T(NAME[webSel.what]));
    put(b, "</header><main><p><b>");
    if (webSel.what == WEB_ALL) snprintf(t, sizeof t, "%s, %s.", profiles[active].name, dateLong(webToday, false, d));
    else if (webSel.what == WEB_SETS) { int k = snprintf(t, sizeof t, TN(TX_COPIA_SERIES, nSets), nSets); if (nSets) snprintf(t + k, sizeof t - k, ", %s.", datesLong(sets[0].day, sets[nSets - 1].day, d)); }
    else snprintf(t, sizeof t, "%s.", profiles[active].name);
    html(b, t);
    put(b, "</b> ");
    html(b, T(TX_WEB_DESCARGA));
    if (webSel.what != WEB_DIARY && nSets) {
        link_(b, "hevy.csv", TX_WEB_HEVY, TX_WEB_HEVY_QUE, false);
        link_(b, "para-hevy.csv", TX_WEB_PARA_HEVY, TX_WEB_PARA_HEVY_QUE, false);
        if (webHistory) { put(b, "<p class=q><b>"); int n = hevyCsv(NULL, true); snprintf(t, sizeof t, TN(TX_WEB_NUEVOS, n), n); html(b, t); put(b, "</b>"); }
        link_(b, "entrenos.csv", TX_WEB_MUSCULO, TX_WEB_MUSCULO_QUE, false);
    }
    if (webSel.what != WEB_SETS && diaryAny()) {
        link_(b, "diario.csv", TX_EXP_DIARIO, NTEXT, false);
        put(b, "<p class=q>");
        html(b, T(webSel.weight ? webSel.notes ? TX_WEB_CON_LOS_DOS : TX_WEB_CON_PESO : webSel.notes ? TX_WEB_CON_NOTAS : TX_WEB_SIN_LOS_DOS));
    }
    if (webSel.what == WEB_ALL) {
        if (sessionAt(0)) link_(b, "tiempos.csv", TX_WEB_TIEMPOS_CSV, NTEXT, false);
        put(b, "<h2>"); html(b, T(TX_WEB_COPIA)); put(b, "</h2><p>"); html(b, T(TX_WEB_COPIA_QUE));
        static const char *const RAW[] = {"series", "diario", "tiempos", "bloques", "extras"};
        for (int i = 0; i < 5; i++) {
            if (i == 1 && !(webSel.weight && webSel.notes)) continue;
            snprintf(t, sizeof t, "%s/%s.csv", dataDir, RAW[i]);
            FILE *f = fopen(t, "rb");
            if (!f) continue;
            fclose(f);
            putf(b, "<a class=c href=/copia/%s.csv>%s.csv</a>", RAW[i], RAW[i]);
        }
        if (!(webSel.weight && webSel.notes)) { put(b, "<p class=q>"); html(b, T(TX_WEB_COPIA_DIARIO)); }
    }
    put(b, "<p><small>");
    html(b, T(TX_WEB_PIE));
    put(b, "</small></main>");
}
static void download(WebOut *o, const char *name) { o->type = "text/csv"; snprintf(o->file, sizeof o->file, "%s", name); }
void webGet(const char *path, WebOut *o) {
    memset(o, 0, sizeof *o);
    o->status = 404;
    o->type = "text/plain";
    Buf b = {0};
    bool all = webSel.what == WEB_ALL, workouts = all || webSel.what == WEB_SETS, diary = all || webSel.what == WEB_DIARY;
    cols = 0;
    if (!strcmp(path, "/")) {
        o->type = "text/html";
        if (webSel.what == WEB_CARDS) { snprintf(o->disk, sizeof o->disk, "%s/tarjetas.html", webRom); o->status = 200; return; }
        page(&b);
    } else if (webSel.what == WEB_CARDS && !strcmp(path, "/semana.js")) { o->type = "text/javascript"; weekJs(&b); }
    else if (workouts && nSets && !strcmp(path, "/hevy.csv")) { download(o, lang == EN ? "workouts-hevy.csv" : "entrenos-hevy.csv"); hevyCsv(&b, false); }
    else if (workouts && nSets && !strcmp(path, "/para-hevy.csv")) { download(o, lang == EN ? "into-hevy.csv" : "para-hevy.csv"); hevyCsv(&b, true); }
    else if (workouts && nSets && !strcmp(path, "/entrenos.csv")) { download(o, lang == EN ? "workouts.csv" : "entrenos.csv"); put(&b, "\xEF\xBB\xBF"); setsCsv(&b); }
    else if (diary && diaryAny() && !strcmp(path, "/diario.csv")) { download(o, lang == EN ? "diary.csv" : "diario.csv"); put(&b, "\xEF\xBB\xBF"); diaryCsv(&b); }
    else if (all && sessionAt(0) && !strcmp(path, "/tiempos.csv")) { download(o, lang == EN ? "times.csv" : "tiempos.csv"); put(&b, "\xEF\xBB\xBF"); timesCsv(&b); }
    else if (all && !strncmp(path, "/copia/", 7)) {
        static const char *const RAW[] = {"series.csv", "tiempos.csv", "bloques.csv", "extras.csv", "diario.csv"};
        for (int i = 0; i < 5; i++) {
            if (strcmp(path + 7, RAW[i]) || (i == 4 && !(webSel.weight && webSel.notes))) continue;
            char f[64];
            snprintf(o->disk, sizeof o->disk, "%s/%s", dataDir, RAW[i]);
            FILE *q = fopen(o->disk, "rb");
            if (!q) { o->disk[0] = 0; return; } // aun no hay
            fclose(q);
            snprintf(f, sizeof f, "perfil%d-%s", profiles[active].id, RAW[i]);
            download(o, f);
            o->status = 200;
        }
        return;
    }
    if (!b.p || b.bad) { free(b.p); o->file[0] = 0; o->type = "text/plain"; return; }
    o->mem = b.p;
    o->len = b.n;
    o->status = 200;
}
