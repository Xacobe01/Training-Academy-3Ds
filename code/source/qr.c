// Ver qr.h. Un solo tamaño y una sola mascara: basta para "http://255.255.255.255:8080", que son 27 letras.
#include <string.h>
#include "qr.h"
enum { DATA = 34, ECC = 10 };
static uint8_t mul(uint8_t a, uint8_t b) { // en GF(256), polinomio 0x11D
    int r = 0;
    for (int i = 7; i >= 0; i--) { r = r << 1 ^ (r >> 7) * 0x11D; r ^= (b >> i & 1) * a; }
    return r;
}
static void block(uint8_t m[QR_N][QR_N], int y, int x, int size) { // cuadrados concentricos: esquinas (7) y alineacion (5)
    for (int i = -1; i <= size; i++) for (int j = -1; j <= size; j++) {
        if (y + i < 0 || x + j < 0 || y + i >= QR_N || x + j >= QR_N) continue;
        int a = i < size - 1 - i ? i : size - 1 - i, b = j < size - 1 - j ? j : size - 1 - j, d = a < b ? a : b;
        if (size == 5 && d < 0) continue;
        m[y + i][x + j] = 2 | (d == 0 || d >= 2); // el 2 marca lo que no lleva datos
    }
}
bool qrMake(const char *s, uint8_t m[QR_N][QR_N]) {
    int n = strlen(s);
    if (n > QR_MAX) return false;
    uint8_t c[DATA + ECC] = {0}, gen[ECC] = {0}, root = 1;
    c[0] = 0x40 | n >> 4; c[1] = n << 4; // modo de bytes y largo
    for (int i = 0; i < n; i++) { c[i + 1] |= (uint8_t)s[i] >> 4; c[i + 2] = (uint8_t)s[i] << 4; }
    for (int i = n + 2; i < DATA; i++) c[i] = (i - n) & 1 ? 0x11 : 0xEC;
    gen[ECC - 1] = 1; // correccion de errores: resto de dividir entre el polinomio generador
    for (int i = 0; i < ECC; i++) {
        for (int j = 0; j < ECC; j++) gen[j] = mul(gen[j], root) ^ (j + 1 < ECC ? gen[j + 1] : 0);
        root = mul(root, 2);
    }
    for (int i = 0; i < DATA; i++) {
        uint8_t f = c[i] ^ c[DATA], *e = c + DATA;
        memmove(e, e + 1, ECC - 1); e[ECC - 1] = 0;
        for (int j = 0; j < ECC; j++) e[j] ^= mul(gen[j], f);
    }
    memset(m, 0, QR_N * QR_N);
    for (int i = 0; i < QR_N; i++) m[6][i] = m[i][6] = 2 | !(i & 1); // las lineas de puntos
    block(m, 0, 0, 7); block(m, 0, QR_N - 7, 7); block(m, QR_N - 7, 0, 7); block(m, 16, 16, 5);
    int f = 1 << 3 | 0, r = f; // formato: correccion L y mascara 0
    for (int i = 0; i < 10; i++) r = r << 1 ^ (r >> 9) * 0x537;
    f = (f << 10 | r) ^ 0x5412;
    for (int i = 0; i < 15; i++) {
        int b = 2 | (f >> i & 1);
        m[i < 6 ? i : i < 8 ? i + 1 : QR_N - 15 + i][8] = b;
        m[8][i < 8 ? QR_N - 1 - i : i < 9 ? 7 : 14 - i] = b;
    }
    m[QR_N - 8][8] = 3;
    int k = 0;
    for (int x = QR_N - 1; x > 0; x -= 2) { // los datos, en zigzag de dos en dos columnas
        if (x == 6) x = 5;
        for (int i = 0; i < QR_N; i++) for (int j = 0; j < 2; j++) {
            int y = (x + 1) & 2 ? i : QR_N - 1 - i;
            uint8_t *p = &m[y][x - j];
            if (*p & 2) continue;
            *p = (k < 8 * (DATA + ECC) ? c[k >> 3] >> (7 - (k & 7)) & 1 : 0) ^ !((y + x - j) & 1);
            k++;
        }
    }
    for (int i = 0; i < QR_N; i++) for (int j = 0; j < QR_N; j++) m[i][j] &= 1;
    return true;
}
