// La fiesta, en PC: Tira y afloja con dos que juegan solos, relevos, empates y que no toque el personaje guardado.
#include <assert.h>
#include <stdio.h>
#include <stdlib.h>
#include "../source/fiesta.c"
Input in;
int tick, nProfiles = 1, active;
Person profiles[MAX_PROFILES] = {{0, "Ana"}};
static u32 r = 7;
u32 gameRand(void) { r ^= r << 13; r ^= r >> 17; r ^= r << 5; return r; }
int gameRnd(int k) { return gameRand() / 7 % k; }
void cue(Sfx s, float q) {}
float clamp01(float t) { return t < 0 ? 0 : t > 1 ? 1 : t; }
static int guests; // whoGuest puesto y sin quitar
Who whoOf(int i) { return (Who){0}; }
Who whoStart(int i) { return (Who){0}; }
void whoGuest(const Who *w) { guests = !!w; }
static GameView gv;
GameView gameView(void) { return gv; }
void gameStop(void) { gv.step = GS_NONE; }
void gameParty(int i, int secs) { gv.step = GS_PLAY; assert(guests); }
static const Game G0 = {.id = "dominadas"}, G1 = {.id = "torre"}, G2 = {.id = "pausa"};
const Game *const games[] = {&G0, &G1, &G2};
const int nGames = 3;
const char *gameName[6]; Who gameWho[6]; int gameScore[6], gameDone[6];
static int sharedI, sharedN;
void gameShared(int i, int n) { gv.step = GS_PLAY; sharedI = i; sharedN = n; }
enum { PAD = 0xFFFF }; // se pulsa la cruceta, no la cruceta y el circulo a la vez
static float rnd(void) { return (rand() % 2001 - 1000) / 1000.0f; }
static void tug(const char *name, float e0, float e1) { // cada uno pulsa con su error, en cuadros; 99, machaca
    int won[2] = {0}; long len = 0, max = 0;
    for (int k = 0; k < 400; k++) {
        partyOpen(); assert(chosen() == 2); startAll(); assert(st == PA_TUG);
        float e[2] = {e0, e1}, aim[2] = {0}; int f = 0;
        for (; st == PA_TUG; f++) {
            assert(f < 60000 && fabsf(rope) < 1.6f);
            in.down = 0;
            for (int s = 0; s < 2; s++) {
                if (beatT == 0) aim[s] = e[s] * (rnd() + rnd());
                if (e[s] == 99) { if (f % 5 == 0) in.down |= KEYS[s][rand() % 4] & PAD; }
                else if (got[s] < 0 && beatT + 1 == beat + (int)aim[s]) in.down |= KEYS[s][key_[s]] & PAD;
            }
            partyTick();
        }
        assert(st == PA_PODIUM && pl[order[0]].score == 2 && pl[order[1]].score < 2);
        won[order[0]]++; len += f; if (f > max) max = f;
    }
    printf("  %-22s gana %3d a %3d  partida de %4.1f s, la mas larga %4.1f\n", name, won[0], won[1], len / 400 / 60.0f, max / 60.0f);
}
int main(void) {
    puts("tira y afloja");
    tug("iguales, buenos", 3, 3); tug("bueno contra normal", 3, 7); tug("normales", 7, 7); tug("normal contra novato", 7, 12); tug("normal contra machacar", 7, 99);
    // relevos de seis, con empate en cabeza
    partyOpen(); mode = 1; for (int i = 0; i < MAXP; i++) pl[i].in = true;
    startAll();
    static const int P[6] = {40, 90, 10, 90, 0, 55};
    for (int i = 0; i < 6; i++) {
        assert(st == PA_TURN && turn == i);
        whoGuest(&pl[i].who); go(PA_PLAY); gameParty(0, 15); partyTick(); assert(st == PA_PLAY);
        gv.step = GS_RESULT; gv.out.points = P[i]; partyTick(); assert(!guests);
    }
    assert(st == PA_PODIUM && order[0] == 1 && order[1] == 3 && order[2] == 5 && order[5] == 4 && place(1) == 0 && place(2) == 2);
    // salir a medias
    startAll(); whoGuest(&pl[0].who); go(PA_PLAY); gv.step = GS_NONE; partyTick(); assert(st == PA_PICK && !guests);
    // Torre, tres personas que no son las primeras: cada resultado, a su dueño
    partyOpen(); mode = TOWER; for (int i = 0; i < MAXP; i++) pl[i].in = i == 1 || i == 3 || i == 5;
    startAll(); assert(st == PA_HOW && nIn == 3); shared();
    assert(st == PA_PLAY && sharedI == 1 && sharedN == 3 && gameName[1] == pl[3].name);
    memcpy(gameScore, (int[6]){1, 3, 0}, sizeof gameScore); memcpy(gameDone, (int[6]){9, 4, 7}, sizeof gameDone);
    gv.step = GS_RESULT; partyTick();
    assert(st == PA_PODIUM && order[0] == 3 && order[1] == 1 && order[2] == 5 && pl[3].done == 4 && pl[5].done == 7 && place(2) == 2);
    startAll(); assert(st == PA_HOW && order[0] == 1 && order[1] == 3 && order[2] == 5); // otra vez, en el orden de siempre
    // Pausa, dos y con empate; salir a medias vuelve a elegir
    partyOpen(); mode = BLIND; startAll(); shared(); assert(sharedI == 2 && sharedN == 2);
    memcpy(gameScore, (int[6]){2, 2}, sizeof gameScore); gv.step = GS_RESULT; partyTick(); assert(st == PA_PODIUM && place(1) == 0);
    startAll(); shared(); gv.step = GS_NONE; partyTick(); assert(st == PA_PICK);
    puts("fiesta: todo correcto");
    return 0;
}
