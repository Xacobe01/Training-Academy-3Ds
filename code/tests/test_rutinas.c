// Crear y cambiar rutinas, en PC. gcc -fsanitize=address,undefined tests/test_rutinas.c source/{rutinas,ejercicios,core,copias,textos}.c -lm
#include "../source/rutinas.h"
#include <assert.h>
#include <stdio.h>
#include <stdlib.h>
#include <string.h>
static char err[300];
static const char PLAN[] = "# mancuernas=total\n[UNO]\nDominadas | corporal | 1 | 6 | - |  |\nBanca antigua | mancuernas | 2 | 10 | - |  | 20x10 20x10\n\n[PIERNAS]\nPrensa de piernas | maquina | 2 | 10 | - |  | 100x10 100x10\n\n[TRES]\nDominadas negativas | corporal | 2 | 4 | - |  |\nDominadas con goma | asistido | 2 | 4 | - |  |\nRemo invertido | corporal | 2 | 4 | - |  |\n\n[CUATRO]\nJalón al pecho | maquina | 2 | 10 | - |  |\n\n"
"[Inventada]\nDominadas | corporal | 3 | 5-7 | - |  | 0x7 0x6 0x5\nDominadas negativas | corporal | 3 | 4 | - |  | 0x4 0x4 0x4\nDominadas con goma | asistido | 4 | 8-12 | - |  | 22,5x12 22,5x10 22,5x9 22,5x8\nRemo invertido | corporal | 5 | 6-11 | - | dos fáciles\\ntres difíciles | 0x11 0x9 0x8 0x7 0x6\n";
static void fresh(void) { static char OLD[40]; strcpy(OLD, "Banca antigua;MA01\n"); setOldNames(OLD); factoryPlan = PLAN; system("rm -rf /tmp/btru; mkdir -p /tmp/btru"); strcpy(baseDir, "/tmp/btru"); strcpy(dataDir, baseDir); assert(loadProfiles("a", err, sizeof err) && !err[0]); }
static void again(void) { assert(loadProfiles("a", err, sizeof err) && !err[0]); }
static int find(const char *s, int g) { static short l[400]; static bool h[400]; int n = catFind(l, h, g, -1, s); return n ? l[0] : -1; }
static const Card *card(const char *c) { for (int i = 0; i < nCat; i++) if (!strcmp(catalog[i].code, c)) return &catalog[i]; return NULL; }
#define DO(w, i, v) ruItem(x, (Act){w, i, v})
int main(void) {
    static short l[400]; static bool h[400];
    fresh();
    for (int k = 0; k < NLANG; k++) { lang = k; assert(catFind(l, h, -1, -1, "") == nCat); for (int i = 0; i < nCat; i++) { const Card *c = &catalog[i]; assert(strlen(c->name[k]) < NAME_LEN && *c->about[k] && *c->step[2][k] && c->muscle >= 0 && c->muscle < nMuscles); } }
    lang = ES;
    // todos los de fabrica tienen ficha, del mismo tipo
    for (int r = 0; r < nRoutines; r++) for (int i = 0; i < routines[r].n; i++) { const Exercise *e = &routines[r].ex[i]; const Card *c = cardOf(e); if (!c || c->eq != e->eq) { printf("%s: ficha %s\n", e->name, c ? c->code : "ninguna"); assert(c); } }
    factoryPlan = NULL; system("rm -rf /tmp/btru"); again(); assert(nRoutines == 3); for (int r = 0; r < nRoutines; r++) for (int i = 0; i < routines[r].n; i++) { const Exercise *e = &routines[r].ex[i]; const Card *c = cardOf(e); assert(c && c->eq == e->eq && c->timed == e->timed); } // y los de ejemplo
    fresh();
    // buscar: sin tildes, por palabras
    assert(!strcmp(catalog[find("remo invert", -1)].code, "CA08") && find("zzz", -1) < 0 && catFind(l, h, -1, -1, "JALÓN") == catFind(l, h, -1, -1, "jalon") && catFind(l, h, -1, -1, "polea remo") > 0);
    int sum = 0; for (int g = 0; g < NCG; g++) sum += catFind(l, h, g, -1, ""); assert(sum == nCat);
    // una rutina con de todo, entera desde la app
    assert(ruRemove(4) == PUT_OK && nRoutines == 4);
    char all[4][NAME_LEN]; for (int i = 0; i < 4; i++) strcpy(all[i], routines[i].name);
    static Routine before[4]; memcpy(before, routines, sizeof before);
    ruNew("Inventada"); assert(ruSave() == PUT_OK && nRoutines == 4); // vacia no se guarda
    static const struct { const char *code; int sets, w, r[10]; } M[] = {{"CA01", 3, 0, {7, 6, 5}}, {"CA06", 3, 0, {4, 4, 4}}, {"CA04", 4, 2250, {12, 10, 9, 8}}, {"CA08", 5, 0, {11, 9, 8, 7, 6}}};
    for (int m = 0; m < 4; m++) {
        Exercise e = ruFromCard(card(M[m].code)), *x = &e; ruItemEnter(x);
        assert(!e.code[0] && !ruHas(x)); // ya los hace: sigue su historial
        while (x->sets < M[m].sets) DO(IT_SERIES, 0, 1);
        DO(IT_UNA_A_UNA, 0, 0); assert(x->nPlan == M[m].sets);
        x->planW[0] = M[m].w; DO(IT_IGUALAR, 0, 0);
        for (int s = 0; s < x->sets; s++) while (x->planR[s] != M[m].r[s]) DO(IT_REPS, s, x->planR[s] < M[m].r[s] ? 1 : -1);
        if (m == 3) strcpy(x->note, "dos fáciles\ntres difíciles");
        ruWork.ex[ruWork.n++] = e; ruDirty = true; assert(ruHas(x));
    }
    assert(ruSave() == PUT_OK && ruAt == 4 && nRoutines == 5); again();
    assert(nRoutines == 5 && routines[4].n == 4 && !memcmp(before, routines, sizeof before));
    { Exercise *x = &routines[4].ex[2]; assert(x->eq == EQ_ASSIST && x->planW[3] == 2250 && x->planR[0] == 12 && x->repMin == 8 && x->repMax == 12); x++; assert(x->sets == 5 && x->planR[4] == 6 && strchr(x->note, '\n')); }
    static Routine mine; mine = routines[4]; fresh(); // igual que la de fabrica
    for (int i = 0; i < 4; i++) { Exercise *a = &mine.ex[i], *b = &routines[4].ex[i]; assert(!strcmp(a->name, b->name) && a->eq == b->eq && a->sets == b->sets && !memcmp(a->planW, b->planW, sizeof a->planW) && !memcmp(a->planR, b->planR, sizeof a->planR) && !strcmp(a->note, b->note) && a->repMin == b->repMin && a->repMax == b->repMax); }
    // uno del catalogo que no hace: con su codigo. El segundo dia, lo mismo
    { Exercise e = ruFromCard(card("CA05")), *x = &e; ruOpen(0); ruItemEnter(x); assert(!strcmp(e.code, "CA05")); ruWork.ex[ruWork.n++] = e; ruDirty = true; assert(ruSave() == PUT_OK); again(); assert(ruHas(&routines[0].ex[2]) && !strcmp(routines[0].ex[2].code, "CA05") && cardOf(&routines[0].ex[2]) == card("CA05")); }
    { fresh(); Exercise e = ruFromCard(card("MA01")); assert(!strcmp(e.name, "Banca antigua") && !e.code[0] && cardFor("Banca antigua") == card("MA01")); }
    // tiempo, lados y limites
    const Card *t = NULL; for (int i = 0; i < nCat; i++) if (catalog[i].timed && catalog[i].sides) t = &catalog[i]; assert(t);
    { Exercise e = ruFromCard(t), *x = &e; ruItemEnter(x); assert(x->timed && x->sides && x->repMin == 20); DO(IT_MIN, 0, 1); assert(x->repMin == 25); for (int i = 0; i < 400; i++) DO(IT_MIN, 0, 1); assert(x->repMin == MAX_SECS && x->repMax == MAX_SECS); for (int i = 0; i < 400; i++) DO(IT_MAX, 0, -1); assert(x->repMin == 5 && x->repMax == 5);
      for (int i = 0; i < 30; i++) DO(IT_SERIES, 0, 1); assert(x->sets == MAX_SETS); DO(IT_UNA_A_UNA, 0, 0); DO(IT_KG, 3, 1); DO(IT_KG, 14, -1); assert(x->planW[3] > 0 && !x->planW[14]); int w = x->planW[3]; DO(IT_UNA_A_UNA, 0, 0); assert(!x->nPlan); DO(IT_UNA_A_UNA, 0, 0); assert(x->planW[3] == w); DO(IT_KG, 15, 1); for (int i = 0; i < 30; i++) DO(IT_SERIES, 0, -1); assert(x->sets == 1 && x->nPlan == 1); }
    // copiar, mover, nombre
    int at = -1; ruOpen(1); assert(ruCopy(1, &at) == PUT_OK && at == 2 && nRoutines == 6 && !strcmp(routines[2].name, "PIERNAS (copia)") && ruCopy(1, &at) == PUT_OK && !strcmp(routines[2].name, "PIERNAS (copia) 2"));
    assert(ruMove(2, -1) == PUT_OK && !strcmp(routines[1].name, "PIERNAS (copia) 2") && ruMove(0, -1) == PUT_FAIL); again(); assert(nRoutines == 7 && !strcmp(routines[1].name, "PIERNAS (copia) 2"));
    ruOpen(1); assert(!ruName("PIERNAS") && !ruName("  ") && ruName("PIERNAS (copia) 2") && !ruDirty && ruName("Una cuyo nombre es larguísimo, con eñes ñññññññññññ") && strlen(ruWork.name) < NAME_LEN && ruSave() == PUT_OK); again(); assert(!strncmp(routines[1].name, "Una cuyo", 8));
    ruCopy(1, &at); assert(strstr(routines[at].name, "(copia)")); while (nRoutines < MAX_ROUTINES) assert(ruCopy(0, &at) == PUT_OK); assert(ruCopy(0, &at) == PUT_FAIL); again(); assert(nRoutines == MAX_ROUTINES);
    ruNew("Otra"); ruWork.ex[ruWork.n++] = ruFromCard(card("CA05")); ruDirty = true; assert(ruSave() == PUT_FAIL && nRoutines == MAX_ROUTINES);
    while (nRoutines > 1) assert(ruRemove(0) == PUT_OK); assert(ruRemove(0) == PUT_FAIL); again(); assert(nRoutines == 1);
    EditView v = {.r = &ruWork}; ruOpen(0); ruStats(&v); assert(v.sets > 0 && v.mins > 0 && v.nm > 0);
    // en ingles se enseña el del catalogo, pero se guarda en español
    fresh(); lang = EN; assert(strcmp(exName(&routines[0].ex[0]), "Dominadas") && !strcmp(keyName("Dominadas"), exName(&routines[0].ex[0])) && !strcmp(keyName("Algo mio"), "Algo mio")); { Exercise e = ruFromCard(card("CA05")); assert(!strcmp(e.name, card("CA05")->name[ES]) && !strcmp(exName(&e), card("CA05")->name[EN])); }
    puts("rutinas: todo correcto");
}
