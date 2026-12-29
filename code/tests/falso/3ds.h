// Lo justo de la consola para probar los juegos en el PC.
#pragma once
#include <stdbool.h>
#include <stdint.h>
typedef uint8_t u8; typedef uint16_t u16; typedef uint32_t u32; typedef uint64_t u64;
// Como en la consola: KEY_UP y las demas son dos botones, la cruceta (KEY_D...) y el circulo
enum { KEY_DRIGHT = 16, KEY_DLEFT = 32, KEY_DUP = 64, KEY_DDOWN = 128, KEY_CPAD_RIGHT = 1 << 28, KEY_CPAD_LEFT = 1 << 29, KEY_CPAD_UP = 1 << 30, KEY_CPAD_DOWN = (int)(1u << 31) };
enum { KEY_A = 1, KEY_B = 2, KEY_SELECT = 4, KEY_START = 8, KEY_RIGHT = KEY_DRIGHT | KEY_CPAD_RIGHT, KEY_LEFT = KEY_DLEFT | KEY_CPAD_LEFT, KEY_UP = KEY_DUP | KEY_CPAD_UP, KEY_DOWN = KEY_DDOWN | KEY_CPAD_DOWN, KEY_R = 256, KEY_L = 512, KEY_X = 1024, KEY_Y = 2048, KEY_TOUCH = 1 << 20 };
u64 osGetTime(void);
