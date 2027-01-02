// El plan de un dia. Sin argumentos, las pruebas; «test_hoy put carpeta» cambia el plan y «test_hoy ver carpeta» lo enseña (tests/hoy.py, con apagones).
#include "../source/logros.h"
#include "../source/rutinas.h"
#include "../source/copias.h"
#include <assert.h>
#include <stdio.h>
#include <stdlib.h>
#include <string.h>
#include <sys/stat.h>
#define D "/tmp/thoy"
static const char PLAN[] = "# mancuernas=total\n[Uno]\n# una nota\nPress banca | barra | 3 | 8 | 2 | codo cerrado\\nsin prisa | 40x8 42.5x8 45x8 | BA01\nDominada | corporal | 2 | 5 | 2 | | | CA01\nCurl | mancuernas | 2 | 10 | 2 | | 20x10 20x10 | MA10\n"
    "[Bloques]\n# calistenia\n# bloque emom 1\nFlexiones | corporal | 10 | 10 | - | | | CO01\n# mismo bloque\nFondos | corporal | 10 | 5 | - | | | CO12\nPlancha | corporal | 3 | 40 | - | | | tiempo | CO15\n";
static void open_(const char *d) { char e[200] = ""; strcpy(baseDir, d); strcpy(dataDir, d); mkdir(d, 0777); factoryPlan = PLAN; setOldNames(NULL); assert(loadProfiles("Ana", e, sizeof e)); if (e[0]) printf("%s\n", e); }
static void put(int day, int r, int ex, int set) {
    const Exercise *e = &planOf(day, r)->ex[ex];
    SetRec s = {.day = day, .set = set, .w = e->eq == EQ_BODY ? 0 : 4000, .reps = e->timed ? 0 : 8, .secs = e->timed ? 40 : 0};
    strcpy(s.routine, routines[r].name); strcpy(s.ex, e->name); strcpy(s.code, e->code); assert(putSet(&s));
}
static char *file(const char *n) { char *t = dataText(n); return t ? t : strdup(""); }
static void show(void) { for (int i = 0; i < nRoutines; i++) for (int d = 20000; d < 20040; d++) if (planOf(d, i) != &routines[i]) { const Routine *q = planOf(d, i); printf("%d %s:", d, q->name); for (int k = 0; k < q->n; k++) printf(" %s x%d", exKey(&q->ex[k]), q->ex[k].sets); printf("\n"); } }
int main(int argc, char **argv) {
    if (argc == 3) {
        open_(argv[2]);
        if (!strcmp(argv[1], "put")) { Routine q = *planOf(20003, 0); q.ex[0].sets = 5; if (!planPut(20003, 0, &q)) return 1; } else show();
        printf("%d\n", nSets);
        return 0;
    }
    system("rm -rf " D); open_(D);
    assert(nRoutines == 2 && routines[1].cali);
    char *was = file("rutina.txt"), e[200];
    // mas series y un ejercicio mas, solo hoy
    put(20000, 0, 0, 1); put(20000, 0, 0, 2);
    Routine q = *planOf(20000, 0); q.ex[0].sets = 5; q.ex[3] = (Exercise){.eq = EQ_BODY, .sets = 2, .repMin = 12, .repMax = 15, .rirMax = 4}; strcpy(q.ex[3].name, "Zancada"); strcpy(q.ex[3].code, "CO17"); q.n = 4;
    assert(planPut(20000, 0, &q) && planChanged(20000, 0) && planOf(20000, 0)->n == 4 && plannedSets(planOf(20000, 0)) == 11);
    assert(!planChanged(20001, 0) && planOf(20001, 0) == &routines[0] && routines[0].n == 3); // medianoche: mañana, la rutina
    assert(planOf(20000, 1) == &routines[1]);
    put(20000, 0, 3, 1); put(20000, 0, 0, 5);
    assert(routineSetsDone(20000, planOf(20000, 0)) == 4 && findExercise("CO17") && leftHalf(20000, 0) == 4);
    assert(!strcmp(file("rutina.txt"), was));
    // al volver a abrir, igual; letra por letra con notas y kilos
    Routine now = *planOf(20000, 0); open_(D); assert(planChanged(20000, 0)); const Routine *o = planOf(20000, 0);
    assert(o->n == now.n && !strcmp(o->ex[0].note, "codo cerrado\nsin prisa") && o->ex[0].planW[1] == 4250 && o->ex[2].planW[0] == 2000 && o->ex[0].nPlan == 3 && findExercise("CO17"));
    // no se baja de lo hecho, y quitar deja lo hecho
    q = *o; q.ex[0].sets = 1; assert(planPut(20000, 0, &q) && planOf(20000, 0)->ex[0].sets == 5);
    q = *planOf(20000, 0); q.n = 3; assert(planPut(20000, 0, &q)); o = planOf(20000, 0); assert(o->n == 4 && o->ex[3].sets == 1 && !strcmp(o->ex[3].code, "CO17"));
    q = *o; memmove(&q.ex[1], &q.ex[2], 2 * sizeof *q.ex); q.n = 3; assert(planPut(20000, 0, &q) && planOf(20000, 0)->n == 3); // sin empezar: se va
    q = *planOf(20000, 0); q.ex[2] = q.ex[0]; assert(!planPut(20000, 0, &q)); q.n = 0; assert(planPut(20000, 0, &q) && planOf(20000, 0)->n == 2); // solo queda lo hecho
    assert(!strcmp(file("rutina.txt"), was));
    q = routines[0]; q.ex[1].sets = 99; assert(planPut(20001, 0, &q) && planOf(20001, 0)->ex[1].sets == MAX_SETS);
    assert(planPut(20001, 0, &routines[0]) && planOf(20001, 0) == &routines[0]); // otra vez como la rutina
    q = routines[0]; q.n = 0; assert(!planPut(20001, 0, &q)); // vacio no
    q = routines[0]; while (q.n < MAX_EX) { q.ex[q.n] = q.ex[1]; q.ex[q.n].code[0] = 0; sprintf(q.ex[q.n].name, "Otro %d", q.n); q.n++; } assert(planPut(20001, 0, &q)); put(20001, 0, 11, 1);
    Routine r12 = *planOf(20001, 0); strcpy(r12.ex[11].name, "Cambiado"); assert(!planPut(20001, 0, &r12) && !strcmp(planOf(20001, 0)->ex[11].name, "Otro 11")); // no caben trece
    // bloques: uno empezado no se cambia; lo demas si
    put(20002, 1, 0, 1); q = routines[1]; q.ex[0].sets = q.ex[1].sets = 4; q.ex[2].sets = 4; assert(planPut(20002, 1, &q)); o = planOf(20002, 1);
    assert(o->n == 3 && o->ex[0].sets == 10 && o->ex[1].link && o->ex[1].sets == 10 && o->ex[2].sets == 4 && o->cali);
    q = *o; memmove(&q.ex[0], &q.ex[2], sizeof *q.ex); q.n = 1; assert(planPut(20002, 1, &q)); o = planOf(20002, 1); assert(o->n == 3 && o->ex[0].fmt == FM_EMOM && o->ex[1].link && !o->ex[2].link);
    open_(D); o = planOf(20002, 1); assert(o->n == 3 && o->ex[0].fmt == FM_EMOM && o->ex[0].every == 1 && o->ex[1].link && o->ex[2].timed);
    // kilos para la proxima, en la rutina y en el plan
    assert(planWeight("Uno", "MA10", 2500)); assert(planOf(20000, 0)->ex[0].planW[0] == 4000); assert(routines[0].ex[2].planW[0] == 2500 && planOf(20001, 0)->ex[2].planW[0] == 2500);
    // cambiar el nombre a la rutina
    static Routine list[MAX_ROUTINES]; int from[MAX_ROUTINES]; memcpy(list, routines, sizeof list); for (int i = 0; i < MAX_ROUTINES; i++) from[i] = i;
    strcpy(list[0].name, "Bloques"); strcpy(list[1].name, "Uno"); assert(putRoutines(list, 2, from) == PUT_OK); // se cambian el nombre entre si
    assert(planChanged(20000, 0) && planChanged(20002, 1) && planOf(20002, 1)->cali && !planOf(20000, 0)->cali); open_(D); assert(planChanged(20000, 0) && planChanged(20002, 1));
    memcpy(list, routines, sizeof list); strcpy(list[0].name, "Uno"); strcpy(list[1].name, "Bloques"); assert(putRoutines(list, 2, from) == PUT_OK);
    // se guardan ocho dias
    for (int d = 20010; d < 20020; d++) { q = routines[0]; q.ex[0].sets = 6; assert(planPut(d, 0, &q)); }
    assert(!planChanged(20000, 0) && !planChanged(20011, 0) && planChanged(20012, 0) && planChanged(20019, 0)); open_(D); assert(planChanged(20012, 0) && planChanged(20019, 0));
    // a medias o finalizado
    put(20020, 0, 0, 1); assert(leftHalf(20020, 0) == 1 && nextRoutine(20020) == 0);
    long long t0 = 20020 * 86400LL + 36000; assert(startSession("Uno", t0) && touchSession(t0 + 60)); assert(leftHalf(20020, 0) == 1);
    assert(closeForgotten(t0 + 60 + 4 * 3600) && leftHalf(20020, 0) == 1 && nextRoutine(20020) == 0); // se cerro solo: a medias
    assert(startSession("Uno", t0 + 20000) && touchSession(t0 + 20060) && endSession(t0 + 20075)); assert(!leftHalf(20020, 0) && nextRoutine(20020) == 1); // lo finalizo
    open_(D); assert(!leftHalf(20020, 0) && nextRoutine(20020) == 1);
    // varias personas
    int n = nSets; assert(addProfile("Ñu") && openProfile(1, e, sizeof e)); assert(planOf(20019, 0) == &routines[0]); q = routines[0]; q.ex[0].sets = 7; assert(planPut(20019, 0, &q));
    assert(openProfile(0, e, sizeof e) && planOf(20019, 0)->ex[0].sets == 6 && nSets == n); assert(openProfile(1, e, sizeof e) && planOf(20019, 0)->ex[0].sets == 7); assert(openProfile(0, e, sizeof e));
    // editar el entreno en marcha desde la pantalla, y guardarlo o no en la rutina
    put(20030, 0, 0, 1); put(20030, 0, 0, 2); free(was); was = file("rutina.txt"); ruOpenDay(20030, 0); assert(ruDay == 20030 && ruBegun(0) && !ruBegun(1) && ruSave() == PUT_OK && !planChanged(20030, 0));
    ruWork.ex[0].sets = 1; ruWork.ex[1].sets = 4; ruDirty = true; assert(ruSave() == PUT_OK && ruWork.ex[0].sets == 2 && ruWork.ex[1].sets == 4 && planChanged(20030, 0) && !strcmp(file("rutina.txt"), was));
    open_(D); assert(planOf(20030, 0)->ex[1].sets == 4 && routines[0].ex[1].sets == 2 && planOf(20031, 0) == &routines[0]);
    n = nSets; assert(ruKeepDay(20030, 0) == PUT_OK && routines[0].ex[1].sets == 4 && routines[0].ex[0].sets == 2 && !strcmp(routines[0].ex[0].note, "codo cerrado\nsin prisa") && nSets == n && nRoutines == 2 && !planChanged(20030, 0));
    open_(D); assert(routines[0].ex[1].sets == 4 && routines[1].n == 3 && routines[1].cali && nSets == n);
    put(20031, 1, 1, 1); ruOpenDay(20031, 1); assert(ruBegun(0) && ruBegun(1) && !ruBegun(2)); // el bloque entero
    ruOpen(0); assert(ruDay == -1 && !ruBegun(0));
    // si logros.txt no se puede escribir, se escribe la proxima vez aunque no haya nada nuevo
    logroSeen(); remove(D "/logros.txt"); mkdir(D "/logros.txt.tmp", 0777); mkdir(D "/logros.txt.tmp/x", 0777); assert(!logroFull(20030) && !logroFull(20030)); system("rm -rf " D "/logros.txt.tmp");
    assert(logroFull(20030)); was = file("logros.txt"); assert(strstr(was, "completo;")); 
    // uno suelto y empezado, puesto como si fuera del bloque de delante: no baja de lo hecho
    put(20032, 1, 2, 1); put(20032, 1, 2, 3); q = *planOf(20032, 1); q.ex[2].link = true; q.ex[0].sets = q.ex[1].sets = 2; assert(planPut(20032, 1, &q)); o = planOf(20032, 1);
    for (int i = 0; i < o->n; i++) if (!strcmp(o->ex[i].code, "CO15")) { assert(o->ex[i].sets >= 3 && !o->ex[i].fmt && !o->ex[i].link); n = -1; } assert(n == -1);
    // un archivo estropeado no molesta: vale la rutina, o lo que se entienda
    FILE *f = fopen(D "/hoy.txt", "w"); fputs("# dia 2024-10-20\n[Uno]\nbasura\n# dia 2024-10-21\n[Uno]\nPress banca | barra | 4 | 8 | 2 | | | BA01\n# dia 2024-10-2", f); fclose(f);
    open_(D); assert(!planChanged(dayFromCivil(2024, 10, 20), 0) && planOf(dayFromCivil(2024, 10, 21), 0)->ex[0].sets == 4); f = fopen(D "/hoy.txt", "w"); fclose(f); open_(D); assert(!planChanged(20019, 0));
    printf("plan de hoy: todo correcto\n");
    return 0;
}
