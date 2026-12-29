// Lo que se lleva el movil: tarjetas, hojas de calculo, y que no salga nada que no se haya elegido. Deja las paginas en /tmp/btw/ para mirarlas.
#include "../source/web.h"
#include <assert.h>
#include <stdio.h>
#include <stdlib.h>
#include <string.h>
#include <unistd.h>
static char err[160];
enum { D = 20816 }; // martes 2026-12-29
static void again(void) { assert(loadProfiles("Marta", err, sizeof err) && !err[0]); extraForget(); }
static char *get(const char *p, int want) { // lo que recibiria; se queda hasta el siguiente
    static char *old; static char none[1] = ""; WebOut o; free(old); old = NULL; webGet(p, &o); assert(o.status == want);
    if (o.disk[0]) { assert(!o.mem); FILE *f = fopen(o.disk, "rb"); assert(f); old = calloc(1, 1 << 20); fread(old, 1, (1 << 20) - 1, f); fclose(f); return old; }
    if (want == 404) { assert(!o.mem && !o.file[0]); return none; }
    assert(strlen(o.mem) == o.len); return old = o.mem;
}
static void dump(const char *dir, const char *p, const char *as) { char f[200]; snprintf(f, sizeof f, "/tmp/btw/%s", dir); (void)!system("mkdir -p /tmp/btw"); char c[240]; snprintf(c, sizeof c, "mkdir -p %s", f); assert(!system(c)); snprintf(c, sizeof c, "%s/%s", f, as); FILE *o = fopen(c, "wb"); fputs(get(p, 200), o); fclose(o); }
static const char *const PATHS[] = {"/", "/semana.js", "/hevy.csv", "/para-hevy.csv", "/entrenos.csv", "/diario.csv", "/tiempos.csv", "/copia/series.csv", "/copia/tiempos.csv", "/copia/bloques.csv", "/copia/extras.csv", "/copia/diario.csv"};
static void only(const char *ok) { for (int i = 0; i < 12; i++) { char q[40]; snprintf(q, sizeof q, " %s ", PATHS[i]); get(PATHS[i], strstr(ok, q) ? 200 : 404); } }
static void train(int day, int r, int plus, int skip) {
    assert(startSession(routines[r].name, day * 86400LL + 18 * 3600 + 300));
    for (int i = 0; i < routines[r].n; i++) for (int k = 1; k <= routines[r].ex[i].sets - (i == skip); k++) {
        const Exercise *e = &routines[r].ex[i]; SetRec s = {.day = day, .set = k, .w = e->eq == EQ_BODY ? 0 : 2000 + 500 * i + (i == 1 ? plus * 250 : 0), .reps = e->timed ? 0 : 10 + (i == 0) * plus - (i == 3) * plus, .rir = 2, .secs = e->timed ? 40 + plus : 0};
        strcpy(s.routine, routines[r].name); strcpy(s.ex, e->name); strcpy(s.code, e->code); assert(putSet(&s)); assert(touchSession(day * 86400LL + 18 * 3600 + 300 + (i * 3 + k) * 240));
    }
    assert(endSession(day * 86400LL + 18 * 3600 + 300 + 3500));
}
static void block(int day, const char *ex, const char *code, Format f, int every, int of, int plan, int bad) {
    BlockRec b = {.day = day, .fmt = f, .every = every, .of = of, .plan = plan, .reps = plan - (bad ? 1 : 0), .full = of - (bad ? 1 : 0), .secs = 600}; strcpy(b.routine, "Calis"); strcpy(b.ex, ex); strcpy(b.code, code); assert(putBlock(&b));
    for (int k = 1; k <= of; k++) { SetRec s = {.day = day, .set = k, .reps = (f == FM_LADDER ? (k - 1) % every + 1 : plan / of) - (k == bad)}; strcpy(s.routine, "Calis"); strcpy(s.ex, ex); strcpy(s.code, code); assert(putSet(&s)); }
}
int main(void) {
    setbuf(stdout, NULL);
    lang = ES; assert(!system("rm -rf /tmp/btw /tmp/btwd; mkdir -p /tmp/btwd")); strcpy(baseDir, "/tmp/btwd"); strcpy(webRom, "romfs"); webToday = D; again();
    for (int w = 0; w < NWEB; w++) { webSel = (WebSel){.what = w}; only(w == WEB_CARDS ? " /  /semana.js " : " / "); } // sin datos, ninguna hoja vacia
    static Week w; weekOf(D, &w); assert(!w.nTrain && !w.sets && w.avgDays == -1 && !w.compared);
    int sun = D - 2;
    for (int k = 4; k >= 1; k--) for (int r = 0; r < 3; r++) train(sun - k * 7 + r * 2 - 5, r, 0, -1);
    train(D - 5, 0, 1, 1); train(D - 3, 1, 1, -1); train(D - 1, 2, 1, -1);
    { FILE *f = fopen("/tmp/btwd/rutina.txt", "ab"); assert(f); fputs("\n[Calis]\n# bloque escalera 2\nDominadas | corporal | 8 | 1-2 | - |  |  | CA01\nDominadas negativas | corporal | 5 | 3 | - |  |  | CA06\n# bloque emom 1\nRemo invertido | corporal | 9 | 5 | - |  |  | CA08\n", f); fclose(f); } again();
    for (int i = 0; i < nRoutines; i++) printf("%s %d\n", routines[i].name, routines[i].n);
    assert(startSession("Calis", D * 86400LL + 10 * 3600)); block(D, "Dominadas", "CA01", FM_LADDER, 2, 8, 12, 0);
    for (int k = 1; k <= 4; k++) { SetRec s = {.day = D, .set = k, .reps = 3, .rir = 1}; strcpy(s.routine, "Calis"); strcpy(s.ex, "Dominadas negativas"); strcpy(s.code, "CA06"); assert(putSet(&s)); }
    block(D, "Remo invertido", "CA08", FM_EMOM, 1, 9, 45, 7); assert(endSession(D * 86400LL + 10 * 3600 + 2500));
    extraAdd(D, "CO01"); extraAdd(D, "CO01"); extraAdd(D - 1, "CO07"); extraAdd(D - 1, "CO15"); for (int i = 0; i < 4; i++) { extraAdd(D - i, "MO02"); extraAdd(D - i, "MO01"); } extraAdd(D - 8, "CO01"); extraAdd(D, "CA08"); assert(extrasFlush());
    Diary d = diaryGet(D); d.weight = 7214; d.recovery = 3; d.feel = 4; d.steps = 8000; d.water = 150; d.cardio = 1; strcpy(d.training, "Calis"); d.type = 0; strcpy(d.notes, "=SECRETO; con \"comillas\""); assert(diaryPut(&d));
    d = diaryGet(D - 20); d.weight = 7300; assert(diaryPut(&d)); assert(tidyData());
    weekOf(D, &w);
    printf("%d %d %d %d b%d %d/%d %d/%d walk%d mob%d t%d up%d down%d part%d off%d secs%d\n", w.from, w.days, w.nTrain, w.sets, w.blocks, w.mins[0], w.mins[1], w.rungs[0], w.rungs[1], w.walk, w.mob, w.touches, w.nUp, w.nDown, w.nPart, w.nOff, w.secs);
    assert(w.from == D - 6 && w.days == 4 && w.nTrain == 4 && w.sets == 12 - 1 + 12 + 12 + 4 && w.blocks == 2 && w.mins[0] == 8 && w.mins[1] == 9 && w.rungs[0] == 8 && w.walk == 20 && w.mob == 4 && w.touches == 5);
    assert(w.compared && w.nUp >= 4 && w.nDown == 2 && w.nPart == 2 && w.nOff == 0); assert(w.secs == 3 * 3500 + 2500);
    const Trend *top[3]; assert(weekTop(&w, top) == 3 && top[0]->sign > 0 && top[1]->sign > 0 && top[2]->sign < 0);
    char b[256]; int n = 0; for (int i = 0; i < w.nMus; i++) n += w.did[i]; assert(n == w.sets); printf("%s / %s / %s / %s\n", weekRest(&w, b, 60), weekMissing(&w, 0, b + 60, 80), weekApart(&w, b + 140, 60), weekAvg(&w, 1, b + 200, 40));
    Row r[32]; assert(dayRows(&w.train[3], w.from, r, 32) == 3 && dayCali(r, 3) && r[2].boxes && r[2].bad == 1u << 6 && r[0].boxes && !r[0].bad && r[1].n == 4 && r[1].of == 5); assert(dayRows(&w.train[0], w.from, r, 32) == 4 && !dayCali(r, 4) && r[0].c.sign == 1 && r[1].n == 2 && r[1].of == 3);
    // un entreno sin acabar no sale
    // cada pagina, solo lo suyo; el peso y las notas, solo marcados; la copia del diario, con los dos
    for (int l = 0; l < 2; l++) { lang = l; webHistory = NULL;
        const char *L = l ? "en" : "es"; char q[40];
        for (int m = 0; m < 8; m++) {
            WebSel s = {.weight = m & 1, .notes = m >> 1 & 1, .feel = m >> 2 & 1};
            webSel = s; webSel.what = WEB_CARDS; only(" /  /semana.js "); char *t = get("/semana.js", 200); assert(!!strstr(t, l ? "72.14" : "72,14") == s.weight && !!strstr(t, " 4/5") == s.feel && !strstr(t, "SECRETO"));
            webSel = s; webSel.what = WEB_SETS; only(" /  /hevy.csv  /para-hevy.csv  /entrenos.csv "); for (int i = 0; i < 5; i++) if (i != 1) { t = get(PATHS[i], 200); assert(!strstr(t, "72,1") && !strstr(t, "72.1") && !strstr(t, "SECRETO")); }
            webSel = s; webSel.what = WEB_DIARY; only(" /  /diario.csv "); t = get("/diario.csv", 200); assert(!!strstr(t, l ? "72.14" : "72,14") == s.weight && !!strstr(t, l ? "Weight" : "Peso") == s.weight && !!strstr(t, "SECRETO") == s.notes && !!strstr(t, l ? "Notes" : "Notas") == s.notes && !!strstr(t, "2026-12-09") == s.weight);
            { int cols = -1; for (char *p = t + 3; *p;) { int c = 0; bool in = false; for (; *p != '\n'; p++) { if (*p == '"') in = !in; if (!in && *p == (l ? ',' : ';')) c++; } p++; assert(cols < 0 || c == cols); cols = c; } assert(cols == 11 + s.weight + s.notes + NQUICK); }
            webSel = s; webSel.what = WEB_ALL; only(s.weight && s.notes ? " /  /hevy.csv  /para-hevy.csv  /entrenos.csv  /diario.csv  /tiempos.csv  /copia/series.csv  /copia/tiempos.csv  /copia/bloques.csv  /copia/extras.csv  /copia/diario.csv " : " /  /hevy.csv  /para-hevy.csv  /entrenos.csv  /diario.csv  /tiempos.csv  /copia/series.csv  /copia/tiempos.csv  /copia/bloques.csv  /copia/extras.csv ");
            t = get("/", 200); assert(!!strstr(t, "/copia/diario.csv") == (s.weight && s.notes));
        }
        const char *bad[] = {"/copia/../ajustes.txt", "/copia/", "/copia/rutina.txt", "/ajustes.txt", "/copia/series.csv.bak", "/../series.csv", "/series.csv", "/hevy.csv?", "", "/copia/perfil.txt"}; for (int i = 0; i < 10; i++) get(bad[i], 404);
        webSel = (WebSel){.what = WEB_CARDS}; snprintf(q, sizeof q, "tarjetas-%s", L); dump(q, "/", "index.html"); dump(q, "/semana.js", "semana.js");
        webSel = (WebSel){WEB_CARDS, true, true, true}; snprintf(q, sizeof q, "mas-%s", L); dump(q, "/", "index.html"); dump(q, "/semana.js", "semana.js");
        webSel = (WebSel){.what = WEB_ALL}; snprintf(q, sizeof q, "todo-%s", L); dump(q, "/", "index.html"); dump(q, "/entrenos.csv", "entrenos.csv"); dump(q, "/diario.csv", "diario.csv"); dump(q, "/tiempos.csv", "tiempos.csv"); dump(q, "/hevy.csv", "hevy.csv"); dump(q, "/para-hevy.csv", "para-hevy.csv");
        webSel = (WebSel){.what = WEB_SETS}; snprintf(q, sizeof q, "entrenos-%s", L); dump(q, "/", "index.html");
        webSel = (WebSel){.what = WEB_DIARY, .notes = true}; snprintf(q, sizeof q, "diario-%s", L); dump(q, "/", "index.html"); dump(q, "/diario.csv", "diario.csv");
    }
    // el de meter en Hevy no repite lo que vino de alli
    lang = ES; webSel = (WebSel){.what = WEB_SETS}; { char h[200], x[12]; int y, m, dd; civilFromDay(D - 5, &y, &m, &dd); snprintf(x, sizeof x, "%04d-%02d-%02d", y, m, dd); snprintf(h, sizeof h, "T;%s;%s;18:05;3500\n", x, routines[0].name); webHistory = h; assert(!strstr(get("/para-hevy.csv", 200), x) && strstr(get("/hevy.csv", 200), "24 Dec 2026, 18:05") && strstr(get("/entrenos.csv", 200), x) && strstr(get("/", 200), "Lleva 15 entrenos")); webHistory = NULL; }
    puts("web: todo correcto");
}
