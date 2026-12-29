// Plancha, Comba, En la zona y Circuito loco, en PC. Se compila una vez por juego, con -DJUEGO=1..4.
#include <stdio.h>
#include <stdlib.h>
#include <assert.h>
#if JUEGO == 1
#include "../source/j_plancha.c"
#elif JUEGO == 2
#include "../source/j_comba.c"
#elif JUEGO == 4
#include "../source/j_loco.c"
#else
#include "../source/j_zona.c"
#endif
Input in;
int tick;
static u32 r = 7;
u32 gameRand(void) { r ^= r << 13; r ^= r >> 17; r ^= r << 5; return r; }
int gameRnd(int k) { return gameRand() / 7 % k; }
int medalOf(int p, int b, int s, int g) { return p >= g ? 3 : p >= s ? 2 : p >= b ? 1 : 0; }
void cue(Sfx s, float q) {}
float clamp01(float t) { return t < 0 ? 0 : t > 1 ? 1 : t; }
float drop(float t) { return t * t; }
static float rnd(void) { return (rand() % 2001 - 1000) / 1000.0f; }
static void play(const char *name, float err, int how, int frames) {
    long sum = 0, len = 0; int lo = 100, hi = 0, md[4] = {0};
    for (int k = 0; k < 300; k++) {
        GameIn g = {.frames = frames};
        assert(enter(&g));
        in = (Input){0};
        int f = 0; float mem[64] = {0}, aim = 0; (void)mem; (void)aim;
        while (update()) {
            f++; tick++; in.down = 0;
#if JUEGO == 1
            assert(p >= -1.31f && p <= 1.01f && stam >= 0 && stam <= 1);
            mem[f % 64] = p + v * (6 + err * 0.7f) + 0.06f * rnd(); // reacciona a lo que vio hace err cuadros, calculando a ojo por donde ira
            float see = mem[(f - (int)err) & 63];
            in.held = how == 1 ? 0 : how == 2 ? (f / 10 % 2 ? KEY_UP : KEY_DOWN) : see > 0.1f ? KEY_DOWN : see < -0.1f ? KEY_UP : 0;
#elif JUEGO == 2
            assert(lives >= 0 && lives <= 3 && turn <= period + GAP);
            if (turn <= 1) aim = err * (rnd() + rnd());
            if (how == 1) in.held = 0; else if (how == 2) in.held = f % 8 < 4 ? KEY_A : 0;
            else if (how >= 10) in.held = f % how < 4 ? KEY_A : 0; // un toque cada tantos cuadros, sin mirar
            else { float at = period - 12 + aim; in.held = turn >= at && turn < at + (dbl && how != 3 ? 34 : 5) ? KEY_A : 0; }
#elif JUEGO == 4
            assert(at < NTEST && lives >= 0 && lane >= 0 && lane < 3 && want >= 0 && want < 3);
            in.held = 0;
            if (how == 1 || st != S_PLAY) continue;
            if (how == 2) { in.down = f % 10 ? 0 : f % 20 ? KEY_L : KEY_R; in.held = in.down; continue; }
            { static int doneItem = -1, bad; if (item != doneItem) { doneItem = item; aim = err * (1 + 0.6f * rnd()); bad = rand() % 1000 < err * 2.2f; }
            Test q = now_(); float vv = fast(done);
            if (q == T_BALANCE) { float see = ang + spin * (8 + err * 0.6f) + err * 0.012f * rnd(); in.held = see > 0.12f ? KEY_L : see < -0.12f ? KEY_R : 0; }
            else if (q == T_CATCH) { if (itemT > aim && itemT % 8 == 0 && lane != want) in.down = want > lane ? KEY_R : KEY_L; }
            else if (q == T_BOX || q == T_DODGE) { int nd = (int)(FLY / vv); if (itemT == nd - 13 + (int)(aim - err)) in.down = want ^ bad ? KEY_R : KEY_L; }
            else if (itemT >= aim && itemT > 5) in.down = want ^ bad ? KEY_R : KEY_L; }
#else
            assert(eff >= 0 && eff <= 4 && rate >= 0 && rate < 61);
            if (how == 1) continue;
            float want = goalAge < 25 && mem[0] ? mem[0] : middle() + 1; // tarda en darse cuenta
            mem[0] = want;
            if (how == 2) { if (f % 6 == 0) in.down = f / 6 % 2 ? KEY_L : KEY_R; }
            else if (sinceStep + 1 >= 60 / want + aim) { in.down = last == 0 ? KEY_R : KEY_L; aim = err * rnd(); mem[0] += 0; }
#endif
        }
        GameOut o = result();
        assert(o.points >= 0 && o.points <= 100);
        sum += o.points; len += f; md[o.medal]++; if (o.points < lo) lo = o.points; if (o.points > hi) hi = o.points;
    }
    printf("  %-22s media %3ld  de %d a %d  %4.1f s  medallas %d/%d/%d/%d\n", name, sum / 300, lo, hi, len / 300 / 60.0f, md[0], md[1], md[2], md[3]);
#if JUEGO == 2
    if (how == 1 || how == 2 || how >= 10) assert(md[0] >= 270 && !md[2] && !md[3]); // sin mirar no hay medalla
    if (!err && !how) assert(md[3] == 300);
#endif
}
#if JUEGO == 2
static void earlyLate(void) { // a cuantos cuadros de la pasada se pulsa, y si se salva; luego, el toque un pelin antes de caer
    GameIn g = {.frames = 3600};
    for (int d = -8; d <= 26; d++) {
        assert(enter(&g)); in = (Input){0};
        for (int f = 1; !jumps && lives == 3; f++) { in.held = f >= period - d && f < period - d + 3 ? KEY_A : 0; assert(update()); }
        assert((lives == 3) == (d >= -LATE && d < AIR)); if (d <= 0 && lives == 3) assert(score == 1); // tarde vale, pero no es dorado
    }
    for (int k = 1; k < AIR - 4; k++) { // cae y pulsa otra vez k cuadros antes del suelo
        assert(enter(&g)); in = (Input){0};
        int f = 0; while (!air) { in.held = ++f >= period - 4 ? KEY_A : 0; update(); }
        while (AIR - airT > k) { in.held = 0; update(); }
        in.held = KEY_A; update(); in.held = 0; while (air && airT > 2) update();
        assert(!!air == (k <= SOON)); for (int i = 0; i < 3; i++) update(); assert(lives == 3);
    }
    puts("comba: pronto y tarde, bien");
}
#endif
int main(void) {
#if JUEGO == 1
    puts("plancha"); play("rapido (10 cuadros)", 10, 0, 3600); play("normal (18)", 18, 0, 3600); play("lento (28)", 28, 0, 3600); play("quieto", 0, 1, 3600); play("machacar", 0, 2, 3600); play("normal, 20 s", 18, 0, 1200);
#elif JUEGO == 2
    earlyLate(); puts("comba"); play("un toque cada 18", 0, 18, 3600); play("un toque cada 25", 0, 25, 3600); play("perfecto", 0, 0, 3600); play("bueno (3 cuadros)", 3, 0, 3600); play("normal (6)", 6, 0, 3600); play("novato (9)", 9, 0, 3600); play("sin mantener dobles", 3, 3, 3600); play("quieto", 0, 1, 3600); play("machacar", 0, 2, 3600); play("bueno, 20 s", 3, 0, 1200); play("normal, 20 s", 6, 0, 1200);
#elif JUEGO == 4
    puts("circuito loco"); play("rapido (12 cuadros)", 12, 0, 5400); play("normal (20)", 20, 0, 5400); play("novato (30)", 30, 0, 5400); play("quieto", 0, 1, 5400); play("machacar", 0, 2, 5400); play("normal, 30 s", 20, 0, 1800);
#else
    puts("zona"); play("perfecto", 0, 0, 3600); play("bueno (4 cuadros)", 4, 0, 3600); play("normal (8)", 8, 0, 3600); play("novato (14)", 14, 0, 3600); play("quieto", 0, 1, 3600); play("machacar", 0, 2, 3600); play("normal, 20 s", 8, 0, 1200);
#endif
    return 0;
}
