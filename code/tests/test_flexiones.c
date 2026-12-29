// Flexiones al compas, en PC: varias maneras de jugar, con y sin musica, y con una pausa en medio.
// gcc -Itests/falso tests/test_flexiones.c source/textos.c -lm -Wl,--unresolved-symbols=ignore-all -no-pie
#include <stdio.h>
#include <stdlib.h>
#include <assert.h>
#include "../source/j_flexiones.c"
Input in;
int tick;
static u32 r = 7;
u32 gameRand(void) { r ^= r << 13; r ^= r >> 17; r ^= r << 5; return r; }
int gameRnd(int k) { return gameRand() / 7 % k; }
int medalOf(int p, int b, int s, int g) { return p >= g ? 3 : p >= s ? 2 : p >= b ? 1 : 0; }
void cue(Sfx s, float p) {}
float clamp01(float t) { return t < 0 ? 0 : t > 1 ? 1 : t; }
static int song = -1, lag; static bool sound; // la cancion falsa: ms, y lo que tarda en empezar
int musicPos(void) { return !sound || song < lag ? -1 : song - lag; }
enum { NORMAL, MASH, STILL, FAKES };
static void play(const char *name, int err, int how, int frames, bool snd, bool stop) {
    long sum = 0, len = 0; int lo = 100, hi = 0, md[4] = {0};
    for (int k = 0; k < 200; k++) {
        GameIn g = {.frames = frames};
        sound = snd; song = 0; lag = 40 + k % 90;
        assert(enter(&g) && n > 0 && n < MAX);
        for (int i = 1; i < n; i++) assert(ar[i].beat > ar[i - 1].beat && ar[i].beat < bars * 4);
        for (int i = 0, down = 0; i < n; i++) if (ar[i].kind != FAKE) { assert((ar[i].kind == DOWN) == !down); down = !down; } // siempre baja, sube, baja...
        static float aim[MAX];
        for (int i = 0; i < n; i++) aim[i] = err ? err * ((rand() % 2001 - 1000) + (rand() % 2001 - 1000)) / 1000.0f : 0;
        in = (Input){0};
        int f = 0; float before = 0;
        while (update()) {
            assert(f < frames + 400);
            assert(ms - before < 60 || !f || f < 200); before = ms;
            if (stop && f == 900) { tick += 200; song = 0; } // pausa: la cancion vuelve a empezar
            f++; tick++; song += 17 - (f % 3 != 0 ? 0 : 1); // unos 16,67
            in.down = 0;
            if (how == MASH) in.down = f % 8 == 0 ? KEY_A : f % 8 == 4 ? KEY_L : 0;
            else if (how != STILL) for (int i = 0; i < n; i++) if (!ar[i].got && ms + 8 >= ar[i].beat * BEAT + aim[i] && (ar[i].kind != FAKE || how == FAKES)) { in.down = ar[i].kind == UP ? KEY_A : KEY_L; break; }
        }
        GameOut o = result();
        assert(o.points >= 0 && o.points <= 100);
        sum += o.points; len += f; md[o.medal]++; if (o.points < lo) lo = o.points; if (o.points > hi) hi = o.points;
    }
    printf("%-26s media %3ld  de %d a %d  %4.1f s  medallas %d/%d/%d/%d\n", name, sum / 200, lo, hi, len / 200 / 60.0f, md[0], md[1], md[2], md[3]);
}
int main(void) {
    play("perfecto, con musica", 0, NORMAL, 3600, true, false); play("perfecto, sin sonido", 0, NORMAL, 3600, false, false); play("perfecto, con pausa", 0, NORMAL, 3600, true, true); play("perfecto, pausa y mudo", 0, NORMAL, 3600, false, true);
    play("bueno (50 ms)", 50, NORMAL, 3600, true, false); play("normal (90 ms)", 90, NORMAL, 3600, true, false); play("novato (150 ms)", 150, NORMAL, 3600, true, false); play("pica en los amagos", 60, FAKES, 3600, true, false);
    play("machacar botones", 0, MASH, 3600, true, false); play("quieto", 0, STILL, 3600, true, false); play("normal, 20 s", 90, NORMAL, 1200, true, false); play("bueno, 20 s", 50, NORMAL, 1200, true, false); play("normal, 30 s", 90, NORMAL, 1800, true, false);
}
