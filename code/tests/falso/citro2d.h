#pragma once
#define C2D_Color32(r, g, b, a) ((u32)((r) | (g) << 8 | (b) << 16 | (u32)(a) << 24))
typedef void *C2D_Font, *C2D_TextBuf, *C2D_SpriteSheet;
