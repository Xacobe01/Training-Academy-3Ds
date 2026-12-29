// La fiesta: Tira y afloja, dos a la vez; Relevos, de 2 a 6 por turnos; Torre de discos, de 2 a 6 en la misma torre, y Pausa a ciegas, dos a la vez. Al final, el podio. No guarda nada.
#include <math.h>
#include <string.h>
#include "core.h"
#include "juego.h"
#include "personaje.h"
#include "ui.h"
enum { MAXP = 6, TURN_SECS = 15, ROUND = 1200, READY = 70, SHOW = 130, HIT = 14 };
typedef struct { char name[NAME_LEN]; Who who; bool in; int score, turn, done; } Player;
static Player pl[MAXP];
static PartyStep st;
static int age, mode, focusAt, order[MAXP], nIn, turn; // mode: uno de los de abajo
enum { TUG, RELAY, TOWER, BLIND, NMODE };
static const Text MODE[NMODE] = {TX_FT_TIRA, TX_FT_RELEVOS, TX_MJ_TORRE, TX_MJ_PAUSA_C};
static bool pair(void) { return mode == TUG || mode == BLIND; } // solo dos
static bool paused;
static int still; static bool ready; // quien acaba de jugar puede seguir pulsando: hasta que no suelta un rato, los botones no hacen caso
// Juegos que se entienden en 15 segundos y no preguntan por los datos de nadie
static const char *const QUICK[] = {"dominadas", "flexiones", "plancha", "comba", "zona", "barra", "musculo", "comedor"};
static int quick;
static int find(const char *id) { for (int i = 0; i < nGames; i++) if (!strcmp(games[i]->id, id)) return i; return 0; }
static int quickGame(void) { return find(QUICK[quick]); }

static void go(PartyStep s) { st = s; age = still = 0; ready = false; }
PartyStep partyStep(void) { return st; }
static int chosen(void) { int n = 0; for (int i = 0; i < MAXP; i++) n += pl[i].in; return n; }
void partyOpen(void) {
    memset(pl, 0, sizeof pl);
    for (int i = 0; i < MAXP; i++) {
        if (i < nProfiles) { snprintf(pl[i].name, sizeof pl[i].name, "%s", profiles[i].name); pl[i].who = whoOf(i); }
        else { snprintf(pl[i].name, sizeof pl[i].name, T(TX_FT_INVITADO), i - nProfiles + 1); pl[i].who = whoStart(i + 1); }
        pl[i].in = i < 2;
    }
    if (active > 1 && active < MAXP) { pl[1].in = false; pl[active].in = true; }
    focusAt = mode = quick = 0;
    go(PA_PICK);
}
static void close_(void) { whoGuest(NULL); paused = false; go(PA_NONE); }
static void rankAll(void) { // de mas a menos; a igualdad, quien jugo antes
    for (int i = 1; i < nIn; i++) for (int j = i; j && pl[order[j]].score > pl[order[j - 1]].score; j--) { int t = order[j]; order[j] = order[j - 1]; order[j - 1] = t; }
}
static int place(int k) { while (k && pl[order[k - 1]].score == pl[order[k]].score) k--; return k; } // con los mismos puntos, el mismo puesto
bool partyMoves(void) { return st == PA_TUG || st == PA_TURN || (st == PA_HOW && still > 45 && still < 49 /*se enciende el boton; lo demas, quieto: con seis no cabe en un cuadro*/) || st == PA_PODIUM || (st == PA_PICK && age < 20); }

