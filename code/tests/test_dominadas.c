// A la barra, en PC: varias maneras de jugar, y que los puntos y medallas salgan razonables.
// gcc -Itests/falso tests/test_dominadas.c source/textos.c -lm -Wl,--unresolved-symbols=ignore-all -no-pie
#include <stdio.h>
#include <stdlib.h>
#include <assert.h>
#include "../source/j_dominadas.c"
Input in;
int tick;
static u32 r = 7;
u32 gameRand(void) { r ^= r << 13; r ^= r >> 17; r ^= r << 5; return r; }
int gameRnd(int n) { return gameRand() / 7 % n; }
int medalOf(int p, int b, int s, int g) { return p >= g ? 3 : p >= s ? 2 : p >= b ? 1 : 0; }
void cue(Sfx s, float p) {}
float clamp01(float t) { return t < 0 ? 0 : t > 1 ? 1 : t; }
float drop(float t) { return t * t; }
static void play(const char *name, float err, float rest, int frames) { // err: cuanto se equivoca al soltar, en cuadros; rest: con que agarre descansa
    long sum = 0; int lo = 100, hi = 0, off = 0, rp = 0;
    for (int k = 0; k < 200; k++) {
        GameIn g = {.frames = frames, .level = 1};
        assert(enter(&g));
        in = (Input){0};
        float aim = 0; bool wait = false, was = false;
        while (update()) {
            assert(grip >= 0 && grip <= 1 && h >= 0 && h <= 1);
            if (st == LOOSE && !was) off++;
            was = st == LOOSE;
            if (grip < rest) wait = true;
            if (grip > 0.95f) wait = false;
            bool hold = in.held;
            if (st == HANG) { hold = !wait && armed; aim = err * (rand() % 2001 - 1000) / 1000.0f * speed; }
            else if (st == RISE) hold = err > 900 ? true : h + aim < zone;
            else hold = false;
            if (err < 0) hold = false;
            in.held = hold ? KEY_A : 0;
        }
        GameOut o = result();
        assert(o.points >= 0 && o.points <= 100);
        sum += o.points; rp += reps; if (o.points < lo) lo = o.points; if (o.points > hi) hi = o.points;
    }
    printf("%-22s media %3ld  de %d a %d  dominadas %d  caidas %.1f\n", name, sum / 200, lo, hi, rp / 200, off / 200.0f);
}
int main(void) {
    play("perfecto", 0, 0.12f, 3600); play("bueno (3 cuadros)", 3, 0.15f, 3600); play("normal (7)", 7, 0.2f, 3600);
    play("novato (12)", 12, 0.3f, 3600); play("sin descansar", 5, 0, 3600); play("siempre pulsado", 999, 0, 3600); play("quieto", -1, 0, 3600); play("normal, 30 s", 7, 0.2f, 1800);
}
