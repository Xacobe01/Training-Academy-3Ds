// Torre de discos y Pausa a ciegas, en PC, con jugadores malos, normales y buenos. Se compila con -DJUEGO=1 o 2.
#include <stdio.h>
#include <stdlib.h>
#include <assert.h>
#if JUEGO == 1
#include "../source/j_torre.c"
#else
#include "../source/j_pausa.c"
#endif
Input in;
#if JUEGO == 1
const int DISC[NDISC] = {2500, 2000, 1500, 1000, 500, 250, 125}; // la de core.c
#endif
int tick, gameScore[6], gameDone[6];
const char *gameName[6]; Who gameWho[6];
static u32 r = 7;
u32 gameRand(void) { r ^= r << 13; r ^= r >> 17; r ^= r << 5; return r; }
int gameRnd(int k) { return gameRand() / 7 % k; }
int medalOf(int p, int b, int s, int g) { return p >= g ? 3 : p >= s ? 2 : p >= b ? 1 : 0; }
void cue(Sfx s, float q) {}
float clamp01(float t) { return t < 0 ? 0 : t > 1 ? 1 : t; }
static float gauss(void) { float u = (rand() + 1.0f) / (RAND_MAX + 2.0f), v = rand() / (float)RAND_MAX; return sqrtf(-2 * logf(u)) * cosf(6.2832f * v); }
#define N 1000
static int cmp(const void *a, const void *b) { return *(int *)a - *(int *)b; }
typedef struct { float err, slow; } Bot; // Torre: cuadros de error al soltar y pasadas que deja ir. Pausa: parte del tiempo que se equivoca y manera propia de contar
static long game(const GameIn *g, const Bot *b) {
    assert(enter(g)); in = (Input){0};
    long f = 0; float aim = 0, bias[6]; int wait = 0; bool fresh_ = true, was = false; int stop[2] = {0}, seen = -1; (void)aim; (void)wait; (void)fresh_; (void)was; (void)stop; (void)seen;
    for (int i = 0; i < 6; i++) bias[i] = g->players > i ? b[i].slow * gauss() : 0;
    while (update()) {
        f++; tick++; in.down = in.held = 0; assert(f < 60 * 60 * 15);
#if JUEGO == 1
        assert(n >= 0 && n <= MAXD && shake >= 0 && who_ < g->players);
        static float before;
        float q = hangX() - topX();
        if (st == HANG && age == 1) { fresh_ = true; wait = -1; }
        if (st == HANG && age > NEWT + 15) { // calcula el cruce por lo que ha visto y pulsa con su error
            float v = q - before;
            if (wait < 0 && q * v < 0 && fabsf(q / v) < 12) wait = (int)fmaxf(0, fabsf(q / v) + b[who_].err * gauss() + 0.5f);
            if (wait == 0) { in.down = in.held = KEY_A; wait = -1; } else if (wait > 0) wait--;
        }
        before = q;
#else
        if (st == ASK && age == 1) for (int s = 0; s < np; s++) { stop[s] = goal[rnd_] * 60 * (1 + bias[s] + b[s].err * gauss()); if (stop[s] < 20) stop[s] = 20; }
        for (int s = 0; s < np; s++) if ((st == ASK && age > ASKT + 50) || (st == HOLD && !done_[s] && heldT[s] < stop[s])) in.held |= s || np < 2 ? KEY_A : KEY_UP;
        assert(quiet() == (st == HOLD));
#endif
    }
    return f;
}
static void solo(const char *name, float err, float slow, int frames) {
    static int p[N]; int md[4] = {0}; long len = 0, disc = 0; Bot b = {err, slow};
    for (int k = 0; k < N; k++) {
        GameIn g = {.frames = frames, .players = 1}; len += game(&g, &b);
        GameOut o = result(); p[k] = o.points; md[o.medal]++; assert(o.points >= 0 && o.points <= 100);
#if JUEGO == 1
        disc += n;
#endif
    }
    qsort(p, N, sizeof *p, cmp);
    printf("  %-8s puntos %3d (de %2d a %3d)  nada %2d%% bronce %2d%% plata %2d%% oro %2d%%  %4.0f s", name, p[N / 2], p[N / 10], p[N * 9 / 10], md[0] * 100 / N, md[1] * 100 / N, md[2] * 100 / N, md[3] * 100 / N, len / 60.0f / N);
    if (disc) printf("  %4.1f discos", disc / (float)N);
    puts("");
}
static void group(const char *name, int np_, const Bot *b) {
    int won[6] = {0}, tie = 0; static int len[N];
    for (int k = 0; k < N; k++) {
        GameIn g = {.frames = 7200, .players = np_}; len[k] = game(&g, b);
        int best = 0, same = 0;
        for (int i = 1; i < np_; i++) if (gameScore[i] > gameScore[best]) best = i;
        for (int i = 0; i < np_; i++) same += gameScore[i] == gameScore[best];
        if (same > 1) tie++; else won[best]++;
#if JUEGO == 1
        assert(same == 1 && lives[best] > 0 && alive() == 1); int seen = 0; for (int i = 0; i < np_; i++) seen |= 1 << gameScore[i]; assert(seen == (1 << np_ | ((1 << (np_ - 1)) - 1))); // todos en puestos distintos
#endif
    }
    qsort(len, N, sizeof *len, cmp);
    printf("  %-26s gana cada uno %%:", name); for (int i = 0; i < np_; i++) printf(" %d", won[i] * 100 / N);
    printf("  empates %d%%  dura %d s, las mas largas %d y %d\n", tie * 100 / N, len[N / 2] / 60, len[N * 9 / 10] / 60, len[N - 1] / 60);
}
int main(void) {
#if JUEGO == 1
    puts("torre de discos"); Bot M = {6, 0}, O = {3.2f, 0}, B = {1.6f, 0};
    solo("malo", M.err, 0, 7200); solo("normal", O.err, 0, 7200); solo("bueno", B.err, 0, 7200); solo("robot", 0, 0, 7200);
    puts("  con 45 s, en el descanso"); solo("normal", O.err, 0, 2700);
    group("dos normales", 2, (Bot[]){O, O}); group("bueno y malo", 2, (Bot[]){B, M}); group("cuatro normales", 4, (Bot[]){O, O, O, O}); group("seis normales", 6, (Bot[]){O, O, O, O, O, O}); group("seis buenos", 6, (Bot[]){B, B, B, B, B, B});
#else
    puts("pausa a ciegas"); Bot M = {0.17f, 0.18f}, O = {0.09f, 0.09f}, B = {0.05f, 0.03f};
    solo("malo", M.err, M.slow, 3600); solo("normal", O.err, O.slow, 3600); solo("bueno", B.err, B.slow, 3600); solo("robot", 0, 0, 3600);
    group("dos normales", 2, (Bot[]){O, O}); group("bueno y malo", 2, (Bot[]){B, M}); group("dos robots", 2, (Bot[]){{0, 0}, {0, 0}});
#endif
    return 0;
}
