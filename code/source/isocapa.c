// Ver isocapa.h. Dos capas en una imagen de 256x256: arriba lo que va detras del cuerpo y abajo lo que va delante.
#include <string.h>
#include "isocapa.h"
enum { W = 236, H = 112, MX = 8, MY = 8 }; // el hueco de 220x92 con margen: las cintas y los bordes se salen un poco
static C3D_Tex tex;
static C3D_RenderTarget *layer, *screen;
static char have[8];
static bool haveOther;
bool isoCapaInit(C3D_RenderTarget *back) {
    screen = back;
    if (!C3D_TexInitVRAM(&tex, 256, 256, GPU_RGBA8)) return false;
    C3D_TexSetFilter(&tex, GPU_NEAREST, GPU_NEAREST);
    layer = C3D_RenderTargetCreateFromTex(&tex, GPU_TEXFACE_2D, 0, GPU_RB_DEPTH16);
    return layer;
}
void isoCapaForget(void) { have[0] = 0; }
static void blend(GPU_BLENDFACTOR src, GPU_BLENDFACTOR srcA) { C2D_Flush(); C3D_AlphaBlend(GPU_BLEND_ADD, GPU_BLEND_ADD, src, GPU_ONE_MINUS_SRC_ALPHA, srcA, GPU_ONE_MINUS_SRC_ALPHA); }
static void fill(IsoPaint paint) {
    C3D_Mtx view;
    C2D_ViewSave(&view);
    C2D_TargetClear(layer, 0);
    C2D_SceneBegin(layer);
    C2D_ViewReset();
    blend(GPU_SRC_ALPHA, GPU_ONE); // el color queda ya multiplicado por su transparencia, para que los bordes suaves salgan igual
    paint(false, MX, MY);
    paint(true, MX, 128 + MY);
    blend(GPU_SRC_ALPHA, GPU_SRC_ALPHA);
    C2D_SceneBegin(screen);
    C2D_ViewRestore(&view);
}
bool isoCapa(const char *code, bool other, bool front, float x, float y, IsoPaint paint) {
    if (!layer) return false;
    if (strcmp(have, code) || haveOther != other) { fill(paint); strncpy(have, code, sizeof have - 1); haveOther = other; }
    float v = front ? 128 : 0;
    Tex3DS_SubTexture sub = {W, H, 0, 1 - v / 256, W / 256.0f, 1 - (v + H) / 256};
    blend(GPU_ONE, GPU_ONE);
    C2D_DrawImageAt((C2D_Image){&tex, &sub}, x - MX, y - MY, 0, NULL, 1, 1);
    blend(GPU_SRC_ALPHA, GPU_SRC_ALPHA);
    return true;
}
