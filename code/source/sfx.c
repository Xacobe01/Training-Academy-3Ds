#include "sfx.h"
#include "musica.h"
#include <math.h>
#include <string.h>

// ---------- Sintesis ----------
// Cada efecto son unas pocas notas de instrumentos sencillos. Las notas son de do mayor pentatonica (do, re, mi,
// sol, la): asi casan con las cuatro canciones. Nada de tonos puros: el altavoz de la consola puede zumbar con ellos.
enum { BELL, WOOD, PLATE, VOICE, HORN, BUZZ, DRUM, WHISTLE, NOISE, WAVES };
typedef struct { short at, ms; float f0, f1; unsigned char wave; float vol, fade; } Note; // fade: cuanto se apaga por segundo
enum { NOTES = 8, PARTS = 6, SINES = 1024 };
static const struct { float ratio, amp, fade; } PART[WAVES][PARTS] = { // fade se suma al de la nota
    [BELL]  = {{1, 1, 0}, {2, .26f, 6}, {3, .20f, 14}, {4, .10f, 24}, {6.2f, .10f, 60}, {9.1f, .06f, 90}},
    [WOOD]  = {{1, 1, 0}, {2.57f, .55f, 30}, {4.2f, .30f, 60}, {5.9f, .15f, 80}},
    [PLATE] = {{1, .7f, 0}, {1.51f, .6f, 5}, {2.32f, .55f, 9}, {3.17f, .5f, 14}, {4.63f, .35f, 24}, {6.4f, .2f, 40}},
    [VOICE] = {{1, .6f, 0}, {2, .8f, 0}, {3, 1, 0}, {4, .6f, 0}, {5, .25f, 0}, {8, .16f, 0}},
    [HORN]  = {{1, .75f, 0}, {2, 1, 1}, {3, .8f, 2}, {4, .55f, 3}, {5, .35f, 5}, {6, .2f, 8}},
    [BUZZ]  = {{1, .8f, 0}, {2, .5f, 0}, {3, .7f, 0}, {4.03f, .5f, 0}, {5, .45f, 0}, {7.05f, .3f, 0}},
    [DRUM]  = {{1, 1, 0}, {1.6f, .5f, 15}, {2.9f, .35f, 40}},
    [WHISTLE] = {{1, 1, 0}, {1.13f, .7f, 0}, {2, .22f, 0}, {2.26f, .16f, 0}, {3, .08f, 0}}, // dos tubos que casi coinciden
};
static const Note NOTE[SFX_N][NOTES] = {
    [SFX_MOVE]     = {{0, 28, 1319, 1319, WOOD, .20f, 70}},
    [SFX_OK]       = {{0, 46, 784, 784, BELL, .34f, 8}, {40, 95, 1047, 1047, BELL, .38f, 16}, {0, 8, 5200, 5200, NOISE, .10f, 200}},
    [SFX_BACK]     = {{0, 46, 1047, 1047, BELL, .32f, 8}, {40, 90, 659, 659, BELL, .38f, 18}, {0, 8, 4200, 4200, NOISE, .10f, 200}},
    [SFX_PAGE]     = {{0, 75, 1700, 3800, NOISE, .20f, 26}, {48, 30, 1175, 1175, WOOD, .24f, 60}},
    [SFX_PICK]     = {{0, 70, 1047, 1047, BELL, .29f, 22}, {0, 16, 2093, 2093, WOOD, .12f, 90}},
    [SFX_WEIGHT]   = {{0, 55, 784, 784, PLATE, .28f, 32}, {0, 24, 523, 523, WOOD, .20f, 60}},
    [SFX_EDGE]     = {{0, 34, 196, 185, WOOD, .34f, 40}, {42, 40, 175, 165, WOOD, .28f, 45}},
    [SFX_DISC]     = {{0, 190, 740, 740, PLATE, .35f, 13}, {0, 60, 175, 95, DRUM, .40f, 22}, {0, 14, 3600, 3600, NOISE, .22f, 150}, {52, 90, 760, 760, PLATE, .16f, 24}},
    [SFX_UNDISC]   = {{0, 100, 988, 988, PLATE, .28f, 26}, {0, 60, 2400, 5200, NOISE, .13f, 30}, {26, 40, 659, 880, WOOD, .16f, 40}},
    [SFX_SAVE]     = {{0, 80, 210, 80, DRUM, .58f, 22}, {0, 40, 2400, 1400, NOISE, .32f, 60}, {75, 60, 784, 784, BELL, .22f, 8}, {125, 60, 1047, 1047, BELL, .24f, 8}, {175, 110, 1319, 1319, BELL, .27f, 13}},
    [SFX_EXERCISE] = {{0, 80, 784, 784, HORN, .24f, 7}, {75, 80, 1047, 1047, HORN, .24f, 7}, {150, 80, 1319, 1319, HORN, .24f, 7}, {225, 270, 1568, 1568, HORN, .26f, 9}, {225, 270, 1047, 1047, HORN, .16f, 9}, {225, 270, 3136, 3136, BELL, .13f, 11}},
    [SFX_RECORD]   = {{0, 80, 210, 80, DRUM, .56f, 22}, {70, 60, 784, 784, HORN, .25f, 6}, {145, 60, 784, 784, HORN, .25f, 6}, {220, 70, 784, 784, HORN, .25f, 6}, {300, 450, 1047, 1047, HORN, .24f, 5}, {300, 450, 1319, 1319, HORN, .18f, 5}, {300, 450, 1568, 1568, HORN, .16f, 5}, {370, 380, 3136, 3136, BELL, .15f, 8}},
    [SFX_ERASE]    = {{0, 62, 1500, 2300, NOISE, .30f, 12}, {78, 72, 2200, 1300, NOISE, .30f, 14}},
    [SFX_ERROR]    = {{0, 90, 196, 196, BUZZ, .30f, 4}, {110, 140, 165, 156, BUZZ, .32f, 8}},
    [SFX_TURN]     = {{0, 90, 1319, 1319, BELL, .25f, 9}, {85, 195, 1047, 1047, BELL, .27f, 11}},
    [SFX_TALK]     = {{0, 36, 262, 240, VOICE, .10f, 14}},
    [SFX_LAND]     = {{0, 90, 523, 523, WOOD, .32f, 22}, {0, 60, 220, 110, DRUM, .34f, 26}},
    [SFX_COUNT]    = {{0, 150, 784, 784, BELL, .40f, 15}, {0, 30, 1568, 1568, WOOD, .22f, 70}},
    [SFX_GO]       = {{0, 420, 1047, 1047, HORN, .22f, 5}, {0, 420, 1319, 1319, HORN, .17f, 5}, {0, 420, 1568, 1568, HORN, .17f, 5}, {0, 420, 2093, 2093, BELL, .20f, 7}, {0, 30, 1568, 1568, WOOD, .20f, 70}},
    [SFX_PIN]      = {{0, 28, 2200, 3600, NOISE, .16f, 30}, {20, 62, 1175, 1175, PLATE, .30f, 38}, {22, 50, 392, 340, WOOD, .36f, 42}, {20, 10, 3800, 3800, NOISE, .20f, 150}},
    [SFX_LIFT]     = {{0, 120, 1300, 2400, NOISE, .12f, 10}, {0, 60, 523, 550, PLATE, .24f, 20}, {55, 60, 587, 620, PLATE, .24f, 20}, {110, 75, 659, 690, PLATE, .28f, 18}},
    [SFX_STACK]    = {{0, 80, 150, 80, DRUM, .50f, 20}, {0, 200, 392, 392, PLATE, .38f, 15}, {8, 120, 587, 587, PLATE, .20f, 22}, {0, 16, 2400, 2400, NOISE, .26f, 120}, {90, 110, 440, 440, PLATE, .15f, 26}},
    [SFX_CABLE]    = {{0, 200, 1000, 1700, NOISE, .15f, 3}, {0, 22, 1175, 1175, WOOD, .20f, 60}, {46, 22, 1319, 1319, WOOD, .20f, 60}, {90, 22, 1397, 1397, WOOD, .20f, 60}, {132, 22, 1480, 1480, WOOD, .20f, 60}, {172, 22, 1568, 1568, WOOD, .20f, 60}, {205, 55, 1047, 1047, PLATE, .26f, 30}},
    [SFX_WHISTLE]  = {{0, 130, 2300, 2350, WHISTLE, .5f, .5f}, {0, 130, 3600, 3600, NOISE, .04f, 2}, {200, 430, 2300, 2360, WHISTLE, .5f, .5f}, {200, 430, 3600, 3600, NOISE, .04f, 2}},
};
int sfxRender(Sfx s, short *out, int max) {
    static float mix[SFX_RATE], sine[SINES];
    int n = 0;
    if (!sine[1]) for (int i = 0; i < SINES; i++) sine[i] = sinf(i * 6.2831853f / SINES);
    memset(mix, 0, sizeof mix);
    for (int k = 0; k < NOTES; k++) {
        const Note *o = &NOTE[s][k];
        if (!o->ms) continue;
        int from = o->at * SFX_RATE / 1000, len = o->ms * SFX_RATE / 1000;
        if (from + len > SFX_RATE) len = SFX_RATE - from;
        float sum = 0, slope = (o->f1 - o->f0) / len;
        for (int p = 0; p < PARTS; p++) sum += PART[o->wave][p].amp;
        for (int p = 0; p < (o->wave == NOISE ? 1 : PARTS); p++) {
            float ratio = o->wave == NOISE ? 1 : PART[o->wave][p].ratio, amp = o->wave == NOISE ? 1 : PART[o->wave][p].amp / sum * 1.6f;
            if (!amp || o->f0 * ratio > SFX_RATE * .45f) continue;
            float e = o->vol * amp, fall = expf(-(o->fade + PART[o->wave][p].fade) / SFX_RATE), ph = 0, f = o->f0 * ratio, lo = 0, mid = 0;
            unsigned r = 12345;
            bool pea = o->wave == WHISTLE;
            int in = (pea ? 8 : 1) * SFX_RATE / 1000, out8 = (pea ? 25 : 8) * SFX_RATE / 1000; // al entrar y al salir, sin chasquidos
            for (int i = 0; i < len; i++) {
                float v;
                if (o->wave == NOISE) { // ruido que pasa por un filtro centrado en f
                    r = r * 1664525u + 1013904223u;
                    float g = 6.2831853f * f / SFX_RATE;
                    if (g > 1.2f) g = 1.2f;
                    lo += g * mid;
                    mid += g * ((int)(r >> 16 & 0xFFFF) / 32768.0f - 1 - lo - .8f * mid);
                    v = mid;
                } else {
                    v = sine[(int)(ph * SINES) & (SINES - 1)];
                    float turn = f;
                    if (pea) { // la bolita da vueltas dentro: el sonido tiembla, cada vuelta un poco distinta
                        float t = (float)i / SFX_RATE, w = sine[(int)((36 * t + 0.2f * sine[(int)(5 * t * SINES) & (SINES - 1)]) * SINES) & (SINES - 1)];
                        v *= 0.7f + 0.3f * w;
                        turn *= 1 + 0.03f * w;
                    }
                    ph += turn / SFX_RATE;
                    if (ph >= 1) ph -= 1;
                }
                f += slope * ratio;
                int end = len - i;
                mix[from + i] += v * e * (i < in ? (float)i / in : 1) * (end < out8 ? (float)end / out8 : 1);
                e *= fall;
            }
        }
        if (from + len > n) n = from + len;
    }
    if (n > max) n = max;
    for (int i = 0; i < n; i++) { float v = mix[i] > 0.98f ? 0.98f : mix[i] < -0.98f ? -0.98f : mix[i]; out[i] = (short)(v * 32767); }
    return n;
}

