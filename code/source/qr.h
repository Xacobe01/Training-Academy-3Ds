#pragma once
#include <stdbool.h>
#include <stdint.h>
// Codigo QR de 25x25 (version 2, correccion L) para una direccion de hasta 32 letras. Sin memoria dinamica ni librerias.
enum { QR_N = 25, QR_MAX = 32 };
bool qrMake(const char *s, uint8_t m[QR_N][QR_N]); // 1: cuadro oscuro; false si no cabe