// ---------- Tira y afloja: un circulo se cierra sobre un boton, y tira mas quien lo clava ----------
static const u32 KEYS[2][4] = {{KEY_UP, KEY_DOWN, KEY_LEFT, KEY_RIGHT}, {KEY_X, KEY_B, KEY_Y, KEY_A}};
static float rope, pull;           // -1, gana quien esta a la izquierda; pull: por donde va el dibujo
static int beat, beatT, key_[2], got[2], shownG[2], shownT[2], left, wins[2], endT, winner, round_, slip[2]; // got: -1 aun no; si no, lo que tira. endT: se enseña quien gana
static void newBeat(void) { beat = 66 - round_ * 6 - (ROUND - left) / 60; if (beat < 38) beat = 38; beatT = 0; for (int s = 0; s < 2; s++) { int k; do k = gameRnd(4); while (k == key_[s]); key_[s] = k; got[s] = -1; } }
static void newRound(void) { rope = pull = 0; left = ROUND; endT = 0; key_[0] = key_[1] = 0; shownT[0] = shownT[1] = slip[0] = slip[1] = 0; newBeat(); beatT = -READY; }
static void score(int s, int g) { got[s] = g; shownG[s] = g; shownT[s] = 26; if (!g) slip[s] = 30; }
static void tugTick(void) {
    pull += (rope - pull) * 0.12f;
    for (int s = 0; s < 2; s++) { if (shownT[s]) shownT[s]--; if (slip[s]) slip[s]--; }
    if (endT) {
        if (--endT) return;
        if (winner >= 0 && wins[winner] == 2) { pl[order[0]].score = wins[0]; pl[order[1]].score = wins[1]; rankAll(); go(PA_PODIUM); cue(SFX_RECORD, 1); }
        else { if (winner >= 0) round_++; newRound(); }
        return;
    }
    beatT++;
    if (beatT > 0) left--;
    for (int s = 0; s < 2 && beatT > 0; s++) if (got[s] < 0) {
        u32 mine = in.down & (KEYS[s][0] | KEYS[s][1] | KEYS[s][2] | KEYS[s][3]);
        int d = beat - beatT;
        if (d < 0) d = -d;
        if (mine) {
            if (beatT < beat / 3) continue; // demasiado pronto: seguro que era del anterior
            int g = !(mine & KEYS[s][key_[s]]) || (mine & ~KEYS[s][key_[s]]) ? 0 : /* KEY_UP y las demas son dos botones: cruceta y circulo */ d <= 3 ? 3 : d <= 7 ? 2 : d <= HIT ? 1 : 0;
            score(s, g);
            cue(g ? SFX_PICK : SFX_ERROR, g ? 0.9f + 0.12f * g : 1);
        } else if (beatT > beat + HIT) score(s, 0);
    }
    if (got[0] >= 0 && got[1] >= 0 && beatT >= beat) {
        rope += (got[1] - got[0]) * 0.08f;
        if (got[0] != got[1]) cue(SFX_LAND, 1);
        if (rope >= 1 || rope <= -1 || left <= 0) {
            winner = rope > 0.02f ? 1 : rope < -0.02f ? 0 : -1;
            if (winner >= 0) wins[winner]++;
            if (left > 0) rope = winner ? 1.15f : -1.15f;
            endT = SHOW; cue(winner < 0 ? SFX_EDGE : SFX_SAVE, 1);
        } else newBeat();
    }
}
// ---------- Partida ----------
static void startAll(void) {
    nIn = 0;
    for (int i = 0; i < MAXP; i++) { pl[i].score = 0; if (pl[i].in) order[nIn++] = i; }
    turn = 0;
    if (mode == RELAY) go(PA_TURN);
    else if (mode != TUG) go(PA_HOW);
    else { wins[0] = wins[1] = 0; round_ = 0; newRound(); go(PA_TUG); }
}
void partyTick(void) {
    if (st == PA_NONE || paused) return;
    age++;
    still = in.held || in.touching ? 0 : still + 1;
    if (still > 45 && (st != PA_PODIUM || age > (nIn < 3 ? nIn : 3) * 26 + 50)) ready = true;
    if (st == PA_TUG) {
        if (in.down & KEY_START) { paused = true; in.down &= ~KEY_START; return; }
        tugTick();
    } else if (st == PA_PLAY) {
        GameView v = gameView();
        if (v.step == GS_NONE || v.step == GS_INTRO) { gameStop(); whoGuest(NULL); go(PA_PICK); } // ha salido, o no habia memoria
        else if (v.step == GS_RESULT) {
            if (mode != RELAY) {
                for (int i = 0; i < nIn; i++) { pl[order[i]].score = gameScore[i]; pl[order[i]].done = gameDone[i]; }
                gameStop(); rankAll(); go(PA_PODIUM); cue(SFX_RECORD, 1);
                return;
            }
            pl[order[turn]].score = v.out.points;
            gameStop(); whoGuest(NULL);
            if (++turn < nIn) { go(PA_TURN); cue(SFX_PAGE, 1); } else { rankAll(); go(PA_PODIUM); cue(SFX_RECORD, 1); }
        }
    }
}
void partyPause(void) { if (st == PA_TUG) paused = true; }

