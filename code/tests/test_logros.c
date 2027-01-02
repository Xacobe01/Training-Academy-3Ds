// Cuenta un historial y lo imprime, para compararlo con simula.py (tests/logros.py). Sin argumentos, pruebas sueltas.
#include "../source/logros.h"
#include "../source/copias.h"
#include <assert.h>
#include <stdio.h>
#include <stdlib.h>
#include <string.h>
#include <sys/stat.h>
#include <time.h>
static char *all(const char *p) { FILE *f = fopen(p, "rb"); assert(f); char *t = calloc(1, 1 << 21); fread(t, 1, (1 << 21) - 1, f); fclose(f); return t; }
static void person(const char *dir, const char *hist, const char *plan, const char *names) { // como la version personal al abrirse
    char e[200]; strcpy(baseDir, dir); mkdir(dir, 0777); copyClock(20816, 600); factoryPlan = all(plan); setOldNames(all(names));
    assert(loadProfiles("Ana", e, sizeof e)); assert(addHistory(all(hist)) > 0); assert(loadProfiles("Ana", e, sizeof e));
}
static void open_(const char *dir) { char e[200]; strcpy(baseDir, dir); strcpy(dataDir, dir); mkdir(dir, 0777); setOldNames(NULL); assert(loadProfiles("Ana", e, sizeof e)); if (e[0]) fprintf(stderr, "%s\n", e); }
static void dump(void) {
    printf("xp"); for (int i = 0; i < 5; i++) printf(" %d", xpOf(i));
    printf("\nnivel %d records %d dias %d\n", levelNow().level, recordsTotal(), generalHave(0));
    for (int i = 0; i < nGeneral; i++) if (generalDay(i) >= 0) printf("g %s %d\n", general[i].id, generalDay(i));
    for (int i = 0; i < exLogros(); i++) { ExView v = exLogro(i); for (int q = 0; q < NEXTRA; q++) if (v.got[q] >= 0) printf("e %s %d %d\n", v.key, q, v.got[q]); }
}
int main(int argc, char **argv) {
    if (argc > 1) {
        if (argc > 4) person(argv[1], argv[2], argv[3], argv[4]); else open_(argv[1]);
        clock_t a = clock(); logroSync(); fprintf(stderr, "%d series, %.1f ms\n", nSets, (clock() - a) * 1000.0 / CLOCKS_PER_SEC);
        dump();
        if (argc == 3) { // dia a dia, como al usarla, tiene que dar lo mismo
            SetRec *all = malloc(nSets * sizeof *all); int n = nSets; memcpy(all, sets, n * sizeof *all);
            Level l = levelNow(); int r = recordsTotal();
            nSets = 0; dataTouched(0); 
            for (int i = 0; i < n; i++) { assert(putSet(&all[i])); logroSync(); }
            assert(levelNow().xp == l.xp && recordsTotal() == r);
            srand(1);
            for (int k = 0; k < 40; k++) { // borrar o cambiar una y volver a ponerla deja todo igual
                int i = k % 2 ? nSets - 1 - rand() % 12 : rand() % nSets; SetRec s = sets[i], c = s;
                if (k % 3) { assert(deleteSet(&sets[i])); } else { c.w += 5000; c.reps += 20; assert(putSet(&c)); }
                logroSync(); int x = levelNow().xp, y = recordsTotal();
                dataTouched(0); logroSync(); assert(x == levelNow().xp && y == recordsTotal()); // la via corta y la larga dicen lo mismo
                assert(putSet(&s)); 
            }
            fprintf(stderr, "de una en una: bien\n");
        }
        return 0;
    }
    // ---- sueltas
    static const char PLAN[] = "# mancuernas=total\n[Uno]\nPress banca | barra | 2 | 8 | 2 | | 40x8 | BA01\nDominada | corporal | 2 | 5 | 2 | | | CA01\n";
    factoryPlan = PLAN;
    system("rm -rf /tmp/tlogros"); open_("/tmp/tlogros");
    SetRec b = {.set = 1, .w = 4000, .reps = 8, .hands = HANDS_NONE}; strcpy(b.routine, "Uno"); strcpy(b.ex, "Press banca"); strcpy(b.code, "BA01");
    #define PUT(d, n, kg, r) ({ b.day = d; b.set = n; b.w = kg * 100; b.reps = r; assert(putSet(&b)); logroSync(); findSet(d, "Uno", "BA01", n); })
    logroSync(); assert(!logroFirst() && !logroNews(NULL, 0) && levelNow().level == 1 && weightMissing());
    SetRec *s = PUT(20000, 1, 40, 8); assert(setMedal(s) == MEDAL_NONE && !bigJump(s)); // el primer dia no hay con que comparar
    s = PUT(20000, 2, 60, 8); assert(setMedal(s) == MEDAL_NONE && exLogro(0).got[LE_FIRST] == 20000);
    s = PUT(20002, 1, 60, 8); assert(setMedal(s) == MEDAL_NONE); // igualar no es mejorar
    s = PUT(20002, 2, 60, 9); assert(setMedal(s) == MEDAL_REPS && medalsDay() == 1);
    s = PUT(20002, 3, 62, 5); assert(setMedal(s) == MEDAL_NONE && medalsDay() == 1); // una por ejercicio y dia
    assert(recordsTotal() == 1 && xpOf(2) == 15);
    s = PUT(20002, 2, 60, 8); assert(setMedal(s) == MEDAL_NONE && setMedal(findSet(20002, "Uno", "BA01", 3)) == MEDAL_WEIGHT); // corregirla rehace
    s = PUT(20002, 3, 60, 7); assert(!medalsDay() && !recordsTotal() && !xpOf(2));
    b.w = 9000; b.reps = 8; assert(bigJump(&b)); b.w = 6500; assert(!bigJump(&b));
    s = PUT(20004, 1, 40, 12); assert(setMedal(s) == MEDAL_NONE); // muy por debajo de su mejor peso
    // en la tarjeta
    News n[8]; assert(logroFirst() && logroNews(n, 8) >= 2);
    assert(logroFull(20000)); logroSync(); assert(logroFirst()); assert(logroSeen() && !logroNews(n, 8) && !logroFirst() && levelSeen() == levelNow().level);
    char *t = dataText("logros.txt"); assert(strstr(t, "completo;2024-10-04;2\n")); free(t);
    { FILE *f = fopen("/tmp/tlogros/logros.txt", "a"); fputs("algo de una version de despues;1\n", f); fclose(f); }
    open_("/tmp/tlogros"); dataTouched(0); logroSync(); assert(!logroNews(n, 8));
    s = PUT(20006, 1, 80, 8); PUT(20006, 2, 80, 8); assert(logroSeen());
    t = dataText("logros.txt"); assert(strstr(t, "algo de una version de despues;1\n")); assert(strstr(t, "completo;2024-10-04;2\n")); free(t);
    int x = levelNow().xp, k = recordsTotal(); // borrar lo ultimo y volver a ponerlo: lo mismo, y no se enseña otra vez
    assert(deleteSet(findSet(20006, "Uno", "BA01", 2))); logroSync(); assert(deleteSet(findSet(20006, "Uno", "BA01", 1))); logroSync(); assert(levelNow().xp < x && recordsTotal() == k - 1);
    PUT(20006, 1, 80, 8); PUT(20006, 2, 80, 8); assert(levelNow().xp == x && recordsTotal() == k && !logroNews(n, 8));
    // el peso: llega despues y vale tambien para los dias de antes
    PUT(20008, 1, 80, 6); int bench = 0; while (general[bench].f != LG_BENCH) bench++;
    assert(generalDay(bench) < 0); Diary d = diaryGet(20008); d.weight = 8000; assert(diaryLater(&d) && diaryFlush()); logroSync();
    assert(!weightMissing() && generalHave(bench) == 100 && generalDay(bench) == 20006 && generalDay(bench + 1) == 20006 && generalDay(bench + 2) < 0);
    d.weight = 16000; assert(diaryLater(&d) && diaryFlush()); logroSync(); assert(generalHave(bench) == 50 && generalDay(bench) < 0);
    // lo ya enseñado: no vuelve, se escribe despues, y si se corta antes de escribirlo sale otra vez
    { News w[8]; assert(logroSeen() && !logroOwes()); int had = exLogro(0).days;
      SetRec c = {.day = 20009, .set = 1, .reps = 5, .hands = HANDS_NONE}; strcpy(c.routine, "Uno"); strcpy(c.ex, "Dominada"); strcpy(c.code, "CA01");
      assert(putSet(&c)); c.set = 2; assert(putSet(&c)); logroSync(); (void)had;
      int q = logroNews(w, 8); assert(q >= 1 && q <= 8 && !logroFirst());
      logroTold(w, 1); assert(logroOwes() && logroNews(w, 8) == q - 1);
      open_("/tmp/tlogros"); dataTouched(0); logroSync(); assert(!logroOwes() && logroNews(w, 8) == q);
      logroTold(w, q); assert(!logroNews(w, 8) && logroOwes() && logroKeep() && !logroOwes());
      open_("/tmp/tlogros"); dataTouched(0); logroSync(); assert(!logroNews(w, 8));
      c.set = 1; c.day = 20010; c.w = 2000; assert(!bigJump(&c)); // el lastre se compara con el cuerpo
      c.w = 0; c.day = 20009; c.set = 2; assert(deleteSet(findSet(20009, "Uno", "CA01", 2))); assert(deleteSet(findSet(20009, "Uno", "CA01", 1))); logroSync(); dataTouched(0); logroSync();
      assert(exLogroAt("CA01") < 0 || !exLogro(exLogroAt("CA01")).days); } // y el que se queda sin series no cuenta
    { const SetRec *m = exMedal("BA01"); assert(!m || setMedal(m)); SetRec *z = PUT(20011, 1, 120, 3); assert(setMedal(z) == MEDAL_WEIGHT && exMedal("BA01") == z && medalBefore(z) == 8000);
      assert(bigJump(z) == 8000); assert(deleteSet(z)); logroSync(); assert(logroSeen()); }
    // otra persona empieza de cero, y al volver todo sigue
    char e[200]; x = levelNow().xp; assert(addProfile("Ñu") && openProfile(1, e, sizeof e)); logroSync(); assert(levelNow().xp == 0 && !logroFirst() && !exLogros());
    b.day = 20010; b.set = 1; assert(putSet(&b)); logroSync(); assert(xpOf(0) == 3 && logroFirst() && logroSeen());
    assert(openProfile(0, e, sizeof e)); logroSync(); assert(levelNow().xp == x);
    // niveles y rangos
    assert(levelAt(0).level == 1 && levelAt(199).level == 1 && levelAt(200).level == 2 && levelAt(450).level == 3);
    for (int q = 0, l = 1; l < 120; q += 150 + 50 * l++) assert(levelAt(q).level == l && (l < 80 || levelAt(q).rank == 9) && (l != 79 || levelAt(q).rank == 8));
    printf("logros: todo correcto\n");
    return 0;
}
