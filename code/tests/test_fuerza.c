// La cuenta de fuerza, en PC. gcc -fsanitize=address,undefined tests/test_fuerza.c source/{fuerza,rutinas,ejercicios,core,copias,textos}.c -lm
#include "../source/fuerza.h"
#include <assert.h>
#include <math.h>
#include <stdarg.h>
#include <stdio.h>
#include <stdlib.h>
#include <string.h>
static char err[300]; static ForceMonth m[MAX_MONTHS]; static int D;
static void fresh(const char *plan) { system("rm -rf /tmp/btfu; mkdir -p /tmp/btfu"); strcpy(baseDir, "/tmp/btfu"); strcpy(dataDir, baseDir); FILE *f = fopen("/tmp/btfu/rutina.txt", "w"); fprintf(f, "# mancuernas=total\n[A]\n%s", plan); fclose(f); assert(loadProfiles("a", err, sizeof err) && !err[0]); }
static int at(int month, int d) { return dayFromCivil(2026 + (month - 1) / 12, (month - 1) % 12 + 1, d); }
static void put(int month, const char *e, int w, int reps, int secs) { SetRec s = {.day = at(month, 5 + D % 20), .set = 1 + D / 20 % 15, .w = w, .reps = reps, .secs = secs}; D++; strcpy(s.routine, "A"); strcpy(s.ex, e); assert(putSet(&s)); }
static void is(int month, int n, ...) {
    va_list a; va_start(a, n); int k = forceMonths(at(month, 28), m, MAX_MONTHS); assert(k == n);
    for (int i = 0; i < n; i++) { double v = va_arg(a, double); if (v < 0) assert(!m[i].any); else if (!m[i].any || fabs(m[i].value - v) > 0.06) { printf("mes %d: %.2f y no %.2f\n", i + 1, m[i].value, v); assert(0); } } va_end(a);
}
#define P "a | maquina | 3 | 10 | - |  |\nb | maquina | 3 | 10 | - |  |\nc | maquina | 3 | 10 | - |  |\nd | maquina | 3 | 10 | - |  |\nPlancha | corporal | 3 | 30 | - | |  | tiempo\nDominadas | corporal | 3 | 5 | - |  |\nDominadas con goma | asistido | 3 | 5 | - |  |\nGemelo de pie | corporal | 3 | 35 | - |  |\nPress banca con mancuernas | mancuernas | 3 | 10 | - |  |\nPrensa de piernas | maquina | 3 | 10 | - |  |\nCrunch en máquina | maquina | 3 | 10 | - |  |\n"
int main(void) {
    fresh(P); assert(!forceMonths(at(3, 1), m, MAX_MONTHS));
    for (int i = 0; i < 4; i++) { put(1 + i, "a", lround(100000 * pow(1.05, i)), 10, 0); put(1 + i, "b", lround(50000 * pow(1.05, i)), 10, 0); } is(4, 4, 100., 105., 110.25, 115.76);
    fresh(P); put(1, "a", 10000, 5, 0); put(1, "b", 10000, 5, 0); put(2, "a", 12000, 5, 0); put(2, "b", 12000, 5, 0); put(3, "a", 12000, 5, 0); put(3, "b", 12000, 5, 0); put(3, "c", 4000, 5, 0); put(3, "d", 1000, 5, 0); is(3, 3, 100., 120., 120.); assert(m[2].few && forceMost(m, 3) == 2);
    fresh(P); put(1, "a", 10000, 5, 0); put(1, "b", 10000, 5, 0); put(2, "a", 15000, 5, 0); put(2, "b", 10000, 5, 0); put(3, "b", 10000, 5, 0); is(3, 3, 100., 125., 125.); assert(m[1].nTop == 2 && !strcmp(m[1].top[0].key, "a") && fabs(m[1].top[0].pct - 50) < 0.01);
    fresh(P); put(1, "a", 10000, 5, 0); put(3, "a", 11000, 5, 0); is(4, 4, 100., -1., 110., -1.); assert(m[1].value == 100 && m[3].day == at(4, 1));
    fresh(P); put(1, "a", 10000, 5, 0); put(2, "a", 12000, 5, 0); put(3, "c", 3000, 5, 0); put(4, "c", 3300, 5, 0); is(4, 4, 100., 120., 120., 132.);
    // la mejor del mes; mas de 12 cuentan como 12; el que siempre es largo se compara consigo mismo
    fresh(P); put(1, "a", 10000, 12, 0); put(1, "a", 8000, 10, 0); put(2, "a", 10000, 30, 0); is(2, 2, 100., 100.);
    fresh(P); put(1, "Gemelo de pie", 0, 30, 0); put(2, "Gemelo de pie", 0, 45, 0); is(2, 2, 100., 125.);
    // sin peso; con el del diario; la goma solo si se sabe; aguantar, nunca
    fresh(P); put(1, "Dominadas", 0, 5, 0); put(2, "Dominadas", 0, 10, 0); put(1, "Dominadas con goma", 3000, 5, 0); put(2, "Dominadas con goma", 1000, 5, 0); put(1, "Plancha", 0, 0, 30); put(2, "Plancha", 0, 0, 42); is(2, 2, 100., 4000 / 35.); assert(m[1].heldSecs == 12 && !strcmp(m[1].held, "Plancha") && m[1].nTop == 1);
    { Diary y = diaryGet(at(1, 20)); y.weight = 8000; assert(diaryPut(&y)); } is(2, 2, 100., (100 * 40 / 35. + 100 * 7000 / 5000.) / 2);
    // en un EMOM se hacen menos cada vez: puede subir la linea, nunca bajarla
#define BLK(month, e) do { BlockRec b; memset(&b, 0, sizeof b); b.day = m_; strcpy(b.routine, "A"); strcpy(b.ex, e); b.fmt = FM_EMOM; b.every = 1; b.plan = b.reps = 1; assert(putBlock(&b)); } while (0)
    { int m_; fresh(P); put(1, "Dominadas", 0, 10, 0); put(1, "a", 10000, 5, 0); put(2, "a", 12000, 5, 0); is(2, 2, 100., 120.); m_ = at(2, 5 + D % 20); put(2, "Dominadas", 0, 4, 0); BLK(2, "Dominadas"); is(2, 2, 100., 120.); assert(m[1].did[FG_BACK]);
      m_ = at(3, 5 + D % 20); put(3, "Dominadas", 0, 5, 0); BLK(3, "Dominadas"); is(3, 3, 100., 120., 120.); // el mes entero, solo bloques
      put(4, "a", 12000, 5, 0); m_ = at(4, 5 + D % 20); put(4, "Dominadas", 0, 12, 0); BLK(4, "Dominadas"); is(4, 4, 100., 120., 120., 123.); // 5 % mas en uno de los dos
      m_ = at(5, 5 + D % 20); put(5, "Dominadas", 0, 3, 0); BLK(5, "Dominadas"); is(5, 5, 100., 120., 120., 123., 123.); }
    // solo tiempo: no hay linea
    fresh(P); put(1, "Plancha", 0, 0, 30); assert(!forceMonths(at(2, 1), m, MAX_MONTHS));
    // por musculos, con uno que falta y otro que no se hace este mes
    fresh(P); put(1, "Press banca con mancuernas", 4000, 10, 0); put(1, "Prensa de piernas", 10000, 10, 0); put(2, "Prensa de piernas", 12000, 10, 0); put(2, "Crunch en máquina", 5000, 10, 0); put(3, "Crunch en máquina", 5500, 10, 0); put(3, "Press banca con mancuernas", 4400, 10, 0); is(3, 3, 100., 120., (110 + 132) / 2.);
    assert(m[1].has[FG_CHEST] && !m[1].did[FG_CHEST] && m[1].part[FG_CHEST] == 100 && fabs(m[1].part[FG_LEGS] - 120) < .01 && !m[2].has[FG_ARMS] && fabs(m[2].part[FG_ABS] - 110) < .01 && fabs(m[2].part[FG_CHEST] - 110) < .01);
    for (int i = 0; i < nMuscles; i++) (void)muscleName[i];
    // once años: los ultimos 120 meses, y el 100 sigue siendo el primero
    fresh(P); for (int i = 0; i < 132; i++) put(1 + i, "a", 10000 + 100 * i, 5, 0); assert(forceMonths(at(132, 28), m, MAX_MONTHS) == 120 && fabs(m[119].value - 231) < .1 && fabs(m[0].value - 112) < .1);
    { // lo de un bloque sube la linea, pero las series solo se comparan con series: ni baja ni cuenta dos veces al mes siguiente
#define B2(month, e, reps) do { put(month, e, 0, reps, 0); int m_ = at(month, 5 + (D - 1) % 20); BLK(month, e); } while (0)
        fresh(P); put(1, "Dominadas", 0, 8, 0); B2(2, "Dominadas", 12); put(3, "Dominadas", 0, 8, 0); put(4, "Dominadas", 0, 12, 0); put(5, "Dominadas", 0, 6, 0); is(5, 5, 100., 110.53, 110.53, 110.53, 94.74);
        fresh(P); B2(1, "Dominadas", 12); put(2, "Dominadas", 0, 8, 0); is(2, 2, 100., 100.);
    }
    puts("fuerza: todo correcto");
}