// ---------- Dibujo ----------
static u32 sideC(int s) { return plateC(s ? 4 : 3); }
static u32 sideE(int s) { return plateE(s ? 4 : 3); }
static void puller(int s, float x) { // tira hacia atras; s 0 a la izquierda
    const Who *w = &pl[order[s]].who;
    const float S = 1.22f, G = 206, R = 20;
    float d = s ? -1 : 1; // hacia el centro
    bool won = endT && winner == s, lost = endT && winner == 1 - s, bad = slip[s] > 8;
    float heave = beatT > 0 && !endT ? clamp01(1 - fabsf(beatT - beat) / 14.0f) : 0, back_ = (bad ? 9 : 14 + 5 * heave + (shownT[s] && shownG[s] == 3 ? 3 : 0));
    if (won || lost) { whoDraw(w, won ? FA_WIN : FA_OOPS, x, G, 0.95f, SHOW - endT); return; } // se acabo: ya nadie tira
    Look l = whoLook(w);
    P2 hip = {-d * back_ * 0.45f, -28}, sh = {-d * back_, -46}, hd = {sh.x - d * 2, sh.y - 6 - R / S};
    float hx = x + hd.x * S, hy = G + hd.y * S;
    rrect(x - 30, G - 3, 60, 7, 3, SHADOW);
    bodyAt(x, G, S, &l);
    whoCape(hip, sh, w, tick);
    whoBack(hx, hy, R, w);
    bodyAt(x, G, S, &l);
    P2 f1 = {d * 13, -5}, f2 = {-d * 1, -5};
    mqLeg(hip, mqJoint(hip, f2, 15, 15, d), f2, d > 0 ? 45 : 135);
    mqLeg((P2){hip.x + d * 3, hip.y}, mqJoint((P2){hip.x + d * 3, hip.y}, f1, 15, 15, d), f1, d > 0 ? 45 : 135);
    float ry = (128 - G) / S;
    P2 h1 = {d * 14, ry}, h2 = {d * 7, ry}, a = {sh.x + d * 5, sh.y + 3};
    mqArm((P2){sh.x - d * 5, sh.y + 3}, mqJoint((P2){sh.x - d * 5, sh.y + 3}, h2, 14, 14, -d), h2);
    whoTorso(hip, sh, w);
    whoFace(hx, hy, R, w, bad ? FA_OOPS : FA_PUSH, bad ? 0 : 0.35f + 0.4f * heave, tick);
    bodyAt(x, G, S, &l);
    P2 e = mqJoint(a, h1, 14, 14, -d); mqArm(a, e, h1); whoHand(e, h1, w);
}
static void tugTop(void) {
    char b[64];
    float o = pull * 46;
    rect(0, 176, 400, 38, RGB(222, 172, 96)); rect(0, 175, 400, 2, INK);
    line(200, 178, 200, 212, 3, INK); for (int s = -1; s <= 1; s += 2) line(200 + s * 54, 180, 200 + s * 54, 210, 2.5f, WHITE);
    float y = 128 + (endT ? 0 : 0.8f * sinf(tick * 0.9f));
    bool dropped = endT && winner >= 0;
    if (dropped) y = 206;
    line(52 + o, y, 348 + o, y, 7, INK); line(53 + o, y, 347 + o, y, 4, RGB(206, 158, 92));
    line(200 + o, y - 10, 200 + o, y + 16, 7, INK); line(200 + o, y - 8.5f, 200 + o, y + 14.5f, 4.5f, HOT);
    puller(0, 92 + o); puller(1, 308 + o);
    card(116, 33, 168, 50, 9, 3, CARD, CARD_E);
    for (int s = 0; s < 2; s++) { textFit(F16, 158 + s * 84, 36, C, sideC(s), pl[order[s]].name, 78); for (int i = 0; i < 2; i++) star(148 + s * 84 + i * 20, 68, 0.6f, i < wins[s]); }
    snprintf(b, sizeof b, T(TX_FT_RONDA), round_ + 1);
    gameHead((left + 59) / 60, T(TX_FT_TIRA), b);
    if (endT) { if (winner < 0) snprintf(b, sizeof b, "%s", T(TX_FT_EMPATE)); else snprintf(b, sizeof b, T(TX_FT_GANA), pl[order[winner]].name); gameSay(b, LEAF, SHOW - endT); }
    else if (beatT < 0) gameSay(T(TX_FT_JUNTOS), HOT, beatT + READY);
}
static void podium(void) {
    static const float X[3] = {146, 60, 232}, H[3] = {58, 38, 24};
    static const char *const N[3] = {"1", "2", "3"};
    char b[64];
    rect(0, 196, 400, 18, RGB(222, 172, 96)); rect(0, 195, 400, 2, INK);
    int n = nIn < 3 ? nIn : 3;
    for (int k = n - 1; k >= 0; k--) { // sube primero el tercero
        float up = back(clamp01((age - (n - 1 - k) * 26) / 18.0f)), h = H[place(k)] * up;
        int q = place(k);
        u32 c = q == 0 ? SUN : q == 1 ? STEEL : RGB(206, 140, 84);
        if (h < 6) continue;
        outline(X[k] - 42, 206 - h, 84, h + 4, 5, 2, INK, c);
        if (up > 0.7f && (q || age < n * 26 + 50)) text(q ? F20 : F28, X[k], 206 - h + (q ? 0 : 8), C, INK, N[q]);
        whoDraw(&pl[order[k]].who, q ? FA_CALM : FA_WIN, X[k], 206 - h, q ? 0.72f : 0.8f, age + k * 17);
    }
    headBar(NULL, T(TX_FT_PODIO), NULL, 0);
    if (age > n * 26) { // el entrenador trae la medalla
        float in_ = 1 - ease(clamp01((age - n * 26) / 24.0f));
        sprite(M_GOOD, 272 + 140 * in_, 72);
        if (place(1) == 0) snprintf(b, sizeof b, "%s", T(TX_FT_IGUALES)); else snprintf(b, sizeof b, T(TX_FT_BRAVO), pl[order[0]].name);
        gameSay(b, HOT, age - n * 26);
    }
    float t = clamp01((age - n * 26 - 26) / 24.0f); // y se la lanza a quien ha ganado
    for (int k = 0; k < n && t > 0; k++) if (!place(k)) award(300 + (X[k] - 300) * t, 84 + 92 * t - 150 * t * (1 - t), 3, 1, 0.62f + 0.3f * (1 - t));
    if (age == n * 26 + 50) cue(SFX_STACK, 1);
}
void pPartyTop(void) {
    char b[64];
    if (st == PA_TUG) tugTop();
    else if (st == PA_PODIUM) podium();
    else if (st == PA_TURN) {
        const Player *p = &pl[order[turn]];
        snprintf(b, sizeof b, T(TX_FT_TURNO), turn + 1, nIn);
        headBar(NULL, T(games[quickGame()]->name), b, 0);
        float z = back(clamp01(age / 14.0f));
        card(14 - 260 * (1 - z), 40, 246, 116, 10, 4, BOARD, CARD_E);
        text(F20, 137 - 260 * (1 - z), 50, C, SOFT, T(TX_FT_TOCA));
        textFit(textW(F46, p->name) > 226 ? F28 : F46, 137 - 260 * (1 - z), textW(F46, p->name) > 226 ? 88 : 76, C, HOT, p->name, 230);
        card(14, 168, 246, 38, 9, 3, CARD, CARD_E);
        text(F16, 137, 177, C, INK, T(TX_FT_PASA));
        whoDraw(&p->who, age % 200 < 80 ? FA_WIN : FA_CALM, 330, 206, 1.05f, age);
    } else if (st == PA_HOW) {
        const char *how = T(mode == TOWER ? TX_MJ_TORRE_VARIOS : TX_MJ_PAUSA_C_VARIOS);
        headBar(NULL, T(MODE[mode]), NULL, 0);
        rect(0, 196, 400, 18, RGB(222, 172, 96)); rect(0, 195, 400, 2, INK);
        card(12, 34, 374, 82, 10, 4, BOARD, CARD_E);
        textWrap(F20, 26, 39 - (textLines(F20, how, 348) > 3 ? 4 : 0), L, INK, how, 348, textLines(F20, how, 348) > 3 ? 20 : 23);
        for (int i = 0; i < nIn; i++) whoDraw(&pl[order[i]].who, FA_CALM, 200 + (i - (nIn - 1) / 2.0f) * (nIn > 4 ? 62 : 84), 206, 0.6f, 0);
        return;
    } else {
        headBar(NULL, T(TX_FT_FIESTA), T(MODE[mode]), 0);
        rect(0, 176, 400, 38, RGB(222, 172, 96)); rect(0, 175, 400, 2, INK);
        int n = chosen(), k = 0;
        for (int i = 0; i < MAXP; i++) if (pl[i].in) {
            float x = 200 + (k++ - (n - 1) / 2.0f) * (n > 4 ? 64 : 82);
            whoDraw(&pl[i].who, FA_CALM, x, 200, n > 4 ? 0.7f : 0.88f, 0);
        }
        if (mode == RELAY) { card(60, 34, 280, 32, 9, 3, BOARD, CARD_E); textFit(F20, 200, 37, C, INK, T(games[quickGame()]->name), 260); }
        textFit(F16, 200, 216, C, INK, T(pair() ? TX_FT_DOS : mode == TOWER ? TX_FT_TORRE : TX_FT_VARIOS), 384);
        return; // quieta: no gasta
    }
    animate();
}
static void glyph(int s, int k, float x, float y) { // el boton que toca
    static const char *const NAME[4] = {"X", "B", "Y", "A"};
    disc(x, y, 25, INK); disc(x, y, 22.5f, SUN);
    if (s) { text(F28, x, y - 18, C, INK, NAME[k]); return; }
    float dx = k == 2 ? -1 : k == 3, dy = k == 0 ? -1 : k == 1;
    tri(x + dx * 14, y + dy * 14, x - dx * 8 - dy * 13, y - dy * 8 - dx * 13, x - dx * 8 + dy * 13, y - dy * 8 + dx * 13, INK);
}
static void ring(float x, float y, float r, float w, u32 c, u32 in) { disc(x, y, r + w / 2, c); disc(x, y, r - w / 2, in); }
static bool pauseBottom(void) {
    text(F28, 160, 26, C, INK, T(TX_MJ_PAUSA));
    btnKey = KEY_A;
    float g = button(40, 78, 240, 76, 16, SUN, SUN_E);
    text(F28, 160 + g, 98 + g, C, HOT, T(TX_MJ_SEGUIR));
    static int since = -9; static bool was;
    if (!was) since = tick;
    u32 k = footer((Hint[]){{"A", T(TX_MJ_SEGUIR), KEY_A}, {"B", T(TX_MJ_SALIR), KEY_B}}, 2);
    if (tick - since > 1) k |= in.down;
    was = true;
    if (k & KEY_B) { was = false; cue(SFX_BACK, 1); return false; }
    if ((k & (KEY_A | KEY_START)) || tap(40, 78, 240, 76)) { was = false; paused = false; if (!endT) { got[0] = got[1] = -1; beatT = -READY; } cue(SFX_OK, 1); }
    return true;
}
static void tugBottom(void) {
    if (paused) { if (!pauseBottom()) { paused = false; go(PA_PICK); } return; }
    for (int s = 0; s < 2; s++) {
        float x = s ? 164 : 10, cx = x + 73, cy = 112, k = clamp01(beatT / (float)beat);
        card(x, 6, 146, 198, 11, 4, sideC(s), sideE(s));
        textFit(F20, cx, 12, C, WHITE, pl[order[s]].name, 130);
        if (!endT && beatT >= -READY / 2) {
            bool open_ = got[s] < 0;
            if (open_ && beatT > 0) ring(cx, cy, 27 + 32 * (1 - k), k > 0.8f ? 6 : 4, k > 0.8f ? SUN : WHITE, sideC(s)); // antes que el boton: por dentro es un disco del color de la tarjeta
            glyph(s, key_[s], cx, cy);
        }
        if (shownT[s]) { // lo que ha tirado
            static const Text G[4] = {TX_MJ_LO_MAL, TX_MJ_LO_BIEN, TX_MJ_LO_BIEN, TX_MJ_BIEN};
            const char *q = T(G[shownG[s]]);
            float w = textW(F16, q) + 20;
            outline(cx - w / 2, 40, w, 22, 11, 2, WHITE, shownG[s] ? LEAF : HOT); text(F16, cx, 41, C, WHITE, q);
        }
        textFit(F13, cx, 180, C, WHITE, T(TX_FT_CIRCULO), 138);
    }
    if (footer((Hint[]){{"START", T(TX_MJ_PAUSA_BOTON), KEY_START}}, 1) & KEY_START) paused = true;
}
static void pickBottom(void) {
    int hitP = -1, setMode = -1, dq = 0;
    for (int m = 0; m < NMODE; m++) if (pick(m % 2 ? 164 : 10, 4 + m / 2 * 32, 146, mode == m, T(MODE[m]))) setMode = m;
    for (int i = 0; i < MAXP; i++) {
        float x = 10 + i % 3 * 102, y = 71 + i / 3 * 41;
        if (i == focusAt) focus(x - 4, y - 4, 102, 42, 11);
        float d = button(x, y, 94, 32, 9, pl[i].in ? plateC(i) : CARD, pl[i].in ? plateE(i) : CARD_E);
        textFit(F16, x + 47 + d, y + 6 + d, C, pl[i].in ? WHITE : SOFT, pl[i].name, 86);
        if (tap(x - 3, y - 3, 100, 39)) hitP = focusAt = i;
    }
    bool ok = chosen() >= 2;
    if (mode == RELAY) { // que juego
        for (int s = -1; s <= 1; s += 2) { float x = s < 0 ? 10 : 100, d = button(x, 156, 46, 42, 9, SKY, RGB(28, 84, 140)), cx = x + 23 + d, cy = 177 + d; tri(cx - 7 * s, cy - 9, cx - 7 * s, cy + 9, cx + 8 * s, cy, WHITE); if (tap(x - 2, 152, 48, 50)) dq = s; }
        text(F13, 78, 170, C, SOFT, T(TX_FT_JUEGO));
    } else if (!ok) text(F16, 78, 168, C, SOFT, T(TX_FT_FALTAN));
    float g = confirmButton(ok, 164, 152, 146, 50, 13, SUN, SUN_E);
    text(F20, 237 + g, 163 + g, C, ok ? HOT : SOFT, T(TX_FT_EMPEZAR));
    bool start_ = ok && tap(164, 152, 146, 50);
    int was = focusAt;
    if ((in.rep & KEY_RIGHT) && focusAt % 3 < 2) focusAt++;
    if ((in.rep & KEY_LEFT) && focusAt % 3) focusAt--;
    if ((in.rep & KEY_DOWN) && focusAt < 3) focusAt += 3;
    if ((in.rep & KEY_UP) && focusAt > 2) focusAt -= 3;
    if (was != focusAt && hitP < 0) cue(SFX_MOVE, 1);
    u32 k = in.down | (mode == RELAY ? footer((Hint[]){{"A", T(TX_FT_ELEGIR), KEY_A}, {"Y", T(TX_FT_CAMBIAR), KEY_Y}, {"L/R", T(TX_FT_JUEGO), KEY_R}, {"START", T(TX_MJ_JUGAR), KEY_START}, {"B", T(TX_ATRAS), KEY_B}}, 5)
                            : footer((Hint[]){{"A", T(TX_FT_ELEGIR), KEY_A}, {"Y", T(TX_FT_CAMBIAR), KEY_Y}, {"START", T(TX_MJ_JUGAR), KEY_START}, {"B", T(TX_ATRAS), KEY_B}}, 4));
    if (k & KEY_Y) setMode = (mode + 1) % NMODE;
    if (mode == RELAY && (k & (KEY_L | KEY_R))) dq = k & KEY_R ? 1 : -1;
    if (k & KEY_A) hitP = focusAt;
    if (setMode >= 0 && setMode != mode) {
        mode = setMode; cue(SFX_PAGE, 1);
        for (int i = MAXP - 1; i >= 0 && pair(); i--) if (pl[i].in && chosen() > 2) pl[i].in = false;
    } else if (dq) { int n = sizeof QUICK / sizeof *QUICK; quick = (quick + n + dq) % n; cue(SFX_PICK, dq > 0 ? 1.06f : 0.94f); }
    else if (hitP >= 0) {
        pl[hitP].in = !pl[hitP].in; pl[hitP].turn = age + 1;
        if (pair() && pl[hitP].in && chosen() > 2) { // solo dos: sale quien lleva mas tiempo puesto
            int out = -1; for (int i = 0; i < MAXP; i++) if (pl[i].in && i != hitP && (out < 0 || pl[i].turn < pl[out].turn)) out = i;
            pl[out].in = false;
        }
        cue(pl[hitP].in ? SFX_PICK : SFX_UNDISC, 1);
    } else if (start_ || (k & KEY_START)) { if (ok) { cue(SFX_OK, 1); startAll(); } else cue(SFX_EDGE, 1); }
    else if (k & KEY_B) { cue(SFX_BACK, 1); close_(); }
    if (in.down || in.tap) moving = true;
}
static u32 shirt(int i) { // el color de cada uno: su camiseta; si en Pausa llevan la misma, los de Tira y afloja
    u32 a = whoColor(&pl[order[0]].who), b = whoColor(&pl[order[1]].who);
    return mode == BLIND && a == b ? sideC(i) : whoColor(&pl[order[i]].who);
}
static void howBottom(void) {
    if (mode == BLIND) for (int s = 0; s < 2; s++) { // que boton es de cada uno
        float x = s ? 164 : 10;
        card(x, 6, 146, 132, 11, 4, shirt(s), mix(shirt(s), INK, 0.55f));
        textFit(F20, x + 73, 12, C, WHITE, pl[order[s]].name, 130);
        float cx = x + 73, cy = 88;
        disc(cx, cy, 36, INK); disc(cx, cy, 33, SUN);
        if (s) text(F46, cx, cy - 28, C, INK, "A");
        else for (int k = 0; k < 4; k++) { float dx = k == 0 ? -1 : k == 1, dy = k == 2 ? -1 : k == 3; tri(cx + dx * 26, cy + dy * 26, cx + dx * 9 - dy * 12, cy + dy * 9 - dx * 12, cx + dx * 9 + dy * 12, cy + dy * 9 + dx * 12, INK); }
    } else { // el orden de los turnos
        card(10, 6, 298, 132, 10, 4, WHITE, CARD_E);
        for (int i = 0; i < nIn; i++) {
            float x = 24 + i % 2 * 144, y = 72 - (nIn + 1) / 2 * 19 + i / 2 * 38;
            disc(x + 13, y + 19, 13, INK); disc(x + 13, y + 19, 11, shirt(i));
            textf(F16, x + 13, y + 9, C, WHITE, "%d", i + 1);
            textFit(F16, x + 32, y + 9, L, INK, pl[order[i]].name, 98);
        }
    }
}
static void shared(void) { // los que juegan, en su orden, y a jugar
    for (int i = 0; i < nIn; i++) { pl[order[i]].score = 0; gameName[i] = pl[order[i]].name; gameWho[i] = pl[order[i]].who; }
    go(PA_PLAY);
    gameShared(find(mode == TOWER ? "torre" : "pausa"), nIn);
}
void pPartyBottom(void) {
    if (st == PA_TUG) { tugBottom(); return; }
    if (st == PA_PICK) { pickBottom(); return; }
    char b[48];
    bool podio = st == PA_PODIUM, yes;
    if (podio) {
        card(10, 6, 298, 132, 10, 4, WHITE, CARD_E);
        float lh = nIn > 4 ? 20 : 27, y = 72 - nIn * lh / 2;
        for (int i = 0; i < nIn; i++) {
            if (age < 20 + (nIn - 1 - i) * 14) continue; // del ultimo al primero
            const Player *p = &pl[order[i]];
            textf(F16, 34, y + i * lh, R, SOFT, "%d", place(i) + 1);
            textFit(F16, 46, y + i * lh, L, place(i) ? INK : HOT, p->name, 150);
            if (mode == RELAY) snprintf(b, sizeof b, TN(TX_FT_PUNTOS, p->score), p->score); else if (mode == TOWER) snprintf(b, sizeof b, TN(TX_MJ_TO_DISCOS, p->done), p->done); else snprintf(b, sizeof b, TN(TX_FT_RONDAS, p->score), p->score);
            text(F16, 294, y + i * lh, R, place(i) ? INK : HOT, b);
        }
        float g = confirmButton(ready, 66, 150, 188, 48, 13, SUN, SUN_E);
        text(F28, 160 + g, 155 + g, C, ready ? HOT : SOFT, T(TX_MJ_OTRA));
        yes = tap(66, 150, 188, 48);
    } else if (st == PA_HOW) {
        howBottom();
        float g = confirmButton(ready, 66, 150, 188, 48, 13, SUN, SUN_E);
        text(F28, 160 + g, 155 + g, C, ready ? HOT : SOFT, T(TX_FT_EMPEZAR));
        yes = tap(66, 150, 188, 48);
    } else {
        float g = confirmButton(ready, 40, 56, 240, 90, 18, SUN, SUN_E);
        text(F28, 160 + g, 83 + g, C, ready ? HOT : SOFT, T(TX_FT_TENGO));
        yes = tap(40, 56, 240, 90);
    }
    u32 k = in.down | footer((Hint[]){{"A", T(podio ? TX_MJ_OTRA : TX_MJ_JUGAR), KEY_A}, {"B", T(TX_MJ_SALIR), KEY_B}}, 2);
    if (!ready) return;
    if (k & KEY_B) { cue(SFX_BACK, 1); go(PA_PICK); }
    else if (yes || (k & KEY_A)) {
        cue(SFX_OK, 1);
        if (podio) { startAll(); if (mode > RELAY) shared(); }
        else if (st == PA_HOW) shared();
        else { whoGuest(&pl[order[turn]].who); go(PA_PLAY); gameParty(quickGame(), TURN_SECS); }
    }
}
