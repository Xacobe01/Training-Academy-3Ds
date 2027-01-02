// Base de los juegos, Carga la barra y ¿Verdad o mito?, en PC:
// bash tests/juegos.sh
#include "../source/juego.h"
#include "../source/ui.h"
#include "../source/dib_ejercicios.h"
#define enter b_enter
#define leave b_leave
#define result b_result
#define update b_update
#define top b_top
#define bottom b_bottom
#define left b_left
#define points b_points
#define next b_next
#define cur b_cur
#define side b_side
#include "../source/j_barra.c"
#undef enter
#undef leave
#undef result
#undef update
#undef top
#undef bottom
#undef left
#undef points
#undef next
#undef cur
#undef side
#define read m_read
#define at m_at
#include "../source/j_mito.c"
#undef read
#undef at
#include "../source/juego.c"
#include <assert.h>
static const Theme PLAIN; const Theme *th = &PLAIN; // los colores no cuentan en los juegos
Input in; bool tapHit, repHit; int tick;
u64 osGetTime(void) { static u64 t = 1; return t += 7919; }
bool tap(float x, float y, float w, float h) { return in.tap && in.x >= x && in.x < x + w && in.y >= y && in.y < y + h; }
void cue(Sfx s, float p) { (void)s; assert(p > 0.3f && p < 3); }
// dibujar no hace nada aqui
void text(int f, float x, float y, int al, u32 c, const char *s) { assert(s); }
void textf(int f, float x, float y, int al, u32 c, const char *s, ...) { assert(s); }
int textWrap(int f, float x, float y, int al, u32 c, const char *s, float w, float lh) { assert(s); return 1; }
float textW(int f, const char *s) { return strlen(s) * 8; }
void rect(float x, float y, float w, float h, u32 c) {}
void line(float a, float b, float c, float d, float t, u32 e) {}
void outline(float x, float y, float w, float h, float r, float t, u32 l, u32 f) {}
void disc(float x, float y, float r, u32 c) {}
void oval(float x, float y, float a, float b, u32 c) {} void tri(float a, float b, float c, float d, float e, float f, u32 g) {} void focus(float x, float y, float w, float h, float r) {} void misses(int n, int of) { assert(n >= 0 && n <= of); }
void keyTag(float x, float y, const char *k, bool on) { assert(k); } void keyText(int f, float x, float y, u32 c, const char *s, const char *k, bool on) { assert(s && k); } void discFront(float x, float y, float r, int i, int f) { assert(i >= 0 && i < NDISC); }
float card(float x, float y, float w, float h, float r, float s, u32 f, u32 e) { return 0; }
float button(float x, float y, float w, float h, float r, u32 f, u32 e) { return 0; }
float clamp01(float t) { return t < 0 ? 0 : t > 1 ? 1 : t; }
float back(float t) { return t; }
void drawBar(float x, float y, float h, const int n[NDISC]) { int k = 0; for (int i = 0; i < NDISC; i++) k += n[i]; assert(k <= MAX_ON); }
u32 discColor(int i) { return i; } u32 discText(int i) { return i; } u32 plateC(int i) { return i; } u32 plateE(int i) { return i; }
void mascot(float x, float y) {} void mascotReact(float x, float y, bool ok, int f) {} void animate(void) {} void gameHead(int s, const char *n, const char *r) { assert(s >= 0 && r); }
void gameFoot(const char *k, const char *l) {} void kick(int n) {} float drop(float t) { return t; }
bool hit(float x, float y, float w, float h) { return in.x >= x && in.x < x + w && in.y >= y && in.y < y + h; }
int textLines(int f, const char *s, float w) { return 1; } void textFit(int f, float x, float y, int al, u32 c, const char *s, float w) { assert(s); }
void rrect(float x, float y, float w, float h, float r, u32 c) {} u32 mix(u32 a, u32 b, float t) { return a; } float ease(float t) { return t; }
void artIcon(const char *c, float x, float y) { assert(c); } void artPlay(const char *c, float x, float y, const ArtLoad *l, int a) { assert(c); } void artDraw(const char *c, float x, float y, const ArtLoad *l, int a) { assert(c); }
void artBody(float x, float y, float s, unsigned m, bool b) {} bool artMoves(const char *c) { return true; } int artFrames(const char *c) { return 60; } int artEnter(const char *c) { return 0; }
const GameView *gameNow(void) { return &v; }
void frame(u32 k) { in.down = in.rep = k; gameTick(); in.down = in.rep = 0; if ((v.step == GS_PLAY || v.step == GS_COUNT) && !strstr("dominadas flexiones plancha comba zona loco torre pausa", v.g->id)) { v.g->top(); v.g->bottom(); } }
void touch(int x, int y) { in.tap = !in.touching; in.touching = true; in.x = x; in.y = y; frame(0); in.tap = false; }
void lift(void) { in.touching = false; frame(0); }
int botQuiz(int, int), botMuscle(int, int, bool, bool), botCircuit(int, int), botFood(int, int, bool); void showYou(void);
int musicPos(void) { return -1; } // Flexiones, sin sonido
static int id(const char *s) { for (int i = 0; i < nGames; i++) if (!strcmp(games[i]->id, s)) return i; abort(); }
static void begin(int i) { gameOpen(i, 0, false); gameDo((Act){GA_EMPEZAR}); assert(v.step == GS_COUNT); for (int f = 0; f < GAME_COUNT; f++) frame(0); assert(v.step == GS_PLAY); }
static bool solve(int need, int k, int left) { // con los discos que hay y los huecos que quedan
    if (!need) return true;
    for (; k < nHave && left; k++) if (DISC[have[k]] <= need && solve(need - DISC[have[k]], k, left - 1)) return true;
    return false;
}
static int fill(int need, int k, int left, int *out) { if (!need) return 0; for (; k < nHave && left; k++) if (DISC[have[k]] <= need) { int n = fill(need - DISC[have[k]], k, left - 1, out + 1); if (n >= 0) { *out = k; return n + 1; } } return -1; }
static int think;
static int barbell(int pace, bool wrongFirst) { // cuadros que tarda en cada toque
    begin(id("barra"));
    int most = 0;
    while (v.step == GS_PLAY) {
        if (good) { frame(0); continue; }
        assert(nOn == 0 && b_side() <= (target - BAR) / 2 && solve((target - BAR) / 2 - b_side(), 0, MAX_ON - nFixed));
        if (hard > most) most = hard;
        int put_[MAX_ON], n = fill((target - BAR) / 2 - b_side(), 0, MAX_ON - nFixed, put_);
        for (int f = 0; f < think && v.step == GS_PLAY; f++) frame(0);
        if (v.step != GS_PLAY) break;
        if (wrongFirst) { frame(KEY_X); assert(badBy > 0 || v.step != GS_PLAY); if (v.step != GS_PLAY) break; }
        for (int i = 0; i < n && v.step == GS_PLAY; i++) {
            while (b_cur != put_[i] && v.step == GS_PLAY) { for (int f = 0; f < pace; f++) frame(0); if (v.step == GS_PLAY) frame(KEY_RIGHT); }
            for (int f = 0; f < pace; f++) frame(0);
            if (v.step == GS_PLAY) frame(KEY_A);
        }
        if (v.step == GS_PLAY) { frame(KEY_X); assert(good || v.step != GS_PLAY); }
    }
    assert(v.step == GS_RESULT);
    return v.out.points * 100 + most;
}
static int myth(int right_, char seen[ROUNDS][16]) { // aciertos de cada diez
    begin(id("mito"));
    for (int i = 0; v.step == GS_PLAY; i++) {
        if (m_read) { frame(m_read < READ - 40 ? KEY_A : 0); i--; continue; }
        const Question *q = &questions[pickd[m_at]];
        for (int k = 0; k < i; k++) assert(strcmp(seen[k], q->id));
        strcpy(seen[i], q->id);
        frame((i < right_) == q->truth ? KEY_A : KEY_Y);
    }
    return v.out.points;
}
int main(void) {
    char err[300];
    setbuf(stdout, NULL);
    system("rm -rf /tmp/btju; mkdir -p /tmp/btju"); strcpy(baseDir, "/tmp/btju"); assert(loadProfiles("a", err, sizeof err) && !err[0]);
    gameToday = dayFromCivil(2026, 12, 25);
    gamesLoad();
    assert(gameBest("barra").best == -1 && !gamesDirty());
    // siempre se puede montar el peso pedido, a cualquier dificultad
    for (gameSeed = 1; gameSeed < 3000; gameSeed++) { int r = barbell(1, false); assert(r / 100 == 100 && r % 100 >= 13); }
    think = 150; int slow = 0, mid = 0; for (gameSeed = 1; gameSeed <= 200; gameSeed++) { slow += barbell(40, false) / 100; mid += barbell(20, false) / 100; }
    printf("barra, pensando 2,5 s: a 0,67 s por toque, %d puntos de media; a 0,33, %d\n", slow / 200, mid / 200);
    int worse = 0; for (gameSeed = 1; gameSeed <= 200; gameSeed++) worse += barbell(20, true) / 100;
    printf("fallando una vez en cada barra: %d\n", worse / 200); assert(worse < mid && slow < mid);
    gameSeed = 5;
    think = 0;
    int a = barbell(20, false), b = barbell(20, false); assert(a == b); // misma semilla, misma partida
    // record: se guarda el mejor, vuelve a leerse y uno peor no lo cambia
    assert(gameBest("barra").best == 100 && gameBest("barra").medal == 3 && gamesDirty() && gamesSave() && !gamesDirty());
    gamesLoad(); assert(gameBest("barra").best == 100);
    begin(id("barra")); while (v.step == GS_PLAY) frame(0); assert(v.out.points == 0 && !v.record && !v.first && v.was.best == 100 && !gamesDirty());
    gameDo((Act){GA_EMPEZAR}); assert(v.step == GS_RESULT); // recien acabado no hace caso
    for (int f = 0; f < GAME_CALM; f++) frame(0); gameDo((Act){GA_EMPEZAR}); assert(v.step == GS_COUNT && gameOn());
    // pausa: el juego no avanza, y vuelve con la cuenta atras
    frame(0); gameDo((Act){GA_EMPEZAR}); assert(v.step == GS_PLAY); frame(0); int l = b_left; gamePause(); for (int f = 0; f < 99; f++) frame(0); assert(b_left == l && v.step == GS_PAUSE);
    gameDo((Act){GA_SEGUIR}); assert(v.step == GS_COUNT && b_left == l); gameStop(); assert(!gameOn() && !gamesDirty());
    // en el descanso solo salen los que caben
    for (int secs = 20; secs < 140; secs += 10) { int g0 = gameAny(secs * 60); if (g0 < 0) { assert(secs < 30); continue; } gameOpen(g0, secs * 60, true); for (int i = 0; i < 12; i++) { assert(v.g->minSecs <= secs && v.secs <= secs && v.secs <= v.g->maxSecs && strcmp(v.g->id, "conoces")); gameDo((Act){GA_OTRO, 0, 1}); } gameStop(); }
    // mito: todo bien son 100; las falladas vuelven otro dia, antes que las demas; el mismo dia no se repiten
    char one[ROUNDS][16], two[ROUNDS][16], three[ROUNDS][16];
    gameSeed = 9; assert(myth(10, one) == 100 && v.out.medal == 3); int bad_ = myth(0, two); assert(!bad_);
    for (int i = 0; i < ROUNDS; i++) for (int k = 0; k < ROUNDS; k++) assert(strcmp(one[i], two[k]));
    assert(gamesDirty() && gamesSave()); gamesLoad(); bool ok; assert(quizLast(two[0], &ok) == gameToday && !ok && quizLast(one[0], &ok) == gameToday && ok);
    gameToday++; myth(5, three); int again = 0; for (int i = 0; i < ROUNDS; i++) for (int k = 0; k < ROUNDS; k++) again += !strcmp(three[i], two[k]); assert(again == ROUNDS);
    for (int i = 0; i < 60; i++) { gameToday++; myth(i % 11, three); }
    // en un descanso corto, la medalla pide menos; y se queda aunque la marca no sea la mejor
    gamesLoad(); gameOpen(id("barra"), 30 * 60, true); gameDo((Act){GA_EMPEZAR}); assert(medalOf(32, 21, 42, 63) == 3 && medalOf(31, 21, 42, 63) == 2 && medalOf(0, 21, 42, 63) == 0); gameStop();
    gameOpen(id("mito"), 0, false); gameDo((Act){GA_EMPEZAR}); assert(medalOf(84, 35, 60, 85) == 2 && gameSecs(v.g, 120) == 60); gameStop();
    gameKeep("prueba", 50, 1); assert(!gameKeep("prueba", 40, 3) && gameBest("prueba").best == 50 && gameBest("prueba").medal == 3 && gameKeep("prueba", 60, 0) && gameBest("prueba").medal == 3);
    // archivos raros
    FILE *f = fopen("/tmp/btju/juegos.csv", "w"); fputs("juego;fecha;puntos;medalla\nbarra;2026-12-25;40;1\nbarra;2026-12-26;70;2\nfuturo;2026-01-01;33;1\nbarra;;;\nmito;2026-12-25;900;3\n;;;\nbasura\n", f); fclose(f);
    gamesLoad(); assert(gameBest("barra").best == 70 && gameBest("barra").medal == 2 && gameBest("mito").best == -1); gameSeed = 1; barbell(1, false); assert(gamesSave()); gamesLoad(); assert(gameBest("futuro").best == 33 && gameBest("barra").best == 100);
    // los de cabeza: jugando bien, regular y mal
    static const char *const Q[] = {"intruso", "gasto"};
    for (int k = 0; k < 2; k++) for (gameSeed = 1; gameSeed <= 60; gameSeed++) {
        gameToday++;
        begin(id(Q[k])); int h = botQuiz(10, 5); assert(h == 10 && v.step == GS_RESULT && v.out.points == 100 && v.out.medal == 3);
        begin(id(Q[k])); botQuiz(0, 5); assert(v.out.points == 0);
        begin(id(Q[k])); h = botQuiz(6, 300); assert(v.out.points < 100 || h == 10);
    }
    int mu[4] = {0}, fo[4] = {0};
    for (gameSeed = 1; gameSeed <= 200; gameSeed++) {
        begin(id("musculo")); botMuscle(10, 90, true, false); mu[0] += v.out.points;
        begin(id("musculo")); botMuscle(7, 150, false, false); mu[1] += v.out.points;
        begin(id("musculo")); botMuscle(7, 90, true, true); mu[2] += v.out.points;
        begin(id("musculo")); botMuscle(0, 20, true, false); mu[3] += v.out.points;
        begin(id("comedor")); botFood(10, 60, true); fo[0] += v.out.points;
        begin(id("comedor")); botFood(8, 120, false); fo[1] += v.out.points;
        begin(id("comedor")); botFood(8, 700, false); fo[2] += v.out.points;
        begin(id("comedor")); botFood(3, 40, false); fo[3] += v.out.points;
        begin(id("circuito")); int c = botCircuit(-1, 15); assert(c / 10 >= 6 && v.step == GS_RESULT);
        begin(id("circuito")); c = botCircuit(2, 25); assert(c / 10 == 2 && v.out.points == 20);
    }
    printf("musculo: bien %d, regular %d, con pista %d, a voleo %d; comedor: bien %d, regular %d, dejandolo pasar %d, a voleo %d\n", mu[0] / 200, mu[1] / 200, mu[2] / 200, mu[3] / 200, fo[0] / 200, fo[1] / 200, fo[2] / 200, fo[3] / 200);
    gameSeed = 3; begin(id("circuito")); int best = botCircuit(-1, 15); printf("circuito sin fallar: %d vueltas, %d al reves\n", best / 10, best % 10);
    // sin datos, ¿Te conoces? no empieza
    int you = id("conoces");
    gameOpen(you, 0, false); assert(v.notYet); gameDo((Act){GA_EMPEZAR}); assert(v.step == GS_INTRO); gameStop();
    // con entrenos: todas las preguntas tienen sentido
    static const struct { const char *ex, *ro; int w, reps; } E[] = {{"Press banca", "Empuje", 6000, 8}, {"Elevaciones laterales", "Empuje", 1600, 12}, {"Dominadas", "Tirón", 0, 7}, {"Curl con barra Z", "Tirón", 3000, 10}, {"Sentadilla", "Pierna", 9000, 6}, {"Peso muerto", "Pierna", 11000, 5}};
    for (int d = 0; d < 40; d++) for (int s_ = 0; s_ < 6; s_++) { SetRec r = {0}; const int k = d % 3 * 2 + s_ / 3; r.day = gameToday - 80 + d * 2; strcpy(r.routine, E[k].ro); strcpy(r.ex, E[k].ex); r.set = s_ % 3 + 1; r.w = E[k].w ? E[k].w + d / 6 * 250 : 0; r.reps = E[k].reps + s_ % 2; assert(putSet(&r)); }
    for (int d = 0; d < 9; d++) for (int s_ = 0; s_ < 4; s_++) if (d < 9 - s_ * 2) { SetRec r = {0}; r.day = gameToday - 30 + d * 3; strcpy(r.routine, routines[0].name); strcpy(r.ex, routines[0].ex[s_].name); r.set = 1; r.w = 2000 + s_ * 1500 + d * 100; r.reps = 9; assert(putSet(&r)); }
    for (lang = 0; lang < NLANG; lang++) { showYou(); for (gameSeed = 1; gameSeed <= 200; gameSeed++) { begin(you); int h = botQuiz(10, 3); assert(h == 8 && v.out.points == 100); begin(you); botQuiz(5, 30); } }
    lang = ES;
    // examen: cinco pruebas (o las que haya), 20 segundos cada una, y solo se guarda la nota
    gamesSave(); int before = nRec; int lo = 0, hi = 0;
    for (gameSeed = 1; gameSeed <= 40; gameSeed++) for (int good_ = 0; good_ < 2; good_++) {
        examOpen(); ExamView x = examView(); assert(x.step == ES_INTRO && x.n >= 3 && x.n <= NEP);
        examDo((Act){EA_EMPEZAR});
        for (int i = 0; i < x.n; i++) {
            assert(examView().step == ES_NEXT && examView().at == i);
            for (int f = 0; examView().step == ES_NEXT; f++) { assert(f < 200); gameTick(); examTick(); }
            assert(examView().step == ES_PLAY && v.exam && v.step == GS_COUNT);
            for (int f = 0; f < GAME_COUNT; f++) frame(0);
            const char *g = v.g->id;
            if (good_) { if (!strcmp(g, "circuito")) botCircuit(-1, 15); else if (!strcmp(g, "intruso") || !strcmp(g, "gasto") || !strcmp(g, "conoces")) botQuiz(10, 90); }
            int f = 0; while (v.step == GS_PLAY) { frame(0); assert(++f <= EXAM_SECS * 60 + 300); }
            assert(v.step == GS_RESULT); examTick();
        }
        for (int f = 0; f < 140; f++) { examDo((Act){f % 2 ? EA_EMPEZAR : EA_SALIR}); gameTick(); examTick(); }
        x = examView(); assert(x.step == ES_RESULT && x.kg >= 20 && x.kg <= 200 && x.kg % 5 == 0); if (good_) hi += x.kg; else { lo += x.kg; assert(x.kg == 20 && x.title == TX_EX_CALENTANDO); }
        assert(gameBest("examen").best >= 0 && nRec <= before + 1);
    }
    printf("examen: sin tocar nada, %d kg; bien solo en memoria y saber, %d kg\n", lo / 40, hi / 40);
    examOpen(); examDo((Act){EA_EMPEZAR}); for (int f = 0; f < 200; f++) { gameTick(); examTick(); } gamePause(); gameDo((Act){GA_EMPEZAR}); examTick(); assert(examView().step == ES_INTRO && v.step == GS_NONE);
    examDo((Act){EA_EMPEZAR}); for (int f = 0; f < 200; f++) { gameTick(); examTick(); } gameDo((Act){GA_SALIR}); examTick(); assert(examView().step == ES_NONE);
    // «Otra vez»: un segundo de cuenta y a jugar, en todos los juegos, tras el resultado y desde la pausa; la primera vez, la pausa y la fiesta siguen con tres
    for (int i = 0; i < nGames; i++) {
        gameOpen(i, 0, false); gameDo((Act){GA_EMPEZAR});
        if (v.step != GS_COUNT) { printf("sin datos para %s\n", v.g->id); assert(v.noRoom || v.notYet); continue; }
        assert(v.age == 0); for (int f = 0; f < GAME_COUNT; f++) { assert(v.step == GS_COUNT); frame(0); } assert(v.step == GS_PLAY);
        gamePause(); gameDo((Act){GA_SEGUIR}); assert(v.step == GS_COUNT && v.age == 0);
        gamePause(); gameDo((Act){GA_EMPEZAR}); int beeps = 0;
        for (int f = 0; f < GAME_AGAIN; f++) { assert(v.step == GS_COUNT); frame(0); beeps += v.step == GS_COUNT && v.age % 60 == 1; } assert(v.step == GS_PLAY && beeps == 1);
        for (int f = 0; f < 5; f++) frame(0); assert(v.step == GS_PLAY); finish(); for (int f = 0; f < GAME_CALM; f++) frame(0);
        gameDo((Act){GA_EMPEZAR}); if (v.step != GS_COUNT) { assert(v.noRoom); continue; }
        assert(v.age == GAME_COUNT - GAME_AGAIN); for (int f = 0; f < GAME_AGAIN; f++) { assert(v.step == GS_COUNT); frame(0); } assert(v.step == GS_PLAY); gameStop();
        gameParty(i, 30); if (v.step == GS_COUNT) { assert(v.age == 0); gamePause(); gameDo((Act){GA_EMPEZAR}); assert(v.step != GS_COUNT || v.age == 0); } gameStop();
    }
    printf("otra vez: %d juegos\n", nGames);
    puts("juegos: todo correcto");
}
