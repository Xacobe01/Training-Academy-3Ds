// copias_cli carpeta orden [ruta]: para las pruebas de las copias. Ver tests/copias.py
#include "../source/core.h"
#include "../source/copias.h"
#include <stdio.h>
#include <stdlib.h>
#include <string.h>
int main(int c, char **v) {
    char e[300] = "";
    CopyInfo x[MAX_COPIES];
    snprintf(baseDir, sizeof baseDir, "%s/3ds/bigtrain", v[1]);
    snprintf(copyDir, sizeof copyDir, "%s/Training Academy", v[1]);
    snprintf(copyOld, sizeof copyOld, "%s/Big Training Academy", v[1]);
    copyClock(c > 4 ? atoi(v[4]) : 20812, 600);
    if (!strcmp(v[2], "restore")) { copyResume(); int r = copyRestore(v[3]); printf("%d\n", r); return 0; }
    if (!strcmp(v[2], "resume")) { printf("%d\n", copyResume()); return 0; }
    if (!strcmp(v[2], "offer")) { bool o = copyOffer(x); printf("%d %d %d\n", o, o ? x->sets : 0, o ? x->profiles : 0); return 0; }
    if (!strcmp(v[2], "aside")) { printf("%d\n", copySetAside()); return 0; }
    if (!strcmp(v[2], "list")) { int n = copyList(x, MAX_COPIES); for (int i = 0; i < n; i++) printf("%s %d %d %d %d\n", strrchr(x[i].path, '/') + 1, x[i].day, x[i].sets, x[i].monthly, x[i].before); return 0; }
    if (getenv("PLAN")) { FILE *f = fopen(getenv("PLAN"), "rb"); char *t = calloc(1, 1 << 16); fread(t, 1, (1 << 16) - 1, f); fclose(f); factoryPlan = t; } // como la version personal
    if (!loadProfiles("Ana", e, sizeof e)) { printf("NO ABRE %s\n", e); return 1; }
    if (!strcmp(v[2], "wipe")) { int r = copyWipe(!strcmp(v[3], "todo") ? NULL : !strcmp(v[3], "0") ? "" : v[3]); printf("%d\n", r); return 0; }
    if (!strcmp(v[2], "historial")) { // como giveHistory en main.c
        FILE *f = fopen(v[3], "rb"); char *t = calloc(1, 1 << 20); fread(t, 1, (1 << 20) - 1, f); fclose(f);
        int who = historyOwner(t), n = -2;
        if (historyDue(who)) { if (openProfile(who, e, sizeof e) && (!nSets || copyDated("antes-del-historial") == CP_OK)) n = addHistory(t); }
        printf("%d %d\n", n, who); return 0;
    }
    if (!strcmp(v[2], "cuenta")) { // series, dias con series, tiempos de cada ejercicio
        Totals t = totals(0, 100000); printf("series %d dias %d segundos %d kilos %.1f\n", nSets, t.days, t.secs, t.vol);
        for (int i = 0; i < exerciseCount(); i++) { SetRec *b = bestSet(exerciseKey(i), -1); int n = 0; for (int k = 0; k < nSets; k++) n += exerciseId(k) == i; printf("%s|%s|%d|%d|%d|%d\n", exerciseKey(i), nameOf(exerciseKey(i)), n, b->w, b->reps, b->secs); }
        const char *r[8]; int seen = 0; for (int d = 20400; d < 20900; d++) { int k = dayRoutines(d, r, 8); for (int i = 0; i < k; i++) seen++; } printf("entrenos por dia y nombre %d\n", seen);
        return 0;
    }
    if (!strcmp(v[2], "make")) printf("%d\n", copyMake());
    if (!strcmp(v[2], "stale")) printf("%d\n", copyStale());
    if (!strcmp(v[2], "month")) printf("%d\n", copyMonthly());
    if (!strcmp(v[2], "fill")) {
        for (int p = 0; p < 2; p++) {
            for (int i = 0; i < atoi(v[3]); i++) { SetRec s = {.day = 20000 + i / 20, .set = 1 + i % 4, .w = 2000 + i, .reps = 5}; strcpy(s.routine, routines[0].name); strcpy(s.ex, routines[0].ex[i / 4 % 5].name); if (!putSet(&s)) return 3; }
            if (!p && !(nProfiles > 1 || addProfile("Ñu")) ) return 4;
            if (!p && !openProfile(1, e, sizeof e)) return 5;
        }
        openProfile(0, e, sizeof e);
    }
    return 0;
}
