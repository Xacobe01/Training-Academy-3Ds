// Los pesos propios: + y -, guardar, quitar, volver a abrir y lo que no se puede escribir. «test_pesos put|ver carpeta», para los apagones.
#include "../source/core.h"
#include <assert.h>
#include <stdio.h>
#include <stdlib.h>
#include <string.h>
#include <sys/stat.h>
#define D "/tmp/tpesos"
static const char PLAN[] = "# mancuernas=total\n[Uno]\nPress banca | barra | 3 | 8 | 2 | | 40x8 | BA01\nCurl | mancuernas | 2 | 10 | 2 | | 20x10 | MA10\n";
static void open_(const char *d) { char e[200] = ""; strcpy(baseDir, d); strcpy(dataDir, d); mkdir(d, 0777); factoryPlan = PLAN; setOldNames(NULL); assert(loadProfiles("Ana", e, sizeof e)); cfg.step = 250; }
static Exercise ex(Equip q, const char *name, const char *code) { Exercise e = {.eq = q, .sets = 3, .rirMax = 4}; strcpy(e.name, name); strcpy(e.code, code); return e; }
static void way(const Exercise *e, int from, const int *w, int n) { // sube por esos y baja por los mismos
    int x = from; for (int i = 0; i < n; i++) { x = nextWeight(e, x, 1); if (x != w[i]) { printf("%s: sube a %d y no a %d\n", e->name, x, w[i]); abort(); } }
    for (int i = n - 2; i >= 0; i--) { x = nextWeight(e, x, -1); if (x != w[i]) { printf("%s: baja a %d y no a %d\n", e->name, x, w[i]); abort(); } }
}
#define WAY(e, from, ...) way(&e, from, (int[]){__VA_ARGS__}, sizeof((int[]){__VA_ARGS__}) / sizeof(int))
static char *file(void) { char *t = NULL; FILE *f = fopen(D "/pesos.txt", "r"); if (!f) return strdup(""); t = calloc(1, 9000); fread(t, 1, 8999, f); fclose(f); return t; }
int main(int argc, char **argv) {
    Exercise curl = ex(EQ_DUMBBELL, "Curl", "MA10"), press = ex(EQ_DUMBBELL, "Press", "BA04"), una = ex(EQ_SINGLE, "Copa", ""), ket = ex(EQ_KETTLE, "Swing", ""), dis = ex(EQ_PLATE, "Giro", ""), lastre = ex(EQ_BODY, "Dominada", "CA01"), goma = ex(EQ_ASSIST, "Dominada con goma", "CA04"), prime = ex(EQ_PRIME, "Prime", ""), suelta = ex(EQ_MACHINE, "Maquina sin ficha", ""), con = ex(EQ_MACHINE, "Con lista", ""), pasos = ex(EQ_MACHINE, "De cinco en cinco", "");
    if (argc == 3) { open_(argv[2]); if (!strcmp(argv[1], "put")) { if (ownPut(&lastre, 1100) != OWN_OK || !ownDrop(&curl, 2300)) return 1; } else { int l[MAX_OWN]; printf("%d %d %d\n", ownList(&curl, l), ownList(&lastre, l), nSets); } return 0; }
    system("rm -rf " D); open_(D);
    struct stat st; assert(stat(D "/pesos.txt", &st)); // sin guardar nada no hay archivo
    Machine m = newMachine("Con lista"); assert(parseWeights("4 9 14", &m)); m.extra = 200; assert(putMachine(&m)); m = newMachine("De cinco en cinco"); m.n = 0; m.step = 500; m.extra = 0; assert(putMachine(&m));
    // mancuernas: en todos sus ejercicios, y las de una mano, con lo de una
    WAY(curl, 2000, 2400, 2800); assert(!usualWeight(&curl, 2300) && usualWeight(&curl, 2400)); assert(ownPut(&curl, 2300) == OWN_OK);
    WAY(curl, 2000, 2300, 2400, 2800); WAY(press, 2000, 2300, 2400); WAY(una, 1000, 1150, 1200); assert(ownHas(&una, 1150) && !ownHas(&ket, 1150));
    assert(ownPut(&curl, 11000) == OWN_OK && nextWeight(&curl, 10000, 1) == 11000 && nextWeight(&curl, 11000, 1) == 11000 && nextWeight(&curl, 11000, -1) == 10000); // por encima de la ultima
    assert(ownPut(&una, 50) == OWN_OK && nextWeight(&una, 100, -1) == 50 && nextWeight(&una, 50, -1) == 0);
    assert(ownPut(&curl, 2301) == OWN_OK && !ownHas(&curl, 2301)); // no se puede partir en dos: no se guarda
    assert(ownPut(&ket, 1800) == OWN_OK && ownPut(&dis, 750) == OWN_OK); WAY(ket, 1600, 1800, 2000, 2400); WAY(dis, 500, 750, 1000);
    // de uno propio se vuelve a los de siempre
    assert(ownPut(&lastre, 1100) == OWN_OK); WAY(lastre, 1000, 1100, 1250, 1500); WAY(lastre, 0, 250, 500, 750, 1000, 1100, 1250);
    assert(nextWeight(&goma, 1000, 1) == 1250); assert(ownPut(&goma, 1300) == OWN_OK); WAY(goma, 1250, 1300, 1500);
    assert(ownPut(&prime, 4130) == OWN_OK); WAY(prime, 4000, 4130, 4250); assert(ownPut(&suelta, 4700) == OWN_OK); WAY(suelta, 4500, 4700, 4750);
    assert(nextWeight(&goma, 1620, 1) == 1870); // uno raro sin guardar sigue como siempre
    // maquinas con ficha: lista, pesa extra y saltos
    assert(usualWeight(&con, 900) && usualWeight(&con, 1100) && !usualWeight(&con, 1000)); assert(ownPut(&con, 1000) == OWN_OK); WAY(con, 600, 900, 1000, 1100, 1400, 1600); assert(nextWeight(&con, 1600, 1) == 1600);
    assert(ownPut(&pasos, 1200) == OWN_OK); WAY(pasos, 500, 1000, 1200, 1500, 2000);
    assert(ownFor(&con) == OWN_MACHINE && ownFor(&lastre) == OWN_ONE && ownFor(&una) == OWN_BELLS);
    // la barra: los saltos salen de ella
    const Exercise *b = &routines[0].ex[0]; assert(barChoose((Exercise *)b, BAR_CURL, 1000, true)); b = &routines[0].ex[0]; assert(ownPut(b, 4100) == OWN_OK); WAY((*b), 4000, 4100, 4250); assert(ownPut(b, 900) == OWN_OK && nextWeight(b, 900, 1) == 1000 && nextWeight(b, 900, -1) == 900 && nextWeight(b, 1000, -1) == 900); assert(ownDrop(b, 900));
    // se escribe ordenado, se abre igual, y lo que no se entiende se queda
    char *t = file(); assert(strstr(t, "mancuernas | 0,5 11,5 55\n") && strstr(t, "ejercicio | CA01 | 11\n")); free(t);
    FILE *f = fopen(D "/pesos.txt", "a"); fputs("# nota mia\nesto no es nada\nejercicio | CA01 | 21 x\nmancuernas | 13\r\n", f); fclose(f); open_(D);
    assert(ownHas(&curl, 2300) && ownHas(&curl, 2600) && ownHas(&lastre, 1100) && !ownHas(&lastre, 2100)); int l[MAX_OWN]; assert(ownList(&curl, l) == 4 && l[0] == 100 && l[3] == 11000);
    assert(ownDrop(&curl, 2300) && !ownHas(&una, 1150)); WAY(curl, 2000, 2400); t = file(); assert(strstr(t, "# nota mia\nesto no es nada\nejercicio | CA01 | 21 x\n") && strstr(t, "mancuernas | 0,5 13 55\n")); free(t); open_(D); assert(!ownHas(&curl, 2300) && ownHas(&curl, 2600));
    // caben 24, y otro perfil ve los mismos
    for (int i = 0; ownList(&goma, l) < MAX_OWN; i++) assert(ownPut(&goma, 5001 + i) == OWN_OK); assert(ownPut(&goma, 9001) == OWN_FULL && !ownHas(&goma, 9001));
    char e[200]; assert(addProfile("Bea") && openProfile(1, e, sizeof e) && ownHas(&lastre, 1100) && openProfile(0, e, sizeof e));
    // si no se puede escribir, no se ha guardado
    mkdir(D "/pesos.txt.tmp", 0777); mkdir(D "/pesos.txt.tmp/x", 0777); assert(ownPut(&lastre, 1300) == OWN_FAIL && !ownHas(&lastre, 1300) && !ownDrop(&lastre, 1100) && ownHas(&lastre, 1100)); system("rm -rf " D "/pesos.txt.tmp");
    f = fopen(D "/pesos.txt", "w"); fclose(f); open_(D); assert(!ownHas(&curl, 2600) && nextWeight(&curl, 2000, 1) == 2400);
    printf("pesos: todo correcto\n"); return 0;
}
