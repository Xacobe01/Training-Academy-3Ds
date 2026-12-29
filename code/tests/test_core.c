#include <time.h>
#include "../source/core.h"
#include <assert.h>
#include <stdio.h>
#include <stdlib.h>
#include <string.h>
#include <sys/stat.h>
#include <unistd.h>
static const char VIDEO[] =
"[EMPUJES]\n"
"Press plano o vertical | maquina | 2 | 8-12 | 1-2 | Máquina convergente\n"
"Elevaciones laterales | mancuernas | 2 | 8-12 | 1-2 |\n"
"Press inclinado (multipower) | barra | 2 | 8-12 | 1-2 |\n"
"Elevación lateral unilateral | maquina | 2 | 8-12 | 1-2 |\n"
"Press inclinado Prime (estiramiento) | prime | 2 | 8-12 | 1-2 | Máquina Prime\n"
"Bíceps predicador | maquina | 2 | 8-12 | 1-2 |\n"
"Aperturas de pecho sentado | maquina | 2 | 8-12 | 1-2 |\n"
"Curl de bíceps banco 45º | mancuernas | 2 | 8-12 | 1-2 |\n"
"Crunch abdominal | maquina | 2 | 8-12 | 1-2 |\n"
"\n"
"[TIRONES]\n"
"Jalón al pecho | maquina | 2 | 8-12 | 1-2 |\n"
"Remo en máquina | maquina | 2 | 8-12 | 1-2 |\n"
"Jalón unilateral | maquina | 2 | 8-12 | 1-2 |\n"
"Remo con barra | barra | 2 | 8-12 | 1-2 |\n"
"Pájaros en máquina | maquina | 2 | 8-12 | 1-2 | Nota de prueba\n"
"Extensión de tríceps en polea | maquina | 2 | 8-12 | 1-2 |\n"
"Tríceps por encima de la cabeza | maquina | 2 | 8-12 | 1-2 | Polea\n"
"Encogimientos | mancuernas | 2 | 8-12 | 1-2 | Trapecio\n"
"\n"
"[PIERNA A]\n"
"Sentadilla hack | barra | 2 | 8-12 | 1-2 |\n"
"Extensión de cuádriceps | maquina | 2 | 8-12 | 1-2 |\n"
"Curl femoral sentado | maquina | 2 | 8-12 | 1-2 |\n"
"Prensa | maquina | 2 | 8-12 | 1-2 |\n"
"Aductores | maquina | 2 | 8-12 | 1-2 |\n"
"Gemelo de pie | maquina | 2 | 8-12 | 1-2 |\n"
"\n"
"[TORSO COMPLETO]\n"
"Press inclinado (multipower) | barra | 2 | 8-12 | 1-2 |\n"
"Jalón al pecho | maquina | 2 | 8-12 | 1-2 |\n"
"Press militar con mancuernas | mancuernas | 2 | 8-12 | 1-2 |\n"
"Remo en máquina | maquina | 2 | 8-12 | 1-2 |\n"
"Elevaciones laterales | mancuernas | 2 | 8-12 | 1-2 |\n"
"Curl martillo | mancuernas | 2 | 8-12 | 1-2 |\n"
"Extensión de tríceps en polea | maquina | 2 | 8-12 | 1-2 |\n"
"\n"
"[PIERNA B]\n"
"Peso muerto rumano | barra | 2 | 8-12 | 1-2 |\n"
"Curl femoral tumbado | maquina | 2 | 8-12 | 1-2 |\n"
"Hip thrust | barra | 2 | 8-12 | 1-2 |\n"
"Extensión de cuádriceps | maquina | 2 | 8-12 | 1-2 |\n"
"Abductores | maquina | 2 | 8-12 | 1-2 |\n"
"Gemelo sentado | maquina | 2 | 8-12 | 1-2 |\n";
static void put(int day, const char *r, const char *e, int s, int w, int reps) {
    SetRec x = {.day = day, .set = s, .w = w, .reps = reps, .rir = 1};
    strcpy(x.routine, r); strcpy(x.ex, e);
    assert(putSet(&x));
}
static int lines(const char *n) {
    char p[300]; snprintf(p, sizeof p, "%s/%s", dataDir, n);
    FILE *f = fopen(p, "r"); assert(f);
    int c, k = 0; while ((c = fgetc(f)) != EOF) k += c == '\n';
    fclose(f); return k;
}
static void spit(const char *n, const char *t, const char *mode) {
    char p[200]; snprintf(p, 200, "%s/%s", dataDir, n);
    FILE *f = fopen(p, mode); fputs(t, f); fclose(f);
}
static void line80(const char *file, const char *text) {
    char p[300]; snprintf(p, sizeof p, "%s/%s", baseDir, file);
    FILE *f = fopen(p, "w"); assert(f); fputs(text, f); fclose(f);
}
static Exercise ex80(const char *n, Equip eq) { Exercise e = {.eq = eq, .sets = 4}; strcpy(e.name, n); return e; }
static int units(const Pins *p) { int n = 0; for (int b = 0; b < 3; b++) for (int i = 0; i < NDISC; i++) n += p->n[b][i]; return n; }
static int moved(const Pins *a, const Pins *b) { int n = 0; for (int k = 0; k < 3; k++) for (int i = 0; i < NDISC; i++) n += abs(a->n[k][i] - b->n[k][i]); return n; }
static int onBar(const Pins *p, int b) { int n = 0; for (int i = 0; i < NDISC; i++) n += p->n[b][i]; return n; }
static void roomAndSteps(void) {
    char e[200] = ""; Exercise x[3]; int most = 0;
    system("rm -rf /tmp/bt81"); strcpy(baseDir, "/tmp/bt81"); assert(loadProfiles("a", e, sizeof e) && !e[0]);
    x[0] = ex80("Prensa de piernas", EQ_MACHINE); x[1] = ex80("Press declinado en máquina", EQ_MACHINE); x[2] = ex80("Barra", EQ_BAR);
    for (int k = 0; k < 3; k++) for (int from = cfg.bar; from <= 75000; from += 250) { // de cada peso, 15 veces + y luego de vuelta, siempre desde la misma carga
        SetRec s = {.w = from}; fixLoad(&x[k], &s);
        int cap = barRoom(&x[k], 0) + (k < 2 ? barRoom(&x[k], 1) : 0), full = 2500 * 2 * cap + (k == 2 ? cfg.bar : 0);
        if (from > full) continue;
        for (int i = 0, w = from; i < 15; i++) {
            w = nextWeight(&x[k], w, 1); Pins p = s.pins; moveLoad(&x[k], w, &p);
            int c[NDISC], fresh = 0; platesPerSide(k == 2 ? (w - cfg.bar) / 2 : w / 2, c); for (int j = 0; j < NDISC; j++) fresh += c[j];
            assert(onBar(&p, 0) <= barRoom(&x[k], 0) && onBar(&p, 1) <= (k < 2 ? barRoom(&x[k], 1) : 0));
            if (fresh > cap) continue;
            assert(loadFits(&x[k], w, &p)); if (units(&p) - fresh > most) most = units(&p) - fresh;
        }
    }
    printf("discos de mas frente a cargar de cero: %d\n", most);
    { SetRec s = {.w = 4000}; fixLoad(&x[1], &s); Pins p = s.pins; moveLoad(&x[1], 5500, &p); assert(units(&p) == 3); }
    for (int w = 0; w <= 40000; w += 125) { Pins p = {0}; int c[NDISC]; platesPerSide(w, c); for (int i = 0; i < NDISC; i++) p.n[i % 3][i] = c[i]; Pins o = p; normalSplit(&p);
        assert(pinsTotal(&p) == w); assert(!memcmp(&o, &p, sizeof o) || (onBar(&p, 0) <= 8 && onBar(&p, 1) <= 8)); }
    // muchos discos en el archivo: ninguno se pierde
    { SetRec s = {.day = 20812, .set = 1, .w = 1, .reps = 5}; strcpy(s.routine, routines[0].name); strcpy(s.ex, "Raro"); memset(&s.pins, 9, sizeof s.pins); assert(putSet(&s) && loadProfiles("a", e, sizeof e)); SetRec *r = findSet(20812, s.routine, "Raro", 1); assert(r && !memcmp(&r->pins, &s.pins, sizeof s.pins)); }
    // las notas y lo que no se entiende se conservan
    FILE *f = fopen("/tmp/bt81/maquinas.txt", "wb"); fputs("\xEF\xBB\xBF# mi nota\r\nPrensa de piernas | discos | cada 5 | 0 | 0 | total | 2 | prensa\r\nRota | plcas | cada 5\r\n\r\nRemo | polea | 5 10\r\nPrensa de piernas | polea | cada 1\r\n# fin", f); fclose(f);
    e[0] = 0; loadProfiles("a", e, sizeof e); assert(strstr(e, "línea 3") && machineOf("Remo") && machineOf("Prensa de piernas")->kind == LOAD_DISCS);
    Machine m = *machineOf("Prensa de piernas"); m.step = 250; assert(putMachine(&m) && dropMachine("Remo")); m = newMachine("Nueva"); assert(putMachine(&m));
    char b[1000] = ""; f = fopen("/tmp/bt81/maquinas.txt", "rb"); b[fread(b, 1, 999, f)] = 0; fclose(f);
    assert(strstr(b, "# mi nota") && strstr(b, "Rota | plcas | cada 5") && strstr(b, "# fin\nNueva | ") && strstr(b, "cada 2,5") && !strstr(b, "Remo") && !strstr(b, "cada 1"));
    e[0] = 0; loadProfiles("a", e, sizeof e); assert(machineOf("Nueva") && !machineOf("Remo") && machineOf("Prensa de piernas")->step == 250);
}
static void sevenDiscs(void) { // el minimo de verdad, probando todas las combinaciones, contra moveLoad
    Exercise e = {.eq = EQ_PRIME, .name = "x"};
    int c[NDISC];
    assert(NDISC == 7 && platesPerSide(3000, c) == 0 && c[0] == 1 && c[4] == 1);
    for (int t = 0; t < 60; t++) {
        Pins p = {0}, o; int want = rand() % 81 * 125, best = 1 << 30, d[NDISC];
        for (int i = 0; i < NDISC; i++) p.n[0][i] = rand() % 3;
        o = p;
        for (int m = 0; m < 117649; m++) {
            int rest = want - pinsTotal(&o), n = 0, q = m; bool ok = true;
            for (int i = 1; i < NDISC; i++, q /= 7) { d[i] = q % 7 - 3; rest -= d[i] * DISC[i]; n += abs(d[i]); ok &= o.n[0][i] + d[i] >= 0; }
            if (rest % DISC[0] || !ok || o.n[0][0] + rest / DISC[0] < 0) continue;
            n += abs(rest / DISC[0]); if (n < best) best = n;
        }
        moveLoad(&e, want, &p);
        assert(pinsTotal(&p) == want && moved(&o, &p) <= best);
    }
    Pins z = {0}; clock_t a = clock(); for (int i = 0; i < 400; i++) moveLoad(&e, i * 7919 % 400 * 125, &z); 
    printf("moveLoad: %.1f us de media\n", (clock() - a) * 1e6 / CLOCKS_PER_SEC / 400);
}
static char *slurp9b(const char *p) { static char b[4096]; FILE *f = fopen(p, "rb"); assert(f); b[fread(b, 1, sizeof b - 1, f)] = 0; fclose(f); return b; }
static const char GEAR[] = "# fichas inventadas\n\nPress declinado en máquina | discos | cada 2,5 | 0 | 0 | total | 2 | declinado\nPrensa de piernas | discos | cada 5 | 0 | 0 | total | 2 | prensa\n"
"Extensión de cuádriceps | placas | 10 17 24 31 38 45 52 59 66 73 80 87 94 101 108 | 0 | 0 | total | 1 | cuadriceps\nJalón al pecho | polea | 10 17 24 31 38 45 52 59 66 73 80 87 94 101 108 | 3 | 0 | total | 1 | jalon\n"
"Remo sentado en polea | polea | cada 5 | 0 | 0 | total | 1 | remo\nGlúteos | placas | cada 5 | 0 | 0 | total | 1 | gluteos\n";
static void machineTests(void) {
    char e[200] = "", b[512];
    system("rm -rf /tmp/bt80"); strcpy(baseDir, "/tmp/bt80"); assert(loadProfiles("a", e, sizeof e) && !e[0]);
    assert(access("/tmp/bt80/maquinas.txt", F_OK) == 0);
    for (int r = 0; r < nRoutines; r++) for (int i = 0; i < routines[r].n; i++) { Exercise *x = &routines[r].ex[i]; assert((x->eq == EQ_MACHINE) == (machineOf(x->name) != NULL) && !x->nPlan); } // las de ejemplo, con ficha y sin kilos
    system("rm -rf /tmp/bt80"); factoryGear = GEAR; assert(loadProfiles("a", e, sizeof e) && !e[0]); factoryGear = NULL; { char *t = slurp9b("/tmp/bt80/maquinas.txt"); assert(!strncmp(t, "# fichas inventadas", 19)); }
    Exercise j = ex80("Jalón al pecho", EQ_MACHINE), q = ex80("Extensión de cuádriceps", EQ_MACHINE), no = ex80("Otra", EQ_MACHINE), pr = ex80("Prensa de piernas", EQ_MACHINE), de = ex80("Press declinado en máquina", EQ_MACHINE), ba = ex80("Curl predicador con barra", EQ_BAR), pm = ex80("P", EQ_PRIME);
    assert(nextWeight(&j, 3800, 1) == 4100 && nextWeight(&j, 4100, 1) == 4500 && nextWeight(&j, 4500, -1) == 4100 && nextWeight(&j, 4000, 1) == 4100 && nextWeight(&j, 4000, -1) == 3800);
    assert(nextWeight(&q, 7300, 1) == 8000 && nextWeight(&q, 10800, 1) == 10800 && nextWeight(&q, 1000, -1) == 1000 && nextWeight(&q, 0, 1) == 1000);
    assert(nextWeight(&pr, 0, 1) == 500 && nextWeight(&pr, 12200, 1) == 12500 && nextWeight(&pr, 12200, -1) == 12000 && nextWeight(&pr, 500, -1) == 500);
    assert(nextWeight(&no, 1000, 1) == 1000 + cfg.step && nextWeight(&no, 100, -1) == 0); // sin ficha, como siempre
    { bool x; const Machine *mj = machineOf(j.name); assert(stackPos(mj, 4100, &x) == 5 && x && stackPos(mj, 4500, &x) == 6 && !x && stackSize(mj, 0) == 15 && stackPos(mj, 0, &x) == 0 && mj->art == MQ_PULLDOWN); }
    { bool x; const Machine *mr = machineOf("Remo sentado en polea"); assert(stackPos(mr, 3500, &x) == 7 && !x && stackSize(mr, 3500) == 20 && stackSize(mr, 15000) == 30); }
    // discos
    assert(loadBars(&j) == 0 && loadBars(&pr) == 2 && loadBars(&ba) == 1 && loadBars(&pm) == 3 && loadBars(&no) == 0);
    SetRec s = {.w = 12000}; fixLoad(&pr, &s); assert(loadFits(&pr, 12000, &s.pins) && loadWeight(&pr, &s.pins) == 12000 && pinTotal(&s.pins, 0) == 6000 && !pinTotal(&s.pins, 1));
    memset(&s, 0, sizeof s); s.w = 12000; s.pins.n[0][1] = 2; s.pins.n[1][1] = 1; // 40 abajo y 20 arriba: se respeta
    Pins was = s.pins; fixLoad(&pr, &s); assert(!memcmp(&was, &s.pins, sizeof was));
    moveLoad(&pr, 12500, &s.pins); assert(loadWeight(&pr, &s.pins) == 12500 && moved(&was, &s.pins) == 1 && s.pins.n[1][1] == 1);
    moveLoad(&pr, 12000, &s.pins); assert(!memcmp(&was, &s.pins, sizeof was));
    s.w = 4750; memset(&s.pins, 0, sizeof s.pins); fixLoad(&de, &s); assert(loadWeight(&de, &s.pins) == 4750);
    s.w = 2750; memset(&s.pins, 0, sizeof s.pins); fixLoad(&ba, &s); { int n[NDISC]; platesPerSide((2750 - cfg.bar) / 2, n); for (int i = 0; i < NDISC; i++) assert(s.pins.n[0][i] == n[i]); }
    // al azar: siempre llega, y nunca mueve mas que quitando todo y empezando
    srand(8);
    for (int k = 0; k < 20000; k++) {
        const Exercise *x = k % 3 == 0 ? &ba : k % 3 == 1 ? &pr : &de; Pins p = {0};
        for (int c = 0; c < loadBars(x); c++) for (int i = 0; i < NDISC; i++) p.n[c][i] = rand() % 3;
        Pins o = p; int w = rand() % 160 * 250, n[NDISC], fresh = units(&p), mv; if (x == &ba) w += cfg.bar;
        moveLoad(x, w, &p); int need = 0;
        platesPerSide(x == &ba ? (w - cfg.bar) / 2 : w / 2, n); for (int i = 0; i < NDISC; i++) need += n[i];
        if (need > (x == &ba ? 8 : 15)) continue; // no cabe
        mv = moved(&o, &p); assert(loadFits(x, w, &p) && mv <= fresh + need);
    }
    Pins t = {{{0, 0, 0, 1, 0, 1}}}; normalSplit(&t); assert(t.n[1][3] == 1 && t.n[0][5] == 1 && units(&t) == 2); // 12,5 = 2,5 + 10, como en el video
    for (int k = 0; k < 500; k++) { Pins p = {0}; for (int c = 0; c < 3; c++) for (int i = 0; i < NDISC; i++) p.n[c][i] = rand() % 3; int w = pinsTotal(&p); normalSplit(&p); assert(pinsTotal(&p) == w && (w > 13000 || (!pinTotal(&p, 2) && abs(4 * pinTotal(&p, 1) - 3 * w) <= 2 * 125))); }
    // cambiar fichas y volver a leerlas
    Machine m = newMachine("Otra; rara"); assert(!strcmp(m.ex, "Otra  rara") && parseWeights(" 20 5,5  10 10 ", &m) && m.n == 3 && m.w[0] == 550 && m.w[2] == 2000);
    assert(!parseWeights("", &m) && !parseWeights("cada", &m) && !parseWeights("5 x", &m) && !parseWeights("cada 5 6", &m) && !parseWeights("0 5", &m) && m.n == 3);
    b[0] = 0; for (int i = 1; i <= 41; i++) sprintf(b + strlen(b), "%d ", i); assert(!parseWeights(b, &m));
    m.kind = LOAD_DISCS; m.bars = 2; m.side = true; m.extra = 230; m.art = MQ_ROW; m.empty = 5300; assert(putMachine(&m));
    Exercise r = ex80("Otra  rara", EQ_MACHINE); assert(loadWeight(&r, &t) == 1250);
    assert(dropMachine("Glúteos") && !machineOf("Glúteos"));
    assert(loadProfiles("a", e, sizeof e) && !e[0]);
    const Machine *g = machineOf("Otra  rara"); assert(g && !memcmp(g->w, m.w, sizeof(int) * 3) && g->n == 3 && g->bars == 2 && g->side && g->art == MQ_ROW && g->extra == 230 && g->empty == 5300 && !machineOf("Glúteos"));
    // la carga se guarda con la serie
    SetRec z = {.day = 20000, .set = 1, .w = 12000, .reps = 10, .rir = 2, .pins = was}; strcpy(z.routine, "PIERNAS"); strcpy(z.ex, pr.name); assert(putSet(&z));
    assert(loadProfiles("a", e, sizeof e)); SetRec *y = previousMark(20001, pr.name, 1); assert(y && !memcmp(&y->pins, &was, sizeof was));
    line80("maquinas.txt", "Glúteos | placas | cada 5\nesto no | vale\nRemo sentado en polea | polea | 5 10\n"); // una linea mala no tira las demas
    assert(loadProfiles("a", e, sizeof e) && strstr(e, "línea 2") && machineOf("Glúteos") && machineOf("Remo sentado en polea") && !machineOf("Prensa de piernas"));
    e[0] = 0;
}
static void zeros(bool torn) { // ceros en medio del archivo, como los que puede dejar un apagon
    char e[200] = "", p[300];
    system("rm -rf /tmp/bt82"); strcpy(baseDir, "/tmp/bt82"); assert(loadProfiles("a", e, sizeof e) && !e[0]);
    int d = dayFromCivil(2026, 12, 24);
    char r[NAME_LEN], x[NAME_LEN]; strcpy(r, routines[0].name); strcpy(x, routines[0].ex[1].name);
    put(d, r, x, 1, 4000, 8); put(d, r, x, 2, 4000, 7);
    snprintf(p, sizeof p, "%s/series.csv", dataDir);
    FILE *f = fopen(p, "ab"); assert(f);
    if (torn) fprintf(f, "2026-12-24;%s;%s;1;60;1;", r, x); // correccion a medias: no puede pisar a la buena
    for (int i = 0; i < 600; i++) fputc(0, f);
    fclose(f);
    assert(loadProfiles("a", e, sizeof e) && nSets == 2);
    for (int s = 1; s <= 3; s++) put(d + 1, r, x, s, 4500, 8);
    assert(loadProfiles("a", e, sizeof e) && nSets == 5);
    put(d + 1, r, x, 1, 5000, 8);
    tidyProfiles();
    assert(loadProfiles("a", e, sizeof e) && nSets == 5);
    assert(findSet(d, r, x, 1)->w == 4000 && findSet(d + 1, r, x, 1)->w == 5000);
}
// ---- los .csv guardados con otro programa ----
static char csv0[3][60000]; static const char *const CN[3] = {"series", "diario", "tiempos"};
static char *slurp(const char *name, char *b, size_t n) { char p[300]; snprintf(p, sizeof p, "%s/%s", dataDir, name); FILE *f = fopen(p, "rb"); if (!f) return NULL; b[fread(b, 1, n - 1, f)] = 0; fclose(f); return b; }
static void spill(const char *name, const char *b, size_t n) { char p[300]; snprintf(p, sizeof p, "%s/%s", dataDir, name); FILE *f = fopen(p, "wb"); assert(f); fwrite(b, 1, n, f); fclose(f); }
static bool there(const char *name) { char p[300]; snprintf(p, sizeof p, "%s/%s", dataDir, name); return access(p, F_OK) == 0; }
static void fresh(void) { // carpeta nueva con los tres archivos de siempre
    char e[200] = ""; system("rm -rf /tmp/bt83"); strcpy(baseDir, "/tmp/bt83"); assert(loadProfiles("a", e, sizeof e) && !e[0]);
    for (int i = 0; i < 3; i++) { char n[20]; snprintf(n, sizeof n, "%s.csv", CN[i]); if (csv0[i][0]) spill(n, csv0[i], strlen(csv0[i])); }
}
static size_t convert(const char *in, char *out, char sep, int style) { // style: 0 decimal con punto, 1 con coma entre comillas, 2 cambio a lo bruto
    char *q = out; bool lineStart = true;
    while (*in) {
        size_t n = strcspn(in, ";\n"); char f[400]; memcpy(f, in, n); f[n] = 0; in += n;
        bool date = lineStart && f[0] == '2' && style == 1, comma = strchr(f, ','), quote = style == 1 && (comma || strchr(f, ' '));
        if (style == 0 && comma) for (char *c = f; *c; c++) if (*c == ',' && c > f && c[-1] >= '0' && c[-1] <= '9') *c = '.';
        if (date) q += sprintf(q, "%.2s/%.2s/%.4s", f + 8, f + 5, f); else q += sprintf(q, quote ? "\"%s\"" : "%s", f);
        lineStart = *in == '\n';
        if (*in == ';') { *q++ = sep; in++; } else if (*in) { if (style == 1) *q++ = '\r'; *q++ = '\n'; in++; }
    }
    *q = 0; return q - out;
}
static void sameData(void) { // en memoria, y tras reescribir, es lo de siempre
    char e[200] = "", b[60000], n[20]; tidyProfiles();
    for (int i = 0; i < 3; i++) { snprintf(n, sizeof n, "%s.csv", CN[i]); assert(slurp(n, b, sizeof b)); if (strcmp(b, csv0[i])) { printf("%s:\n%.600s\n--- era\n%.600s\n", n, b, csv0[i]); fflush(stdout); abort(); } }
    assert(loadProfiles("a", e, sizeof e) && !e[0]);
}
static void otherPrograms(void) {
    static char b[200000], c[200000], o[200000]; char e[200] = "", n[40]; int d = dayFromCivil(2026, 1, 5);
    fresh();
    for (int i = 0; i < 40; i++) for (int k = 0; k < 4; k++) { SetRec s = {.day = d + i, .set = k + 1, .w = 4000 + 25 * i + 125 * k, .reps = 6 + k, .rir = k % 3}; strcpy(s.routine, routines[i % nRoutines].name); strcpy(s.ex, routines[i % nRoutines].ex[i % 3].name); if (k == 1) { s.pins.n[0][6] = 1; s.pins.n[0][1] = 2; s.pins.n[1][5] = i % 3; } assert(putSet(&s)); }
    for (int i = 0; i < 30; i++) { Diary y = diaryGet(d + i); y.weight = 8000 + 5 * i; y.water = 250; y.steps = 8000 + i; y.cardio = i % 2; y.type = i % 2; y.feel = 1 + i % 5; strcpy(y.notes, i % 3 ? "Bien, con ganas, sueño" : ""); assert(diaryPut(&y)); assert(startSession(routines[i % nRoutines].name, (d + i) * 86400LL + 64800 + i) && touchSession((d + i) * 86400LL + 68000) && endSession((d + i) * 86400LL + 68400)); }
    tidyProfiles();
    for (int i = 0; i < 3; i++) { snprintf(n, sizeof n, "%s.csv", CN[i]); slurp(n, csv0[i], sizeof csv0[i]); }
    sameData(); assert(!there("series-original.csv"));
    for (int k = 0; k < 7; k++) { // comas con punto, comas con comillas y fecha española, tabulador, ; con comillas, UTF-16, Latin-1, sin cabecera
        fresh();
        for (int i = 0; i < 3; i++) {
            size_t len = convert(csv0[i], b, k == 2 || k == 4 ? '\t' : k == 3 || k == 5 ? ';' : ',', k == 1 || k == 3 ? 1 : k == 5 ? 3 : i == 1 && k == 0 ? 1 : k == 6 ? 1 : 0);
            char *src = b; if (k == 6) { src = strchr(b, '\n') + 1; len -= src - b; }
            if (k == 4 || k == 5) { size_t m = 0; if (k == 4) { c[m++] = '\xFF'; c[m++] = '\xFE'; } for (unsigned char *p = (unsigned char *)b; *p; p++) { int u = *p; if (u >= 0xC0) { u = (u & 31) << 6 | (p[1] & 63); p++; } c[m++] = u; if (k == 4) c[m++] = u >> 8; } src = c; len = m; }
            snprintf(n, sizeof n, "%s.csv", CN[i]); spill(n, src, len);
        }
        assert(loadProfiles("a", e, sizeof e)); if (e[0]) { printf("%d: %s\n", k, e); fflush(stdout); abort(); }
        assert(nSets == 160); sameData(); assert(there("series-original.csv"));
    }
    // a lo bruto, con los decimales partidos: nada se lee mal, se avisa y el original queda aparte
    fresh(); size_t len = convert(csv0[0], b, ',', 2); spill("series.csv", b, len);
    assert(loadProfiles("a", e, sizeof e) && strstr(e, "series-original.csv"));
    for (int i = 0; i < nSets; i++) assert(sets[i].w % 100 == 0 && sets[i].reps < 10);
    put(d + 90, routines[0].name, routines[0].ex[0].name, 1, 4000, 8); tidyProfiles(); assert(slurp("series-original.csv", o, sizeof o) && !strcmp(o, b));
    assert(loadProfiles("a", e, sizeof e) && !e[0]);
    // otra vez, con otro contenido: la primera copia no se pisa. Y sin cambios no se hacen mas
    spill("series.csv", "hola\nque tal;1;2\n", 17); assert(loadProfiles("a", e, sizeof e) && strstr(e, "2 líneas") && strstr(e, "original-2") && !nSets);
    assert(loadProfiles("a", e, sizeof e) && strstr(e, "original-2") && !there("series-original-3.csv"));
    assert(!strcmp(slurp("series-original.csv", o, sizeof o), b) && !strcmp(slurp("series-original-2.csv", o, sizeof o), "hola\nque tal;1;2\n"));
    // una linea mala, una nota y una columna de mas entre las buenas; y una linea de cada clase
    fresh(); snprintf(b, sizeof b, "%s2027-01-02;A;B;1;doce;8;1;;;\n# nota\n2027-01-03;A;B;1;12,5;8;1;7;;;me dolia\n2027-01-04,A,B,1,12.5,8,1,,,\n;;;;;;;;;\n", csv0[0]); spill("series.csv", b, strlen(b));
    assert(loadProfiles("a", e, sizeof e) && nSets == 162 && strstr(e, "3 líneas"));
    assert(findSet(dayFromCivil(2027, 1, 4), "A", "B", 1)->w == 1250);
    // si no se puede copiar, no se reescribe; añadir al final si
    fresh(); snprintf(b, sizeof b, "%s# nota\n", csv0[0]); spill("series.csv", b, strlen(b)); system("mkdir /tmp/bt83/series-original.csv.tmp");
    assert(loadProfiles("a", e, sizeof e) && strstr(e, "no puedo copiar")); SetRec x = sets[5]; x.reps = 20; assert(putSet(&x)); tidyProfiles(); assert(!deleteSet(&sets[3]));
    assert(strstr(slurp("series.csv", o, sizeof o), "# nota") && !strncmp(o, b, strlen(b)));
    system("rmdir /tmp/bt83/series-original.csv.tmp"); assert(flushData() && there("series-original.csv") && !strstr(slurp("series.csv", o, sizeof o), "nota") && strstr(slurp("series-original.csv", o, sizeof o), "nota"));
    // apagon a medias: sin aviso, pero la linea no se tira
    fresh(); snprintf(b, sizeof b, "%s2027-01-02;EMPU", csv0[0]); spill("series.csv", b, strlen(b)); assert(loadProfiles("a", e, sizeof e) && !e[0] && nSets == 160 && there("series-original.csv")); sameData();
    // fechas americanas: se ve por el conjunto del archivo, y el siguiente vuelve a la española
    fresh(); { char *q = b; for (char *l = csv0[0]; *l; ) { size_t m = strcspn(l, "\n") + 1; if (*l == '2') q += sprintf(q, "%d/%d/%.4s%.*s", atoi(l + 5), atoi(l + 8), l, (int)m - 10, l + 10); else q += sprintf(q, "%.*s", (int)m, l); l += m; } spill("series.csv", b, q - b); }
    assert(loadProfiles("a", e, sizeof e) && !e[0] && nSets == 160 && there("series-original.csv")); sameData();
    // un .xlsx con el nombre cambiado, con y sin saltos de linea o ceros
    for (int k = 0; k < 3; k++) { fresh(); for (int i = 0; i < 900; i++) b[i] = k ? 1 + rand() % 255 : 11 + rand() % 200; memcpy(b, "PK\3\4", 4); if (k == 2) b[5] = b[300] = 0; spill("series.csv", b, 900);
        assert(loadProfiles("a", e, sizeof e) && !nSets && strstr(e, "series-original.csv")); tidyProfiles(); slurp("series-original.csv", o, sizeof o); assert(!memcmp(o, b, 900)); }
    // horas de Excel
    fresh(); snprintf(b, sizeof b, "%s25/12/26;A;6:30 PM;100;200\n25/12/2026;A;99:00;1;2\n", csv0[2]); spill("tiempos.csv", b, strlen(b)); assert(loadProfiles("a", e, sizeof e) && strstr(e, "1 línea sin entender. Copia en tiempos-original") && lastSession("A")->start == 66600);
    // miles: 9.500 pasos no son 9, ni 1.000 segundos son 1; 8,0 y 8,00 si son 8
    fresh(); snprintf(b, sizeof b, "%s2027-01-02;;;;;;;9.500;;;;;\n2027-01-03;;;4,0;;;;8200,00;;;;;\n", csv0[1]); spill("diario.csv", b, strlen(b));
    snprintf(b, sizeof b, "%s2027-01-02;A;18:30;1.000;2,000\n2027-01-03;A;18:30;900,0;950\n", csv0[2]); spill("tiempos.csv", b, strlen(b));
    assert(loadProfiles("a", e, sizeof e) && e[0] && there("diario-original.csv") && there("tiempos-original.csv"));
    assert(diaryGet(dayFromCivil(2027, 1, 2)).steps == -1 && diaryGet(dayFromCivil(2027, 1, 3)).steps == 8200 && diaryGet(dayFromCivil(2027, 1, 3)).recovery == 4 && lastSession("A")->last == 900);
    // un perfil que no puede copiar su original no impide guardar en otro sin archivos
    fresh(); snprintf(b, sizeof b, "%s# nota\n", csv0[0]); spill("series.csv", b, strlen(b)); system("mkdir /tmp/bt83/series-original.csv.tmp");
    assert(loadProfiles("a", e, sizeof e) && strstr(e, "no puedo copiar") && addProfile("B") && openProfile(1, e, sizeof e) && !e[0]);
    put(d, "A", "B", 1, 4000, 8); put(d, "A", "B", 2, 4000, 8); assert(deleteSet(&sets[1]) && nSets == 1);
}
static SetRec one(int day, const char *ex, int set, int w, int reps) { SetRec r = {.day = day, .set = set, .w = w, .reps = reps, .rir = 2}; strcpy(r.routine, "A"); strcpy(r.ex, ex); return r; }
static void format9(void) {
    char e[300] = "", b[4000], m[60]; const int d = 20800;
    #define NEW(rut, ser, dat) system("rm -rf /tmp/bt90; mkdir -p /tmp/bt90"); strcpy(baseDir, "/tmp/bt90"); strcpy(dataDir, baseDir); if (*rut) spit("rutina.txt", rut, "w"); if (*ser) spit("series.csv", ser, "w"); if (*dat) spit("datos.txt", dat, "w")
    #define OPEN assert(loadProfiles("a", e, sizeof e))
    #define H10 "fecha;entreno;ejercicio;serie;kg;reps;rir;pin inicio;pin medio;pin final\n"
    const char *rut = "[A]\nPeso muerto | barra | 3 | 5 | - |  | 60x5\nCurl predicador con barra | barra | 3 | 7 | - |  | 20x10\nPlancha lateral | corporal | 3 | 30-45 | - | uno\\ndos | 0x30 0x120 | tiempo | por lado | CO05\n# nota\nZancada | mancuernas | 3 | 8 | - |  | 10x8 | por lado\nCurl | mancuerna | 12 | 8 | - |  | 10x8\n";
    // barras: si, no, a medias, y no volver a preguntar
    for (int had = 0; had < 2; had++) {
        NEW(rut, H10 "2026-12-01;A;Peso muerto;1;80;5;2;25+15;;\n2026-12-01;A;Curl predicador con barra;1;25;7;2;;;\n2026-12-01;A;Zancada;1;10;8;2;;;\n2026-12-01;A;Curl;1;10;8;2;;;\n2026-12-01;A;Se fue;1;10;8;2;;;\n", ""); OPEN;
        Exercise *x = &routines[0].ex[0], *c = &routines[0].ex[1];
        assert(barAsk(x) && barAsk(x)->w == 8000 && !barAsk(c) && barOf(x) == 0 && barGuess(x) == BAR_OLYMPIC && barGuess(c) == BAR_EZ);
        assert(barChoose(x, BAR_OLYMPIC, 2000, had) && !barAsk(x) && barChoose(c, BAR_EZ, 1050, true)); OPEN; x = &routines[0].ex[0];
        SetRec *s = previousMark(d + 99, "Peso muerto", 1), *k = previousMark(d + 99, "Curl predicador con barra", 1);
        assert(s->w == (had ? 8000 : 10000) && s->bar == 2000 && x->planW[0] == (had ? 6000 : 8000) && barOf(x) == 2000 && !barAsk(x) && k->w == 2500 && k->bar == 1050 && routines[0].ex[1].barW == 1050);
        SetRec t = one(d + 50, "Peso muerto", 1, s->w, 5); t.bar = 2000; fixLoad(x, &t); assert(pinTotal(&t.pins, 0) == (had ? 3000 : 4000) && !isRecord(&t, t.day)); t.w += 250; assert(isRecord(&t, t.day));
        assert(nextWeight(x, 2000, -1) == 2000 && loadWeight(x, &(Pins){0}) == 2000);
        assert(barChoose(x, BAR_OFF, 0, true) && barOf(x) == 0 && previousMark(d + 99, "Peso muerto", 1)->bar == 2000); // las viejas se quedan con la suya
        assert(previousMark(d + 99, "Zancada", 1)->w == 2000 && previousMark(d + 99, "Curl", 1)->w == 1000 && previousMark(d + 99, "Se fue", 1)->w == 1000 && !previousMark(d + 99, "Se fue", 1)->hands);
        assert(strstr(loadNote[0], "suma") || !loadNote[0][0]);
        char f[4000] = ""; FILE *q = fopen("/tmp/bt90/rutina.txt", "r"); f[fread(f, 1, 3999, q)] = 0; fclose(q); assert(strstr(f, "# nota\n") && strstr(f, "uno\\ndos") && strstr(f, "20x8 | por lado"));
        // vuelve a la rutina: entonces se dobla, una vez
        spit("rutina.txt", "Se fue | mancuernas | 3 | 8 | - |  |\n", "a"); OPEN; assert(previousMark(d + 99, "Se fue", 1)->w == 2000); tidyProfiles(); OPEN; assert(previousMark(d + 99, "Se fue", 1)->w == 2000);
    }
    // tiempo y lados
    Exercise *p = &routines[0].ex[2]; assert(p->timed && p->sides && !strcmp(p->code, "CO05") && p->repMax == 45 && p->planR[1] == 120 && !strcmp(p->note, "uno\ndos") && !strcmp(exKey(p), "CO05"));
    int S[] = {59, 60, 3600, 42}; const char *M[] = {"59 s por lado", "1:00 por lado", "60:00 por lado", "42 s y 40 s"};
    for (int i = 0; i < 4; i++) { SetRec r = one(d + i, "Plancha lateral", 1, 0, 0); strcpy(r.code, "CO05"); r.secs = S[i]; r.other = i == 3 ? 40 : 0; assert(putSet(&r)); }
    OPEN; for (int i = 0; i < 4; i++) { SetRec *r = findSet(d + i, "A", "CO05", 1); assert(r && r->secs == S[i] && !strcmp(fmtMark(r, m, sizeof m), M[i]) && setVolume(r) == 0); }
    assert(isRecord(findSet(d + 1, "A", "CO05", 1), d + 1) && !isRecord(findSet(d + 3, "A", "CO05", 1), d + 3) && !findSet(d, "A", "Plancha lateral", 1) && !strcmp(nameOf("CO05"), "Plancha lateral"));
    { SetRec r = one(d + 9, "Plancha lateral", 1, 500, 0); strcpy(r.code, "CO05"); r.secs = 20; assert(isRecord(&r, r.day)); } // con mas lastre no la supera ninguna
    { SetRec r = one(d, "Zancada", 1, 2400, 8); r.other = 6; assert(putSet(&r)); SetRec *z = findSet(d, "A", "Zancada", 1); assert(setVolume(z) == 24 * 14 && setScore(z) == 2 * (1200 * 36 / 30) && !strcmp(fmtMark(z, m, sizeof m), "24 kg × 8 y 6")); }
    { SetRec r = one(d, "Curl", 12, 1000, 8); assert(putSet(&r)); OPEN; assert(findSet(d, "A", "Curl", 12)->w == 1000); }
    // el mismo nombre con codigo y sin el no se mezclan
    { SetRec r = one(d + 2, "Zancada", 1, 9900, 8); strcpy(r.code, "MA99"); assert(putSet(&r)); OPEN; assert(findSet(d + 2, "A", "MA99", 1) && !findSet(d + 2, "A", "Zancada", 1) && bestSet("Zancada", -1)->w == 2400); }
    // una serie cortada por un apagon no se dobla otra vez
    { SetRec r = one(d + 5, "Zancada", 1, 2600, 8); assert(putSet(&r)); struct stat st; for (int cut = 1; cut < 8; cut++) { assert(!stat("/tmp/bt90/series.csv", &st)); system("cp /tmp/bt90/series.csv /tmp/bt90.csv"); truncate("/tmp/bt90/series.csv", st.st_size - cut); OPEN; assert(findSet(d + 5, "A", "Zancada", 1)->w == 2600); system("cp /tmp/bt90.csv /tmp/bt90/series.csv"); } }
    // una version vieja ha quitado las columnas: ni se dobla ni se escribe nada solo
    NEW(rut, H10 "2026-12-01;A;Zancada;1;20;8;2;;;\n", "formato=2\n"); OPEN; assert(dataLost && previousMark(d + 99, "Zancada", 1)->w == 2000 && strstr(strcpy(b, "x"), "x") && access("/tmp/bt90/copias", F_OK)); assert(acceptLost()); OPEN; assert(!dataLost && previousMark(d + 99, "Zancada", 1)->w == 2000);
    NEW(rut, H10, "formato=3\n"); assert(!loadProfiles("a", e, sizeof e) && strstr(e, "nueva")); assert(lines("series.csv") == 1 && access("/tmp/bt90/perfiles.txt", F_OK));
    // sin repeticiones ni segundos no es una serie
    NEW(rut, H10 "2026-12-01;A;Curl;1;20;;2;;;\n2026-12-01;A;Curl;2;20;0;2;;;\n", ""); OPEN; assert(nSets == 1 && strstr(e, "1 línea"));
    puts("formato 2: bien");
}
static bool sameEx(const Exercise *a, const Exercise *b) { return !strcmp(a->name, b->name) && !strcmp(a->note, b->note) && !strcmp(a->code, b->code) && a->eq == b->eq && a->sets == b->sets && a->repMax == b->repMax && a->nPlan == b->nPlan && !memcmp(a->planW, b->planW, sizeof a->planW) && !memcmp(a->planR, b->planR, sizeof a->planR) && a->timed == b->timed && a->sides == b->sides; }
static char *slurp9(const char *n) { static char b[9000]; char p[300]; snprintf(p, 300, "%s/%s", dataDir, n); FILE *f = fopen(p, "r"); assert(f); b[fread(b, 1, sizeof b - 1, f)] = 0; fclose(f); return b; }
static void routinesFromApp(void) {
    char e[300] = "";
    static Routine l[MAX_ROUTINES]; int from[MAX_ROUTINES];
    #define LIST memcpy(l, routines, sizeof l); for (int i = 0; i < MAX_ROUTINES; i++) from[i] = i
    const char *A = "# cabecera\nmancuernas=total\n\n[A]\n# de Press\nPress   |barra|3|5|-|a mano|\nCurl | mancuernas | 3 | 8 | - |  | 20x8\n\n", *B = "# de B\n[B]\nRemo|maquina|3|10|-||\n# final";
    char all[900]; snprintf(all, 900, "%s%s", A, B);
    NEW(all, "", "formato=2\n"); OPEN;
    LIST; assert(putRoutines(l, 2, from) == PUT_OK); snprintf(all, 900, "%s%s\n", A, B); assert(!strcmp(slurp9("rutina.txt"), all)); // sin cambios, igual
    // cambiar uno, mover, quitar y añadir: lo demas, letra por letra
    LIST; l[0].ex[1].sets = 4; assert(putRoutines(l, 2, from) == PUT_OK); assert(strstr(slurp9("rutina.txt"), "# de Press\nPress   |barra|3|5|-|a mano|\nCurl | mancuernas | 4 | 8") && strstr(slurp9("rutina.txt"), B));
    LIST; { static Routine x; x = l[0]; l[0] = l[1]; l[1] = x; } from[0] = 1; from[1] = 0; assert(putRoutines(l, 2, from) == PUT_OK && !strcmp(routines[0].name, "B")); { char *t = slurp9("rutina.txt"); assert(strstr(t, "# de B\n[B]") < strstr(t, "[A]") && strstr(t, "# cabecera") == t && strstr(t, "# final\n")); }
    LIST; l[1].ex[0] = l[1].ex[1]; l[1].n = 1; assert(putRoutines(l, 2, from) == PUT_OK && !strstr(slurp9("rutina.txt"), "Press   ") && strstr(slurp9("rutina.txt"), "# de Press")); OPEN; assert(nRoutines == 2 && routines[1].n == 1);
    // nueva, con todo: 12 ejercicios, 15 series, nota de dos renglones
    LIST; l[2] = (Routine){.n = MAX_EX}; strcpy(l[2].name, " Mi; [rutina]| "); cleanName(l[2].name); assert(!strcmp(l[2].name, "Mi, (rutina)/")); from[2] = -1;
    for (int i = 0; i < MAX_EX; i++) { Exercise *x = &l[2].ex[i]; *x = (Exercise){.eq = EQ_KETTLE, .sets = 15, .repMin = 30, .repMax = 3600, .rirMax = 4, .nPlan = 15, .timed = true, .sides = i & 1}; snprintf(x->name, NAME_LEN, "Ejercicio número %d", i); snprintf(x->code, 6, "KB%02d", i); strcpy(x->note, "una\ndos"); for (int k = 0; k < 15; k++) { x->planW[k] = 99875; x->planR[k] = 3600; } }
    assert(putRoutines(l, 3, from) == PUT_OK); static Routine was; was = l[2]; OPEN; assert(nRoutines == 3); for (int i = 0; i < MAX_EX; i++) assert(sameEx(&routines[2].ex[i], &was.ex[i]));
    // otro nombre: el historial lo sigue, tambien al volver a abrir, y con un solo ejercicio
    put(20800, "A", "Curl", 1, 2000, 8); { Diary g = diaryGet(20800); strcpy(g.training, "A"); assert(diaryPut(&g)); }
    LIST; strcpy(l[1].name, "Brazo"); assert(putRoutines(l, 3, from) == PUT_OK && trained(20800, "Brazo") && !trained(20800, "A")); OPEN; assert(trained(20800, "Brazo") && !strcmp(diaryGet(20800).training, "Brazo") && routineIndex("Brazo") == 1);
    // quitar no borra series, y vacias o ninguna no se guardan
    LIST; l[1] = l[2]; from[1] = 2; assert(putRoutines(l, 2, from) == PUT_OK); OPEN; assert(nRoutines == 2 && nSets == 1 && trained(20800, "Brazo") && bestSet("Curl", -1));
    LIST; l[0].n = 0; assert(putRoutines(l, 2, from) == PUT_FAIL && putRoutines(l, 0, from) == PUT_FAIL && nRoutines == 2 && routines[0].n);
    // hasta doce
    LIST; for (int i = 2; i < 12; i++) { l[i] = l[0]; snprintf(l[i].name, NAME_LEN, "R%d", i); from[i] = -1; } assert(putRoutines(l, 12, from) == PUT_OK); OPEN; assert(nRoutines == 12);
    // un archivo con un error no se toca
    NEW("[A]\nlio\n", "", ""); OPEN; LIST; assert(!plansMine() && putRoutines(l, 1, from) == PUT_NOT_MINE && !strcmp(slurp9("rutina.txt"), "[A]\nlio\n"));
    puts("rutinas desde la app: bien");
}
int main(void) { format9(); routinesFromApp();
    char tpl[] = "/tmp/gymXXXXXX", b[64], err[128];
    snprintf(dataDir, sizeof dataDir, "%s/3ds/gymlog", mkdtemp(tpl)); strcpy(baseDir, dataDir); // la carpeta 3ds no existe todavia
    int y, m, d;
    for (int i = 10000; i < 40000; i++) { civilFromDay(i, &y, &m, &d); assert(dayFromCivil(y, m, d) == i); }
    int T = dayFromCivil(2026, 12, 24);
    assert(T == 20811 && weekday(T) == 3 && weekStart(T) == dayFromCivil(2026, 12, 21));
    assert(!strcmp(fmtW(2250, b), "22,5") && !strcmp(fmtW(125, b), "1,25") && !strcmp(fmtW(105, b), "1,05") && !strcmp(fmtW(0, b), "0"));
    int v;
    assert(parseDec("82,6", &v) && v == 8260 && parseDec("7", &v) && v == 700 && !parseDec("", &v) && !parseDec("a", &v) && !parseDec("1,2,3", &v));
    int c[NDISC];
    assert(platesPerSide(625, c) == 0 && c[4] == 1 && c[6] == 1);
    assert(platesPerSide(100, c) == 100 && platesPerSide(-500, c) == -500 && !c[0]);

    assert(loadAll(err, sizeof err) && !err[0]);
    assert(nRoutines == 3 && routines[0].n == 4 && routines[1].n == 4 && routines[2].n == 4 && !strcmp(routines[0].name, "Empuje")); // las de ejemplo
    assert(findExercise("Prensa de piernas") && findExercise("MA01")->eq == EQ_DUMBBELL && findExercise("CO15")->timed && findExercise("CO15")->rirMax == 4);
    int ladder[] = {100, 200, 300, 400, 500, 600, 700, 800, 900, 1000, 1200, 1400, 1600, 1800, 2000, 2200, 2400, 2600, 2800, 3000, 3500, 4000, 4500, 5000};
    for (int i = 0, u = 0; i < NDUMB; i++) { u = dumbbellStep(u, 1); assert(u == ladder[i] && dumbbellAt(i) == u && dumbbellStep(u, -1) == (i ? ladder[i - 1] : 0)); }
    assert(dumbbellStep(5000, 1) == 5000 && dumbbellStep(1100, 1) == 1200 && dumbbellStep(1100, -1) == 1000 && dumbbellStep(0, -1) == 0 && dumbbellStep(6000, -1) == 5000);
    assert(dumbbellRank(1000) == 0 && dumbbellRank(1200) == 1 && dumbbellRank(3000) == 1 && dumbbellRank(3500) == 2);
    spit("rutina.txt", "[Sábado]\nDominadas | corporal | 3 | 5 | - |  |\nDominadas con goma | asistido | 3 | 5 | - |  |\n", "w"); assert(loadAll(err, sizeof err) && !err[0]);
    put(T, "Sábado", "Dominadas con goma", 1, 1500, 5); put(T, "Sábado", "Dominadas con goma", 2, 1000, 3); put(T, "Sábado", "Dominadas", 1, 0, 4);
    SetRec *g[1]; char mk[40];
    assert(exerciseHistory("Dominadas con goma", g, 1) == 1 && g[0]->w == 1000 && !strcmp(fmtMark(g[0], mk, 40), "-10 kg × 3")); // menos goma, mejor
    assert(exerciseHistory("Dominadas", g, 1) == 1 && !strcmp(fmtMark(g[0], mk, 40), "4 reps"));
    while (nSets) assert(deleteSet(&sets[0]));
    spit("rutina.txt", VIDEO, "w");
    assert(loadAll(err, sizeof err) && !err[0]);
    assert(nRoutines == 5 && routines[0].n == 9 && routines[0].ex[4].eq == EQ_PRIME && plannedSets(&routines[0]) == 18);
    assert(nextRoutine(T) == 0);
    put(T, "EMPUJES", "Bíceps predicador", 1, 2250, 8);
    assert(nextRoutine(T) == 0 && nextRoutine(T + 1) == 1);          // a medias hoy; manana, el siguiente
    put(T, "EMPUJES", "Bíceps predicador", 1, 2500, 9);              // corrige, no duplica
    assert(nSets == 1 && previousMark(T, "Bíceps predicador", 1) == NULL);
    assert(previousMark(T + 3, "Bíceps predicador", 1)->w == 2500);
    for (int i = 0; i < 9; i++) for (int s = 1; s <= 2; s++) put(T, "EMPUJES", routines[0].ex[i].name, s, 1000 * s, 8);
    assert(nSets == 18 && routineSetsDone(T, &routines[0]) == 18 && nextRoutine(T) == 1 && weekTrainings(weekStart(T)) == 1);
    SetRec x = {.day = T - 7, .set = 1, .reps = 8, .rir = 2};
    strcpy(x.routine, "EMPUJES"); strcpy(x.ex, routines[0].ex[4].name);
    x.pins.n[0][1] = 2; x.pins.n[1][5] = 1; x.w = pinsTotal(&x.pins);
    assert(x.w == 4250 && putSet(&x));                               // apuntada con fecha pasada
    SetRec *h[2];
    assert(exerciseHistory(x.ex, h, 2) == 2 && h[0]->day == T - 7 && h[1]->w == 2000);
    put(T + 1, "TIRONES", x.ex, 1, 3000, 8);
    assert(exerciseHistory(x.ex, h, 2) == 2 && h[0]->day == T && h[1]->day == T + 1);

    assert(lastMark(x.ex)->w == 3000 && bestBefore(T, x.ex)->w == 4250 && lastTrainDay(T) == T - 7 && lastTrainDay(T - 7) == -1);
    for (int i = 1; i < nSets; i++) assert(sets[i - 1].day <= sets[i].day); // siempre en orden, se apunten como se apunten
    SetRec r8 = {.w = 5000, .reps = 8}, r12 = {.w = 5000, .reps = 12};
    assert(setScore(&r12) > setScore(&r8));

    Diary di = diaryGet(T);
    assert(diaryCount(&di) == 0);
    di.weight = 8260; di.cardio = 1; di.recovery = 4; di.freeMeal = 0; strcpy(di.notes, "bien; \"muy\" bien ñ");
    assert(diaryCount(&di) == 4 && diaryPut(&di));

    int before = nSets;
    assert(loadAll(err, sizeof err) && nSets == before);             // todo sobrevive a cerrar y abrir
    SetRec *p = findSet(T - 7, "EMPUJES", x.ex, 1);
    assert(p && p->w == 4250 && !memcmp(&p->pins, &x.pins, sizeof x.pins));
    di = diaryGet(T);
    assert(di.weight == 8260 && di.cardio == 1 && di.recovery == 4 && di.freeMeal == 0 && di.supps == -1 && strstr(di.notes, "ñ") && !strchr(di.notes, ';'));
    assert(deleteSet(p) && nSets == before - 1 && loadAll(err, sizeof err) && nSets == before - 1);

    spit("series.csv", "2026-12-25;EMPU", "a");                      // apagon a mitad de una linea
    assert(loadAll(err, sizeof err) && nSets == before - 1);
    put(T + 2, "PIERNA A", "Prensa", 1, 10000, 10);
    assert(loadAll(err, sizeof err) && nSets == before && findSet(T + 2, "PIERNA A", "Prensa", 1));

    char a[200], bk[200];                                            // apagon entre los dos cambios de nombre
    snprintf(a, 200, "%s/series.csv", dataDir); snprintf(bk, 200, "%s/series.csv.bak", dataDir);
    remove(bk); rename(a, bk);
    assert(loadAll(err, sizeof err) && nSets == before);

    spit("rutina.txt", "[A]\nPress | cosa | 2 | 8 | 1\n", "w");
    assert(loadAll(err, sizeof err) && strstr(err, "línea 2") && nRoutines == 3);
    spit("rutina.txt", "\xEF\xBB\xBF[A]\r\nPress | Barra | 3 | 5 | 0-1 | x\r\n", "w");
    assert(loadAll(err, sizeof err) && !err[0] && nRoutines == 1 && routines[0].ex[0].repMax == 5 && routines[0].ex[0].sets == 3);

    spit("rutina.txt", "[A]\nP | barra | 2 | 5 | - | | 10x5 12x5 14x5\n", "w"); // mas pesos que series
    assert(loadAll(err, sizeof err) && strstr(err, "línea 2"));
    spit("rutina.txt", "[A]\nP | barra | 2 | 5 | - | | 10x\n", "w");
    assert(loadAll(err, sizeof err) && strstr(err, "línea 2"));

    // --- tiempos ---
    long long N = T * 86400LL + 85800;                               // 23:50: el entreno pasa de medianoche
    assert(!runningSession() && !lastSession("A") && startSession("A", N) && elapsed(runningSession(), N + 65) == 65);
    assert(touchSession(N + 1500) && loadAll(err, sizeof err) && runningSession() && elapsed(runningSession(), N + 1800) == 1800); // sobrevive a cerrar la app
    assert(elapsed(runningSession(), N - 9000) == 1500 && !closeForgotten(N + 1500 + MAX_REST));
    assert(endSession(N + 1800) && !runningSession() && lastSession("A")->secs == 1800 && lastSession("A")->day == T);
    assert(startSession("B", N + 90000) && touchSession(N + 90600) && startSession("A", N + 91000) && lastSession("B")->secs == 600);
    assert(closeForgotten(N + 91000 + MAX_REST + 1) && !runningSession() && lastSession("A")->secs == 1800); // sin series: no cuenta
    assert(loadAll(err, sizeof err) && lastSession("B")->secs == 600 && !strcmp(fmtTime(3753, b), "1:02:33") && !strcmp(fmtTime(425, b), "7:05"));
    assert(startSession("A", N + 200000) && dropSession() && !runningSession() && lastSession("A")->secs == 1800 && dropSession());
    assert(loadAll(err, sizeof err) && !runningSession() && lastSession("A")->secs == 1800);
    put(T + 5, "A", "Press", 1, 5000, 5); put(T + 5, "A", "Press", 2, 6000, 3); put(T + 8, "A", "Press", 1, 5500, 9);
    assert(lastDay("A", T + 8) == T + 5 && lastDay("A", T) == -1 && bestSet("Press", T + 8)->reps == 9 && bestSet("Press", -1)->w == 6000);

    // --- resumen: frente a la vez anterior ---
    Routine ra = {.name = "A", .n = 2, .ex = {{.name = "Press", .eq = EQ_BAR, .sets = 2}, {.name = "Remo", .eq = EQ_BAR, .sets = 1}}};
    Perf f = perfOf(T + 8, T + 5, "A", &ra.ex[0]);
    assert(f.state == P_BETTER && f.dw == -500 && f.dreps == 6 && f.prev->w == 6000); // menos peso y bastantes mas repeticiones
    assert(perfOf(T + 8, T + 5, "A", &ra.ex[1]).state == P_NONE && perfOf(T + 8, -1, "A", &ra.ex[0]).state == P_NEW);
    assert(perfPoints(T + 8, T + 5, &ra) == (33 + 100) / 2 && perfPoints(T + 9, T + 8, &ra) == 0 && routineVolume(T + 8, &ra) == 495);

    // --- calendario y rutinas renombradas ---
    const char *rn[2];
    assert(dayRoutines(T + 8, rn, 2) == 1 && !strcmp(rn[0], "A") && dayRoutines(T + 9, rn, 2) == 0);
    Totals tt = totals(T + 5, T + 9);
    assert(tt.days == 2 && tt.sets == 3 && tt.vol == 250 + 180 + 495);
    spit("series.csv", "fecha;entreno;ejercicio;serie;kg;reps;rir\n2026-01-05;Vieja;Uno;1;10;5;2\n2026-01-05;Vieja;Dos;1;10;5;2\n2026-01-06;Otra;Tres;1;10;5;2\n2026-01-06;Otra;Uno;1;10;5;2\n2026-01-06;Otra;Cinco;1;10;5;2\n", "w");
    spit("tiempos.csv", "fecha;entreno;hora;ultima;total\n2026-01-05;Vieja;10:00:00;50;60\n", "w");
    spit("rutina.txt", "[NUEVA]\nUno | barra | 1 | 5 | -\nDos | barra | 1 | 5 | -\n[RESTO]\nTres | barra | 1 | 5 | -\nCuatro | barra | 1 | 5 | -\n", "w");
    assert(loadAll(err, sizeof err) && nRoutines == 2 && nSets == 5);
    assert(!strcmp(sets[0].routine, "NUEVA") && !strcmp(sets[1].routine, "NUEVA") && !strcmp(sets[2].routine, "Otra") && lastSession("NUEVA")->secs == 60);
    assert(weekStreak(sets[0].day) == 1 && weekStreak(sets[0].day + 7) == 1 && weekStreak(sets[0].day + 14) == 0 && routineIndex("Otra") == -1);

    // --- correcciones: se añaden al final y vale la ultima; al salir queda una linea por dato ---
    spit("rutina.txt", "[A]\nPress | barra | 3 | 5 | -\nRemo | barra | 3 | 5 | -\n", "w");
    spit("series.csv", "fecha;entreno;ejercicio;serie;kg;reps;rir\n", "w"); spit("tiempos.csv", "f\n", "w"); spit("diario.csv", "f\n", "w");
    assert(loadAll(err, sizeof err) && nSets == 0);
    put(T, "A", "Press", 1, 5000, 5); put(T, "A", "Remo", 1, 7000, 5); put(T + 1, "A", "Press", 1, 6000, 5);
    assert(bestSet("Press", -1)->w == 6000 && lines("series.csv") == 4);
    put(T + 1, "A", "Press", 1, 5500, 5); put(T, "A", "Press", 1, 5600, 5);           // tambien la de otro dia
    assert(nSets == 3 && bestSet("Press", -1)->w == 5600 && lines("series.csv") == 6);
    assert(startSession("A", N) && touchSession(N + 60) && touchSession(N + 90) && lines("tiempos.csv") == 4);
    di = diaryGet(T); di.weight = 7000; assert(diaryPut(&di)); di.steps = 5; assert(diaryPut(&di));
    di = diaryGet(T - 3); di.weight = 6900; assert(diaryPut(&di) && lines("diario.csv") == 4);
    for (int pass = 0; pass < 2; pass++) {
        assert(loadAll(err, sizeof err) && nSets == 3 && findSet(T, "A", "Press", 1)->w == 5600 && findSet(T + 1, "A", "Press", 1)->w == 5500 && bestSet("Remo", -1)->w == 7000);
        assert(runningSession() && runningSession()->last == 90 && diaryGet(T).steps == 5 && diaryGet(T).weight == 7000 && diaryGet(T - 3).weight == 6900 && diaryGet(T - 2).weight == -1);
        assert(tidyData() && lines("series.csv") == 4 && lines("tiempos.csv") == 2 && lines("diario.csv") == 3);
    }
    spit("series.csv", "2027-01-0", "a"); assert(loadAll(err, sizeof err) && nSets == 3);
    put(T, "A", "Press", 1, 5000, 5); assert(lines("series.csv") == 4);              // con el archivo a medias se rehace entero
    char half[80]; int hy, hm, hd; civilFromDay(T, &hy, &hm, &hd);
    snprintf(half, sizeof half, "%04d-%02d-%02d;A;Press;1;4", hy, hm, hd); // apagon corrigiendo: vale lo de antes
    spit("series.csv", half, "a"); assert(loadAll(err, sizeof err) && nSets == 3 && findSet(T, "A", "Press", 1)->w == 5000);
    snprintf(half, sizeof half, "%04d-%02d-%02d;71", hy, hm, hd);
    spit("diario.csv", half, "a"); assert(loadAll(err, sizeof err) && diaryGet(T).weight == 7000 && diaryGet(T).steps == 5);
    assert(deleteSet(findSet(T, "A", "Press", 1)) && !findSet(T, "A", "Press", 1) && bestSet("Press", -1)->w == 5500 && lastMark("Remo")->w == 7000 && lines("series.csv") == 3);
    const char *en[4]; assert(exerciseNames(en, 4) == 2 && !strcmp(en[0], "Press") && !strcmp(en[1], "Remo"));

    // --- perfiles ---
    char tp2[] = "/tmp/gymXXXXXX";
    snprintf(baseDir, sizeof baseDir, "%s/3ds/gymlog", mkdtemp(tp2));
    strcpy(dataDir, baseDir);
    assert(loadAll(err, sizeof err));                                // datos de una version sin perfiles
    put(T, "EMPUJES", "Prensa", 1, 9000, 9);
    assert(loadProfiles("Ana", err, sizeof err) && !err[0] && nProfiles == 1 && !strcmp(profiles[0].name, "Ana") && nSets == 1);
    spit("rutina.txt", "[MIA]\nPress | barra | 3 | 5 | 0-1 |\n", "w");
    cfg.step = 500; cfg.music = 0; cfg.sfx = 50; assert(saveSettings());
    assert(addProfile("Ana; \"la\" ñ") && !strchr(profiles[1].name, ';') && !addProfile("   "));
    assert(openProfile(1, err, sizeof err) && active == 1 && nSets == 0 && cfg.step == 250);
    assert(nRoutines == 1 && !strcmp(routines[0].name, "MIA"));     // hereda la rutina del primero
    put(T, "MIA", "Press", 1, 4000, 5);
    di = diaryGet(T); di.weight = 6000; assert(diaryPut(&di));
    assert(openProfile(0, err, sizeof err) && nSets == 1 && sets[0].w == 9000 && cfg.step == 500 && cfg.music == 0 && cfg.sfx == 50);
    di = diaryGet(T); assert(di.weight == -1);                      // nada se mezcla
    assert(openProfile(1, err, sizeof err) && loadProfiles("x", err, sizeof err) && active == 1 && nProfiles == 2 && sets[0].w == 4000);
    assert(!removeProfile(1) && removeProfile(0) && nProfiles == 1 && active == 0 && !removeProfile(0));
    assert(addProfile("Luis") && profiles[1].id == 3);              // no pisa la carpeta del quitado
    assert(renameProfile(1, "Lu") && !renameProfile(1, "") && loadProfiles("x", err, sizeof err) && !strcmp(profiles[1].name, "Lu") && sets[0].w == 4000);
    for (int i = 0; i < 4; i++) assert(addProfile("Otro"));
    assert(!addProfile("Septimo") && nProfiles == MAX_PROFILES);
    char ruined[300]; snprintf(ruined, 300, "%s/perfil3", baseDir); // perfil que no se puede leer: sigue el anterior
    assert(openProfile(1, err, sizeof err) && openProfile(0, err, sizeof err));
    snprintf(ruined, 300, "%s/perfil3/series.csv", baseDir); mkdir(ruined, 0777);
    assert(!openProfile(1, err, sizeof err) && err[0] && active == 0 && nSets == 1 && sets[0].w == 4000);
    // al salir se ordenan tambien los perfiles que se dejaron con correcciones
    assert(rmdir(ruined) == 0 && openProfile(2, err, sizeof err));
    put(T, "MIA", "Press", 1, 100, 5); put(T, "MIA", "Press", 1, 200, 5);
    char other[128]; strcpy(other, dataDir);
    assert(lines("series.csv") == 3 && openProfile(0, err, sizeof err));
    tidyProfiles(); strcpy(dataDir, other);
    assert(lines("series.csv") == 2);
    machineTests();
    sevenDiscs();
    roomAndSteps();
    zeros(false);
    zeros(true);
    otherPrograms();
    puts("core: todo correcto");
}