#ifdef __3DS__
// ---------- Consola ----------
#include <3ds.h>
enum { CH0 = 8, NCH = 8 };
static short *pcm;
static int start[SFX_N], length[SFX_N];
static float peak[SFX_N]; // lo mas fuerte de cada uno, 0 a 1
static ndspWaveBuf buf[NCH];
static bool on;
static float volume = 1;
static int next, room;
bool sfxInit(void) {
    int total = 0;
    for (int s = 1; s < SFX_N; s++) { // primero lo que ocupan, luego se escriben
        int ms = 0;
        for (int k = 0; k < NOTES; k++) if (NOTE[s][k].at + NOTE[s][k].ms > ms) ms = NOTE[s][k].at + NOTE[s][k].ms;
        total += ms * SFX_RATE / 1000 + 16;
    }
    if (R_FAILED(ndspInit())) return false; // sin dspfirm.cdc en la SD no hay sonido
    pcm = linearAlloc(total * sizeof *pcm);
    if (!pcm) { ndspExit(); return false; }
    room = total;
    for (int c = CH0; c < CH0 + NCH; c++) {
        ndspChnReset(c);
        ndspChnSetInterp(c, NDSP_INTERP_LINEAR);
        ndspChnSetFormat(c, NDSP_FORMAT_MONO_PCM16);
    }
    on = true;
    return true;
}
bool sfxStep(void) { // calcula un efecto; false: ya estan todos
    static short tmp[SFX_RATE];
    static int s = 1, at;
    if (!on || s >= SFX_N) return false;
    int n = sfxRender(s, tmp, SFX_RATE);
    if (n > room - at) n = room - at;
    memcpy(pcm + at, tmp, n * sizeof *pcm);
    DSP_FlushDataCache(pcm + at, n * sizeof *pcm);
    for (int i = 0; i < n; i++) peak[s] = fmaxf(peak[s], fabsf(tmp[i] / 32768.0f));
    start[s] = at;
    length[s++] = n;
    at += (n + 15) & ~15; // cada uno empieza en un multiplo de 32 bytes, como pide el chip de sonido
    return true;
}
void sfxExit(void) {
    if (!on) return;
    on = false;
    for (int c = CH0; c < CH0 + NCH; c++) ndspChnWaveBufClear(c);
    ndspExit();
    linearFree(pcm);
}
void sfxVolume(float v) { volume = v < 0 ? 0 : v > 1 ? 1 : v; }
void sfxPlay(Sfx s, float pitch) {
    if (!on || volume <= 0 || s <= SFX_NONE || s >= SFX_N || !length[s]) return;
    int i = next;
    next = (next + 1) % NCH;
    int c = CH0 + i;
    float m[12] = {volume, volume};
    ndspChnWaveBufClear(c);
    ndspChnSetRate(c, SFX_RATE * pitch);
    ndspChnSetMix(c, m);
    memset(&buf[i], 0, sizeof buf[i]);
    buf[i].data_vaddr = pcm + start[s];
    buf[i].nsamples = length[s];
    ndspChnWaveBufAdd(c, &buf[i]);
    (s == SFX_GO || s == SFX_WHISTLE ? musicAlarm : musicRoom)(peak[s], volume, length[s] * 1000 / (SFX_RATE * pitch));
}
#endif
