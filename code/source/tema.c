#include "ui.h"
#include "cuerpo.h"
#include "isocapa.h"
#undef RGB
#define RGB(r, g, b) ((u32)(r) | (u32)(g) << 8 | (u32)(b) << 16 | 0xFF000000u) // constante, para las tablas
const Theme THEMES[NTEMAS] = {
    [TM_ORIGINAL] = {"original", TX_TM_ORIGINAL, TX_TM_ORIGINAL_L, MT_LISO, false,
        .soft = RGB(142, 94, 56), .card = RGB(255, 250, 230), .cardE = RGB(212, 158, 72), .shadow = RGB(148, 104, 56), .board = RGB(200, 224, 156), .track = RGB(238, 216, 156),
        .sun = RGB(255, 224, 60), .sunE = RGB(226, 124, 16), .pend = RGB(226, 124, 16), .sunHi = RGB(255, 240, 140), .sunTop = RGB(255, 246, 170),
        .floor = RGB(214, 118, 20), .floorD = RGB(150, 78, 10), .ring = RGB(226, 158, 74), .ringD = RGB(222, 180, 84), .foot = RGB(92, 40, 46), .bat = RGB(150, 92, 20),
        .gym = RGB(222, 172, 96), .gymL = RGB(206, 158, 92), .wood = RGB(236, 196, 128), .woodL = RGB(214, 150, 60), .woodD = RGB(168, 104, 44),
        .plate = {RGB(186, 84, 52), RGB(76, 58, 176), RGB(40, 122, 70), RGB(156, 48, 112), RGB(24, 124, 168), RGB(178, 110, 10)},
        .plateE = {RGB(112, 42, 24), RGB(40, 28, 108), RGB(18, 72, 38), RGB(94, 22, 66), RGB(10, 72, 104), RGB(112, 64, 0)},
        .shirt = RGB(250, 132, 30), .pants = RGB(70, 76, 96)},
    [TM_BARRIO] = {"barrio", TX_TM_BARRIO, TX_TM_BARRIO_L, MT_CLARO, true,
        .soft = RGB(104, 84, 80), .card = RGB(246, 246, 240), .cardE = RGB(122, 128, 140), .shadow = RGB(112, 110, 116), .board = RGB(200, 206, 208), .track = RGB(206, 208, 206),
        .sun = RGB(255, 206, 44), .sunE = RGB(70, 62, 62), .pend = RGB(70, 62, 62), .sunHi = RGB(255, 224, 110), .sunTop = RGB(255, 224, 110),
        .floor = RGB(112, 112, 120), .floorD = RGB(74, 74, 84), .ring = RGB(150, 156, 168), .ringD = RGB(116, 52, 42), .foot = RGB(255, 255, 255), .bat = RGB(92, 40, 46),
        .gym = RGB(150, 152, 158), .gymL = RGB(176, 180, 188), .wood = RGB(184, 190, 198), .woodL = RGB(132, 138, 150), .woodD = RGB(92, 98, 110),
        .plate = {RGB(168, 74, 52), RGB(74, 84, 132), RGB(62, 106, 84), RGB(134, 58, 76), RGB(64, 108, 134), RGB(150, 104, 40)},
        .plateE = {RGB(100, 44, 35), RGB(49, 49, 79), RGB(43, 61, 53), RGB(82, 35, 48), RGB(44, 62, 80), RGB(90, 60, 29)},
        .shirt = RGB(212, 212, 206), .pants = RGB(52, 54, 66)},
    [TM_COMERCIAL] = {"comercial", TX_TM_COMERCIAL, TX_TM_COMERCIAL_L, MT_PLASTICO, false,
        .soft = RGB(74, 104, 124), .card = RGB(255, 255, 255), .cardE = RGB(120, 184, 200), .shadow = RGB(146, 172, 188), .board = RGB(206, 238, 236), .track = RGB(214, 228, 234),
        .sun = RGB(208, 240, 70), .sunE = RGB(70, 140, 20), .pend = RGB(226, 124, 16), .sunHi = RGB(232, 250, 150), .sunTop = RGB(232, 250, 150),
        .floor = RGB(70, 78, 96), .floorD = RGB(48, 54, 70), .ring = RGB(232, 240, 246), .ringD = RGB(168, 196, 210), .foot = RGB(92, 40, 46), .bat = RGB(92, 40, 46),
        .gym = RGB(150, 162, 178), .gymL = RGB(190, 206, 216), .wood = RGB(226, 234, 240), .woodL = RGB(150, 176, 190), .woodD = RGB(70, 104, 124),
        .plate = {RGB(214, 83, 63), RGB(104, 78, 214), RGB(0, 145, 103), RGB(216, 52, 132), RGB(0, 132, 206), RGB(186, 107, 0)},
        .plateE = {RGB(138, 53, 45), RGB(65, 46, 123), RGB(9, 89, 68), RGB(126, 32, 79), RGB(9, 75, 119), RGB(134, 76, 7)},
        .shirt = RGB(0, 172, 180), .pants = RGB(48, 52, 72)},
    [TM_PARQUE] = {"parque", TX_TM_PARQUE, TX_TM_PARQUE_L, MT_CLARO, false,
        .soft = RGB(74, 106, 84), .card = RGB(255, 254, 242), .cardE = RGB(112, 172, 104), .shadow = RGB(126, 166, 150), .board = RGB(214, 240, 176), .track = RGB(210, 230, 206),
        .sun = RGB(255, 222, 62), .sunE = RGB(222, 124, 20), .pend = RGB(222, 124, 20), .sunHi = RGB(255, 244, 160), .sunTop = RGB(255, 244, 160),
        .floor = RGB(204, 112, 76), .floorD = RGB(164, 80, 54), .ring = RGB(255, 214, 70), .ringD = RGB(150, 206, 236), .foot = RGB(92, 40, 46), .bat = RGB(92, 40, 46),
        .gym = RGB(214, 128, 92), .gymL = RGB(230, 190, 110), .wood = RGB(232, 196, 140), .woodL = RGB(186, 134, 76), .woodD = RGB(122, 84, 48),
        .plate = {RGB(210, 89, 41), RGB(70, 96, 200), RGB(40, 142, 72), RGB(190, 66, 120), RGB(20, 135, 182), RGB(172, 114, 9)},
        .plateE = {RGB(131, 56, 31), RGB(47, 56, 115), RGB(31, 80, 46), RGB(112, 39, 72), RGB(20, 78, 108), RGB(115, 74, 13)},
        .shirt = RGB(250, 250, 246), .pants = RGB(44, 112, 178)},
    [TM_CASA] = {"casa", TX_TM_CASA, TX_TM_CASA_L, MT_DOS, true,
        .soft = RGB(122, 80, 50), .card = RGB(255, 246, 226), .cardE = RGB(168, 116, 66), .shadow = RGB(134, 98, 66), .board = RGB(226, 214, 164), .track = RGB(226, 202, 158),
        .sun = RGB(255, 198, 84), .sunE = RGB(150, 78, 20), .pend = RGB(150, 78, 20), .sunHi = RGB(255, 224, 150), .sunTop = RGB(255, 224, 150),
        .floor = RGB(72, 72, 80), .floorD = RGB(50, 50, 58), .ring = RGB(190, 130, 76), .ringD = RGB(150, 148, 146), .foot = RGB(255, 255, 255), .bat = RGB(92, 40, 46),
        .gym = RGB(128, 124, 126), .gymL = RGB(190, 140, 88), .wood = RGB(206, 160, 108), .woodL = RGB(150, 104, 60), .woodD = RGB(98, 64, 38),
        .plate = {RGB(176, 82, 46), RGB(82, 78, 138), RGB(74, 112, 62), RGB(148, 62, 62), RGB(46, 108, 128), RGB(164, 108, 36)},
        .plateE = {RGB(104, 48, 32), RGB(53, 46, 82), RGB(49, 64, 41), RGB(89, 37, 41), RGB(34, 62, 76), RGB(98, 62, 27)},
        .shirt = RGB(172, 46, 64), .pants = RGB(204, 198, 188)},
    [TM_INSTITUTO] = {"instituto", TX_TM_INSTITUTO, TX_TM_INSTITUTO_L, MT_DOS, false,
        .soft = RGB(128, 84, 46), .card = RGB(255, 250, 234), .cardE = RGB(190, 130, 66), .shadow = RGB(168, 124, 70), .board = RGB(212, 226, 196), .track = RGB(236, 210, 158),
        .sun = RGB(255, 206, 84), .sunE = RGB(206, 98, 20), .pend = RGB(206, 98, 20), .sunHi = RGB(255, 230, 150), .sunTop = RGB(255, 230, 150),
        .floor = RGB(226, 160, 86), .floorD = RGB(196, 126, 58), .ring = RGB(206, 210, 214), .ringD = RGB(164, 168, 164), .foot = RGB(92, 40, 46), .bat = RGB(92, 40, 46),
        .gym = RGB(232, 176, 104), .gymL = RGB(206, 158, 92), .wood = RGB(240, 200, 140), .woodL = RGB(204, 140, 70), .woodD = RGB(140, 88, 44),
        .plate = {RGB(204, 78, 44), RGB(58, 82, 170), RGB(36, 122, 80), RGB(176, 50, 74), RGB(30, 120, 178), RGB(180, 110, 21)},
        .plateE = {RGB(119, 46, 31), RGB(41, 48, 99), RGB(29, 70, 51), RGB(104, 31, 47), RGB(25, 68, 103), RGB(112, 66, 19)},
        .shirt = RGB(38, 80, 172), .pants = RGB(24, 44, 98)},
};
const Theme *th = THEMES;
C2D_SpriteSheet sheetScene;
int themeIndex(const char *key) { for (int i = 0; i < NTEMAS; i++) if (!strcmp(key, THEMES[i].key)) return i; return TM_ORIGINAL; }
static C2D_SpriteSheet load(const char *what) {
    char b[40];
    int i = th - THEMES;
    if (i) snprintf(b, sizeof b, "romfs:/%s%d.t3x", what, i); else snprintf(b, sizeof b, "romfs:/%s.t3x", what);
    return C2D_SpriteSheetLoad(b);
}
static void drop_(C2D_SpriteSheet *s) { if (*s) C2D_SpriteSheetFree(*s); *s = NULL; }
void themeFree(void) { drop_(&sheet); drop_(&sheetTop); drop_(&sheetBot); drop_(&sheetScene); }
static bool grounds(int i) {
    th = &THEMES[i];
    COACH.shirt = th->shirt; COACH.pants = th->pants;
    sheetTop = load("arriba"); sheetBot = load("abajo");
    if (!sheetTop || !sheetBot) return false;
    if (!th->mat) return true;
    char b[24];
    snprintf(b, sizeof b, "romfs:/mat%d.bin", i);
    return (sheetScene = load("escena")) && (th->mat == MT_PLASTICO || shapeMat(b));
}
bool themeStart(int i) {
    if (i < 0 || i >= NTEMAS) i = TM_ORIGINAL;
    if (grounds(i)) return true;
    themeFree();
    return i && grounds(TM_ORIGINAL);
}
bool themeSprites(void) {
    sheet = load("sprites");
    if (!sheet && th != THEMES) return themeSwap(TM_ORIGINAL);
    if (sheet) C3D_TexSetFilter(C2D_SpriteSheetGetImage(sheet, 0).tex, GPU_LINEAR, GPU_LINEAR); // giran y botan sin dientes
    return sheet != NULL;
}
bool themeSwap(int i) { // primero se suelta el viejo: los dos a la vez no tienen por que caber
    themeFree();
    isoCapaForget();
    return themeStart(i) && themeSprites();
}
static C2D_SpriteSheet sheetSample;
static int sampleOf = -1;
void themeSample(int i) {
    if (i == -2 || i == sampleOf) return;
    drop_(&sheetSample);
    sampleOf = i;
    if (i < 0) return;
    char b[32];
    snprintf(b, sizeof b, "romfs:/muestra%d.t3x", i);
    sheetSample = C2D_SpriteSheetLoad(b);
}
C2D_Image *themeSampleImg(void) {
    static C2D_Image im;
    if (!sheetSample) return NULL;
    im = C2D_SpriteSheetGetImage(sheetSample, 0);
    return &im;
}
