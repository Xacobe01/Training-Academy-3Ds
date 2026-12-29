// Convierte audio PCM de 16 bits mono en el ADPCM que decodifica el chip de sonido de la 3DS.
// Uso: adpcm entrada.raw salida.adp frecuencia muestras_entrada muestras_bucle (las dos, multiplos de 14)
#include <math.h>
#include <stdint.h>
#include <stdio.h>
#include <stdlib.h>
#include <string.h>

static int clampi(int v, int lo, int hi) { return v < lo ? lo : v > hi ? hi : v; }
static int16_t coef[8][2]; // el par 0 se queda a cero: el primer bloque no depende de lo que sonaba antes

static double encodeFrame(const int16_t *x, int p, int h1, int h2, uint8_t out[8], int *o1, int *o2) {
    double best = 1e300;
    int c1 = coef[p][0], c2 = coef[p][1];
    for (int sh = 0; sh <= 12; sh++) {
        int a = h1, b = h2;
        double err = 0;
        uint8_t q[14];
        for (int i = 0; i < 14 && err < best; i++) {
            int pred = c1 * a + c2 * b;
            int n = clampi((int)lround((x[i] * 2048.0 - pred) / (2048.0 * (1 << sh))), -8, 7);
            int y = clampi((((n * (1 << sh)) * 2048) + 1024 + pred) >> 11, -32768, 32767);
            err += (double)(x[i] - y) * (x[i] - y);
            q[i] = n & 15;
            b = a; a = y;
        }
        if (err >= best) continue;
        best = err;
        out[0] = p << 4 | sh;
        for (int i = 0; i < 7; i++) out[1 + i] = q[2 * i] << 4 | q[2 * i + 1];
        *o1 = a; *o2 = b;
    }
    return best;
}

// Siete predictores que se reparten los bloques de la cancion (k-medias sobre el error de prediccion).
static void train(const int16_t *x, int frames) {
    static const double seed[7][2] = {{.9, 0}, {1.8, -.85}, {1.95, -.97}, {1.5, -.6}, {1.2, -.3}, {.5, .2}, {1.7, -.9}};
    double c[7][2];
    memcpy(c, seed, sizeof c);
    for (int it = 0; it < 12; it++) {
        double s[7][5] = {{0}};
        for (int f = 1; f < frames; f++) {
            double r11 = 0, r12 = 0, r22 = 0, r01 = 0, r02 = 0, r00 = 1;
            for (int i = 0; i < 14; i++) {
                double y = x[f * 14 + i], a = x[f * 14 + i - 1], b = x[f * 14 + i - 2];
                r00 += y * y; r11 += a * a; r12 += a * b; r22 += b * b; r01 += y * a; r02 += y * b;
            }
            int k = 0;
            double be = 1e300;
            for (int j = 0; j < 7; j++) {
                double e = r00 - 2 * (c[j][0] * r01 + c[j][1] * r02) + c[j][0] * c[j][0] * r11 + 2 * c[j][0] * c[j][1] * r12 + c[j][1] * c[j][1] * r22;
                if (e < be) { be = e; k = j; }
            }
            double w = 1 / r00;
            s[k][0] += w * r11; s[k][1] += w * r12; s[k][2] += w * r22; s[k][3] += w * r01; s[k][4] += w * r02;
        }
        for (int j = 0; j < 7; j++) {
            double d = s[j][0] * s[j][2] - s[j][1] * s[j][1];
            if (d < 1e-9) continue;
            c[j][0] = (s[j][3] * s[j][2] - s[j][4] * s[j][1]) / d;
            c[j][1] = (s[j][4] * s[j][0] - s[j][3] * s[j][1]) / d;
        }
    }
    for (int j = 0; j < 7; j++) for (int i = 0; i < 2; i++) coef[j + 1][i] = clampi((int)lround(c[j][i] * 2048), -32768, 32767);
}

int main(int argc, char **argv) {
    if (argc != 6) return 2;
    uint32_t rate = atoi(argv[3]), intro = atoi(argv[4]), loop = atoi(argv[5]), total = intro + loop;
    if (intro % 14 || loop % 14 || !loop) return 2;
    int16_t *x = malloc(total * 2);
    FILE *in = fopen(argv[1], "rb"), *out = fopen(argv[2], "wb");
    if (!x || !in || !out || fread(x, 2, total, in) != total) return 1;
    train(x, total / 14);
    fwrite("BTM1", 4, 1, out);
    fwrite((uint32_t[]){rate, intro, loop}, 4, 3, out);
    fwrite(coef, sizeof coef, 1, out);
    int h1 = 0, h2 = 0;
    double noise = 0, power = 0;
    for (uint32_t f = 0; f < total / 14; f++) {
        uint8_t best[8], t[8];
        double e = 1e300;
        int b1 = 0, b2 = 0, a, b;
        int only = f == 0 || f == intro / 14; // principio de cada trozo
        for (int p = 0; p < (only ? 1 : 8); p++) {
            double q = encodeFrame(x + f * 14, p, h1, h2, t, &a, &b);
            if (q < e) { e = q; memcpy(best, t, 8); b1 = a; b2 = b; }
        }
        h1 = b1; h2 = b2;
        noise += e;
        for (int i = 0; i < 14; i++) power += (double)x[f * 14 + i] * x[f * 14 + i];
        fwrite(best, 8, 1, out);
    }
    printf("%s: %.1f s, %u KB, señal/ruido %.1f dB\n", argv[2], total / (double)rate, total / 14 * 8 / 1024, 10 * log10(power / (noise + 1)));
    return fclose(out) ? 1 : 0;
}
