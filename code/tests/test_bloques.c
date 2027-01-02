// Los bloques de calistenia, en PC. gcc -fsanitize=address,undefined tests/test_bloques.c source/{bloques,rutinas,ejercicios,core,copias,textos}.c -lm
#include "../source/bloques.h"
#include "../source/copias.h"
#include <assert.h>
#include <stdio.h>
#include <stdlib.h>
#include <string.h>
#include <sys/stat.h>
static char err[300];
static char *slurp(const char *n) { char p[200]; snprintf(p, sizeof p, "%s/%s", baseDir, n); FILE *f = fopen(p, "rb"); if (!f) return NULL; char *b = calloc(1, 1 << 20); assert(fread(b, 1, (1 << 20) - 1, f) >= 0); fclose(f); return b; }
static void spit(const char *n, const char *t) { char p[200]; snprintf(p, sizeof p, "%s/%s", baseDir, n); FILE *f = fopen(p, "wb"); fputs(t, f); fclose(f); }
static void fresh(const char *plan) { assert(!system("rm -rf /tmp/btbl; mkdir -p /tmp/btbl")); strcpy(baseDir, "/tmp/btbl"); strcpy(dataDir, baseDir); spit("rutina.txt", plan); assert(loadProfiles("a", err, sizeof err)); if (err[0]) puts(err); assert(!err[0]); }
static void again(void) { assert(flushData()); assert(loadProfiles("a", err, sizeof err)); if (err[0]) puts(err); assert(!err[0]); }
static const char DAY[] = "# mancuernas=total\n[PIERNAS]\nSentadilla | barra | 3 | 8 | - | | \n\n[Calis]\n# calistenia\n# una nota mia\n"
"# bloque escalera 2\nDominadas | corporal | 8 | 1-2 | - | | 0x1 0x2 0x1 0x2 0x1 0x2 0x1 0x2 | CA01\nDominadas negativas | corporal | 5 | 3 | - | | | CA06\n"
"# bloque emom 1\nDominadas con goma | asistido | 9 | 4 | - | | 12,5x4 12,5x4 12,5x4 12,5x4 12,5x4 12,5x4 12,5x4 12,5x4 12,5x4 | CA04\n"
"# bloque emom 2\nRemo invertido | corporal | 5 | 5 | - | De rodillas\\nCompletas | | CA08\n# mismo bloque\nFlexiones | corporal | 3 | 10 | - | | | CO01\n";
static void clock_(void) {
    Work k;
    long long t = 1000000;
    fresh(DAY);
    Routine *r = &routines[1];
    assert(r->cali && !routines[0].cali && r->n == 5 && blkCount(r) == 4);
    assert(r->ex[0].fmt == FM_LADDER && r->ex[0].every == 2 && !r->ex[1].fmt && r->ex[2].fmt == FM_EMOM && r->ex[2].every == 1 && r->ex[3].every == 2 && r->ex[4].link && r->ex[4].sets == 5);
    assert(blkAt(r, 3) == 3 && blkOf(r, 4) == 3 && blockLen(r, 3) == 2 && blockFirst(r, 4) == 3);
    wkOpen(&k, r, 2);
    assert(k.rounds == 9 && k.plan == 36);
    wkPlace(&k, t);
    int go = 0, count = 0, end = 0;
    for (long long q = t; q <= t + PLACE_MS + 9 * 60000 + 500; q += 16) { // cada cuadro: un pitido por segundo, y ni uno de mas
        int e = wkTick(&k, q);
        go += !!(e & WE_GO); count += !!(e & WE_COUNT); end += !!(e & WE_END);
        long long in = q - t - PLACE_MS;
        if (in >= 0 && in < 9 * 60000) assert(k.state == WK_RUN && k.round == in / 60000);
        if (in > 6 * 60000 + 100 && in < 6 * 60000 + 117) wkMiss(&k);
    }
    int reps, full;
    assert(go == 9 && count == 30 && end == 1 && k.state == WK_DONE);
    assert(wkDone(&k, &reps, &full) == 9 && reps == 35 && full == 8 && k.ms == 9 * 60000 && !k.paused);
    // Un paron no regala ni quita minutos, y se vuelve donde estaba.
    wkOpen(&k, r, 2); wkGo(&k, t); wkTick(&k, t + 90000); assert(k.round == 1 && wkLeft(&k, t + 90000) == 30000);
    wkPause(&k, t + 90000); assert(!wkTick(&k, t + 9000000) && k.round == 1 && wkLeft(&k, t + 9000000) == 30000);
    wkResume(&k, t + 9000000); wkTick(&k, t + 9000000 + 29000); assert(k.round == 1); wkTick(&k, t + 9000000 + 30001); assert(k.round == 2 && k.paused);
    wkStop(&k, t + 9000000 + 40000, false); assert(k.round == 2 && k.state == WK_DONE && k.ms / 1000 == 130);
    // Dos fallos seguidos: ofrece una menos, una vez, y lo previsto sigue siendo lo de antes.
    wkOpen(&k, r, 2); wkGo(&k, t); wkMiss(&k); assert(!wkLower(&k)); wkTick(&k, t + 61000); wkMiss(&k); assert(wkLower(&k) == 3); wkTake(&k); assert(!wkLower(&k) && k.goal[2] == 3 && k.reps[8] == 3 && k.reps[1] == 3 && k.plan == 36);
    wkMiss(&k); assert(k.reps[1] == 4);
    wkTick(&k, t + 9 * 60000 + 1); wkDone(&k, &reps, &full); assert(reps == 3 + 4 + 7 * 3 && full == 1);
    // Dos ejercicios que se alternan, cada dos minutos.
    wkOpen(&k, r, 3); assert(k.n == 2 && k.rounds == 10 && k.plan == 75 && wkEx(&k, 3) == 1 && wkSet(&k, 3) == 2 && wkLen(&k) == 120000 && k.goal[1] == 10);
    char n[80]; noteAt(&r->ex[3], 2, n, sizeof n); assert(!strcmp(n, "De rodillas")); noteAt(&r->ex[3], 3, n, sizeof n); assert(!strcmp(n, "Completas"));
    // Si el reloj de la consola se atrasa, no se queda colgado.
    wkOpen(&k, r, 2); wkGo(&k, t); wkTick(&k, t - 3600000); assert(wkLeft(&k, t - 3600000) == 60000); wkTick(&k, t - 3600000 + 60001); assert(k.round == 1);
}
static void files(void) {
    fresh(DAY);
    char *was = slurp("rutina.txt");
    // Mover, quitar y volver a escribir: las notas siguen, las lineas de bloque van con su ejercicio y no se repiten.
    ruOpen(1); blkMove(3, -1); assert(ruSave() == PUT_OK); again();
    Routine *r = &routines[1];
    assert(blkCount(r) == 4 && r->ex[2].fmt == FM_EMOM && r->ex[2].every == 2 && r->ex[3].link && r->ex[4].every == 1);
    ruOpen(1); blkMove(2, 1); assert(ruSave() == PUT_OK); again();
    char *now = slurp("rutina.txt");
    assert(strstr(now, "# una nota mia") && strstr(now, "# calistenia") && !strstr(strstr(now, "# calistenia") + 5, "# calistenia"));
    r = &routines[1]; assert(r->ex[0].fmt == FM_LADDER && r->ex[2].every == 1 && r->ex[4].link);
    free(was); free(now);
    // Cambiar numeros.
    ruOpen(1); nuOpen(3); NumRow q[10]; assert(nuRows(q) == 4); nuStep(q[1], 1); nuStep(q[2], 1); nuStep(q[0], -1); assert(nuPut() && ruDirty && ruSave() == PUT_OK); again();
    r = &routines[1]; assert(r->ex[3].every == 1 && r->ex[3].sets == 6 && r->ex[4].sets == 6 && r->ex[3].planR[5] == 6 && r->ex[4].repMax == 10 && !strcmp(r->ex[3].note, "De rodillas\nCompletas"));
    // Bloque nuevo, con dos ejercicios, y quitar el primero.
    ruOpen(1); nuNew(FM_EMOM); const Card *a = NULL, *b = NULL;
    for (int i = 0; i < nCat; i++) { if (!strcmp(catalog[i].code, "CO07")) a = &catalog[i]; if (!strcmp(catalog[i].code, "CA13")) b = &catalog[i]; }
    Exercise x = ruFromCard(a), y = ruFromCard(b); assert(nuAdd(&x) && nuAdd(&y) && nuHas(&y)); assert(nuPut()); assert(ruSave() == PUT_OK); again();
    r = &routines[1]; assert(r->n == 7 && blkCount(r) == 5 && r->ex[6].link && r->ex[5].fmt == FM_EMOM && r->ex[5].sets == 10);
    ruOpen(1); nuOpen(5); nuDrop(0); assert(nuPut() && ruWork.n == 6 && !ruWork.ex[5].link); assert(ruSave() == PUT_OK); again();
    ruOpen(1); blkRemove(4); assert(ruSave() == PUT_OK); again(); assert(routines[1].n == 5);
    // Un dia nuevo.
    ruNew("Otro"); ruWork.cali = true; nuNew(FM_EMOM); assert(nuAdd(&x) && nuPut()); assert(ruSave() == PUT_OK); again(); assert(nRoutines == 3 && routines[2].cali && routines[2].ex[0].fmt == FM_EMOM);
    // Lo escrito a mano que no cuadra pasa a series normales, sin error.
    fresh("[X]\n# mismo bloque\nA | corporal | 3 | 5 | - |\n# bloque escalera 3\nB | corporal | 4 | 5 | - |\n# bloque emom 9\nC | corporal | 3 | 5 | - |\n# bloque patata\nD | corporal | 3 | 5 | - |\n");
    for (int i = 0; i < 4; i++) assert(!routines[0].ex[i].fmt && !routines[0].ex[i].link);
}
static void done_(void) {
    fresh(DAY);
    BlockRec b; memset(&b, 0, sizeof b);
    b.day = 20000; strcpy(b.routine, "Calis"); strcpy(b.ex, "Remo invertido"); strcpy(b.code, "CA08"); b.fmt = FM_EMOM; b.every = 2; b.plan = 75; b.reps = 70; b.full = 8; b.of = 10; b.secs = 1200;
    Routine *r = &routines[1];
    assert(!setsDone(20000, r, &r->ex[4])); assert(putBlock(&b));
    assert(setsDone(20000, r, &r->ex[3]) == 5 && setsDone(20000, r, &r->ex[4]) == 5 && !setsDone(20000, r, &r->ex[2]) && !setsDone(20001, r, &r->ex[4]));
    b.reps = 75; assert(putBlock(&b)); BlockRec c = b; c.day = 19990; c.reps = 60; assert(putBlock(&c));
    again(); const BlockRec *f = findBlock(20000, "Calis", "CA08"); assert(f && f->reps == 75 && f->of == 10 && lastBlock(20000, "Calis", "CA08")->reps == 60 && !lastBlock(19990, "Calis", "CA08"));
    // Cambiar el nombre del dia se lo lleva; con una serie apuntada, para que quede constancia.
    SetRec s = {.day = 20000, .set = 1, .reps = 5, .rir = 2}; strcpy(s.routine, "Calis"); strcpy(s.ex, "Remo invertido"); strcpy(s.code, "CA08"); assert(putSet(&s));
    ruOpen(1); assert(ruName("Martes")); assert(ruSave() == PUT_OK); assert(findBlock(20000, "Martes", "CA08")); again(); assert(findBlock(20000, "Martes", "CA08") && !findBlock(20000, "Calis", "CA08"));
    // Una linea rota no borra nada: se guarda copia.
    assert(tidyData()); char *t = slurp("bloques.csv"), *w = malloc(1 << 20); sprintf(w, "%sbasura;x\n2026-01-01;A;B;;emom;uno;2;3;4;5;0;0;0;\n", t); spit("bloques.csv", w);
    assert(loadProfiles("a", err, sizeof err) && err[0]); char *o = slurp("bloques-original.csv"); assert(o && !strcmp(o, w)); assert(findBlock(20000, "Martes", "CA08"));
    free(t); free(w); free(o);
    // Kilos cambiados al hacerlo.
    assert(planWeight("Martes", "CA04", 1500)); loadProfiles("a", err, sizeof err); assert(routines[1].ex[2].planW[8] == 1500 && routines[1].ex[2].fmt == FM_EMOM && routines[1].ex[3].every == 2);
    assert(planWeight("Martes", "CA04", 105000)); loadProfiles("a", err, sizeof err); assert(nRoutines > 1 && routines[1].ex[2].planW[8] == MAX_KG); // un peso imposible no se lleva por delante las rutinas
    assert(planWeight("Martes", "CA04", 1500)); loadProfiles("a", err, sizeof err);
}
static void ladder(void) {
    Work k; long long t = 5000000; int reps, full;
    fresh(DAY); cfg.rest = 90;
    wkOpen(&k, &routines[1], 0);
    assert(k.fmt == FM_LADDER && k.rounds == 8 && k.plan == 12);
    wkPlace(&k, t); assert(!wkResting(&k) && wkLeft(&k, t) == PLACE_MS);
    assert(wkTick(&k, t += PLACE_MS) & WE_GO); assert(k.state == WK_RUN);
    for (int i = 0; i < 100; i++) assert(!(wkTick(&k, t += 1000) & (WE_GO | WE_END | WE_COUNT))); // sin reloj: no avanza sola
    assert(k.round == 0); wkRung(&k, t, true);
    assert(k.round == 1 && wkResting(&k) && wkLeft(&k, t) == RUNG_MS && k.ms == 100000);
    wkPause(&k, t + 5000); wkResume(&k, t + 65000); assert(wkLeft(&k, t + 65000) == 10000); t += 65000;
    int beeps = 0, go = 0; for (int i = 0; i < 700; i++) { int e = wkTick(&k, t += 16); beeps += !!(e & WE_COUNT); go += !!(e & WE_GO); } assert(beeps == 3 && go == 1 && k.state == WK_RUN);
    wkMiss(&k); wkRung(&k, t, false); assert(k.reps[1] == 1 && k.miss[1] && wkLeft(&k, t) == 90000 && k.round == 2);
    wkGo(&k, t + 20000); t += 20000; assert(k.state == WK_RUN && !wkLower(&k));
    while (k.state != WK_DONE) { wkRung(&k, t += 5000, true); if (k.state != WK_DONE) wkGo(&k, t); }
    assert(wkDone(&k, &reps, &full) == 8 && reps == 11 && full == 7);
    wkOpen(&k, &routines[1], 0); wkGo(&k, t); wkRung(&k, t, true); wkGo(&k, t); wkStop(&k, t + 1000, false); assert(wkDone(&k, &reps, &full) == 1 && reps == 1);
    wkPlace(&k, t); assert(!wkResting(&k)); // seguir
    // Montarla.
    ruOpen(1); nuOpen(0); NumRow q[10]; assert(nuRows(q) == 2 && q[0].what == NR_LADDERS);
    nuStep(q[1], 1); assert(nu.ex[0].every == 3 && nu.ex[0].sets == 12); nuStep(q[1], 1); assert(nu.ex[0].every == 4 && nu.ex[0].sets == 12); nuStep(q[1], 1); assert(nu.ex[0].every == 5 && nu.ex[0].sets == 15); nuStep(q[1], 1); assert(nu.ex[0].every == 5);
    nuStep(q[0], 1); assert(nu.ex[0].sets == 15); nuStep(q[0], -1); assert(nu.ex[0].sets == 10); assert(nuPut() && ruSave() == PUT_OK); again();
    Exercise *e = &routines[1].ex[0]; assert(e->fmt == FM_LADDER && e->every == 5 && e->sets == 10 && e->planR[4] == 5 && e->planR[5] == 1);
    char b[64]; blkText(e, 1, b, sizeof b); assert(!strcmp(b, "1-2-3-4-5 · 2 veces"));
    SetRec s = {.day = 20000, .set = 1, .reps = 6, .rir = 2}; strcpy(s.routine, "X"); strcpy(s.ex, "Dominadas"); strcpy(s.code, "CA01"); assert(putSet(&s));
    assert(rungsMost(e) == 3); ruOpen(1); nuOpen(0); nuStep(q[1], 1); assert(nu.ex[0].every == 5); nuStep(q[1], -1); assert(nu.ex[0].every == 4); nuStep(q[1], 1); assert(nu.ex[0].every == 4);
    nuNew(FM_LADDER); Exercise x = routines[1].ex[0]; assert(nuAdd(&x) && nu.ex[0].every == 3 && nu.ex[0].sets == 12 && !nuAdd(&x));
}
static void circuit(void) {
    Work k; long long t = 5000000; int reps, full;
    fresh("[C]\n# calistenia\n# bloque circuito 12\nRemo invertido | corporal | 1 | 5 | - | | | CA08\n# mismo bloque\nFlexiones | corporal | 1 | 8 | - | | | CO01\n# mismo bloque\nPlancha | corporal | 1 | 20 | - | | | tiempo | CO15\n");
    Routine *r = &routines[0]; assert(r->n == 3 && r->ex[2].link && r->ex[0].fmt == FM_CIRC && r->ex[0].every == 12);
    wkOpen(&k, r, 0); assert(k.n == 3 && k.rounds == 159 && !k.plan);
    wkPlace(&k, t); wkTick(&k, t += PLACE_MS); assert(k.state == WK_RUN && wkLeft(&k, t) == 720000);
    for (int i = 0; i < 20; i++) assert(wkLap(&k)); // mas de 15
    wkPause(&k, t + 60000); assert(!wkLap(&k)); wkResume(&k, t + 100000);
    assert(!(wkTick(&k, t + 40000 + 719000) & WE_END)); assert(wkTick(&k, t + 40000 + 720000) & WE_END);
    assert(k.state == WK_DONE && k.laps == 20 && k.round == 63 && k.paused && k.ms == 720000);
    wkDone(&k, &reps, &full); assert(full == 20 && reps == 20 * 13);
    k.reps[60] = 5; k.reps[61] = 3; wkDone(&k, &reps, &full); assert(full == 20 && reps == 20 * 13 + 8);
    wkLaps(&k, 19); wkDone(&k, &reps, &full); assert(full == 19 && reps == 19 * 13 + 8 && k.reps[57] == 5 && k.reps[58] == 3);
    wkLaps(&k, 21); wkDone(&k, &reps, &full); assert(full == 21 && reps == 21 * 13 + 8); wkLaps(&k, -1); assert(k.laps == 21);
    k.reps[64] = 8; k.reps[65] = 20; wkDone(&k, &reps, &full); assert(full == 22); // la de a medias, entera
    wkLaps(&k, 99); assert(k.laps == 21); wkLaps(&k, 52); assert(k.laps == 52); wkLaps(&k, 53); assert(k.laps == 52);
    wkOpen(&k, r, 0); wkGo(&k, t); int n = 0; while (wkLap(&k)) n++; assert(n == 52); wkTick(&k, t + 800000); assert(k.laps == 52 && k.round == 159);
    wkOpen(&k, r, 0); wkPlace(&k, t); wkPause(&k, t + 10); wkStop(&k, t + 20, false); assert(!k.round);
    wkOpen(&k, r, 0); wkGo(&k, t); wkStop(&k, t + 30000, false); assert(k.round == 3 && !k.laps && k.ms == 30000); wkDone(&k, &reps, &full); assert(!reps && !full);
    // Hecho: solo cuando se da por bueno.
    SetRec s = {.day = 20000, .set = 17, .reps = 5, .rir = 2}; strcpy(s.routine, "C"); strcpy(s.ex, "Remo invertido"); strcpy(s.code, "CA08"); assert(putSet(&s)); s.set = 1; assert(putSet(&s)); again(); r = &routines[0];
    assert(findSet(20000, "C", "CA08", 17) && !setsDone(20000, r, &r->ex[0]));
    BlockRec b; memset(&b, 0, sizeof b); b.day = 20000; strcpy(b.routine, "C"); strcpy(b.ex, "Remo invertido"); strcpy(b.code, "CA08"); b.fmt = FM_CIRC; b.every = 12; b.reps = 85; b.full = 17; b.extra = 5; b.secs = 720; assert(putBlock(&b)); again(); r = &routines[0];
    assert(routineSetsDone(20000, r) == plannedSets(r) && findBlock(20000, "C", "CA08")->extra == 5 && findBlock(20000, "C", "CA08")->fmt == FM_CIRC);
    ruOpen(0); nuOpen(0); NumRow q[10]; assert(nuRows(q) == 4 && q[0].what == NR_TOTAL && q[1].what == NR_REPS); nuStep(q[0], 3); nuStep(q[2], 1); nuStep(q[3], 1); assert(nuPut() && ruSave() == PUT_OK); again(); r = &routines[0];
    assert(r->ex[2].every == 15 && r->ex[0].every == 15 && r->ex[1].repMax == 9 && r->ex[2].repMax == 25 && r->ex[1].sets == 1);
    char x[64]; blkText(r->ex, 3, x, sizeof x); assert(!strcmp(x, "15 min · 3 ejercicios")); assert(blkSecs(r, 0) == 900);
}
static const char FAB[] = "# por bloques | Mi día | Dominadas=escalera | Dominadas con goma=emom | Remo invertido=emom\n# mancuernas=total\n[OTRO]\nPress banca | mancuernas | 3 | 10 | - |  |\n\n[Mi día]\nDominadas | corporal | 3 | 5-7 | - |  | 0x7 0x6 0x5\n"
"Dominadas negativas | corporal | 2 | 4 | - |  | 0x4 0x4\nDominadas con goma | asistido | 4 | 8-12 | - |  | 22,5x12 22,5x10 22,5x9 22,5x8\nRemo invertido | corporal | 5 | 6-11 | - | 2 fáciles\\n3 difíciles | 0x11 0x9 0x8 0x7 0x6\n";
static void put(int day, const char *r, const char *e, int set, int w, int reps) { SetRec s = {.day = day, .set = set, .w = w, .reps = reps, .rir = 2}; strcpy(s.routine, r); strcpy(s.ex, e); assert(putSet(&s)); }
static void tune(void) {
    Routine a;
    factoryPlan = NULL; fresh(DAY); assert(!giftName() && !tuneDay(20000, NULL)); // la limpia no ofrece nada
    factoryPlan = FAB; assert(!system("rm -rf /tmp/btbl")); assert(loadProfiles("a", err, sizeof err) && !err[0]);
    assert(nRoutines == 2 && !routines[1].cali && !strstr(slurp("rutina.txt"), "por bloques") && !giftName());
    put(20000, "Mi día", "Dominadas", 1, 0, 7); put(20000, "Mi día", "Dominadas con goma", 4, 2250, 8); put(20000, "Mi día", "Remo invertido", 5, 0, 6);
    startSession("Mi día", 20000 * 86400LL + 3600); endSession(20000 * 86400LL + 7200); assert(tidyData());
    assert(!tuneDay(20000, &a)); // hoy ya la ha hecho: mañana
    const Routine *r = tuneDay(20001, &a); assert(r == &routines[1] && a.cali && a.n == 4);
    assert(a.ex[0].fmt == FM_LADDER && a.ex[0].every == 3 && a.ex[0].sets == 9 && !a.ex[1].fmt && a.ex[1].nPlan == 2 && a.ex[2].fmt == FM_EMOM && a.ex[2].sets == 7 && a.ex[2].planR[0] == 6 && a.ex[2].planW[6] == 2250 && a.ex[3].sets == 8 && a.ex[3].planR[7] == 5);
    char *plan = slurp("rutina.txt"), *hist = slurp("series.csv"), *time = slurp("tiempos.csv");
    copyClock(20001, 600);
    // sin sitio para la copia no se cambia nada, y vuelve a preguntar otro dia
    spit("copias", "no es una carpeta"); assert(takeTune(20001, true) == PUT_FAIL && !strcmp(slurp("rutina.txt"), plan) && !cfg.tuned); remove("/tmp/btbl/copias");
    assert(takeTune(20001, true) == PUT_OK && !tuneDay(20001, NULL) && routines[1].cali && !strcmp(slurp("rutina-antes-de-calistenia.txt"), plan));
    CopyInfo c[8]; assert(copyList(c, 8) >= 1 && c[0].before && !c[0].wiped && c[0].sets == 3);
    again(); assert(!tuneDay(20002, NULL) && !giftName() && routines[1].ex[0].fmt == FM_LADDER && !strcmp(routines[1].ex[3].note, "2 fáciles\n3 difíciles"));
    assert(!strcmp(slurp("series.csv"), hist) && !strcmp(slurp("tiempos.csv"), time) && trained(20000, "Mi día") && findSet(20000, "Mi día", "Remo invertido", 5) && lastDay("Mi día", 20001) == 20000 && lastSession("Mi día")->secs == 3600);
    char n[80]; noteAt(&routines[1].ex[3], 3, n, sizeof n); assert(!strcmp(n, "2 fáciles")); noteAt(&routines[1].ex[3], 4, n, sizeof n); assert(!strcmp(n, "3 difíciles"));
    // dice que no: no insiste. Cambiada de numeros, con uno de mas; renombrada o borrada, nada
    assert(!system("rm -rf /tmp/btbl")); assert(loadProfiles("a", err, sizeof err)); assert(takeTune(1, false) == PUT_OK && !tuneDay(1, NULL)); again(); assert(!tuneDay(1, NULL) && !routines[1].cali);
    fresh("# mancuernas=total\n[Mi día]\nDominadas | corporal | 5 | 20 | - |  |\nFlexiones | corporal | 3 | 10 | - |  |  | CO01\nDominadas con goma | asistido | 2 | 1 | - |  | 10x1 10x1\n");
    assert(tuneDay(1, &a) && a.n == 3 && a.ex[0].every == 5 && a.ex[0].sets == 15 && !a.ex[1].fmt && a.ex[1].sets == 3 && a.ex[2].sets == 2 && a.ex[2].planR[0] == 1);
    fresh("[Otra]\nDominadas | corporal | 5 | 20 | - |  |\n"); assert(!tuneDay(1, NULL) && giftName()); // a quien nunca se le ofrecio, una vez y ya por bloques
    assert(takeGift(true) == PUT_OK && !giftName() && nRoutines == 2 && routines[1].cali && routines[1].ex[2].fmt == FM_EMOM && !tuneDay(1, NULL)); again(); assert(routines[1].cali);
    ruRemove(1); again(); assert(!giftName() && !tuneDay(1, NULL));
    factoryPlan = NULL;
}
static void days(void) {
    fresh(DAY);
    for (int l = 0; l < NLANG; l++) for (int i = 0; i < NEXAMPLE; i++) { lang = l; exampleDay(i); assert(ruSave() == PUT_OK); printf("%s: %d min, %d bloques\n", ruWork.name, dayMins(&ruWork), blkCount(&ruWork)); }
    lang = ES; exampleDay(0); assert(!strcmp(ruWork.name + strlen(ruWork.name) - 2, " 2")); assert(ruWork.n == 5 && ruWork.ex[2].link && ruWork.ex[0].timed && ruWork.ex[4].repMin == 20); again(); assert(nRoutines == 8);
    Routine *r = &routines[4]; assert(r->cali && blkCount(r) == 3 && r->ex[1].fmt == FM_CIRC && r->ex[1].every == 12 && blockLen(r, 1) == 3 && r->ex[3].repMin == 12);
    // el resumen
    fresh(DAY); r = &routines[1]; assert(!dayPoints(20000, r));
    BlockRec b; memset(&b, 0, sizeof b); b.day = 20000; strcpy(b.routine, "Calis"); strcpy(b.ex, "Remo invertido"); strcpy(b.code, "CA08"); strcpy(b.with[0], "CO01"); b.fmt = FM_EMOM; b.every = 2; b.plan = 75; b.reps = 60; b.full = 8; b.of = 10; assert(putBlock(&b));
    SetRec s = {.day = 20000, .set = 1, .reps = 3, .rir = 2}; strcpy(s.routine, "Calis"); strcpy(s.ex, "Dominadas negativas"); strcpy(s.code, "CA06"); assert(putSet(&s)); s.set = 2; assert(putSet(&s));
    BlockDone d = blkDone(20000, r, 3); assert(d.any && d.done == 8 && d.of == 10 && d.reps == 60 && d.plan == 75); d = blkDone(20000, r, 1); assert(d.done == 2 && d.of == 5 && d.reps == 6 && !d.plan); assert(!blkDone(20000, r, 0).any && dayPoints(20000, r) == 30); // 0, 40, 0 y 80
    // quien iba en el bloque, tambien al volver a abrir
    again(); strcpy(s.ex, "Flexiones"); strcpy(s.code, "CO01"); assert(inBlock(&s)); strcpy(s.code, "CA06"); assert(!inBlock(&s)); strcpy(s.code, "CA08"); assert(inBlock(&s)); s.day++; assert(!inBlock(&s));
}
int main(void) { clock_(); ladder(); circuit(); files(); done_(); tune(); days(); puts("bloques: todo correcto"); return 0; }
